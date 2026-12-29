//! UCS2. Ten starting escorts carry a second launcher. In waves four
//! through seven, the campaign requests a cruiser then a bomber per pair.
//! Record the issued prefix, including destroyed units and partial waves.
use super::*;
use crate::objective::WAVE_INTERVAL;
use crate::parameters::Parameters;
use crate::session::invalid;
use std::io;

const ESCORTS: u32 = 10;
const FIRST: u64 = 4;

#[derive(Clone, Copy, Debug, Default)]
struct Wave {
    previous: u32,
    issued: u8,
}

#[derive(Clone, Copy, Debug)]
pub(super) struct Cover {
    escort: Combat,
    missile: Weapon,
    waves: [Wave; 4],
}

fn profiles(params: &Parameters) -> io::Result<(Combat, Weapon, Combat)> {
    let mount = ["UCSWBHC1@UCSWSSR3".to_string()];
    let gun = ["LCWAMR2".to_string()];
    let AirWeapon::Separate(missile) = params.air_weapon(&mount)? else {
        return Err(invalid("expected secondary UCS2 rocket launcher"));
    };
    if params.aircraft_rotor("LCUBO2") != Some(false)
        || params.air_weapon(&gun)? != AirWeapon::Shared
    {
        return Err(invalid("unsupported UCS2 bomber"));
    }
    Ok((
        params.combat("UCSUHL1", &mount)?,
        missile,
        params.combat_with_shield("LCUBO2", &gun, 3)?,
    ))
}

impl World {
    pub(crate) fn prepare_defense_air(
        &mut self,
        params: &Parameters,
        escorts: impl Iterator<Item = UnitId>,
    ) -> io::Result<Combat> {
        let (escort, missile, bomber) = profiles(params)?;
        if !escorts.map(UnitId::get).eq(1..=ESCORTS) {
            return Err(invalid("unexpected UCS2 escort group"));
        }
        for n in 1..=ESCORTS {
            let id = UnitId::new(n).expect("nonzero escort ID");
            if self
                .unit(id)
                .is_none_or(|u| u.combat != escort || u.player != Player(1))
            {
                return Err(invalid("unexpected UCS2 escort loadout"));
            }
            self.configure_aviation(id, None, AirWeapon::Separate(missile))
                .map_err(|e| invalid(e.to_string()))?;
        }
        self.defense_air = Some(Cover {
            escort,
            missile,
            waves: [Wave::default(); 4],
        });
        Ok(bomber)
    }

    pub(super) fn matches_defense_air(&self, params: &Parameters) -> io::Result<bool> {
        let Some(c) = self.defense_air else {
            return Ok(false);
        };
        let (escort, missile, bomber) = profiles(params)?;
        Ok(c.escort == escort
            && c.missile == missile
            && self.reinforcements.is_some_and(|p| p[1] == bomber))
    }

    pub(super) fn defense_sortie(&mut self, previous: u32) {
        let Some(cover) = self.defense_air.as_mut() else {
            return;
        };
        let tick = self.tick + 1;
        if !tick.is_multiple_of(WAVE_INTERVAL)
            || !(FIRST..FIRST + 4).contains(&(tick / WAVE_INTERVAL))
        {
            return;
        }
        let issued = self.last_id - previous;
        let slot = (tick / WAVE_INTERVAL - FIRST) as usize;
        cover.waves[slot] = Wave {
            previous,
            issued: issued as u8,
        };
        for offset in (2..=issued).step_by(2) {
            let id = UnitId::new(previous + offset).expect("issued bomber");
            let u = self.units.get_mut(&id).expect("new bomber");
            u.flight = Some(Flight::new(false));
            u.air.weapon = AirWeapon::Shared;
        }
    }

    pub(super) fn bomber_age(&self, unit: &Unit) -> Option<u64> {
        let cover = self.defense_air.as_ref()?;
        let wave = cover.waves.iter().position(|w| {
            unit.id
                .get()
                .checked_sub(w.previous)
                .is_some_and(|i| i != 0 && i <= u32::from(w.issued) && i.is_multiple_of(2))
        })?;
        // Arrivals can start takeoff on the spawning tick.
        self.tick
            .checked_sub((FIRST + wave as u64) * WAVE_INTERVAL - 1)
    }

    pub(super) fn validate_defense_air(&self) -> Result<(), Error> {
        let Some(cover) = self.defense_air else {
            return Ok(());
        };
        let bad = Error::InvalidSnapshot;
        let profiles = self.reinforcements.ok_or(bad)?;
        let builder = self.shaft.ok_or(bad)?.builder;
        let mut end = builder.get();
        if !self.is_defense()
            || end <= ESCORTS
            || !matches!(profiles[1].travel, Travel::Vehicle { .. })
            || profiles[1].weapon.is_none()
            || profiles[0] == profiles[1]
            || profiles[2] == profiles[1]
            || !cover.escort.valid(false)
            || cover.escort.weapon.is_none()
            || !(Combat {
                weapon: Some(cover.missile),
                ..cover.escort
            })
            .valid(false)
        {
            return Err(bad);
        }
        for (i, w) in cover.waves.iter().enumerate() {
            // A terminal turn may pad the clock past a skipped timer.
            if w.previous == 0 && w.issued == 0 {
                continue;
            }
            if self.tick < (FIRST + i as u64) * WAVE_INTERVAL {
                return Err(bad);
            }
            if w.previous < end || w.issued > 40 {
                return Err(bad);
            }
            end = w
                .previous
                .checked_add(u32::from(w.issued))
                .filter(|&n| n <= self.last_id)
                .ok_or(bad)?;
            for offset in 1..=w.issued {
                let id = UnitId::new(w.previous + u32::from(offset)).ok_or(bad)?;
                if let Some(u) = self.unit(id)
                    && (u.player != Player(0)
                        || u.combat != profiles[usize::from(offset.is_multiple_of(2))])
                {
                    return Err(bad);
                }
            }
        }
        for u in self.units() {
            let bomber = self.bomber_age(u).is_some();
            let expected = if u.id.get() <= ESCORTS {
                if u.player != Player(1) || u.combat != cover.escort {
                    return Err(bad);
                }
                AirWeapon::Separate(cover.missile)
            } else if bomber {
                AirWeapon::Shared
            } else if u.player == Player(1) && u.id > builder {
                self.factory_gun(AirWeapon::None)
            } else {
                AirWeapon::None
            };
            if u.air.weapon != expected
                || u.is_aircraft() != bomber
                || u.player == Player(0) && u.combat == profiles[1] && !bomber
            {
                return Err(bad);
            }
        }
        Ok(())
    }

    pub(super) fn write_defense_air(&self, bytes: &mut Vec<u8>) {
        bytes.push(u8::from(self.defense_air.is_some()));
        if let Some(c) = self.defense_air {
            snapshot::write_combat(bytes, c.escort);
            bytes.push(
                (u8::from(c.missile.magazine.is_some()) << 2)
                    | (u8::from(c.missile.burst_hold.is_some()) << 4),
            );
            snapshot::write_weapon(bytes, c.missile);
            for w in c.waves {
                bytes.extend(w.previous.to_le_bytes());
                bytes.push(w.issued);
            }
        }
    }

    pub(super) fn read_defense_air(
        &mut self,
        input: &mut snapshot::Reader<'_>,
    ) -> Result<(), Error> {
        if input.flag()? {
            let escort = input.combat()?;
            let [flags] = input.take()?;
            if flags & !(4 | 16) != 0 {
                return Err(Error::InvalidSnapshot);
            }
            let missile = input.weapon(flags)?;
            let mut waves = [Wave::default(); 4];
            for w in &mut waves {
                w.previous = u32::from_le_bytes(input.take()?);
                w.issued = input.take::<1>()?[0];
            }
            self.defense_air = Some(Cover {
                escort,
                missile,
                waves,
            });
        }
        Ok(())
    }
}

#[cfg(test)]
mod tests;
