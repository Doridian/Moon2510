//! Observe UCS5 through its public roster and exploration history. Feed
//! losses back to the installed script after each presented action tick.
use crate::{
    Archive, Command, Objective, Player, Pos, Result, Session, automatic_orders, local_turn,
};
use moon2510::{
    eco::ucs5::{Event, Inputs, MissionRun, Order},
    mission::{Layer, Location},
    parameters::Raider,
    world::World,
};
use std::io::{Write, stdout};
use std::{
    collections::{BTreeSet, VecDeque},
    path::Path,
};

const HUMAN: Player = Player(1);
const REBELS: Player = Player(0);
const LC: Player = Player(2);

fn pos(at: Location) -> Pos {
    Pos { x: at.x, y: at.y }
}

// Test the center and four cardinal extremes in the 4x4 exploration
// grid. This also catches a script reveal reduced to a single marker.
fn revealed(world: &World, at: Location, radius: u16) -> bool {
    let edge = radius.div_ceil(4) * 4;
    let max_x = world.land().width() - 1;
    let max_y = world.land().height() - 1;
    let center = pos(at);
    [
        center,
        Pos {
            x: at.x.saturating_sub(edge),
            ..center
        },
        Pos {
            x: at.x.saturating_add(edge).min(max_x),
            ..center
        },
        Pos {
            y: at.y.saturating_sub(edge),
            ..center
        },
        Pos {
            y: at.y.saturating_add(edge).min(max_y),
            ..center
        },
    ]
    .into_iter()
    .all(|p| world.explored(HUMAN, p))
}

fn observe(w: &World, p: &[Pos; 20]) -> Inputs {
    let mut input = Inputs {
        surface_gate_explored: w.explored(HUMAN, p[0]),
        rebel_explored: std::array::from_fn(|i| w.explored(REBELS, p[i + 4])),
        ..Inputs::default()
    };
    for u in w.units() {
        match (u.player(), u.building().is_some()) {
            (HUMAN, true) => input.human.buildings += 1,
            (HUMAN, false) => input.human.vehicles += 1,
            (REBELS, true) => input.rebel_buildings += 1,
            (LC, true) => input.lc_buildings += 1,
            _ => (),
        }
    }
    input
}

// The timeout force starts on water. Walk the search in native order
// independently of world placement, considering earlier requests too.
fn placement(w: &World, at: Location, occupied: &mut BTreeSet<Pos>) -> Result<Pos> {
    let mut queue = VecDeque::from([pos(at)]);
    let mut seen = BTreeSet::from([pos(at)]);
    while let Some(p) = queue.pop_front() {
        if w.standable_on(at.layer, p) && occupied.insert(p) {
            return Ok(p);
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
                queue.push_back(Pos { x, y });
            }
        }
    }
    Err("no UCS5 placement found".into())
}

fn arrivals(
    before: &World,
    w: &World,
    events: &[Event],
    designs: [Raider; 4],
    points: &[Pos; 20],
) -> Result<usize> {
    let initial = w.tick() == 1;
    let clear = events.contains(&Event::ClearRebels);
    let mut occupied = BTreeSet::new();
    if !initial {
        occupied.extend(
            before
                .units()
                .filter(|u| u.layer() == Layer::Surface && (!clear || u.player() != REBELS))
                .flat_map(|u| u.reserved_tiles()),
        );
    }
    let mut actual = w.units().filter(|u| {
        if initial {
            u.player() == HUMAN
        } else {
            u.id().get() > before.last_issued() && (u.player() != HUMAN || u.is_builder())
        }
    });
    let mut count = 0;
    for event in events {
        let Event::Deploy(s, order) = event else {
            continue;
        };
        let u = actual.next().ok_or("missing UCS5 arrival")?;
        let at = placement(w, s.at, &mut occupied)?;
        let matches = match (s.player, order) {
            (1, Some(Order::Enter(gate))) => {
                initial
                    && u.player() == HUMAN
                    && s.hull == "UCSUHL3"
                    && pos(*gate) == points[0]
                    && pos(s.at) == points[1]
                    && s.parts[0].as_deref() == Some("UCSWBHP3")
                    && s.parts[2].as_deref()
                        == Some(if count & 2 == 0 {
                            "UCSBANNER"
                        } else {
                            "UCSWSMR1"
                        })
                    && u.command()
                        == Some(Command::Enter {
                            unit: u.id(),
                            to: pos(*gate),
                        })
            }
            (1, None) => {
                u.is_builder()
                    && u.player() == HUMAN
                    && s.hull == "UCSUBU1"
                    && s.parts.iter().all(Option::is_none)
            }
            (5, Some(Order::HoldThenMove([via, to]))) => {
                let i = count % 2;
                u.player() == REBELS
                    && [pos(*via), pos(*to)] == [points[2], points[4]]
                    && w.ucs5_arrival(u) == Some(i)
                    && designs[i].matches(u)
                    && s.hull == designs[i].hull
                    && s.parts[0].as_deref() == Some(designs[i].gun)
                    && s.parts[1].as_deref() == Some("UCSWSSP2")
                    && s.parts[2].as_deref() == Some(if i == 0 { "UCSBANNER" } else { "UCSWSMR1" })
                    && matches!(u.command(),Some(Command::Move{to:dest,..}) if dest==pos(*via)||dest==pos(*to))
            }
            (3, Some(Order::Move(to))) => {
                let i = 2 + count % 2;
                u.player() == LC
                    && w.ucs5_arrival(u) == Some(i)
                    && designs[i].matches(u)
                    && s.hull == designs[i].hull
                    && s.parts[0].as_deref() == Some(designs[i].gun)
                    && s.parts[2].as_deref() == (i == 2).then_some("LCBANNER")
                    && u.command()
                        == Some(Command::Move {
                            unit: u.id(),
                            to: pos(*to),
                        })
            }
            _ => false,
        };
        if !matches
            || u.pos() != at
            || s.shield != 3
            || s.player != 5 && s.parts[1].is_some()
            || u.layer() != s.at.layer
            || s.script.is_some()
            || s.parts[3].is_some()
        {
            return Err(format!("UCS5 tick {} arrival {count} expected {s:?} at {at:?} with {order:?}, got {} at {:?} with {:?}",w.tick(),u.id().get(),u.pos(),u.command()).into());
        }
        count += 1;
    }
    if actual.next().is_some() {
        return Err("extra UCS5 arrival".into());
    }
    Ok(count)
}

pub(crate) fn verify(dir: &Path) -> Result<()> {
    compare(dir, false, |game| automatic_orders(game, HUMAN)).map(|_| ())
}

fn compare(
    dir: &Path,
    await_intervention: bool,
    orders: impl Fn(&Session) -> Vec<Command>,
) -> Result<Option<bool>> {
    let data = Archive::open(dir)?;
    let (mission, land) = data.mission("!ds_ucsmission5")?;
    let script = data.script("ls_ucs_m05")?;
    let params = data.parameters()?;
    let designs = params.ucs5_raiders()?;
    let mut oracle = MissionRun::new(&script, &mission)?;
    let mut game = Session::ucs5(land, &mission, &params, &data, 12)?.with_fog()?;
    let Objective::Ucs5(initial) = game.objective() else {
        return Err("no UCS5 objective".into());
    };
    let mut points = [Pos { x: 0, y: 0 }; 20];
    for (index, p) in points.iter_mut().enumerate() {
        *p = pos(mission.point(index as u32).ok_or("missing UCS5 point")?);
        if initial.point(index) != Some(*p) {
            return Err("UCS5 point mismatch".into());
        }
    }
    let mut input = observe(game.world(), &points);
    let mut roster: Vec<_> = game
        .world()
        .units()
        .map(|u| (u.id(), u.building().is_some()))
        .collect();
    let mut last = game.world().last_issued();
    let mut loss = 0;
    let mut requests = 0;
    let mut result = None;
    let (mut ai, mut lc, mut mouse, mut clicks, mut clear) = (false, false, false, false, false);
    writeln!(
        stdout(),
        "UCS5 deployment   {} tunnel escorts   {} rebel buildings   {} LC buildings",
        input.human.vehicles,
        input.rebel_buildings,
        input.lc_buildings
    )?;
    game.capture_frames();
    let limit = if await_intervention { 40_000 } else { 160_000 };
    while !game.finished() && game.world().tick() < limit {
        let turn = local_turn(&game, HUMAN, orders(&game))?;
        let mut first = game.world().clone();
        if matches!(game.objective(),Objective::Ucs5(m) if m.controls()) {
            for o in &turn.orders {
                let _ = first.issue(Player(o.key.machine.0), o.command);
            }
        }
        let mut checkpoint = false;
        for (i, frame) in game.advance(turn)?.iter().enumerate() {
            let t = frame.number;
            let w = game.frame(i);
            let Objective::Ucs5(m) = game.frame_objective(i) else {
                return Err("missing UCS5 objective".into());
            };
            let previous = oracle.goals();
            let events = oracle.step(input)?;
            let mut spawn = false;
            for event in &events {
                match *event {
                    Event::Funding { slot, amount } => {
                        let player = match slot {
                            1 => HUMAN,
                            3 => LC,
                            5 => REBELS,
                            _ => return Err("unknown UCS5 account".into()),
                        };
                        if w.credits(player) != amount {
                            return Err(format!("UCS5 tick {t} funding mismatch").into());
                        }
                    }
                    Event::Ai { slot: 3, enabled } => lc = enabled,
                    Event::Ai { slot: 5, enabled } => ai = enabled,
                    Event::ClearRebels => {
                        if clear || w.units().any(|u| u.player() == REBELS) {
                            return Err(format!("UCS5 tick {t} invalid clear").into());
                        }
                        clear = true;
                    }
                    Event::ViewMouse(on) => mouse = on,
                    Event::MapClicks(on) => clicks = on,
                    Event::Reveal { at, radius } if !revealed(w, at, radius) => {
                        return Err(format!("UCS5 tick {t} missing reveal {at:?}").into());
                    }
                    Event::Deploy(..) => spawn = true,
                    _ => (),
                }
            }
            if spawn || w.last_issued() != last {
                let before = i.checked_sub(1).map_or(&first, |j| game.frame(j));
                let count = arrivals(before, w, &events, designs, &points)?;
                if count > 0 {
                    requests += count;
                    checkpoint = true;
                    writeln!(stdout(), "Tick {t}   {count} scripted arrivals")?;
                }
            }
            let next = observe(w, &points);
            if w.last_issued() != last || w.units().count() != roster.len() {
                for &(id, building) in &roster {
                    if w.unit(id).is_none() {
                        oracle.lost(building, next.human)?;
                        loss += 1;
                    }
                }
                last = w.last_issued();
                roster.clear();
                roster.extend(w.units().map(|u| (u.id(), u.building().is_some())));
            }
            let outcome = oracle.outcome();
            if outcome.is_some() {
                result.get_or_insert(t);
            }
            if m.goals() != oracle.goals()
                || m.enabled() != oracle.enabled()
                || m.controls() != mouse
                || mouse != clicks
                || m.lc_ai() != lc
                || m.enemy_ai() != ai
                || m.cleared() != clear
                || m.timers() != oracle.timers()
                || m.outcome() != outcome
                || m.result_tick() != result
                || oracle.campaign_message() != outcome.map(|won| (5, if won { 1 } else { 2 }))
                || game.frame_finished(i) != outcome.is_some()
                || game.frame_complete(i) != (outcome == Some(true))
            {
                return Err(format!("UCS5 tick {t} expected goals {:?} enabled {:?} timers {:?} AI {ai} LC {lc} controls {mouse} clear {clear} outcome {outcome:?} at {result:?}, got {m:?}",oracle.goals(),oracle.enabled(),oracle.timers()).into());
            }
            if previous != m.goals() {
                checkpoint = true;
                writeln!(stdout(), "Tick {t}   UCS5 goals {:?}", m.goals())?;
            }
            input = next;
        }
        if checkpoint || game.finished() {
            let bytes = game.save();
            game = Session::restore(game.world().land().clone(), &bytes)?;
            if game.save() != bytes {
                return Err("UCS5 checkpoint differs after restore".into());
            }
            game.capture_frames();
        }
        if await_intervention && clear && clicks && oracle.timers()[3] == 0 && requests == 47 {
            return Ok(None);
        }
    }
    if await_intervention {
        return Err(format!(
            "missing UCS5 timeout or final reveal, observed {requests} scripted units"
        )
        .into());
    }
    let t = result.ok_or_else(|| format!(
        "UCS5 still running at tick {}. Goals {:?}, human vehicles {}, human buildings {}, rebel buildings {}, LC buildings {}",
        game.world().tick(), oracle.goals(), input.human.vehicles, input.human.buildings, input.rebel_buildings, input.lc_buildings
    ))?;
    oracle.finish()?;
    let state = if oracle.outcome() == Some(true) {
        "victory"
    } else {
        "defeat"
    };
    writeln!(
        stdout(),
        "UCS5 {state} at tick {t}. Matched goals, timers, {requests} arrivals, {loss} losses and campaign result."
    )?;
    Ok(oracle.outcome())
}

#[test]
#[ignore = "release only, set MOON_WD to local WDFiles"]
fn installed_verify_ucs5() -> Result<()> {
    verify(Path::new(&std::env::var_os("MOON_WD").unwrap()))
}

#[test]
#[ignore = "release only, set MOON_WD to local WDFiles"]
fn installed_verify_ucs5_timeout() -> Result<()> {
    compare(
        Path::new(&std::env::var_os("MOON_WD").unwrap()),
        true,
        |_| vec![],
    )
    .map(|_| ())
}

#[test]
#[ignore = "release only, set MOON_WD to local WDFiles"]
fn installed_verify_ucs5_defeat() -> Result<()> {
    // Send the entire column, including the constructor, into the enemy's
    // defenses. Never construct a building, fire back or withdraw.
    let dir = std::env::var_os("MOON_WD").unwrap();
    let outcome = compare(Path::new(&dir), false, |game| {
        let Objective::Ucs5(m) = game.objective() else {
            unreachable!()
        };
        if !m.controls() || !game.world().tick().is_multiple_of(500) {
            return vec![];
        }
        let at = m.point(if m.cleared() { 4 } else { 16 }).unwrap();
        let mut orders = game
            .world()
            .units()
            .filter(|u| u.player() == HUMAN && u.layer() == Layer::Tunnel)
            .map(|u| Command::Enter {
                unit: u.id(),
                to: m.gate(),
            })
            .collect::<Vec<_>>();
        let column = game
            .world()
            .units()
            .filter(|u| u.player() == HUMAN && u.layer() == Layer::Surface)
            .map(|u| u.id())
            .collect::<Vec<_>>();
        orders.extend(moon2510::skirmish::formation(
            game.world(),
            HUMAN,
            &column,
            at,
        ));
        orders
    })?;
    assert_eq!(outcome, Some(false));
    Ok(())
}
