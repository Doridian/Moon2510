//! Check the ED escort script against play. Track the convoy by its six
//! issuance IDs so casualties cannot shift later trucks into earlier slots.
use super::{Archive, Player, Result, automatic_orders, local_turn};
use crate::{Command, Objective, Pos, Session};
use moon2510::eco::ed3::{Effects, Escort, Inputs, Site};
use moon2510::mission::{Layer, Location};
use moon2510::world::{UnitId, World};
use std::io::{Write, stdout};
use std::path::Path;

const ED: Player = Player(1);
const LC: Player = Player(0);

fn pos(p: Location) -> Pos {
    Pos { x: p.x, y: p.y }
}

fn observe(world: &World, sites: [Pos; 3], trucks: [Option<UnitId>; 6]) -> Inputs {
    let mut inputs = Inputs {
        cash: world.credits(ED),
        random: world.random_state(),
        ..Inputs::default()
    };
    for unit in world.units() {
        if world.ed3_allied(unit) {
            inputs.escort.allied_buildings += 1;
            continue;
        }
        let (counts, armed) = if unit.player() == ED {
            (&mut inputs.human, &mut inputs.human_armed)
        } else {
            (&mut inputs.enemy, &mut inputs.enemy_armed)
        };
        if unit.building().is_some() {
            counts.buildings += 1;
        } else {
            counts.vehicles += 1;
            if unit.weapon_damage().is_some()
                && !world.repairer(unit)
                && !world.truck(unit)
                && !unit.is_builder()
            {
                *armed += 1;
            }
        }
    }
    inputs.escort.sites = sites.map(|at| match world.unit_at(at) {
        Some(u) if u.building().is_some() && world.disabled(u) => Site::Disabled,
        Some(u) if u.building().is_some() => Site::Operational,
        Some(_) => Site::Vehicle,
        None => Site::Missing,
    });
    inputs.escort.trucks = trucks.map(|id| {
        id.and_then(|key| world.unit(key)).map(|u| Location {
            x: u.pos().x,
            y: u.pos().y,
            layer: Layer::Surface,
        })
    });
    inputs
}

fn arrivals(
    before: &World,
    after: &World,
    effects: &Effects,
    trucks: &mut [Option<UnitId>; 6],
) -> Result<()> {
    let t = after.tick();
    let mut new = after.units().filter(|u| before.unit(u.id()).is_none());
    for (i, s) in effects.spawns.iter().enumerate() {
        let unit = new
            .next()
            .ok_or_else(|| format!("ED3 tick {t} missing arrival {i}"))?;
        let kind = match (s.player, s.hull.as_str(), s.parts[0].as_deref()) {
            (2, "EDUOH1", Some("EDREPAIR2")) => 0,
            (2, "EDUBU1", None) => 1,
            (2, "EDUMM11", None) => {
                let truck = trucks.get_mut(i).ok_or("extra ED3 truck")?;
                if truck.replace(unit.id()).is_some() {
                    return Err("duplicate ED3 convoy".into());
                }
                2
            }
            (3, "LCUCR3", Some("LCWHL2")) => 3,
            (3, "LCUCR3", Some("LCWHS2")) => 4,
            _ => return Err(format!("ED3 tick {t} unrecognized request {i}").into()),
        };
        let owner = if kind < 3 { ED } else { LC };
        let expected = effects.attack.map(|to| Command::Move {
            unit: unit.id(),
            to: pos(to),
        });
        if unit.player() != owner
            || after.ed3_arrival(unit) != Some(kind)
            || (owner == LC && unit.command() != expected)
            || !after.standable(unit.pos())
        {
            return Err(format!("ED3 tick {t} arrival {i} mismatch for {}", s.hull).into());
        }
    }
    if new.next().is_some() {
        return Err(format!("ED3 tick {t} unexpected arrival").into());
    }
    Ok(())
}

pub(crate) fn verify_ed3(dir: &Path) -> Result<()> {
    compare_ed3(dir, true).map(|_| ())
}

fn compare_ed3(dir: &Path, send_repairers: bool) -> Result<(bool, [u8; 4])> {
    let data = Archive::open(dir)?;
    let (mission, land) = data.mission("!ds_edmission3")?;
    let script = data.script("ls_ed_m03")?;
    let mut reference = Escort::new(&script, &mission)?;
    let (game, deployment) =
        Session::ed3_with_roster(land, &mission, &data.parameters()?, &data, 12)?;
    let mut game = game.with_fog()?;
    let mut sites = [Pos { x: 0, y: 0 }; 3];
    for (i, at) in sites.iter_mut().enumerate() {
        *at = pos(mission
            .point(10 + i as u32)
            .ok_or("missing ED3 ally point")?);
    }
    let mut ai = false;
    let mut target = None;
    let mut trucks = [None; 6];
    let mut waves = 0;
    let mut combat = false;
    let mut result = None;
    let mut inputs = observe(game.world(), sites, trucks);
    game.capture_frames();
    while !game.finished() && game.world().tick() < 100_000 {
        let mut checkpoint = false;
        let mut orders = automatic_orders(&game, ED);
        if !send_repairers {
            // Only withhold movement of the repair crew. Leave the initial
            // assault and the scripted reinforcements entirely intact.
            let w = game.world();
            orders.retain(|order| {
                !matches!(order, Command::Move { unit, .. }
                    if w.unit(*unit).is_some_and(|u| w.repairer(u)))
            });
        }
        let turn = local_turn(&game, ED, orders)?;
        let start = game.world().clone();
        for (i, tick) in game.advance(turn)?.iter().enumerate() {
            let t = tick.number;
            let before = if i == 0 { &start } else { game.frame(i - 1) };
            let world = game.frame(i);
            let Objective::Ed3(actual) = game.frame_objective(i) else {
                return Err("missing ED3 escort objective".into());
            };
            let previous = reference.goals();
            let effects = reference.step(inputs)?;
            if t == 1 {
                if effects.funding.get(&2) != Some(&before.credits(ED))
                    || effects.funding.get(&3) != Some(&before.credits(LC))
                    || effects.spawns.len() != 15
                {
                    return Err("unexpected ED3 initial funding or forces".into());
                }
                let (_, opening) = deployment
                    .split_last_chunk::<15>()
                    .ok_or("missing ED3 startup vehicles")?;
                for (s, (_, owner, design)) in effects.spawns.iter().zip(opening) {
                    let expected = match s.player {
                        2 => ED,
                        3 => LC,
                        _ => return Err("ED3 unknown startup player".into()),
                    };
                    if *owner != expected || s.hull != design.hull || s.parts != design.parts {
                        return Err("ED3 startup design mismatch".into());
                    }
                }
            } else if !effects.spawns.is_empty() {
                arrivals(before, world, &effects, &mut trucks)?;
                checkpoint = true;
            }
            if let Some(p) = effects.attack {
                target = Some(pos(p));
                waves += 1;
                writeln!(
                    stdout(),
                    "Tick {t}   LC wave {waves}   {} vehicles to {},{}",
                    effects.spawns.len(),
                    p.x,
                    p.y
                )?;
            }
            if !combat && !world.shots().is_empty() {
                writeln!(stdout(), "Tick {t}   First exchange of fire")?;
                combat = true;
                checkpoint = true;
            }
            ai = effects.enemy_ai.unwrap_or(ai);
            let after = observe(world, sites, trucks);
            let added = if t == 1 { 0 } else { effects.spawns.len() };
            if before.units().count() + added != world.units().count() {
                for unit in before.units().filter(|u| world.unit(u.id()).is_none()) {
                    reference.casualty(unit.building().is_some(), after.human)?;
                }
            }
            let outcome = reference.outcome();
            if outcome.is_some() {
                result.get_or_insert(t);
            }
            let active = |id: Option<UnitId>| id.filter(|&x| world.unit(x).is_some());
            if actual.goals() != reference.goals()
                || actual.enabled() != reference.enabled()
                || actual.enemy_ai() != ai
                || actual.timer() != u64::from(reference.wave_period())
                || actual.target() != target
                || actual.trucks().map(active) != trucks.map(active)
                || actual.outcome() != outcome
                || actual.result_tick() != result
                || world.random_state() != effects.random.unwrap_or(inputs.random)
                || reference.campaign_message() != outcome.map(|won| (3, if won { 1 } else { 2 }))
                || game.frame_finished(i) != outcome.is_some()
                || game.frame_complete(i) != (outcome == Some(true))
            {
                return Err(format!("ED3 tick {t} expected goals {:?}, enabled {:?}, AI {ai}, timer {}, target {target:?}, outcome {outcome:?} at {result:?} with {inputs:?}. Observed {actual:?}",reference.goals(),reference.enabled(),reference.wave_period()).into());
            }
            if previous != reference.goals() {
                writeln!(stdout(), "Tick {t}   ED goals {:?}", reference.goals())?;
                checkpoint = true;
            }
            inputs = after;
        }
        if checkpoint || game.finished() {
            let saved = game.save();
            game = Session::restore(game.world().land().clone(), &saved)?;
            if game.save() != saved {
                return Err(
                    format!("ED3 checkpoint changed at tick {}", game.world().tick()).into(),
                );
            }
            game.capture_frames();
        }
    }
    let at = result.ok_or("ED3 demonstration did not end by tick 100000")?;
    if !combat {
        return Err("ED3 demonstration did not exercise combat".into());
    }
    let cash = game.world().credits(ED);
    if reference.finish(cash)? != [3, i32::try_from(cash)?, 0, 0] {
        return Err("unexpected ED3 payout".into());
    }
    let won = reference.outcome().ok_or("missing ED3 result")?;
    let label = if won { "victory" } else { "defeat" };
    writeln!(
        stdout(),
        "ED3 {label} at tick {at}. Goals, {waves} waves and campaign result matched."
    )?;
    writeln!(stdout(), "Script forwarded {cash} credits")?;
    Ok((won, reference.goals()))
}

#[test]
#[ignore = "release only, set MOON_WD to local WDFiles"]
fn installed_verify_ed3_convoy() {
    let wd = std::env::var_os("MOON_WD").unwrap();
    assert_eq!(compare_ed3(Path::new(&wd), true).unwrap(), (true, [1; 4]));
}

#[test]
#[ignore = "release only, set MOON_WD to local WDFiles"]
fn installed_verify_ed3_missed_repair() {
    let wd = std::env::var_os("MOON_WD").unwrap();
    assert_eq!(
        compare_ed3(Path::new(&wd), false).unwrap(),
        (false, [1, 2, 0, 0])
    );
}
