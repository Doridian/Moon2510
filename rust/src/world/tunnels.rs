//! A shaft joins two independently occupied tiles at the same coordinates.
//! Only an explicit order changes layers. Crossing waits for a clear landing.
use super::*;

impl Unit {
    pub fn layer(&self) -> Layer {
        self.layer
    }
    pub(super) fn can_enter(&self) -> bool {
        !self.is_ship()
            && !self.is_aircraft()
            && matches!(
                self.role,
                Role::Vehicle {
                    kind: VehicleKind::Arena | VehicleKind::Profiled,
                    cargo: 0,
                    ..
                }
            )
    }
}

impl World {
    pub fn tunnels_enabled(&self) -> bool {
        self.tutorial_ed1() || self.shaft.is_some() || !self.gates.is_empty()
    }

    pub fn gates(&self) -> impl Iterator<Item = Pos> + '_ {
        self.gates.iter().copied()
    }
    pub fn shots_on(&self, layer: Layer) -> &[(Pos, Pos)] {
        match layer {
            Layer::Surface => &self.shots,
            Layer::Tunnel => &self.underground_shots,
        }
    }
    pub fn standable_on(&self, layer: Layer, at: Pos) -> bool {
        if layer == Layer::Surface {
            return self.standable(at);
        }
        let border = self.land.border();
        (border..self.land.width() - border).contains(&at.x)
            && (border..self.land.height() - border).contains(&at.y)
            && self
                .land
                .point(at.x, at.y)
                .is_some_and(|p| p.tunnel < 0x40 || p.tunnel == 0x40 && self.passage_bore(at))
    }
    pub fn setup_tunnels(&mut self, gates: &[Pos]) -> Result<(), Error> {
        if self.tick != 0
            || self.scenario != Scenario::Skirmish
            || self.recipe.is_some()
            || self.placed_products.is_some()
            || gates.is_empty()
            || !self.gates.is_empty()
            || gates.len() > self.land.points().len()
            || gates
                .iter()
                .any(|&p| !self.standable(p) || !self.standable_on(Layer::Tunnel, p))
        {
            return Err(Error::InvalidProfile);
        }
        let unique: BTreeSet<_> = gates.iter().copied().collect();
        if unique.len() != gates.len()
            || self
                .units()
                .any(|u| u.building().is_some() && u.tiles().any(|p| unique.contains(&p)))
        {
            return Err(Error::InvalidProfile);
        }
        self.gates = unique;
        self.start_exploration(false)
    }
    pub fn spawn_tunnel(&mut self, player: Player, at: Pos) -> Result<UnitId, Error> {
        if self.tick != 0 || self.gates.is_empty() || self.scenario != Scenario::Skirmish {
            return Err(Error::InvalidProfile);
        }
        self.require_spare_id()?;
        let id = self.place_on(
            player,
            at,
            Role::Vehicle {
                kind: VehicleKind::Arena,
                reload: 0,
                cargo: 0,
                order: Order::Idle,
            },
            Layer::Tunnel,
        )?;
        self.refresh_vision();
        Ok(id)
    }
    pub fn unit_at_on(&self, layer: Layer, at: Pos) -> Option<&Unit> {
        self.units()
            .find(|u| u.layer == layer && !u.airborne() && u.occupies(at))
    }
    pub fn visible_unit_at_on(&self, viewer: Player, layer: Layer, at: Pos) -> Option<&Unit> {
        self.unit_at_on(layer, at)
            .filter(|u| self.visible_unit(viewer, u))
    }
    pub fn visible_units_on(&self, viewer: Player, layer: Layer) -> impl Iterator<Item = &Unit> {
        self.units()
            .filter(move |u| u.layer == layer && self.visible_unit(viewer, u))
    }
    pub(super) fn use_gates(&mut self) {
        if self.gates.is_empty() {
            return;
        }
        // Decide all transfers against the post-movement occupancy. Two
        // vehicles blocking each other's landings never pass through.
        let mut crossing = Vec::new();
        for u in self.units() {
            if u.electronics_offline() || u.order() != Order::Enter(u.pos) {
                continue;
            }
            let arrival = match u.layer {
                Layer::Surface => Layer::Tunnel,
                Layer::Tunnel => Layer::Surface,
            };
            if self.unit_at_on(arrival, u.pos).is_none() {
                crossing.push((u.id, arrival));
            }
        }
        if crossing.is_empty() {
            return;
        }
        for (id, layer) in crossing {
            let exit =
                if self.ucs5() && layer == Layer::Surface && self.units[&id].player == Player(1) {
                    // Clear the landing before the next escort comes through.
                    let gate = self.units[&id].pos;
                    self.shore_tiles(gate, 2).into_iter().find(|&p| p != gate)
                } else {
                    None
                };
            let u = self.units.get_mut(&id).expect("crossing unit");
            u.layer = layer;
            if let Role::Vehicle { order, .. } = &mut u.role {
                *order = exit.map_or(Order::Idle, Order::Move);
            }
            u.travel_progress = 0;
            u.check = None;
            if layer == Layer::Tunnel {
                self.park_escort(id);
            }
        }
        let cancel: Vec<_> = self
            .units()
            .filter_map(|u| match u.order() {
                Order::Attack(id) if self.units[&id].layer != u.layer => Some(u.id),
                _ => None,
            })
            .collect();
        for id in cancel {
            let u = self.units.get_mut(&id).expect("live attacker");
            if let Role::Vehicle { order, .. } = &mut u.role {
                *order = Order::Idle;
            }
            u.travel_progress = 0;
            u.check = None;
        }
    }
}

#[cfg(test)]
mod interchange;

#[cfg(test)]
mod tests {
    use super::*;
    use crate::interchange::tunnel_land;

    const GATE: Pos = Pos { x: 12, y: 14 };
    const RED: Player = Player(0);
    const BLUE: Player = Player(1);

    #[test]
    fn crossing_breaks_target_lock_even_without_fog() {
        let mut world = World::new(tunnel_land(), 12);
        world.setup_tunnels(&[GATE]).unwrap();
        let unit = world.spawn(RED, Pos { x: 13, ..GATE }).unwrap();
        let target = world.spawn(BLUE, GATE).unwrap();
        let attack = Command::Attack { unit, target };
        world.issue(RED, attack).unwrap();
        world
            .issue(
                BLUE,
                Command::Enter {
                    unit: target,
                    to: GATE,
                },
            )
            .unwrap();
        world.step().unwrap();
        assert_eq!(world.unit(target).unwrap().layer(), Layer::Tunnel);
        assert_eq!(world.unit(unit).unwrap().command(), None);
        assert_eq!(world.issue(RED, attack), Err(Error::UnknownUnit));
        assert_eq!(
            world.issue(
                BLUE,
                Command::Harvest {
                    unit: target,
                    at: GATE
                }
            ),
            Err(Error::WrongUnitType)
        );
        for layer in [Layer::Surface, Layer::Tunnel] {
            assert!(world.shots_on(layer).is_empty());
        }
    }

    #[test]
    fn tunnel_fog_is_independent_at_night_and_after_restore() {
        let mut world = World::new(tunnel_land(), 12);
        world.setup_tunnels(&[GATE]).unwrap();
        let unit = world.spawn(RED, GATE).unwrap();
        world.spawn_tunnel(BLUE, GATE).unwrap();
        world.enable_fog().unwrap();
        assert!(!world.explored_on(RED, Layer::Tunnel, GATE));
        assert!(!world.explored(BLUE, GATE));
        world.tick = 99 * 64;
        world.refresh_vision();
        assert!(world.night());
        let edge = Pos { x: 19, y: 19 };
        assert!(world.visible_on(BLUE, Layer::Tunnel, edge));
        assert!(!world.visible_on(BLUE, Layer::Tunnel, Pos { x: 20, ..edge }));
        let mut restored = World::restore(tunnel_land(), &world.snapshot()).unwrap();
        assert_eq!(restored.snapshot(), world.snapshot());
        assert!(!restored.visible(BLUE, GATE));
        assert_eq!(
            restored.issue(RED, Command::Enter { unit, to: GATE }),
            Ok(())
        );
        restored.step().unwrap();
        assert_eq!(restored.unit(unit).unwrap().layer(), Layer::Surface);
        assert!(!restored.explored_on(RED, Layer::Tunnel, GATE));
    }

    #[test]
    fn corrupted_gate_and_unit_layer_tags_fail_closed() {
        let mut w = World::new(tunnel_land(), 12);
        assert!(w.setup_tunnels(&[GATE, GATE]).is_err());
        w.setup_tunnels(&[GATE, Pos { x: 13, ..GATE }]).unwrap();
        w.spawn(RED, GATE).unwrap();
        w.spawn_tunnel(BLUE, GATE).unwrap();
        let bytes = w.snapshot();
        World::restore(tunnel_land(), &bytes).unwrap();
        // Gate count, two x/y pairs, first unit id and player, layer.
        for (index, value) in [(26, 0), (32, 15), (34, 12), (43, 1), (43, 2)] {
            let mut bad = bytes.clone();
            bad[index] = value;
            assert!(
                World::restore(tunnel_land(), &bad).is_err(),
                "offset {index}"
            );
        }
    }
}
