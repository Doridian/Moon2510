//! Detect proven separations in stock ground skirmishes. Ignore units and
//! buildings as obstacles, so removing one can never reopen a missed path.
//! A narrow channel can be crossed by fire even if vehicles cannot ford it.
use super::{
    Combat, FACTORY_HP, Footprint, Layer, Pos, RANGE, World, path::DIRECTIONS, production,
    range::WeaponRange,
};
use std::collections::BTreeSet;

// Derived only from immutable terrain. Clones can share this index, but
// ownership must be recomputed after a casualty, spawn or team change.
#[derive(Debug)]
pub(super) struct Islands {
    labels: Vec<u16>,
    across: BTreeSet<(u16, u16)>,
    count: usize,
}

impl Islands {
    fn new(world: &World) -> Self {
        let land = world.land();
        let (width, height) = (land.width(), land.height());
        let mut labels = vec![0; land.points().len()];
        let mut count = 0u16;
        let mut work = Vec::new();
        let mut shore = Vec::new();
        for y in 0..height {
            for x in 0..width {
                let seed = Pos { x, y };
                if labels[world.index(seed)] != 0 || !world.standable(seed) {
                    continue;
                }
                // At most half the cells on a 256x256 checkerboard.
                count += 1;
                labels[world.index(seed)] = count;
                work.push(seed);
                while let Some(at) = work.pop() {
                    let mut edge = false;
                    // Corner cutting is forbidden, so cardinal steps suffice.
                    for &(dx, dy) in &DIRECTIONS[..4] {
                        let (Some(x), Some(y)) =
                            (at.x.checked_add_signed(dx), at.y.checked_add_signed(dy))
                        else {
                            continue;
                        };
                        let next = Pos { x, y };
                        if !world.standable(next) {
                            edge = true;
                        } else if labels[world.index(next)] == 0 {
                            labels[world.index(next)] = count;
                            work.push(next);
                        }
                    }
                    if edge {
                        shore.push(at);
                    }
                }
            }
        }
        let mut across = BTreeSet::new();
        if count > 1 {
            let gun = WeaponRange::from(RANGE as u8);
            for from in shore {
                let a = labels[world.index(from)];
                for y in from.y.saturating_sub(RANGE)..=(from.y + RANGE).min(height - 1) {
                    for x in from.x.saturating_sub(RANGE)..=(from.x + RANGE).min(width - 1) {
                        let to = Pos { x, y };
                        let b = labels[world.index(to)];
                        if b > a && gun.includes(from, to) {
                            across.insert((a, b));
                        }
                    }
                }
            }
        }
        Self {
            labels,
            across,
            count: usize::from(count),
        }
    }
}

impl World {
    /// Only single-tile factories making arena vehicles and standard
    /// arena vehicles remain. A placed product can cross a channel or
    /// shoot beyond the stock range even when no vehicles survive.
    pub fn stock_skirmish(&self) -> bool {
        self.generic_skirmish()
            && self.placed_products.is_none()
            && self.shaft.is_none()
            && self.gates.is_empty()
            && self.units().all(|u| {
                u.layer == Layer::Surface
                    && (u.arena_gun() || (u.is_factory() && u.footprint() == Footprint::SINGLE))
            })
    }

    /// A placed factory can outlive all the original vehicles and launch
    /// standard tanks. Its immutable profile still identifies a custom roster
    /// for the renderer. Without such evidence, keep using stock artwork.
    pub fn stock_skirmish_art(&self) -> bool {
        let factory = Combat {
            max_hp: FACTORY_HP,
            ..Combat::STOCK
        };
        self.stock_skirmish()
            && self
                .units()
                .filter(|u| u.is_factory())
                .all(|u| u.combat == factory && u.self_repair() == 0)
    }

    pub(super) fn separated_by_water(&self) -> bool {
        if !self.stock_skirmish() {
            return false;
        }
        let islands = self.islands.get_or_init(|| Islands::new(self));
        if islands.count <= 1 {
            return false;
        }
        let mut owners = vec![0u16; islands.count + 1];
        for u in self.units() {
            let team = self.team(u.player).unwrap_or(u.player.0);
            let mut mark = |pos| {
                let label = islands.labels[self.index(pos)];
                let sides = &mut owners[usize::from(label)];
                *sides |= 1u16 << team;
                sides.count_ones() > 1
            };
            if mark(u.pos) {
                return false;
            }
            // A factory can deploy diagonally onto a separate island.
            // Assume even a penniless factory can fund another vehicle.
            if u.is_factory()
                && production::exits(u.footprint(), u.pos)
                    .filter(|&at| self.standable(at))
                    .any(mark)
            {
                return false;
            }
        }
        !islands
            .across
            .iter()
            .any(|&(a, b)| (owners[usize::from(a)] | owners[usize::from(b)]).count_ones() > 1)
    }
}

// This is an opening advisory only. Couriers can fly into hostile fire,
// so lack of access to a base does not imply that combat is impossible.
impl World {
    /// Can we rule out even a fully promoted ground attack across the
    /// starting islands? Give every side the entire dry area containing
    /// each of its units and potential factory exits, ignoring obstacles.
    pub fn separated_placement_bases(&self) -> bool {
        use super::travel::Domain;
        if self.tick() != 0
            || !self.generic_skirmish()
            || self.placed_products.is_none()
            || self.tunnels_enabled()
            || self.script_placement
        {
            return false;
        }
        let mut reach = RANGE;
        for unit in self.units() {
            if unit.can_attack_ground() {
                if unit.domain() != Domain::Ground {
                    return false;
                }
                reach = reach.max(unit.weapon_range().at_rank(8).half_tiles().div_ceil(2));
            }
            if unit.is_factory() && !self.is_airfield(unit.id) {
                let Some(design) = self.placed_product(unit.player) else {
                    return false;
                };
                let combat = design.product.combat;
                if combat.travel.domain(Layer::Surface) != Domain::Ground {
                    return false;
                }
                if let Some(gun) = combat.weapon {
                    reach = reach.max(gun.range.at_rank(8).half_tiles().div_ceil(2));
                }
            }
        }
        let terrain = self.islands.get_or_init(|| Islands::new(self));
        if terrain.count <= 1 {
            return false;
        }
        let mut owners = vec![None; terrain.count + 1];
        for u in self.units() {
            if u.building().is_none() && u.domain() != Domain::Ground {
                continue;
            }
            let team = self.team(u.player).unwrap_or(u.player.0);
            let mut mark = |at| {
                let id = terrain.labels[self.index(at)];
                let owner = &mut owners[usize::from(id)];
                id != 0 && *owner.get_or_insert(team) == team
            };
            if !u.tiles().all(&mut mark)
                || u.is_factory()
                    && !self.is_airfield(u.id)
                    && !production::exits(u.footprint(), u.pos)
                        .filter(|&p| self.standable(p))
                        .all(mark)
            {
                return false;
            }
        }
        // Enclose all areas owned by each team in a single rectangle.
        // A gap on either axis proves separation. Overlap is inconclusive.
        let mut bounds = std::collections::BTreeMap::new();
        let width = usize::from(self.land.width());
        for (i, &id) in terrain.labels.iter().enumerate() {
            let Some(team) = owners[usize::from(id)] else {
                continue;
            };
            let x = (i % width) as u16;
            let y = (i / width) as u16;
            let (lo, hi) = bounds.entry(team).or_insert((Pos { x, y }, Pos { x, y }));
            lo.x = lo.x.min(x);
            lo.y = lo.y.min(y);
            hi.x = hi.x.max(x);
            hi.y = hi.y.max(y);
        }
        bounds.len() > 1
            && bounds.iter().all(|(&a, &(lo, hi))| {
                bounds.iter().all(|(&b, &(start, end))| {
                    a >= b
                        || lo.x > end.x + reach
                        || start.x > hi.x + reach
                        || lo.y > end.y + reach
                        || start.y > hi.y + reach
                })
            })
    }
}

#[cfg(test)]
mod tests {
    use crate::world::*;

    #[test]
    fn stock_art_ignores_factory_damage_but_checks_innate_repair() {
        let game = crate::skirmish::start(Land::arena(), None, 12).unwrap();
        let mut w = game.world().clone();
        let id = w.units().find(|u| u.is_factory()).unwrap().id();
        w.set_initial_hp(id, 50).unwrap();
        assert!(w.stock_skirmish_art());
        w.set_self_repair(id, 1).unwrap();
        let restored = World::restore(w.land().clone(), &w.snapshot()).unwrap();
        assert!(restored.stock_skirmish());
        assert!(!restored.stock_skirmish_art());
    }

    #[test]
    fn placed_factory_still_identifies_art_after_the_last_profiled_vehicle_dies() {
        let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
        let profile = Combat {
            weapon: Some(Weapon::test_gun()),
            ..Combat::STOCK
        };
        let a = w
            .spawn_profile(Player(0), Pos { x: 7, y: 7 }, profile, 1)
            .unwrap();
        let b = w
            .spawn_profile(Player(1), Pos { x: 8, y: 7 }, profile, 1)
            .unwrap();
        let unit = w.spawn_factory(Player(0), Pos { x: 3, y: 3 }).unwrap();
        w.spawn_factory(Player(1), Pos { x: 12, y: 12 }).unwrap();
        w.set_initial_profile(
            unit,
            Combat {
                max_hp: 4000,
                ..Combat::STOCK
            },
            100,
        )
        .unwrap();
        let opening = w.clone();
        assert!(!w.stock_skirmish());
        w.issue(Player(0), Command::Attack { unit: a, target: b })
            .unwrap();
        w.issue(Player(1), Command::Attack { unit: b, target: a })
            .unwrap();
        w.step().unwrap();
        assert_eq!(w.units().count(), 2);
        assert!(w.units().all(Unit::is_factory));
        let check = |w: &World| {
            let restored = World::restore(w.land().clone(), &w.snapshot()).unwrap();
            assert!(restored.stock_skirmish());
            assert!(restored.matches_skirmish_placements(&opening));
            assert!(!restored.stock_skirmish_art());
        };
        check(&w);
        w.issue(Player(0), Command::Produce { unit }).unwrap();
        for _ in 0..BUILD_TICKS {
            w.step().unwrap();
        }
        assert!(w.units().any(Unit::arena_gun));
        check(&w);
    }
}
