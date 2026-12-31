//! Browse local file names and modification times. Decoding starts only
//! when the user explicitly opens the selected save or recording.
use super::page::inside;
use crate::display::{
    Canvas, KeyCode,
    interface::{button, frame, heading, label},
    scene::{GOLD, MUTED, PAPER},
};
use std::{
    cmp::Reverse,
    fs,
    path::{Path, PathBuf},
};

const ROWS: usize = 8;
type Control = ([f32; 4], &'static str, Option<Input>);

pub(super) struct Files {
    entries: Vec<PathBuf>,
    selected: usize,
    unavailable: bool,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) enum Input {
    Select(usize),
    Open,
    Back,
}

fn kind(path: &Path) -> Option<&'static str> {
    let ext = path.extension()?.to_str()?;
    [("rec", "Replay"), ("save", "Save"), ("resume", "Resume")]
        .into_iter()
        .find(|(suffix, _)| ext.eq_ignore_ascii_case(suffix))
        .map(|(_, name)| name)
}

fn origin(c: &Canvas) -> [f32; 2] {
    [c.w * 0.5 - 360., c.h * 0.5 - 280.]
}

fn row(c: &Canvas, i: usize) -> [f32; 4] {
    let [x, y] = origin(c);
    [x + 24., y + 88. + (i % ROWS) as f32 * 44., 672., 40.]
}

// Preserve both the prefix and the extension of a long name. Keep control
// characters out of labels without changing the path passed to the loader.
fn compact(text: &str, limit: usize) -> String {
    let text = text.replace(char::is_control, " ");
    let n = text.chars().count();
    if n <= limit {
        return text;
    }
    let mut clean: String = text.chars().take(limit - 19).collect();
    clean.push_str("...");
    clean.extend(text.chars().skip(n - 16));
    clean
}

impl Files {
    pub(super) fn open(dir: &Path) -> crate::Result<Self> {
        let mut files = Vec::new();
        for entry in fs::read_dir(dir)? {
            let entry = entry?;
            let path = entry.path();
            // DirEntry::metadata does not follow symlinks. A file may
            // disappear between listing the directory and inspecting it.
            if kind(&path).is_some()
                && let Ok(meta) = entry.metadata()
                && meta.is_file()
            {
                files.push((Reverse(meta.modified().ok()), path));
            }
        }
        // Names break ties on filesystems with coarse timestamps.
        files.sort_unstable();
        Ok(Self {
            entries: files.into_iter().map(|(_, path)| path).collect(),
            selected: 0,
            unavailable: false,
        })
    }

    fn visible(&self) -> std::ops::Range<usize> {
        let start = self.selected / ROWS * ROWS;
        start..(start + ROWS).min(self.entries.len())
    }

    pub(super) fn key(&self, key: KeyCode) -> Option<Input> {
        use KeyCode::*;
        if key == Escape {
            return Some(Input::Back);
        }
        let last = self.entries.len().checked_sub(1)?;
        let i = self.selected;
        let index = match key {
            Enter | NumpadEnter | Space => return Some(Input::Open),
            ArrowUp => i.saturating_sub(1),
            ArrowDown => (i + 1).min(last),
            PageUp | ArrowLeft if i >= ROWS => i - ROWS,
            PageDown | ArrowRight if self.visible().end <= last => (i + ROWS).min(last),
            Home => 0,
            End => last,
            _ => return None,
        };
        Some(Input::Select(index))
    }

    fn controls(&self, c: &Canvas) -> [Control; 4] {
        let [x, y] = origin(c);
        let rect = |dx| [x + dx, y + 494., 136., 42.];
        [
            (rect(24.), "Previous", self.key(KeyCode::PageUp)),
            (rect(168.), "Next", self.key(KeyCode::PageDown)),
            (rect(416.), "Cancel", Some(Input::Back)),
            (rect(560.), "Open", self.key(KeyCode::Enter)),
        ]
    }

    pub(super) fn click(&self, c: &Canvas, logical: [f32; 2]) -> Option<Input> {
        if let Some(i) = self.visible().find(|&i| inside(row(c, i), logical)) {
            return Some(Input::Select(i));
        }
        self.controls(c)
            .into_iter()
            .find(|(rect, _, _)| inside(*rect, logical))
            .and_then(|(_, _, input)| input)
    }

    pub(super) fn apply(&mut self, input: Input) -> Option<PathBuf> {
        self.unavailable = false;
        match input {
            Input::Select(i) if i < self.entries.len() => self.selected = i,
            Input::Open => {
                let path = self.entries.get(self.selected)?;
                if fs::symlink_metadata(path).is_ok_and(|m| m.is_file()) {
                    return Some(path.clone());
                }
                self.unavailable = true;
            }
            _ => {}
        }
        None
    }

    pub(super) fn draw(&self, c: &mut Canvas, error: Option<&str>) {
        let [x, y] = origin(c);
        frame(c, 0, 0, [x, y, 720., 560.]);
        let line = |dy| [x + 24., y + dy, 672., 34.];
        heading(c, line(14.), "Saved games and replays", GOLD);
        label(c, line(46.), "Current folder     /     Newest first", PAPER);
        let cursor = [f32::NAN; 2];
        if self.entries.is_empty() {
            label(
                c,
                line(240.),
                "No .save, .resume or .rec files found",
                PAPER,
            );
        }
        for i in self.visible() {
            let path = &self.entries[i];
            let name = path.file_name().unwrap_or_default().to_string_lossy();
            let rect = row(c, i);
            let [left, top, _, h] = rect;
            let hover = button(c, rect, cursor, "", i == self.selected);
            label(
                c,
                [left + 8., top, 92., h],
                kind(path).unwrap_or_default(),
                MUTED,
            );
            let color = if hover || i == self.selected {
                GOLD
            } else {
                PAPER
            };
            label(c, [left + 104., top, 554., h], &compact(&name, 48), color);
        }
        if let Some(message) = error {
            label(c, line(448.), &compact(message, 72), 0xffab83);
        } else if self.unavailable {
            label(
                c,
                line(448.),
                "File unavailable. Reopen Resume to refresh the list.",
                0xffab83,
            );
        } else if !self.entries.is_empty() {
            let page = self.selected / ROWS + 1;
            let count = self.entries.len().div_ceil(ROWS);
            label(c, line(448.), &format!("Page {page} of {count}"), PAPER);
        }
        for (rect, text, input) in self.controls(c) {
            if input.is_some() {
                button(c, rect, cursor, text, false);
            } else {
                label(c, rect, text, MUTED);
            }
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use KeyCode::*;
    use std::time::{Duration, UNIX_EPOCH};

    fn center([x, y, w, h]: [f32; 4]) -> [f32; 2] {
        [x + w * 0.5, y + h * 0.5]
    }

    #[test]
    fn local_files_are_shallow_sorted_and_open_only_on_request() -> crate::Result<()> {
        let dir = std::env::temp_dir().join(format!("moon-picker-{}", std::process::id()));
        fs::create_dir(&dir)?;
        fs::create_dir(dir.join("sub.save"))?;
        fs::write(dir.join("sub.save/hidden.rec"), [])?;
        fs::write(dir.join("wrong.resume.bak"), [])?;
        let mut c = Canvas::new(1920, 1080);
        let empty = Files::open(&dir)?;
        empty.draw(&mut c, None);
        assert!(empty.entries.is_empty());
        assert_eq!(empty.key(Enter), None);
        assert_eq!(empty.key(Escape), Some(Input::Back));
        assert_eq!(
            empty.click(&c, center(empty.controls(&c)[2].0)),
            Some(Input::Back)
        );

        for (name, time) in [("old.save", 0), ("z.resume", 20), ("b.REC", 20)] {
            let file = fs::File::create(dir.join(name))?;
            file.set_modified(UNIX_EPOCH + Duration::from_secs(1_700_000_000 + time))?;
        }
        #[cfg(unix)]
        std::os::unix::fs::symlink(dir.join("old.save"), dir.join("pointer.save"))?;
        let mut files = Files::open(&dir)?;
        assert_eq!(
            files.entries,
            ["b.REC", "z.resume", "old.save"].map(|name| dir.join(name))
        );
        assert_eq!(
            files.apply(files.key(Enter).expect("open")),
            Some(dir.join("b.REC"))
        );
        let select = files.click(&c, center(row(&c, 1))).expect("row");
        assert_eq!(files.apply(select), None);
        let launch = files
            .click(&c, center(files.controls(&c)[3].0))
            .expect("open button");
        assert_eq!(files.apply(launch), Some(dir.join("z.resume")));
        fs::remove_file(dir.join("z.resume"))?;
        #[cfg(unix)]
        std::os::unix::fs::symlink(dir.join("old.save"), dir.join("z.resume"))?;
        assert_eq!(files.apply(launch), None);
        assert!(files.unavailable);
        fs::remove_dir_all(dir)?;
        Ok(())
    }

    #[test]
    fn last_page_only_selects_visible_rows() {
        let mut files = Files {
            entries: (0..ROWS + 2)
                .map(|n| PathBuf::from(format!("{n}.rec")))
                .collect(),
            selected: 0,
            unavailable: false,
        };
        let mut c = Canvas::new(960, 720);
        let next = files
            .click(&c, center(files.controls(&c)[1].0))
            .expect("next page");
        assert_eq!(files.key(PageDown), Some(next));
        assert_eq!(files.apply(next), None);
        assert_eq!(files.visible(), ROWS..ROWS + 2);
        files.draw(&mut c, Some("Could not load this recording"));
        assert_eq!(files.key(PageDown), None);
        assert_eq!(
            files.click(&c, center(row(&c, 1))),
            Some(Input::Select(ROWS + 1))
        );
        assert_eq!(files.click(&c, center(row(&c, 2))), None);
        assert_eq!(files.key(PageUp), Some(Input::Select(0)));
    }
}
