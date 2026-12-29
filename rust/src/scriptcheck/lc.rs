//! Follow the installed LC script alongside the surface defense. Observe
//! pre-action counts and RNG, then verify each committed tick's requests.
use super::{Archive, Player, Result, automatic_orders, local_turn};
use crate::{Command, Objective, Pos, Session};
use moon2510::eco::lc::{Defense, Effects};
use moon2510::mission::Location;
use moon2510::parameters::Raider;
use moon2510::world::World;
use std::io::{Write, stdout};
use std::path::Path;

const ED: Player = Player(0);
const LC: Player = Player(1);

fn pos(p: Location) -> Pos {
    Pos { x: p.x, y: p.y }
}

fn arrivals(w: &World, effects: &Effects, profiles: &[Raider], previous: u32) -> Result<()> {
    let t = w.tick();
    let mut arrivals = w
        .units()
        .filter(|u| u.player() == ED && u.id().get() > previous);
    for request in &effects.spawns {
        let unit = arrivals
            .next()
            .ok_or_else(|| format!("missing LC wave unit at tick {t}"))?;
        let profile = profiles.iter().find(|p| {
            request.hull.eq_ignore_ascii_case(p.hull)
                && request.parts[0]
                    .as_ref()
                    .is_some_and(|k| k.eq_ignore_ascii_case(p.gun))
        });
        let order = effects.attack.map(|p| Command::Move {
            unit: unit.id(),
            to: pos(p),
        });
        // Placement can search eight tiles before the first move.
        if request.player != 2
            || !profile.is_some_and(|p| p.matches(unit))
            || unit.is_aircraft() != request.hull.eq_ignore_ascii_case("EDUA11")
            || unit.pos().x.abs_diff(request.at.x) > 9
            || unit.pos().y.abs_diff(request.at.y) > 9
            || unit.command() != order
        {
            return Err(format!("LC wave mismatch for #{} at tick {t}", unit.id().get()).into());
        }
    }
    if arrivals.next().is_some() {
        return Err(format!("unexpected ED arrivals at tick {t}").into());
    }
    Ok(())
}

pub(crate) fn lc(dir: &Path) -> Result<()> {
    verify(dir, false)
}

fn verify(dir: &Path, scripted_ed: bool) -> Result<()> {
    let archive = Archive::open(dir)?;
    let (mission, land) = archive.mission("!ds_lcmission1")?;
    let script = archive.script("ds_lc_M0101")?;
    let params = archive.parameters()?;
    let profiles = params.lc_raiders()?;
    let mut reference = Defense::new(&script, &mission)?;
    let mut game = Session::lc(land, &mission, &params, &archive, 12)?.with_fog()?;
    if game.world().credits(LC) != 0 {
        return Err("unexpected funding before the LC setup tick".into());
    }
    let mut ai = false;
    let mut preferred = None;
    let mut target = None;
    let mut wave = 0;
    let mut result = None;
    let mut arrivals_total = 0;
    let mut tower_fire = None;
    let mut first_flight = None;
    // Commands can queue production but cannot spawn, destroy, or draw
    // random numbers before the script runs. The first tick of each turn
    // can therefore reuse the observed counts from the previous turn.
    let observe = |w: &World| {
        let mut centers = 0;
        let mut enemies = 0;
        for unit in w.units() {
            if unit.player() == ED {
                enemies += 1;
            } else if unit.lc_kind() == Some(12) {
                centers += 1;
            }
        }
        (centers, enemies, w.random_state(), w.last_issued())
    };
    let mut before = observe(game.world());
    game.capture_frames();
    while !game.finished() && game.world().tick() < 80_000 {
        let previous_wave = wave;
        // The controlled regression leaves ED movement entirely to the
        // mission's rally requests. LC still uses normal production and
        // combat orders. The interactive verifier runs both bots.
        let turn = if scripted_ed {
            local_turn(&game, ED, Vec::new())?
        } else {
            local_turn(&game, LC, automatic_orders(&game, LC))?
        };
        for (i, tick) in game.advance(turn)?.iter().enumerate() {
            let t = tick.number;
            let world = game.frame(i);
            let Objective::Lc(actual) = game.frame_objective(i) else {
                return Err("missing LC defense objective".into());
            };
            let (centers, enemies, random, previous) = before;
            let goals = reference.goals();
            let effects = reference.step(centers, enemies, random)?;
            arrivals(world, &effects, &profiles, previous)?;
            if first_flight.is_none() && world.units().any(|u| u.player() == ED && u.in_flight()) {
                first_flight = Some(t);
                writeln!(stdout(), "Tick {t}   ED rotorcraft reached cruising height")?;
            }
            if tower_fire.is_none()
                && world
                    .shots()
                    .iter()
                    .any(|&(from, _)| world.unit_at(from).is_some_and(|u| u.lc_kind() == Some(0)))
            {
                tower_fire = Some(t);
                writeln!(stdout(), "Tick {t}   LC base defenses opened fire")?;
            }
            before = observe(world);
            if effects.funding != (t == 1).then_some(world.credits(LC))
                || effects.random.unwrap_or(random) != world.random_state()
                || effects.clear_enemy && before.1 != 0
            {
                return Err(format!("LC funding, RNG or clear mismatch at tick {t}").into());
            }
            if let Some(on) = effects.enemy_ai {
                ai = on;
            }
            if let Some(kind) = effects.preferred_kind {
                preferred = Some(kind as i32);
            }
            if let Some(p) = effects.attack {
                target = Some(pos(p));
            }
            if let Some(n) = effects.wave {
                wave = n;
                let count = effects.spawns.len();
                arrivals_total += count;
                writeln!(stdout(), "Tick {t}   Wave {n} with {count} arrivals")?;
            }
            let outcome = reference.outcome();
            if outcome.is_some() {
                result.get_or_insert(t);
            }
            let message = outcome.map(|won| (0, if won { 1 } else { 2 }));
            if actual.goals() != reference.goals()
                || actual.enabled() != reference.enabled()
                || actual.timers() != reference.timers().map(u64::from)
                || actual.enemy_ai() != ai
                || actual.preferred_kind() != preferred
                || target.is_some_and(|p| actual.target() != p)
                || u32::from(actual.wave()) != wave
                || actual.outcome() != outcome
                || actual.result_tick() != result
                || reference.campaign_message() != message
                || game.frame_finished(i) != outcome.is_some()
                || game.frame_complete(i) != (outcome == Some(true))
            {
                return Err(format!(
                    "LC tick {t} expected goals {:?}, enabled {:?}, timers {:?}, wave {wave}, preferred {preferred:?}, target {target:?}, outcome {outcome:?}, AI {ai}. Observed {actual:?}",
                    reference.goals(), reference.enabled(), reference.timers()
                ).into());
            }
            if goals != reference.goals() {
                writeln!(
                    stdout(),
                    "Tick {t}   LC goals {:?}   {centers} research centers",
                    reference.goals()
                )?;
            }
        }
        if scripted_ed && (previous_wave != wave || result.is_some()) {
            // Resume on every reinforcement turn and after the final
            // enemy clear. The script itself continues uninterrupted.
            let saved = game.save();
            game = Session::restore(game.world().land().clone(), &saved)?;
            if game.save() != saved {
                return Err(
                    format!("LC checkpoint changed at tick {}", game.world().tick()).into(),
                );
            }
            game.capture_frames();
        }
    }
    let t = result.ok_or("LC demonstration did not end by tick 80000")?;
    if tower_fire.is_none() {
        return Err("LC demonstration did not exercise base defenses".into());
    }
    if scripted_ed && first_flight.is_none() {
        return Err("no airborne rotorcraft in LC defense".into());
    }
    if scripted_ed && (wave != 6 || arrivals_total != 288 || reference.outcome() != Some(true)) {
        return Err("LC scripted rally test missed a wave or victory".into());
    }
    let [3, cash, 0, 0] = reference.finish(game.world().credits(LC))? else {
        return Err("unexpected LC payout".into());
    };
    let outcome = if reference.outcome() == Some(true) {
        "victory"
    } else {
        "defeat"
    };
    writeln!(
        stdout(),
        "LC {outcome} at tick {t}. Goals, {wave} waves, {arrivals_total} arrivals and campaign result matched."
    )?;
    writeln!(stdout(), "Script forwarded {cash} credits")?;
    Ok(())
}

#[test]
#[ignore = "release only, set MOON_WD to local WDFiles"]
fn installed_verify_lc() {
    lc(Path::new(&std::env::var_os("MOON_WD").unwrap())).unwrap();
}

#[test]
#[ignore = "release only, set MOON_WD to local WDFiles"]
fn installed_verify_lc_with_scripted_rallies() {
    verify(Path::new(&std::env::var_os("MOON_WD").unwrap()), true).unwrap();
}
