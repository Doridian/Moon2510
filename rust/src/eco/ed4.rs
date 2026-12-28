//! LS_ED_M04. Use pre-action counts at the beginning of a tick, including
//! the separate armed vehicle counts, then send each loss after actions.
pub use super::ed_mission::{Counts, Effects, Inputs};
use super::{
    Script,
    ed_mission::{EdMission, Scenario},
};
use crate::mission::Mission;
use std::io;

/// Both ED1 and ED4 have two goals, but use different timers, destruction
/// events and payment rules. Keep their public constructors distinct.
#[derive(Clone)]
pub struct Siege<'s>(EdMission<'s, 2>);

impl<'s> Siege<'s> {
    pub fn new(script: &'s Script, mission: &'s Mission) -> io::Result<Self> {
        EdMission::start(script, mission, Scenario::Siege).map(Self)
    }
    pub fn step(&mut self, inputs: Inputs) -> io::Result<Effects> {
        self.0.step(inputs)
    }
    pub fn casualty(&mut self, building: bool, human: Counts) -> io::Result<()> {
        self.0.lost_at(building, human)
    }
    pub fn finish(&mut self, cash: u32) -> io::Result<[i32; 4]> {
        self.0.close(Some(cash))
    }
    pub fn tick(&self) -> u32 {
        self.0.tick()
    }
    pub fn timers(&self) -> [u32; 8] {
        self.0.timers()
    }
    pub fn enabled(&self) -> [bool; 2] {
        self.0.enabled()
    }
    pub fn goals(&self) -> [u8; 2] {
        self.0.goals()
    }
    pub fn outcome(&self) -> Option<bool> {
        self.0.outcome()
    }
    pub fn campaign_message(&self) -> Option<(i32, i32)> {
        self.0.campaign_message()
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::archive::Archive;

    fn until(game: &mut Siege<'_>, t: u32, input: Inputs) -> io::Result<Effects> {
        while game.tick() + 1 < t {
            assert_eq!(game.outcome(), None);
            game.step(input)?;
        }
        assert_eq!(game.tick() + 1, t);
        game.step(input)
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_ed4_script() -> io::Result<()> {
        let path = std::env::var_os("MOON_WD").unwrap();
        let archive = Archive::open(std::path::Path::new(&path))?;
        let (mission, _) = archive.mission("!ds_edmission4")?;
        let script = archive.script("ls_ed_m04")?;
        let mut game = Siege::new(&script, &mission)?;
        let mut input = Inputs {
            human: Counts {
                buildings: 4,
                vehicles: 1,
            },
            enemy: Counts {
                buildings: 334,
                vehicles: 29,
            },
            random: 12,
            ..Inputs::default()
        };
        assert!(game.casualty(true, input.human).is_err());
        let opening = game.step(input)?;
        assert_eq!(opening.funding.get(&1), Some(&500000));
        assert_eq!(opening.funding.get(&2), Some(&15000));
        assert!(opening.spawns.is_empty());
        for t in 2..=528 {
            let effects = game.step(input)?;
            assert_eq!(effects.enemy_ai, (t == 3).then_some(true));
            assert_eq!(game.enabled(), [t == 528; 2]);
            assert_eq!(game.timers()[0], if (3..517).contains(&t) { 20 } else { 0 });
            if t <= 500 && t % 20 == 0 {
                assert_eq!(
                    effects.show,
                    [0, 1, 2, 3].map(|n| mission.point(n).unwrap())
                );
            } else {
                assert!(effects.show.is_empty());
            }
            if t == 100 {
                let mut lost = game.clone();
                lost.casualty(false, Counts::default())?;
                until(&mut lost, 215, input)?;
                assert_eq!(lost.outcome(), Some(false));
                assert_eq!(lost.campaign_message(), Some((4, 2)));
            }
        }
        input.human.buildings = 7;
        until(&mut game, 530, input)?;
        assert_eq!(game.goals(), [0, 0]);
        game.casualty(true, input.human)?;
        input.human.buildings = 8;
        until(&mut game, 631, input)?;
        assert_eq!(game.goals(), [1, 0]);
        assert_eq!(game.timers()[1], 10631);
        let mut early = game.clone();
        until(
            &mut early,
            732,
            Inputs {
                enemy: Counts::default(),
                ..input
            },
        )?;
        assert_eq!(early.outcome(), Some(true));
        let mut lost = game.clone();
        lost.casualty(true, Counts::default())?;
        until(&mut lost, 732, input)?;
        assert_eq!(lost.outcome(), Some(false));
        assert_eq!(lost.finish(600)?, [3, 600, 0, 0]);

        // The first casualty was consumed at 732. A zero count alone
        // cannot finish the mission on later polls.
        until(&mut game, 10630, input)?;
        for (human, enemy, expected) in [(0, 0, 4), (10, 4, 6), (11, 4, 8), (60, 0, 40)] {
            let mut probe = game.clone();
            let mut wave = input;
            wave.human.vehicles = human + 1;
            wave.human_armed = human;
            wave.enemy_armed = enemy;
            let effects = probe.step(wave)?;
            assert_eq!(effects.spawns.len(), expected);
            for (i, s) in effects.spawns.iter().enumerate() {
                let tank = i % 2 == 0;
                assert_eq!(s.player, 1);
                assert_eq!(s.shield, if tank { 3 } else { 1 });
                assert_eq!(Some(s.at), mission.point(if tank { 4 } else { 7 }));
                assert_eq!(s.hull, if tank { "UCSUHL3" } else { "UCSUA32" });
                assert_eq!(
                    s.parts[0].as_deref(),
                    Some(if tank { "UCSWBHP3" } else { "UCSWAMR2" })
                );
                assert_eq!(s.parts[2].as_deref(), tank.then_some("UCSBANNER"));
            }
            let random = 12 * 214013 + 2531011;
            assert_eq!(effects.random, Some(random));
            assert_eq!(effects.attack, mission.point(6 + ((random >> 16) & 3)));
            assert_eq!(probe.timers()[1], 20631);
        }
        input.enemy.buildings = 0;
        until(&mut game, 10731, input)?;
        assert_eq!(game.outcome(), None);
        game.casualty(false, input.human)?;
        until(&mut game, 10832, input)?;
        assert_eq!(game.outcome(), Some(true));
        assert_eq!(game.goals(), [1, 1]);
        assert_eq!(game.campaign_message(), Some((4, 1)));
        assert_eq!(game.finish(9876)?, [3, 9876, 0, 0]);
        assert!(game.finish(9876).is_err());
        Ok(())
    }
}
