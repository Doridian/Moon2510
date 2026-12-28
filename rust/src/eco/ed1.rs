//! LS_ED_M01. The first ED mission awards a constructor, checks the
//! player's balance, evacuates the army, then pays a fixed campaign award.
pub use super::ed_mission::{Counts, Effects, Inputs};
use super::{
    Script,
    ed_mission::{EdMission, Scenario},
};
use crate::mission::Mission;
use std::io;

pub type Raid<'s> = EdMission<'s, 2>;

impl<'s> Raid<'s> {
    pub fn new(script: &'s Script, mission: &'s Mission) -> io::Result<Self> {
        Self::start(script, mission, Scenario::Raid)
    }

    pub fn finish(&mut self) -> io::Result<[i32; 4]> {
        self.close(None)
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::archive::Archive;
    use crate::eco::startup;
    use crate::mission::tests::fixture;
    use std::collections::BTreeMap;

    const OWNER: i32 = 17;
    const LC: i32 = 259;

    #[test]
    fn timer_dispatch_is_ordered_and_atomic() -> io::Result<()> {
        let mission = Mission::parse(&fixture(true), None)?;
        let mut script = Script {
            variables_size: 8,
            states: vec![0; 12],
            events: vec![1; 22],
            ..Script::default()
        };
        let emit = |s: &mut Script, index, args: &[i32]| {
            for arg in args.iter().rev() {
                s.code.push(0xb8);
                s.code.extend(arg.to_le_bytes());
                s.code.push(0x50);
            }
            s.code.push(0xe8);
            s.links.insert(s.code.len() as u32, index);
            s.code.extend([0; 4]);
        };
        emit(&mut script, 1113, &[OWNER, 0, 1]);
        emit(&mut script, 1113, &[OWNER, 2, 1]);
        script.code.extend([0xb8, 0, 0, 0, 0, 0xc2, 4, 0]);
        script.events[0] = script.code.len() as u32;
        emit(&mut script, 1113, &[OWNER, 2, 0]);
        emit(&mut script, 1109, &[OWNER, 0, 1]);
        script.code.extend([0xb8, 0, 0, 0, 0, 0xc2, 4, 0]);
        script.events[2] = script.code.len() as u32;
        emit(&mut script, 556, &[LC]); // unsupported live balance
        script.code.extend([0xb8, 0, 0, 0, 0, 0xc2, 4, 0]);
        let mut game = Raid::new(&script, &mission)?;
        game.step(Inputs::default())?;
        assert_eq!(game.enabled(), [true, false]);
        assert_eq!(game.timers()[2], 0);
        script.events[0] = script.events[2] - 8; // Return without cancelling the timer.
        let mut game = Raid::new(&script, &mission)?;
        for _ in 0..2 {
            assert!(
                game.step(Inputs::default())
                    .unwrap_err()
                    .to_string()
                    .contains("#556")
            );
            assert_eq!(game.timers(), [0; 8]);
            assert_eq!(game.tick(), 0);
        }
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_ed_raid() -> io::Result<()> {
        let path = std::env::var_os("MOON_WD").unwrap();
        let archive = Archive::open(std::path::Path::new(&path))?;
        let (map, _) = archive.mission("!ds_edmission1")?;
        let script = archive.script("ls_ed_m01")?;
        let mut game = Raid::new(&script, &map)?;
        let mut input = Inputs {
            cash: 49_999,
            human: Counts {
                vehicles: 20,
                buildings: 0,
            },
            human_armed: 20,
            random: 12,
            ..Inputs::default()
        };
        assert!(game.finish().is_err());
        assert!(game.lost(false).is_err());
        let startup = game.step(input)?;
        assert_eq!(startup.funding, BTreeMap::from([(2, 15000), (3, 60000)]));
        assert_eq!(startup.spawns, startup::audit(&script, &map)?.spawns);
        for t in 2..=369 {
            let effects = game.step(input)?;
            assert_eq!(effects.enemy_ai, (t == 3).then_some(true));
            assert_eq!(game.enabled(), [t >= 44, false]);
            if (60..=340).contains(&t) && t % 20 == 0 {
                assert_eq!(effects.show, [13, 14, 15].map(|n| map.point(n).unwrap()));
            } else {
                assert!(effects.show.is_empty())
            }
        }
        // The installed script checks only the LC building count here.
        // A wipe before the grant stalls it. Gameplay intentionally adds
        // a defeat in this case, so keep the original behavior observable.
        let mut stalled = game.clone();
        stalled.lost(false)?;
        let mut wiped = Inputs::default();
        wiped.enemy.buildings = 1;
        for _ in 0..2048 {
            assert!(stalled.step(wiped)?.spawns.is_empty());
        }
        assert_eq!(stalled.goals(), [0, 0]);
        assert_eq!(stalled.outcome(), None);
        assert_eq!(stalled.campaign_message(), None);
        // Zero buildings only matters after a casualty. The next polling
        // tick awards the constructor and schedules an absolute timer.
        assert_eq!(game.goals(), [0, 0]);
        game.lost(true)?;
        for _ in 370..470 {
            assert!(game.step(input)?.spawns.is_empty());
        }
        let award = game.step(input)?;
        assert_eq!(award.spawns.len(), 1);
        assert_eq!(Some(award.spawns[0].at), map.point(14));
        assert_eq!(game.goals(), [1, 0]);
        assert_eq!(game.timers()[2], 5270);
        let mut defeat = game.clone();
        defeat.lost(false)?;
        for _ in 471..=592 {
            defeat.step(Inputs::default())?;
        }
        assert_eq!(defeat.goals(), [1, 2]);
        assert_eq!(defeat.outcome(), Some(false));
        assert_eq!(defeat.campaign_message(), Some((1, 2)));
        for _ in 471..5270 {
            assert!(game.step(input)?.spawns.is_empty());
        }
        // Observe the script at both caps and near an odd difference.
        for (ours, theirs, count) in [(20, 24, 10), (20, 3, 20), (40, 0, 40)] {
            let mut trial = input;
            trial.human.vehicles = ours;
            trial.human_armed = ours;
            trial.enemy.vehicles = theirs;
            trial.enemy_armed = theirs;
            assert_eq!(game.clone().step(trial)?.spawns.len(), count);
        }
        let effects = game.step(input)?;
        assert_eq!(effects.spawns.len(), 24);
        assert_eq!(effects.random, Some(12 * 214013 + 2531011));
        assert_eq!(effects.attack, map.point(14));
        assert!(
            effects
                .spawns
                .iter()
                .all(|u| u.player == 3 && Some(u.at) == map.point(4))
        );
        assert_eq!(game.goals(), [1, 0]);
        input.cash = 50_000;
        for t in 5271..=5590 {
            let effects = game.step(input)?;
            // 470 + 48 * 101 = 5318. Clear the ED army 21 ticks later.
            assert_eq!(game.goals(), [1, u8::from(t >= 5318)]);
            assert_eq!(effects.clear_human, t == 5339);
            assert_eq!(game.outcome(), (t == 5590).then_some(true));
        }
        assert_eq!(game.campaign_message(), Some((1, 1)));
        assert_eq!(game.finish()?, [3, 10_000, 0, 0]);
        assert!(game.finish().is_err());
        Ok(())
    }
}
