//! TutorialED3 has no enemies on either level. Keep the builder and the
//! paid pad on the base map until dispatch. The only other map interaction
//! is unload at its preplaced landing pad, represented by a manifest.
use super::*;

const ED: Player = Player(1);
const START: u32 = 10000;
pub const PAYLOAD: u32 = 5000;

// Select on the first campaign tick. The installed AddMission table gives
// one travel tick. TRANSPORT_AWAY in src/transport.cpp checks ticks-- > 0.
const TRANSIT: u64 = 1 + 1 + 1;

#[derive(Clone, Copy, Debug)]
pub(super) struct Freight {
    pub plan: Plan,
    builder: Combat,
    drop: Pos,
    pub built: u64,
    sent: u64,
}
impl Freight {
    pub(super) fn write(&self, b: &mut Vec<u8>) {
        snapshot::write_combat(b, self.plan.combat);
        b.extend(self.plan.price.to_le_bytes());
        b.extend(self.plan.ticks.to_le_bytes());
        b.extend(self.plan.demand.to_le_bytes());
        b.extend(self.plan.footprint.raw().to_le_bytes());
        snapshot::write_combat(b, self.builder);
        b.extend(self.drop.x.to_le_bytes());
        b.extend(self.drop.y.to_le_bytes());
        b.extend(self.built.to_le_bytes());
        b.extend(self.sent.to_le_bytes());
    }
    pub(super) fn read(r: &mut snapshot::Reader<'_>) -> Result<Self, Error> {
        Ok(Self {
            plan: r.plan()?,
            builder: r.combat()?,
            drop: r.pos()?,
            built: u64::from_le_bytes(r.take()?),
            sent: u64::from_le_bytes(r.take()?),
        })
    }
    fn offered(self, t: u64) -> bool {
        self.built != 0 && t >= 77 && self.built < t - (t - 77) % 21
    }
}

impl World {
    pub fn tutorial_ed3(&self) -> bool {
        self.freight.is_some()
    }
    pub fn freight_offered(&self) -> bool {
        self.freight.is_some_and(|s| s.offered(self.tick))
    }
    pub fn landing_zone(&self) -> Option<UnitId> {
        self.freight.filter(|s| s.built > 0)?;
        UnitId::new(2)
    }
    pub fn freight_sent(&self) -> Option<u64> {
        self.freight.map(|s| s.sent).filter(|&t| t != 0)
    }
    /// Vehicles and credits on the receiving level. Neither contributes
    /// to the destination's teaching goals while in transit.
    pub fn delivery(&self) -> Option<(UnitId, Pos, u32)> {
        let s = self.freight?;
        (s.sent != 0 && self.tick.saturating_sub(s.sent) >= TRANSIT).then_some((
            UnitId::new(1)?,
            s.drop,
            PAYLOAD,
        ))
    }

    pub(crate) fn set_tutorial_ed3(&mut self, plan: Plan, drop: Pos) -> Result<(), Error> {
        if self.scenario != Scenario::Skirmish
            || self.tick != 0
            || self.units.len() != 1
            || self.recipe.is_some()
        {
            return Err(Error::InvalidProfile);
        }
        let u = self.units.values_mut().next().ok_or(Error::UnknownUnit)?;
        if u.player != ED
            || !matches!(
                u.role,
                Role::Vehicle {
                    kind: VehicleKind::Profiled,
                    ..
                }
            )
        {
            return Err(Error::WrongUnitType);
        }
        u.role = Role::Builder {
            order: Order::Idle,
            site: None,
        };
        self.freight = Some(Freight {
            plan,
            builder: u.combat,
            drop,
            built: 0,
            sent: 0,
        });
        self.scenario = Scenario::TutorialEd3;
        self.credits[1] = START;
        self.validate_freight()
    }
    pub(super) fn dispatch(&mut self, p: Player, id: UnitId) -> Result<(), Error> {
        let s = self.freight.ok_or(Error::WrongUnitType)?;
        let builder = self.unit(id).ok_or(Error::UnknownUnit)?;
        if builder.player != p {
            return Err(Error::WrongOwner);
        }
        if !builder.is_builder() {
            return Err(Error::WrongUnitType);
        }
        if !s.offered(self.tick) || s.sent != 0 || builder.construction().is_some() {
            return Err(Error::Busy);
        }
        let lz = self
            .landing_zone()
            .and_then(|id| self.unit(id))
            .ok_or(Error::Blocked)?;
        if !lz.tiles().any(|tile| builder.pos.distance(tile) == 1) {
            return Err(Error::Blocked);
        }
        self.credits[1] = self.credits[1]
            .checked_sub(PAYLOAD)
            .ok_or(Error::InsufficientCredits)?;
        self.freight.as_mut().expect("checked freight").sent = self.tick;
        self.units.remove(&id);
        self.refresh_vision();
        Ok(())
    }

    pub(super) fn validate_freight(&self) -> Result<(), Error> {
        let bad = Error::InvalidSnapshot;
        let s = self.freight.ok_or(bad)?;
        let departed = s.sent > 0;
        let built = s.built > 0;
        let active = self.unit(UnitId::new(1).ok_or(bad)?);
        let site = self.unit(UnitId::new(2).ok_or(bad)?);
        if self.scenario != Scenario::TutorialEd3
            || self.participants != 2
            || self.last_id != 1 + u32::from(built)
            || self.units.len() != usize::from(!departed) + usize::from(built)
            || !s.builder.valid(false)
            || s.builder.weapon.is_some()
            || !s.plan.combat.valid(true)
            || s.plan.combat.travel != Travel::Instant
            || !(1..=START - PAYLOAD).contains(&s.plan.price)
            || s.plan.ticks == 0
            || s.plan.demand != 0
            || s.drop.x >= 256
            || s.drop.y >= 256
            || active.is_none() != departed
            || site.is_some() != built
            || self
                .units()
                .any(|u| u.player() != ED || u.hp != u.combat.max_hp)
            || active.is_some_and(|u| !u.is_builder() || u.combat != s.builder)
            || site.is_some_and(|u| {
                u.building() != Some(Building::Base)
                    || u.production() != Some((0, 0))
                    || u.combat != s.plan.combat
            })
            || s.built > self.tick
            || built && s.built < u64::from(s.plan.ticks)
            || departed && (!s.offered(s.sent) || s.sent > self.tick)
        {
            return Err(bad);
        }
        let pending = active.and_then(Unit::construction);
        if let Some((kind, at, left)) = pending
            && (built
                || kind != Building::Base
                || left == 0
                || left > s.plan.ticks
                || u64::from(s.plan.ticks - left) > self.tick
                || self.check_site(active.ok_or(bad)?, kind, at).is_err())
        {
            return Err(bad);
        }
        let paid = built || pending.is_some();
        let ledger = &self.accounts[1];
        let mut orders = [0; Building::WITH_PAD.len()];
        orders[Building::Base as usize] = u32::from(paid);
        let mut balance = [0; 16];
        balance[1] = START - s.plan.price * u32::from(paid) - PAYLOAD * u32::from(departed);
        if self.credits != balance
            || self.income != [0; 16]
            || ledger.building_orders != orders
            || ledger.cancelled.is_some()
            || ledger
                .production
                .iter()
                .any(|l| l.launched != 0 || l.paid != 0)
        {
            return Err(bad);
        }
        Ok(())
    }
}
pub(crate) fn tutorial_ed3_exit(w: &World, shape: Footprint, pad: Pos) -> Option<Pos> {
    production::exits(shape, pad).find(|&p| w.standable(p))
}
#[cfg(test)]
mod tests {
    use super::*;
    use crate::{
        replay::{self, Recorder},
        session::Session,
        turns::{Host, MachineId, OrderSource, Turn},
        wire,
    };

    fn setup() -> Session {
        let mut w = World::new(Land::flat(32, 32).unwrap(), 12);
        let r = crate::world::tests::builder_recipe();
        w.spawn_profile(ED, Pos { x: 5, y: 5 }, r.carrier.combat, 100)
            .unwrap();
        let mut plan = r.plan(Building::Base);
        plan.demand = 0;
        plan.price = 500;
        plan.ticks = 20;
        Session::start_tutorial_ed3(w, plan, Pos { x: 20, y: 16 }).unwrap()
    }
    fn turn(g: &Session, p: Player, commands: &[Command]) -> Turn<Command> {
        let mut h = Host::resume(g.next_turn(), g.next_sequences()).unwrap();
        let mut orders =
            OrderSource::new(MachineId(p.0), g.next_sequences()[usize::from(p.0)]).unwrap();
        for &cmd in commands {
            h.submit(orders.issue(cmd).unwrap()).unwrap();
        }
        h.seal().unwrap()
    }
    fn build() -> Command {
        Command::Construct {
            unit: UnitId::new(1).unwrap(),
            at: Pos { x: 6, y: 5 },
            building: Building::Base,
        }
    }
    fn until(g: &mut Session, t: u64) {
        while g.world().tick() < t {
            g.advance(turn(g, ED, &[])).unwrap();
        }
    }

    #[test]
    fn transfer_is_earned_owned_atomic_and_one_way() {
        let mut g = setup();
        let unit = UnitId::new(1).unwrap();
        let dispatch = Command::Dispatch { unit };
        g.advance(turn(&g, ED, &[build()])).unwrap();
        until(&mut g, 75);
        let mut premature = g.world().clone();
        assert!(premature.issue(ED, dispatch).is_err());
        assert_eq!(premature.snapshot(), g.world().snapshot());
        until(&mut g, 80);
        let before = g.save();
        let lz = g.world().landing_zone().unwrap();
        for (p, cmd) in [
            (Player(0), dispatch),
            (ED, Command::Produce { unit: lz }),
            (ED, Command::Dispatch { unit: lz }),
        ] {
            let mut w = g.world().clone();
            assert!(w.issue(p, cmd).is_err());
            assert_eq!(w.snapshot(), g.world().snapshot());
        }
        let mut distant = g.world().clone();
        distant.units.get_mut(&unit).unwrap().pos = Pos { x: 20, y: 20 };
        assert_eq!(distant.issue(ED, dispatch), Err(Error::Blocked));
        let mut remote = Session::restore(g.world().land().clone(), &before).unwrap();
        // Both peers consume the duplicate sequence. Only one charge
        // and one passenger can leave this world.
        let t = turn(&g, ED, &[dispatch, dispatch]);
        let frame = wire::encode(&t).unwrap();
        assert_eq!(frame[11], 13);
        let mut truncated = frame.clone();
        truncated.pop();
        assert!(wire::decode(&truncated).is_err());
        let mut tape = Recorder::start(Vec::new(), &g).unwrap();
        g.capture_frames();
        let ticks = g.advance(t.clone()).unwrap();
        remote.advance(wire::decode(&frame).unwrap()).unwrap();
        assert_eq!(g.save(), remote.save());
        tape.record(&t, &ticks).unwrap();
        assert!(g.frame(0).unit(unit).is_none());
        assert_eq!(g.frame(1).delivery(), None);
        assert_eq!(
            g.frame(2).delivery(),
            Some((unit, Pos { x: 20, y: 16 }, 5000))
        );
        assert_eq!(g.world().credits(ED), 4500);
        assert!(g.world().clone().issue(ED, dispatch).is_err());
        // Rewriting the balance or moving departure before the offer
        // cannot produce a second spendable copy of the shipment.
        for field in 0..3 {
            let mut bad = g.world().clone();
            match field {
                0 => bad.credits[1] += PAYLOAD,
                1 => bad.freight.as_mut().unwrap().sent = 75,
                _ => bad.freight.as_mut().unwrap().sent = 0,
            }
            assert!(World::restore(bad.land().clone(), &bad.snapshot()).is_err());
        }
        let tape = tape.finish().unwrap();
        let played = replay::play(g.world().land().clone(), &tape[..], |_| {}).unwrap();
        assert_eq!(played.save(), g.save());
    }
    #[test]
    #[ignore = "release cross-platform training replay"]
    fn transport_interchange() {
        let g =
            crate::interchange::mission_with_orders(setup(), "transportlesson", 600, |g| {
                match g.world().tick() {
                    0 => turn(g, ED, &[build()]),
                    80 => turn(
                        g,
                        ED,
                        &[Command::Dispatch {
                            unit: UnitId::new(1).unwrap(),
                        }],
                    ),
                    _ => turn(g, ED, &[]),
                }
            });
        assert!(g.objective().complete());
    }
}
