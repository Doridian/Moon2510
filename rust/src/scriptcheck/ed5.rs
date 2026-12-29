//! Replay the installed ED5 script independently at each displayed tick.
//! The oracle sees only pre-action counts, exploration and occupied targets.
use super::{Archive, Player, Result, automatic_orders, ed4::placement, local_turn};
use crate::{Command, Objective, Pos, Session};
use moon2510::{
    deployment::Roster,
    eco::ed5::{Betrayal, Effects, Inputs},
    mission::{Layer, Location},
    parameters::{ED_BUILDER, Raider},
    world::World,
};
use std::io::{Write, stdout};
use std::{collections::BTreeSet, path::Path};

const HUMAN: Player = Player(1);
const ENEMY: Player = Player(0);
const ALLY: Player = Player(2);
const LIMIT: u64 = 200_000;

fn pos(p: Location) -> Pos {
    Pos { x: p.x, y: p.y }
}

fn observe(w: &World, points: &[Location; 25], contact: bool) -> Inputs {
    let mut i = Inputs {
        random: w.random_state(),
        explored: w.explored(HUMAN, pos(points[3])),
        ..Inputs::default()
    };
    if i.explored && !contact {
        for (slot, at) in i.occupied.iter_mut().zip(&points[8..18]) {
            *slot = w.unit_at(pos(*at)).is_some();
        }
    }
    for u in w.units() {
        let (side, armed) = match u.player() {
            HUMAN => (&mut i.human, &mut i.human_armed),
            ENEMY => (&mut i.enemy, &mut i.enemy_armed),
            _ => (&mut i.ally, &mut i.ally_armed),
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
    i
}

fn opening(w: &World, roster: &Roster, fx: &Effects) -> Result<()> {
    if fx.funding
        != [
            (0, w.credits(ENEMY)),
            (2, w.credits(HUMAN)),
            (7, w.credits(ALLY)),
        ]
        .into()
    {
        return Err("ED5 opening balance mismatch".into());
    }
    let mut deployed = roster.iter().filter(|(_, player, _)| *player == HUMAN);
    for s in &fx.spawns {
        let (id, _, design) = deployed.next().ok_or("missing ED5 tank")?;
        if s.player != 2
            || s.hull != design.hull
            || s.parts != design.parts
            || s.shield != 3
            || w.unit(*id)
                .is_none_or(|u| u.pos() != pos(s.at) || u.player() != HUMAN)
        {
            return Err(format!("ED5 tank {} differs from opening request", id.get()).into());
        }
    }
    if deployed.next().is_some() {
        return Err("unexpected ED5 opening vehicle".into());
    }
    Ok(())
}

fn distance(a: Pos, b: Pos) -> u16 {
    a.x.abs_diff(b.x).max(a.y.abs_diff(b.y))
}

// The builder uses the constructor placement rule, ordered by distance and
// then row within eight tiles. Reinforcements use the ED4 breadth-first rule.
fn builder_cell(w: &World, at: Pos, blocked: &BTreeSet<Pos>) -> Option<Pos> {
    (at.y.saturating_sub(8)..=at.y.saturating_add(8))
        .flat_map(|y| (at.x.saturating_sub(8)..=at.x.saturating_add(8)).map(move |x| Pos { x, y }))
        .filter(|p| w.standable(*p) && !blocked.contains(p))
        .min_by_key(|&p| (distance(p, at), p.y, p.x))
}

fn arrivals(
    w: &World,
    before: &World,
    fx: &Effects,
    points: &[Location; 25],
    profiles: &[Raider; 4],
) -> Result<()> {
    let t = w.tick();
    let mut occupied: BTreeSet<_> = before.units().flat_map(|u| u.reserved_tiles()).collect();
    let mut new = w
        .units()
        .filter(|u| u.id().get() > before.last_issued() && (u.player() != HUMAN || u.is_builder()));
    let ambush = !fx.orders.is_empty();
    for (i, s) in fx.spawns.iter().enumerate() {
        let u = new
            .next()
            .ok_or_else(|| format!("ED5 missing spawn {i} at {t}"))?;
        if s.player == 2 {
            let cell = builder_cell(w, pos(s.at), &occupied).ok_or("no open ED5 builder tile")?;
            if !u.is_builder()
                || u.player() != HUMAN
                || u.pos() != cell
                || s.hull != ED_BUILDER
                || s.shield != 3
                || s.at != points[4]
                || s.parts.iter().any(Option::is_some)
            {
                return Err(format!("ED5 constructor mismatch at tick {t}").into());
            }
            occupied.insert(cell);
            continue;
        }
        let (index, to) = if ambush {
            let (idx, via, targets) = fx.orders.get(i).ok_or("missing ED5 attack order")?;
            let first = 8 + 5 * (i % 2);
            let expected = points[first..first + 5]
                .iter()
                .copied()
                .filter(|p| before.unit_at(pos(*p)).is_some())
                .collect::<Vec<_>>();
            // The world assigns each column a rally point. Subsequent target
            // choices use local visibility and are made by the controller.
            if *idx != i
                || *via != points[5]
                || *targets != expected
                || w.ed5_ambusher(u) != Some(i)
            {
                return Err(format!("ED5 attack column mismatch at tick {t}").into());
            }
            (i % 2, pos(*via))
        } else {
            (
                [0, 2, 3][i % 3],
                pos(fx.attack.ok_or("missing ED5 offensive target")?),
            )
        };
        let design = profiles[index];
        let secondary = match index {
            0 => Some("EDBANNER"),
            2 => Some("EDWSR3"),
            _ => None,
        };
        let cell = placement(w, pos(s.at), &occupied).ok_or("no open ED5 spawn tile")?;
        occupied.insert(cell);
        let rally = match u.command() {
            Some(Command::Move { unit, to: dest }) => unit == u.id() && dest == to,
            None => distance(u.pos(), to) <= u.range().min(4),
            _ => false,
        };
        if u.player() != ENEMY
            || w.ed5_arrival(u) != Some(index)
            || u.is_aircraft() != matches!(index, 1 | 3)
            || u.anti_air_damage().is_some() != matches!(index, 1..=3)
            || s.player != 0
            || s.hull != design.hull
            || s.parts.each_ref().map(|p| p.as_deref()) != [Some(design.gun), None, secondary, None]
            || s.shield != 3
            || !design.matches(u)
            || u.pos() != cell
            || u.layer() != Layer::Surface
            || u.travel_ticks() <= 1
            || !rally
        {
            return Err(format!("ED5 arrival {i} at tick {t} expected {s:?} at {cell:?} to {to:?}, observed {} at {:?} with {:?}",u.id().get(),u.pos(),u.command()).into());
        }
    }
    if new.next().is_some() {
        return Err(format!("unexpected ED5 arrival at tick {t}").into());
    }
    Ok(())
}

pub(crate) fn verify(dir: &Path) -> Result<()> {
    compare(dir, |game| automatic_orders(game, HUMAN)).map(|_| ())
}

fn compare(dir: &Path, orders: impl Fn(&Session) -> Vec<Command>) -> Result<bool> {
    let data = Archive::open(dir)?;
    let (map, land) = data.mission("!ds_edmission5")?;
    let script = data.script("ls_ed_m05")?;
    let params = data.parameters()?;
    let profiles = params.ed5_raiders()?;
    let mut oracle = Betrayal::new(&script, &map, &params, &data)?;
    let (game, designs) = Session::ed5_with_roster(land, &map, &params, &data, 12)?;
    let mut game = game.with_fog()?;
    let Objective::Ed5(objective) = game.objective() else {
        return Err("missing ED5 objective".into());
    };
    let mut points = Vec::new();
    for n in 0..25 {
        let p = map
            .point(n)
            .filter(|p| p.layer == Layer::Surface)
            .ok_or("missing ED5 point")?;
        if objective.point(n as usize) != Some(pos(p)) {
            return Err(format!("ED5 point {n} mismatch").into());
        }
        points.push(p);
    }
    let points: [Location; 25] = points.try_into().map_err(|_| "missing ED5 coordinates")?;
    let w = game.world();
    let mut input = observe(w, &points, false);
    let mut roster = w
        .units()
        .map(|u| (u.id(), u.building().is_some()))
        .collect::<Vec<_>>();
    let mut last = w.last_issued();
    let (mut enemy_ai, mut ally_ai, mut controls) = (false, false, false);
    let (mut contact, mut switched, mut builder) = (false, false, false);
    let (mut waves, mut vehicles, mut buildings, mut simultaneous) = (0, 0, 0, 0);
    let mut target = None;
    let mut result = None;
    writeln!(
        stdout(),
        "ED5 deployment   Vehicles / buildings   Human {} / {}   Allied {} / {}   Enemy {} / {}",
        input.human.vehicles,
        input.human.buildings,
        input.ally.vehicles,
        input.ally.buildings,
        input.enemy.vehicles,
        input.enemy.buildings
    )?;
    game.capture_frames();
    while !game.finished() && game.world().tick() < LIMIT {
        let turn = local_turn(&game, HUMAN, orders(&game))?;
        // A committed build may reserve tiles before the first tick of
        // a turn. Stage orders only at possible script arrivals.
        let next = game.world().tick() + 1;
        let first =
            (!builder && input.explored || u64::from(oracle.timers()[1]) == next).then(|| {
                let mut snapshot = game.world().clone();
                for o in &turn.orders {
                    let p = Player(o.key.machine.0);
                    if matches!(game.objective(),Objective::Ed5(m) if m.may_order(p)) {
                        let _ = snapshot.issue(p, o.command);
                    }
                }
                snapshot
            });
        let mut checkpoint = false;
        for (i, tick) in game.advance(turn)?.iter().enumerate() {
            let t = tick.number;
            let world = game.frame(i);
            let Objective::Ed5(actual) = game.frame_objective(i) else {
                return Err("lost ED5 objective".into());
            };
            let previous = oracle.goals();
            let fx = oracle.step(input)?;
            if t == 1 {
                opening(world, &designs, &fx)?;
            } else {
                if !fx.funding.is_empty() {
                    return Err(format!("unexpected ED5 funds at tick {t}").into());
                }
                if !fx.spawns.is_empty() {
                    let before = i
                        .checked_sub(1)
                        .map(|j| game.frame(j))
                        .or(first.as_ref())
                        .ok_or("missing ED5 pre-arrival frame")?;
                    arrivals(world, before, &fx, &points, &profiles)?;
                    checkpoint = true;
                    if !fx.orders.is_empty() {
                        contact = true
                    }
                    if fx.spawns.iter().any(|s| s.player == 2) {
                        builder = true
                    }
                    if let Some(at) = fx.attack {
                        waves += 1;
                        target = Some(pos(at));
                    }
                    writeln!(stdout(), "Tick {t}   {} ED5 arrivals", fx.spawns.len())?;
                } else if world.last_issued() != last
                    && world
                        .units()
                        .any(|u| u.id().get() > last && (u.player() != HUMAN || u.is_builder()))
                {
                    return Err(format!("unrequested ED5 spawn at tick {t}").into());
                }
            }
            for (at, _) in &fx.show {
                if !world.explored(HUMAN, pos(*at)) {
                    return Err(format!("ED5 missing reveal at {at:?}, tick {t}").into());
                }
            }
            enemy_ai = fx.enemy_ai.unwrap_or(enemy_ai);
            ally_ai = fx.ally_ai.unwrap_or(ally_ai);
            controls = fx.controls.unwrap_or(controls);
            for &(from, to, relation) in &fx.diplomacy {
                let player = |slot| match slot {
                    0 => ENEMY,
                    2 => HUMAN,
                    _ => ALLY,
                };
                if world.hostile(player(from), player(to)) != (relation == 2) {
                    return Err(format!("ED5 diplomacy {from} -> {to} diverged at tick {t}").into());
                }
                if from == 2 && to == 0 {
                    switched = relation == 2;
                }
            }
            let next = observe(world, &points, contact);
            // Compare identities even if losses and production cancel in
            // the total. Deliver both events for a mixed volley.
            if world.last_issued() != last || world.units().count() != roster.len() {
                let mut kinds = [false; 2];
                for &(id, building) in &roster {
                    if world.unit(id).is_none() {
                        oracle.casualty(building)?;
                        kinds[usize::from(building)] = true;
                        if building {
                            buildings += 1;
                        } else {
                            vehicles += 1;
                        }
                    }
                }
                if kinds == [true, true] {
                    simultaneous += 1;
                    checkpoint = true;
                }
                roster.clear();
                roster.extend(world.units().map(|u| (u.id(), u.building().is_some())));
                last = world.last_issued();
            }
            let outcome = oracle.outcome();
            if outcome.is_some() {
                result.get_or_insert(t);
            }
            if actual.goals() != oracle.goals()
                || actual.enabled() != oracle.enabled()
                || actual.enemy_ai() != enemy_ai
                || actual.ally_ai() != ally_ai
                || actual.controls() != controls
                || actual.contact() != contact
                || world.ed5_switched() != switched
                || world.ed5_builder_granted() != builder
                || world.hostile(ENEMY, HUMAN) != switched
                || world.hostile(HUMAN, ENEMY) != switched
                || !world.hostile(ENEMY, ALLY)
                || !world.hostile(ALLY, ENEMY)
                || world.hostile(ALLY, HUMAN)
                || world.hostile(HUMAN, ALLY)
                || actual.target() != target
                || actual.timer() != oracle.timers()[1]
                || actual.reveal_timer() != oracle.timers()[0]
                || next.random != fx.random.unwrap_or(input.random)
                || actual.outcome() != outcome
                || actual.result_tick() != result
                || oracle.campaign_message() != outcome.map(|won| (5, if won { 1 } else { 2 }))
                || game.frame_finished(i) != outcome.is_some()
                || game.frame_complete(i) != (outcome == Some(true))
            {
                return Err(format!(
                    "ED5 tick {t} expected goals {:?}, enabled {:?}, timers {:?}, controls {controls}, \
                     ally AI {ally_ai}, enemy AI {enemy_ai}, switched {switched}, builder {builder}, \
                     target {target:?}, result {outcome:?} at {result:?}. Observed {actual:?}",
                    oracle.goals(), oracle.enabled(), oracle.timers()
                ).into());
            }
            if previous != oracle.goals() {
                writeln!(stdout(), "Tick {t}   ED5 goals {:?}", oracle.goals())?;
                checkpoint = true;
            }
            checkpoint |= fx.controls.is_some();
            input = next;
        }
        if checkpoint || game.finished() {
            let bytes = game.save();
            game = Session::restore(game.world().land().clone(), &bytes)?;
            if game.save() != bytes {
                return Err(
                    format!("ED5 checkpoint changed at tick {}", game.world().tick()).into(),
                );
            }
            game.capture_frames();
        }
    }
    let at = result.ok_or_else(|| format!("ED5 demonstration did not end by tick {LIMIT}"))?;
    let won = oracle.outcome() == Some(true);
    let cash = game.world().credits(HUMAN);
    if oracle.finish(cash)? != [3, i32::try_from(cash)?, 0, 0] {
        return Err("ED5 payout mismatch".into());
    }
    let status = if won { "victory" } else { "defeat" };
    writeln!(
        stdout(),
        "ED5 {status} at tick {at}. Matched goals, diplomacy, {waves} waves, {vehicles} vehicle and {buildings} building losses ({simultaneous} mixed volleys), and campaign result. Script forwarded {cash} credits"
    )?;
    Ok(won)
}

#[test]
#[ignore = "release only, set MOON_WD to local WDFiles"]
fn installed_verify_ed5() -> Result<()> {
    let path = std::env::var_os("MOON_WD").unwrap();
    assert!(compare(Path::new(&path), |game| automatic_orders(
        game, HUMAN
    ))?);
    Ok(())
}

// Scout the base but leave the defenders without relief. Check the
// scripted loss delay and the remaining ticks in the final turn.
#[test]
#[ignore = "release only, set MOON_WD to local WDFiles"]
fn installed_verify_ed5_defeat() -> Result<()> {
    let path = std::env::var_os("MOON_WD").unwrap();
    let won = compare(Path::new(&path), |game| {
        if matches!(game.objective(), Objective::Ed5(m) if !m.contact()) {
            automatic_orders(game, HUMAN)
        } else {
            Vec::new()
        }
    })?;
    assert!(!won);
    Ok(())
}
