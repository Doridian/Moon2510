//! LS_ED_M02. The second ED mission attacks a UCS base and returns the
//! remaining ED credits to the campaign at teardown.
pub use super::ed_mission::{Counts, Effects, Inputs};
use super::{
    Script,
    ed_mission::{EdMission, Scenario},
};
use crate::{mission::Mission, parameters::Parameters};
use std::io;

pub type Assault<'s> = EdMission<'s, 1>;

impl<'s> Assault<'s> {
    pub fn new(
        script: &'s Script,
        mission: &'s Mission,
        params: &'s Parameters,
    ) -> io::Result<Self> {
        Self::start(script, mission, Scenario::Assault(params))
    }

    pub fn finish(&mut self, cash: u32) -> io::Result<[i32; 4]> {
        self.close(Some(cash))
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::archive::Archive;
    use crate::eco::startup;

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_ed_assault() -> io::Result<()> {
        let dir = std::env::var_os("MOON_WD").unwrap();
        let archive = Archive::open(std::path::Path::new(&dir))?;
        let (map, _) = archive.mission("!ds_edmission2")?;
        let params = archive.parameters()?;
        let script = archive.script("ls_ed_m02")?;
        let mut game = Assault::new(&script, &map, &params)?;
        let mut input = Inputs {
            human: Counts {
                vehicles: 7,
                buildings: 0,
            },
            enemy: Counts {
                vehicles: 4,
                buildings: 132,
            },
            human_armed: 6,
            ..Inputs::default()
        };
        let opening = game.step(input)?;
        assert_eq!(opening.spawns, startup::audit(&script, &map)?.spawns);
        assert_eq!(opening.funding.get(&2), Some(&16_000));
        assert_eq!(opening.funding.get(&1), Some(&50_000));
        assert!(opening.failed.is_empty());
        for t in 2..=689 {
            let effects = game.step(input)?;
            assert_eq!(effects.enemy_ai, (t == 3).then_some(true));
            assert_eq!(game.enabled(), [t >= 688]);
            if (100..=520).contains(&t) && t % 20 == 0 {
                assert_eq!(effects.show, [0, 1, 2, 3, 4].map(|n| map.point(n).unwrap()));
            } else {
                assert!(effects.show.is_empty());
            }
        }
        assert_eq!(game.timers()[1], 6688);
        let mut lost = game.clone();
        lost.lost(false)?;
        for t in 690..=711 {
            lost.step(Inputs {
                enemy: input.enemy,
                ..Inputs::default()
            })?;
            assert_eq!(lost.goals(), [2]);
            assert_eq!(lost.outcome(), (t == 711).then_some(false));
        }
        assert_eq!(lost.campaign_message(), Some((2, 2)));

        // A single loss enables subsequent polls. Victory takes precedence
        // over defeat, and disabling later waves has its own thresholds.
        let mut branch = game.clone();
        branch.lost(true)?;
        for (tick, vehicles, buildings, period) in [
            (690, 8, 7, 6688),
            (791, 7, 8, 6688),
            (892, 7, 7, 0),
            (993, 10, 4, 0),
            (1094, 9, 4, 0),
        ] {
            input.enemy = Counts {
                vehicles,
                buildings,
            };
            while branch.tick() < tick {
                branch.step(input)?;
            }
            assert_eq!(branch.timers()[1], period);
            assert_eq!(branch.outcome(), (tick == 1094).then_some(true));
        }
        assert_eq!(branch.campaign_message(), Some((2, 1)));
        assert!(branch.finish(u32::MAX).is_err());
        assert_eq!(branch.finish(2700)?, [3, 2700, 0, 0]);
        assert!(branch.finish(2700).is_err());

        // Without a loss event the reduced counts cannot trigger the polls.
        while game.tick() < 6687 {
            assert!(game.step(input)?.spawns.is_empty());
        }
        for (armed, seed, requests, missing) in [(6, 0u32, 9, 3), (20, 1, 20, 6), (40, 12, 40, 12)]
        {
            input.human_armed = armed;
            input.human.vehicles = armed + 1;
            input.random = seed;
            let wave = game.clone().step(input)?;
            assert_eq!(wave.spawns.len(), requests);
            assert_eq!(
                wave.failed,
                (requests - missing..requests).collect::<Vec<_>>()
            );
            assert!(
                wave.spawns
                    .iter()
                    .all(|u| u.player == 1 && Some(u.at) == map.point(5))
            );
            let next = seed.wrapping_mul(214013).wrapping_add(2531011);
            assert_eq!(wave.random, Some(next));
            assert_eq!(wave.attack, map.point(7 + ((next >> 16) & 1)));
        }
        Ok(())
    }
}
