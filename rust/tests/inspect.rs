//! The CLI must recognize file contents and built-in terrain without hints
//! and inspect through the last confirmed state.
use moon2510::land::Land;
use moon2510::peer::{Peer, Recovery};
use moon2510::replay::Recorder;
use moon2510::session::{RULES, Session, TICKS_PER_TURN, checksum, terrain_id};
use moon2510::skirmish;
use moon2510::turns::MachineId;
use moon2510::world::Player;
use std::fs;
use std::net::{TcpListener, TcpStream};
use std::path::PathBuf;
use std::process::Command;
use std::thread;
use std::time::Duration;

const TURNS: usize = 3;

struct Files(PathBuf);

impl Files {
    fn new(case: &str) -> Self {
        let dir = std::env::temp_dir().join(format!("moon-inspect-{case}-{}", std::process::id()));
        fs::create_dir(&dir).unwrap();
        Self(dir)
    }

    fn inspect(&self, bytes: &[u8], code: i32) -> String {
        // Use the same extensionless path for every format and failure.
        let name = "match data";
        let path = self.0.join(name);
        fs::write(&path, bytes).unwrap();
        let output = Command::new(env!("CARGO_BIN_EXE_moon2510"))
            .current_dir(&self.0)
            .args(["inspect", name])
            .output()
            .unwrap();
        assert_eq!(fs::read(path).unwrap(), bytes);
        assert_eq!(fs::read_dir(&self.0).unwrap().count(), 1);
        assert_eq!(output.status.code(), Some(code), "{output:?}");
        if code != 0 {
            assert!(output.stdout.is_empty(), "partial report: {output:?}");
        }
        String::from_utf8(output.stdout).unwrap()
    }

    fn check(&self, kind: &str, bytes: &[u8], game: &Session) {
        let report = self.inspect(bytes, 0);
        let save = game.save();
        let state = u64::from_le_bytes(*save.last_chunk().unwrap());
        let terrain = terrain_id(game.world().land());
        for (key, expected) in [
            ("Kind", kind.to_owned()),
            ("Rules", RULES.to_string()),
            ("Terrain", format!("{terrain:016x}")),
            ("Tick", game.world().tick().to_string()),
            ("State", format!("{state:016x}")),
        ] {
            let mut fields = report.lines().filter_map(|line| {
                let mut words = line.split_whitespace();
                (words.next() == Some(key)).then_some(words)
            });
            let value = fields
                .next()
                .unwrap_or_else(|| panic!("missing {key}: {report}"));
            assert!(
                value.eq([expected.as_str()]),
                "expected {key} {expected}: {report}"
            );
            assert!(fields.next().is_none(), "duplicate {key}: {report}");
        }
    }
}

impl Drop for Files {
    fn drop(&mut self) {
        let _ = fs::remove_dir_all(&self.0);
    }
}

// A peer recovery bundle stores the penultimate checkpoint and a final
// committed turn. Its reported Tick and State must include that turn.
fn samples(mut game: Session) -> (Session, Vec<u8>, Vec<u8>) {
    let land = game.world().land().clone();
    let mut guest = Session::restore(land.clone(), &game.save()).unwrap();
    let listener = TcpListener::bind(("127.0.0.1", 0)).unwrap();
    let addr = listener.local_addr().unwrap();
    let client = TcpStream::connect_timeout(&addr, Duration::from_secs(10)).unwrap();
    let server = listener.accept().unwrap().0;
    let mut tape = Recorder::start(Vec::new(), &game).unwrap();
    let recovery = thread::scope(|scope| {
        let remote = scope.spawn(move || {
            let mut peer = Peer::join(client, MachineId(1), &guest).unwrap();
            for _ in 0..TURNS {
                let orders = skirmish::bot(guest.world(), Player(1));
                peer.advance(&mut guest, &orders).unwrap();
            }
            guest.save()
        });
        let mut host = Peer::host(vec![server], &game).unwrap();
        for _ in 0..TURNS {
            let orders = skirmish::bot(game.world(), Player(0));
            let ticks = host.advance(&mut game, &orders).unwrap();
            tape.record(host.last_turn().unwrap(), &ticks).unwrap();
        }
        assert_eq!(remote.join().unwrap(), game.save());
        host.encode_recovery(&game).unwrap()
    });
    assert_eq!(game.world().tick(), (TURNS * TICKS_PER_TURN) as u64);
    assert_eq!(
        Recovery::decode(land, &recovery).unwrap().latest().save(),
        game.save()
    );
    (game, tape.finish().unwrap(), recovery)
}

#[test]
fn inspect_identifies_builtin_terrain_and_reports_the_verified_final_state() {
    let files = Files::new("valid");
    for opening in [
        skirmish::start(Land::flat(32, 16).unwrap(), None, 12).unwrap(),
        skirmish::start(Land::arena(), None, 12).unwrap(),
        skirmish::builders(2, 12).unwrap(),
    ] {
        let (game, recording, recovery) =
            samples(opening.with_teams(&[5, 2]).unwrap().with_fog().unwrap());
        files.check("save", &game.save(), &game);
        files.check("recording", &recording, &game);
        files.check("recovery", &recovery, &game);
    }
}

fn refresh_checksum(bytes: &mut [u8]) {
    let (data, trailer) = bytes.split_last_chunk_mut::<8>().unwrap();
    trailer.copy_from_slice(&checksum(data).to_le_bytes());
}

fn wrong_rules(bytes: &[u8]) -> Vec<u8> {
    let mut copy = bytes.to_vec();
    // Recordings and recovery bundles use a six-byte header, then a
    // length-prefixed save. Keep every enclosing checksum valid.
    let save = if copy.starts_with(b"M25S") {
        copy.as_mut_slice()
    } else {
        let len = u32::from_le_bytes(copy[6..10].try_into().unwrap()) as usize;
        &mut copy[10..10 + len]
    };
    assert_eq!(&save[6..10], &RULES.to_le_bytes());
    save[6..10].copy_from_slice(&(RULES + 1).to_le_bytes());
    refresh_checksum(save);
    if copy.starts_with(b"M25B") {
        refresh_checksum(&mut copy);
    }
    copy
}

#[test]
fn inspect_rejects_damaged_files_and_unsupported_rules_without_rewriting() {
    let files = Files::new("invalid");
    let (game, mut recording, mut recovery) =
        samples(skirmish::start(Land::arena(), None, 12).unwrap());
    let mut save = game.save();
    for bytes in [&save, &recording, &recovery] {
        files.inspect(&bytes[..bytes.len() - 1], 1);
        let mut trailing = bytes.clone();
        trailing.push(0);
        files.inspect(&trailing, 1);
        files.inspect(&wrong_rules(bytes), 1);
    }
    *save.last_mut().unwrap() ^= 1;
    files.inspect(&save, 1);
    // The next turn in a checksummed header must agree with the world's tick.
    save[18] ^= 1;
    refresh_checksum(&mut save);
    files.inspect(&save, 1);
    // Corrupt each digest of the final tick just before the terminator.
    let end = recording.len() - 4;
    for index in [end - 16, end - 8] {
        recording[index] ^= 1;
        files.inspect(&recording, 1);
        recording[index] ^= 1;
    }
    // A valid envelope cannot excuse a turn that fails to reproduce
    // the advertised final state.
    let last = recovery.len() - 16;
    recovery[last] ^= 1;
    refresh_checksum(&mut recovery);
    files.inspect(&recovery, 1);
}
