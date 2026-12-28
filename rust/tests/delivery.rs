//! Four replicas, two host changes, no sockets or clocks. The oracle knows
//! only when each input first reaches the host, independent of its queues.
use moon2510::land::Land;
use moon2510::session::Session;
use moon2510::turns::{Host, MachineId, Order, OrderKey, OrderNo, Replica, Turn, TurnNo};
use moon2510::world::{Command, Player, Pos, UnitId, World};

const PLAYERS: u8 = 4;
const INPUTS: u32 = 72;
const TURNS: u32 = INPUTS + 7;
const MAX_LAG: u32 = 5;

fn start() -> Session {
    let mut world = World::new(Land::flat(16, 16).unwrap(), 42);
    for x in 0..PLAYERS {
        world
            .spawn(
                Player(x),
                Pos {
                    x: u16::from(x),
                    y: 5,
                },
            )
            .unwrap();
    }
    Session::new(world, PLAYERS).unwrap()
}

fn input(slot: u8, n: u32) -> Order<Command> {
    Order {
        key: OrderKey {
            machine: MachineId(slot),
            sequence: OrderNo(n),
        },
        command: Command::Move {
            unit: UnitId::new(u32::from(slot) + 1).unwrap(),
            to: Pos {
                x: u16::from(slot),
                y: 4 + (n % 3) as u16,
            },
        },
    }
}

fn arrives(slot: u8, n: u32) -> u32 {
    // Slots 0 and 2 lose every fifth packet until its retry seven turns
    // later. Other commands can overtake it and arrive in batches.
    if slot % 2 == 1 {
        return n;
    }
    n + [7, 0, 3, 0, 2][((n + u32::from(slot)) % 5) as usize]
}

#[test]
fn loss_retransmission_and_takeover() {
    let mut host = Host::new(PLAYERS).unwrap();
    let mut peers: Vec<_> = (0..PLAYERS)
        .map(|_| (Replica::new(PLAYERS).unwrap(), start()))
        .collect();
    let mut reference = start();
    let mut turns = Vec::new();
    let mut ticks = Vec::new();
    let mut next = [0; PLAYERS as usize];

    for round in 0..TURNS + MAX_LAG {
        if round < TURNS {
            let takeover = match round {
                16 => Some(1),
                48 => Some(3),
                _ => None,
            };
            if let Some(owner) = takeover {
                // This order reaches only the old host. Its unplayed turn
                // is discarded on promotion. It must survive via take_back.
                host.submit(input(owner, round)).unwrap();
                let speculative = host.seal().unwrap();
                let mut pending = Vec::new();
                for (id, (peer, _)) in peers.iter_mut().enumerate() {
                    peer.receive(speculative.clone()).unwrap();
                    pending.extend(peer.take_back(MachineId(id as u8)).unwrap());
                }
                // Reports from lagging senders include already committed
                // inputs and orders that were still behind a gap.
                for n in (0..round).rev() {
                    for slot in 0..PLAYERS {
                        if arrives(slot, n) < round {
                            pending.push(input(slot, n));
                        }
                    }
                }
                let promoted = &peers[usize::from(owner)].0;
                let first = promoted.next_turn().0 as usize;
                assert!(first < turns.len());
                host = promoted.promote(&turns[first..], pending).unwrap();
            }

            // Deliver in reverse order. Duplicate both pending and old keys.
            for n in (0..INPUTS).rev() {
                for slot in (0..PLAYERS).rev() {
                    let due = arrives(slot, n);
                    if due == round && takeover != Some(slot) {
                        assert!(host.submit(input(slot, n)).unwrap());
                        assert!(!host.submit(input(slot, n)).unwrap());
                    } else if due + 6 == round {
                        assert!(!host.submit(input(slot, n)).unwrap());
                    }
                }
            }

            // Only each sender's longest received prefix may run.
            let mut expected = Turn {
                number: TurnNo(round),
                orders: Vec::new(),
            };
            for (slot, n) in next.iter_mut().enumerate() {
                while *n < INPUTS && arrives(slot as u8, *n) <= round {
                    expected.orders.push(input(slot as u8, *n));
                    *n += 1;
                }
            }
            let actual = host.seal().unwrap();
            assert_eq!(actual, expected);
            ticks.push(reference.advance(expected).unwrap());
            turns.push(actual);
        }

        // Deliver later turns first. Retry lost turns until their deadline,
        // including turns that used to belong to another host.
        for (id, (peer, game)) in peers.iter_mut().enumerate() {
            for t in (round.saturating_sub(MAX_LAG)..=round.min(TURNS - 1)).rev() {
                let lag = if id == 0 {
                    0
                } else {
                    (3 * t + id as u32) % (MAX_LAG + 1)
                };
                if round >= t + lag {
                    let packet = host.sent(TurnNo(t)).unwrap();
                    peer.receive(packet.clone()).unwrap();
                    assert!(!peer.receive(packet.clone()).unwrap());
                }
            }
            while let Some(turn) = peer.pop().unwrap() {
                let i = game.next_turn().0 as usize;
                assert_eq!(turn, turns[i]);
                assert_eq!(game.advance(turn).unwrap(), ticks[i]);
            }
            assert!(peer.next_turn().0 + MAX_LAG > round);
            assert_eq!(peer.next_sequences(), game.next_sequences());
        }
    }
    for (mut peer, game) in peers {
        assert_eq!(peer.next_turn(), TurnNo(TURNS));
        assert_eq!(peer.next_sequences(), &[OrderNo(INPUTS); PLAYERS as usize]);
        assert_eq!(game.save(), reference.save());
        // Even after the retransmission window rolls over, no key can run twice.
        assert!(!peer.receive(turns[0].clone()).unwrap());
        assert_eq!(peer.pop().unwrap(), None);
    }
    assert!(!host.submit(input(0, 0)).unwrap());
    assert!(host.seal().unwrap().orders.is_empty());
}
