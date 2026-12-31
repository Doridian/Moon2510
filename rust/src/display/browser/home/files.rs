//! Browse local names, sizes and modification times. Decoding starts only
//! when the user explicitly opens the selected save or recording.
use super::page::inside;
use crate::display::{
    Canvas, KeyCode,
    interface::{button, frame, heading, label},
    scene::{GOLD, MUTED, PAPER},
};
use std::{
    cmp::Ordering,
    fs,
    path::{Path, PathBuf},
    time::{Duration, Instant, SystemTime},
};

const ROWS: usize = 8;
type Control = ([f32; 4], &'static str, Option<Input>);

pub(super) struct Files {
    entries: Vec<Entry>,
    // Indices into the original directory scan in display order.
    order: Vec<usize>,
    filter: Filter,
    sort: Sort,
    selected: usize,
    unavailable: bool,
    previous: Option<(usize, Instant, [f32; 2])>,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) enum Input {
    Select(usize),
    Filter(Filter),
    Sort,
    Open,
    Back,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) enum Filter {
    All,
    Saves,
    Replays,
    Recovery,
}

impl Filter {
    fn next(self) -> Self {
        match self {
            Self::All => Self::Saves,
            Self::Saves => Self::Replays,
            Self::Replays => Self::Recovery,
            Self::Recovery => Self::All,
        }
    }
}

struct Entry {
    path: PathBuf,
    kind: Filter,
    modified: Option<SystemTime>,
    bytes: u64,
}

#[derive(Clone, Copy)]
enum Sort {
    Newest,
    Name,
    Largest,
}

impl Sort {
    fn next(self) -> Self {
        match self {
            Self::Newest => Self::Name,
            Self::Name => Self::Largest,
            Self::Largest => Self::Newest,
        }
    }

    fn compare(self, a: &Entry, b: &Entry) -> Ordering {
        // Like FilesDialog::sort_saves in src/savedialog.cpp, compare the
        // actual filenames. Rust has no rotating numbered autosave slots.
        match self {
            Self::Newest => b.modified.cmp(&a.modified),
            Self::Name => Ordering::Equal,
            Self::Largest => b.bytes.cmp(&a.bytes),
        }
        .then_with(|| a.path.cmp(&b.path))
    }
}

fn kind(path: &Path) -> Option<Filter> {
    let ext = path.extension()?.to_str()?;
    [
        ("rec", Filter::Replays),
        ("save", Filter::Saves),
        ("resume", Filter::Recovery),
    ]
    .into_iter()
    .find(|(suffix, _)| ext.eq_ignore_ascii_case(suffix))
    .map(|(_, name)| name)
}

fn size(bytes: u64) -> String {
    if bytes < 1024 {
        return format!("{bytes} B");
    }
    let power = bytes.ilog2() / 10;
    let unit = ["KiB", "MiB", "GiB", "TiB", "PiB", "EiB"][power as usize - 1];
    let value = bytes as f64 / (1_u64 << (power * 10)) as f64;
    format!("{value:.1} {unit}")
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
        if !fs::symlink_metadata(dir)?.is_dir() {
            return Err("Expected a local folder".into());
        }
        let mut files = Vec::new();
        for entry in fs::read_dir(dir)? {
            let entry = entry?;
            let path = entry.path();
            // DirEntry::metadata does not follow symlinks. A file may
            // disappear between listing the directory and inspecting it.
            if let Some(kind) = kind(&path)
                && let Ok(meta) = entry.metadata()
                && meta.is_file()
            {
                files.push(Entry {
                    path,
                    kind,
                    modified: meta.modified().ok(),
                    bytes: meta.len(),
                });
            }
        }
        Ok(Self::new(files))
    }

    fn new(entries: Vec<Entry>) -> Self {
        let mut files = Self {
            entries,
            order: Vec::new(),
            filter: Filter::All,
            sort: Sort::Newest,
            selected: 0,
            unavailable: false,
            previous: None,
        };
        files.reorder();
        files
    }

    fn reorder(&mut self) {
        let keep = self.order.get(self.selected).copied();
        self.order.clear();
        self.order
            .extend(self.entries.iter().enumerate().filter_map(|(i, entry)| {
                (self.filter == Filter::All || self.filter == entry.kind).then_some(i)
            }));
        self.order
            .sort_unstable_by(|&a, &b| self.sort.compare(&self.entries[a], &self.entries[b]));
        self.selected = keep
            .and_then(|id| self.order.iter().position(|&i| i == id))
            .unwrap_or(0);
    }

    fn visible(&self) -> std::ops::Range<usize> {
        let start = self.selected / ROWS * ROWS;
        start..(start + ROWS).min(self.order.len())
    }

    pub(super) fn scroll(&self, rows: isize) -> Option<Input> {
        let last = self.order.len().checked_sub(1)?;
        Some(Input::Select(
            self.selected.saturating_add_signed(rows).min(last),
        ))
    }

    pub(super) fn key(&self, key: KeyCode) -> Option<Input> {
        use KeyCode::*;
        match key {
            Escape => return Some(Input::Back),
            Tab => return Some(Input::Filter(self.filter.next())),
            KeyS => return Some(Input::Sort),
            _ => {}
        }
        let last = self.order.len().checked_sub(1)?;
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

    fn tabs(&self, c: &Canvas) -> [([f32; 4], &'static str, Input); 5] {
        let [x, y] = origin(c);
        let rect = |left, width| [x + left, y + 48., width, 34.];
        let sort = match self.sort {
            Sort::Newest => "Sort   Newest first",
            Sort::Name => "Sort   Name A-Z",
            Sort::Largest => "Sort   Largest first",
        };
        [
            (rect(24., 78.), "All", Input::Filter(Filter::All)),
            (rect(108., 106.), "Saves", Input::Filter(Filter::Saves)),
            (rect(220., 112.), "Replays", Input::Filter(Filter::Replays)),
            (
                rect(338., 126.),
                "Recovery",
                Input::Filter(Filter::Recovery),
            ),
            (rect(476., 220.), sort, Input::Sort),
        ]
    }

    pub(super) fn click(&self, c: &Canvas, logical: [f32; 2]) -> Option<Input> {
        if let Some((_, _, input)) = self
            .tabs(c)
            .into_iter()
            .find(|(rect, _, _)| inside(*rect, logical))
        {
            return Some(input);
        }
        if let Some(i) = self.visible().find(|&i| inside(row(c, i), logical)) {
            return Some(Input::Select(i));
        }
        self.controls(c)
            .into_iter()
            .find(|(rect, _, _)| inside(*rect, logical))
            .and_then(|(_, _, input)| input)
    }

    pub(super) fn cancel_press(&mut self) {
        self.previous = None;
    }

    // Only a second click on the same visible file can open it. A page
    // control also selects an index but must never count as a row click.
    pub(super) fn press(&mut self, c: &Canvas, point: [f32; 2], now: Instant) -> Option<Input> {
        let previous = self.previous.take();
        let input = self.click(c, point)?;
        if let Input::Select(i) = input
            && inside(row(c, i), point)
        {
            let entry = *self.order.get(i)?;
            if let Some((last, when, [x, y])) = previous
                && self.selected == i
                && last == entry
                && now.saturating_duration_since(when) <= Duration::from_millis(400)
                && (point[0] - x).abs().max((point[1] - y).abs()) < 5.
            {
                return Some(Input::Open);
            }
            self.previous = Some((entry, now, point));
        }
        Some(input)
    }

    pub(super) fn apply(&mut self, input: Input) -> Option<PathBuf> {
        self.unavailable = false;
        match input {
            Input::Select(i) if i < self.order.len() => self.selected = i,
            Input::Filter(filter) => {
                self.filter = filter;
                self.reorder();
            }
            Input::Sort => {
                self.sort = self.sort.next();
                self.reorder();
            }
            Input::Open => {
                let path = &self.entries[*self.order.get(self.selected)?].path;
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
        let cursor = [f32::NAN; 2];
        for (rect, title, input) in self.tabs(c) {
            button(c, rect, cursor, title, input == Input::Filter(self.filter));
        }
        if self.order.is_empty() {
            let message = match self.filter {
                Filter::All => "No .save, .resume or .rec files found",
                Filter::Saves => "No saved games (.save) found",
                Filter::Replays => "No replays (.rec) found",
                Filter::Recovery => "No recovery files (.resume) found",
            };
            label(c, line(240.), message, PAPER);
        }
        for i in self.visible() {
            let entry = &self.entries[self.order[i]];
            let name = entry.path.file_name().unwrap_or_default().to_string_lossy();
            let rect = row(c, i);
            let [left, top, _, h] = rect;
            let hover = button(c, rect, cursor, "", i == self.selected);
            label(
                c,
                [left + 8., top, 92., h],
                match entry.kind {
                    Filter::Saves => "Save",
                    Filter::Replays => "Replay",
                    Filter::Recovery => "Resume",
                    Filter::All => "File",
                },
                MUTED,
            );
            let color = if hover || i == self.selected {
                GOLD
            } else {
                PAPER
            };
            label(c, [left + 104., top, 438., h], &compact(&name, 40), color);
            label(c, [left + 546., top, 116., h], &size(entry.bytes), MUTED);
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
        } else {
            let pages = self.order.len().div_ceil(ROWS);
            let status = if pages == 0 {
                "No matches".to_owned()
            } else {
                format!("Page {} of {pages}", self.selected / ROWS + 1)
            };
            let hint = format!("Current folder    /    {status}    /    Tab  Filter    S  Sort");
            label(c, line(448.), &hint, PAPER);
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
            if name == "z.resume" {
                file.set_len(1536)?;
            }
            file.set_modified(UNIX_EPOCH + Duration::from_secs(1_700_000_000 + time))?;
        }
        #[cfg(unix)]
        {
            std::os::unix::fs::symlink(dir.join("old.save"), dir.join("pointer.save"))?;
            std::os::unix::fs::symlink(dir.join("sub.save"), dir.join("folder"))?;
            assert!(Files::open(&dir.join("folder")).is_err());
        }
        let mut files = Files::open(&dir)?;
        assert_eq!(
            files
                .order
                .iter()
                .map(|&i| files.entries[i].path.clone())
                .collect::<Vec<_>>(),
            ["b.REC", "z.resume", "old.save"].map(|name| dir.join(name))
        );
        assert_eq!(
            files.apply(files.key(Enter).expect("open")),
            Some(dir.join("b.REC"))
        );
        let select = files.click(&c, center(row(&c, 1))).expect("row");
        assert_eq!(files.apply(select), None);
        assert_eq!(files.apply(Input::Filter(Filter::Recovery)), None);
        assert_eq!(files.visible(), 0..1);
        assert_eq!(files.entries[files.order[0]].bytes, 1536);
        assert_eq!(files.apply(Input::Filter(Filter::All)), None);
        assert_eq!(files.selected, 1);
        assert_eq!(files.apply(Input::Sort), None);
        assert_eq!(files.selected, 2);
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
    fn sizes_use_binary_units_even_for_large_recordings() {
        assert_eq!(size(0), "0 B");
        assert_eq!(size(1023), "1023 B");
        assert_eq!(size(1536), "1.5 KiB");
        assert_eq!(size(1 << 20), "1.0 MiB");
        assert_eq!(size(u64::MAX), "16.0 EiB");
    }

    #[test]
    fn filter_and_sort_work_on_the_scan_without_opening_a_file() {
        let mut files = Files::new(
            [
                ("two.save", 1, 300),
                ("first.SAVE", 2, 10),
                ("a.rec", 0, 300),
            ]
            .into_iter()
            .map(|(name, seconds, bytes)| Entry {
                path: name.into(),
                kind: kind(Path::new(name)).unwrap(),
                modified: Some(UNIX_EPOCH + Duration::from_secs(seconds)),
                bytes,
            })
            .collect(),
        );
        let mut c = Canvas::new(1366, 768);
        assert_eq!(files.order, [1, 0, 2]);
        let sort = files.click(&c, center(files.tabs(&c)[4].0)).unwrap();
        assert_eq!(files.key(KeyS), Some(sort));
        for order in [[2, 1, 0], [2, 0, 1], [1, 0, 2]] {
            assert_eq!(files.apply(sort), None);
            assert_eq!(files.order, order);
            assert_eq!(files.order[files.selected], 1);
        }
        for (tab, expected) in [
            (1, &[1, 0][..]),
            (2, &[2][..]),
            (3, &[][..]),
            (0, &[1, 0, 2][..]),
        ] {
            let action = files.click(&c, center(files.tabs(&c)[tab].0)).unwrap();
            assert_eq!(files.key(Tab), Some(action));
            assert_eq!(files.apply(action), None);
            assert_eq!(files.order, expected);
            assert_eq!(files.selected, 0);
            assert_eq!(
                files.key(Enter),
                (!expected.is_empty()).then_some(Input::Open)
            );
            if expected.is_empty() {
                assert_eq!(files.apply(Input::Open), None);
                assert_eq!(files.click(&c, center(row(&c, 0))), None);
                assert_eq!(files.key(PageDown), None);
            }
            files.draw(&mut c, None);
            assert!(!files.unavailable);
            assert!(
                c.vertices
                    .iter()
                    .all(|v| v.pos.iter().all(|p| p.abs() <= 1.))
            );
            c.vertices.clear();
        }
    }

    #[test]
    fn a_double_click_opens_only_the_same_row_without_intervening_navigation() {
        let c = Canvas::new(1920, 1080);
        let mut files = Files::new(
            (0..ROWS + 1)
                .map(|i| Entry {
                    path: PathBuf::from(format!("{i}.save")),
                    kind: Filter::Saves,
                    modified: None,
                    bytes: 0,
                })
                .collect(),
        );
        let at = center(row(&c, 0));
        let now = crate::display::presentation_time();
        let select = Some(Input::Select(0));
        assert_eq!(files.press(&c, at, now), select);
        let late = now + Duration::from_millis(401);
        assert_eq!(files.press(&c, at, late), select);
        files.cancel_press();
        assert_eq!(files.press(&c, at, late), select);
        assert_eq!(files.press(&c, [at[0] + 12., at[1]], late), select);
        assert_eq!(files.press(&c, at, late), select);
        assert_eq!(
            files.press(&c, at, late + Duration::from_millis(100)),
            Some(Input::Open)
        );
        let next = center(files.controls(&c)[1].0);
        assert_eq!(files.press(&c, next, late), Some(Input::Select(ROWS)));
        assert!(files.previous.is_none());
    }

    #[test]
    fn last_page_only_selects_visible_rows() {
        let mut files = Files::new(
            (0..ROWS + 2)
                .map(|n| Entry {
                    path: PathBuf::from(format!("{n}.rec")),
                    kind: Filter::Replays,
                    modified: None,
                    bytes: 0,
                })
                .collect(),
        );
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
        assert_eq!(files.apply(files.scroll(100).unwrap()), None);
        assert_eq!(files.selected, ROWS + 1);
        assert_eq!(files.apply(files.scroll(-100).unwrap()), None);
        assert_eq!(files.selected, 0);
        files.apply(Input::Filter(Filter::Saves));
        assert_eq!(files.scroll(1), None);
    }
}
