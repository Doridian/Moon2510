//! Persist a confirmed skirmish turn without advancing the simulation or
//! changing the current presentation frame, recording, or network stream.
use super::App;
use crate::{Objective, Result, recovery_file::write_new};
use moon2510::replay::MAX_SAVE;
use std::{io::ErrorKind, path::Path};

pub(super) const NAMES_PER_TICK: u8 = 100;

// The resume picker recognizes exactly the labels this writer emits.
pub(super) fn valid_label(label: &str) -> bool {
    (1..=32).contains(&label.len())
        && label.trim_matches(' ') == label
        && label
            .bytes()
            .all(|b| b.is_ascii_alphanumeric() || matches!(b, b' ' | b'-' | b'_'))
}

// The local controller is absent from the synchronized game. Trust only
// matching exported names. A label can itself contain "--p" or "moon-p".
pub(super) fn quick_slot(path: &Path, tick: u64) -> Option<u8> {
    let stem = path.file_stem()?.to_str()?.to_ascii_lowercase();
    let suffix = if let Some((label, suffix)) = stem.rsplit_once("--p") {
        // Only local saves support user-supplied labels.
        if !path.extension()?.eq_ignore_ascii_case("save") || !valid_label(label) {
            return None;
        }
        suffix
    } else {
        stem.strip_prefix("moon-p")?
    };
    let (player, time) = suffix.split_once("-t")?;
    let slot = player.parse::<u8>().ok()?;
    let time = if let Some((time, index)) = time.split_once('-') {
        let n = index.parse::<u8>().ok()?;
        if !(1..NAMES_PER_TICK).contains(&n) || index != n.to_string() {
            return None;
        }
        time
    } else {
        time
    };
    (player == slot.to_string() && time == tick.to_string()).then_some(slot)
}

impl App {
    pub(super) fn quicksave(&mut self) -> Result<()> {
        self.quicksave_in(Path::new("."))
    }

    fn quicksave_in(&mut self, directory: &Path) -> Result<()> {
        self.checkpoint_in(directory, None)
    }

    pub(super) fn save_named_in(&mut self, directory: &Path, label: &str) -> Result<()> {
        let label = label.trim_matches(' ');
        if !valid_label(label) {
            return Err("Use 1-32 letters A-Z, digits, spaces, hyphens or underscores".into());
        }
        self.checkpoint_in(directory, Some(label))
    }

    fn checkpoint_in(&mut self, directory: &Path, label: Option<&str>) -> Result<()> {
        let state = self.state.as_ref().ok_or("Waiting for turn confirmation")?;
        if label.is_some() && (state.peer.is_some() || self.exchange.is_some()) {
            return Err("Named saves are available in local skirmishes only".into());
        }
        if state.playback.is_some() {
            return Err("Cannot save during replay".into());
        }
        if state.game.objective() != Objective::None {
            return Err(if label.is_some() {
                "Named saves are available in local skirmishes only"
            } else {
                "F8 saves skirmishes only"
            }
            .into());
        }
        if state.finished() {
            return Err("Match has ended".into());
        }
        if !self.inputs.is_empty() {
            return Err("Submit or undo your queued orders first".into());
        }

        let bytes = state.game.save();
        if bytes.len() > MAX_SAVE {
            return Err("Checkpoint exceeds the save size limit".into());
        }
        let name = write_export(
            directory,
            state.save.as_deref(),
            state.player.0,
            state.game.world().tick(),
            label.map_or(Export::Quicksave, Export::Named),
            &bytes,
        )?;
        self.notice = Some(format!("Saved {name}"));
        Ok(())
    }
}

enum Export<'a> {
    Quicksave,
    Named(&'a str),
    Recovery,
    Screenshot,
}

pub(super) fn export_in(
    directory: &Path,
    reserved: Option<&str>,
    slot: u8,
    tick: u64,
    recovery: bool,
    bytes: &[u8],
) -> Result<String> {
    let export = if recovery {
        Export::Recovery
    } else {
        Export::Quicksave
    };
    write_export(directory, reserved, slot, tick, export, bytes)
}

pub(super) fn screenshot_in(
    directory: &Path,
    reserved: Option<&str>,
    slot: u8,
    tick: u64,
    bytes: &[u8],
) -> Result<String> {
    write_export(directory, reserved, slot, tick, Export::Screenshot, bytes)
}

fn write_export(
    directory: &Path,
    reserved: Option<&str>,
    slot: u8,
    tick: u64,
    export: Export<'_>,
    bytes: &[u8],
) -> Result<String> {
    let stem = match export {
        Export::Named(label) => format!("{label}--p{slot}-t{tick}"),
        _ => format!("moon-p{slot}-t{tick}"),
    };
    let (extension, kind) = match export {
        Export::Named(_) => ("save", "checkpoint"),
        Export::Quicksave => ("save", "quicksave"),
        Export::Recovery => ("resume", "recovery"),
        Export::Screenshot => ("png", "screenshot"),
    };
    let reserved = reserved.and_then(|path| Path::new(path).file_name());
    // Each participant may share a folder with another running client.
    // Let exclusive creation decide which name is free.
    for index in 0..NAMES_PER_TICK {
        let name = if index == 0 {
            format!("{stem}.{extension}")
        } else {
            format!("{stem}-{index}.{extension}")
        };
        // Keep the requested end-of-match filename available even
        // through a directory alias or on a case-insensitive volume.
        if reserved.is_some_and(|leaf| leaf.eq_ignore_ascii_case(std::ffi::OsStr::new(&name))) {
            continue;
        }
        match write_new(&directory.join(&name), bytes) {
            Ok(()) => return Ok(name),
            Err(e) if e.kind() == ErrorKind::AlreadyExists => continue,
            Err(e) => return Err(format!("Could not save {name}: {e}").into()),
        }
    }
    Err(format!("All {kind} names for this turn are taken").into())
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::display::tests::client;
    use moon2510::{
        land::Land,
        replay::Replay,
        session::Session,
        world::{Command, Player, Pos, World},
    };
    use std::{
        fs::{self, File},
        io::{BufReader, BufWriter},
    };

    fn in_dir(label: &str, test: impl FnOnce(&Path) -> Result<()>) -> Result<()> {
        let dir = std::env::temp_dir().join(format!("moon-quick-{label}-{}", std::process::id()));
        fs::create_dir(&dir)?;
        let result = test(&dir);
        fs::remove_dir_all(dir)?;
        result
    }

    #[test]
    fn simultaneous_screenshots_skip_reserved_and_occupied_names() -> Result<()> {
        in_dir("screenshots", |dir| {
            let reserved = Some("./MOON-P3-T41.PNG");
            write_new(&dir.join("moon-p3-t41-1.png"), b"keep")?;
            let start = std::sync::Barrier::new(2);
            let mut names = std::thread::scope(|scope| {
                let start = &start;
                (*b"ab")
                    .map(|tag| {
                        scope.spawn(move || {
                            start.wait();
                            screenshot_in(dir, reserved, 3, 41, &[tag]).unwrap()
                        })
                    })
                    .map(|worker| worker.join().unwrap())
            });
            for (name, tag) in names.iter().zip(*b"ab") {
                assert_eq!(fs::read(dir.join(name))?, [tag]);
            }
            names.sort();
            assert_eq!(names, ["moon-p3-t41-2.png", "moon-p3-t41-3.png"]);
            assert!(!dir.join("moon-p3-t41.png").exists());
            assert_eq!(fs::read(dir.join("moon-p3-t41-1.png"))?, b"keep");
            assert_eq!(
                screenshot_in(dir, reserved, 3, 42, b"next")?,
                "moon-p3-t42.png"
            );
            Ok(())
        })
    }

    #[test]
    fn recovery_exports_skip_existing_and_reserved_names() -> Result<()> {
        in_dir("resume", |dir| {
            let first = export_in(dir, None, 15, 42, true, b"first")?;
            assert_eq!(first, "moon-p15-t42.resume");
            let reserved = Some("./MOON-P15-T42-1.RESUME");
            let next = export_in(dir, reserved, 15, 42, true, b"next")?;
            assert_eq!(next, "moon-p15-t42-2.resume");
            assert!(!dir.join("moon-p15-t42-1.resume").exists());
            assert_eq!(fs::read(dir.join(first))?, b"first");
            assert_eq!(fs::read(dir.join(next))?, b"next");
            let save = export_in(dir, None, 15, 42, false, b"save")?;
            assert_eq!(save, "moon-p15-t42.save");
            assert_eq!(fs::read_dir(dir)?.count(), 3);
            Ok(())
        })
    }

    #[test]
    fn leaves_the_final_output_name_available() -> Result<()> {
        in_dir("final", |dir| {
            let mut app = client();
            let name = "moon-p0-t0.save";
            app.state.as_mut().unwrap().save = Some(dir.join(name).to_str().unwrap().into());
            app.quicksave_in(dir)?;
            assert!(!dir.join(name).exists());
            assert_eq!(app.notice.as_deref(), Some("Saved moon-p0-t0-1.save"));
            Ok(())
        })
    }

    #[test]
    fn named_saves_validate_labels_and_skip_reserved_or_occupied_names() -> Result<()> {
        in_dir("labels", |dir| {
            let mut app = client();
            for label in [
                "",
                "  ",
                "../A",
                "A\\B",
                "a.b",
                "C:",
                "A\t",
                "船",
                &"a".repeat(33),
            ] {
                assert!(app.save_named_in(dir, label).is_err());
            }
            assert!(fs::read_dir(dir)?.next().is_none());
            app.state.as_mut().unwrap().save = Some("./TEST 1-A_B--P0-T0.SAVE".to_owned());
            let before = app.state.as_ref().unwrap().game.save();
            write_new(&dir.join("Test 1-a_b--p0-t0-1.save"), b"keep")?;
            for suffix in [2, 3] {
                app.save_named_in(dir, "  Test 1-a_b  ")?;
                let name = format!("Test 1-a_b--p0-t0-{suffix}.save");
                assert_eq!(app.notice, Some(format!("Saved {name}")));
                assert_eq!(fs::read(dir.join(name))?, before);
            }
            assert!(!dir.join("Test 1-a_b--p0-t0.save").exists());
            assert_eq!(fs::read(dir.join("Test 1-a_b--p0-t0-1.save"))?, b"keep");
            app.save_named_in(dir, &"a".repeat(32))?;
            assert_eq!(fs::read_dir(dir)?.count(), 4);
            Ok(())
        })
    }

    #[test]
    fn saves_the_confirmed_tick_while_presenting_and_recording() -> Result<()> {
        in_dir("record", |dir| {
            let mut state = client().state.unwrap();
            state.player = Player(1);
            let path = dir.join("game.rec");
            state.recording = Some(crate::Recording::start(
                BufWriter::new(File::create_new(&path)?),
                &state.game,
            )?);
            let mut app = App::new(state);
            app.running = true;
            app.submit()?;
            let state = app.state.as_ref().unwrap();
            let land = state.game.world().land().clone();
            let confirmed = state.game.save();
            let remaining = state.remaining;
            let selected = app.selected.clone();
            let next = app.next;
            assert_eq!(app.visible_world(state).tick(), 1);
            assert_eq!(state.game.world().tick(), 5);

            app.quicksave_in(dir)?;
            assert_eq!(app.notice.as_deref(), Some("Saved moon-p1-t5.save"));
            write_new(&dir.join("moon-p1-t5-1.save"), b"keep")?;
            app.quicksave_in(dir)?;
            assert_eq!(app.notice.as_deref(), Some("Saved moon-p1-t5-2.save"));
            assert_eq!(fs::read(dir.join("moon-p1-t5-1.save"))?, b"keep");
            for name in ["moon-p1-t5.save", "moon-p1-t5-2.save"] {
                let bytes = fs::read(dir.join(name))?;
                assert_eq!(bytes, confirmed);
                assert_eq!(Session::restore(land.clone(), &bytes)?.save(), confirmed);
            }
            let state = app.state.as_ref().unwrap();
            assert_eq!(state.game.save(), confirmed);
            assert_eq!(state.remaining, remaining);
            assert_eq!(app.visible_world(state).tick(), 1);
            assert_eq!(app.selected, selected);
            assert_eq!(app.next, next);
            assert!(app.running && app.inputs.is_empty() && app.undo.is_empty());

            // Saving must neither end the recording nor add a replay turn.
            app.submit()?;
            let state = app.state.as_mut().unwrap();
            state.recording.take().unwrap().finish()?;
            let (mut game, mut replay) = Replay::open(land, BufReader::new(File::open(path)?))?;
            assert!(replay.advance(&mut game)?.is_some());
            assert_eq!(game.save(), confirmed);
            assert!(replay.advance(&mut game)?.is_some());
            assert_eq!(game.save(), state.game.save());
            state.playback = Some(replay);
            state.auto = true;
            assert!(app.quicksave_in(dir).is_err());
            assert!(app.save_named_in(dir, "Replay").is_err());
            assert_eq!(fs::read_dir(dir)?.count(), 4);
            Ok(())
        })
    }

    #[test]
    fn refuses_pending_orders_scripted_or_unavailable_matches_without_writing() -> Result<()> {
        in_dir("reject", |dir| {
            let mut app = client();
            let command = Command::Stop {
                unit: app.single().unwrap(),
            };
            app.queue(&[command])?;
            let before = app.state.as_ref().unwrap().game.save();
            assert!(app.quicksave_in(dir).is_err());
            assert!(app.save_named_in(dir, "Orders").is_err());
            assert_eq!(app.inputs, [command]);
            assert_eq!(app.undo.len(), 1);
            assert_eq!(app.undo[0].range, 0..1);
            assert_eq!(app.state.as_ref().unwrap().game.save(), before);

            let mut app = client();
            app.state.as_mut().unwrap().remaining = 0;
            assert!(app.quicksave_in(dir).is_err());
            assert!(app.save_named_in(dir, "Ended").is_err());
            app.state = None;
            assert!(app.quicksave_in(dir).is_err());
            assert!(app.save_named_in(dir, "Waiting").is_err());

            let mut world = World::new(Land::flat(16, 16)?, 12);
            world.spawn(Player(0), Pos { x: 2, y: 2 })?;
            world.spawn(Player(1), Pos { x: 12, y: 12 })?;
            let mut app = client();
            app.state.as_mut().unwrap().game = Session::new(world, 2)?.with_ed_tutorial(&[1, 2])?;
            assert!(app.quicksave_in(dir).is_err());
            assert!(app.save_named_in(dir, "Tutorial").is_err());
            assert!(fs::read_dir(dir)?.next().is_none());
            Ok(())
        })
    }

    #[test]
    fn refuses_to_overwrite_when_the_suffixes_are_exhausted() -> Result<()> {
        in_dir("full", |dir| {
            let mut app = client();
            File::create_new(dir.join("moon-p0-t0.save"))?;
            for i in 1..NAMES_PER_TICK {
                File::create_new(dir.join(format!("moon-p0-t0-{i}.save")))?;
            }
            assert!(app.quicksave_in(dir).is_err());
            assert_eq!(fs::read_dir(dir)?.count(), usize::from(NAMES_PER_TICK));
            for entry in fs::read_dir(dir)? {
                assert_eq!(entry?.metadata()?.len(), 0);
            }
            Ok(())
        })
    }
}
