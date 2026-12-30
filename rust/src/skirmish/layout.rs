//! Reserve room for the other structures before placing the first one.
//! The bot computes a plan from the current visible position each turn.
//! It issues an ordinary order to construct or move to a free work site.
use super::{Building, Pos, Unit, World};
use std::cmp::Reverse;

#[derive(Clone, Copy)]
struct Site {
    at: Pos,
    mask: u128,
    kind: Building,
}

// Every 4x4 shape touching the builder fits within four cells of it.
// A bit in this 9x9 grid represents one occupied square.
fn mask(origin: Pos, cells: impl Iterator<Item = Pos>) -> u128 {
    cells.fold(0, |bits, p| {
        let x = p.x + 4 - origin.x;
        let y = p.y + 4 - origin.y;
        bits | 1u128 << (9 * y + x)
    })
}

fn candidates(world: &World, u: &Unit, kind: Building) -> Vec<Site> {
    let p = u.pos();
    let mut sites = Vec::new();
    for y in p.y.saturating_sub(4)..=p.y + 4 {
        for x in p.x.saturating_sub(4)..=p.x + 4 {
            let at = Pos { x, y };
            if !world.can_place(u.id(), kind, at) {
                continue;
            }
            let Some(cells) = world.site_tiles(kind, at) else {
                continue;
            };
            let resources = if kind == Building::Mine {
                if world.mine_deposit(at).is_none() {
                    continue;
                }
                if world.timed_ed_economy() {
                    // Timed mines extract from the entire 7x7 square,
                    // even where a carrier could never stand.
                    world
                        .ed_deposits(at)
                        .map(|tile| u32::from(world.resources(tile)))
                        .sum()
                } else {
                    (x.saturating_sub(4)..=x + 4)
                        .flat_map(|x| (y.saturating_sub(4)..=y + 4).map(move |y| Pos { x, y }))
                        .filter(|&tile| world.standable(tile))
                        .map(|tile| u32::from(world.resources(tile)))
                        .sum()
                }
            } else {
                0u32
            };
            let cells = cells.collect::<Vec<_>>();
            let close = cells
                .iter()
                .copied()
                .filter(|&c| c.distance(p) == 1)
                .count();
            // Keep the refinery reachable from the loading bay without
            // routing empty carriers through the rest of the base.
            let distance = if kind == Building::Refinery {
                world
                    .units()
                    .find(|m| m.player() == u.player() && m.building() == Some(Building::Mine))
                    .map_or(0, |m| m.pos().distance(at))
            } else {
                0
            };
            let key = (Reverse(resources), distance, p.distance(at), close, y, x);
            let site = Site {
                kind,
                at,
                mask: mask(p, cells.into_iter()),
            };
            sites.push((key, site));
        }
    }
    sites.sort_by_key(|&(key, _)| key);
    sites.into_iter().map(|(_, site)| site).collect()
}

// One bit at the left of each row. Mask shifts at both borders so a
// path cannot wrap between opposite sides of the clearing.
const LEFT: u128 = ((1 << 81) - 1) / ((1 << 9) - 1);

fn horizontal(bits: u128) -> u128 {
    bits | (bits & !LEFT) >> 1 | (bits & !(LEFT << 8)) << 1
}

fn adjacent(bits: u128) -> u128 {
    let cols = horizontal(bits);
    cols | cols >> 9 | cols << 9
}

#[derive(Clone, Copy)]
struct Layout {
    free: u128,
    dock: u128,
    base: u128,
}
impl Layout {
    fn add(mut self, site: Site) -> Self {
        self.free &= !site.mask;
        match site.kind {
            Building::Base => self.base = adjacent(site.mask),
            Building::Mine | Building::Refinery => self.dock &= adjacent(site.mask),
            _ => (),
        }
        self
    }

    // Prefer a common loading bay for the mine and refinery, with an
    // unobstructed path out of the base. Docking allows diagonals but
    // a carrier cannot cut through a blocked corner on its way there.
    fn connected(self) -> bool {
        let mut cells = self.base & self.free;
        if self.base == 0 {
            return true;
        }
        while cells != 0 {
            if self.dock & cells != 0 {
                return true;
            }
            let next = self.free & (horizontal(cells) | cells >> 9 | cells << 9);
            if next == cells {
                return false;
            }
            cells = next;
        }
        false
    }
}

// Try the most constrained remaining building first. Each recursive
// call accounts for one of at most five buildings.
fn fits(layout: Layout, remaining: &[Vec<Site>], budget: &mut usize) -> bool {
    let Some((next, rest)) = remaining.split_first() else {
        return layout.connected();
    };
    for site in next {
        if *budget == 0 {
            return false;
        }
        *budget -= 1;
        if site.mask & layout.free == site.mask && fits(layout.add(*site), rest, budget) {
            return true;
        }
    }
    false
}

pub(super) fn placement(world: &World, builder: &Unit, building: Building) -> Option<Pos> {
    let owned = |k| {
        world
            .units()
            .filter(|u| u.player() == builder.player() && u.building() == Some(k))
            .count()
    };
    let mut future = Vec::new();
    let first = candidates(world, builder, building);
    let default = first.first()?.at;
    for kind in Building::ALL {
        if world.construction_cost(kind).is_none() || world.ed1() && kind == Building::Factory {
            continue;
        }
        let need: usize = if kind == Building::Factory && world.conquest() {
            4
        } else {
            1
        };
        let count = need.saturating_sub(owned(kind) + usize::from(kind == building));
        if count > 0 {
            let list = candidates(world, builder, kind);
            if list.is_empty() {
                continue;
            }
            future.extend(std::iter::repeat_n(list, count));
        }
    }
    future.sort_by_key(Vec::len);
    let p = builder.pos();
    let near = |at: Pos| p.distance(at) <= 4;
    let dry = (p.y.saturating_sub(4)..=p.y + 4)
        .flat_map(|y| (p.x.saturating_sub(4)..=p.x + 4).map(move |x| Pos { x, y }))
        .filter(|&pt| world.standable(pt));
    let mut layout = Layout {
        free: mask(p, dry),
        base: 0,
        dock: u128::MAX,
    };
    for unit in world.visible_units(builder.player()) {
        if unit.is_carrier() {
            continue;
        }
        let cells = mask(
            p,
            world
                .known_reservations(builder.player(), unit)
                .filter(|&pt| near(pt)),
        );
        layout.free &= !cells;
        if unit.player() == builder.player()
            && let Some(kind) = unit.building()
        {
            layout = layout.add(Site {
                at: unit.pos(),
                mask: cells,
                kind,
            });
        }
    }
    let mut budget = 30_000;
    for site in first {
        if fits(layout.add(site), &future, &mut budget) {
            return Some(site.at);
        }
    }
    Some(default)
}

/// When a wave destroys a building, its old site may be blocked by
/// fighting or the rest of the base. Find a reachable work position.
pub(super) fn relocate(world: &World, builder: &Unit, kind: Building) -> Option<Pos> {
    if !world.tick().is_multiple_of(100) {
        return None;
    }
    let movers = std::collections::BTreeMap::from([(builder.pos(), ())]);
    let positions = world.movement_regions(builder.player(), &movers);
    let can_build = |from: Pos| {
        (from.y.saturating_sub(4)..=from.y + 4).any(|y| {
            (from.x.saturating_sub(4)..=from.x + 4).any(|x| {
                let at = Pos { x, y };
                world.can_place_from(builder.id(), from, kind, at)
                    && (kind != Building::Mine || world.mine_deposit(at).is_some())
            })
        })
    };
    positions
        .into_iter()
        .flatten()
        .skip(1)
        .take(48)
        .find(|&p| can_build(p))
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn carrier_lanes_do_not_wrap_rows_or_cut_through_corners() {
        let lane = |base, dock, free| Layout { base, dock, free }.connected();
        assert!(!lane(1 << 8, 1 << 9, 3 << 8));
        assert!(!lane(1, 1 << 10, 1 | 1 << 10));
        assert!(lane(1, 1 << 10, 3 | 1 << 10));
        assert_eq!(adjacent(1), 3 | 3 << 9);
    }
}
