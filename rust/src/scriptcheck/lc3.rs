//! Compare the LC artillery mission against the installed ECO. Death
//! callbacks run after actions, even while the script is waiting.
use super::{Archive, Player, Result, automatic_orders, local_turn};
use crate::{Objective, Pos, Session};
use moon2510::eco::lc3::{Assault, Inputs};
use moon2510::world::World;
use std::io::{Write, stdout};
use std::path::Path;

const ED: Player = Player(0);
const LC: Player = Player(1);

fn observations(world: &World, sites: &[Pos]) -> Inputs {
    let mut inputs = Inputs {
        ed_cash: world.credits(ED),
        ..Inputs::default()
    };
    for unit in world.units() {
        match (unit.player(), unit.building().is_some()) {
            (LC, false) => inputs.lc_units += 1,
            (LC, true) => inputs.lc_buildings += 1,
            (ED, true) => inputs.ed_buildings += 1,
            _ => {}
        }
    }
    for (index, &at) in sites.iter().enumerate() {
        if world.unit_at(at).is_some() {
            inputs.occupied |= 1 << index;
        }
    }
    inputs
}

pub fn verify_lc3(dir: &Path) -> Result<()> {
    let archive = Archive::open(dir)?;
    let (mission, land) = archive.mission("!ds_lcmission3")?;
    let script = archive.script("ds_lc_M0301")?;
    let mut reference = Assault::new(&script, &mission)?;
    let (game, deployment) =
        Session::lc3_with_roster(land, &mission, &archive.parameters()?, &archive, 12)?;
    let (_, arrivals) = deployment
        .split_last_chunk::<4>()
        .ok_or("missing LC3 opening reinforcements")?;
    let mut game = game.with_fog()?;
    let mut sites = Vec::new();
    for n in 30..=45 {
        let p = mission.point(n).ok_or("missing LC3 artillery point")?;
        sites.push(Pos { x: p.x, y: p.y });
    }
    let mut before = observations(game.world(), &sites);
    if before.occupied != u16::MAX || game.world().credits(LC) != 0 || before.ed_cash != 0 {
        return Err("unexpected LC3 opening sites or funding".into());
    }
    // All four scripted vehicles are deployed up front. Neither force
    // produces units, so any missing ID is exactly one destruction event.
    let mut roster = game
        .world()
        .units()
        .map(|u| (u.id(), u.building().is_some()))
        .collect::<Vec<_>>();
    let mut combat = false;
    game.capture_frames();
    while !game.finished() && game.world().tick() < 80_000 {
        let mut checkpoint = false;
        let turn = local_turn(&game, LC, automatic_orders(&game, LC))?;
        for (i, tick) in game.advance(turn)?.iter().enumerate() {
            let t = tick.number;
            let world = game.frame(i);
            let Objective::Lc3(actual) = game.frame_objective(i) else {
                return Err("missing LC3 objective".into());
            };
            let previous = reference.goals();
            let effects = reference.step(before)?;
            if t == 1
                && (effects.funding != Some(world.credits(LC))
                    || effects.enemy_funding.is_none()
                    || effects.spawns.len() != arrivals.len()
                    || effects
                        .spawns
                        .iter()
                        .zip(arrivals)
                        .any(|(spawn, (id, owner, design))| {
                            spawn.player != 3
                                || *owner != LC
                                || design.hull != spawn.hull
                                || design.parts != spawn.parts
                                || world.unit(*id).is_none_or(|u| u.player() != LC)
                        }))
            {
                return Err("LC3 opening deployment mismatch".into());
            }
            let ed_cash = effects
                .enemy_funding
                .unwrap_or(before.ed_cash)
                .checked_add(effects.enemy_grant.unwrap_or_default())
                .ok_or("LC3 ED funding overflow")?;
            if world.credits(ED) != ed_cash {
                return Err(format!(
                    "LC3 tick {t} expected {ed_cash} ED credits, observed {}",
                    world.credits(ED)
                )
                .into());
            }
            if actual.anchors().as_slice() != sites {
                return Err(
                    format!("LC3 tick {t} artillery coordinates differ from mission").into(),
                );
            }
            for (index, at) in effects.reveal.into_iter().enumerate() {
                let pos = Pos { x: at.x, y: at.y };
                if actual.reveals().get(index) != Some(&pos) || !world.explored(LC, pos) {
                    return Err(format!("LC3 tick {t} did not reveal {},{}", at.x, at.y).into());
                }
            }
            if world.units().count() != roster.len() {
                for &(id, building) in &roster {
                    if world.unit(id).is_none() {
                        reference.lost(building)?;
                    }
                }
                roster.retain(|&(id, _)| world.unit(id).is_some());
                if world.units().count() != roster.len() {
                    return Err("unexpected LC3 reinforcement".into());
                }
            }
            let outcome = reference.outcome();
            let result = reference.result_tick().map(u64::from);
            if actual.goals() != reference.goals()
                || actual.enabled() != reference.enabled()
                || actual.enemy_ai() != reference.enemy_ai()
                || actual.outcome() != outcome
                || actual.result_tick() != result
                || result.is_none() && u64::from(reference.tick()) != t
                || reference.campaign_message() != outcome.map(|won| (2, if won { 1 } else { 2 }))
                || game.frame_finished(i) != outcome.is_some()
                || game.frame_complete(i) != (outcome == Some(true))
            {
                return Err(format!("LC3 tick {t} expected goals {:?}, enabled {:?}, AI {}, outcome {outcome:?} at {result:?} with {before:?}. Observed {actual:?}",reference.goals(),reference.enabled(),reference.enemy_ai()).into());
            }
            if previous != reference.goals() {
                writeln!(
                    stdout(),
                    "Tick {t}   LC goals {:?}   {} occupied sites   {} ED buildings",
                    reference.goals(),
                    before.occupied.count_ones(),
                    before.ed_buildings
                )?;
                checkpoint = true;
            }
            if !combat && !world.shots().is_empty() {
                combat = true;
                checkpoint = true;
                writeln!(stdout(), "Tick {t}   First exchange of fire")?;
            }
            before = observations(world, &sites);
        }
        if checkpoint || game.finished() {
            // Keep the ECO running uninterrupted across each Rust restore.
            let saved = game.save();
            game = Session::restore(game.world().land().clone(), &saved)?;
            if game.save() != saved {
                return Err(
                    format!("LC3 checkpoint changed at tick {}", game.world().tick()).into(),
                );
            }
            game.capture_frames();
        }
    }
    let t = reference
        .result_tick()
        .ok_or("LC3 demonstration did not end by tick 80000")?;
    if !combat {
        return Err("LC3 demonstration did not exercise combat".into());
    }
    let cash = game.world().credits(LC);
    if reference.finish(cash)? != [3, i32::try_from(cash)?, 0, 0] {
        return Err("unexpected LC3 payout".into());
    }
    let result = if reference.outcome() == Some(true) {
        "victory"
    } else {
        "defeat"
    };
    writeln!(
        stdout(),
        "LC3 {result} at tick {t}. Goals, site checks and campaign result matched."
    )?;
    writeln!(stdout(), "Script forwarded {cash} credits")?;
    Ok(())
}

#[test]
#[ignore = "release only, set MOON_WD to local WDFiles"]
fn installed_verify_lc3() {
    verify_lc3(Path::new(&std::env::var_os("MOON_WD").unwrap())).unwrap();
}
