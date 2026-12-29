//! Compare ED4 with its installed script at each tick. Creation and loss
//! events are reconstructed independently from the two consecutive rosters.
use super::{Archive, Player, Result, automatic_orders, local_turn};
use crate::{Command, Objective, Pos, Session};
use moon2510::eco::ed4::{Effects, Inputs, Siege};
use moon2510::mission::{Layer, Location};
use moon2510::parameters::Raider;
use moon2510::world::World;
use std::io::{Write, stdout};
use std::{collections::BTreeSet, path::Path};

const ED: Player = Player(1);
const UCS: Player = Player(0);
const LIMIT: u64 = 200_000;

fn pos(at: Location) -> Pos {
    Pos { x: at.x, y: at.y }
}

fn observe(world: &World) -> Inputs {
    let mut input = Inputs {
        random: world.random_state(),
        ..Inputs::default()
    };
    for u in world.units() {
        let (side, armed) = if u.player() == ED {
            (&mut input.human, &mut input.human_armed)
        } else {
            (&mut input.enemy, &mut input.enemy_armed)
        };
        if u.building().is_some() {
            side.buildings += 1;
        } else {
            side.vehicles += 1;
            if !u.is_builder() && !u.is_carrier() && u.weapon_damage().is_some() {
                *armed += 1;
            }
        }
    }
    input
}

// Check the requested cell and then each successive ring in the order
// used by PartAi::put_on_map_near. Both ED4 profiles need more than one
// tick to move, so the first presented position is the placement itself.
pub(super) fn placement(w: &World, at: Pos, occupied: &BTreeSet<Pos>) -> Option<Pos> {
    let mut ring = vec![at];
    let mut seen = BTreeSet::from([at]);
    while !ring.is_empty() {
        let mut next = Vec::new();
        for p in ring {
            if w.standable(p) && !occupied.contains(&p) {
                return Some(p);
            }
            for (dx, dy) in [
                (1, 0),
                (-1, 0),
                (0, 1),
                (0, -1),
                (1, 1),
                (-1, 1),
                (1, -1),
                (-1, -1),
            ] {
                if let (Some(x), Some(y)) = (p.x.checked_add_signed(dx), p.y.checked_add_signed(dy))
                    && x < w.land().width()
                    && y < w.land().height()
                    && seen.insert(Pos { x, y })
                {
                    next.push(Pos { x, y });
                }
            }
        }
        ring = next;
    }
    None
}

fn arrivals(
    w: &World,
    before: Option<&World>,
    last: u32,
    effects: &Effects,
    designs: &[Raider; 2],
) -> Result<()> {
    let mut occupied = BTreeSet::new();
    if !effects.spawns.is_empty() {
        let previous = before.ok_or("missing pre-wave frame")?;
        occupied.extend(previous.units().flat_map(|u| u.reserved_tiles()));
    }
    let t = w.tick();
    let mut arrivals = w
        .units()
        .filter(|u| u.id().get() > last && u.player() == UCS);
    for (i, s) in effects.spawns.iter().enumerate() {
        let u = arrivals
            .next()
            .ok_or_else(|| format!("missing ED4 arrival {i} at tick {t}"))?;
        let profile = designs[i % 2];
        let to = pos(effects.attack.ok_or("missing ED4 wave target")?);
        // Point 7 can be both the rear arrival point and the attack
        // target. Rally orders clear at the destination, or inside the
        // screening radius once movement evaluates the local blockage grid.
        let distance = u.pos().x.abs_diff(to.x).max(u.pos().y.abs_diff(to.y));
        let ordered = match u.command() {
            None => distance <= u.range().min(4),
            Some(Command::Move { unit, to: dest }) => distance > 0 && unit == u.id() && dest == to,
            _ => false,
        };
        let placed = placement(w, pos(s.at), &occupied).ok_or("no legal ED4 arrival cell")?;
        occupied.insert(placed);
        if s.player != 1
            || s.hull != profile.hull
            || s.parts[0].as_deref() != Some(profile.gun)
            || s.parts[1].is_some()
            || s.parts[2].as_deref() != (i % 2 == 0).then_some("UCSBANNER")
            || s.parts[3].is_some()
            || s.shield != if i % 2 == 0 { 3 } else { 1 }
            || !profile.matches(u)
            || u.is_aircraft() != (i % 2 == 1)
            || u.anti_air_damage() != if i % 2 == 1 { u.weapon_damage() } else { None }
            || u.layer() != Layer::Surface
            || u.travel_ticks() <= 1
            || u.pos() != placed
            || !ordered
        {
            return Err(format!(
                "ED4 arrival {i} at tick {t} expected at {placed:?}, differs from request {s:?}, unit {} at {:?} with {:?}",
                u.id().get(),
                u.pos(),
                u.command()
            )
            .into());
        }
    }
    if arrivals.next().is_some() || !effects.failed.is_empty() {
        return Err(format!("ED4 unexpected arrivals or failed requests at tick {t}").into());
    }
    Ok(())
}

pub(crate) fn verify(dir: &Path) -> Result<()> {
    compare(dir, |game| automatic_orders(game, ED)).map(|_| ())
}

fn compare(dir: &Path, orders: impl Fn(&Session) -> Vec<Command>) -> Result<(bool, u32)> {
    let data = Archive::open(dir)?;
    let (map, land) = data.mission("!ds_edmission4")?;
    let script = data.script("ls_ed_m04")?;
    let params = data.parameters()?;
    let designs = params.ed4_raiders()?;
    let mut reference = Siege::new(&script, &map)?;
    let mut game = Session::ed4(land, &map, &params, &data, 12)?.with_fog()?;
    let Objective::Ed4(objective) = game.objective() else {
        return Err("missing ED4 objective".into());
    };
    for n in 0..10 {
        let point = map
            .point(n)
            .filter(|p| p.layer == Layer::Surface)
            .ok_or("missing ED4 surface point")?;
        if objective.point(n as usize) != Some(pos(point)) {
            return Err(format!("ED4 point {n} differs from map").into());
        }
    }
    let w = game.world();
    let funds = [w.credits(ED), w.credits(UCS)];
    let mut input = observe(w);
    let mut roster = w
        .units()
        .map(|u| (u.id(), u.building().is_some()))
        .collect::<Vec<_>>();
    let mut last = w.last_issued();
    let mut waves = 0;
    let mut target = None;
    let mut ai = false;
    let mut losses = 0;
    let mut result = None;
    writeln!(
        stdout(),
        "ED4 deployment   Vehicles / buildings   ED {} / {}   UCS {} / {}",
        input.human.vehicles,
        input.human.buildings,
        input.enemy.vehicles,
        input.enemy.buildings
    )?;
    game.capture_frames();
    while !game.finished() && game.world().tick() < LIMIT {
        let turn = local_turn(&game, ED, orders(&game))?;
        // At a turn boundary orders can reserve a construction site
        // before the script runs, so include them in the placement check.
        let first = (u64::from(reference.timers()[1]) == game.world().tick() + 1).then(|| {
            let mut initial = game.world().clone();
            for o in &turn.orders {
                let _ = initial.issue(Player(o.key.machine.0), o.command);
            }
            initial
        });
        let mut checkpoint = false;
        for (i, tick) in game.advance(turn)?.iter().enumerate() {
            let t = tick.number;
            let world = game.frame(i);
            let Objective::Ed4(actual) = game.frame_objective(i) else {
                return Err("lost ED4 objective".into());
            };
            let previous = reference.goals();
            let effects = reference.step(input)?;
            if t == 1 {
                if effects.funding.get(&2) != Some(&funds[0])
                    || effects.funding.get(&1) != Some(&funds[1])
                {
                    return Err("ED4 initial funding mismatch".into());
                }
            } else if !effects.funding.is_empty() {
                return Err(format!("unexpected ED4 funding at tick {t}").into());
            }
            for at in &effects.show {
                if !world.explored(ED, pos(*at)) {
                    return Err(format!("ED4 reveal missing at tick {t}").into());
                }
            }
            ai = effects.enemy_ai.unwrap_or(ai);
            if let Some(at) = effects.attack {
                waves += 1;
                target = Some(pos(at));
                writeln!(
                    stdout(),
                    "Tick {t}   UCS wave {waves}   {} vehicles to {},{}",
                    effects.spawns.len(),
                    at.x,
                    at.y
                )?;
                checkpoint = true;
            }
            if world.last_issued() != last || !effects.spawns.is_empty() {
                let before = i.checked_sub(1).map(|j| game.frame(j)).or(first.as_ref());
                arrivals(world, before, last, &effects, &designs)?;
            }
            let next = observe(world);
            if world.last_issued() != last || world.units().count() != roster.len() {
                for &(id, building) in &roster {
                    if world.unit(id).is_none() {
                        reference.casualty(building, next.human)?;
                        losses += 1;
                    }
                }
                roster.clear();
                roster.extend(world.units().map(|u| (u.id(), u.building().is_some())));
                last = world.last_issued();
            }
            let outcome = reference.outcome();
            if outcome.is_some() {
                result.get_or_insert(t);
            }
            if actual.goals() != reference.goals()
                || actual.enabled() != reference.enabled()
                || actual.enemy_ai() != ai
                || actual.target() != target
                || actual.reveal_timer() != reference.timers()[0]
                || actual.timer() != reference.timers()[1]
                || next.random != effects.random.unwrap_or(input.random)
                || actual.outcome() != outcome
                || actual.result_tick() != result
                || reference.campaign_message() != outcome.map(|won| (4, if won { 1 } else { 2 }))
                || game.frame_finished(i) != outcome.is_some()
                || game.frame_complete(i) != (outcome == Some(true))
            {
                return Err(format!("ED4 tick {t} expected goals {:?}, enabled {:?}, AI {ai}, timers {:?}, target {target:?}, outcome {outcome:?} at {result:?}. Observed {actual:?}",reference.goals(),reference.enabled(),reference.timers()).into());
            }
            if previous != reference.goals() {
                writeln!(stdout(), "Tick {t}   ED4 goals {:?}", reference.goals())?;
                checkpoint = true;
            }
            input = next;
        }
        if checkpoint || game.finished() {
            let saved = game.save();
            game = Session::restore(game.world().land().clone(), &saved)?;
            if game.save() != saved {
                return Err(
                    format!("ED4 checkpoint changed at tick {}", game.world().tick()).into(),
                );
            }
            game.capture_frames();
        }
    }
    let at = result.ok_or_else(|| format!("ED4 demonstration did not end by tick {LIMIT}"))?;
    let cash = game.world().credits(ED);
    if reference.finish(cash)? != [3, i32::try_from(cash)?, 0, 0] {
        return Err("ED4 payout mismatch".into());
    }
    let label = if reference.outcome() == Some(true) {
        "victory"
    } else {
        "defeat"
    };
    writeln!(
        stdout(),
        "ED4 {label} at tick {at}. Goals, {waves} waves, {losses} losses and campaign result matched. Script forwarded {cash} credits"
    )?;
    Ok((reference.outcome() == Some(true), waves))
}

#[test]
#[ignore = "release only, set MOON_WD to local WDFiles"]
fn installed_verify_ed4() {
    verify(Path::new(&std::env::var_os("MOON_WD").unwrap())).unwrap();
}

// Reach eight buildings early without producing any armed units. This
// exercises the wave, casualty, checkpoint and defeat paths even when
// the ordinary demo razes the UCS base before the first wave.
#[test]
#[ignore = "release only, set MOON_WD to local WDFiles"]
fn installed_verify_ed4_wave() -> Result<()> {
    use moon2510::world::Building;
    let path = std::env::var_os("MOON_WD").unwrap();
    let (won, waves) = compare(Path::new(&path), |game| {
        let world = game.world();
        let mut own = world.units().filter(|u| u.player() == ED);
        let Some(u) = own.find(|u| u.is_builder()) else {
            return vec![];
        };
        if world
            .units()
            .filter(|u| u.player() == ED && u.building().is_some())
            .count()
            >= 8
            || world.tick() >= 3000
            || u.construction().is_some()
        {
            return vec![];
        }
        let unit = u.id();
        let building = Building::PowerPlant;
        let p = u.pos();
        for y in p.y.saturating_sub(4)..=p.y.saturating_add(4) {
            for x in p.x.saturating_sub(4)..=p.x.saturating_add(4) {
                let at = Pos { x, y };
                if world.can_place(unit, building, at) {
                    return vec![Command::Construct { unit, building, at }];
                }
            }
        }
        vec![]
    })?;
    assert!(!won && waves > 0);
    Ok(())
}
