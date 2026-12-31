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
const CHANGED: &str = "File changed. Review the updated list and open again.";
const UNAVAILABLE: &str = "File unavailable. Choose another file or press F5 to refresh.";
const SCAN_FAILED: &str = "Can't read this folder. Press F5 to retry.";
type Control = ([f32; 4], &'static str, Option<Input>);

pub(super) struct Files {
    dir: PathBuf,
    entries: Vec<Entry>,
    // Indices into the latest directory scan in display order.
    order: Vec<usize>,
    filter: Filter,
    sort: Sort,
    selected: usize,
    notice: Option<&'static str>,
    previous: Option<(usize, Instant, [f32; 2])>,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) enum Input {
    Select(usize),
    Filter(Filter),
    Sort,
    Refresh,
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

#[derive(PartialEq, Eq)]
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

// A presentation hint only. Compare the full timestamps when opening.
fn age(now: SystemTime, modified: Option<SystemTime>) -> String {
    let Some(time) = modified else {
        return "Unknown age".into();
    };
    let Ok(elapsed) = now.duration_since(time) else {
        return "Future date".into();
    };
    match elapsed.as_secs() {
        0..60 => "Just now".into(),
        s @ 60..3600 => format!("{}m ago", s / 60),
        s @ 3600..86400 => format!("{}h ago", s / 3600),
        s => format!("{}d ago", s / 86400),
    }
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
        Ok(Self::new(dir, Self::scan(dir)?))
    }

    fn scan(dir: &Path) -> crate::Result<Vec<Entry>> {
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
        Ok(files)
    }

    fn new(dir: &Path, entries: Vec<Entry>) -> Self {
        let mut files = Self {
            dir: dir.to_owned(),
            entries,
            order: Vec::new(),
            filter: Filter::All,
            sort: Sort::Newest,
            selected: 0,
            notice: None,
            previous: None,
        };
        files.reorder(None);
        files
    }

    // A rolling checkpoint can move between pages or disappear entirely.
    // Never carry a row number or the first half of a double click across scans.
    fn refresh(&mut self) {
        self.cancel_press();
        let old = self.order.get(self.selected).map(|&i| &self.entries[i]);
        let entries = match Self::scan(&self.dir) {
            Ok(entries) => entries,
            Err(_) => {
                self.entries.clear();
                self.order.clear();
                self.selected = 0;
                self.notice = Some(SCAN_FAILED);
                return;
            }
        };
        let keep = old.and_then(|entry| entries.iter().position(|new| new.path == entry.path));
        self.notice = match (old, keep) {
            (Some(_), None) => Some(UNAVAILABLE),
            (Some(entry), Some(i)) if *entry != entries[i] => Some(CHANGED),
            _ => None,
        };
        self.entries = entries;
        self.reorder(keep);
    }

    fn reorder(&mut self, keep: Option<usize>) {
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
            F5 => return Some(Input::Refresh),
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

    fn controls(&self, c: &Canvas) -> [Control; 5] {
        let [x, y] = origin(c);
        let rect = |dx| [x + dx, y + 494., 128., 42.];
        [
            (rect(24.), "Previous", self.key(KeyCode::PageUp)),
            (rect(160.), "Next", self.key(KeyCode::PageDown)),
            (rect(296.), "F5 Refresh", Some(Input::Refresh)),
            (rect(432.), "Cancel", Some(Input::Back)),
            (rect(568.), "Open", self.key(KeyCode::Enter)),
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

    fn row_at(&self, c: &Canvas, logical: [f32; 2]) -> Option<usize> {
        self.visible().find(|&i| inside(row(c, i), logical))
    }

    pub(super) fn click(&self, c: &Canvas, logical: [f32; 2]) -> Option<Input> {
        if let Some((_, _, input)) = self
            .tabs(c)
            .into_iter()
            .find(|(rect, _, _)| inside(*rect, logical))
        {
            return Some(input);
        }
        if let Some(i) = self.row_at(c, logical) {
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

    pub(super) fn apply(&mut self, input: Input) -> Option<(PathBuf, fs::File)> {
        self.notice = None;
        match input {
            Input::Select(i) if i < self.order.len() => self.selected = i,
            Input::Filter(filter) => {
                self.filter = filter;
                self.reorder(self.order.get(self.selected).copied());
            }
            Input::Sort => {
                self.sort = self.sort.next();
                self.reorder(self.order.get(self.selected).copied());
            }
            Input::Refresh => self.refresh(),
            Input::Open => {
                let entry = &self.entries[*self.order.get(self.selected)?];
                if fs::symlink_metadata(&self.dir).is_ok_and(|m| m.is_dir())
                    && let Ok(m) = fs::symlink_metadata(&entry.path)
                    && m.is_file()
                {
                    // Compare the actual handle used by the decoder. A
                    // rotating checkpoint may be renamed over this path.
                    match fs::File::open(&entry.path) {
                        Ok(file) => {
                            if let Ok(meta) = file.metadata()
                                && meta.is_file()
                                && meta.len() == entry.bytes
                                && meta.modified().ok() == entry.modified
                            {
                                return Some((entry.path.clone(), file));
                            }
                        }
                        Err(e) if e.kind() != std::io::ErrorKind::NotFound => {
                            self.notice =
                                Some("Cannot open this file. Check its permissions and try again.");
                            return None;
                        }
                        Err(_) => {}
                    }
                }
                self.refresh();
                self.notice.get_or_insert(CHANGED);
            }
            _ => {}
        }
        None
    }

    fn preview_name(&self, c: &Canvas) -> Option<String> {
        // Previous and Next also return Select, but their target files
        // are on another page. Only a visible row can override selection.
        let index = c
            .menu_cursor
            .and_then(|p| self.row_at(c, p))
            .unwrap_or(self.selected);
        let entry = &self.entries[*self.order.get(index)?];
        let name = entry.path.file_name()?.to_string_lossy();
        (name.chars().count() > 40).then(|| compact(&name, 72))
    }

    pub(super) fn draw(&self, c: &mut Canvas, error: Option<&str>) {
        let [x, y] = origin(c);
        frame(c, 0, 0, [x, y, 720., 560.]);
        let line = |dy| [x + 24., y + dy, 672., 34.];
        label(c, [x + 24., y + 14., 174., 34.], "Current folder", MUTED);
        heading(
            c,
            [x + 202., y + 14., 316., 34.],
            "Saved games and replays",
            GOLD,
        );
        #[expect(
            clippy::disallowed_methods,
            reason = "File age labels share one wall clock reading per redraw"
        )]
        let now = SystemTime::now();
        let count = match self.order.len() {
            1 => "1 file".to_owned(),
            n => format!("{n} files"),
        };
        label(c, [x + 522., y + 14., 174., 34.], &count, PAPER);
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
            label(
                c,
                [left + 546., top + 2., 116., 18.],
                &age(now, entry.modified),
                color,
            );
            label(
                c,
                [left + 546., top + 20., 116., 18.],
                &size(entry.bytes),
                MUTED,
            );
        }
        if let Some(message) = error.or(self.notice) {
            label(c, line(448.), &compact(message, 72), 0xffab83);
        } else {
            let pages = self.order.len().div_ceil(ROWS);
            let status = if pages == 0 {
                "No matches".to_owned()
            } else {
                format!("Page {} of {pages}", self.selected / ROWS + 1)
            };
            let hint = format!("{status}    /    Tab  Filter    S  Sort");
            if let Some(name) = self.preview_name(c) {
                label(c, [x + 24., y + 440., 672., 24.], &name, GOLD);
                label(c, [x + 24., y + 464., 672., 24.], &hint, PAPER);
            } else {
                label(c, line(448.), &hint, PAPER);
            }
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
            empty.click(&c, center(empty.controls(&c)[3].0)),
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
            files
                .apply(files.key(Enter).expect("open"))
                .map(|(path, _)| path),
            Some(dir.join("b.REC"))
        );
        let select = files.click(&c, center(row(&c, 1))).expect("row");
        assert!(files.apply(select).is_none());
        assert!(files.apply(Input::Filter(Filter::Recovery)).is_none());
        assert_eq!(files.visible(), 0..1);
        assert_eq!(files.entries[files.order[0]].bytes, 1536);
        assert!(files.apply(Input::Filter(Filter::All)).is_none());
        assert_eq!(files.selected, 1);
        assert!(files.apply(Input::Sort).is_none());
        assert_eq!(files.selected, 2);
        let launch = files
            .click(&c, center(files.controls(&c)[4].0))
            .expect("open button");
        assert_eq!(
            files.apply(launch).map(|(path, _)| path),
            Some(dir.join("z.resume"))
        );
        fs::remove_file(dir.join("z.resume"))?;
        #[cfg(unix)]
        std::os::unix::fs::symlink(dir.join("old.save"), dir.join("z.resume"))?;
        assert!(files.apply(launch).is_none());
        assert_eq!(files.notice, Some(UNAVAILABLE));
        assert_eq!(files.entries.len(), 2);
        fs::remove_dir_all(dir)?;
        Ok(())
    }

    #[test]
    fn changed_checkpoint_refreshes_the_same_path_before_opening() -> crate::Result<()> {
        let dir = std::env::temp_dir().join(format!("moon-picker-change-{}", std::process::id()));
        fs::create_dir(&dir)?;
        let path = dir.join("rolling.resume");
        let write = |name: &Path, bytes, seconds| -> crate::Result<()> {
            let file = fs::File::create(name)?;
            file.set_len(bytes)?;
            file.set_modified(UNIX_EPOCH + Duration::from_secs(seconds))?;
            Ok(())
        };
        write(&path, 20, 1_700_000_000)?;
        write(&dir.join("other.resume"), 30, 1_700_000_100)?;
        write(&dir.join("hidden.rec"), 60, 1_700_000_300)?;
        let mut files = Files::open(&dir)?;
        files.apply(Input::Filter(Filter::Recovery));
        files.apply(Input::Select(1));
        let c = Canvas::new(1200, 740);
        let point = center(row(&c, 1));
        let now = crate::display::presentation_time();
        assert_eq!(files.press(&c, point, now), Some(Input::Select(1)));
        // A same-size replacement between clicks now sorts ahead of the other save.
        write(&path, 20, 1_700_000_200)?;
        let double = files.press(&c, point, now).expect("double click");
        assert_eq!(double, Input::Open);
        assert!(files.apply(double).is_none());
        assert_eq!(files.notice, Some(CHANGED));
        assert_eq!(files.order.len(), 2);
        assert_eq!(files.selected, 0);
        assert_eq!(
            files.apply(Input::Open).map(|(path, _)| path),
            Some(path.clone())
        );

        // Coarse filesystem timestamps can also leave only the length changed.
        write(&path, 40, 1_700_000_200)?;
        assert!(files.apply(Input::Open).is_none());
        assert_eq!(files.notice, Some(CHANGED));
        assert_eq!(files.entries[files.order[files.selected]].bytes, 40);
        assert_eq!(files.apply(Input::Open).map(|(path, _)| path), Some(path));
        fs::remove_dir_all(dir)?;
        Ok(())
    }

    #[test]
    fn refresh_preserves_sort_filter_and_selection_but_clears_clicks() -> crate::Result<()> {
        let dir = std::env::temp_dir().join(format!("moon-picker-refresh-{}", std::process::id()));
        fs::create_dir(&dir)?;
        let c = Canvas::new(1200, 740);
        let mut files = Files::open(&dir)?;
        let refresh = files.click(&c, center(files.controls(&c)[2].0));
        assert_eq!(refresh, Some(Input::Refresh));
        assert_eq!(files.key(F5), refresh);
        files.apply(Input::Sort);
        files.apply(Input::Filter(Filter::Saves));
        let path = dir.join("second.save");
        fs::write(&path, b"metadata only")?;
        fs::write(dir.join("other.rec"), [])?;
        files.apply(Input::Refresh);
        assert_eq!(files.order.len(), 1);
        let point = center(row(&c, 0));
        let now = crate::display::presentation_time();
        assert_eq!(files.press(&c, point, now), Some(Input::Select(0)));
        files.apply(Input::Refresh);
        assert_eq!(files.press(&c, point, now), Some(Input::Select(0)));
        fs::write(dir.join("first.save"), [])?;
        files.apply(Input::Refresh);
        assert!(matches!(files.sort, Sort::Name));
        assert_eq!(files.order.len(), 2);
        assert_eq!(files.selected, 1);
        assert_eq!(files.apply(Input::Open).map(|(path, _)| path), Some(path));
        fs::remove_dir_all(dir)?;
        files.apply(Input::Refresh);
        assert_eq!(files.notice, Some(SCAN_FAILED));
        assert_eq!(files.key(Enter), None);
        assert_eq!(files.key(F5), refresh);
        Ok(())
    }

    #[test]
    fn each_row_uses_the_same_clock_and_handles_missing_or_future_times() {
        let now = UNIX_EPOCH + Duration::from_secs(90_000);
        assert_eq!(age(now, None), "Unknown age");
        assert_eq!(age(now, Some(now + Duration::from_secs(1))), "Future date");
        for (seconds, label) in [
            (59, "Just now"),
            (60, "1m ago"),
            (3599, "59m ago"),
            (3600, "1h ago"),
            (86399, "23h ago"),
            (86400, "1d ago"),
        ] {
            assert_eq!(age(now, Some(now - Duration::from_secs(seconds))), label);
        }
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
            Path::new("."),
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
            assert!(files.apply(sort).is_none());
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
            assert!(files.apply(action).is_none());
            assert_eq!(files.order, expected);
            assert_eq!(files.selected, 0);
            assert_eq!(
                files.key(Enter),
                (!expected.is_empty()).then_some(Input::Open)
            );
            if expected.is_empty() {
                assert!(files.apply(Input::Open).is_none());
                assert_eq!(files.click(&c, center(row(&c, 0))), None);
                assert_eq!(files.key(PageDown), None);
            }
            files.draw(&mut c, None);
            assert!(files.notice.is_none());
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
            Path::new("."),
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
    fn hovering_a_long_name_keeps_the_open_target_and_exposes_the_suffix() {
        let first = "A long checkpoint name with the same prefix--p1-t1500-1.save";
        let second = "A long checkpoint name with the same prefix--p1-t1500-2.save";
        let files = Files::new(
            Path::new("."),
            [first, second]
                .into_iter()
                .map(|path| Entry {
                    path: path.into(),
                    modified: None,
                    kind: Filter::Saves,
                    bytes: 72,
                })
                .collect(),
        );
        for (w, h) in [(600, 370), (1280, 800), (2400, 1480)] {
            let mut c = Canvas::new(w, h);
            assert_eq!(files.preview_name(&c).as_deref(), Some(first));
            c.menu_cursor = Some(center(row(&c, 1)));
            assert_eq!(files.preview_name(&c).as_deref(), Some(second));
            files.draw(&mut c, None);
            assert!(
                c.vertices
                    .iter()
                    .all(|v| v.pos.iter().all(|p| p.abs() <= 1.))
            );
            c.menu_cursor = Some(center(files.controls(&c)[4].0));
            assert_eq!(files.preview_name(&c).as_deref(), Some(first));
            assert_eq!(files.selected, 0);
        }
    }

    #[test]
    fn last_page_only_selects_visible_rows() {
        let mut files = Files::new(
            Path::new("."),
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
        let long = "The first recording on the last page has a long name.rec";
        files.entries[files.order[ROWS]].path = long.into();
        c.menu_cursor = Some(center(files.controls(&c)[1].0));
        assert!(files.preview_name(&c).is_none());
        let next = files
            .click(&c, center(files.controls(&c)[1].0))
            .expect("next page");
        assert_eq!(files.key(PageDown), Some(next));
        assert!(files.apply(next).is_none());
        assert_eq!(files.visible(), ROWS..ROWS + 2);
        c.menu_cursor = Some(center(files.controls(&c)[0].0));
        assert_eq!(files.preview_name(&c).as_deref(), Some(long));
        files.draw(&mut c, Some("Could not load this recording"));
        assert_eq!(files.key(PageDown), None);
        assert_eq!(
            files.click(&c, center(row(&c, 1))),
            Some(Input::Select(ROWS + 1))
        );
        assert_eq!(files.click(&c, center(row(&c, 2))), None);
        assert_eq!(files.key(PageUp), Some(Input::Select(0)));
        assert!(files.apply(files.scroll(100).unwrap()).is_none());
        assert_eq!(files.selected, ROWS + 1);
        assert!(files.apply(files.scroll(-100).unwrap()).is_none());
        assert_eq!(files.selected, 0);
        files.apply(Input::Filter(Filter::Saves));
        assert_eq!(files.scroll(1), None);
    }
}
