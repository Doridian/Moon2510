//! UCS2 has a constructor and a dug tunnel network but no initial access.
//! Model one UCSBEN1 / UCSBEN2 pair as a permanent gate, with the same
//! explicit crossing and occupied landing rules as the UCS1 map entrances.
use super::{Combat, Error, Layer, Order, Player, Pos, Role, Scenario, UnitId, World};

const UCS: Player = Player(1);
pub(super) const PRICE: u32 = 500;
pub(super) const TICKS: u16 = 500;

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) struct Shaft {
    pub(super) builder: UnitId,
    pub(super) state: ShaftState,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) enum ShaftState {
    Available,
    Building { at: Pos, remaining: u16 },
    Open,
    Cancelled,
}

impl World {
    pub const SHAFT_PRICE: u32 = PRICE;
    pub const SHAFT_TICKS: u16 = TICKS;

    pub(crate) fn setup_shaft(&mut self, at: Pos, combat: Combat) -> Result<UnitId, Error> {
        if self.tick != 0
            || self.participants != 3
            || self.scenario != Scenario::Skirmish
            || self.recipe.is_some()
            || self.shaft.is_some()
            || !self.gates.is_empty()
            || !combat.valid(true)
        {
            return Err(Error::InvalidProfile);
        }
        self.require_spare_id()?;
        let builder = self.place(
            UCS,
            at,
            Role::Builder {
                order: Order::Idle,
                site: None,
            },
        )?;
        self.apply_profile(builder, combat);
        self.shaft = Some(Shaft {
            builder,
            state: ShaftState::Available,
        });
        self.start_exploration(false)?;
        Ok(builder)
    }

    pub fn shaft_builder(&self) -> Option<UnitId> {
        if self.tutorial_ed1() {
            return self.gruz().map(|u| u.id());
        }
        let id = self.shaft?.builder;
        self.unit(id).map(|u| u.id())
    }

    pub fn shaft_progress(&self) -> Option<(Pos, u16)> {
        if self.tutorial_ed1() {
            return self.passage_progress();
        }
        match self.shaft?.state {
            ShaftState::Building { at, remaining } => Some((at, remaining)),
            _ => None,
        }
    }

    pub fn shaft_site(&self) -> Option<Pos> {
        self.shaft_progress().map(|(at, _)| at)
    }

    pub fn shaft_busy(&self, id: UnitId) -> bool {
        self.passage_progress().is_some() && self.shaft_builder() == Some(id)
            || self
                .shaft
                .is_some_and(|s| s.builder == id && matches!(s.state, ShaftState::Building { .. }))
    }

    // Only pre-dug tiles can accept a shaft. No terrain deformation. The
    // lower landing may be occupied, just as it may be after commissioning.
    fn shaft_ground(&self, at: Pos) -> bool {
        self.standable(at)
            && self.land.bridge(at.x, at.y).is_none()
            && self.standable_on(Layer::Tunnel, at)
    }

    fn check_shaft(&self, player: Player, id: UnitId, at: Pos, preview: bool) -> Result<(), Error> {
        if self.tutorial_ed1() {
            return self.passage_check(player, id, at);
        }
        let u = self.unit(id).ok_or(Error::UnknownUnit)?;
        if u.player != player {
            return Err(Error::WrongOwner);
        }
        let shaft = self.shaft.ok_or(Error::WrongUnitType)?;
        if !self.is_defense() || shaft.builder != id || !u.is_builder() {
            return Err(Error::WrongUnitType);
        }
        if shaft.state != ShaftState::Available {
            return Err(Error::Busy);
        }
        if u.pos.distance(at) != 1 || !self.shaft_ground(at) {
            return Err(Error::Blocked);
        }
        if self
            .unit_at(at)
            .is_some_and(|other| !preview || self.visible_unit(player, other))
        {
            return Err(Error::Occupied);
        }
        Ok(())
    }

    /// Construction preview, independent of affordability. No query into the
    /// unseen units below the site is made by either preview or placement.
    pub fn can_start_shaft(&self, id: UnitId, at: Pos) -> bool {
        self.check_shaft(UCS, id, at, true).is_ok()
    }

    /// Candidate pads in stable row-major order around a stationary builder.
    pub fn shaft_tiles(&self, id: UnitId) -> impl Iterator<Item = Pos> + '_ {
        self.unit(id)
            .into_iter()
            .flat_map(move |u| {
                let at = u.pos();
                (at.y.saturating_sub(1)..=at.y + 1).flat_map(move |y| {
                    (at.x.saturating_sub(1)..=at.x + 1).map(move |x| Pos { x, y })
                })
            })
            .filter(move |&p| self.can_start_shaft(id, p))
    }

    pub(super) fn start_shaft(&mut self, player: Player, id: UnitId, at: Pos) -> Result<(), Error> {
        if self.tutorial_ed1() {
            return self.passage_begin(player, id, at);
        }
        self.check_shaft(player, id, at, false)?;
        let credits = &mut self.credits[usize::from(player.0)];
        *credits = credits
            .checked_sub(PRICE)
            .ok_or(Error::InsufficientCredits)?;
        let u = self
            .units
            .get_mut(&id)
            .expect("validated shaft constructor");
        u.role = Role::Builder {
            order: Order::Idle,
            site: None,
        };
        u.travel_progress = 0;
        self.shaft = Some(Shaft {
            builder: id,
            state: ShaftState::Building {
                at,
                remaining: TICKS,
            },
        });
        Ok(())
    }

    // Called after combat. Losing the constructor on the final tick loses
    // the payment and releases the surface reservation without opening a gate.
    pub(super) fn tick_shaft(&mut self) {
        let Some(shaft) = &mut self.shaft else { return };
        let ShaftState::Building { at, remaining } = shaft.state else {
            return;
        };
        shaft.state = if !self.units.contains_key(&shaft.builder) {
            ShaftState::Cancelled
        } else if remaining == 1 {
            self.gates.insert(at);
            ShaftState::Open
        } else {
            ShaftState::Building {
                at,
                remaining: remaining - 1,
            }
        };
    }

    pub(super) fn validate_shaft(&self) -> Result<(), Error> {
        let Some(shaft) = self.shaft else {
            return Ok(());
        };
        let unit = self.unit(shaft.builder);
        if !self.is_defense()
            || !self.has_issued(shaft.builder)
            || self.participants != 3
            || unit
                .is_some_and(|u| u.player != UCS || !u.is_builder() || u.construction().is_some())
            || self.gates.len() != usize::from(shaft.state == ShaftState::Open)
            // Transfers resolve before construction. Only the hostile wave
            // can arrive below without using a previously opened gate.
            || (shaft.state != ShaftState::Open || self.tick <= u64::from(TICKS))
                && self.units().any(|u|u.layer == Layer::Tunnel && u.player == UCS)
        {
            return Err(Error::InvalidSnapshot);
        }
        let valid = match shaft.state {
            ShaftState::Available => true,
            ShaftState::Building { at, remaining } => {
                (1..=TICKS).contains(&remaining)
                    && u64::from(TICKS - remaining) <= self.tick
                    && unit.is_some_and(|u| u.order() == Order::Idle && u.pos.distance(at) == 1)
                    && self.shaft_ground(at)
                    && self.unit_at(at).is_none()
            }
            ShaftState::Open => {
                self.tick >= u64::from(TICKS) && self.gates().any(|at| self.shaft_ground(at))
            }
            ShaftState::Cancelled => self.tick > 0 && unit.is_none(),
        };
        if valid {
            Ok(())
        } else {
            Err(Error::InvalidSnapshot)
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::{
        land::Land,
        world::{Command, Product},
    };

    const SITE: Pos = Pos { x: 5, y: 6 };
    const WORKER: Pos = Pos { x: 6, y: 6 };
    const TANK: Pos = Pos { x: 4, y: 6 };

    fn setup() -> (World, UnitId, UnitId) {
        let land = Land::flat(16, 16)
            .unwrap()
            .with_tunnel(SITE.x, SITE.y)
            .with_tunnel(TANK.x, TANK.y);
        let mut w = World::new(land, 12);
        let tank = w.spawn(UCS, TANK).unwrap();
        w.spawn(Player(0), Pos { x: 14, y: 14 }).unwrap();
        w.spawn_factory(UCS, Pos { x: 5, y: 5 }).unwrap();
        let combat = w.unit(tank).unwrap().combat;
        let builder = w.setup_shaft(WORKER, combat).unwrap();
        w.set_defense(
            [combat; 3],
            Product {
                combat,
                price: 1900,
                ticks: 4,
            },
        )
        .unwrap();
        w.enable_fog().unwrap();
        (w, builder, tank)
    }

    fn resume(w: &World) -> World {
        let saved = w.snapshot();
        let restored = World::restore(w.land().clone(), &saved).unwrap();
        assert_eq!(saved, restored.snapshot());
        restored
    }

    #[test]
    fn custom_defenders_and_shaft_preserve_separate_payments() {
        use crate::world::{Travel, Weapon};
        let (mut w, unit, tank) = setup();
        let original = w.unit(tank).unwrap().combat;
        let mut product = w.defender.unwrap();
        product.price = 700;
        product.combat.travel = Travel::Vehicle { straight: 4 };
        product.combat.weapon = Some(Weapon::test_gun());
        let ids = [12 << 16, 23 << 16];
        w.select_factory_design(ids, product, false).unwrap();
        let factory = w.units().find(|u| u.is_factory()).unwrap().id();
        w.issue(UCS, Command::Shaft { unit, at: SITE }).unwrap();
        for _ in 0..2 {
            w.issue(UCS, Command::Produce { unit: factory }).unwrap();
        }
        w.step().unwrap();
        assert_eq!(w.credits(UCS), 4000 - PRICE - 2 * product.price);
        let mut restored = resume(&w);
        assert_eq!(restored.factory_design(), Some(ids));
        assert_eq!(restored.unit(factory).unwrap().production(), Some((2, 3)));
        for _ in 1..product.ticks {
            w.step().unwrap();
            restored.step().unwrap();
            assert_eq!(w.snapshot(), restored.snapshot());
        }
        let delivered = w.units().last().unwrap();
        assert_eq!(delivered.combat, product.combat);
        assert_eq!(w.unit(tank).unwrap().combat, original);
        let mut bad = w.clone();
        bad.defender.as_mut().unwrap().combat.max_hp += 1;
        assert!(World::restore(w.land().clone(), &bad.snapshot()).is_err());
        let mut bad = w.clone();
        bad.credits[1] += product.price;
        assert!(World::restore(w.land().clone(), &bad.snapshot()).is_err());
        // A canceled shaft and a destroyed producer do not refund orders.
        w.units.remove(&unit);
        w.units.remove(&factory);
        w.step().unwrap();
        assert_eq!(resume(&w).credits(UCS), 4000 - PRICE - 2 * product.price);
    }

    #[test]
    fn paid_once_reserves_surface_until_open_and_keeps_gate_on_builder_loss() {
        let (mut w, unit, tank) = setup();
        let shaft = Command::Shaft { unit, at: SITE };
        assert!(w.can_start_shaft(unit, SITE));
        assert!(!w.can_start_shaft(unit, WORKER));
        assert_eq!(w.issue(Player(0), shaft), Err(Error::WrongOwner));
        assert_eq!(
            w.issue(
                UCS,
                Command::Shaft {
                    unit: tank,
                    at: SITE
                }
            ),
            Err(Error::WrongUnitType)
        );
        assert_eq!(
            w.issue(
                UCS,
                Command::Shaft {
                    unit,
                    at: Pos { x: 6, y: 7 }
                }
            ),
            Err(Error::Blocked)
        );
        assert_eq!(w.credits(UCS), 4000);
        let factory = w.unit_at(Pos { x: 5, y: 5 }).unwrap().id();
        let build = Command::Produce { unit: factory };
        let mut poor = w.clone();
        poor.issue(UCS, build).unwrap();
        poor.issue(UCS, build).unwrap();
        let saved = poor.snapshot();
        assert_eq!(poor.issue(UCS, shaft), Err(Error::InsufficientCredits));
        assert_eq!(saved, poor.snapshot());
        w.issue(UCS, shaft).unwrap();
        assert_eq!(w.issue(UCS, shaft), Err(Error::Busy));
        assert_eq!(w.issue(UCS, Command::Stop { unit }), Err(Error::Busy));
        assert_eq!(w.credits(UCS), 3500);
        assert_eq!(w.spawn(UCS, SITE), Err(Error::Occupied));
        w.issue(UCS, build).unwrap();
        w.issue(
            UCS,
            Command::Move {
                unit: tank,
                to: SITE,
            },
        )
        .unwrap();
        for i in 1..TICKS {
            w.step().unwrap();
            assert!(w.unit_at(SITE).is_none());
            if i == TICKS / 2 {
                w = resume(&w);
            }
        }
        assert_eq!(w.shaft_progress(), Some((SITE, 1)));
        let enter = Command::Enter {
            unit: tank,
            to: SITE,
        };
        assert!(w.issue(UCS, enter).is_err());
        w.step().unwrap();
        assert_eq!(w.gates().collect::<Vec<_>>(), [SITE]);
        assert_eq!(w.credits(UCS), 1600);
        assert_eq!(w.issue(UCS, shaft), Err(Error::Busy));
        w.units.remove(&unit);
        let mut w = resume(&w);
        w.issue(UCS, enter).unwrap();
        w.step().unwrap();
        assert_eq!(resume(&w).unit(tank).unwrap().layer(), Layer::Tunnel);
    }

    #[test]
    fn shaft_work_is_immobile_even_when_a_friendly_unit_requests_a_step_aside() {
        let (mut w, unit, _) = setup();
        let friend = w.spawn(UCS, Pos { x: 7, y: 6 }).unwrap();
        w.issue(UCS, Command::Shaft { unit, at: SITE }).unwrap();
        w.issue(
            UCS,
            Command::Move {
                unit: friend,
                to: WORKER,
            },
        )
        .unwrap();
        for _ in 0..4 {
            w.step().unwrap();
        }
        let builder = w.unit(unit).unwrap();
        assert_eq!(builder.pos(), WORKER);
        assert_eq!(builder.command(), None);
        resume(&w);
    }

    #[test]
    fn crossing_requires_a_previously_completed_gate() {
        let (mut w, unit, tank) = setup();
        w.issue(UCS, Command::Shaft { unit, at: SITE }).unwrap();
        for _ in 0..TICKS {
            w.step().unwrap();
        }
        // Keep occupancy, vision, credits, chronology and terrain valid.
        w.units.get_mut(&tank).unwrap().layer = Layer::Tunnel;
        w.refresh_vision();
        assert!(World::restore(w.land().clone(), &w.snapshot()).is_err());
        w.step().unwrap();
        w.shaft.as_mut().unwrap().state = ShaftState::Building {
            at: SITE,
            remaining: 1,
        };
        w.gates.clear();
        assert!(World::restore(w.land().clone(), &w.snapshot()).is_err());
    }

    #[test]
    fn interrupted_work_releases_pad_without_refund_and_rejects_forged_progress() {
        let (mut w, unit, _) = setup();
        w.issue(UCS, Command::Shaft { unit, at: SITE }).unwrap();
        let corrupt = |w: &World| assert!(World::restore(w.land().clone(), &w.snapshot()).is_err());
        let mut bad = w.clone();
        bad.credits[1] += PRICE;
        corrupt(&bad);
        for state in [
            ShaftState::Cancelled,
            ShaftState::Open,
            ShaftState::Building {
                at: SITE,
                remaining: 0,
            },
            ShaftState::Building {
                at: SITE,
                remaining: 1,
            },
            ShaftState::Building {
                at: WORKER,
                remaining: TICKS,
            },
        ] {
            let mut bad = w.clone();
            bad.shaft.as_mut().unwrap().state = state;
            corrupt(&bad);
        }
        w.step().unwrap();
        w.units.remove(&unit);
        corrupt(&w);
        w.step().unwrap();
        let w = resume(&w);
        assert_eq!(w.shaft_site(), None);
        assert_eq!(w.shaft_builder(), None);
        assert_eq!(w.gates().count(), 0);
        assert_eq!(w.credits(UCS), 3500);
    }
}
