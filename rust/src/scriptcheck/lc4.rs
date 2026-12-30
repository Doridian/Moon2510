//! Run the installed LC headquarters script independently of the match.
//! Each ECO state observes pre-combat units. Keep the interpreter alive
//! across Rust saves and feed it casualty callbacks after each battle.
use super::{Archive, Player, Result, automatic_orders, ed4::placement, local_turn};
use crate::{Command, Objective, Pos, Session};
use moon2510::{
    eco::{
        lc4::{Event, Inputs, MissionRun, Occupant, Order},
        startup::Spawn,
    },
    mission::Location,
    world::World,
};
use std::{
    collections::BTreeSet,
    io::{Write, stdout},
    path::Path,
};

const UCS: Player = Player(0);
const LC: Player = Player(1);
const ED: Player = Player(2);

fn player(slot: u8) -> Result<Player> {
    match slot {
        1 => Ok(UCS),
        2 => Ok(ED),
        3 => Ok(LC),
        _ => Err("unexpected LC4 player slot".into()),
    }
}

fn pos(at: Location) -> Pos {
    Pos { x: at.x, y: at.y }
}

fn observe(w: &World, p: &[Pos; 12]) -> Inputs {
    let mut i = Inputs {
        random: w.random_state(),
        ucs_cash: w.credits(UCS),
        buildings: [1, 2, 3, 5, 6, 7]
            .map(|n| w.unit_at(p[n]).is_some_and(|u| u.building().is_some())),
        hq: w.unit_at(p[8]).map(|u| Occupant {
            slot: match u.player() {
                UCS => 1,
                ED => 2,
                LC => 3,
                _ => 0,
            },
            building: u.building().is_some(),
        }),
        hq_explored: w.explored(LC, p[8]),
        entry_explored: w.explored(LC, p[11]),
        ..Inputs::default()
    };
    for u in w.units().filter(|u| u.player() == LC) {
        if u.building().is_some() {
            i.lc_buildings += 1;
        } else {
            i.lc_units += 1;
            if u.weapon_damage().is_some() && !u.is_builder() && !u.is_carrier() {
                i.lc_armed += 1;
            }
        }
    }
    i
}

fn in_area(p: Pos, c: Pos, r: u16) -> bool {
    // KillArea first selects 4x4 map cells, then checks anchor distance.
    let distance = |scale: u16| {
        let dx = (p.x / scale).abs_diff(c.x / scale);
        let dy = (p.y / scale).abs_diff(c.y / scale);
        dx.max(dy) + dx.min(dy) / 2
    };
    distance(4) <= r.div_ceil(4) && distance(1) <= r
}

fn profile(s: &Spawn, order: Order) -> Result<usize> {
    let gun = s.parts[0].as_deref().ok_or("LC4 arrival missing gun")?;
    match (s.hull.as_str(), gun, s.parts[2].as_deref(), s.shield, order) {
        ("UCSUA32", "UCSWAPB2", None, 0, Order::Attack(_)) => Ok(0),
        ("UCSUA32", "UCSWAPB2", None, 1, Order::Move(_)) => Ok(1),
        ("UCSUHL3", "UCSWBHP3", Some("UCSWSSP1"), 1, Order::Move(_)) => Ok(2),
        ("UCSUHL3", "UCSWBHP3", Some("UCSBANNER"), 1, Order::Move(_)) => Ok(3),
        ("UCSUHL3", "UCSWBHC2", None, 2, Order::Move(_)) => Ok(4),
        _ => Err("unexpected LC4 arrival profile".into()),
    }
}

fn check_arrivals(
    before: &World,
    w: &World,
    lz: Pos,
    mut delivery: Option<u16>,
    mut expected: u32,
) -> Result<()> {
    let t = w.tick();
    if let Some(left) = delivery {
        delivery = w.lc4_lz().map(|_| left.saturating_sub(1));
        if delivery == Some(0) {
            // The installed pad covers one tile. After movement, try
            // cardinal exits clockwise, then diagonals. A blocked
            // delivery retries at zero without a second payment.
            let next = before.last_issued() + expected + 1;
            let exit = [
                (0, -1),
                (1, 0),
                (0, 1),
                (-1, 0),
                (1, -1),
                (1, 1),
                (-1, 1),
                (-1, -1),
            ]
            .into_iter()
            .filter_map(|(dx, dy)| {
                Some(Pos {
                    x: lz.x.checked_add_signed(dx)?,
                    y: lz.y.checked_add_signed(dy)?,
                })
            })
            .find(|&at| w.standable(at) && w.unit_at(at).is_none_or(|u| u.id().get() == next));
            if let Some(at) = exit {
                if !w.unit_at(at).is_some_and(|u| {
                    u.id().get() == next
                        && u.player() == LC
                        && u.weapon_damage().is_none()
                        && w.lc4_hacker() == Some(u.id())
                        && w.lc4_arrival(u) == Some(7)
                }) {
                    return Err(format!("LC4 tick {t} missing replacement at {at:?}").into());
                }
                expected += 1;
                delivery = None;
            }
        }
    }
    if delivery != w.lc4_requisition() {
        return Err(format!("LC4 tick {t} expected replacement timer {delivery:?}").into());
    }
    if w.last_issued().checked_sub(before.last_issued()) != Some(expected) {
        return Err(format!("LC4 tick {t} expected {expected} arrivals").into());
    }
    Ok(())
}

#[derive(Default)]
struct Trace {
    ai: bool,
    mouse: bool,
    clicks: bool,
    allied: bool,
    relief: bool,
    cleared: bool,
    strikes: u32,
    timed: u32,
}

impl Trace {
    fn events(
        &mut self,
        before: &World,
        w: &World,
        events: &[Event],
        lz: Pos,
        purchase: bool,
    ) -> Result<()> {
        let t = w.tick();
        let mut rng = before.random_state();
        let mut balance = [UCS, LC, ED].map(|p| before.credits(p));
        // Player requisitions are committed before the first ECO step
        // of a turn. They are separate from the scripted relief company.
        let mut delivery = before.lc4_requisition();
        if purchase {
            balance[1] = balance[1]
                .checked_sub(800)
                .ok_or("unfunded LC4 replacement")?;
            delivery = Some(600);
        }
        let mut removed = BTreeSet::new();
        let mut arrivals = Vec::new();
        for e in events {
            match *e {
                Event::Funding { slot, amount } => balance[usize::from(player(slot)?.0)] = amount,
                Event::Grant(n) => balance[0] += n,
                Event::Random(n) => rng = n,
                Event::ViewMouse(on) => self.mouse = on,
                Event::MapClicks(on) => self.clicks = on,
                Event::EnemyAi(on) => self.ai = on,
                Event::Ally => self.allied = true,
                Event::Reveal { at, .. } => {
                    if !w.explored(LC, pos(at)) {
                        return Err(format!("LC4 tick {t} failed reveal at {at:?}").into());
                    }
                }
                Event::Kill { slot, at, radius } => {
                    let side = player(slot)?;
                    for u in before
                        .units()
                        .filter(|u| u.player() == side && in_area(u.pos(), pos(at), radius))
                    {
                        if w.unit(u.id()).is_some() {
                            return Err(
                                format!("LC4 tick {t} missed {:?} in KillArea", u.id()).into()
                            );
                        }
                        removed.insert(u.id());
                    }
                    if side == UCS && radius == 200 {
                        self.cleared = true;
                    }
                    if side == LC && radius == 12 {
                        // This delivery is a local substitute for home-base
                        // transport, outside the ECO's nine-plane formations.
                        self.relief = true;
                        for key in [5, 5, 5, 6, 6, 6, 7] {
                            arrivals.push((LC, key, lz, None));
                        }
                    }
                }
                Event::Deploy(ref spawn, order) => {
                    let key = profile(spawn, order)?;
                    if key == 0 {
                        self.strikes += 1;
                    } else {
                        self.timed += 1;
                    }
                    arrivals.push((player(spawn.player)?, key, pos(spawn.at), Some(order)));
                }
                // The opening haulers, military limit and camera sequences
                // have no corresponding orders in this static-base scenario.
                Event::Camera { .. } | Event::Route(_) | Event::MilitaryLimit(_) => {}
            }
        }
        if balance != [UCS, LC, ED].map(|p| w.credits(p)) || rng != w.random_state() {
            return Err(format!("LC4 tick {t} expected balances {balance:?} and RNG {rng}").into());
        }
        check_arrivals(before, w, lz, delivery, arrivals.len() as u32)?;
        if arrivals.is_empty() {
            return Ok(());
        }
        let mut cells = before
            .units()
            .filter(|u| !removed.contains(&u.id()))
            .flat_map(|u| u.reserved_tiles())
            .collect::<BTreeSet<_>>();
        let mut added = w.units().filter(|u| u.id().get() > before.last_issued());
        for (owner, key, origin, order) in arrivals {
            let u = added
                .next()
                .ok_or_else(|| format!("LC4 tick {t} missing arrival"))?;
            let at = placement(before, origin, &cells).ok_or("no free LC4 arrival cell")?;
            cells.insert(at);
            let valid = match order {
                Some(Order::Attack(goal)) => {
                    w.lc4_marker(u.id()) == Some(pos(goal)) && u.airborne()
                }
                Some(Order::Move(goal)) => {
                    u.command()
                        == Some(Command::Move {
                            unit: u.id(),
                            to: pos(goal),
                        })
                        && u.is_aircraft() == (key == 1)
                }
                None => {
                    u.weapon_damage().is_some() == (key != 7)
                        && u.anti_air_damage() == u.weapon_damage()
                        && (key != 7 || w.lc4_hacker() == Some(u.id()))
                }
            };
            if !valid || u.player() != owner || w.lc4_arrival(u) != Some(key) || u.pos() != at {
                return Err(format!("LC4 tick {t} expected profile {key} at {at:?} order {order:?}, observed {:?} at {:?} order {:?}",w.lc4_arrival(u),u.pos(),u.command()).into());
            }
        }
        Ok(())
    }
}

pub fn verify_lc4(dir: &Path) -> Result<()> {
    check(dir, true, true, |game| {
        local_turn(game, LC, automatic_orders(game, LC))
    })
}

fn check(
    dir: &Path,
    fog: bool,
    win: bool,
    mut orders: impl FnMut(&Session) -> Result<crate::Turn<Command>>,
) -> Result<()> {
    let data = Archive::open(dir)?;
    let (map, land) = data.mission("!ds_lcmission4")?;
    let script = data.script("ds_lc_m0401")?;
    let mut eco = MissionRun::new(&script, &map)?;
    let mut game = Session::lc4(land, &map, &data.parameters()?, &data, 12)?;
    if fog {
        game = game.with_fog()?;
    }
    let mut points = [Pos { x: 0, y: 0 }; 12];
    for (index, at) in points.iter_mut().enumerate() {
        *at = pos(map.point(index as u32).ok_or("missing LC4 point")?);
        if game.world().lc4_point(index) != Some(*at) {
            return Err("inconsistent LC4 point".into());
        }
    }
    let mut trace = Trace::default();
    game.capture_frames();
    while !game.finished() && game.world().tick() < 80_000 {
        let turn = orders(&game)?;
        let start = game.world().clone();
        let mut purchase = false;
        for o in &turn.orders {
            if let Command::Produce { unit } = o.command {
                if purchase
                    || Player(o.key.machine.0) != LC
                    || start.lc4_lz() != Some(unit)
                    || !start.lc4_can_replace()
                {
                    return Err("invalid LC4 replacement order".into());
                }
                purchase = true;
            }
        }
        let mut before = &start;
        let mut checkpoint = purchase;
        for (index, tick) in game.advance(turn)?.iter().enumerate() {
            let t = tick.number;
            let w = game.frame(index);
            let Objective::Lc4(goal) = game.frame_objective(index) else {
                return Err("missing LC4 objective".into());
            };
            let previous = (
                eco.goals(),
                eco.enabled(),
                trace.allied,
                trace.timed,
                trace.strikes,
            );
            let inputs = observe(before, &points);
            let events = eco.step(inputs)?;
            trace.events(before, w, &events, points[10], index == 0 && purchase)?;
            if before.lc4_requisition().is_some() && w.lc4_requisition().is_none() {
                checkpoint = true;
            }
            // LC4 listens to both event 11 and event 12. Report losses even
            // on a tick with new reinforcements or simultaneous casualties.
            if before.units().count() != w.units().count()
                || w.last_issued() != before.last_issued()
            {
                for u in before.units().filter(|u| w.unit(u.id()).is_none()) {
                    eco.lost(u.building().is_some())?;
                }
            }
            let result = eco.result_tick().map(u64::from);
            let outcome = eco.outcome();
            if goal.goals() != eco.goals()
                || goal.enabled() != eco.enabled()
                || goal.timers() != eco.timers()
                || goal.outcome() != outcome
                || goal.result_tick() != result
                || goal.enemy_ai() != trace.ai
                || goal.controls() != trace.mouse
                || goal.controls() != trace.clicks
                || goal.captured() != trace.allied
                || w.lc4_allied() != trace.allied
                || goal.deployed() != trace.relief
                || w.lc4_deployed() != trace.relief
                || goal.cleaned() != trace.cleared
                || result.is_none() && t != u64::from(eco.tick())
                || eco.campaign_message() != outcome.map(|won| if won { (3, 1) } else { (2, 2) })
                || game.frame_complete(index) != (outcome == Some(true))
                || game.frame_finished(index) != outcome.is_some()
            {
                return Err(format!("LC4 tick {t} expected goals {:?}, enabled {:?}, timers {:?}, AI {}, controls {}, outcome {outcome:?} at {result:?}, inputs {inputs:?}, observed {goal:?}",eco.goals(),eco.enabled(),eco.timers(),trace.ai,trace.clicks).into());
            }
            if previous
                != (
                    eco.goals(),
                    eco.enabled(),
                    trace.allied,
                    trace.timed,
                    trace.strikes,
                )
            {
                checkpoint = true;
                writeln!(
                    stdout(),
                    "Tick {t}   LC goals {:?}   {} strike aircraft   {} timed arrivals",
                    eco.goals(),
                    trace.strikes,
                    trace.timed
                )?;
            }
            before = w;
        }
        if checkpoint || game.finished() {
            let bytes = game.save();
            game = Session::restore(game.world().land().clone(), &bytes)?;
            if game.save() != bytes {
                return Err(
                    format!("LC4 checkpoint changed at tick {}", game.world().tick()).into(),
                );
            }
            game.capture_frames();
        }
    }
    let t = eco
        .result_tick()
        .ok_or("LC4 demonstration did not finish by tick 80000")?;
    let cash = game.world().credits(LC);
    if eco.finish(cash)? != [3, i32::try_from(cash)?, 0, 0] {
        return Err("unexpected LC4 payout".into());
    }
    if eco.outcome() != Some(win)
        || !trace.relief
        || trace.strikes != if win { 24 } else { 18 }
        || trace.allied != win
    {
        return Err(format!("unexpected LC4 outcome at {t} with goals {:?}", eco.goals()).into());
    }
    if !win && (eco.goals() != [1, 0, 2] || trace.timed < 6) {
        return Err("missing LC4 wave or headquarters defeat".into());
    }
    let result = if win { "victory" } else { "defeat" };
    writeln!(
        stdout(),
        "LC4 {result} at tick {t}. Goals, strikes, timers and campaign result matched. Script forwarded {cash} credits."
    )?;
    Ok(())
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::{Host, MachineId, OrderSource, Turn};

    // Leave the UCS defenders idle. Scout point 11 to trigger a ground
    // wave, then destroy the HQ instead of sending the capture specialist.
    fn destructive_turn(game: &Session) -> Result<Turn<Command>> {
        let w = game.world();
        let mut turn = Host::resume(game.next_turn(), game.next_sequences())?;
        let mut source = OrderSource::new(MachineId(LC.0), game.next_sequences()[1])?;
        let Objective::Lc4(goal) = game.objective() else {
            return Err("missing LC4 objective".into());
        };
        if goal.deployed()
            && goal.controls()
            && let Some(hq) = w.lc4_hq()
        {
            let hacker = w.lc4_hacker().ok_or("missing capture vehicle")?;
            let entry = w.lc4_point(11).unwrap();
            if !w.explored(LC, entry) && w.unit(hacker).unwrap().command().is_none() {
                turn.submit(source.issue(Command::Move {
                    unit: hacker,
                    to: entry,
                })?)?;
            }
            if w.tick() >= 12_000 {
                let army = w
                    .units()
                    .filter(|u| u.player() == LC && u.weapon_damage().is_some())
                    .collect::<Vec<_>>();
                let target = w.lc4_point(8).unwrap();
                if goal.discovered() && w.visible_unit_at(LC, target).is_some() {
                    for u in army {
                        let attack = Command::Attack {
                            unit: u.id(),
                            target: hq,
                        };
                        if u.command() != Some(attack) {
                            turn.submit(source.issue(attack)?)?;
                        }
                    }
                } else if w.tick().is_multiple_of(200) {
                    let group = army.iter().map(|u| u.id()).collect::<Vec<_>>();
                    for cmd in moon2510::skirmish::formation(w, LC, &group, target) {
                        turn.submit(source.issue(cmd)?)?;
                    }
                }
            }
        }
        Ok(turn.seal()?)
    }

    #[test]
    #[ignore = "release only, set MOON_WD to local WDFiles"]
    fn installed_verify_lc4() -> Result<()> {
        verify_lc4(Path::new(&std::env::var_os("MOON_WD").unwrap()))
    }

    #[test]
    #[ignore = "release only, set MOON_WD to local WDFiles"]
    fn installed_lc4_open_capture() -> Result<()> {
        let dir = std::env::var_os("MOON_WD").unwrap();
        check(Path::new(&dir), false, true, |game| {
            local_turn(game, LC, automatic_orders(game, LC))
        })
    }

    #[test]
    #[ignore = "release only, set MOON_WD to local WDFiles"]
    fn installed_lc4_paid_replacement() -> Result<()> {
        // Scout north of HQ without escorts. Order the replacement
        // through the regular bot, then take the HQ destruction route.
        let mut sent = false;
        let mut arrived = false;
        let dir = std::env::var_os("MOON_WD").unwrap();
        check(Path::new(&dir), true, false, |game| {
            let w = game.world();
            if w.credits(LC) == 1200 && w.lc4_hacker().is_some() {
                arrived = true;
                return destructive_turn(game);
            }
            let mut orders = Vec::new();
            if !sent && let Some(unit) = w.lc4_hacker() {
                let mut north = w.lc4_point(8).unwrap();
                north.y -= 20;
                orders = moon2510::skirmish::formation(w, LC, &[unit], north);
                sent = true;
            } else if w.lc4_can_replace() {
                orders = automatic_orders(game, LC);
                orders.retain(|c| matches!(c, Command::Produce { .. }));
            }
            local_turn(game, LC, orders)
        })?;
        assert!(sent && arrived);
        Ok(())
    }

    #[test]
    #[ignore = "release only, set MOON_WD to local WDFiles"]
    fn installed_lc4_waves_and_hq_loss() -> Result<()> {
        check(
            Path::new(&std::env::var_os("MOON_WD").unwrap()),
            true,
            false,
            destructive_turn,
        )
    }
}
