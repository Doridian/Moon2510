//! Differential run of the LC assault. Feed the installed script pre-action
//! observations and compare the surface simulation after each committed tick.
use super::{Archive, Player, Result, automatic_orders, local_turn};
use crate::{Command, Objective, Pos, Session};
use moon2510::eco::lc2::Assault;
use moon2510::world::World;
use std::io::{Write, stdout};
use std::path::Path;

const ED: Player = Player(0);
const LC: Player = Player(1);

fn buildings(world: &World) -> [u32; 2] {
    let mut counts = [0; 2];
    for unit in world.units().filter(|u| u.is_outpost()) {
        counts[usize::from(unit.player() == ED)] += 1;
    }
    counts
}

// Attack_493 is modeled by rallying armed ED vehicles. They can finish
// the order in the same tick if already within the target's vicinity.
fn check_rally(world: &World, to: Pos) -> Result<()> {
    for unit in world
        .units()
        .filter(|u| u.player() == ED && !u.is_outpost() && u.weapon_damage().is_some())
    {
        let at = unit.pos();
        let arrived = at.x.abs_diff(to.x).max(at.y.abs_diff(to.y)) <= unit.range().min(4);
        let command = Command::Move {
            unit: unit.id(),
            to,
        };
        if unit.command() != Some(command) && !(arrived && unit.command().is_none()) {
            return Err(format!(
                "LC2 tick {} missing ED rally to {to:?} for unit {}",
                world.tick(),
                unit.id().get()
            )
            .into());
        }
    }
    Ok(())
}

pub fn verify_lc2(dir: &Path) -> Result<()> {
    let archive = Archive::open(dir)?;
    let (mission, land) = archive.mission("!ds_lcmission2")?;
    let script = archive.script("ds_lc_M0201")?;
    let mut reference = Assault::new(&script, &mission)?;
    let (game, _) = Session::lc2_with_roster(land, &mission, &archive.parameters()?, &archive, 12)?;
    let mut game = game.with_fog()?;
    let mut before = buildings(game.world());
    let mut random = game.world().random_state();
    let mut ed_cash = game.world().credits(ED);
    if game.world().credits(LC) != 0 || ed_cash != 0 {
        return Err("unexpected LC2 funding before setup".into());
    }
    let mut target = None;
    let mut attacks = 0;
    let mut combat = false;
    game.capture_frames();
    while !game.finished() && game.world().tick() < 80_000 {
        let mut checkpoint = false;
        let turn = local_turn(&game, LC, automatic_orders(&game, LC))?;
        for (i, tick) in game.advance(turn)?.iter().enumerate() {
            let t = tick.number;
            let world = game.frame(i);
            let Objective::Lc2(actual) = game.frame_objective(i) else {
                return Err("missing LC assault objective".into());
            };
            // Commands can spend LC credits but ED has no production in
            // this scenario. Neither side can place buildings or draw RNG
            // before the script gets its pre-action observations.
            let [lc, ed] = before;
            let previous = reference.goal();
            let effects = reference.step(lc, ed, ed_cash, random)?;
            if t == 1
                && (effects.funding != Some(world.credits(LC)) || effects.enemy_funding.is_none())
            {
                return Err("LC2 opening funding mismatch".into());
            }
            ed_cash = effects
                .enemy_funding
                .unwrap_or(ed_cash)
                .checked_add(effects.enemy_grant.unwrap_or_default())
                .ok_or("LC2 ED funding overflow")?;
            random = effects.random.unwrap_or(random);
            if ed_cash != world.credits(ED) || random != world.random_state() {
                return Err(format!("LC2 tick {t} expected ED credits {ed_cash} and RNG {random}, observed {} and {}",world.credits(ED),world.random_state()).into());
            }
            if let Some(p) = effects.attack {
                let to = Pos { x: p.x, y: p.y };
                check_rally(world, to)?;
                target = Some(to);
                attacks += 1;
                checkpoint = true;
                writeln!(stdout(), "Tick {t}   ED attack at {},{}", to.x, to.y)?;
            }
            if !combat && !world.shots().is_empty() {
                combat = true;
                checkpoint = true;
                writeln!(stdout(), "Tick {t}   First exchange of fire")?;
            }
            let outcome = reference.outcome();
            let result = reference.result_tick().map(u64::from);
            let expected_message = outcome.map(|won| (1, if won { 1 } else { 2 }));
            if actual.goal() != reference.goal()
                || actual.enabled() != reference.enabled()
                || actual.enemy_ai() != reference.enemy_ai()
                || actual.timer() != u64::from(reference.timer())
                || actual.target() != target
                || actual.outcome() != outcome
                || actual.result_tick() != result
                || result.is_none() && u64::from(reference.tick()) != t
                || reference.campaign_message() != expected_message
                || game.frame_finished(i) != outcome.is_some()
                || game.frame_complete(i) != (outcome == Some(true))
            {
                return Err(format!(
                    "LC2 tick {t} expected goal {}, enabled {}, AI {}, timer {}, target {target:?}, outcome {outcome:?} at {result:?}. Observed {actual:?}",
                    reference.goal(), reference.enabled(),reference.enemy_ai(),reference.timer()
                ).into());
            }
            if previous != reference.goal() {
                writeln!(
                    stdout(),
                    "Tick {t}   LC goal {}   {lc} LC buildings   {ed} ED buildings",
                    reference.goal()
                )?;
            }
            before = buildings(world);
        }
        if checkpoint || game.finished() {
            // Keep the ECO running uninterrupted across each Rust restore.
            let saved = game.save();
            game = Session::restore(game.world().land().clone(), &saved)?;
            if game.save() != saved {
                return Err(
                    format!("LC2 checkpoint changed at tick {}", game.world().tick()).into(),
                );
            }
            game.capture_frames();
        }
    }
    let t = reference
        .result_tick()
        .ok_or("LC2 demonstration did not end by tick 80000")?;
    if !combat {
        return Err("LC2 demonstration did not exercise combat".into());
    }
    let cash = game.world().credits(LC);
    if reference.finish(cash)? != [3, i32::try_from(cash)?, 0, 0] {
        return Err("unexpected LC2 payout".into());
    }
    let result = if reference.outcome() == Some(true) {
        "victory"
    } else {
        "defeat"
    };
    writeln!(
        stdout(),
        "LC2 {result} at tick {t}. Goal, {attacks} attacks and campaign result matched."
    )?;
    writeln!(stdout(), "Script forwarded {cash} credits")?;
    Ok(())
}

#[test]
#[ignore = "release only, set MOON_WD to local WDFiles"]
fn installed_verify_lc2() {
    verify_lc2(Path::new(&std::env::var_os("MOON_WD").unwrap())).unwrap();
}
