//! Concentrate the defenders between the base and each approach. The
//! raiders retain the script's orders until they find a nearby target.
use super::{ed6, formation};
use crate::objective::Ed7;
use crate::turns::ORDERS_PER_MACHINE;
use crate::world::{Building, Command, Player, Pos, UnitId, World};

const ED: Player = Player(1);
#[cfg(test)]
const ENEMY: Player = Player(0);

#[derive(Clone, Copy, Default)]
struct Assigned {
    direct: u32,
    thermal: u32,
}

impl Assigned {
    // ED7 cannon and rocket shots bypass shields. Lasers drain them
    // before heating the hull, or damaging HP if it has no heat limit.
    fn needed(self, laser: bool, hp: u16, shield: u16, limit: Option<u16>) -> u32 {
        let mut hull = u32::from(hp).saturating_sub(self.direct);
        let charge = u32::from(shield).saturating_sub(self.thermal);
        let excess = self.thermal.saturating_sub(u32::from(shield));
        if let Some(limit) = limit {
            // Only the owner sees current heat. Assume the hull has cooled.
            let heat = u32::from(limit) + 1;
            if excess >= heat {
                return 0;
            }
            if laser && hull != 0 {
                return charge + heat - excess;
            }
        } else {
            hull = hull.saturating_sub(excess);
        }
        if laser && hull != 0 {
            charge + hull
        } else {
            hull
        }
    }
}

pub fn ed7_orders(w: &World, player: Player, m: Ed7) -> Vec<Command> {
    if !m.may_order(player) || m.outcome().is_some() {
        return vec![];
    }
    let mut commands = vec![];
    if player == ED {
        supply(w, &mut commands);
        expand(w, &mut commands);
        ed6::economy(w, &mut commands, 175);
    }
    let enemies: Vec<_> = w
        .visible_units(player)
        .filter(|u| w.hostile(player, u.player()))
        .collect();
    // After the fifth mixed wave divide the column in time to reach
    // the eastern approach. Base membership on stable IDs across losses.
    // Once split, each group must still intercept raids across its half of the base.
    // A shorter response radius leaves attackers among the power plants.
    let split = w.tick() >= 32_000;
    // On an open map a distant wave is visible as soon as it spawns.
    // Stay close enough to intercept the next raid until the final sweep.
    let pursuit = if w.fog_enabled() {
        if split { 48 } else { u32::MAX }
    } else {
        40
    };
    // Estimate the damage already committed by ready guns this turn.
    // Prefer finishing a contact over piling more shots onto a lethal volley.
    let mut assigned = std::collections::BTreeMap::<UnitId, Assigned>::new();
    let mut groups = [vec![], vec![]];
    for u in w
        .units()
        .filter(|u| u.player() == player && u.weapon_damage().is_some())
    {
        let unit = u.id();
        if super::keep_beam(u, &enemies) {
            continue;
        }
        let empty = if player == ED {
            [w.supply_empty(unit, false), w.supply_empty(unit, true)]
        } else {
            [false; 2]
        };
        // The two mounts reload independently. Estimate only shots
        // available before the next order turn.
        let ready = |air| {
            let left = if air {
                u.anti_air_reload().unwrap_or(u8::MAX)
            } else {
                u.reload_ticks()
            };
            usize::from(left) < crate::session::TICKS_PER_TURN
        };
        let laser = u.thermal_weapon();
        let target = enemies
            .iter()
            .copied()
            .filter(|e| u.can_attack(e) && !empty[usize::from(e.airborne())])
            .filter(|e| {
                u.firing_gap(e) == 0
                    || (player != ED && u.command().is_none() && u.firing_gap(e) <= 2)
                    || player == ED && (u.firing_gap(e) <= pursuit || w.tick() >= 72_000)
            })
            .min_by_key(|e| {
                let gap = u.firing_gap(e);
                if player != ED {
                    let priority = 10 * u32::from(e.building().is_none())
                        + u32::from(u.pos().distance(e.pos()));
                    return (gap, false, false, priority, e.id());
                }
                let taken = assigned.get(&e.id()).copied().unwrap_or_default();
                let needed = taken.needed(
                    laser && !e.airborne(),
                    e.hp(),
                    e.shield().map_or(0, |s| s.0),
                    e.temperature()
                        .map(|(_, limit)| limit - w.ambient_temperature(limit)),
                );
                (
                    gap,
                    needed == 0,
                    needed != 0 && !ready(e.airborne()),
                    if needed == 0 {
                        taken.direct + taken.thermal
                    } else {
                        needed
                    },
                    e.id(),
                )
            });
        if let Some(e) = target {
            if player == ED && u.firing_gap(e) == 0 && ready(e.airborne()) {
                let taken = assigned.entry(e.id()).or_default();
                // The installed AA rockets hit aircraft for 30, and each
                // of the two cannon rounds deals 12 against tanks.
                if e.airborne() {
                    taken.direct += 30;
                } else if laser {
                    taken.thermal += u32::from(u.weapon_damage().expect("ground gun"));
                } else {
                    taken.direct += 24;
                }
            }
            let order = Command::Attack {
                unit,
                target: e.id(),
            };
            if u.command() != Some(order) {
                commands.push(order);
            }
        } else if player == ED
            && let Some(Command::Attack { target, .. }) = u.command()
            && enemies
                .iter()
                .any(|e| e.id() == target && empty[usize::from(e.airborne())])
        {
            commands.push(Command::Stop { unit });
        } else if player == ED && u.command().is_none() && w.tick().is_multiple_of(100) {
            let east = split && u.id().get().is_multiple_of(2);
            if w.ed7_point(if east { 13 } else { 5 })
                .is_some_and(|p| u.pos().distance(p) > 5)
            {
                groups[usize::from(east)].push(unit);
            }
        }
    }
    for (ids, idx) in groups.iter().zip([5, 13]) {
        if !ids.is_empty()
            && let Some(to) = w.ed7_point(idx)
        {
            commands.extend(formation(w, player, ids, to));
        }
    }
    commands.truncate(ORDERS_PER_MACHINE as usize);
    commands
}

#[derive(Clone, Copy)]
struct Request {
    at: Pos,
    missing: [u16; 2],
    weight: [u16; 2],
    empty: [bool; 2],
}

// Each drop fills at most one mount per tick. A courier can continue
// serving the column while it still carries a full cannon or rocket clip.
fn supply_target(
    from: Pos,
    heading: Option<Pos>,
    payload: u16,
    depot: Option<Pos>,
    requests: &[Request],
    reserved: &[Pos],
) -> Option<Pos> {
    let refill = depot.is_some() && payload < 100;
    let mut short = false;
    let mut best = None;
    for req in requests {
        let distance = from.distance(req.at);
        if reserved.iter().any(|p| p.distance(req.at) <= 2) {
            continue;
        }
        for ((missing, empty), weight) in req.missing.into_iter().zip(req.empty).zip(req.weight) {
            short |= weight > payload;
            if missing == 0
                || weight > payload
                || (refill && weight > 0)
                || (!empty && missing < 20 && distance > 2)
            {
                continue;
            }
            // Prefer a dry gun, then nearby large deficits. Stay on course
            // as a group moves instead of swapping targets each turn.
            let divert = heading.is_some_and(|p| p.distance(req.at) > 3);
            let score = 2 * i32::from(distance) - i32::from(missing) - 160 * i32::from(empty)
                + 40 * i32::from(divert);
            let key = (score, req.at);
            if best.is_none_or(|v| key < v) {
                best = Some(key);
            }
        }
    }
    best.map(|(_, at)| at)
        .or_else(|| depot.filter(|_| short || payload < 400))
}

fn nearest_depot(from: Pos, depots: &[(UnitId, Pos)]) -> Option<Pos> {
    depots
        .iter()
        .min_by_key(|&&(id, at)| (from.distance(at), id))
        .map(|&(_, at)| at)
}

// ED10 can use idle aircraft to scout. Reserve every assigned courier,
// including those already at a drop site or waiting for a free air slot.
pub(super) fn supply(w: &World, commands: &mut Vec<Command>) -> Vec<UnitId> {
    let mut requests = Vec::new();
    let mut couriers = Vec::new();
    for u in w.units().filter(|u| u.player() == ED) {
        let id = u.id();
        if let Some(payload) = w.supply_payload(id) {
            couriers.push((u, payload));
        } else if let Some(missing) = w.supply_stock(id)
            && missing != [0; 2]
        {
            requests.push(Request {
                at: u.pos(),
                missing,
                weight: [false, true].map(|air| w.supply_load_weight(id, air).unwrap_or_default()),
                empty: [w.supply_empty(id, false), w.supply_empty(id, true)],
            });
        }
    }
    let depots: Vec<_> = w
        .supply_depots()
        .into_iter()
        .filter(|&id| w.powered(id))
        .filter_map(|id| w.unit(id).map(|u| (id, u.pos())))
        .collect();
    let mut assigned = Vec::new();
    let mut reserved = Vec::new();
    for (u, payload) in couriers {
        let heading = match u.command() {
            Some(Command::Move { to, .. }) => Some(to),
            _ => None,
        };
        let depot = nearest_depot(u.pos(), &depots);
        let Some(at) = supply_target(u.pos(), heading, payload, depot, &requests, &reserved) else {
            continue;
        };
        assigned.push(u.id());
        // Multiple helicopters can return together. Keep separate air slots and
        // ignore unseen aircraft, even if an approach turns out to be blocked.
        let around = (at.y.saturating_sub(1)..=at.y.saturating_add(1)).flat_map(|y| {
            (at.x.saturating_sub(1)..=at.x.saturating_add(1)).map(move |x| Pos { x, y })
        });
        let to = std::iter::once(at).chain(around).find(|p| {
            !reserved.contains(p)
                && w.can_stand(u, *p)
                && w.visible_aircraft_at(ED, *p)
                    .is_none_or(|other| other.id() == u.id())
        });
        if let Some(to) = to {
            reserved.push(to);
            if heading != Some(to) && u.pos() != to {
                commands.push(Command::Move { unit: u.id(), to });
            }
        }
    }
    assigned
}

// The northwest deposit needs local power and a refinery before
// the idle carriers from the first two bases can work it.
fn expand(w: &World, commands: &mut Vec<Command>) {
    let Some(builder) = w.units().find(|u| u.player() == ED && u.is_builder()) else {
        return;
    };
    let Some(goal) = w.ed7_point(25) else { return };
    let unit = builder.id();
    if w.tick() > 20_000 || builder.command().is_some() || builder.construction().is_some() {
        return;
    }
    let p = builder.pos();
    if p.distance(goal) > 1 {
        commands.push(Command::Move { unit, to: goal });
        return;
    }
    for building in [Building::PowerPlant, Building::Mine, Building::Refinery] {
        if w.units().any(|u| {
            u.player() == ED && u.building() == Some(building) && u.pos().distance(goal) <= 7
        }) {
            continue;
        }
        let best = (p.y.saturating_sub(4)..=p.y.saturating_add(4))
            .flat_map(|y| {
                (p.x.saturating_sub(4)..=p.x.saturating_add(4)).map(move |x| Pos { x, y })
            })
            .filter(|&at| w.can_place(unit, building, at))
            .filter(|&at| building != Building::Mine || w.mine_deposit(at).is_some())
            .min_by_key(|at| at.distance(goal));
        if let Some(at) = best {
            commands.push(Command::Construct { unit, building, at });
        }
        break;
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::archive::Archive;
    use crate::objective::Objective;
    use crate::session::Session;
    use crate::turns::{Host, MachineId, OrderSource};
    use std::io;

    #[test]
    fn heat_and_hull_damage_have_independent_lethal_thresholds() {
        let mut volley = Assigned {
            direct: 24,
            thermal: 240,
        };
        let limit = Some(200);
        // Exactly at the limit after 40 shield points, still alive.
        assert_eq!(volley.needed(true, 100, 40, limit), 1);
        assert_eq!(volley.needed(false, 100, 40, limit), 76);
        assert_eq!(volley.needed(true, 24, 40, limit), 0);
        volley.thermal += 1;
        assert_eq!(volley.needed(false, 100, 40, limit), 0);
        assert_eq!(volley.needed(true, 100, 40, limit), 0);
    }

    #[test]
    fn laser_falls_back_to_hull_damage_after_the_shield() {
        let volley = Assigned {
            direct: 24,
            thermal: 60,
        };
        assert_eq!(volley.needed(true, 100, 80, None), 96);
        assert_eq!(volley.needed(false, 100, 80, None), 76);
        assert_eq!(volley.needed(true, 100, 40, None), 56);
        assert_eq!(volley.needed(false, 100, 40, None), 56);
    }

    #[test]
    fn couriers_choose_the_nearest_surviving_depot() {
        let west = (UnitId::new(22).unwrap(), Pos { x: 5, y: 7 });
        let east = (UnitId::new(23).unwrap(), Pos { x: 15, y: 7 });
        let depots = [east, west];
        let mid = Pos { x: 10, y: 7 };
        assert_eq!(nearest_depot(mid, &depots), Some(west.1));
        let right = Pos { x: 14, y: 8 };
        assert_eq!(nearest_depot(right, &depots), Some(east.1));
        assert_eq!(nearest_depot(right, &depots[1..]), Some(west.1));
        assert_eq!(nearest_depot(right, &[]), None);
    }

    #[test]
    fn courier_priority_and_refill() {
        let from = Pos { x: 10, y: 10 };
        let dry = Request {
            at: Pos { x: 40, y: 40 },
            missing: [0, 100],
            weight: [0, 100],
            empty: [false, true],
        };
        let low = Request {
            at: Pos { x: 11, y: 10 },
            missing: [60, 0],
            weight: [60, 0],
            empty: [false, false],
        };
        let home = Pos { x: 22, y: 10 };
        let requests = [low, dry];
        let target = |payload, reserved: &[Pos]| {
            supply_target(from, None, payload, Some(home), &requests, reserved)
        };
        assert_eq!(target(500, &[]), Some(dry.at));
        assert_eq!(target(400, &[dry.at]), Some(low.at));
        assert_eq!(target(80, &[]), Some(home));
        let light = Request {
            weight: [0, 0],
            ..dry
        };
        assert_eq!(
            supply_target(from, None, 0, Some(home), &[light], &[]),
            Some(dry.at)
        );
        let large = Request {
            weight: [450, 0],
            ..low
        };
        assert_eq!(
            supply_target(from, None, 420, Some(home), &[large], &[]),
            Some(home)
        );
        let heavy = Request {
            weight: [120, 0],
            ..low
        };
        assert_eq!(supply_target(from, None, 100, None, &[heavy], &[]), None);
        assert_eq!(
            supply_target(from, None, 80, None, &requests, &[]),
            Some(low.at)
        );
        assert_eq!(supply_target(from, None, 0, None, &requests, &[]), None);
        assert_eq!(supply_target(from, None, 500, Some(home), &[], &[]), None);
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles and run in release mode"]
    fn installed_ed7_assault() -> io::Result<()> {
        let dir = std::env::var_os("MOON_WD").unwrap();
        let data = Archive::open(std::path::Path::new(&dir))?;
        let (mission, land) = data.mission("!ds_edmission7")?;
        let params = data.parameters()?;
        for fog in [true, false] {
            let mut game = Session::ed7(land.clone(), &mission, &params, &data, 12)?;
            if fog {
                game = game.with_fog()?;
            }
            let mut prev = (false, false, false);
            while !game.finished() && game.world().tick() < 95_000 {
                let Objective::Ed7(m) = game.objective() else {
                    unreachable!()
                };
                let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
                for p in [ENEMY, ED, Player(2)] {
                    let mut source =
                        OrderSource::new(MachineId(p.0), game.next_sequences()[usize::from(p.0)])
                            .unwrap();
                    for cmd in ed7_orders(game.world(), p, m) {
                        if let Command::Attack { target, .. } = cmd {
                            assert!(
                                game.world()
                                    .visible_unit(p, game.world().unit(target).unwrap())
                            );
                        }
                        host.submit(source.issue(cmd).unwrap()).unwrap();
                    }
                }
                game.advance(host.seal().unwrap())?;
                let Objective::Ed7(m) = game.objective() else {
                    unreachable!()
                };
                let w = game.world();
                let now = (m.controls(), m.enemy_ai(), m.ucs_ai());
                if now != prev || game.finished() || w.tick().is_multiple_of(3000) {
                    eprintln!(
                        "ED7 fog={fog} t={} {now:?} armies {:?} {:?} {:?} funds {} goals {:?}",
                        w.tick(),
                        w.conquest_counts(ENEMY),
                        w.conquest_counts(ED),
                        w.conquest_counts(Player(2)),
                        w.credits(ED),
                        m.goals()
                    );
                    let checkpoint = game.save();
                    game = Session::restore(land.clone(), &checkpoint)?;
                    assert!(game.save() == checkpoint);
                    prev = now;
                }
            }
            let Objective::Ed7(m) = game.objective() else {
                unreachable!()
            };
            eprintln!("ED7 fog={fog} result at {:?}", m.result_tick());
            assert_eq!(m.outcome(), Some(true));
            assert!(game.world().conquest_counts(ED).1 > 0);
            assert!(
                game.world().conquest_counts(ENEMY).0 + game.world().conquest_counts(Player(2)).0
                    < 10
            );
        }
        Ok(())
    }
}
