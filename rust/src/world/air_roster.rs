//! Preserve the original owners and roles of deployed campaign air assets.
//! The roster survives casualties. Production is validated by the factory ledger.
use super::*;

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
#[repr(u8)]
enum Mount {
    EnemyRotor,
    LcPlane,
    EnemyDual,
    LcDual,
    EnemyFlak,
    EnemyPlane,
    AllyPlane,
    AllyDual,
    EscortLauncher,
    EnemyLauncher,
    PartnerPlane,
    AllyAux1,
    AllyAux2,
}
use Mount::*;

const ROLES: [Mount; 13] = [
    EnemyRotor,
    LcPlane,
    EnemyDual,
    LcDual,
    EnemyFlak,
    EnemyPlane,
    AllyPlane,
    AllyDual,
    EscortLauncher,
    EnemyLauncher,
    PartnerPlane,
    AllyAux1,
    AllyAux2,
];
const MAX_UNITS: usize = 56;

#[derive(Clone, Debug, Default, Eq, PartialEq)]
pub(super) struct Wing {
    units: BTreeMap<UnitId, Mount>,
    flak: Option<Weapon>,
    launcher: Option<Weapon>,
}

impl Wing {
    fn role(&self, u: &Unit) -> Result<Option<Mount>, Error> {
        Ok(
            match (
                u.player,
                u.is_aircraft(),
                u.air.weapon,
                u.combat.weapon.is_some(),
            ) {
                (Player(0), true, AirWeapon::None, false) => {
                    Some(if u.flight.is_some_and(|f| f.rotor) {
                        EnemyRotor
                    } else {
                        EnemyPlane
                    })
                }
                (Player(2), true, AirWeapon::None, false) => Some(AllyPlane),
                (Player(3), true, AirWeapon::None, false) => Some(PartnerPlane),
                (Player(2), false, AirWeapon::Separate(gun), true) if self.flak == Some(gun) => {
                    Some(AllyAux1)
                }
                (Player(2), false, AirWeapon::Separate(gun), true)
                    if self.launcher == Some(gun) =>
                {
                    Some(AllyAux2)
                }
                (Player(2), false, AirWeapon::Shared, true) => Some(AllyDual),
                (Player(1), true, AirWeapon::None, false) => Some(LcPlane),
                (Player(0), false, AirWeapon::Shared, true) => Some(EnemyDual),
                (Player(1), false, AirWeapon::Shared, true) => Some(LcDual),
                (Player(0), false, AirWeapon::Separate(gun), false) if self.flak == Some(gun) => {
                    Some(EnemyFlak)
                }
                (Player(1), false, AirWeapon::Separate(gun), true) if self.flak == Some(gun) => {
                    Some(EscortLauncher)
                }
                (Player(0), false, AirWeapon::Separate(gun), true)
                    if self.launcher == Some(gun) =>
                {
                    Some(EnemyLauncher)
                }
                (_, false, AirWeapon::None, _) => None,
                _ => return Err(Error::InvalidSnapshot),
            },
        )
    }

    pub(super) fn write(&self, b: &mut Vec<u8>) {
        b.push(self.units.len() as u8);
        for (id, kind) in &self.units {
            b.extend(id.get().to_le_bytes());
            b.push(*kind as u8);
        }
        for gun in [self.flak, self.launcher].into_iter().flatten() {
            snapshot::write_mount(b, gun);
        }
    }

    pub(super) fn read(r: &mut snapshot::Reader<'_>) -> Result<Self, Error> {
        let [count] = r.take()?;
        if usize::from(count) > MAX_UNITS {
            return Err(Error::InvalidSnapshot);
        }
        let mut wing = Self::default();
        for _ in 0..count {
            let id = r.id()?;
            let [tag] = r.take()?;
            let kind = *ROLES.get(usize::from(tag)).ok_or(Error::InvalidSnapshot)?;
            if wing
                .units
                .last_key_value()
                .is_some_and(|(&last, _)| last >= id)
            {
                return Err(Error::InvalidSnapshot);
            }
            wing.units.insert(id, kind);
        }
        if wing
            .units
            .values()
            .any(|&m| matches!(m, EnemyFlak | EscortLauncher | AllyAux1))
        {
            wing.flak = Some(r.mount()?);
        }
        if wing
            .units
            .values()
            .any(|&m| matches!(m, EnemyLauncher | AllyAux2))
        {
            wing.launcher = Some(r.mount()?);
        }
        Ok(wing)
    }
}

impl World {
    /// Some campaign maps preserve the original aircraft and gun assignments
    /// even after losses. Synthetic maps may have smaller deployments.
    pub fn tracks_air_roster(&self) -> bool {
        self.wing.is_some() || self.supply.is_some()
    }

    // Only compare survivors of the opening deployment. Later arrivals and
    // paid units have their own validation. LC4 and LC6 check the new owner
    // of the captured HQ or radar vehicle against the mission timeline.
    pub(super) fn matches_placements(&self, opening: &World, transferable: Option<UnitId>) -> bool {
        self.units()
            .take_while(|u| u.id.get() <= opening.last_id)
            .all(|u| {
                opening.unit(u.id).is_some_and(|placed| {
                    (Some(u.id) == transferable || u.player == placed.player)
                        && u.combat == placed.combat
                        && u.air.weapon == placed.air.weapon
                        && u.flight.map(|f| f.rotor) == placed.flight.map(|f| f.rotor)
                        && u.is_outpost() == placed.is_outpost()
                        && u.building() == placed.building()
                        && (u.building().is_none()
                            || (u.pos == placed.pos && u.footprint() == placed.footprint()))
                })
            })
    }

    pub(crate) fn matches_skirmish_placements(&self, opening: &World) -> bool {
        if self.tunnels_enabled()
            || self.participants != opening.participants
            || match (&self.placed_products, &opening.placed_products) {
                (Some(current), Some(initial)) => !current.same_opening(initial),
                (None, None) => false,
                _ => true,
            }
            || self.last_id < opening.last_id
            || !self.matches_placements(opening, None)
        {
            return false;
        }
        // Generic deployments issue a contiguous prefix of profiled vehicles
        // and structures. Only factories can add IDs, even if since destroyed.
        let mut producers = [false; 16];
        for factory in opening.units().filter(|u| u.is_factory()) {
            producers[usize::from(factory.player.0)] = true;
        }
        self.units().all(|u| {
            if u.layer != Layer::Surface {
                return false;
            }
            if u.id.get() > opening.last_id {
                if self.placed_courier(u.id) {
                    return self.valid_placed_courier(u);
                }
                return producers[usize::from(u.player.0)]
                    && self
                        .placed_product(u.player)
                        .map_or_else(|| u.arena_gun(), |design| design.matches(u));
            }
            let placed = &opening.units[&u.id];
            u.self_repair == placed.self_repair
                && u.linked_guns == placed.linked_guns
                && u.belt.map(|b| b.capacity) == placed.belt.map(|b| b.capacity)
                && u.grid_site() == placed.grid_site()
                && (u.is_factory()
                    || self.placed_tower(u)
                    || self.placed_grid_site(u)
                    || self.placed_lc_site(u)
                        && matches!((&u.role,&placed.role),(Role::Lc(a,_),Role::Lc(b,_)) if a==b)
                    || matches!(
                        u.role,
                        Role::Vehicle {
                            kind: VehicleKind::Profiled,
                            ..
                        }
                    ))
        })
    }

    pub(super) fn matches_alliance_opening(&self, opening: &World) -> bool {
        self.constructor_id.is_some()
            && self.constructor_id == opening.constructor_id
            && self.kit.map(|k| k.builder) == opening.kit.map(|k| k.builder)
            && self.matches_placements(opening, None)
    }

    fn matches_mission(&self, opening: &World) -> bool {
        match self.scenario {
            Scenario::Ed3 => self.matches_ed3_deployment(opening),
            Scenario::Ed6 => self.matches_ed6_deployment(opening),
            Scenario::Ed7 => self.matches_ed7_deployment(opening),
            Scenario::Ed10 => self.matches_ed10_deployment(opening),
            // LC3 has no arrivals or transfers. A casualty removes the
            // unit but leaves the last issued ID unchanged.
            Scenario::Lc3 => {
                self.last_id == opening.last_id && self.matches_placements(opening, None)
            }
            Scenario::Lc4 => self.matches_lc4_deployment(opening),
            Scenario::Lc5 => self.matches_lc5_deployment(opening),
            Scenario::Lc6 => self.matches_lc6_deployment(opening),
            Scenario::UcsConquest if self.ucs7() || opening.ucs7() => {
                self.matches_ucs7_deployment(opening)
            }
            Scenario::UcsConquest if self.ucs8() || opening.ucs8() => {
                self.matches_ucs8_deployment(opening)
            }
            Scenario::UcsConquest if self.coalition.is_some() || opening.coalition.is_some() => {
                self.matches_coalition_deployment(opening)
            }
            _ => true,
        }
    }

    /// Compare the opening roster and immutable mission profiles, including
    /// scripted markers and future raids. Casualties and factory orders may differ.
    pub fn matches_air_roster(&self, opening: &World) -> bool {
        self.scenario == opening.scenario
            && self.wing == opening.wing
            && (self.supply.is_none() || self.matches_supply(opening))
            && self.matches_mission(opening)
            && self.wing.as_ref().is_none_or(|wing| {
                wing.units.keys().all(|&id| {
                    self.unit(id).is_none_or(|u| {
                        opening.unit(id).is_some_and(|placed| {
                            placed.combat.weapon == u.combat.weapon
                                && placed.air.weapon == u.air.weapon
                        })
                    })
                })
            })
    }

    pub(super) fn register_air_roster(&mut self) -> Result<(), Error> {
        let mut wing = Wing::default();
        for u in self.units().filter(|u| u.building().is_none()) {
            if let AirWeapon::Separate(gun) = u.air.weapon {
                // In UCS9 both auxiliary mounts belong to the ED. Assign
                // slots by first occurrence in stable deployment order.
                if u.player == Player(0) && u.can_attack_ground()
                    || u.player == Player(2) && wing.flak.is_some_and(|w| w != gun)
                {
                    wing.launcher.get_or_insert(gun);
                } else {
                    wing.flak.get_or_insert(gun);
                }
            }
            if let Some(role) = wing.role(u)? {
                wing.units.insert(u.id, role);
            }
        }
        self.wing = Some(wing);
        Ok(())
    }

    pub(super) fn validate_air_roster(&self, initial: u32) -> Result<(), Error> {
        let wing = self.wing.as_ref().ok_or(Error::InvalidSnapshot)?;
        // Only original placements count here. Validate scripted arrivals
        // against each mission's issued ID ranges separately.
        let caps: &[(Mount, u8)] = match self.scenario {
            Scenario::Ucs => &[
                (EnemyPlane, 3),
                (LcPlane, 4),
                (LcDual, 17),
                (EscortLauncher, 1),
            ],
            Scenario::TutorialUcs => &[(EnemyRotor, 1)],
            Scenario::Ed6 => &[(EnemyRotor, 12)],
            Scenario::Ed3 => &[(EnemyPlane, 6), (EscortLauncher, 5)],
            Scenario::Lc4 => &[(EnemyPlane, 4)],
            Scenario::Lc5 => &[
                (LcPlane, 1),
                (EnemyDual, 7),
                (EnemyPlane, 4),
                (AllyPlane, 3),
                (AllyDual, 6),
            ],
            Scenario::Lc6 => &[
                (LcPlane, 1),
                (EnemyDual, 9),
                (LcDual, 3),
                (EnemyFlak, 17),
                (EnemyPlane, 12),
            ],
            Scenario::Lc3 => &[(EnemyRotor, 6), (LcPlane, 5), (EnemyDual, 2), (LcDual, 5)],
            _ if self.lc2() => &[
                (EnemyRotor, 2),
                (LcPlane, 3),
                (EnemyDual, 7),
                (LcDual, 4),
                (EnemyFlak, 6),
            ],
            Scenario::UcsConquest if self.ucs9() => &[
                (EnemyPlane, 10),
                (AllyPlane, 4),
                (AllyDual, 3),
                (AllyAux1, 3),
                (AllyAux2, 3),
            ],
            Scenario::UcsConquest if self.ucs10() => &[
                (LcPlane, 6),
                (EnemyPlane, 35),
                (AllyPlane, 6),
                (PartnerPlane, 9),
            ],
            Scenario::UcsConquest if self.ucs7() => &[(EnemyRotor, 9), (LcPlane, 4)],
            Scenario::UcsConquest if self.ucs8() => {
                &[(EnemyFlak, 15), (EnemyPlane, 18), (AllyPlane, 7)]
            }
            Scenario::UcsConquest if self.siege() => &[
                (EnemyRotor, 4),
                (EnemyDual, 2),
                (EnemyFlak, 8),
                (EnemyLauncher, 4),
            ],
            Scenario::UcsConquest if self.ucs3() => &[(EnemyFlak, 2), (EnemyPlane, 6)],
            _ => return Err(Error::InvalidSnapshot),
        };
        let mut remaining = [0; ROLES.len()];
        for &(role, count) in caps {
            remaining[role as usize] = count;
        }
        if self.ucs9()
            && wing.launcher.is_some()
            && (wing.launcher == wing.flak
                || wing
                    .units
                    .values()
                    .find(|kind| matches!(kind, AllyAux1 | AllyAux2))
                    != Some(&AllyAux1))
        {
            return Err(Error::InvalidSnapshot);
        }
        for (&id, &kind) in &wing.units {
            let n = &mut remaining[kind as usize];
            if id.get() > initial
                || *n == 0
                || self.unit(id).is_some_and(|u| u.building().is_some())
            {
                return Err(Error::InvalidSnapshot);
            }
            *n -= 1;
        }
        if [wing.flak, wing.launcher]
            .into_iter()
            .flatten()
            .any(|gun| !gun.valid_anti_air())
        {
            return Err(Error::InvalidSnapshot);
        }
        for u in self
            .units()
            .filter(|u| u.id.get() <= initial && u.building().is_none())
        {
            if !self.valid_flight(u) || wing.role(u)? != wing.units.get(&u.id).copied() {
                return Err(Error::InvalidSnapshot);
            }
        }
        Ok(())
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::{archive::Archive, session::Session};
    use std::{io, path::Path};

    fn exercise(w: &World, gun: UnitId, plane: UnitId) {
        let mut w = w.clone();
        let owner = w.units[&gun].player;
        let ally = w.units[&plane].player;
        let at = w.units[&gun].pos;
        let attack = Command::Attack {
            unit: gun,
            target: plane,
        };
        assert_eq!(w.issue(owner, attack), Err(Error::UnknownUnit));
        w.issue(
            ally,
            Command::Move {
                unit: plane,
                to: at,
            },
        )
        .unwrap();
        for _ in 0..9 {
            w.step().unwrap();
        }
        assert!(w.units[&plane].in_flight());
        assert_eq!(w.issue(owner, attack), Err(Error::UnknownUnit));
        // Isolate the engagement from long-distance routing. Keep the
        // flight phase and command but place the flyer over the gun.
        w.units.get_mut(&plane).unwrap().pos = at;
        w.refresh_vision();
        let before = w.units[&plane].hp();
        w.issue(owner, attack).unwrap();
        w.step().unwrap();
        assert!(w.units[&gun].anti_air_reload().unwrap() > 0);
        if w.units[&gun]
            .air
            .separate()
            .is_some_and(|gun| gun.effect == Effect::AirPlasma)
        {
            // Both units occupy the same tile. Even here an AA round
            // gets its first collision check on the next tick.
            assert_eq!(w.units[&plane].hp(), before);
            let mut restored = World::restore(w.land().clone(), &w.snapshot()).unwrap();
            w.step().unwrap();
            restored.step().unwrap();
            assert_eq!(restored.snapshot(), w.snapshot());
        }
        assert!(w.units[&plane].hp() < before);
        let snapshot = w.snapshot();
        assert_eq!(
            World::restore(w.land().clone(), &snapshot)
                .unwrap()
                .snapshot(),
            snapshot
        );
        w.units.get_mut(&gun).unwrap().air = Default::default();
        assert!(World::restore(w.land().clone(), &w.snapshot()).is_err());
    }

    #[test]
    fn ucs1_preserves_air_support_and_rejects_an_alternate_commander() {
        let mut w = World::new(Land::flat(32, 32).unwrap(), 12);
        let chassis = Combat {
            travel: Travel::vehicle(5),
            ..Combat::STOCK
        };
        let plane = w
            .spawn_profile(Player(0), Pos { x: 24, y: 18 }, chassis, 100)
            .unwrap();
        w.configure_aviation(plane, Some(false), AirWeapon::None)
            .unwrap();
        let gun = w
            .spawn_profile(
                Player(1),
                Pos { x: 5, y: 12 },
                Combat {
                    weapon: Some(Weapon::test_gun()),
                    ..chassis
                },
                100,
            )
            .unwrap();
        w.configure_aviation(gun, None, AirWeapon::Shared).unwrap();
        let tracked = w.spawn(Player(1), Pos { x: 4, y: 5 }).unwrap();
        let mission = |id| {
            Session::new(w.clone(), 2).unwrap().with_ucs(
                id,
                Pos { x: 10, y: 5 },
                Pos { x: 10, y: 12 },
            )
        };
        assert!(mission(gun).is_err());
        let game = mission(tracked).unwrap().with_fog().unwrap();
        exercise(game.world(), gun, plane);
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_ucs1_support_and_launcher() -> io::Result<()> {
        let data = Archive::open(Path::new(&std::env::var_os("MOON_WD").unwrap()))?;
        let (m, l) = data.mission("!ds_ucsmission1")?;
        let p = data.parameters()?;
        let surface = crate::deployment::Deployment::ucs(l.clone(), &m, &p, 12)?;
        let tunnels = Session::ucs_with_tunnels(l, &m, &p, 12)?.with_fog()?;
        assert_eq!(
            surface.objective().destination(),
            tunnels.objective().destination()
        );
        let w = tunnels.world();
        assert_eq!(
            (surface.world().units().count(), w.units().count()),
            (65, 82)
        );
        assert_eq!(w.units().filter(|u| u.layer() == Layer::Tunnel).count(), 17);
        assert!(w.matches_air_roster(surface.world()));
        let mut altered = w.clone();
        altered.wing.as_mut().unwrap().units.pop_first();
        assert!(!altered.matches_air_roster(surface.world()));
        let roster = &w.wing.as_ref().unwrap().units;
        for (kind, n) in [
            (EnemyPlane, 3),
            (LcPlane, 4),
            (LcDual, 17),
            (EscortLauncher, 1),
        ] {
            assert_eq!(roster.values().filter(|&&r| r == kind).count(), n);
        }
        let plane = w
            .units()
            .find(|u| u.is_aircraft() && u.player == Player(0) && !w.visible_unit(Player(1), u))
            .unwrap();
        assert!(!plane.can_enter());
        for role in [EscortLauncher, LcDual] {
            let gun = roster.iter().find(|(_, kind)| **kind == role).unwrap().0;
            exercise(w, *gun, plane.id);
        }
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_ucs7_manual_ground_and_ship_aa() -> io::Result<()> {
        let data = Archive::open(Path::new(&std::env::var_os("MOON_WD").unwrap()))?;
        let (m, l) = data.mission("!ds_ucsmission7")?;
        let game = Session::ucs7(l, &m, &data.parameters()?, &data, 12)?.with_fog()?;
        let mut w = game.world().clone();
        let plane = w
            .units()
            .find(|u| u.player == Player(1) && u.is_aircraft())
            .unwrap()
            .id;
        while w.tick() < 453 {
            w.advance_clock().unwrap();
        }
        w.ucs7_wave([true, true], false);
        w.send_ucs7_fleet();
        for slot in [2, 5, 6] {
            let gun = w
                .units()
                .find(|u| w.ucs7_arrival(u) == Some(slot))
                .unwrap()
                .id;
            assert_eq!(w.units[&gun].air.weapon, AirWeapon::Shared);
            exercise(&w, gun, plane);
        }
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_ucs9_ally_mounts_and_rotors() -> io::Result<()> {
        let data = Archive::open(Path::new(&std::env::var_os("MOON_WD").unwrap()))?;
        let (m, l) = data.mission("!ds_ucsmission9")?;
        let game = Session::ucs9(l, &m, &data.parameters()?, &data, 12)?.with_fog()?;
        let w = game.world();
        let roster = &w.wing.as_ref().unwrap().units;
        let plane = w
            .units()
            .find(|u| u.player == Player(0) && u.is_aircraft() && !w.visible_unit(Player(2), u))
            .unwrap()
            .id;
        for role in [AllyDual, AllyAux1, AllyAux2] {
            let mut guns = roster.iter().filter(|(_, kind)| **kind == role);
            assert_eq!(guns.clone().count(), 3);
            let (&gun, _) = guns.next().unwrap();
            exercise(w, gun, plane);
        }
        let mut corrupt = w.clone();
        let rotor = corrupt
            .units
            .values_mut()
            .find(|u| u.player == Player(2) && u.is_aircraft())
            .unwrap();
        let f = rotor.flight.as_mut().unwrap();
        assert!(f.rotor);
        f.rotor = false;
        assert!(World::restore(corrupt.land().clone(), &corrupt.snapshot()).is_err());
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_ucs8_rebel_flak_and_secondary_launchers() -> io::Result<()> {
        let data = Archive::open(Path::new(&std::env::var_os("MOON_WD").unwrap()))?;
        let (m, l) = data.mission("!ds_ucsmission8")?;
        let game = Session::ucs8(l, &m, &data.parameters()?, &data, 12)?.with_fog()?;
        let mut w = game.world().clone();
        let plane = w
            .units()
            .find(|u| u.player == Player(2) && u.is_aircraft() && !w.visible_unit(Player(0), u))
            .unwrap()
            .id;
        let flak = w
            .units()
            .find(|u| u.anti_air_damage().is_some())
            .unwrap()
            .id;
        assert_eq!(w.units[&flak].weapon_damage(), None);
        exercise(&w, flak, plane);
        for t in 1..=8000 {
            w.advance_clock().unwrap();
            if t == 2096 {
                w.ucs8_transfer();
            }
            if matches!(t, 56 | 309 | 624 | 1695 | 8000) {
                w.ucs8_wave(t);
            }
        }
        for slot in [5, 6] {
            let gun = w
                .units()
                .find(|u| w.ucs8_arrival(u) == Some(slot))
                .unwrap()
                .id;
            assert!(w.units[&gun].air.separate().is_some());
            exercise(&w, gun, plane);
        }
        Ok(())
    }
}
