//! Differential test of the surface simulation against LS_ED_M01. Observe
//! each tick after committed orders (including costs), before unit actions.
use super::{Archive, Player, Result, automatic_orders, local_turn};
use crate::{Command, Objective, Pos, Session};
use moon2510::eco::ed1::{Effects, Inputs, Raid};
use moon2510::mission::Location;
use moon2510::world::World;
use std::path::Path;

const ED: Player = Player(1);
const LC: Player = Player(0);

fn observe(w: &World) -> Inputs {
    let mut inputs = Inputs {
        cash: w.credits(ED),
        random: w.random_state(),
        ..Inputs::default()
    };
    for unit in w.units() {
        let (side, armed) = if unit.player() == ED {
            (&mut inputs.human, &mut inputs.human_armed)
        } else {
            (&mut inputs.enemy, &mut inputs.enemy_armed)
        };
        if unit.building().is_some() {
            side.buildings += 1;
        } else {
            side.vehicles += 1;
            if !unit.is_builder() && !unit.is_carrier() && unit.weapon_damage().is_some() {
                *armed += 1;
            }
        }
    }
    inputs
}

fn pos(p: Location) -> Pos {
    Pos { x: p.x, y: p.y }
}

fn effects_match(effects: &Effects, before: &World, after: &World) -> Result<()> {
    let tick = after.tick();
    if after.random_state() != effects.random.unwrap_or(before.random_state()) {
        return Err(format!("ED1 random state diverged at tick {tick}").into());
    }
    for &point in &effects.show {
        if !after.explored(ED, pos(point)) {
            return Err(format!("ED1 missing map reveal at tick {tick}").into());
        }
    }
    if effects.clear_human && after.units().any(|u| u.player() == ED) {
        return Err(format!("ED1 evacuation failed at tick {tick}").into());
    }
    // Startup units were placed by deployment before the first turn.
    if tick == 1 {
        if effects.funding.get(&2) != Some(&before.credits(ED))
            || effects.funding.get(&3) != Some(&before.credits(LC))
        {
            return Err("ED1 funding mismatch".into());
        }
        for spawn in &effects.spawns {
            if !before
                .units()
                .any(|u| u.player() == ED && u.pos() == pos(spawn.at))
            {
                return Err("missing ED1 initial arrival".into());
            }
        }
        return Ok(());
    }
    if !effects.funding.is_empty() {
        return Err(format!("unexpected ED1 funding at tick {tick}").into());
    }
    // Human factory deliveries are independent of script requests.
    let mut arrivals = after
        .units()
        .filter(|u| (u.player() == LC || u.is_builder()) && before.unit(u.id()).is_none());
    for request in &effects.spawns {
        let unit = arrivals
            .next()
            .ok_or_else(|| format!("missing ED1 arrival at tick {tick}"))?;
        let owner_and_order = match (request.player, effects.attack) {
            (2, None) => unit.player() == ED && unit.is_builder(),
            (3, Some(target)) => {
                unit.player() == LC
                    && unit.command()
                        == Some(Command::Move {
                            unit: unit.id(),
                            to: pos(target),
                        })
            }
            _ => false,
        };
        // Placement may search eight tiles away before one movement step.
        if !owner_and_order
            || unit.pos().x.abs_diff(request.at.x) > 9
            || unit.pos().y.abs_diff(request.at.y) > 9
        {
            return Err(format!("wrong ED1 arrival at tick {tick}").into());
        }
    }
    if arrivals.next().is_some() {
        return Err(format!("unexpected ED1 arrival at tick {tick}").into());
    }
    Ok(())
}

pub(crate) fn raid(dir: &Path) -> Result<()> {
    compare(dir, false)
}

fn compare(dir: &Path, wait_for_wave: bool) -> Result<()> {
    let data = Archive::open(dir)?;
    let (mission, land) = data.mission("!ds_edmission1")?;
    let script = data.script("ls_ed_m01")?;
    let mut reference = Raid::new(&script, &mission)?;
    let mut game = Session::ed1(land, &mission, &data.parameters()?, &data, 12)?.with_fog()?;
    let mut ai = false;
    let mut result = None;
    let mut waves = 0;
    let mut contact = None;
    let mut evacuated = false;
    game.capture_frames();
    while !game.finished() && game.world().tick() < 40_000 {
        let mut orders = automatic_orders(&game, ED);
        // A fast economy can finish before the first reinforcement timer.
        // The installed regression delays only the player's harvest orders.
        if wait_for_wave && waves == 0 {
            orders.retain(|c| !matches!(c, Command::Harvest { .. }));
        }
        let turn = local_turn(&game, ED, orders)?;
        let mut start = game.world().clone();
        for order in &turn.orders {
            // As in Session::advance, invalid orders consume their sequence.
            let _ = start.issue(Player(order.key.machine.0), order.command);
        }
        let ticks = game.advance(turn)?;
        for (i, tick) in ticks.iter().enumerate() {
            let t = tick.number;
            let before = if i == 0 { &start } else { game.frame(i - 1) };
            let after = game.frame(i);
            let Objective::Ed1(actual) = game.frame_objective(i) else {
                return Err("missing ED1 objective".into());
            };
            let goals = reference.goals();
            let effects = reference.step(observe(before))?;
            effects_match(&effects, before, after)?;
            if let Some(on) = effects.enemy_ai {
                ai = on;
            }
            for unit in before.units().filter(|u| after.unit(u.id()).is_none()) {
                reference.lost(unit.building().is_some())?;
            }
            let outcome = reference.outcome();
            if outcome.is_some() {
                result.get_or_insert(t);
            }
            let message = actual.outcome().map(|won| (1, if won { 1 } else { 2 }));
            if actual.goals() != reference.goals()
                || actual.enabled() != reference.enabled()
                || actual.enemy_ai() != ai
                || actual.wave_period() != u64::from(reference.timers()[2])
                || actual.outcome() != outcome
                || actual.result_tick() != result
                || reference.campaign_message() != message
                || game.frame_finished(i) != outcome.is_some()
                || game.frame_complete(i) != (outcome == Some(true))
            {
                return Err(format!(
                    "ED1 tick {t} expected goals {:?}, enabled {:?}, outcome {outcome:?}, AI {ai}, timers {:?}, message {:?}. Observed {actual:?}",
                    reference.goals(), reference.enabled(), reference.timers(), reference.campaign_message()
                ).into());
            }
            if effects.attack.is_some() {
                waves += 1;
                println!(
                    "Tick {t}   LC wave {waves} with {} arrivals",
                    effects.spawns.len()
                );
            }
            if waves > 0 && contact.is_none() && !after.shots().is_empty() {
                contact = Some(t);
                println!("Tick {t}   First shots after LC reinforcements");
            }
            if effects.clear_human {
                evacuated = true;
                println!("Tick {t}   ED evacuation");
            }
            if goals != reference.goals() {
                println!(
                    "Tick {t}   ED1 goals {:?}   {} credits",
                    reference.goals(),
                    before.credits(ED)
                );
            }
        }
    }
    let t = result.ok_or("ED1 demonstration did not end by tick 40000")?;
    if wait_for_wave
        && (waves == 0 || contact.is_none() || !evacuated || reference.outcome() != Some(true))
    {
        return Err("ED1 delayed harvest did not cover combat and evacuation".into());
    }
    let [3, amount @ 10_000, 0, 0] = reference.finish()? else {
        return Err("unexpected ED1 payout".into());
    };
    let outcome = if reference.outcome() == Some(true) {
        "victory"
    } else {
        "defeat"
    };
    println!(
        "ED1 {outcome} at tick {t}. Goals, {waves} waves and campaign result matched. Script forwarded {amount} credits"
    );
    Ok(())
}

#[test]
#[ignore = "release only, set MOON_WD to local WDFiles"]
fn installed_verify_raid() {
    raid(Path::new(&std::env::var_os("MOON_WD").unwrap())).unwrap();
}

#[test]
#[ignore = "release only, set MOON_WD to local WDFiles"]
fn installed_verify_raid_with_delayed_harvest() {
    compare(Path::new(&std::env::var_os("MOON_WD").unwrap()), true).unwrap();
}
