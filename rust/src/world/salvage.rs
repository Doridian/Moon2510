//! TutorialED2mis gives the player one team at a time. Reference the
//! specific deployed actors by ID, even after disposal and ownership changes.
use super::*;
const HUMAN: Player = Player(1);
const STAFF: Player = Player(2);
const TARGET: Player = Player(0);
#[derive(Clone, Copy, Debug, Default)]
pub(super) struct Salvage {
    stage: u8,
    disabled: u16,
    channel: [u16; 3], // hacker, repairer, ion gun
}
fn building(n: u32) -> bool {
    matches!(n, 1 | 2 | 6 | 7 | 11 | 15)
}
fn team(n: u32, stage: u8) -> Player {
    match n {
        1..=5 => HUMAN,
        8 if stage == 3 => HUMAN,
        9 | 10 if stage == 2 => HUMAN,
        8..=10 => STAFF,
        _ => TARGET,
    }
}
impl World {
    pub fn tutorial_ed2(&self) -> bool {
        self.salvage.is_some()
    }
    pub fn salvage_stage(&self) -> u8 {
        self.salvage.map_or(0, |v| v.stage)
    }
    pub fn salvage_work(&self, id: UnitId) -> u16 {
        self.salvage
            .and_then(|d| d.channel.get(id.get().checked_sub(8)? as usize).copied())
            .unwrap_or(0)
    }
    pub(crate) fn set_salvage(&mut self) -> Result<(), Error> {
        self.scenario = Scenario::Salvage;
        self.credits = [0; 16];
        self.salvage = Some(Salvage::default());
        self.validate_salvage()
    }
    pub(super) fn salvage_disabled(&self, u: &Unit) -> bool {
        self.salvage.is_some_and(|d| {
            d.disabled
                .checked_shr(u.id.get())
                .is_some_and(|bits| bits & 1 != 0)
        })
    }
    pub fn salvage_counts(&self) -> [usize; 2] {
        let mut counts = [0; 2];
        for u in self.units().filter(|u| u.player == HUMAN) {
            counts[usize::from(u.is_outpost())] += 1;
        }
        counts
    }
    pub(crate) fn salvage_change(&mut self, stage: u8) {
        let Some(d) = &mut self.salvage else { return };
        d.stage = stage;
        if stage < 2 {
            return;
        }
        d.channel = [0; 3];
        d.disabled = 0;
        for u in self.units.values_mut() {
            u.player = if stage == 3 && u.player == HUMAN {
                STAFF
            } else {
                team(u.id.get(), stage)
            };
            stop(u);
        }
        self.refresh_vision()
    }
    pub fn salvage_sellable(&self, id: UnitId) -> bool {
        self.salvage_stage() == 1 && id.get() <= 2 && self.unit(id).is_some()
    }
    pub(super) fn salvage_sell(&mut self, id: UnitId) -> Result<(), Error> {
        if !self.salvage_sellable(id) {
            return Err(Error::WrongUnitType);
        }
        self.units.remove(&id);
        self.refresh_vision();
        Ok(())
    }
    pub fn salvage_action(&self, actor: &Unit, target: &Unit) -> bool {
        let Some(d) = self.salvage else { return false };
        if actor.player != HUMAN {
            return false;
        }
        let n = target.id.get();
        match (d.stage, actor.id.get(), n) {
            (0, 3..=5, 2) => true,
            (2, 9 | 10, 11..=15) => {
                target.player == TARGET && self.disabled(target) == (actor.id.get() == 9)
            }
            (3, 8, 6 | 7) => target.player == TARGET,
            _ => false,
        }
    }
    pub(super) fn salvage_redirect(&mut self, id: UnitId, order: Order) {
        if self.unit(id).is_some_and(|u| u.order() != order)
            && let Some(d) = &mut self.salvage
            && let Some(idx) = id.get().checked_sub(8)
            && let Some(t) = d.channel.get_mut(idx as usize)
        {
            *t = 0
        }
    }
    pub(super) fn tick_salvage(&mut self) {
        // No lethal combat in this training yard. Use explicit target orders
        // and actual approach paths, with an uninterrupted interaction timer.
        for n in [3, 4, 5, 8, 9, 10] {
            let id = UnitId::new(n).expect("training roster");
            let Some(u) = self.unit(id) else { continue };
            let Order::Attack(target) = u.order() else {
                // Fog can cancel a channel without an explicit Stop command.
                if n >= 8 {
                    self.salvage.as_mut().expect("training").channel[(n - 8) as usize] = 0
                }
                continue;
            };
            let Some(t) = self.unit(target) else { continue };
            if !self.attack_position(u, u.pos, t) {
                continue;
            }
            if n < 6 {
                self.units.remove(&id);
                continue;
            }
            let duration = duration(u);
            let d = self.salvage.as_mut().expect("training");
            let progress = &mut d.channel[(n - 8) as usize];
            *progress += 1;
            if *progress < duration {
                continue;
            }
            *progress = 0;
            if n == 10 {
                d.disabled |= 1 << target.get();
            } else {
                d.disabled &= !(1 << target.get());
                self.units.get_mut(&target).expect("target").player = HUMAN;
            }
            stop(self.units.get_mut(&id).expect("specialist"));
        }
    }
    pub(super) fn write_salvage(&self, b: &mut Vec<u8>) {
        let Some(d) = self.salvage else { return };
        b.push(d.stage);
        b.extend(d.disabled.to_le_bytes());
        for t in d.channel {
            b.extend(t.to_le_bytes())
        }
    }
    pub(super) fn read_salvage(&mut self, r: &mut snapshot::Reader<'_>) -> Result<(), Error> {
        let [stage] = r.take()?;
        let disabled = u16::from_le_bytes(r.take()?);
        let mut channel = [0; 3];
        for n in &mut channel {
            *n = u16::from_le_bytes(r.take()?);
        }
        self.salvage = Some(Salvage {
            stage,
            disabled,
            channel,
        });
        Ok(())
    }
    pub(super) fn validate_salvage(&self) -> Result<(), Error> {
        let d = self.salvage.ok_or(Error::InvalidSnapshot)?;
        if self.participants != 7
            || self.recipe.is_some()
            || self.last_id != 15
            || d.stage > 3
            || self.tick < [0, 123, 185, 247][d.stage as usize]
            || self.income != [0; 16]
            || self.credits != [0; 16]
            || d.disabled != 0 && (d.stage != 2 || d.disabled & 0x7ff != 0)
            || self.units().any(|u| {
                u.layer != Layer::Surface
                    || u.hp != u.max_hp()
                    // Ion practice uses the scripted disabled mask. Only
                    // the weather can warm a hull, including before dusk.
                    || u.temperature > self.peak_temperature(u.combat.max_temperature)
                    || u.electronic_damage != 0
                    || u.check.is_some()
                    || u.is_outpost() != building(u.id.get())
                    || u.is_dormant()
                    || !matches!(
                        u.role,
                        Role::Outpost { .. }
                            | Role::Vehicle {
                                kind: VehicleKind::Profiled,
                                cargo: 0,
                                reload: 0,
                                ..
                            }
                    )
                    || match u.order() {
                        Order::Idle => false,
                        Order::Move(_) => u.player != HUMAN,
                        Order::Attack(id) => {
                            self.unit(id).is_none_or(|t| !self.salvage_action(u, t))
                        }
                        _ => true,
                    }
            })
        {
            return Err(Error::InvalidSnapshot);
        }
        for n in 1..=15 {
            let id = UnitId::new(n).expect("training roster");
            let Some(u) = self.unit(id) else {
                if n > 5 || n <= 2 && d.stage == 0 {
                    return Err(Error::InvalidSnapshot);
                }
                continue;
            };
            let transferred = match (d.stage, n) {
                (2, 11..=15) | (3, 6 | 7) => u.player == HUMAN,
                (3, 11..=15) => u.player == STAFF,
                _ => false,
            };
            let work = self.salvage_work(id);
            if (n <= 5 && d.stage >= 2)
                || (3..=5).contains(&n) && d.stage >= 1
                || u.ion_weapon() != (n == 10)
                || u.player != team(n, d.stage) && !transferred
                || self.disabled(u) && u.player != TARGET
                || work != 0
                    && (!matches!(u.order(), Order::Attack(_))
                        || work >= duration(u)
                        || matches!(u.order(),Order::Attack(id) if self.unit(id).is_none_or(|t|!self.attack_position(u,u.pos,t)))
                        || u64::from(work) > self.tick)
                || d.stage == 3 && n >= 11 && u.player != STAFF
            {
                return Err(Error::InvalidSnapshot);
            }
        }
        Ok(())
    }
}
fn stop(u: &mut Unit) {
    if let Role::Vehicle { order, .. } = &mut u.role {
        *order = Order::Idle;
    }
    u.travel_progress = 0;
}
fn duration(u: &Unit) -> u16 {
    match u.id.get() {
        10 => u16::from(u.fire_delay()).max(1),
        9 => 40,
        _ => 80,
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::{
        mesh::Footprint,
        replay::{self, Recorder},
        session::Session,
        skirmish::salvage_orders,
        turns::{Host, MachineId, OrderSource},
    };
    use std::io::Write;

    fn opening() -> Session {
        opening_on(Land::flat(32, 32).unwrap(), 0)
    }

    fn opening_on(land: Land, max_temperature: u16) -> Session {
        let mut w = World::new(land, 12);
        for (i, (x, y)) in [
            (2, 4),
            (5, 4),
            (4, 7),
            (5, 7),
            (6, 7),
            (21, 4),
            (24, 4),
            (22, 7),
            (10, 17),
            (14, 17),
            (10, 22),
            (12, 23),
            (14, 24),
            (16, 23),
            (18, 22),
        ]
        .into_iter()
        .enumerate()
        {
            let n = i as u32 + 1;
            let at = Pos { x, y };
            let owner = team(n, 0);
            if building(n) {
                w.hostile_outpost(owner, at, false, Footprint::SINGLE)
                    .unwrap();
            } else {
                let c = Combat {
                    max_temperature,
                    weapon: (n == 10).then(|| Weapon {
                        effect: Effect::Ion(IonSpeed::Updated),
                        harm: 5,
                        burst_hold: Some(0),
                        ..Weapon::test_gun()
                    }),
                    ..Combat::STOCK
                };
                w.spawn_profile(owner, at, c, 100).unwrap();
            }
        }
        Session::start_salvage(w).unwrap()
    }

    #[test]
    fn a_recycled_jammer_cannot_leave_a_projectile_in_the_training_yard() {
        let mut w = opening().world().clone();
        w.step().unwrap();
        let jammer = w.units.remove(&UnitId::new(3).unwrap()).unwrap();
        let gun = w.units[&UnitId::new(10).unwrap()].combat.weapon.unwrap();
        let restore = |w: &World| World::restore(w.land().clone(), &w.snapshot());
        let mut w = restore(&w).unwrap();
        // Missing launchers can be legitimate in combat. This mission
        // only runs training channels and cannot advance a real shot.
        w.projectiles.push(projectile::Shot::launch(
            &jammer,
            jammer.pos,
            Pos { x: 5, y: 7 },
            gun,
            w.unit_at(Pos { x: 5, y: 7 }).unwrap(),
        ));
        assert!(matches!(restore(&w), Err(Error::InvalidSnapshot)));
    }

    #[test]
    fn salvage_requires_the_ion_mount_on_the_training_gun_only() {
        let restore = |w: &World| World::restore(w.land().clone(), &w.snapshot());
        let w = restore(opening().world()).unwrap();
        let gun = UnitId::new(10).unwrap();
        let repairer = UnitId::new(9).unwrap();
        let ion = w.units[&gun].combat.weapon.unwrap();
        let direct = Weapon {
            effect: Effect::Direct,
            ..ion
        };
        for (id, weapon) in [(gun, None), (gun, Some(direct)), (repairer, Some(ion))] {
            let mut forged = w.clone();
            let combat = &mut forged.units.get_mut(&id).unwrap().combat;
            combat.weapon = weapon;
            assert!(combat.valid(false));
            assert!(forged.validate_salvage().is_err());
            assert!(matches!(restore(&forged), Err(Error::InvalidSnapshot)));
        }
    }

    #[test]
    fn salvage_allows_residual_warmth_but_rejects_heat_above_the_daytime_peak() {
        let land = Land::flat(32, 32).unwrap().with_climate(6);
        let mut w = opening_on(land, 345).world().clone();
        let gun = UnitId::new(10).unwrap();
        let restore = |w: &World| World::restore(w.land().clone(), &w.snapshot());
        assert_eq!(w.units[&gun].temperature(), Some((145, 345)));
        w.tick = (184 - 96) * 64 - 1;
        // The weather refresh starts cooling after combat on the first tick.
        for _ in 0..11 {
            w.step().unwrap();
        }
        let mut w = restore(&w).unwrap();
        assert_eq!(w.ambient_temperature(345), 139);
        assert_eq!(w.units[&gun].temperature(), Some((144, 345)));
        w.units.get_mut(&gun).unwrap().temperature = 146;
        assert!(w.validate_salvage().is_err());
        assert!(matches!(restore(&w), Err(Error::InvalidSnapshot)));
    }

    #[test]
    fn salvage_rejects_combat_damage_on_the_ion_gun() {
        let mut w = opening().world().clone();
        let gun = UnitId::new(10).unwrap();
        let profile = &mut w.units.get_mut(&gun).unwrap().combat;
        profile.max_temperature = 450;
        profile.electronics = Some(Electronics {
            threshold: 400,
            recovers: false,
        });
        w.step().unwrap();
        let restore = |w: &World| World::restore(w.land().clone(), &w.snapshot());
        let w = restore(&w).unwrap();
        for (heat, cooling, damage) in [(1, 10, 0), (0, 0, 1)] {
            let mut forged = w.clone();
            let u = forged.units.get_mut(&gun).unwrap();
            u.temperature = heat;
            u.cooling = cooling;
            u.electronic_damage = damage;
            assert!(forged.validate_salvage().is_err());
            assert!(matches!(restore(&forged), Err(Error::InvalidSnapshot)));
        }
    }

    #[test]
    fn salvage_interchange() {
        let mut game = opening();
        let land = game.world().land().clone();
        let mut tape = Recorder::start(Vec::new(), &game).unwrap();
        let mut trace = Vec::new();
        let mut mid = None;
        let mut saw_channel = false;
        let mut sold = false;
        let human = UnitId::new(1).unwrap();
        let sale = Command::Produce { unit: human };
        assert!(game.world().clone().issue(HUMAN, sale).is_err());
        while !game.finished() && game.world().tick() < 2000 {
            let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
            let mut src = OrderSource::new(MachineId(1), game.next_sequences()[1]).unwrap();
            for cmd in salvage_orders(game.world(), HUMAN) {
                if cmd == sale {
                    let mut preview = game.world().clone();
                    assert!(preview.issue(TARGET, sale).is_err());
                    preview.issue(HUMAN, sale).unwrap();
                    assert!(preview.issue(HUMAN, sale).is_err());
                    sold = true;
                }
                host.submit(src.issue(cmd).unwrap()).unwrap();
            }
            let turn = host.seal().unwrap();
            let ticks = game.advance(turn.clone()).unwrap();
            tape.record(&turn, &ticks).unwrap();
            for t in ticks {
                writeln!(trace, "{t}").unwrap();
            }
            let save = game.save();
            if game.world().tick() == 250 {
                mid = Some(save.clone());
            }
            if let Some(u) = game
                .world()
                .units()
                .find(|u| game.world().salvage_work(u.id()) > 0)
            {
                let mut w = game.world().clone();
                let n = w.salvage_work(u.id());
                w.issue(HUMAN, u.command().unwrap()).unwrap();
                assert_eq!(w.salvage_work(u.id()), n);
                w.issue(HUMAN, Command::Stop { unit: u.id() }).unwrap();
                assert_eq!(w.salvage_work(u.id()), 0);
                w.salvage.as_mut().unwrap().channel[(u.id().get() - 8) as usize] = n;
                assert!(World::restore(land.clone(), &w.snapshot()).is_err());
                saw_channel = true;
            }
            game = Session::restore(land.clone(), &save).unwrap();
            assert!(save == game.save());
        }
        assert!(game.finished() && saw_channel && sold);
        assert_eq!(game.world().salvage_counts(), [1, 2]);
        let rec = tape.finish().unwrap();
        let mut played = Vec::new();
        let end = replay::play(land, &rec[..], |t| writeln!(played, "{t}").unwrap()).unwrap();
        assert!(trace == played && game.save() == end.save());
        if let Some(dir) = std::env::var_os("MOON_TEST_OUTPUT") {
            for (suffix, bytes) in [
                (".rec", rec),
                (".txt", trace),
                ("-mid.save", mid.unwrap()),
                (".save", end.save()),
            ] {
                std::fs::write(
                    std::path::Path::new(&dir).join(format!("salvage{suffix}")),
                    bytes,
                )
                .unwrap()
            }
        }
    }
}
