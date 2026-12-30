//! A TCP host change leaves five ticks on both sales. Cancel the factory
//! sale and buy a vehicle while the base completes its sale.
use moon2510::land::Land;
use moon2510::peer::Peer;
use moon2510::replay::{Recorder, Replay};
use moon2510::session::{Session, TICKS_PER_TURN, Tick};
use moon2510::skirmish;
use moon2510::turns::MachineId;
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
const MINE: Pos = Pos { x: 10, y: 10 };
const REFINERY: Pos = Pos { x: 9, y: 10 };
const HANDOFF: u64 = 205;

fn id(w: &World, at: Pos) -> UnitId {
    w.unit_at(at).unwrap().id()
}

fn orders(w: &World, slot: MachineId) -> Vec<Command> {
    let build = |building, at| Command::Construct {
        unit: id(w, BUILDER),
        building,
        at,
    };
    let sell = |at, enabled| Command::Sell {
        unit: id(w, at),
        enabled,
    };
    let buy = || Command::Produce {
        unit: id(w, FACTORY),
    };
    let repeat = |enabled| Command::RepeatProduction {
        unit: id(w, FACTORY),
        enabled,
    };
    match (slot.0, w.tick()) {
        (0, 0) => vec![build(Building::PowerPlant, PLANT)],
        (0, 20) => vec![build(Building::Factory, FACTORY)],
        (0, 50 | 210) => vec![build(Building::Base, BASE)],
        (0, 70) => vec![build(Building::Mine, MINE)],
        (0, 85) => vec![build(Building::Refinery, REFINERY)],
        (0, 100) => vec![buy(), sell(FACTORY, true)],
        // Pausing holds the repeat queue empty, but repeat still blocks sale.
        (0, 105) => vec![
            Command::CancelProduction {
                unit: id(w, FACTORY),
            },
            Command::PauseProduction { paused: true },
            repeat(true),
            sell(FACTORY, true),
        ],
        (0, 110) => vec![
            repeat(false),
            Command::PauseProduction { paused: false },
            sell(FACTORY, true),
            sell(BASE, true),
        ],
        (0, 115) => vec![buy(), repeat(true)],
        // A repeated start must not reset the countdown. A different
        // player cannot cancel either sale.
        (0, 120) => vec![sell(BASE, true)],
        (1, 120) => vec![sell(BASE, false), sell(FACTORY, false)],
        // The owner now plays as a guest. Only the base should disappear.
        (0, HANDOFF) => vec![sell(FACTORY, false), buy()],
        _ => vec![],
    }
}

fn check(w: &World) {
    let t = w.tick();
    if t < 100 {
        return;
    }
    if t == 100 {
        assert_eq!(w.sale_price(id(w, BUILDER)), None);
        for (at, price) in [
            (PLANT, 50),
            (FACTORY, 100),
            (BASE, 60),
            (MINE, 45),
            (REFINERY, 45),
        ] {
            assert_eq!(w.sale_price(id(w, at)), Some(price));
        }
    }
    let left = |end| (111..end).contains(&t).then(|| (210 - t) as u8);
    let factory = w.unit_at(FACTORY).unwrap();
    assert_eq!(factory.sale_ticks(), left(206), "factory at tick {t}");
    assert_eq!(w.repeat_production(factory.id()), (106..=110).contains(&t));
    let queue = match t {
        101..=105 => (1, (140 - t) as u16),
        206..=244 => (1, (245 - t) as u16),
        _ => (0, 0),
    };
    assert_eq!(factory.production(), Some(queue), "queue at tick {t}");
    if (210..230).contains(&t) {
        assert!(w.unit_at(BASE).is_none());
    } else {
        let base = w.unit_at(BASE).unwrap();
        assert_eq!(base.building(), Some(Building::Base));
        assert_eq!(base.sale_ticks(), left(210), "base at tick {t}");
    }
    // The cancelled sale never earns 100. The base pays 60 exactly
    // once on the hundredth tick, and its replacement costs the full 120.
    let balance = match t {
        100 | 106..=205 => 900,
        101..=105 | 206..=209 => 750,
        210 => 810,
        _ => 690,
    };
    assert_eq!(w.credits(OWNER), balance, "balance at tick {t}");
    assert_eq!(w.credits(Player(1)), 1500);
}

fn check_exclusions(w: &World) {
    let unit = id(w, FACTORY);
    let sell = Command::Sell {
        unit,
        enabled: true,
    };
    let buy = Command::Produce { unit };
    let repeat = Command::RepeatProduction {
        unit,
        enabled: true,
    };
    let mut preview = w.clone();
    assert_eq!(preview.issue(Player(1), sell), Err(Error::WrongOwner));
    for command in [buy, repeat] {
        assert_eq!(preview.issue(OWNER, command), Err(Error::Busy));
        assert_eq!(preview.snapshot(), w.snapshot());
        let mut open = w.clone();
        open.issue(
            OWNER,
            Command::Sell {
                unit,
                enabled: false,
            },
        )
        .unwrap();
        open.issue(OWNER, command).unwrap();
        assert_eq!(open.issue(OWNER, sell), Err(Error::Busy));
        assert_eq!(open.unit(unit).unwrap().sale_ticks(), None);
    }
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
fn interchange_sell_handoff_cancels_one_sale_and_finishes_another() {
    let (mut owner, mut other) = (Run::new(), Run::new());
    leg(&mut owner, &mut other, 0, HANDOFF);
    let old_base = id(owner.game.world(), BASE);
    let mid = owner.game.save();
    let builds = native::native_outputs();
    let resume = builds.as_ref().map(|paths| {
        let bytes = fs::read(native::roles(paths)[1].join("sell-mid.save")).unwrap();
        assert_eq!(bytes, mid);
        bytes
    });
    let checkpoint = resume.as_deref().unwrap_or(&mid);
    other.game = Session::restore(Land::basin(), checkpoint).unwrap();
    check(other.game.world());
    check_exclusions(other.game.world());
    leg(&mut other, &mut owner, 1, 245);
    let w = owner.game.world();
    assert_eq!(w.sale_price(old_base), None);
    assert_ne!(id(w, BASE), old_base);
    assert_eq!(w.sale_price(id(w, BASE)), Some(60));
    assert_eq!(w.units().filter(|u| u.weapon_damage().is_some()).count(), 1);
    let recording = owner.tape.finish().unwrap();
    assert_eq!(other.tape.finish().unwrap(), recording);
    let saved = owner.game.save();
    assert_eq!(
        Session::restore(Land::basin(), &saved).unwrap().save(),
        saved
    );
    verify(&recording, &mid, &saved, &owner.trace);
    if let Some(dir) = std::env::var_os("MOON_TEST_OUTPUT") {
        let dir = PathBuf::from(dir);
        fs::write(dir.join("sell.rec"), &recording).unwrap();
        fs::write(dir.join("sell-mid.save"), &mid).unwrap();
        fs::write(dir.join("sell.save"), &saved).unwrap();
    }
    if let Some(paths) = builds {
        let [source, _, reference] = native::roles(&paths);
        let input = fs::read(source.join("sell.rec")).unwrap();
        let expected = fs::read(reference.join("sell.save")).unwrap();
        assert_eq!(input, recording);
        assert_eq!(expected, saved);
        verify(&input, checkpoint, &expected, &owner.trace);
    }
}
