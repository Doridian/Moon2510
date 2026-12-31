//! Open the selected file once. The setup preview owns its checkpoint,
//! and playback keeps the reader positioned at the first recorded turn.
use super::setup::Setup;
use crate::{
    Land, Map, Mode, Objective, Player, Prepared, Progress, Recovery, Result, Session, Start,
    checkpoint::{self, Input},
    display::quicksave::{NAMES_PER_TICK, valid_label},
    options, terrain_id,
};
use moon2510::replay::Replay;
use std::path::Path;

pub(super) enum Launch {
    Setup(Box<Setup>),
    Replay(Box<Prepared>),
}

fn terrain(dir: &str, id: u64) -> Result<(Map, Land)> {
    for (map, land) in [
        (Map::Arena, Land::arena()),
        (Map::Flat, Land::flat(32, 16)?),
        (Map::Flat, Land::basin()),
    ] {
        if terrain_id(&land) == id {
            return Ok((map, land));
        }
    }
    let map = checkpoint::locate(Path::new(dir), id, &Progress::default())?;
    let (land, _) = crate::terrain(map.clone())?;
    Ok((map, land))
}

// The local controller is absent from the synchronized game. Trust only
// matching exported names. A label can itself contain "--p" or "moon-p".
fn quick_slot(path: &Path, tick: u64) -> Option<u8> {
    let stem = path.file_stem()?.to_str()?.to_ascii_lowercase();
    let suffix = if let Some((label, suffix)) = stem.rsplit_once("--p") {
        if !valid_label(label) {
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

pub(super) fn from_file(dir: &str, path: &Path, file: std::fs::File) -> Result<Launch> {
    let name = path.to_str().ok_or("Unsupported checkpoint filename")?;
    let mut input = Input::from_file(name, file)?;
    let extension = match input {
        Input::Save(_) => "save",
        Input::Recording(_) => "rec",
        Input::Recovery(_) => "resume",
    };
    if !path
        .extension()
        .is_some_and(|e| e.eq_ignore_ascii_case(extension))
    {
        return Err(format!("File contents require the .{extension} extension").into());
    }
    let id = input.checked_header()?.terrain;
    let (map, land) = terrain(dir, id)?;
    let mut opts = options::parse("skirmish".into(), std::iter::empty())?;
    let (game, recovery, playback) = match input {
        Input::Save(bytes) => {
            let game = Session::restore(land, &bytes)?;
            opts.load = Some(name.to_owned());
            opts.host_slot = quick_slot(path, game.world().tick());
            if let Some(slot) = opts.host_slot
                && !game.world().players().any(|p| p == Player(slot))
            {
                return Err(format!("Player {slot} is absent from this save").into());
            }
            (game, None, None)
        }
        Input::Recovery(bytes) => {
            opts.recover = Some(path.to_owned());
            (
                Recovery::decode(land, &bytes)?.into_latest(),
                Some(bytes.into()),
                None,
            )
        }
        Input::Recording(reader) => {
            let (game, replay) = Replay::open(land, reader)?;
            (game, None, Some(replay))
        }
    };
    opts.builders = game.world().builder_skirmish();
    opts.map = map;
    if matches!(opts.map, Map::Flat) && opts.builders != (id == terrain_id(&Land::basin())) {
        return Err("Checkpoint does not match the built-in map's construction rules".into());
    }
    if let Some(replay) = playback {
        if game.objective() != Objective::None || game.next_sequences().len() < 2 {
            return Err("Expected a skirmish recording".into());
        }
        crate::validate_builder_checkpoint(&opts.map, &game)?;
        // Supply the opening directly, preserving normal map and model
        // resolution. The stream verifies commands as playback advances.
        opts.mode = Mode::Replay(name.to_owned());
        opts.setup = false;
        opts.turns = Some(u32::MAX);
        opts.auto = true;
        let mut ready =
            crate::prepare_observed(opts, None, &Progress::default(), Some(Start::new(game)))?;
        ready.state.playback = Some(replay);
        Ok(Launch::Replay(Box::new(ready)))
    } else {
        Ok(Launch::Setup(Box::new(Setup::from_checkpoint(
            opts, game, recovery,
        )?)))
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::display::{
        KeyCode,
        browser::{Picker, setup::Action},
    };
    use moon2510::{replay::Recorder, skirmish};
    use std::{fs, path::PathBuf};

    fn open(dir: &str, path: &Path) -> Result<Launch> {
        from_file(dir, path, fs::File::open(path)?)
    }

    struct Folder(PathBuf);

    impl Folder {
        fn new(label: &str) -> Result<Self> {
            let path =
                std::env::temp_dir().join(format!("moon-resume-{label}-{}", std::process::id()));
            fs::create_dir(&path)?;
            Ok(Self(path))
        }
    }

    impl Drop for Folder {
        fn drop(&mut self) {
            let _ = fs::remove_dir_all(&self.0);
        }
    }

    #[test]
    fn menu_freezes_quicksaves_and_opens_recovery_without_connecting() -> Result<()> {
        let folder = Folder::new("menu")?;
        let dir = folder.0.to_str().unwrap();
        let save = folder.0.join("moon-p2-t5-1.SaVe");
        let bundle = folder.0.join("match.RESUME");
        for mut game in [
            skirmish::start_match(Land::arena(), 3, None, 12)?,
            skirmish::start_match(Land::flat(32, 16)?, 3, None, 12)?,
            skirmish::builders(3, 12)?
                .with_teams(&[3, 2, 3])?
                .with_fog()?,
        ] {
            game.advance(crate::local_turn(&game, Player(2), Vec::new())?)?;
            let expected = game.save();
            fs::write(&save, &expected)?;
            let Launch::Setup(mut setup) = open(dir, &save)? else {
                panic!("expected setup")
            };
            assert_eq!(setup.preview_save(), expected);
            fs::write(&save, b"replaced")?;
            let ready = setup.apply(Action::Start).ok_or("no local launch")?;
            assert_eq!(ready.state.game.save(), expected);
            assert_eq!(ready.state.player, Player(2));
            assert!(ready.state.peer.is_none());

            fs::write(&bundle, Recovery::new(&game).encode()?)?;
            let Launch::Setup(setup) = open(dir, &bundle)? else {
                panic!("expected recovery")
            };
            assert_eq!(setup.preview_save(), expected);
            assert_ne!(setup.key(KeyCode::Enter), Some(Action::Start));
            assert!(setup.into_waiting().is_none());
            assert_eq!(fs::read_dir(dir)?.count(), 2);
        }
        assert_eq!(quick_slot(Path::new("moon-p1-t5.save"), 5), Some(1));
        assert_eq!(quick_slot(&save, 0), None);
        assert_eq!(quick_slot(Path::new("moon-p1-t5-100.save"), 5), None);
        Ok(())
    }

    #[test]
    fn resume_uses_the_file_selected_before_a_rolling_replacement() -> Result<()> {
        use super::super::files::{Files, Input::Open};
        let folder = Folder::new("roll")?;
        let path = folder.0.join("current.save");
        let original = skirmish::start(Land::arena(), None, 12)?.save();
        fs::write(&path, &original)?;
        let mut files = Files::open(&folder.0)?;
        let (selected, file) = files.apply(Open).ok_or("missing selection")?;
        assert_eq!(selected, path);
        fs::rename(&path, folder.0.join("previous.save"))?;
        fs::write(&path, b"incomplete replacement")?;
        let Launch::Setup(setup) = from_file(folder.0.to_str().unwrap(), &selected, file)? else {
            panic!("expected setup")
        };
        assert_eq!(setup.preview_save(), original);
        assert!(files.apply(Open).is_none());
        Ok(())
    }

    #[test]
    fn named_checkpoint_preserves_slot_fifteen_and_confirmed_turn() -> Result<()> {
        let folder = Folder::new("named")?;
        let dir = folder.0.to_str().unwrap();
        let mut state = crate::display::tests::client().state.unwrap();
        state.game = skirmish::start_match(Land::arena(), 16, None, 12)?;
        state.player = Player(15);
        let mut app = crate::display::App::new(state);
        app.submit()?;
        let expected = app.state.as_ref().unwrap().game.save();
        // The label itself contains both possible slot markers.
        let label = "moon-p1-t3--p2-t4";
        app.save_named_in(&folder.0, label)?;
        app.save_named_in(&folder.0, label)?;
        let path = folder.0.join(format!("{label}--p15-t5-1.save"));
        let Launch::Setup(mut setup) = open(dir, &path)? else {
            panic!("expected setup")
        };
        assert_eq!(setup.preview_save(), expected);
        let ready = setup.apply(Action::Start).ok_or("no local launch")?;
        assert_eq!(ready.state.player, Player(15));
        assert_eq!(ready.state.game.save(), expected);
        assert!(ready.state.peer.is_none());
        Ok(())
    }

    #[test]
    fn named_slot_hint_requires_a_canonical_label_tick_and_suffix() {
        assert_eq!(
            quick_slot(Path::new("Stage 1--P15-T5-99.SAVE"), 5),
            Some(15)
        );
        assert_eq!(quick_slot(Path::new("Test--p0-t0.save"), 0), Some(0));
        for stem in [
            "--p1-t5",
            " Name--p1-t5",
            "Name --p1-t5",
            "Name.--p1-t5",
            "Name--p01-t5",
            "Name--p1-t05",
            "Name--p1-t6",
            "Name--p1-t5-0",
            "Name--p1-t5-01",
            "Name--p1-t5-100",
            &format!("{}--p1-t5", "a".repeat(33)),
        ] {
            assert_eq!(quick_slot(Path::new(&format!("{stem}.save")), 5), None);
        }
    }

    #[test]
    fn replay_starts_at_the_opening_and_checks_the_recorded_turn() -> Result<()> {
        let folder = Folder::new("recorded")?;
        let dir = folder.0.to_str().unwrap();
        let mut game = skirmish::builders(2, 91)?;
        let opening = game.save();
        let mut writer = Recorder::start(Vec::new(), &game)?;
        let turn = crate::local_turn(&game, Player(0), Vec::new())?;
        let ticks = game.advance(turn.clone())?;
        writer.record(&turn, &ticks)?;
        let mut bytes = writer.finish()?;
        let file = folder.0.join("match.REC");
        fs::write(&file, &bytes)?;
        let Launch::Replay(mut ready) = open(dir, &file)? else {
            panic!("expected replay")
        };
        assert_eq!(ready.state.game.save(), opening);
        assert!(ready.state.playback.is_some() && ready.state.auto);
        ready.state.advance(Vec::new())?;
        assert_eq!(ready.state.game.save(), game.save());
        ready.state.advance(Vec::new())?;
        assert!(ready.state.finished());
        drop(ready);

        let last_hash = bytes.len() - 5;
        bytes[last_hash] ^= 1;
        fs::write(&file, bytes)?;
        let Launch::Replay(mut ready) = open(dir, &file)? else {
            panic!("expected replay")
        };
        assert!(ready.state.advance(Vec::new()).is_err());
        assert_eq!(ready.state.game.save(), opening);
        Ok(())
    }

    #[test]
    fn wrong_file_kind_damaged_save_unknown_terrain_and_absent_slot_fail() -> Result<()> {
        let folder = Folder::new("invalid")?;
        let dir = folder.0.to_str().unwrap();
        let game = skirmish::builders(2, 1)?;
        let mut bytes = game.save();
        let wrong = folder.0.join("wrong.rec");
        fs::write(&wrong, &bytes)?;
        assert!(open(dir, &wrong).is_err());
        let absent = folder.0.join("moon-p2-t0.save");
        fs::write(&absent, &bytes)?;
        assert!(open(dir, &absent).is_err());
        let file = folder.0.join("check.save");
        bytes[16] ^= 1;
        fs::write(&file, bytes)?;
        assert!(open(dir, &file).is_err());
        fs::write(
            &file,
            skirmish::start_match(Land::flat(48, 32)?, 2, None, 3)?.save(),
        )?;
        assert!(open(dir, &file).is_err());
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_builder_menu_resume_finds_map_and_recipe() -> Result<()> {
        let dir = std::env::var("MOON_WD")?;
        let data = crate::archive(&dir)?;
        let (mission, land) = data.mission("marenectaris")?;
        let game = skirmish::installed_builders(land, &mission, &data.parameters()?, 2, 812)?;
        let folder = Folder::new("installed")?;
        let file = folder.0.join("builders.save");
        fs::write(&file, game.save())?;
        let Launch::Setup(mut setup) = open(&dir, &file)? else {
            panic!("expected setup")
        };
        assert_eq!(setup.preview_save(), game.save());
        let ready = setup.apply(Action::Start).ok_or("no installed launch")?;
        assert_eq!(ready.state.game.save(), game.save());
        assert_eq!(ready.wd_dir.as_deref(), Some(Path::new(&dir)));
        Ok(())
    }
}
