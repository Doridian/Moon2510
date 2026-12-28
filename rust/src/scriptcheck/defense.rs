//! Drive the installed UCS2 script from the same pre-action counts and
//! post-action vehicle loss events as the deterministic surface game.
use crate::{
    Archive, Command, Objective, Player, Pos, Result, Session, automatic_orders, local_turn,
};
use moon2510::eco::ucs2::{Defense, Order, Request};
use moon2510::mission::Layer;
use moon2510::world::{Unit, World};
use std::path::Path;

const HUMAN: Player = Player(1);
const ENEMY: Player = Player(0);

fn arrivals<'a>(
    tick: u64,
    requests: &[Request],
    units: impl Iterator<Item = &'a Unit>,
) -> Result<()> {
    let surface = requests
        .iter()
        .filter(|r| r.spawn.at.layer == Layer::Surface);
    let count = surface.clone().count();
    let tunnel = requests.len() - count;
    if tunnel != if tick == 25_000 { 6 } else { 0 } {
        return Err(format!("unexpected UCS2 tunnel wave at tick {tick}: {tunnel}").into());
    }
    if tunnel > 0 {
        println!("Tick {tick}   {tunnel} tunnel requests excluded from surface simulation");
    }
    let actual: Vec<_> = units.collect();
    if count != actual.len() {
        return Err(format!(
            "UCS2 tick {tick} expected {count} arrivals, got {}",
            actual.len()
        )
        .into());
    }
    for (request, unit) in surface.zip(actual) {
        let at = request.spawn.at;
        let owner = if request.spawn.player == 1 {
            HUMAN
        } else {
            ENEMY
        };
        let order = match request.order {
            None => None,
            Some(Order::Move(p)) if p.layer == Layer::Surface => Some(Command::Move {
                unit: unit.id(),
                to: Pos { x: p.x, y: p.y },
            }),
            _ => return Err(format!("unsupported UCS2 surface order at tick {tick}").into()),
        };
        // Placement searches eight tiles around the scripted point. Later
        // waves have already moved up to one tile when captured.
        let radius = if tick == 1 { 8 } else { 9 };
        if unit.player() != owner
            || unit.building().is_some()
            || unit.pos().x.abs_diff(at.x) > radius
            || unit.pos().y.abs_diff(at.y) > radius
            || unit.command() != order
        {
            return Err(format!(
                "UCS2 arrival mismatch for #{} at tick {tick}",
                unit.id().get()
            )
            .into());
        }
    }
    if count > 0 {
        println!("Tick {tick}   {count} surface arrivals matched");
    }
    Ok(())
}

pub(crate) fn verify(dir: &Path) -> Result<()> {
    let data = Archive::open(dir)?;
    let (mission, land) = data.mission("!ds_ucsmission2")?;
    let script = data.script("ls_ucs_m02")?;
    let mut reference = Defense::new(&script, &mission)?;
    let mut game =
        Session::ucs_defense(land, &mission, &data.parameters()?, &script, 12)?.with_fog()?;
    let Objective::Defense(defense) = game.objective() else {
        return Err("missing UCS2 defense objective".into());
    };
    let tracked = defense.tracked();
    // Initial script spawns and funding are materialized at load, before
    // turn one can change their orders or spend credits.
    let initial = game.world().clone();
    let vehicles = |w: &World| {
        w.units()
            .filter(|u| u.building().is_none())
            .map(|u| (u.id(), u.player()))
            .collect::<Vec<_>>()
    };
    let mut roster = vehicles(&initial);
    let mut last_id = initial
        .units()
        .map(Unit::id)
        .max()
        .ok_or("empty UCS2 deployment")?;
    let mut enabled = false;
    let mut end = None;
    let mut losses = 0;
    let mut funds = 0;
    game.capture_frames();
    while !game.finished() && game.world().tick() < 70_000 {
        let turn = local_turn(&game, HUMAN, automatic_orders(&game, HUMAN))?;
        for (i, tick) in game.advance(turn)?.iter().enumerate() {
            let t = tick.number;
            let world = game.frame(i);
            // All human vehicles in this scenario are armed. The factory
            // can deliver a new one on the same tick another is destroyed.
            let armed = roster.iter().filter(|(_, owner)| *owner == HUMAN).count() as u32;
            let wave = reference.step(armed, roster.len() as u32 - armed)?;
            if t == 1 {
                arrivals(t, &wave, initial.units().filter(|u| u.id() >= tracked))?;
            } else {
                arrivals(
                    t,
                    &wave,
                    world
                        .units()
                        .filter(|u| u.id() > last_id && u.player() == ENEMY),
                )?;
            }
            match (t, reference.funding()) {
                (1, Some((1, amount))) if u32::try_from(amount) == Ok(initial.credits(HUMAN)) => {}
                (_, Some((3, amount))) => funds = amount.try_into()?,
                (2.., None) => {}
                _ => return Err(format!("unexpected UCS2 funding at tick {t}").into()),
            }
            if world.credits(ENEMY) != funds {
                return Err(format!("UCS2 enemy funding mismatch at tick {t}").into());
            }
            if t == 485 && roster.iter().any(|&(id, _)| id == tracked) {
                enabled = true;
            }
            for &(id, _) in &roster {
                if world.unit(id).is_none() {
                    reference.vehicle_lost(id == tracked)?;
                    losses += 1;
                }
            }
            roster = vehicles(world);
            if let Some(&(id, _)) = roster.last() {
                last_id = last_id.max(id);
            }
            let Objective::Defense(actual) = game.frame_objective(i) else {
                return Err(format!("lost UCS2 objective at tick {t}").into());
            };
            let outcome = actual.outcome();
            if outcome.is_some() {
                end.get_or_insert(t);
            }
            // A clear field wins at the first deadline poll without a
            // SetGoal call. Only the later casualty path marks goal zero.
            let goal = outcome == Some(true) && end.is_some_and(|t| t > 60_077);
            let message = outcome.map(|won| (2, if won { 1 } else { 2 }));
            if reference.enabled() != enabled
                || reference.goal() != goal
                || reference.outcome() != outcome
                || reference.campaign_message() != message
                || game.frame_finished(i) != outcome.is_some()
                || game.frame_complete(i) != (outcome == Some(true))
            {
                return Err(format!("UCS2 tick {t} script result {:?}, goal {}, message {:?}, Rust result {outcome:?}, goal {goal}, message {message:?}",
                    reference.outcome(), reference.goal(), reference.campaign_message()).into());
            }
        }
    }
    let end = end.ok_or("UCS2 demonstration did not finish by tick 70000")?;
    let result = if reference.outcome() == Some(true) {
        "victory"
    } else {
        "defeat"
    };
    println!(
        "UCS2 {result} at tick {end}. Surface waves, {losses} vehicle losses and campaign result matched"
    );
    Ok(())
}

#[test]
#[ignore = "release only, set MOON_WD to local WDFiles"]
fn installed_verify_defense() {
    verify(Path::new(&std::env::var_os("MOON_WD").unwrap())).unwrap();
}
