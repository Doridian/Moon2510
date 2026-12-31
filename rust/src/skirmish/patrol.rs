//! Once the playable map has been explored, the last unseen opponent can
//! still move. Revisit common landmarks without consulting hidden units.
use super::distance;
use crate::world::{Command, Domain, Player, Pos, UnitId, World};
use std::collections::{BTreeMap, BTreeSet};

pub(super) fn explored(world: &World, player: Player) -> bool {
    let land = world.land();
    let b = land.border();
    // Sample each 4x4 vision cell intersecting the playable interior.
    let blocks = |size: u16| (b / 4..(size - b).div_ceil(4)).map(|n| (n * 4).max(b));
    blocks(land.height())
        .all(|y| blocks(land.width()).all(|x| world.explored(player, Pos { x, y })))
}

pub(super) fn orders(world: &World, player: Player, scouts: &[UnitId]) -> Vec<Command> {
    if scouts.is_empty() || !world.tick().is_multiple_of(100) {
        return Vec::new();
    }
    // Sweep successive rows, reversing at each edge. A fixed loop around
    // the centre would never revisit outlying factories. Allow twelve
    // ticks per tile for a slow vehicle to cross the interior.
    let land = world.land();
    let b = land.border();
    let width = land.width() - 2 * b;
    let height = land.height() - 2 * b;
    let leg = world.tick() / (u64::from(width) * 12);
    let rows = height.div_ceil(16);
    // Two legs per row, one for each end. Start a row where the last ended.
    let row = (leg / 2 % u64::from(rows)) as u16;
    let goal = Pos {
        x: if matches!(leg % 4, 0 | 3) {
            b
        } else {
            b + width - 1
        },
        y: b + (row * 16 + 8).min(height - 1),
    };
    let mut groups = BTreeMap::new();
    for &id in scouts {
        if let Some(u) = world.unit(id) {
            groups
                .entry((u.domain(), u.airborne()))
                .or_insert_with(BTreeMap::new)
                .insert(u.pos(), id);
        }
    }

    // One connected-component pass per movement group, as for formations.
    // Keep the destinations distinct across groups so aircraft can land.
    let mut taken: BTreeSet<_> = world
        .units()
        .flat_map(|u| world.known_reservations(player, u))
        .collect();
    let mut commands = Vec::new();
    for ((domain, _), movers) in groups {
        for mut region in world.movement_regions_for(domain, player, &movers) {
            let mut ids: Vec<_> = region
                .iter()
                .filter_map(|p| movers.get(p).copied())
                .collect();
            ids.sort_unstable();
            region.retain(|p| !taken.contains(p) && (domain != Domain::Air || world.standable(*p)));
            let key = |p: &Pos| (distance(*p, goal), p.y, p.x);
            if region.len() > ids.len() {
                region.select_nth_unstable_by_key(ids.len(), key);
                region.truncate(ids.len());
            }
            region.sort_unstable_by_key(key);
            for (unit, to) in ids.into_iter().zip(region) {
                let actor = world.unit(unit).expect("patrol member");
                let cmd = Command::Move { unit, to };
                taken.insert(to);
                if actor.command() != Some(cmd)
                    && (distance(actor.pos(), goal) > distance(to, goal)
                        || actor.airborne() && !world.standable(actor.pos()))
                {
                    commands.push(cmd);
                }
            }
        }
    }
    commands
}
