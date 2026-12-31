//! Reconsume CI output as game data, including a checkpoint from a
//! different target at the corresponding turn in each recording.
use crate::land::Land;
use crate::replay::Replay;
use crate::session::Session;
use std::fs;
use std::io::Write;
use std::path::PathBuf;

pub(crate) mod cliffs;
mod dam;
mod deck;
mod slope;
pub(crate) mod timing;

pub(crate) fn wide_land() -> Land {
    (0..16).fold(Land::flat(64, 64).unwrap(), |land, i| {
        land.with_deposit(6 + 17 * (i % 4), 6 + 17 * (i / 4), 50)
    })
}

pub(crate) fn footprint_land() -> Land {
    Land::flat(32, 64)
        .unwrap()
        .with_deposit(8, 8, 100)
        .with_deposit(23, 55, 100)
}

pub(crate) fn dam_land() -> Land {
    Land::flat(32, 32)
        .unwrap()
        .with_deposit(0, 2, 8)
        .with_deposit(8, 2, 3)
}

pub(crate) fn fortification_land() -> Land {
    Land::flat(32, 32)
        .unwrap()
        .with_deposit(0, 1, 11)
        .with_deposit(0, 2, 5)
}

pub(crate) fn tunnel_land() -> Land {
    (2..=28).fold(Land::flat(32, 32).unwrap(), |land, x| {
        land.with_tunnel(x, 14)
    })
}

pub(crate) fn quake_land() -> Land {
    (1..=14).fold(Land::flat(16, 16).unwrap(), |land, x| {
        land.with_tunnel(x, 8)
    })
}

pub(crate) fn breakout_land() -> Land {
    (69..=77).fold(Land::flat(96, 208).unwrap(), |land, x| {
        land.with_tunnel(x, 184)
    })
}

pub(crate) fn convoy_land() -> Land {
    Land::flat(32, 32).unwrap().with_tunnel(5, 18)
}

#[path = "../tests/support/native.rs"]
mod native;
pub(crate) use native::native_outputs;

#[test]
fn interchange_roles() {
    use std::path::Path;
    let [linux, windows, mac] = ["linux", "windows", "mac"].map(Path::new);
    for partner in [windows, mac] {
        let mut pair = [linux, partner].map(PathBuf::from);
        assert_eq!(native::roles(&pair), [linux, partner, partner]);
        pair.rotate_left(1);
        assert_eq!(native::roles(&pair), [partner, linux, linux]);
    }
    let all = [linux, windows, mac].map(PathBuf::from);
    assert_eq!(native::roles(&all), [linux, windows, mac]);
}

#[test]
fn interchange_native_recordings() {
    check_recordings(false);
}

#[test]
fn rocket_interchange_native_recordings() {
    check_recordings(true);
}

fn check_recordings(rockets_only: bool) {
    let Some(mut builds) = native_outputs() else {
        return;
    };
    for _ in 0..builds.len() {
        let [tapes, checkpoints, results] = native::roles(&builds);
        let check = |land: Land, name: &str, mid: Option<&str>, end: &str, trace: Option<&str>| {
            let file = fs::File::open(tapes.join(format!("{name}.rec"))).unwrap();
            let (mut game, mut replay) = Replay::open(land.clone(), file).unwrap();
            let start = game.world().tick();
            let mut resume = mid.map(|path| {
                let bytes = fs::read(checkpoints.join(path)).unwrap();
                Session::restore(land, &bytes).unwrap()
            });
            let mut ticks = Vec::new();
            loop {
                if resume
                    .as_ref()
                    .is_some_and(|s| s.next_turn() == game.next_turn())
                {
                    let other = resume.take().unwrap();
                    assert!(game.save() == other.save(), "checkpoint {name}");
                    game = other;
                }
                let Some(turn) = replay.advance(&mut game).unwrap() else {
                    break;
                };
                for tick in turn {
                    writeln!(&mut ticks, "{tick}").unwrap();
                }
            }
            assert!(resume.is_none(), "missed checkpoint {name}");
            assert!(
                game.save() == fs::read(results.join(end)).unwrap(),
                "final state {name}"
            );
            if let Some(path) = trace {
                // Defense scenarios record the trace from tick zero, but
                // their replay files begin just before the featured wave.
                let full = fs::read(results.join(path)).unwrap();
                let suffix = full
                    .split_inclusive(|&b| b == b'\n')
                    .skip(start as usize)
                    .flatten()
                    .copied();
                assert!(ticks.into_iter().eq(suffix), "trace {name}");
            }
        };
        if rockets_only {
            for name in ["rockets", "rocketmix", "linked", "rocketreach"] {
                check(
                    Land::flat(32, 32).unwrap(),
                    name,
                    Some(&format!("{name}-mid.save")),
                    &format!("{name}.save"),
                    Some(&format!("{name}.txt")),
                );
            }
            builds.rotate_left(1);
            continue;
        }
        check(
            Land::arena(),
            "match",
            Some("mid.save"),
            "final.save",
            Some("ticks.txt"),
        );
        check(
            Land::arena(),
            "harvest",
            Some("loaded.save"),
            "delivered.save",
            Some("delivery.txt"),
        );
        check(
            Land::flat(32, 64).unwrap().with_deposit(6, 11, 250),
            "tutorial",
            None,
            "tutorial.save",
            None,
        );
        for (land, name) in [
            (Land::basin(), "builders"),
            (Land::flat(32, 32).unwrap(), "route"),
            (Land::flat(16, 16).unwrap(), "defense"),
            (Land::flat(32, 32).unwrap(), "conquest"),
            (Land::flat(32, 32).unwrap(), "walker"),
            (Land::flat(32, 32).unwrap(), "pad"),
            (Land::flat(32, 32).unwrap(), "relay"),
            (Land::flat(32, 32).unwrap(), "freight"),
            (Land::flat(32, 32).unwrap(), "landing"),
            (Land::flat(32, 32).unwrap().with_deposit(8, 8, 17), "hover"),
            (Land::flat(32, 32).unwrap().with_deposit(8, 8, 17), "dual"),
            (
                (10..=14).fold(Land::flat(32, 32).unwrap(), |land, x| {
                    land.with_deposit(x, 9, 255)
                }),
                "raid",
            ),
            (
                Land::flat(32, 32).unwrap().with_deposit(17, 13, 11),
                "siege",
            ),
            (Land::flat(32, 32).unwrap(), "escort"),
            (Land::flat(32, 32).unwrap(), "cover"),
            (Land::flat(32, 32).unwrap().with_deposit(8, 8, 17), "lc"),
            (
                Land::flat(16, 16).unwrap().with_deposit(4, 4, 17),
                "assault",
            ),
            (Land::flat(32, 32).unwrap(), "artillery"),
            (Land::flat(32, 32).unwrap().with_climate(6), "daylight"),
            (tunnel_land(), "tunnel"),
            (quake_land(), "quake"),
            (quake_land(), "bombers"),
            (convoy_land(), "convoy"),
            (breakout_land(), "breakout"),
            (Land::flat(32, 32).unwrap(), "rescue"),
            (Land::flat(32, 32).unwrap(), "capture"),
            (Land::flat(32, 32).unwrap(), "pact"),
            (Land::flat(32, 32).unwrap(), "radar"),
            (dam_land(), "dam"),
            (Land::flat(16, 16).unwrap(), "expansion"),
            (Land::flat(32, 32).unwrap(), "travel"),
            (Land::arena(), "repair"),
            (Land::flat(16, 16).unwrap(), "capacity"),
            (Land::flat(16, 16).unwrap(), "sites"),
            (Land::flat(16, 16).unwrap(), "tower"),
            (Land::flat(16, 16).unwrap(), "sentries"),
            (Land::flat(16, 16).unwrap(), "solar"),
            (Land::flat(32, 32).unwrap(), "grid"),
            (Land::flat(16, 16).unwrap(), "belt"),
            (Land::flat(16, 16).unwrap(), "heavy"),
            (Land::flat(16, 16).unwrap(), "idlefire"),
            (Land::flat(16, 16).unwrap(), "depots"),
            (Land::flat(16, 16).unwrap(), "siterepair"),
            (Land::flat(16, 16).unwrap(), "courierflight"),
            (Land::flat(16, 16).unwrap(), "resupply"),
            (Land::flat(16, 16).unwrap(), "mobileammo"),
            (Land::flat(16, 16).unwrap(), "takeover"),
            (Land::flat(16, 16).unwrap(), "linkedbelt"),
            (
                Land::flat(16, 16).unwrap().with_deposit(1, 0, 100),
                "orehaul",
            ),
            (Land::flat(32, 16).unwrap(), "obstacle"),
            (Land::flat(16, 16).unwrap(), "beamcancel"),
            (Land::flat(16, 16).unwrap(), "beamcover"),
            (Land::flat(16, 16).unwrap(), "chase"),
            (Land::flat(16, 16).unwrap(), "promotion"),
            (Land::flat(16, 16).unwrap(), "rankedreach"),
            (Land::flat(16, 16).unwrap(), "veteran"),
            (wide_land(), "widebuilders"),
            (wide_land(), "wideproducts"),
            (footprint_land(), "footprint"),
            (Land::arena(), "rough"),
            (cliffs::level(180, 3), "cliffs"),
            (slope::land(), "slope"),
            (deck::land(), "deck"),
            (timing::land(), "depth"),
            (Land::flat(16, 16).unwrap(), "screen"),
            (cliffs::level(180, 3), "ridgefire"),
            (Land::arena(), "shore"),
            (Land::arena(), "fleet"),
            (Land::basin(), "blockade"),
            (Land::airlift(), "airlift"),
            (Land::flat(32, 32).unwrap(), "orbital"),
            (fortification_land(), "fortification"),
            (Land::flat(32, 32).unwrap(), "centers"),
            (Land::flat(32, 32).unwrap(), "vanguard"),
            (invasion_land(), "invasion"),
            (Land::flat(16, 16).unwrap(), "factorychoice"),
            (Land::flat(16, 16).unwrap(), "builderchoice"),
            (Land::flat(16, 16).unwrap(), "factoryexchange"),
            (Land::flat(16, 16).unwrap(), "placedfactory"),
            (Land::flat(16, 16).unwrap(), "cargo"),
            (Land::flat(32, 32).unwrap(), "transportlesson"),
            (Land::flat(32, 32).unwrap(), "training"),
            (Land::flat(32, 32).unwrap(), "salvage"),
            (Land::flat(32, 32).unwrap(), "tutorialucs"),
            (
                Land::flat(32, 32)
                    .unwrap()
                    .with_tunnel(5, 14)
                    .with_tunnel(23, 14),
                "passage",
            ),
            (relief_land(), "relief"),
            (Land::flat(32, 32).unwrap(), "ion"),
            (Land::flat(32, 32).unwrap(), "radars"),
            (Land::flat(32, 32).unwrap(), "coalition"),
            (Land::flat(32, 32).unwrap(), "raidfinal"),
            (Land::flat(32, 32).unwrap(), "coalitionfinal"),
            (Land::arena(), "flight"),
            (Land::flat(32, 32).unwrap(), "alliance"),
            (Land::arena(), "fog"),
        ] {
            check(
                land,
                name,
                Some(&format!("{name}-mid.save")),
                &format!("{name}.save"),
                (name != "route")
                    .then_some(format!("{name}.txt"))
                    .as_deref(),
            );
        }
        builds.rotate_left(1);
    }
}

pub(crate) fn relief_land() -> Land {
    (1..=54).fold(Land::flat(64, 64).unwrap(), |land, x| {
        land.with_tunnel(x, 36)
    })
}
pub(crate) fn invasion_land() -> Land {
    (1..=22).fold(Land::flat(32, 32).unwrap(), |land, x| {
        land.with_tunnel(x, 12)
    })
}

/// Record the same scenario on every native target. The comparison job
/// restores the mid-game save using a different target's recording.
pub(crate) fn mission(game: Session, name: &str, checkpoint: u64) -> Session {
    mission_with_orders(game, name, checkpoint, |g| {
        let mut host = crate::turns::Host::resume(g.next_turn(), g.next_sequences()).unwrap();
        host.seal().unwrap()
    })
}

pub(crate) fn mission_with_orders(
    mut game: Session,
    name: &str,
    checkpoint: u64,
    orders_for: impl Fn(&Session) -> crate::turns::Turn<crate::world::Command>,
) -> Session {
    use crate::replay::{self, Recorder};
    assert_eq!(game.world().tick(), 0, "trace must begin at tick zero");
    let land = game.world().land().clone();
    let mut tape = Recorder::start(Vec::new(), &game).unwrap();
    let mut log = Vec::new();
    let mut mid = None;
    while game.world().tick() < checkpoint + 25 {
        assert!(!game.finished());
        let orders = orders_for(&game);
        let ticks = game.advance(orders.clone()).unwrap();
        tape.record(&orders, &ticks).unwrap();
        for t in ticks {
            writeln!(log, "{t}").unwrap();
        }
        if game.world().tick() == checkpoint {
            let bytes = game.save();
            game = Session::restore(land.clone(), &bytes).unwrap();
            assert!(bytes == game.save());
            mid = Some(bytes);
        }
    }
    let recording = tape.finish().unwrap();
    let mut played = Vec::new();
    let end = replay::play(land, &recording[..], |t| writeln!(played, "{t}").unwrap()).unwrap();
    assert!(log == played && game.save() == end.save());
    let mid = mid.unwrap();
    if let Some(dir) = std::env::var_os("MOON_TEST_OUTPUT") {
        for (suffix, bytes) in [
            (".txt", log),
            (".rec", recording),
            ("-mid.save", mid),
            (".save", end.save()),
        ] {
            fs::File::create_new(PathBuf::from(&dir).join(format!("{name}{suffix}")))
                .unwrap()
                .write_all(&bytes)
                .unwrap();
        }
    }
    end
}
