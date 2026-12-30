//! Combat effects are local. Use the settled frame's camera and fog.
//! No sound source is opened by path outside the WD archive reader.
mod bank;
#[cfg(feature = "sound")]
mod live;
mod mix;
#[cfg(feature = "sound")]
pub(super) mod presentation;
#[cfg(feature = "sound")]
pub(super) use live::Live;

use super::{App, Canvas};
use crate::Result;
use moon2510::{
    archive::Archive,
    world::{Beam, Pos},
};
use std::{
    fs::File,
    io::{BufWriter, Write},
    path::{Path, PathBuf},
};

const PACKS: [&str; 5] = ["SHT_SC", "SHT_HE", "SHT_HL", "EXP_FS_G", "EXP_FM_G"];

fn load_mixer(dir: &Path) -> Result<mix::Mixer> {
    let archive = Archive::open(dir)?;
    let mut sounds = std::array::from_fn(|_| Vec::new());
    for (clip, stem) in sounds.iter_mut().zip(PACKS) {
        *clip =
            bank::load(&archive, stem).map_err(|e| format!("cannot load effect {stem}: {e}"))?;
    }
    Ok(mix::Mixer::new(sounds))
}

pub(super) struct Track {
    mixer: mix::Mixer,
    writer: Option<BufWriter<File>>,
    path: PathBuf,
    remaining: u64,
}

impl Track {
    pub(super) fn start(dir: &Path, path: &Path, first: u64, last: u64) -> Result<Self> {
        let remaining = last
            .checked_sub(first)
            .and_then(|n| n.checked_add(1))
            .ok_or("invalid effects range")?;
        let mut header = Vec::new();
        mix::header(&mut header, remaining)?;
        let mixer = load_mixer(dir)?;
        let mut track = Self {
            mixer,
            path: path.to_owned(),
            writer: Some(BufWriter::new(File::create_new(path)?)),
            remaining,
        };
        track
            .writer
            .as_mut()
            .expect("new effects track")
            .write_all(&header)?;
        Ok(track)
    }

    pub(super) fn tick(&mut self, app: &App, c: &Canvas) -> Result<()> {
        self.remaining = self
            .remaining
            .checked_sub(1)
            .ok_or("too many effects ticks")?;
        let mut cues = Cues::default();
        gather(&mut cues, app, c);
        for (sound, pan) in cues.events() {
            self.mixer.play(sound, pan);
        }
        self.mixer
            .tick(self.writer.as_mut().expect("active effects track"))?;
        Ok(())
    }

    pub(super) fn finish(mut self) -> Result<()> {
        if self.remaining != 0 {
            return Err("effects ended early".into());
        }
        let writer = self.writer.as_mut().expect("active effects track");
        writer.flush()?;
        writer.get_ref().sync_all()?;
        self.writer.take();
        Ok(())
    }
}

impl Drop for Track {
    fn drop(&mut self) {
        // The file was exclusively created here. On broken output or
        // failed playback, remove an incomplete sibling of the video.
        if let Some(writer) = self.writer.take() {
            drop(writer);
            let _ = std::fs::remove_file(&self.path);
        }
    }
}

// Keep the first event of each class per horizontal quarter. A pile
// of identical impacts should not overwhelm everything else on screen.
#[derive(Default)]
struct Cues([[Option<f32>; 4]; PACKS.len()]);
impl Cues {
    fn insert(&mut self, sound: usize, x: f32) {
        let slot = ((x * 4.) as usize).min(3);
        self.0[sound][slot].get_or_insert(2. * x - 1.);
    }

    fn events(&self) -> impl Iterator<Item = (usize, f32)> + '_ {
        self.0
            .iter()
            .enumerate()
            .rev()
            .flat_map(|(sound, band)| band.iter().filter_map(move |&x| x.map(|pan| (sound, pan))))
            .take(12)
    }
}

fn gather(cues: &mut Cues, app: &App, c: &Canvas) {
    let state = app.state.as_ref().expect("presented match");
    let world = app.visible_world(state);
    let layer = app.camera.layer;
    let player = state.player;
    let view = app.board_view(c, world);
    let mut cue = |kind, at: Pos| {
        let center = view.center(at);
        if view.on_board(c, center) && world.visible_on(player, layer, at) {
            cues.insert(kind, center[0] / c.w);
        }
    };
    for (from, to, beam) in world.visual_shots(layer) {
        if !world.visible_on(player, layer, to) {
            continue;
        }
        let sound = match beam {
            None => 0,
            Some(Beam::Electric) => 1,
            Some(Beam::Thermal) => 2,
        };
        cue(sound, from);
    }
    for hit in app.headings.impacts().iter().filter(|hit| hit.age == 0) {
        cue(3, hit.tile);
    }
    for burst in app.headings.bursts().iter().filter(|burst| burst.age == 0) {
        cue(4, burst.tile);
    }
}

#[cfg(test)]
mod cue_tests;
