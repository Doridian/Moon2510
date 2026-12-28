//! Canonical dynamic state, also the input to the per-tick world checksum.
//! The enclosing session identifies the immutable terrain and rules.
use super::production::{BUILD_TICKS, PRICE, Production, QUEUE_LIMIT};
use super::{CARGO_CAPACITY, Combat, Error, Order, Player, Pos, Role, Unit, UnitId, Weapon, World};
use crate::land::Land;
use std::collections::BTreeSet;

const VERSION: &[u8; 4] = b"M25\x05";

impl World {
    /// Little endian, ascending unit ID. Order tags follow src/commandnumbers.h.
    pub fn snapshot(&self) -> Vec<u8> {
        let mut bytes =
            Vec::with_capacity(31 + 16 * 8 + self.units.len() * 23 + 5 * self.remaining.len());
        bytes.extend(VERSION);
        bytes.extend(self.tick.to_le_bytes());
        bytes.extend(self.random.to_le_bytes());
        bytes.extend(self.last_id.to_le_bytes());
        bytes.extend(self.participants.to_le_bytes());
        bytes.extend((self.units.len() as u32).to_le_bytes());
        for unit in self.units() {
            bytes.extend(unit.id.get().to_le_bytes());
            bytes.push(unit.player.0);
            bytes.extend(unit.pos.x.to_le_bytes());
            bytes.extend(unit.pos.y.to_le_bytes());
            bytes.extend(unit.hp.to_le_bytes());
            bytes.extend(unit.max_hp().to_le_bytes());
            bytes.push(unit.armor());
            if let Some(w) = unit.combat.weapon {
                bytes.push(1);
                bytes.extend(w.damage.to_le_bytes());
                bytes.extend(w.range.to_le_bytes());
                bytes.extend([w.delay, u8::from(w.bypass)]);
            } else {
                bytes.push(0);
            }
            let (reload, order, cargo) = match &unit.role {
                Role::Vehicle {
                    reload,
                    order,
                    cargo,
                } => (*reload, *order, *cargo),
                Role::Factory(q) => {
                    bytes.extend([1, q.queued, q.remaining]);
                    continue;
                }
            };
            bytes.extend([0, reload, cargo]);
            match order {
                Order::Idle => bytes.push(5),
                Order::Move(to) => {
                    bytes.push(7);
                    bytes.extend(to.x.to_le_bytes());
                    bytes.extend(to.y.to_le_bytes());
                }
                Order::Harvest(at) => {
                    bytes.push(0x0d);
                    bytes.extend(at.x.to_le_bytes());
                    bytes.extend(at.y.to_le_bytes());
                }
                Order::Attack(id) => {
                    bytes.push(8);
                    bytes.extend(id.get().to_le_bytes());
                }
            }
        }
        for balance in self.credits {
            bytes.extend(balance.to_le_bytes());
        }
        for delivered in self.income {
            bytes.extend(delivered.to_le_bytes());
        }
        bytes.push(u8::from(self.tutorial_credits()));
        bytes.extend((self.remaining.len() as u32).to_le_bytes());
        for (at, left) in &self.remaining {
            bytes.extend(at.x.to_le_bytes());
            bytes.extend(at.y.to_le_bytes());
            bytes.push(*left);
        }
        bytes
    }

    /// Caller checks the terrain ID before decoding. Validate every target once
    /// all units are present, including references to higher IDs.
    pub fn restore(land: Land, bytes: &[u8]) -> Result<Self, Error> {
        let mut input = Reader(bytes);
        if &input.take()? != VERSION {
            return Err(Error::UnsupportedSnapshot);
        }
        let mut world = Self::new(land, 0);
        world.tick = u64::from_le_bytes(input.take()?);
        world.random = u32::from_le_bytes(input.take()?);
        world.last_id = u32::from_le_bytes(input.take()?);
        world.participants = u16::from_le_bytes(input.take()?);
        let count = u32::from_le_bytes(input.take()?);
        if count > world.last_id || count as usize > world.land.points().len() {
            return Err(Error::InvalidSnapshot);
        }

        let mut last = 0;
        let mut eliminated = world.participants;
        let mut positions = BTreeSet::new();
        let mut pending = [0u32; 16];
        for _ in 0..count {
            let unit = input.unit()?;
            let bit = unit.player.bit().map_err(|_| Error::InvalidSnapshot)?;
            if unit.id.get() <= last
                || unit.id.get() > world.last_id
                || bit & world.participants == 0
                || !unit.combat.valid(unit.is_factory())
                || !(1..=unit.max_hp()).contains(&unit.hp)
                || matches!(unit.role, Role::Vehicle { reload, .. } if reload > unit.fire_delay())
                || !world.standable(unit.pos)
                || !positions.insert((unit.pos.x, unit.pos.y))
            {
                return Err(Error::InvalidSnapshot);
            }
            if let Role::Factory(q) = &unit.role {
                if q.queued > 0 && u64::from(BUILD_TICKS - q.remaining) > world.tick {
                    return Err(Error::InvalidSnapshot);
                }
                pending[usize::from(unit.player.0)] += u32::from(q.queued);
            }
            last = unit.id.get();
            eliminated &= !bit;
            world.units.insert(unit.id, unit);
        }
        let deaths = world.last_id - count;
        world.restore_economy(&mut input, pending, deaths)?;
        if !input.0.is_empty()
            || world.spare_ids().is_none()
            || eliminated.count_ones() > deaths
            || (deaths != 0 && world.participants.count_ones() < 2)
        {
            return Err(Error::InvalidSnapshot);
        }
        for unit in world.units() {
            world
                .validate_order(unit, unit.order())
                .map_err(|_| Error::InvalidSnapshot)?;
        }
        Ok(world)
    }

    fn restore_economy(
        &mut self,
        input: &mut Reader<'_>,
        pending: [u32; 16],
        deaths: u32,
    ) -> Result<(), Error> {
        for value in self.credits.iter_mut().chain(&mut self.income) {
            *value = u32::from_le_bytes(input.take()?);
        }
        self.tutorial_credits = match input.take()? {
            [0] => false,
            [1] if self.participants == 3 => true,
            _ => return Err(Error::InvalidSnapshot),
        };
        let count = u32::from_le_bytes(input.take()?) as usize;
        if count > self.land.points().len() || (count != 0 && self.tick == 0) {
            return Err(Error::InvalidSnapshot);
        }
        let mut extracted = 0u32;
        for _ in 0..count {
            let at = input.pos()?;
            let [left] = input.take()?;
            let original = self
                .land
                .point(at.x, at.y)
                .ok_or(Error::InvalidSnapshot)?
                .resources;
            if left >= original
                || !self.standable(at)
                || self
                    .remaining
                    .last_key_value()
                    .is_some_and(|(&prev, _)| at <= prev)
            {
                return Err(Error::InvalidSnapshot);
            }
            extracted += u32::from(original - left);
            self.remaining.insert(at, left);
        }
        // Ore leaves the map exactly once. Any cargo missing from the living
        // fleet and the players' accounts must have gone down with a vehicle.
        let carried: u32 = self.units().map(|u| u32::from(u.cargo())).sum();
        let mut unaccounted = extracted
            .checked_sub(carried)
            .ok_or(Error::InvalidSnapshot)?;
        for (slot, queued) in pending.into_iter().enumerate() {
            let income = self.income[slot];
            unaccounted = unaccounted
                .checked_sub(income)
                .ok_or(Error::InvalidSnapshot)?;
            let active = self.participants & (1 << slot) != 0;
            if !active && income != 0 {
                return Err(Error::InvalidSnapshot);
            }
            let available = if active {
                self.starting_credits(slot) + income
            } else {
                0
            };
            let spent = available
                .checked_sub(self.credits[slot])
                .ok_or(Error::InvalidSnapshot)?;
            if !spent.is_multiple_of(PRICE) || spent / PRICE < queued {
                return Err(Error::InvalidSnapshot);
            }
        }
        if unaccounted > deaths.saturating_mul(u32::from(CARGO_CAPACITY)) {
            return Err(Error::InvalidSnapshot);
        }
        Ok(())
    }
}

struct Reader<'a>(&'a [u8]);

impl Reader<'_> {
    fn take<const N: usize>(&mut self) -> Result<[u8; N], Error> {
        let (bytes, rest) = self.0.split_first_chunk().ok_or(Error::InvalidSnapshot)?;
        self.0 = rest;
        Ok(*bytes)
    }

    fn id(&mut self) -> Result<UnitId, Error> {
        UnitId::new(u32::from_le_bytes(self.take()?)).ok_or(Error::InvalidSnapshot)
    }

    fn pos(&mut self) -> Result<Pos, Error> {
        Ok(Pos {
            x: u16::from_le_bytes(self.take()?),
            y: u16::from_le_bytes(self.take()?),
        })
    }

    fn unit(&mut self) -> Result<Unit, Error> {
        Ok(Unit {
            id: self.id()?,
            player: Player(self.take::<1>()?[0]),
            pos: self.pos()?,
            hp: u16::from_le_bytes(self.take()?),
            combat: Combat {
                max_hp: u16::from_le_bytes(self.take()?),
                armor: self.take::<1>()?[0],
                weapon: match self.take()? {
                    [0] => None,
                    [1] => Some(Weapon {
                        damage: u16::from_le_bytes(self.take()?),
                        range: u16::from_le_bytes(self.take()?),
                        delay: self.take::<1>()?[0],
                        bypass: match self.take()? {
                            [0] => false,
                            [1] => true,
                            _ => return Err(Error::InvalidSnapshot),
                        },
                    }),
                    _ => return Err(Error::InvalidSnapshot),
                },
            },
            role: match self.take()? {
                [0] => {
                    let [reload, cargo] = self.take()?;
                    if cargo > CARGO_CAPACITY {
                        return Err(Error::InvalidSnapshot);
                    }
                    let order = match self.take()? {
                        [5] => Order::Idle,
                        [7] => Order::Move(self.pos()?),
                        [8] => Order::Attack(self.id()?),
                        [0x0d] => Order::Harvest(self.pos()?),
                        _ => return Err(Error::InvalidSnapshot),
                    };
                    Role::Vehicle {
                        reload,
                        order,
                        cargo,
                    }
                }
                [1] => {
                    let [queued, remaining] = self.take()?;
                    if queued > QUEUE_LIMIT
                        || remaining > BUILD_TICKS
                        || (queued == 0 && remaining != 0)
                    {
                        return Err(Error::InvalidSnapshot);
                    }
                    Role::Factory(Production { queued, remaining })
                }
                _ => return Err(Error::InvalidSnapshot),
            },
        })
    }
}
