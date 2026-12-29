//! UCS3–4, ED3, ED6 and LC2–6 keep the original owners and roles of deployed air assets.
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
}
use Mount::*;

const ROLES: [Mount; 10] = [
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
];
const MAX_UNITS: usize = 42;

#[derive(Clone, Debug, Default)]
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
            .any(|&m| matches!(m, EnemyFlak | EscortLauncher))
        {
            wing.flak = Some(r.mount()?);
        }
        if wing.units.values().any(|&m| m == EnemyLauncher) {
            wing.launcher = Some(r.mount()?);
        }
        Ok(wing)
    }
}

impl World {
    pub(super) fn register_air_roster(&mut self) -> Result<(), Error> {
        let mut wing = Wing::default();
        for u in self.units().filter(|u| u.building().is_none()) {
            if let AirWeapon::Separate(gun) = u.air.weapon {
                if u.player == Player(0) && u.can_attack_ground() {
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
        // Columns follow ROLES. LC4 relief is issued after setup and
        // validated against its arrival block, never as a placement.
        let mut remaining = match self.scenario {
            Scenario::Ed6 => [12, 0, 0, 0, 0, 0, 0, 0, 0, 0],
            Scenario::Ed3 => [0, 0, 0, 0, 0, 6, 0, 0, 5, 0],
            Scenario::Lc4 => [0, 0, 0, 0, 0, 4, 0, 0, 0, 0],
            Scenario::Lc5 => [0, 1, 7, 0, 0, 4, 3, 6, 0, 0],
            Scenario::Lc6 => [0, 1, 9, 3, 17, 12, 0, 0, 0, 0],
            Scenario::Lc3 => [6, 5, 2, 5, 0, 0, 0, 0, 0, 0],
            _ if self.lc2() => [2u8, 3, 7, 4, 6, 0, 0, 0, 0, 0],
            Scenario::UcsConquest if self.siege() => [4, 0, 2, 0, 8, 0, 0, 0, 0, 4],
            Scenario::UcsConquest if self.ucs3() => [0, 0, 0, 0, 2, 6, 0, 0, 0, 0],
            _ => return Err(Error::InvalidSnapshot),
        };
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
        if [wing.flak, wing.launcher].into_iter().flatten().any(|gun| {
            !(Combat {
                weapon: Some(gun),
                ..Combat::STOCK
            })
            .valid(false)
        }) {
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
