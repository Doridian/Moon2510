//! LS_ED_M03. The allied base is a separate player. The script checks
//! three occupied tiles for operational buildings, then tracks six trucks
//! through the player's script-unit slots after they are produced.
pub use super::ed_mission::{Counts, Effects, Inputs};
use super::{
    Script,
    ed_mission::{EdMission, Scenario},
};
use crate::mission::{Layer, Location, Mission};
use crate::session::invalid;
use std::io;

pub type Escort<'s> = EdMission<'s, 4>;

#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub enum Site {
    #[default]
    Missing,
    Vehicle,
    Disabled,
    Operational,
}

#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub struct Observations {
    pub allied_buildings: u32,
    /// GetUnit at points 10, 11, 12. A passing vehicle cannot satisfy IsBuilding.
    pub sites: [Site; 3],
    /// Living EDUMM11 vehicles in the order of SetScriptUnit calls.
    pub trucks: [Option<Location>; 6],
}

impl<'s> Escort<'s> {
    pub fn new(script: &'s Script, mission: &'s Mission) -> io::Result<Self> {
        Self::start(script, mission, Scenario::Escort)
    }

    /// The destruction handlers read player 2's counts immediately.
    pub fn casualty(&mut self, building: bool, human: Counts) -> io::Result<()> {
        self.lost_at(building, human)
    }
    pub fn finish(&mut self, cash: u32) -> io::Result<[i32; 4]> {
        self.close(Some(cash))
    }
}

pub(super) fn native(
    n: u32,
    args: &[i32],
    mission: &Mission,
    seen: Observations,
    registered: &mut [bool; 6],
    effects: &Effects,
) -> io::Result<i32> {
    const OWNER: i32 = 17;
    const ED: i32 = 258;
    const LC: i32 = 259;
    const ALLY: i32 = 260;
    match (n, args) {
        (1110, [OWNER, 4]) => return Ok(ALLY),
        (539, [ALLY]) => {
            return i32::try_from(seen.allied_buildings)
                .map_err(|_| invalid("invalid allied building count"));
        }
        (1093, [OWNER, x, y, 0]) => {
            for (i, status) in seen.sites.iter().enumerate() {
                let p = mission
                    .point(10 + i as u32)
                    .filter(|p| p.layer == Layer::Surface)
                    .ok_or_else(|| invalid("missing ED3 base point"))?;
                if (i32::from(p.x), i32::from(p.y)) == (*x, *y) {
                    return Ok(if *status == Site::Missing {
                        0
                    } else {
                        0x1800 + i as i32
                    });
                }
            }
            return Err(invalid("unknown ED3 building query"));
        }
        (123, [0]) => return Ok(0),
        (123, [h @ 0x1800..=0x1802]) => {
            return Ok(i32::from(matches!(
                seen.sites[(*h - 0x1800) as usize],
                Site::Operational | Site::Disabled
            )));
        }
        (70, [h @ 0x1800..=0x1802]) => {
            return Ok(if seen.sites[(*h - 0x1800) as usize] == Site::Disabled {
                8
            } else {
                0
            });
        }
        (550, [ED, k @ 0..=5, h @ 0x1000..=0x1027]) => {
            let slot = &mut registered[*k as usize];
            if *slot
                || *h != 0x1000 + *k
                || effects
                    .spawns
                    .get((*h - 0x1000) as usize)
                    .is_none_or(|u| u.player != 2 || !u.hull.eq_ignore_ascii_case("EDUMM11"))
            {
                return Err(invalid("unexpected ED3 convoy assignment"));
            }
            *slot = true;
        }
        (548, [ED, k @ 0..=5]) if registered[*k as usize] => {
            return Ok(if seen.trucks[*k as usize].is_some() {
                0x1900 + *k
            } else {
                0
            });
        }
        (66 | 67, [h @ 0x1900..=0x1905]) => {
            let p = seen.trucks[(*h - 0x1900) as usize]
                .filter(|p| {
                    p.layer == Layer::Surface && p.x < mission.width() && p.y < mission.height()
                })
                .ok_or_else(|| invalid("missing or invalid ED3 truck"))?;
            return Ok(if n == 66 { p.y } else { p.x }.into());
        }
        (0, [x, y, x2, y2]) => {
            let dx = x.abs_diff(*x2);
            let dy = y.abs_diff(*y2);
            return dx
                .max(dy)
                .checked_add(dx.min(dy) / 2)
                .and_then(|v| i32::try_from(v).ok())
                .ok_or_else(|| invalid("ED3 distance overflow"));
        }
        // ED4 has no vehicles. Observe its AI configuration and the
        // alliance without creating orders on behalf of either player.
        (536, [ALLY, 0..=1])
        | (490 | 555, [ALLY, LC])
        | (553, [ED, ALLY])
        | (811, [OWNER, ..])
        | (1243, [_]) => {}
        _ => {
            return Err(invalid(format!(
                "unsupported ED3 call #{n} or invalid arguments"
            )));
        }
    }
    Ok(0)
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::{
        archive::Archive,
        eco::{campaign::CampaignRuntime, startup},
        mission::tests::fixture,
    };

    fn opening() -> Inputs {
        Inputs {
            human: Counts {
                vehicles: 10,
                buildings: 33,
            },
            enemy: Counts {
                vehicles: 11,
                buildings: 204,
            },
            human_armed: 10,
            enemy_armed: 5,
            escort: Observations {
                allied_buildings: 3,
                sites: [Site::Operational, Site::Operational, Site::Disabled],
                ..Observations::default()
            },
            random: 12,
            ..Inputs::default()
        }
    }

    fn installed() -> io::Result<(Archive, Script, Mission)> {
        let data = Archive::open(&std::path::PathBuf::from(
            std::env::var_os("MOON_WD").unwrap(),
        ))?;
        let (m, _) = data.mission("!ds_edmission3")?;
        let script = data.script("LS_ED_M03")?;
        Ok((data, script, m))
    }
    #[test]
    fn invalid_escort_handles_and_distance() -> io::Result<()> {
        let m = Mission::parse(&fixture(true), None)?;
        let mut registered = [false; 6];
        let mut call = |n, args: &[i32]| {
            native(
                n,
                args,
                &m,
                Observations::default(),
                &mut registered,
                &Effects::default(),
            )
        };
        assert!(call(548, &[258, 0]).is_err());
        assert!(call(550, &[258, 0, 4096]).is_err());
        assert!(call(550, &[258, 6, 4096]).is_err());
        assert!(call(67, &[0x1900]).is_err());
        assert_eq!(call(0, &[1, 1, 10, 12])?, 15);
        assert!(call(0, &[i32::MAX, 0, i32::MIN, 0]).is_err());
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_escort_repair_and_loss_priority() -> io::Result<()> {
        let (data, s, m) = installed()?;
        let mut game = Escort::new(&s, &m)?;
        let mut input = opening();
        let effects = game.step(input)?;
        assert_eq!(
            effects.spawns,
            startup::audit_with_assets(&s, &m, &data.parameters()?, &data)?.spawns
        );
        assert_eq!(effects.spawns.len(), 15);
        assert_eq!(effects.funding.get(&2), Some(&5000));
        assert_eq!(effects.funding.get(&3), Some(&100000));
        for _ in game.tick()..110 {
            let effects = game.step(input)?;
            assert_eq!(effects.enemy_ai, (game.tick() == 3).then_some(false));
            assert_eq!(game.enabled(), [game.tick() >= 64, false, false, false]);
        }
        let mut wiped = game.clone();
        wiped.casualty(false, Counts::default())?;
        let mut low = game.clone();
        input.enemy.vehicles = 6;
        input.enemy_armed = 0;
        for _ in low.tick()..188 {
            low.step(Inputs {
                human: Counts {
                    buildings: 2,
                    ..input.human
                },
                ..input
            })?;
            if wiped.tick() < 167 {
                wiped.step(input)?;
            }
        }
        assert_eq!(wiped.tick(), 167);
        assert_eq!(wiped.outcome(), Some(false));
        assert_eq!(wiped.goals(), [0; 4]);
        assert_eq!(low.goals(), [2, 0, 0, 0]);
        assert_eq!(low.campaign_message(), Some((3, 2)));
        for _ in game.tick()..167 {
            let effects = game.step(input)?;
            if game.tick() == 167 {
                assert_eq!(effects.enemy_ai, Some(true));
                assert_eq!(effects.spawns.len(), 6);
                assert_eq!(effects.spawns[4].parts[0].as_deref(), Some("EDREPAIR2"));
                assert_eq!(effects.spawns[5].hull, "EDUBU1");
            }
        }
        assert_eq!(game.enabled(), [true, true, true, false]);
        for _ in game.tick()..188 {
            game.step(input)?;
        }
        assert_eq!(game.goals(), [1, 0, 0, 0]);
        // The deadline is sampled every 101 ticks. The final poll can
        // still accept a repaired plant before declaring failure.
        let mut deadline = game.clone();
        for _ in deadline.tick()..5035 {
            deadline.step(input)?;
        }
        let mut late = deadline.clone();
        late.step(input)?;
        assert_eq!(late.goals(), [1, 2, 0, 0]);
        for _ in late.tick()..5057 {
            late.step(input)?;
        }
        assert_eq!(late.outcome(), Some(false));
        assert_eq!(late.tick(), 5057);
        input.escort.sites[2] = Site::Vehicle;
        for _ in game.tick()..289 {
            game.step(input)?;
        }
        assert_eq!(game.goals(), [1, 0, 0, 0]);
        input.escort.sites[2] = Site::Operational;
        deadline.step(input)?;
        assert_eq!(deadline.goals(), [1, 1, 0, 0]);
        for _ in game.tick()..390 {
            game.step(input)?;
        }
        assert_eq!(game.goals(), [1, 1, 0, 0]);
        game.casualty(true, input.human)?;
        input.escort.allied_buildings = 2;
        for _ in game.tick()..432 {
            assert!(game.step(input)?.spawns.is_empty());
            assert_eq!(game.outcome(), (game.tick() == 432).then_some(false));
        }
        assert_eq!(game.goals(), [1, 1, 2, 0]);
        assert_eq!(game.wave_period(), 0);
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_escort_waves_and_convoy() -> io::Result<()> {
        let (_, s, m) = installed()?;
        let mut game = Escort::new(&s, &m)?;
        let mut input = opening();
        input.escort.sites[2] = Site::Operational;
        for _ in game.tick()..208 {
            if game.tick() == 110 {
                input.enemy.vehicles = 6;
                input.enemy_armed = 0;
            }
            game.step(input)?;
        }
        for (ed, lc, requests) in [(6, 0, 4), (10, 0, 8), (9, 2, 6), (50, 1, 32), (1, 5, 4)] {
            let e = game.clone().step(Inputs {
                human: Counts {
                    vehicles: ed,
                    ..input.human
                },
                human_armed: ed,
                enemy_armed: lc,
                ..input
            })?;
            assert_eq!(e.spawns.len(), requests);
        }
        let mut waves = 0;
        for _ in game.tick()..36188 {
            let e = game.step(input)?;
            let t = game.tick();
            if (t - 209).is_multiple_of(7800) {
                waves += 1;
                input.random = input.random.wrapping_mul(214013).wrapping_add(2531011);
                assert_eq!(e.random, Some(input.random));
                assert_eq!(e.attack, m.point(4 + ((input.random >> 16) & 0x7fff) % 3));
                assert_eq!(game.wave_period(), t + 7800);
                assert_eq!(e.spawns.len(), 8);
                assert!(
                    e.spawns
                        .iter()
                        .all(|s| s.hull == "LCUCR3" && s.shield == 3 && Some(s.at) == m.point(7))
                );
            } else if t == 36188 {
                assert_eq!(e.spawns.len(), 6);
                assert!(e.spawns.iter().all(|s| s.hull == "EDUMM11"));
            } else {
                assert!(e.spawns.is_empty());
            }
        }
        assert_eq!(waves, 5);
        assert_eq!(game.goals(), [1, 1, 1, 0]);
        let mut lost = game.clone();
        for _ in lost.tick()..36230 {
            lost.step(input)?;
        }
        assert_eq!(lost.goals(), [1, 1, 1, 2]);
        assert_eq!(lost.outcome(), Some(false));
        game.casualty(true, input.human)?;
        input.escort.allied_buildings = 2;
        let mut at = m.point(2).unwrap();
        at.x += 15;
        input.escort.trucks[..4].fill(Some(at));
        for _ in game.tick()..36209 {
            game.step(input)?;
        }
        assert_eq!(game.outcome(), None);
        at.x -= 1;
        input.escort.trucks[..4].fill(Some(at));
        for _ in game.tick()..36310 {
            game.step(input)?;
        }
        assert_eq!(game.outcome(), Some(true));
        assert_eq!(game.goals(), [1; 4]);
        assert_eq!(game.campaign_message(), Some((3, 1)));
        assert_eq!(game.finish(3250)?, [3, 3250, 0, 0]);
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_ed3_payout_and_full_clock() -> io::Result<()> {
        let (data, _, _) = installed()?;
        let script = data.script("campaignED_LS")?;
        let mut run = CampaignRuntime::start(&script)?;
        for slot in 1..=3 {
            run.advance_to_choice(200)?;
            run.select(slot)?;
            for _ in 0..55_000 {
                run.tick()?;
            }
            run.tell_campaign(slot as i32, 1)?;
            match slot {
                1 => run.finish_ed1()?,
                2 => run.finish_ed2(1000)?,
                _ => {
                    assert!(run.finish_ed2(3250).is_err());
                    assert!(run.finish_surface(true).is_err());
                    run.finish_ed3(3250)?;
                }
            }
        }
        assert_eq!(run.outcome(3), Some(1));
        assert_eq!(run.bases(&data)?[1].cash, 44_250);
        let resumed = CampaignRuntime::restore(&script, &run.save())?;
        assert_eq!(resumed.bases(&data)?, run.bases(&data)?);
        for _ in run.ticks()..1_048_576 {
            run.tick()?;
        }
        assert!(run.tick().is_err());
        let bases = run.bases(&data)?;
        assert_eq!(bases[1].grants, [10000, 1000, 3250]);
        assert_eq!(bases[1].ticks, 1_048_576);
        Ok(())
    }
}
