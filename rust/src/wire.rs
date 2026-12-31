//! One committed turn. Recordings and network peers use the same bytes.
//! All integers are little-endian, with no alignment padding.
use crate::session::{invalid, take};
use crate::turns::{MachineId, Order, OrderKey, OrderNo, Turn, TurnNo};
use crate::world::{Building, Command, Orbital, Player, Pos, UnitId};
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
            Command::Give { to, amount } => {
                data.extend([17, to.0]);
                data.extend(amount.to_le_bytes());
            }
            Command::PauseProduction { paused } => {
                // A player setting occupies the four bytes normally used by a unit ID.
                data.push(27);
                data.extend(u32::from(paused).to_le_bytes());
            }
            Command::GuardIdle { enabled } => {
                data.push(35);
                data.extend(u32::from(enabled).to_le_bytes());
            }
            // Orbit is a player order. There may be no units yet.
            Command::Orbit { building, at } => {
                data.extend([12, building as u8]);
                data.extend(at.x.to_le_bytes());
                data.extend(at.y.to_le_bytes());
            }
            Command::Dispatch { unit } => {
                data.push(13);
                data.extend(unit.get().to_le_bytes());
            }
            Command::Produce { unit } => {
                data.push(3);
                data.extend(unit.get().to_le_bytes());
            }
            Command::ProduceCourier { unit } => {
                data.push(16);
                data.extend(unit.get().to_le_bytes());
            }
            Command::CancelProduction { unit } => {
                data.push(20);
                data.extend(unit.get().to_le_bytes());
            }
            Command::CancelConstruction { unit } => {
                data.push(26);
                data.extend(unit.get().to_le_bytes());
            }
            Command::RepeatProduction { unit, enabled } => {
                data.push(if enabled { 21 } else { 22 });
                data.extend(unit.get().to_le_bytes());
            }
            Command::FactoryDesign { unit, alternate } => {
                data.push(if alternate { 33 } else { 32 });
                data.extend(unit.get().to_le_bytes());
            }
            Command::Power { unit, enabled } => {
                data.push(if enabled { 29 } else { 28 });
                data.extend(unit.get().to_le_bytes());
            }
            Command::Sell { unit, enabled } => {
                data.push(if enabled { 31 } else { 30 });
                data.extend(unit.get().to_le_bytes());
            }
            Command::Stop { unit } => {
                data.push(0);
                data.extend(unit.get().to_le_bytes());
            }
            // Clearing has its own tag so every coordinate is representable.
            Command::Rally { unit, to: None } => {
                data.push(19);
                data.extend(unit.get().to_le_bytes());
            }
            Command::Move { unit, to }
            | Command::AttackMove { unit, to }
            | Command::Patrol { unit, to }
            | Command::Waypoint { unit, to }
            | Command::Rally { unit, to: Some(to) }
            | Command::Enter { unit, to }
            | Command::Shaft { unit, at: to }
            | Command::Harvest { unit, at: to }
            | Command::Construct { unit, at: to, .. } => {
                data.push(match order.command {
                    Command::Move { .. } => 1,
                    Command::AttackMove { .. } => 23,
                    Command::Patrol { .. } => 24,
                    Command::Waypoint { .. } => 25,
                    Command::Rally { .. } => 18,
                    Command::Enter { .. } => 10,
                    Command::Shaft { .. } => 11,
                    Command::Harvest { .. } => 4,
                    Command::Construct { building, .. } => match building {
                        Building::PowerPlant => 5,
                        Building::Factory => 6,
                        Building::Base => 7,
                        Building::Mine => 8,
                        Building::Refinery => 9,
                        Building::LandingZone => 14,
                        Building::Harbor => 15,
                        Building::Tower => 34,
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

fn player_setting(data: &mut &[u8], name: &str) -> io::Result<bool> {
    match u32::from_le_bytes(take(data)?) {
        0 => Ok(false),
        1 => Ok(true),
        _ => Err(invalid(format!("invalid {name} setting"))),
    }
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
        let command = if kind == 12 {
            let [index] = take(&mut data)?;
            let building = *Orbital::ALL
                .get(usize::from(index))
                .ok_or_else(|| invalid("unknown orbital building"))?;
            let at = Pos {
                x: u16::from_le_bytes(take(&mut data)?),
                y: u16::from_le_bytes(take(&mut data)?),
            };
            Command::Orbit { building, at }
        } else if kind == 17 {
            // The simulation decides whether this transfer can take effect.
            let [slot] = take(&mut data)?;
            Command::Give {
                to: Player(slot),
                amount: u32::from_le_bytes(take(&mut data)?),
            }
        } else if kind == 27 {
            Command::PauseProduction {
                paused: player_setting(&mut data, "production pause")?,
            }
        } else if kind == 35 {
            Command::GuardIdle {
                enabled: player_setting(&mut data, "idle guard")?,
            }
        } else {
            let unit = id(&mut data)?;
            match kind {
                0 => Command::Stop { unit },
                13 => Command::Dispatch { unit },
                19 => Command::Rally { unit, to: None },
                1 | 4..=11 | 14 | 15 | 18 | 23..=25 | 34 => {
                    let at = Pos {
                        x: u16::from_le_bytes(take(&mut data)?),
                        y: u16::from_le_bytes(take(&mut data)?),
                    };
                    match kind {
                        1 => Command::Move { unit, to: at },
                        23 => Command::AttackMove { unit, to: at },
                        24 => Command::Patrol { unit, to: at },
                        25 => Command::Waypoint { unit, to: at },
                        4 => Command::Harvest { unit, at },
                        11 => Command::Shaft { unit, at },
                        10 => Command::Enter { unit, to: at },
                        18 => Command::Rally { unit, to: Some(at) },
                        _ => Command::Construct {
                            unit,
                            at,
                            building: match kind {
                                5 => Building::PowerPlant,
                                6 => Building::Factory,
                                7 => Building::Base,
                                8 => Building::Mine,
                                9 => Building::Refinery,
                                14 => Building::LandingZone,
                                15 => Building::Harbor,
                                34 => Building::Tower,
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
                16 => Command::ProduceCourier { unit },
                20 => Command::CancelProduction { unit },
                26 => Command::CancelConstruction { unit },
                21 | 22 => Command::RepeatProduction {
                    unit,
                    enabled: kind == 21,
                },
                28 | 29 => Command::Power {
                    unit,
                    enabled: kind == 29,
                },
                30 | 31 => Command::Sell {
                    unit,
                    enabled: kind == 31,
                },
                32 | 33 => Command::FactoryDesign {
                    unit,
                    alternate: kind == 33,
                },
                _ => return Err(invalid("unknown command")),
            }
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
    fn orbital_orders_have_no_unit_id() {
        let mut source = OrderSource::new(MachineId(1), OrderNo(0)).unwrap();
        let mut turn = Turn {
            number: TurnNo(1),
            orders: vec![],
        };
        for (i, building) in [
            Orbital::Factory,
            Orbital::Controller,
            Orbital::Panel,
            Orbital::Battery,
            Orbital::Mine,
            Orbital::Tower,
        ]
        .into_iter()
        .enumerate()
        {
            turn.orders.push(
                source
                    .issue(Command::Orbit {
                        building,
                        at: Pos {
                            x: 0x1234,
                            y: 0x5678,
                        },
                    })
                    .unwrap(),
            );
            let bytes = encode(&turn).unwrap();
            assert_eq!(
                &bytes[HEADER + 11 * i..],
                &[1, i as u8, 0, 0, 0, 12, i as u8, 0x34, 0x12, 0x78, 0x56]
            );
            assert_eq!(decode(&bytes).unwrap(), turn);
        }
        turn.orders.push(
            source
                .issue(Command::Stop {
                    unit: UnitId::new(1).unwrap(),
                })
                .unwrap(),
        );
        let mut bytes = encode(&turn).unwrap();
        assert_eq!(decode(&bytes).unwrap(), turn);
        for end in 0..bytes.len() {
            assert!(decode(&bytes[..end]).is_err());
        }
        for invalid in [6, 255] {
            bytes[HEADER + 6] = invalid;
            assert!(decode(&bytes).is_err());
        }
    }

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
        for (i, value) in [(4, 0), (5, 255), (11, 255)] {
            let mut bad = expected;
            bad[i] = value;
            assert!(decode(&bad).is_err());
        }
        let mut shaft = expected;
        shaft[11] = 11;
        let build = decode(&shaft).unwrap();
        assert_eq!(
            build.orders[0].command,
            Command::Shaft {
                unit,
                at: Pos { x: 17, y: 83 }
            }
        );
        assert_eq!(encode(&build).unwrap(), shaft);
        let mut enter = expected;
        enter[11] = 10;
        let gate = decode(&enter).unwrap();
        assert_eq!(
            gate.orders[0].command,
            Command::Enter {
                unit,
                to: Pos { x: 17, y: 83 }
            }
        );
        assert_eq!(encode(&gate).unwrap(), enter);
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
            Building::LandingZone,
            Building::Harbor,
            Building::Tower,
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
        for (index, site) in bytes[bytes.len() - 8 * 14..]
            .as_chunks::<14>()
            .0
            .iter()
            .enumerate()
        {
            assert_eq!(site[5], [5, 6, 7, 8, 9, 14, 15, 34][index]);
        }
        assert_eq!(decode(&bytes).unwrap(), turn);
        for n in 0..bytes.len() {
            assert!(decode(&bytes[..n]).is_err());
        }
        let mut unknown = bytes.clone();
        let tag = unknown.len() - 9;
        unknown[tag] = 36;
        assert!(decode(&unknown).is_err());
        bytes.push(0);
        assert!(decode(&bytes).is_err());
    }

    #[test]
    fn attack_move_patrol_and_waypoint_preserve_full_coordinates_and_require_a_unit() {
        let mut source = OrderSource::new(MachineId(1), OrderNo(0)).unwrap();
        let unit = UnitId::new(0x1234_5678).unwrap();
        let to = Pos {
            x: 0xabcd,
            y: u16::MAX,
        };
        for (tag, command) in [
            (23, Command::AttackMove { unit, to }),
            (24, Command::Patrol { unit, to }),
            (25, Command::Waypoint { unit, to }),
        ] {
            let turn = Turn {
                number: TurnNo(0),
                orders: vec![source.issue(command).unwrap()],
            };
            let mut bytes = encode(&turn).unwrap();
            assert_eq!(
                &bytes[HEADER + 5..],
                &[tag, 0x78, 0x56, 0x34, 0x12, 0xcd, 0xab, 255, 255]
            );
            assert_eq!(decode(&bytes).unwrap(), turn);
            for end in 0..bytes.len() {
                assert!(decode(&bytes[..end]).is_err());
            }
            bytes[HEADER + 6..HEADER + 10].fill(0);
            assert!(decode(&bytes).is_err());
        }
    }

    #[test]
    fn rally_set_and_clear_have_distinct_canonical_payloads() {
        let unit = UnitId::new(0x1234_5678).unwrap();
        let mut source = OrderSource::new(MachineId(0), OrderNo(0)).unwrap();
        let mut turn = Turn {
            number: TurnNo(0),
            orders: Vec::new(),
        };
        let cases: [(Option<Pos>, &[u8]); 3] = [
            (
                Some(Pos { x: 0, y: 0 }),
                &[18, 0x78, 0x56, 0x34, 0x12, 0, 0, 0, 0],
            ),
            (None, &[19, 0x78, 0x56, 0x34, 0x12]),
            (
                Some(Pos {
                    x: 0xabcd,
                    y: u16::MAX,
                }),
                &[18, 0x78, 0x56, 0x34, 0x12, 0xcd, 0xab, 255, 255],
            ),
        ];
        for (to, payload) in cases {
            turn.orders
                .push(source.issue(Command::Rally { unit, to }).unwrap());
            let mut bytes = encode(&turn).unwrap();
            assert!(bytes.ends_with(payload));
            assert_eq!(decode(&bytes).unwrap(), turn);
            let tag = bytes.len() - payload.len();
            for end in tag..bytes.len() {
                assert!(decode(&bytes[..end]).is_err());
            }
            // Neither a set missing its coordinates nor a padded clear is valid.
            bytes[tag] = if to.is_some() { 19 } else { 18 };
            assert!(decode(&bytes).is_err());
            bytes[tag] = payload[0];
            bytes[tag + 1..tag + 5].fill(0);
            assert!(decode(&bytes).is_err());
        }
    }

    #[test]
    fn gifts_preserve_the_full_recipient_and_amount() {
        let mut source = OrderSource::new(MachineId(1), OrderNo(0)).unwrap();
        let mut turn = Turn {
            number: TurnNo(0),
            orders: Vec::new(),
        };
        for (slot, amount, payload) in [
            (0, 0, [17, 0, 0, 0, 0, 0]),
            (15, 0x1234_5678, [17, 15, 0x78, 0x56, 0x34, 0x12]),
            (u8::MAX, u32::MAX, [17, 255, 255, 255, 255, 255]),
        ] {
            turn.orders.push(
                source
                    .issue(Command::Give {
                        to: Player(slot),
                        amount,
                    })
                    .unwrap(),
            );
            let bytes = encode(&turn).unwrap();
            assert_eq!(bytes.len(), HEADER + 11 * turn.orders.len());
            assert!(bytes.ends_with(&payload));
            assert_eq!(decode(&bytes).unwrap(), turn);
            for end in bytes.len() - payload.len()..bytes.len() {
                assert!(decode(&bytes[..end]).is_err());
            }
        }
    }

    #[test]
    fn production_pause_and_idle_guard_accept_only_canonical_player_settings() {
        let mut source = OrderSource::new(MachineId(1), OrderNo(0)).unwrap();
        for (tag, enabled, command) in [false, true].into_iter().flat_map(|enabled| {
            [
                (27, enabled, Command::PauseProduction { paused: enabled }),
                (35, enabled, Command::GuardIdle { enabled }),
            ]
        }) {
            let turn = Turn {
                number: TurnNo(0),
                orders: vec![source.issue(command).unwrap()],
            };
            let mut bytes = encode(&turn).unwrap();
            assert_eq!(bytes.len(), HEADER + 10);
            assert_eq!(&bytes[HEADER + 5..], &[tag, u8::from(enabled), 0, 0, 0]);
            assert_eq!(decode(&bytes).unwrap(), turn);
            for end in 0..bytes.len() {
                assert!(decode(&bytes[..end]).is_err());
            }
            for invalid in [2, 0x100, 0x1_0001, 0x0100_0000, u32::MAX] {
                bytes[HEADER + 6..].copy_from_slice(&invalid.to_le_bytes());
                assert!(decode(&bytes).is_err(), "{invalid:#x}");
            }
        }
    }

    #[test]
    fn sell_and_factory_design_encode_only_the_tag_and_unit_id() {
        let mut source = OrderSource::new(MachineId(1), OrderNo(0)).unwrap();
        let unit = UnitId::new(0x1234_5678).unwrap();
        for (tag, command) in [
            (
                30,
                Command::Sell {
                    unit,
                    enabled: false,
                },
            ),
            (
                31,
                Command::Sell {
                    unit,
                    enabled: true,
                },
            ),
            (
                32,
                Command::FactoryDesign {
                    unit,
                    alternate: false,
                },
            ),
            (
                33,
                Command::FactoryDesign {
                    unit,
                    alternate: true,
                },
            ),
        ] {
            let turn = Turn {
                number: TurnNo(0),
                orders: vec![source.issue(command).unwrap()],
            };
            let mut bytes = encode(&turn).unwrap();
            assert_eq!(&bytes[HEADER + 5..], &[tag, 0x78, 0x56, 0x34, 0x12]);
            assert_eq!(decode(&bytes).unwrap(), turn);
            for end in 0..bytes.len() {
                assert!(decode(&bytes[..end]).is_err());
            }
            bytes.push(tag & 1);
            assert!(decode(&bytes).is_err());
            bytes.pop();
            bytes[HEADER + 6..].fill(0);
            assert!(decode(&bytes).is_err());
        }
    }

    #[test]
    fn production_construction_and_power_orders_have_distinct_unit_payloads() {
        let mut source = OrderSource::new(MachineId(1), OrderNo(0)).unwrap();
        let unit = UnitId::new(0x12345678).unwrap();
        let turn = Turn {
            number: TurnNo(0),
            orders: vec![
                source.issue(Command::ProduceCourier { unit }).unwrap(),
                source.issue(Command::Produce { unit }).unwrap(),
                source.issue(Command::CancelProduction { unit }).unwrap(),
                source
                    .issue(Command::RepeatProduction {
                        unit,
                        enabled: true,
                    })
                    .unwrap(),
                source
                    .issue(Command::RepeatProduction {
                        unit,
                        enabled: false,
                    })
                    .unwrap(),
                source.issue(Command::CancelConstruction { unit }).unwrap(),
                source
                    .issue(Command::Power {
                        unit,
                        enabled: false,
                    })
                    .unwrap(),
                source
                    .issue(Command::Power {
                        unit,
                        enabled: true,
                    })
                    .unwrap(),
            ],
        };
        let mut bytes = encode(&turn).unwrap();
        let tags = [16, 3, 20, 21, 22, 26, 28, 29];
        assert_eq!(bytes.len(), HEADER + 10 * tags.len());
        assert_eq!(decode(&bytes).unwrap(), turn);
        for (i, tag) in tags.into_iter().enumerate() {
            let offset = HEADER + 10 * i + 5;
            assert_eq!(&bytes[offset..offset + 5], &[tag, 0x78, 0x56, 0x34, 0x12]);
            let mut zero_id = bytes.clone();
            zero_id[offset + 1..offset + 5].fill(0);
            assert!(decode(&zero_id).is_err());
        }
        for end in 0..bytes.len() {
            assert!(decode(&bytes[..end]).is_err());
        }
        bytes.push(0);
        assert!(decode(&bytes).is_err());
    }

    #[test]
    fn maximum_turn_interchange() {
        use crate::land::Land;
        use crate::replay::{self, Recorder};
        use crate::session::Session;
        use crate::turns::{Host, MACHINES, ORDERS_PER_MACHINE};
        use crate::world::World;
        use std::io::Write;

        let land = Land::flat(16, 16).unwrap();
        let mut world = World::new(land.clone(), 12);
        let position = |slot: usize, y| Pos { x: slot as u16, y };
        let units: [_; MACHINES] =
            std::array::from_fn(|i| world.spawn(Player(i as u8), position(i, 3)).unwrap());
        let mut game = Session::new(world, MACHINES as u8).unwrap();
        let mut tape = Recorder::start(Vec::new(), &game).unwrap();
        let mut host = Host::new(MACHINES as u8).unwrap();
        let mut trace = Vec::new();
        let mut mid = Vec::new();
        for round in 0..4 {
            // Empty, unequal short orders, maximum long orders, empty.
            // Reverse both arrival orders before sealing in canonical order.
            for slot in (0..MACHINES).rev() {
                let unit = units[slot];
                let to = position(slot, 9);
                let mut source =
                    OrderSource::new(MachineId(slot as u8), game.next_sequences()[slot]).unwrap();
                let mut pending = Vec::new();
                if round == 1 {
                    let commands = [
                        Command::Stop { unit },
                        Command::Produce { unit },
                        Command::ProduceCourier { unit },
                        Command::Give {
                            to: Player(u8::MAX),
                            amount: u32::MAX,
                        },
                        Command::Rally { unit, to: None },
                        Command::CancelProduction { unit },
                        Command::CancelConstruction { unit },
                        Command::RepeatProduction {
                            unit,
                            enabled: true,
                        },
                        Command::RepeatProduction {
                            unit,
                            enabled: false,
                        },
                        Command::PauseProduction { paused: true },
                        Command::PauseProduction { paused: false },
                        Command::Power {
                            unit,
                            enabled: false,
                        },
                        Command::Power {
                            unit,
                            enabled: true,
                        },
                        Command::Sell {
                            unit,
                            enabled: true,
                        },
                        Command::Sell {
                            unit,
                            enabled: false,
                        },
                    ];
                    for cmd in commands.into_iter().cycle().take(slot) {
                        pending.push(source.issue(cmd).unwrap());
                    }
                } else if round == 2 {
                    let construct = |building| Command::Construct {
                        unit,
                        at: to,
                        building,
                    };
                    let commands = [
                        Command::Attack {
                            unit,
                            target: units[(slot + 1) % MACHINES],
                        },
                        Command::Harvest { unit, at: to },
                        construct(Building::PowerPlant),
                        construct(Building::Factory),
                        construct(Building::Base),
                        construct(Building::Mine),
                        construct(Building::Refinery),
                        construct(Building::LandingZone),
                        construct(Building::Harbor),
                        Command::Rally { unit, to: Some(to) },
                        Command::AttackMove { unit, to },
                        Command::Patrol { unit, to },
                        Command::Waypoint { unit, to },
                        Command::Move { unit, to },
                    ];
                    for cmd in commands
                        .into_iter()
                        .cycle()
                        .take(ORDERS_PER_MACHINE as usize - 1)
                        // The final order must stay a move as new tags are added.
                        .chain([Command::Move { unit, to }])
                    {
                        pending.push(source.issue(cmd).unwrap());
                    }
                }
                for order in pending.into_iter().rev() {
                    assert!(host.submit(order).unwrap());
                }
            }
            let turn = host.seal().unwrap();
            let bytes = encode(&turn).unwrap();
            assert_eq!(decode(&bytes).unwrap(), turn);
            if round == 2 {
                assert_eq!(turn.orders.len(), 4096);
                assert_eq!(bytes.len(), MAX_FRAME);
                assert_eq!(MAX_FRAME, 57_350);
            }
            let ticks = game.advance(turn.clone()).unwrap();
            tape.record(&turn, &ticks).unwrap();
            trace.extend(ticks);
            if round == 1 {
                mid = game.save();
                game = Session::restore(land.clone(), &mid).unwrap();
            }
        }
        for (i, unit) in units.into_iter().enumerate() {
            assert_eq!(
                game.next_sequences()[i],
                OrderNo(i as u32 + ORDERS_PER_MACHINE)
            );
            assert_eq!(game.world().unit(unit).unwrap().pos(), position(i, 9));
        }
        let final_state = game.save();
        let recording = tape.finish().unwrap();
        let mut replayed = Vec::new();
        let end = replay::play(land, &recording[..], |tick| replayed.push(tick)).unwrap();
        assert_eq!(trace, replayed);
        assert_eq!(end.save(), final_state);
        if let Some(dir) = std::env::var_os("MOON_TEST_OUTPUT") {
            let write = |name: &str, bytes: &[u8]| {
                std::fs::File::create_new(std::path::Path::new(&dir).join(name))
                    .unwrap()
                    .write_all(bytes)
                    .unwrap();
            };
            let mut log = Vec::new();
            for tick in trace {
                writeln!(log, "{tick}").unwrap();
            }
            write("capacity.rec", &recording);
            write("capacity.txt", &log);
            write("capacity-mid.save", &mid);
            write("capacity.save", &final_state);
        }
    }
}
