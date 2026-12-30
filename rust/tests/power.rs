//! Switch hosts while the plant and one paid producer are both off.
//! The base is still enabled and the factory can be enabled before power returns.
use moon2510::land::Land;
use moon2510::peer::Peer;
use moon2510::replay::{Recorder, Replay};
use moon2510::session::{Session, TICKS_PER_TURN, Tick};
use moon2510::skirmish;
use moon2510::turns::{Host, MachineId, OrderNo, OrderSource};
use moon2510::world::{Building, Command, Error, Player, Pos, UnitId, World};
use std::fs;
use std::net::{TcpListener, TcpStream};
use std::path::PathBuf;
use std::thread;
use std::time::Duration;

#[path = "support/native.rs"]
mod native;

const OWNER: Player = Player(0);
const BUILDER: Pos = Pos { x: 9, y: 9 };
const PLANT: Pos = Pos { x: 9, y: 8 };
const FACTORY: Pos = Pos { x: 10, y: 9 };
const BASE: Pos = Pos { x: 8, y: 9 };
const HANDOFF: u64 = 85;

fn id(w: &World, at: Pos) -> UnitId {
    w.unit_at(at).unwrap().id()
}

fn orders(w: &World, slot: MachineId) -> Vec<Command> {
    let build = |building, at| Command::Construct {
        unit: id(w, BUILDER),
        building,
        at,
    };
    let power = |at, enabled| Command::Power {
        unit: id(w, at),
        enabled,
    };
    let buy = |at| Command::Produce { unit: id(w, at) };
    match (slot.0, w.tick()) {
        (0, 0) => vec![build(Building::PowerPlant, PLANT)],
        (0, 20) => vec![build(Building::Factory, FACTORY)],
        (0, 50) => vec![build(Building::Base, BASE)],
        (0, 70) => vec![
            buy(FACTORY),
            buy(FACTORY),
            buy(BASE),
            Command::RepeatProduction {
                unit: id(w, FACTORY),
                enabled: true,
            },
        ],
        (0, 75 | 125) => vec![power(FACTORY, false)],
        (0, 80) => vec![
            power(PLANT, false),
            Command::CancelProduction {
                unit: id(w, FACTORY),
            },
        ],
        (0, HANDOFF) => vec![power(FACTORY, true), buy(FACTORY)],
        (0, 90 | 135) => vec![power(PLANT, true)],
        (0, 130) => vec![power(PLANT, false), power(FACTORY, true)],
        // The opposing player cannot override the owner's switch.
        (1, 75) => vec![power(FACTORY, true)],
        (1, 80) => vec![power(PLANT, true)],
        _ => vec![],
    }
}

#[test]
fn power_report_tracks_each_players_supply_across_switches_and_restore() {
    let mut game = skirmish::builders(2, 12).unwrap().with_fog().unwrap();
    let mut host = Host::new(2).unwrap();
    let [mut owner, mut other] =
        [0, 1].map(|slot| OrderSource::new(MachineId(slot), OrderNo(0)).unwrap());
    let other_builder = id(game.world(), Pos { x: 54, y: 54 });
    let other_plant = Pos { x: 54, y: 55 };
    let other_factory = Pos { x: 53, y: 54 };
    // Mirror the initial build, but leave the second player's grid running.
    while game.world().tick() < 95 {
        let w = game.world();
        for command in orders(w, MachineId(0)) {
            assert!(host.submit(owner.issue(command).unwrap()).unwrap());
        }
        let plan = match w.tick() {
            0 => Some((Building::PowerPlant, other_plant)),
            20 => Some((Building::Factory, other_factory)),
            _ => None,
        };
        if let Some((building, at)) = plan {
            let command = Command::Construct {
                unit: other_builder,
                building,
                at,
            };
            assert!(host.submit(other.issue(command).unwrap()).unwrap());
        }
        game.advance(host.seal().unwrap()).unwrap();
        let w = game.world();
        if w.tick() < 70 {
            continue;
        }
        check(w);
        let save = game.save();
        let grid = w.builder_power(OWNER).unwrap();
        let rival = w.builder_power(Player(1)).unwrap();
        assert!(w.builder_power(Player(2)).is_none());
        assert_eq!((grid.capacity, grid.reach), (100, 8));
        assert_eq!(w.construction_demand(Building::Factory), Some(40));
        assert_eq!(w.construction_demand(Building::Base), Some(20));
        assert_eq!(rival.plants.len(), 1);
        let load = &rival.plants[0];
        assert_eq!((load.id, load.spare), (id(w, other_plant), 60));
        assert_eq!(load.consumers, [id(w, other_factory)]);

        let [plant, factory, base] = [PLANT, FACTORY, BASE].map(|at| id(w, at));
        let edge = Pos { x: 17, y: 8 };
        let outside = Pos { x: 17, y: 10 };
        assert!(grid.covers(PLANT, edge));
        assert!(!grid.covers(PLANT, outside));
        assert_eq!(grid.supply_at(outside, 1), None);
        if w.powered(plant) {
            assert_eq!(grid.plants.len(), 1);
            let load = &grid.plants[0];
            assert_eq!((load.id, load.at), (plant, PLANT));
            if w.powered(factory) {
                assert_eq!(load.consumers, [factory, base]);
            } else {
                assert_eq!(load.consumers, [base]);
            }
            let spare = w.spare_power(OWNER).unwrap();
            assert_eq!(load.spare, spare);
            assert_eq!(grid.supply_at(edge, spare), Some(plant));
            assert_eq!(grid.supply_at(edge, spare + 1), None);
        } else {
            assert!(grid.plants.is_empty());
            assert_eq!(grid.supply_at(edge, 1), None);
        }
        assert_eq!(game.save(), save);
        game = Session::restore(Land::basin(), &save).unwrap();
        assert_eq!(game.world().builder_power(OWNER), Some(grid));
        assert_eq!(game.world().builder_power(Player(1)), Some(rival));
    }
}

fn check(w: &World) {
    let t = w.tick() as u16;
    assert!(!w.can_switch_power(id(w, BUILDER)));
    if t < 70 {
        return;
    }
    let [plant, factory, base] = [PLANT, FACTORY, BASE].map(|at| id(w, at));
    let grid = !matches!(t, 81..=90 | 131..=135);
    let enabled = !matches!(t, 76..=85 | 126..=130);
    for (site, setting, supplied) in [
        (plant, grid, grid),
        (factory, enabled, enabled && grid),
        (base, true, grid),
    ] {
        assert!(w.can_switch_power(site));
        assert_eq!(w.power_enabled(site), setting, "switch {site:?} at {t}");
        assert_eq!(w.powered(site), supplied, "power {site:?} at {t}");
    }
    let spare = if !grid {
        0
    } else if enabled {
        40
    } else {
        80
    };
    assert_eq!(w.spare_power(OWNER), Some(spare));
    assert_eq!(w.repeat_production(factory), t > 70);
    // The base gets ten work ticks before the blackout. The factory
    // gets only five, then resumes its original head after the refund.
    let carrier = match t {
        71..=80 => (1, 95 - t),
        81..=90 => (1, 15),
        91..=104 => (1, 105 - t),
        _ => (0, 0),
    };
    let tank = match t {
        71..=75 => (2, 110 - t),
        76..=80 => (2, 35),
        81..=90 => (1, 35),
        91..=124 => (1, 125 - t),
        // The empty repeat queue must wait for both switches.
        136..=140 => (1, 175 - t),
        _ => (0, 0),
    };
    assert_eq!(
        w.unit(base).unwrap().production(),
        Some(carrier),
        "base at {t}"
    );
    assert_eq!(
        w.unit(factory).unwrap().production(),
        Some(tank),
        "factory at {t}"
    );
    let credits = match t {
        70 => 1080,
        81..=135 => 855,
        _ => 705,
    };
    assert_eq!(w.credits(OWNER), credits, "balance at {t}");
    assert_eq!(
        w.units().filter(|u| u.is_carrier()).count(),
        usize::from(t >= 105)
    );
    assert_eq!(
        w.units().filter(|u| u.weapon_damage().is_some()).count(),
        usize::from(t >= 125)
    );
}

struct Run {
    game: Session,
    tape: Recorder<Vec<u8>>,
    trace: Vec<[Tick; TICKS_PER_TURN]>,
}

impl Run {
    fn new() -> Self {
        let game = skirmish::builders(2, 12).unwrap();
        let tape = Recorder::start(Vec::new(), &game).unwrap();
        Self {
            game,
            tape,
            trace: Vec::new(),
        }
    }

    fn play(&mut self, socket: TcpStream, slot: MachineId, host: MachineId, end: u64) {
        let mut peer = if slot == host {
            Peer::host_as(vec![socket], host, &self.game)
        } else {
            Peer::join_host(socket, slot, host, &self.game)
        }
        .unwrap();
        self.game.capture_frames();
        while self.game.world().tick() < end {
            let inputs = orders(self.game.world(), slot);
            let ticks = peer.advance(&mut self.game, &inputs).unwrap();
            self.tape.record(peer.last_turn().unwrap(), &ticks).unwrap();
            for (index, tick) in ticks.iter().enumerate() {
                let w = self.game.frame(index);
                assert_eq!(w.tick(), tick.number);
                check(w);
            }
            self.trace.push(ticks);
        }
    }
}

fn leg(host: &mut Run, guest: &mut Run, slot: u8, end: u64) {
    let listener = TcpListener::bind(("127.0.0.1", 0)).unwrap();
    let timeout = Duration::from_secs(10);
    let client = TcpStream::connect_timeout(&listener.local_addr().unwrap(), timeout).unwrap();
    let server = listener.accept().unwrap().0;
    for stream in [&client, &server] {
        stream.set_read_timeout(Some(timeout)).unwrap();
        stream.set_write_timeout(Some(timeout)).unwrap();
    }
    thread::scope(|scope| {
        scope.spawn(|| guest.play(client, MachineId(1 - slot), MachineId(slot), end));
        host.play(server, MachineId(slot), MachineId(slot), end);
    });
    assert_eq!(host.trace, guest.trace);
    assert_eq!(host.game.save(), guest.game.save());
}

fn verify(recording: &[u8], mid: &[u8], expected: &[u8], trace: &[[Tick; TICKS_PER_TURN]]) {
    let (mut game, mut replay) = Replay::open(Land::basin(), recording).unwrap();
    for ticks in trace {
        if game.world().tick() == HANDOFF {
            assert_eq!(game.save(), mid);
            game = Session::restore(Land::basin(), mid).unwrap();
            check(game.world());
        }
        assert_eq!(replay.advance(&mut game).unwrap(), Some(*ticks));
    }
    assert!(replay.advance(&mut game).unwrap().is_none());
    assert_eq!(game.save(), expected);
}

#[test]
fn interchange_power_handoff_restores_a_disabled_grid_and_separate_switches() {
    let (mut owner, mut other) = (Run::new(), Run::new());
    leg(&mut owner, &mut other, 0, HANDOFF);
    let mid = owner.game.save();
    let builds = native::native_outputs();
    let resume = builds.as_ref().map(|paths| {
        let bytes = fs::read(native::roles(paths)[1].join("power-mid.save")).unwrap();
        assert_eq!(bytes, mid);
        bytes
    });
    let checkpoint = resume.as_deref().unwrap_or(&mid);
    other.game = Session::restore(Land::basin(), checkpoint).unwrap();
    check(other.game.world());
    let mut preview = other.game.world().clone();
    let unit = id(&preview, PLANT);
    assert_eq!(
        preview.issue(
            Player(1),
            Command::Power {
                unit,
                enabled: true
            }
        ),
        Err(Error::WrongOwner)
    );
    let unit = id(&preview, FACTORY);
    assert_eq!(
        preview.issue(OWNER, Command::Produce { unit }),
        Err(Error::NoPower)
    );
    assert_eq!(preview.snapshot(), other.game.world().snapshot());

    leg(&mut other, &mut owner, 1, 140);
    let recording = owner.tape.finish().unwrap();
    assert_eq!(other.tape.finish().unwrap(), recording);
    let saved = owner.game.save();
    verify(&recording, &mid, &saved, &owner.trace);
    if let Some(dir) = std::env::var_os("MOON_TEST_OUTPUT") {
        let dir = PathBuf::from(dir);
        fs::write(dir.join("power.rec"), &recording).unwrap();
        fs::write(dir.join("power-mid.save"), &mid).unwrap();
        fs::write(dir.join("power.save"), &saved).unwrap();
    }
    if let Some(paths) = builds {
        let [source, _, reference] = native::roles(&paths);
        let input = fs::read(source.join("power.rec")).unwrap();
        let expected = fs::read(reference.join("power.save")).unwrap();
        assert_eq!(input, recording);
        assert_eq!(expected, saved);
        verify(&input, checkpoint, &expected, &owner.trace);
    }
}
