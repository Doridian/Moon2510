//! Fixed ED and UCS networks. Rebuild from surviving placements after
//! casualties so a lost relay can split a pool and orphan its consumers.
use super::GridKind;
use crate::world::{Pos, Unit, UnitId, WeaponRange, World};
use std::collections::{BTreeMap, BTreeSet};

#[derive(Default)]
struct Network {
    sources: Vec<(UnitId, Pos, GridKind)>,
    reactors: BTreeMap<Pos, Vec<UnitId>>,
    consumers: Vec<(UnitId, Pos, u16)>,
}

// Building::reaches_power_building_at and reaches_consumer_at use the
// placement anchors and truncate the distance before comparing it.
fn reaches(a: Pos, b: Pos, radius: u32) -> bool {
    WeaponRange::half_distance(a, b) / 2 <= radius
}

impl Network {
    fn distribute(mut self, powered: &mut BTreeSet<UnitId>) {
        // First surviving plant in ID order owns the component. A relay
        // cannot start a component and a reactor cannot extend its reach.
        while let Some(i) = self.sources.iter().position(|s| s.2 != GridKind::UcsRelay) {
            let first = self.sources.remove(i);
            let (link, reach) = if first.2 == GridKind::EdPlant {
                (10, 10)
            } else {
                (16, 8)
            };
            let mut pool = vec![first];
            let mut spare = 0u64;
            let mut next = 0;
            while next < pool.len() {
                let (id, at, kind) = pool[next];
                next += 1;
                powered.insert(id);
                if kind == GridKind::EdPlant {
                    spare += 200;
                } else if kind == GridKind::UcsPlant {
                    spare += 400;
                    // The mission names the parent. Proximity is ambiguous
                    // when plants are neighbors, notably on Aegean Sea.
                    if let Some(children) = self.reactors.get(&at) {
                        for &reactor in children.iter().take(4) {
                            powered.insert(reactor);
                            spare += 200;
                        }
                    }
                }
                self.sources.retain(|&source| {
                    if reaches(at, source.1, link) {
                        pool.push(source);
                        false
                    } else {
                        true
                    }
                });
            }
            // A consumer in overlapping coverage draws once, from the first
            // connected pool with room. Preserve ID order for later pools.
            self.consumers.retain(|&(id, at, demand)| {
                let need = u64::from(demand);
                if need <= spare && pool.iter().any(|s| reaches(s.1, at, reach)) {
                    spare -= need;
                    powered.insert(id);
                    false
                } else {
                    true
                }
            });
        }
    }
}

impl World {
    /// Powered preplaced ED and UCS sites, including connected infrastructure.
    /// Each owner and faction has its own network, even on allied teams.
    pub fn grid_power(&self) -> BTreeSet<UnitId> {
        self.grid_power_with(|unit| !unit.power_off)
    }

    /// For draw detection, free the load of every factory except the
    /// candidate. Towers always draw, even when there is no current target.
    pub(in crate::world) fn potential_grid_power(
        &self,
        factory: Option<UnitId>,
    ) -> BTreeSet<UnitId> {
        self.grid_power_with(|unit| Some(unit.id) == factory)
    }

    fn grid_power_with(&self, enabled: impl Fn(&Unit) -> bool) -> BTreeSet<UnitId> {
        let mut networks = BTreeMap::<_, Network>::new();
        for unit in self.units() {
            if unit.is_factory()
                && enabled(unit)
                && let Some(side @ (1 | 2)) = self.placed_faction(unit.player)
                && let Some(demand) = self.placed_factory_demand(unit.id)
            {
                networks
                    .entry((unit.player.0, side == 2))
                    .or_default()
                    .consumers
                    .push((unit.id, unit.pos, demand));
                continue;
            }
            let Some(site) = unit.grid_site() else {
                continue;
            };
            if unit.is_supply_center() && !enabled(unit) {
                continue;
            }
            let network = networks.entry((unit.player.0, site.kind.ed())).or_default();
            match site.kind {
                GridKind::UcsReactor => {
                    if let Some(parent) = site.parent {
                        network.reactors.entry(parent).or_default().push(unit.id);
                    }
                }
                GridKind::EdPlant | GridKind::UcsPlant | GridKind::UcsRelay => {
                    network.sources.push((unit.id, unit.pos, site.kind));
                }
                GridKind::EdSupply
                | GridKind::UcsSupply
                | GridKind::EdTower
                | GridKind::EdHeavy
                | GridKind::UcsTower
                | GridKind::UcsTriple
                | GridKind::UcsQuad => {
                    network
                        .consumers
                        .push((unit.id, unit.pos, site.kind.demand()));
                }
            }
        }
        let mut powered = BTreeSet::new();
        for network in networks.into_values() {
            network.distribute(&mut powered);
        }
        powered
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::world::{
        Combat, Command, Effect, Error, GridSite, Land, PlacedProduct, Player, Product, Travel,
        Weapon,
    };
    use GridKind::*;

    fn place(w: &mut World, kind: GridKind, x: u16, y: u16) -> UnitId {
        spawn(w, Player(0), kind, Pos { x, y }, None)
    }

    fn spawn(w: &mut World, owner: Player, kind: GridKind, at: Pos, parent: Option<Pos>) -> UnitId {
        let site = GridSite {
            footprint: kind.footprint(64).unwrap(),
            kind,
            parent,
        };
        let combat = Combat {
            weapon: (kind.guns() > 0).then(|| Weapon {
                effect: Effect::Traced,
                burst_hold: Some(0),
                ..Weapon::test_gun()
            }),
            ..Combat::STOCK
        };
        w.spawn_grid_site(owner, at, site, combat, 100).unwrap()
    }

    fn profile(side: u8) -> PlacedProduct {
        PlacedProduct {
            capacity: None,
            side,
            ids: [0x10001, 0x20001],
            product: Product {
                combat: Combat {
                    travel: Travel::vehicle(3),
                    weapon: Some(Weapon::test_gun()),
                    ..Combat::STOCK
                },
                price: 100,
                ticks: 4,
            },
            dual: false,
            repair: 0,
        }
    }

    #[test]
    fn placed_factory_switch_releases_load_without_losing_paid_work() {
        let owner = Player(0);
        for (side, plant, tower, count) in [(2, EdPlant, EdTower, 5), (1, UcsPlant, UcsTower, 15)] {
            let mut w = World::new(Land::flat(32, 32).unwrap(), 12);
            let unit = w.spawn_factory(owner, Pos { x: 11, y: 6 }).unwrap();
            let idle = w.spawn_factory(owner, Pos { x: 11, y: 8 }).unwrap();
            assert!(!w.can_switch_power(unit));
            place(&mut w, plant, 8, 7);
            // Two factories and these towers exactly fill the plant.
            for i in 0..count {
                place(&mut w, tower, 2 + i / 8, 2 + i % 8);
            }
            let last = place(&mut w, tower, 4, 7);
            w.spawn(Player(1), Pos { x: 28, y: 28 }).unwrap();
            w.set_placed_products(BTreeMap::from([(0, profile(side))]))
                .unwrap();
            assert!(w.powered(unit) && w.powered(idle));
            assert!(!w.powered(last));
            assert!(w.potential_grid_power(None).contains(&last));
            assert_eq!(w.sale_price(unit), None);
            assert_eq!(
                w.issue(
                    owner,
                    Command::Sell {
                        unit,
                        enabled: true
                    }
                ),
                Err(Error::WrongUnitType)
            );
            let off = Command::Power {
                unit,
                enabled: false,
            };
            assert_eq!(w.issue(Player(1), off), Err(Error::WrongOwner));
            w.issue(owner, Command::Produce { unit }).unwrap();
            w.step().unwrap();
            w.issue(owner, Command::PauseProduction { paused: true })
                .unwrap();
            w.step().unwrap();
            assert!(!w.powered(last));
            w.issue(owner, off).unwrap();
            w.issue(owner, Command::PauseProduction { paused: false })
                .unwrap();
            w.step().unwrap();

            let mut w = World::restore(w.land().clone(), &w.snapshot()).unwrap();
            assert!(!w.power_enabled(unit) && !w.powered(unit));
            assert!(w.powered(last));
            assert_eq!(w.unit(unit).unwrap().production(), Some((1, 3)));
            assert_eq!(w.credits(owner), 500);
            let possible = w.potential_grid_power(Some(unit));
            assert!(possible.contains(&unit) && !possible.contains(&idle));
            w.issue(
                owner,
                Command::Power {
                    unit: idle,
                    enabled: false,
                },
            )
            .unwrap();
            let orders = w.restore_power_orders(owner);
            assert_eq!(
                orders,
                [unit, idle].map(|unit| Command::Power {
                    unit,
                    enabled: true
                })
            );
            for order in orders {
                w.issue(owner, order).unwrap();
            }
            w.step().unwrap();
            assert!(!w.powered(last));
            assert_eq!(w.unit(unit).unwrap().production(), Some((1, 2)));
        }
    }

    #[test]
    fn relay_chain_truncates_both_radii_and_isolates_owners_and_factions() {
        let mut w = World::new(Land::flat(64, 32).unwrap(), 12);
        let near = place(&mut w, UcsRelay, 20, 6);
        let far = place(&mut w, UcsRelay, 36, 6);
        let plant = place(&mut w, UcsPlant, 4, 5);
        let tower = place(&mut w, UcsTriple, 44, 7);
        place(&mut w, UcsTower, 44, 8);
        place(&mut w, UcsRelay, 20, 23);
        place(&mut w, EdTower, 36, 5);
        spawn(&mut w, Player(1), UcsTower, Pos { x: 35, y: 6 }, None);
        assert_eq!(w.grid_power(), BTreeSet::from([plant, near, far, tower]));
        w.units.remove(&near);
        assert_eq!(w.grid_power(), BTreeSet::from([plant]));
    }

    #[test]
    fn overlapping_ed_coverage_charges_once_and_preserves_id_priority() {
        let mut w = World::new(Land::flat(32, 32).unwrap(), 12);
        place(&mut w, EdPlant, 4, 10);
        place(&mut w, EdPlant, 24, 10);
        let shared = place(&mut w, EdTower, 14, 10);
        let mut last = shared;
        for y in 1..=10 {
            last = place(&mut w, EdTower, 3, y);
            place(&mut w, EdTower, 23, y);
        }
        let power = w.grid_power();
        assert!(power.contains(&shared));
        assert!(!power.contains(&last));
        assert_eq!(power.len(), 22);
        w.units.remove(&shared);
        assert!(w.grid_power().contains(&last));
    }

    #[test]
    fn linked_ed_plants_pool_capacity_for_distant_towers() {
        let mut w = World::new(Land::flat(32, 32).unwrap(), 12);
        let supply = place(&mut w, EdPlant, 4, 10);
        place(&mut w, EdPlant, 14, 11);
        for y in 6..=16 {
            place(&mut w, EdTower, 20, y);
        }
        assert_eq!(w.grid_power().len(), 13);
        w.units.remove(&supply);
        assert_eq!(w.grid_power().len(), 11);
    }

    #[test]
    fn reactor_follows_only_its_parent_and_supplies_four_more_quads() {
        let mut w = World::new(Land::flat(32, 32).unwrap(), 12);
        let parent = place(&mut w, UcsPlant, 10, 10);
        let reactor = spawn(
            &mut w,
            Player(0),
            UcsReactor,
            Pos { x: 13, y: 10 },
            Some(Pos { x: 10, y: 10 }),
        );
        for y in [5, 7, 13] {
            for x in [7, 9, 11, 13] {
                place(&mut w, UcsQuad, x, y);
            }
        }
        let extra = place(&mut w, UcsTower, 14, 9);
        let power = w.grid_power();
        assert_eq!(power.len(), 14);
        assert!(!power.contains(&extra));
        place(&mut w, UcsPlant, 14, 10);
        assert!(w.grid_power().contains(&extra));
        w.units.remove(&parent);
        let power = w.grid_power();
        assert_eq!(power.len(), 9);
        assert!(!power.contains(&reactor));
    }
}
