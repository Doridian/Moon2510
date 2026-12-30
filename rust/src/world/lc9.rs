//! Golan mission. Monitor the three ion tanks, technician, and UCS
//! headquarters by stable ID. Replacements cannot satisfy the objective.
use super::*;
const INITIAL: u32 = 564;
const UCS: Player = Player(0);
const LC: Player = Player(1);
#[derive(Clone, Debug)]
pub(crate) struct Golan {
    pub points: [Pos; 15],
    pub tracked: [UnitId; 5],
    pub profiles: [Combat; 10],
    pub threshold: u16,
    pub recovers: bool,
    pub damage: u16,
    pub issued: [u32; 2],
    pub arrivals: BTreeMap<UnitId, u8>,
}
impl Golan {
    pub(super) fn remove(&mut self, id: UnitId) {
        self.arrivals.remove(&id);
    }
    pub(super) fn recover(&mut self) {
        // CActive::recover. At full damage only certain models recover.
        if self.recovers || self.damage < 1024 {
            self.damage = self.damage.saturating_sub(1);
        }
    }
    pub(super) fn hits_hq(&self, id: UnitId, target: UnitId) -> bool {
        self.tracked[..3].contains(&id) && self.tracked[4] == target
    }
    pub(super) fn strike(&mut self, damage: u16) {
        // CActive::own_take_shot, effect 12. Golan has no shield.
        self.damage = self
            .damage
            .saturating_add(damage.saturating_mul(10))
            .min(1024);
    }
}
impl World {
    pub fn lc9(&self) -> bool {
        self.golan.is_some()
    }
    pub fn lc9_point(&self, i: usize) -> Option<Pos> {
        self.golan.as_ref()?.points.get(i).copied()
    }
    pub fn lc9_tech(&self) -> Option<UnitId> {
        self.unit(self.golan.as_ref()?.tracked[3]).map(Unit::id)
    }
    pub fn lc9_hq(&self) -> Option<UnitId> {
        self.unit(self.golan.as_ref()?.tracked[4]).map(Unit::id)
    }
    pub fn lc9_is_ion(&self, id: UnitId) -> bool {
        self.golan
            .as_ref()
            .is_some_and(|g| g.tracked[..3].contains(&id))
    }
    pub fn lc9_ions(&self) -> [Option<UnitId>; 3] {
        std::array::from_fn(|i| self.unit(self.golan.as_ref()?.tracked[i]).map(Unit::id))
    }
    pub fn lc9_arrival(&self, u: &Unit) -> Option<usize> {
        self.golan
            .as_ref()?
            .arrivals
            .get(&u.id)
            .copied()
            .map(usize::from)
    }
    pub fn lc9_issued(&self) -> [u32; 2] {
        self.golan.as_ref().map_or([0; 2], |g| g.issued)
    }
    pub fn lc9_electronics(&self) -> Option<(u16, u16)> {
        let g = self.golan.as_ref()?;
        self.lc9_hq()?;
        Some((g.damage, g.threshold))
    }
    pub fn lc9_disabled(&self) -> bool {
        self.lc9_electronics().is_some_and(|(d, t)| d > t)
    }
    pub fn lc9_at_hq(&self) -> bool {
        let Some(g) = &self.golan else { return false };
        self.unit(g.tracked[3]).is_some_and(|u| {
            (g.points[4].x..=g.points[5].x).contains(&u.pos.x)
                && (g.points[4].y..=g.points[5].y).contains(&u.pos.y)
        })
    }
    pub(crate) fn set_lc9(&mut self, g: Golan, defender: Product) -> Result<(), Error> {
        self.golan = Some(g);
        for u in self.units.values_mut() {
            if matches!(u.role,Role::Lc(s,_) if s.guns>0) {
                u.air.weapon = AirWeapon::Shared;
            }
        }
        self.set_lc(defender, None)
    }
    pub(super) fn lc9_rally_valid(&self, u: &Unit, p: Pos) -> bool {
        self.golan.as_ref().is_some_and(|g| {
            u.player == UCS
                && u.combat.weapon.is_some()
                && [8, 11, 12, 13].iter().any(|&i| g.points[i] == p)
        })
    }
    fn column(&mut self, point: usize, first: usize, count: u32) {
        let origin = self.lc9_point(point).expect("invasion point");
        let allied = first == 8;
        let p = if allied { LC } else { UCS };
        for (n, at) in self
            .shore_tiles(origin, count as usize)
            .into_iter()
            .enumerate()
        {
            if self.require_spare_id().is_err() {
                break;
            }
            let Ok(id) = self.place_vehicle(p, at, false) else {
                continue;
            };
            let g = self.golan.as_mut().expect("LC9");
            let k = first + n % if allied { 2 } else { 4 };
            let c = g.profiles[k];
            g.issued[usize::from(p.0)] += 1;
            g.arrivals.insert(id, k as u8);
            self.apply_profile(id, c);
        }
        self.refresh_vision();
    }
    pub(crate) fn lc9_events(&mut self, t: u64) {
        if t.is_multiple_of(9600) {
            let delta = self.lc8_armed(LC).saturating_sub(self.lc8_armed(UCS));
            let blocks = (u64::from(delta / 4) + (t / 9600 - 1) / 4).min(24) / 2;
            if blocks > 0 {
                self.column(6, 0, 4 * blocks as u32);
                self.column(11, 4, 4 * blocks as u32);
            }
        }
        if t.is_multiple_of(18000) {
            self.column(14, 8, 16);
        }
        if t.is_multiple_of(6000) {
            let key = [8, 11, 12, 13][usize::from(self.draw_random() % 4)];
            self.lc_rally(self.lc9_point(key).expect("attack route"));
        }
    }
    pub(super) fn write_lc9(&self, b: &mut Vec<u8>) {
        let g = self.golan.as_ref().expect("LC9");
        for p in g.points {
            b.extend(p.x.to_le_bytes());
            b.extend(p.y.to_le_bytes());
        }
        for id in g.tracked {
            b.extend(id.get().to_le_bytes());
        }
        for p in g.profiles {
            snapshot::write_combat(b, p);
        }
        b.extend(g.threshold.to_le_bytes());
        b.push(u8::from(g.recovers));
        b.extend(g.damage.to_le_bytes());
        for n in g.issued {
            b.extend(n.to_le_bytes())
        }
        b.extend((g.arrivals.len() as u32).to_le_bytes());
        for (id, n) in &g.arrivals {
            b.extend(id.get().to_le_bytes());
            b.push(*n);
        }
    }
    pub(super) fn read_lc9(&mut self, i: &mut snapshot::Reader<'_>) -> Result<(), Error> {
        let bad = Error::InvalidSnapshot;
        let mut points = [Pos { x: 0, y: 0 }; 15];
        for p in &mut points {
            *p = i.pos()?;
        }
        let tracked = [i.id()?, i.id()?, i.id()?, i.id()?, i.id()?];
        let mut profiles = [Combat::STOCK; 10];
        for c in &mut profiles {
            *c = i.combat()?;
        }
        let threshold = u16::from_le_bytes(i.take()?);
        let recovers = i.flag()?;
        let damage = u16::from_le_bytes(i.take()?);
        let issued = [u32::from_le_bytes(i.take()?), u32::from_le_bytes(i.take()?)];
        let n = u32::from_le_bytes(i.take()?) as usize;
        if n > self.units.len() {
            return Err(bad);
        }
        let mut arrivals = BTreeMap::new();
        let mut last = INITIAL;
        for _ in 0..n {
            let id = i.id()?;
            let [kind] = i.take()?;
            if id.get() <= last || kind >= 10 {
                return Err(bad);
            }
            last = id.get();
            arrivals.insert(id, kind);
        }
        self.golan = Some(Golan {
            points,
            tracked,
            profiles,
            threshold,
            recovers,
            damage,
            issued,
            arrivals,
        });
        Ok(())
    }
    pub(super) fn validate_lc9(&self) -> Result<(), Error> {
        let Some(g) = &self.golan else { return Ok(()) };
        let bad = Error::InvalidSnapshot;
        let k = self.lc_kit.ok_or(bad)?;
        if k.initial != INITIAL
            || k.factories != 8
            || k.mines != 12
            || k.profiles.is_some()
            || g.damage > 1024
            || g.threshold >= 1024
            || self.tick == 0 && g.damage != 0
            || g.profiles
                .iter()
                .any(|c| !c.valid(false) || c.weapon.is_none())
            || g.points
                .iter()
                .any(|at| at.x >= self.land.width() || at.y >= self.land.height())
            || g.points[4].x > g.points[5].x
            || g.points[4].y > g.points[5].y
            || u64::from(g.issued[0]) > self.tick / 9600 * 96
            || u64::from(g.issued[1]) > self.tick / 18000 * 16
            || u64::from(INITIAL)
                + u64::from(self.accounts[1].production[0].launched)
                + g.issued.map(u64::from).iter().sum::<u64>()
                != u64::from(self.last_id)
        {
            return Err(bad);
        }
        for (i, &id) in g.tracked.iter().enumerate() {
            if id.get() > INITIAL || g.tracked[..i].contains(&id) {
                return Err(bad);
            }
            let Some(u) = self.unit(id) else {
                if self.tick == 0 {
                    return Err(bad);
                }
                continue;
            };
            if i == 4 {
                if !u.is_outpost()
                    || u.player != UCS
                    || !u.tiles().any(|t| t == g.points[10])
                    || u.combat.shield.is_some()
                {
                    return Err(bad);
                }
            } else if u.player != LC
                || u.building().is_some()
                || u.is_aircraft()
                || i < 3 && !u.ion_weapon()
                || i == 3 && u.combat.weapon.is_some()
                || self.tick == 0 && u.pos != g.points[i]
            {
                return Err(bad);
            }
        }
        let mut live = [0; 2];
        for (&id, &which) in &g.arrivals {
            let u = self.unit(id).ok_or(bad)?;
            let owner = usize::from(which >= 8);
            if usize::from(u.player.0) != owner
                || u.combat != g.profiles[usize::from(which)]
                || u.is_aircraft()
                || !matches!(
                    u.role,
                    Role::Vehicle {
                        kind: VehicleKind::Profiled,
                        cargo: 0,
                        ..
                    }
                )
            {
                return Err(bad);
            }
            live[owner] += 1;
        }
        if live.into_iter().zip(g.issued).any(|(n, total)| n > total) {
            return Err(bad);
        }
        Ok(())
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn ion_damage_recovers_below_full_and_uses_a_strict_threshold() {
        let mut w = World::new(Land::flat(32, 32).unwrap(), 0);
        let tracked = std::array::from_fn(|i| {
            w.spawn(if i == 4 { UCS } else { LC }, Pos { x: i as u16, y: 1 })
                .unwrap()
        });
        let mut g = Golan {
            points: [Pos { x: 0, y: 0 }; 15],
            tracked,
            profiles: [Combat::STOCK; 10],
            threshold: 500,
            recovers: false,
            damage: 0,
            issued: [0; 2],
            arrivals: BTreeMap::new(),
        };
        g.points[4] = Pos { x: 2, y: 0 };
        g.points[5] = Pos { x: 3, y: 1 };
        assert!(g.hits_hq(tracked[0], tracked[4]));
        assert!(!g.hits_hq(tracked[3], tracked[4]));
        assert!(!g.hits_hq(tracked[0], tracked[1]));
        g.strike(50);
        w.golan = Some(g);
        assert!(w.lc9_at_hq());
        assert_eq!(w.lc9_electronics(), Some((500, 500)));
        assert!(!w.lc9_disabled());
        w.golan.as_mut().unwrap().strike(1);
        assert!(w.lc9_disabled());
        for _ in 0..10 {
            w.golan.as_mut().unwrap().recover();
        }
        assert!(!w.lc9_disabled());
        let mut g = w.golan.take().unwrap();
        g.strike(u16::MAX);
        g.recover();
        assert_eq!(g.damage, 1024);
        g.recovers = true;
        g.recover();
        assert_eq!(g.damage, 1023);
    }
}

#[cfg(test)]
fn opening() -> crate::session::Session {
    let mut w = World::new(Land::flat(32, 32).unwrap(), 12);
    let plain = Combat {
        max_hp: 100,
        armor: 0,
        sight: 4,
        travel: Travel::Instant,
        max_temperature: 0,
        electronics: None,
        shield: None,
        weapon: None,
    };
    let gun = Weapon {
        damage: 40,
        delay: 40,
        range: 8.into(),
        rounds: 1,
        harm: 2,
        magazine: None,
        effect: Effect::Direct,
        burst_hold: None,
    };
    let equipped = Combat {
        travel: Travel::Vehicle { straight: 10 },
        weapon: Some(gun),
        ..plain
    };
    let ion = Combat {
        weapon: Some(Weapon {
            effect: Effect::Ion(IonSpeed::Updated),
            harm: 5,
            burst_hold: Some(0),
            ..gun
        }),
        ..equipped
    };
    for i in 0..564u16 {
        let at = Pos {
            x: i % 32,
            y: i / 32,
        };
        if i < 102 {
            let kind = match i {
                0..=7 => 33,
                8..=19 => 31,
                _ => 0,
            };
            let site = LcSite {
                kind,
                footprint: Footprint::SINGLE,
                guns: 0,
                generation: 0,
                demand: 0,
                panels: 0,
                battery_room: 0,
                loading_ticks: if kind == 31 { 20 } else { 0 },
                sale_ticks: if kind == 31 { 5 } else { 0 },
            };
            w.lc_structure(at, site, plain).unwrap();
        } else if i < 509 {
            let id = w.outpost(at, false, Footprint::SINGLE).unwrap();
            w.set_initial_profile(id, plain, 100).unwrap();
        } else {
            let id = w.spawn(if i < 538 { LC } else { UCS }, at).unwrap();
            let profile = match i {
                509..=511 => ion,
                512 => plain,
                _ => equipped,
            };
            w.set_initial_profile(id, profile, 100).unwrap();
        }
    }

    let tracked = [510, 511, 512, 513, 103].map(|id| UnitId::new(id).unwrap());
    let mut points = [Pos { x: 22, y: 22 }; 15];
    for (i, id) in tracked.iter().enumerate() {
        points[if i == 4 { 10 } else { i }] = w.unit(*id).unwrap().pos;
    }
    let kit = Golan {
        points,
        tracked,
        profiles: [equipped; 10],
        threshold: 512,
        recovers: true,
        damage: 0,
        issued: [0; 2],
        arrivals: BTreeMap::new(),
    };
    crate::session::Session::start_lc9(
        w,
        kit,
        Product {
            price: 10,
            ticks: 20,
            combat: equipped,
        },
    )
    .unwrap()
}

#[test]
fn restore_requires_ion_mounts_on_all_three_tracked_tanks() {
    let game = opening();
    let restore = |w: &World| World::restore(w.land().clone(), &w.snapshot());
    let w = restore(game.world()).unwrap();
    for id in w.lc9_ions().map(Option::unwrap) {
        let mut forged = w.clone();
        let combat = &mut forged.units.get_mut(&id).unwrap().combat;
        combat.weapon.as_mut().unwrap().effect = Effect::Direct;
        assert!(combat.valid(false));
        assert!(forged.validate_lc9().is_err());
        assert!(matches!(restore(&forged), Err(Error::InvalidSnapshot)));
    }
}

#[test]
#[ignore = "release cross-platform campaign replay"]
fn technician_interchange() {
    let end = crate::interchange::mission(opening(), "ion", 40);
    assert!(end.world().lc9_ions().iter().all(Option::is_some));
}
