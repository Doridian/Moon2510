//! LC2 and LC3 keep the original owners and roles of deployed air assets.
//! The roster survives casualties. Production is validated by the factory ledger.
use super::*;

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
#[repr(u8)]
enum Mount {
    EdRotor,
    LcPlane,
    EdDual,
    LcDual,
    EdFlak,
}
use Mount::*;

const ROLES: [Mount; 5] = [EdRotor, LcPlane, EdDual, LcDual, EdFlak];
const MAX_UNITS: usize = 22;

#[derive(Clone, Debug, Default)]
pub(super) struct Wing {
    units: BTreeMap<UnitId, Mount>,
    flak: Option<Weapon>,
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
                (Player(0), true, AirWeapon::None, false) => Some(EdRotor),
                (Player(1), true, AirWeapon::None, false) => Some(LcPlane),
                (Player(0), false, AirWeapon::Shared, true) => Some(EdDual),
                (Player(1), false, AirWeapon::Shared, true) => Some(LcDual),
                (Player(0), false, AirWeapon::Separate(gun), false) if self.flak == Some(gun) => {
                    Some(EdFlak)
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
        if let Some(gun) = self.flak {
            b.push(
                (u8::from(gun.magazine.is_some()) << 2) | (u8::from(gun.burst_hold.is_some()) << 4),
            );
            snapshot::write_weapon(b, gun);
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
        if wing.units.values().any(|&m| m == EdFlak) {
            let [flags] = r.take()?;
            if flags & !(4 | 16) != 0 {
                return Err(Error::InvalidSnapshot);
            }
            wing.flak = Some(r.weapon(flags)?);
        }
        Ok(wing)
    }
}

impl World {
    pub(super) fn register_lc_wing(&mut self) -> Result<(), Error> {
        let mut wing = Wing::default();
        for u in self.units().filter(|u| u.building().is_none()) {
            if let AirWeapon::Separate(gun) = u.air.weapon {
                wing.flak.get_or_insert(gun);
            }
            if let Some(role) = wing.role(u)? {
                wing.units.insert(u.id, role);
            }
        }
        self.wing = Some(wing);
        Ok(())
    }

    pub(super) fn validate_lc_wing(&self, initial: u32) -> Result<(), Error> {
        let wing = self.wing.as_ref().ok_or(Error::InvalidSnapshot)?;
        let mut remaining = if self.lc2() {
            [2u8, 3, 7, 4, 6]
        } else {
            [6, 5, 2, 5, 0]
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
        if let Some(gun) = wing.flak
            && !(Combat {
                weapon: Some(gun),
                ..Combat::STOCK
            })
            .valid(false)
        {
            return Err(Error::InvalidSnapshot);
        }
        for u in self
            .units()
            .filter(|u| u.id.get() <= initial && u.building().is_none())
        {
            if wing.role(u)? != wing.units.get(&u.id).copied() {
                return Err(Error::InvalidSnapshot);
            }
        }
        Ok(())
    }
}
