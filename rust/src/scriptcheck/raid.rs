//! Differential test of the surface simulation against LS_ED_M01 and LS_ED_M02. Observe
//! each tick after committed orders (including costs), before unit actions.
use super::{Archive, Player, Result, automatic_orders, local_turn};
use crate::{Command, Objective, Pos, Session};
use moon2510::eco::{
    ed_mission::{EdMission, Effects, Inputs},
    ed1::Raid,
    ed2::Assault,
};
use moon2510::mission::Location;
use moon2510::world::World;
use std::io::{Write, stdout};
use std::path::Path;

const ED: Player = Player(1);
const ENEMY: Player = Player(0);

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

fn effects_match(
    effects: &Effects,
    before: &World,
    after: &World,
    funds: [u32; 2],
    objective: Objective,
) -> Result<()> {
    let enemy_slot = if before.ed1() { 3 } else { 1 };
    let tick = after.tick();
    if after.random_state() != effects.random.unwrap_or(before.random_state()) {
        return Err(format!("ED random state diverged at tick {tick}").into());
    }
    for &point in &effects.show {
        if !after.explored(ED, pos(point)) {
            return Err(format!("ED missing map reveal at tick {tick}").into());
        }
    }
    if effects.clear_human && after.units().any(|u| u.player() == ED) {
        return Err(format!("ED evacuation failed at tick {tick}").into());
    }
    // Startup units were placed by deployment before the first turn.
    if tick == 1 {
        if effects.funding.get(&2) != Some(&funds[0])
            || effects.funding.get(&enemy_slot) != Some(&funds[1])
        {
            return Err("ED funding mismatch".into());
        }
        for spawn in &effects.spawns {
            if !before
                .units()
                .any(|u| u.player() == ED && u.pos() == pos(spawn.at))
            {
                return Err("missing ED initial arrival".into());
            }
        }
        return Ok(());
    }
    if !effects.funding.is_empty() {
        return Err(format!("unexpected ED funding at tick {tick}").into());
    }
    // Human factory deliveries are independent of script requests.
    let mut arrivals = after
        .units()
        .filter(|u| (u.player() == ENEMY || u.is_builder()) && before.unit(u.id()).is_none());
    for (i, request) in effects.spawns.iter().enumerate() {
        if effects.failed.contains(&i) {
            continue;
        }
        let unit = arrivals
            .next()
            .ok_or_else(|| format!("missing ED arrival at tick {tick}"))?;
        let owner_and_order = match (request.player, effects.attack) {
            (2, None) => unit.player() == ED && unit.is_builder(),
            (slot, Some(target)) if slot == enemy_slot => {
                unit.player() == ENEMY
                    && unit.command()
                        == Some(Command::Move {
                            unit: unit.id(),
                            to: pos(target),
                        })
            }
            _ => false,
        };
        let placement = match objective {
            // The first mission searches eight tiles before one move.
            Objective::Ed1(_) => {
                unit.pos().x.abs_diff(request.at.x) <= 9 && unit.pos().y.abs_diff(request.at.y) <= 9
            }
            // The second mission starts offshore. A surface proxy searches
            // all the way to shore, so check the origin and landing separately.
            Objective::Ed2(m) => {
                m.point(5) == Some(pos(request.at))
                    && after.standable(unit.pos())
                    && unit.is_aircraft() == request.hull.eq_ignore_ascii_case("UCSUA13")
            }
            _ => false,
        };
        if !owner_and_order || !placement {
            return Err(format!("wrong ED arrival at tick {tick}").into());
        }
    }
    if arrivals.next().is_some() {
        return Err(format!("unexpected ED arrival at tick {tick}").into());
    }
    Ok(())
}

pub(crate) fn assault(dir: &Path) -> Result<()> {
    let data = Archive::open(dir)?;
    let (mission, land) = data.mission("!ds_edmission2")?;
    let script = data.script("ls_ed_m02")?;
    let params = data.parameters()?;
    let mut reference = Assault::new(&script, &mission, &params)?;
    let mut game = Session::ed2(land, &mission, &params, &data, 12)?.with_fog()?;
    compare(&mut game, &mut reference, false)?;
    let [3, amount, 0, 0] = reference.finish(game.world().credits(ED))? else {
        return Err("unexpected ED2 payout".into());
    };
    writeln!(stdout(), "Script forwarded {amount} credits")?;
    Ok(())
}

pub(crate) fn raid(dir: &Path) -> Result<()> {
    run_raid(dir, false)
}

fn run_raid(dir: &Path, wait_for_wave: bool) -> Result<()> {
    let data = Archive::open(dir)?;
    let (mission, land) = data.mission("!ds_edmission1")?;
    let script = data.script("ls_ed_m01")?;
    let mut reference = Raid::new(&script, &mission)?;
    let mut game = Session::ed1(land, &mission, &data.parameters()?, &data, 12)?.with_fog()?;
    compare(&mut game, &mut reference, wait_for_wave)?;
    let [3, amount @ 10_000, 0, 0] = reference.finish()? else {
        return Err("unexpected ED1 payout".into());
    };
    writeln!(stdout(), "Script forwarded {amount} credits")?;
    Ok(())
}

fn compare<const N: usize>(
    game: &mut Session,
    reference: &mut EdMission<'_, N>,
    wait_for_wave: bool,
) -> Result<()> {
    let slot = reference.number();
    let surface = if slot == 2 {
        crate::Surface::Ed2
    } else {
        crate::Surface::Ed1
    };
    let limit = u64::from(surface.turns()) * moon2510::session::TICKS_PER_TURN as u64;
    let funds = [game.world().credits(ED), game.world().credits(ENEMY)];
    let mut ai = false;
    let mut result = None;
    let mut waves = 0;
    let mut contact = None;
    let mut harvest_delayed = false;
    let mut evacuated = false;
    game.capture_frames();
    while !game.finished() && game.world().tick() < limit {
        let mut orders = automatic_orders(game, ED);
        // Hold the carriers until combat. When the first one is ready,
        // recall the assault force from the cleared LC base to defend
        // the new mining site while the carriers remain parked.
        if wait_for_wave && contact.is_none() {
            let count = orders.len();
            orders.retain(|c| !matches!(c, Command::Harvest { .. }));
            if !harvest_delayed && orders.len() != count {
                let Objective::Ed1(m) = game.objective() else {
                    return Err("delayed harvest requires ED1".into());
                };
                let defenders = game
                    .world()
                    .units()
                    .filter(|u| u.player() == ED && u.weapon_damage().is_some())
                    .map(|u| u.id())
                    .collect::<Vec<_>>();
                orders.extend(moon2510::skirmish::formation(
                    game.world(),
                    ED,
                    &defenders,
                    m.base(),
                ));
                harvest_delayed = true;
            }
        }
        let turn = local_turn(game, ED, orders)?;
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
            let actual = game.frame_objective(i);
            let goals = reference.goals();
            let effects = reference.step(observe(before))?;
            effects_match(&effects, before, after, funds, actual)?;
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
            let (goals_match, ai_on, period, decision, at) = match actual {
                Objective::Ed1(m) if slot == 1 => (
                    m.goals().as_slice() == reference.goals()
                        && m.enabled().as_slice() == reference.enabled(),
                    m.enemy_ai(),
                    m.wave_period(),
                    m.outcome(),
                    m.result_tick(),
                ),
                Objective::Ed2(m) if slot == 2 => (
                    m.goals().as_slice() == reference.goals()
                        && m.enabled().as_slice() == reference.enabled(),
                    m.enemy_ai(),
                    m.wave_period(),
                    m.outcome(),
                    m.result_tick(),
                ),
                _ => return Err(format!("missing ED{slot} objective").into()),
            };
            let message = decision.map(|won| (slot, if won { 1 } else { 2 }));
            if !goals_match
                || ai_on != ai
                || period != u64::from(reference.wave_period())
                || decision != outcome
                || at != result
                || reference.campaign_message() != message
                || game.frame_finished(i) != outcome.is_some()
                || game.frame_complete(i) != (outcome == Some(true))
            {
                return Err(format!(
                    "ED{slot} tick {t} expected goals {:?}, enabled {:?}, outcome {outcome:?}, AI {ai}, timers {:?}, message {:?}. Observed {actual:?}",
                    reference.goals(), reference.enabled(), reference.timers(), reference.campaign_message()
                ).into());
            }
            if effects.attack.is_some() {
                waves += 1;
                writeln!(
                    stdout(),
                    "Tick {t}   Wave {waves} with {} arrivals and {} failed requests",
                    effects.spawns.len() - effects.failed.len(),
                    effects.failed.len()
                )?;
            }
            if waves > 0 && contact.is_none() && !after.shots().is_empty() {
                contact = Some(t);
                writeln!(stdout(), "Tick {t}   First shots after reinforcements")?;
            }
            if effects.clear_human {
                evacuated = true;
                writeln!(stdout(), "Tick {t}   ED evacuation")?;
            }
            if goals != reference.goals() {
                writeln!(
                    stdout(),
                    "Tick {t}   ED{slot} goals {:?}   {} credits",
                    reference.goals(),
                    before.credits(ED)
                )?;
            }
        }
    }
    let t = result.ok_or_else(|| format!("ED{slot} demonstration did not end by tick {limit}"))?;
    if wait_for_wave
        && (!harvest_delayed
            || waves == 0
            || contact.is_none()
            || !evacuated
            || reference.outcome() != Some(true))
    {
        return Err("ED1 did not cover delayed harvest, combat and evacuation".into());
    }
    let outcome = if reference.outcome() == Some(true) {
        "victory"
    } else {
        "defeat"
    };
    writeln!(
        stdout(),
        "ED{slot} {outcome} at tick {t}. Goals, {waves} waves and campaign result matched."
    )?;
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
    run_raid(Path::new(&std::env::var_os("MOON_WD").unwrap()), true).unwrap();
}

#[test]
#[ignore = "release only, set MOON_WD to local WDFiles"]
fn installed_verify_assault() {
    assault(Path::new(&std::env::var_os("MOON_WD").unwrap())).unwrap();
}
