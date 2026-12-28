//! One committed turn. Recordings and network peers use the same bytes.
//! All integers are little-endian, with no alignment padding.
use crate::session::{invalid, take};
use crate::turns::{MachineId, Order, OrderKey, OrderNo, Turn, TurnNo};
use crate::world::{Building, Command, Pos, UnitId};
use std::io;

const MAX_ORDERS: usize = crate::turns::MACHINES * crate::turns::ORDERS_PER_MACHINE as usize;
const HEADER: usize = 6;
pub const MAX_FRAME: usize = HEADER + MAX_ORDERS * 14;

pub fn encode(turn: &Turn<Command>) -> io::Result<Vec<u8>> {
    if turn.orders.len() > MAX_ORDERS {
        return Err(invalid("too many orders"));
    }
    let mut data = Vec::new();
    data.extend(turn.number.0.to_le_bytes());
    data.extend((turn.orders.len() as u16).to_le_bytes());
    for order in &turn.orders {
        data.push(order.key.machine.0);
        data.extend(order.key.sequence.0.to_le_bytes());
        match order.command {
            Command::Produce { unit } => {
                data.push(3);
                data.extend(unit.get().to_le_bytes());
            }
            Command::Stop { unit } => {
                data.push(0);
                data.extend(unit.get().to_le_bytes());
            }
            Command::Move { unit, to }
            | Command::Harvest { unit, at: to }
            | Command::Construct { unit, at: to, .. } => {
                data.push(match order.command {
                    Command::Move { .. } => 1,
                    Command::Harvest { .. } => 4,
                    Command::Construct { building, .. } => match building {
                        Building::PowerPlant => 5,
                        Building::Factory => 6,
                        Building::Base => 7,
                        Building::Mine => 8,
                        Building::Refinery => 9,
                    },
                    _ => unreachable!(),
                });
                data.extend(unit.get().to_le_bytes());
                data.extend(to.x.to_le_bytes());
                data.extend(to.y.to_le_bytes());
            }
            Command::Attack { unit, target } => {
                data.push(2);
                data.extend(unit.get().to_le_bytes());
                data.extend(target.get().to_le_bytes());
            }
        }
    }
    Ok(data)
}

fn id(data: &mut &[u8]) -> io::Result<UnitId> {
    UnitId::new(u32::from_le_bytes(take(data)?)).ok_or_else(|| invalid("zero unit ID"))
}

pub fn decode(mut data: &[u8]) -> io::Result<Turn<Command>> {
    if data.len() > MAX_FRAME {
        return Err(invalid("oversized turn"));
    }
    let number = TurnNo(u32::from_le_bytes(take(&mut data)?));
    let count = usize::from(u16::from_le_bytes(take(&mut data)?));
    if count > MAX_ORDERS || count > data.len() / 10 {
        return Err(invalid("invalid order count"));
    }
    let mut orders = Vec::with_capacity(count);
    for _ in 0..count {
        let [machine] = take(&mut data)?;
        let key = OrderKey {
            machine: MachineId(machine),
            sequence: OrderNo(u32::from_le_bytes(take(&mut data)?)),
        };
        let [kind] = take(&mut data)?;
        let unit = id(&mut data)?;
        let command = match kind {
            0 => Command::Stop { unit },
            1 | 4..=9 => {
                let at = Pos {
                    x: u16::from_le_bytes(take(&mut data)?),
                    y: u16::from_le_bytes(take(&mut data)?),
                };
                match kind {
                    1 => Command::Move { unit, to: at },
                    4 => Command::Harvest { unit, at },
                    _ => Command::Construct {
                        unit,
                        at,
                        building: match kind {
                            5 => Building::PowerPlant,
                            6 => Building::Factory,
                            7 => Building::Base,
                            8 => Building::Mine,
                            9 => Building::Refinery,
                            _ => unreachable!(),
                        },
                    },
                }
            }
            2 => Command::Attack {
                unit,
                target: id(&mut data)?,
            },
            3 => Command::Produce { unit },
            _ => return Err(invalid("unknown command")),
        };
        orders.push(Order { key, command });
    }
    if !data.is_empty() {
        return Err(invalid("trailing bytes after turn"));
    }
    Ok(Turn { number, orders })
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::turns::OrderSource;

    #[test]
    fn portable_bytes() {
        let mut source = OrderSource::new(MachineId(3), OrderNo(10)).unwrap();
        let unit = UnitId::new(257).unwrap();
        let mut turn = Turn {
            number: TurnNo(512),
            orders: vec![
                source
                    .issue(Command::Move {
                        unit,
                        to: Pos { x: 17, y: 83 },
                    })
                    .unwrap(),
            ],
        };
        let expected = [
            0, 2, 0, 0, 1, 0, 3, 10, 0, 0, 0, 1, 1, 1, 0, 0, 17, 0, 83, 0,
        ];
        assert_eq!(encode(&turn).unwrap(), expected);
        for (i, value) in [(4, 0), (5, 255), (11, 10)] {
            let mut bad = expected;
            bad[i] = value;
            assert!(decode(&bad).is_err());
        }
        let mut bad = expected;
        bad[12..16].fill(0);
        assert!(decode(&bad).is_err());
        turn.orders
            .push(source.issue(Command::Stop { unit }).unwrap());
        turn.orders.push(
            source
                .issue(Command::Attack {
                    unit,
                    target: UnitId::new(303).unwrap(),
                })
                .unwrap(),
        );
        turn.orders
            .push(source.issue(Command::Produce { unit }).unwrap());
        turn.orders.push(
            source
                .issue(Command::Harvest {
                    unit,
                    at: Pos { x: 4, y: 5 },
                })
                .unwrap(),
        );
        for building in [
            Building::PowerPlant,
            Building::Factory,
            Building::Base,
            Building::Mine,
            Building::Refinery,
        ] {
            turn.orders.push(
                source
                    .issue(Command::Construct {
                        unit,
                        at: Pos { x: 1, y: 2 },
                        building,
                    })
                    .unwrap(),
            );
        }
        let mut bytes = encode(&turn).unwrap();
        for (index, site) in bytes[bytes.len() - 5 * 14..]
            .as_chunks::<14>()
            .0
            .iter()
            .enumerate()
        {
            assert_eq!(site[5], 5 + index as u8);
        }
        assert_eq!(decode(&bytes).unwrap(), turn);
        for n in 0..bytes.len() {
            assert!(decode(&bytes[..n]).is_err());
        }
        bytes.push(0);
        assert!(decode(&bytes).is_err());
    }
}
