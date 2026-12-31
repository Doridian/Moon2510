//! Local skirmish catalog. Walking the list leaves the preview intact
//! until the player explicitly picks one of the archive entries.
use super::{
    ACTIVE, CYAN, Canvas, GOLD, INK, KeyCode, MUTED, PANEL, PAPER, Result, Setup, catalog::Choice,
    terrain_id,
};
use crate::display::interface;
mod details;

pub(super) const OPEN: [f32; 4] = [53., 119., 174., 48.];
pub(super) const ROWS: usize = 10;
const BACK: [f32; 4] = [40., 637., 204., 64.];
const PREV: [f32; 4] = [268., 637., 236., 64.];
const NEXT: [f32; 4] = [515., 637., 236., 64.];
const ACCEPT: [f32; 4] = [776., 637., 384., 64.];

#[derive(Clone, Copy, Debug, PartialEq)]
pub(in crate::display::browser) enum Input {
    Open,
    Step(bool),
    Scroll(isize),
    Page(bool),
    End(bool),
    Select(usize),
    Accept,
    Cancel,
}

pub(super) fn row(n: usize) -> [f32; 4] {
    [40., 112. + 47. * n as f32, 1120., 43.]
}

pub(super) fn key(key: KeyCode) -> Option<Input> {
    use KeyCode::*;
    Some(match key {
        ArrowUp => Input::Step(false),
        ArrowDown | Tab => Input::Step(true),
        ArrowLeft | PageUp => Input::Page(false),
        ArrowRight | PageDown => Input::Page(true),
        Home => Input::End(false),
        End => Input::End(true),
        Enter | NumpadEnter | Space => Input::Accept,
        Escape | KeyM => Input::Cancel,
        _ => return None,
    })
}

pub(super) struct List<T = Choice> {
    pub(super) entries: Vec<T>,
    pub(super) cursor: usize,
}

// Keep the archive and just the focused terrain while this modal is
// open. The product catalogue shares List but has its own full-width rows.
pub(super) struct MapPicker {
    list: List<Choice>,
    archive: Option<crate::Archive>,
    details: Option<details::Details>,
}

impl MapPicker {
    pub(super) fn highlight(&mut self, index: usize, catalog: &super::Catalog) -> bool {
        if index == self.list.cursor || self.list.navigate(Input::Select(index)).is_none() {
            return false;
        }
        self.refresh(catalog);
        true
    }

    fn refresh(&mut self, catalog: &super::Catalog) {
        let index = self.list.entries[self.list.cursor].index;
        self.details = self
            .archive
            .as_ref()
            .and_then(|archive| details::Details::read(archive, catalog.member(index)?));
    }

    pub(super) fn click(&self, at: [f32; 2]) -> Option<Input> {
        let input = self.list.click(at)?;
        if matches!(input, Input::Select(_)) && at[0] >= LIST_RIGHT {
            return None;
        }
        Some(input)
    }
}

const LIST_RIGHT: f32 = 730.;

impl Setup {
    pub(super) fn edit_maps(&mut self, input: Input) -> Result<()> {
        if input == Input::Open {
            let entries = self.catalog.choices(self.opts.players.unwrap_or(2));
            if let Some(cursor) = entries.iter().position(|e| e.selected) {
                let mut picker = MapPicker {
                    list: List { entries, cursor },
                    archive: self.catalog.preview_archive(),
                    details: None,
                };
                picker.refresh(&self.catalog);
                self.maps = Some(picker);
            }
            return Ok(());
        }
        if input == Input::Cancel {
            self.maps = None;
        } else if let Some(picker) = &mut self.maps {
            let before = picker.list.cursor;
            let Some(index) = picker.list.navigate(input) else {
                if picker.list.cursor != before {
                    picker.refresh(&self.catalog);
                }
                return Ok(());
            };
            let choice = picker.list.entries[index].index;
            let game = self
                .catalog
                .choose(&mut self.opts, choice)
                .inspect_err(|_| {
                    // A failed row click leaves the picker on that row.
                    // Never keep showing the previously highlighted terrain.
                    picker.refresh(&self.catalog);
                })?;
            self.terrain = terrain_id(game.world().land());
            self.replace_preview(game);
            self.focus = 0;
            self.maps = None;
        }
        Ok(())
    }
}

impl<T> List<T> {
    // Row clicks carry an absolute index. Ignore a stale click if its page
    // has changed. Keep the cursor on a chosen entry if applying it fails.
    pub(super) fn navigate(&mut self, input: Input) -> Option<usize> {
        let count = self.entries.len();
        match input {
            Input::Open | Input::Cancel => {}
            Input::Scroll(rows) => {
                self.cursor = self
                    .cursor
                    .saturating_add_signed(rows)
                    .min(count.saturating_sub(1))
            }
            Input::Step(next) => {
                self.cursor = (self.cursor + if next { 1 } else { count - 1 }) % count
            }
            Input::End(last) => self.cursor = if last { count - 1 } else { 0 },
            Input::Page(next) => {
                if next && self.start() + ROWS < count {
                    self.cursor = (self.cursor + ROWS).min(count - 1);
                } else if !next && self.start() > 0 {
                    self.cursor -= ROWS;
                }
            }
            Input::Select(n) => {
                if !self.page().any(|(i, _)| i == n) {
                    return None;
                }
                self.cursor = n;
                return Some(n);
            }
            Input::Accept => return (self.cursor < count).then_some(self.cursor),
        }
        None
    }

    fn start(&self) -> usize {
        self.cursor / ROWS * ROWS
    }

    pub(super) fn page(&self) -> impl Iterator<Item = (usize, &T)> {
        self.entries
            .iter()
            .enumerate()
            .skip(self.start())
            .take(ROWS)
    }

    fn buttons(&self) -> [([f32; 4], Input, bool); 4] {
        [
            (BACK, Input::Cancel, true),
            (PREV, Input::Page(false), self.start() > 0),
            (
                NEXT,
                Input::Page(true),
                self.start() + ROWS < self.entries.len(),
            ),
            (ACCEPT, Input::Accept, true),
        ]
    }

    pub(super) fn click(&self, [x, y]: [f32; 2]) -> Option<Input> {
        let hit = |[l, t, w, h]: [f32; 4]| (l..l + w).contains(&x) && (t..t + h).contains(&y);
        self.page()
            .find_map(|(n, _)| hit(row(n % ROWS)).then_some(Input::Select(n)))
            .or_else(|| {
                self.buttons()
                    .into_iter()
                    .find_map(|(area, action, active)| (active && hit(area)).then_some(action))
            })
    }

    pub(super) fn footer(
        &self,
        c: &mut Canvas,
        [x, y]: [f32; 2],
        accept: &str,
        hint: &str,
        error: Option<&str>,
    ) {
        let message = error.unwrap_or(hint).chars().take(80).collect::<String>();
        let skinned = c.interface.is_some();
        if skinned {
            let strip = [x + 40., y + 588., 1120., 38.];
            interface::frame(c, 23, 0, strip);
            interface::label(
                c,
                strip,
                &message,
                if error.is_some() { GOLD } else { PAPER },
            );
        } else {
            c.text(
                x + 40.,
                y + 597.,
                &message,
                1.5,
                if error.is_some() { GOLD } else { CYAN },
            );
        }
        let labels = ["ESC  BACK", "PGUP  PREV", "PGDN  NEXT", accept];
        for (([l, t, w, h], input, active), label) in self.buttons().into_iter().zip(labels) {
            let accept = input == Input::Accept;
            if skinned {
                let rect = [x + l, y + t, w, h];
                if accept {
                    interface::frame(c, 3, 8, rect);
                    interface::label(c, rect, label, GOLD);
                } else if active {
                    interface::button(c, rect, [f32::NAN; 2], label, false);
                } else {
                    interface::frame(c, 35, 0, rect);
                    interface::label(c, rect, label, MUTED);
                }
                continue;
            }
            c.rect(
                x + l,
                y + t,
                w,
                h,
                if accept {
                    GOLD
                } else if active {
                    ACTIVE
                } else {
                    PANEL
                },
            );
            c.text(
                x + l + (w - 9. * 1.7 * label.len() as f32) * 0.5,
                y + t + 25.,
                label,
                1.7,
                if accept {
                    INK
                } else if active {
                    PAPER
                } else {
                    MUTED
                },
            );
        }
    }
}

impl MapPicker {
    pub(super) fn draw(
        &self,
        c: &mut Canvas,
        [x, y]: [f32; 2],
        players: u8,
        builders: bool,
        error: Option<&str>,
    ) {
        let skinned = c.interface.is_some();
        let list = &self.list;
        let total = list.entries.len();
        let info = format!(
            "{players} PLAYERS    {total} MAPS    PAGE {}/{}",
            list.cursor / ROWS + 1,
            total.div_ceil(ROWS)
        );
        if skinned {
            interface::frame(c, 35, 0, [x + 40., y + 16., 1120., 52.]);
            interface::heading(c, [x + 60., y + 16., 510., 52.], "SKIRMISH MAPS", GOLD);
            interface::label(c, [x + 590., y + 16., 550., 52.], &info, PAPER);
            interface::frame(c, 23, 0, [x + 40., y + 72., LIST_RIGHT - 40., 36.]);
        } else {
            c.text(x + 40., y + 30., "SKIRMISH MAPS", 3.4, PAPER);
            c.text(
                x + 1160. - info.len() as f32 * 9. * 1.7,
                y + 38.,
                &info,
                1.7,
                CYAN,
            );
        }
        let columns = |top: f32, height: f32| {
            [(53., 60.), (119., 394.), (519., 111.), (636., 82.)]
                .map(|(left, width)| [x + left, y + top, width, height])
        };
        let capacity = if builders { "UP TO" } else { "SLOTS" };
        let headings = ["NO.", "MAP", "SETUP", capacity];
        if skinned {
            for (rect, title) in columns(72., 36.).into_iter().zip(headings) {
                interface::label(c, rect, title, GOLD);
            }
        } else {
            for (left, title) in [60., 119., 540., 642.].into_iter().zip(headings) {
                c.text(x + left, y + 84., title, 1.45, MUTED);
            }
        }
        for (i, entry) in list.page() {
            let [left, top, _, height] = row(i % ROWS);
            let width = LIST_RIGHT - left;
            let focused = i == list.cursor;
            let ink = if focused { GOLD } else { PAPER };
            let number = format!("{:03}", i + 1);
            let number_color = if focused { GOLD } else { MUTED };
            // Keep both ends when a very long archive path must be shortened.
            let name = &entry.label;
            let label = if name.len() > 42 {
                format!("{}...{}", &name[..19], &name[name.len() - 20..])
            } else {
                name.clone()
            };
            if skinned {
                interface::frame(
                    c,
                    3,
                    if focused { 4 } else { 0 },
                    [x + left, y + top, width, height],
                );
                if focused {
                    c.rect(x + left + 5., y + top + 6., 4., height - 12., GOLD);
                }
                let [index, map, status, slots] = columns(top + 7., height - 14.);
                interface::label(c, index, &number, number_color);
                interface::label(c, map, &label, ink);
                if entry.selected {
                    interface::frame(c, 35, 0, status);
                    interface::label(c, status, "CURRENT", GOLD);
                }
                interface::label(c, slots, &entry.capacity.to_string(), ink);
                continue;
            }
            c.rect(
                x + left,
                y + top,
                width,
                height,
                if focused { ACTIVE } else { PANEL },
            );
            if focused {
                c.rect(x + left, y + top, 5., height, GOLD);
            }
            let mid = y + top + 15.;
            c.text(x + 60., mid, &number, 1.65, number_color);
            let scale = (394. / (9. * label.len().max(1) as f32)).min(1.85);
            c.text(x + 119., mid, &label, scale, ink);
            if entry.selected {
                c.text(x + 532., mid + 1., "CURRENT", 1.35, CYAN);
            }
            c.text(x + 662., mid, &format!("{:2}", entry.capacity), 1.65, ink);
        }
        details::draw(
            c,
            [x + 744., y + 72.],
            &list.entries[list.cursor],
            self.details.as_ref(),
            builders,
        );
        list.footer(
            c,
            [x, y],
            "ENTER  USE MAP",
            if builders {
                "UP/DOWN SELECT   ENTER CHECKS FOR ENOUGH CONNECTED BUILDING SITES NEAR ORE"
            } else {
                "UP/DOWN OR HOVER TO PREVIEW   HOME/END FIRST/LAST   CLICK OR ENTER TO USE MAP"
            },
            error,
        );
    }
}

#[cfg(test)]
mod tests {
    use super::super::{Action, Catalog, Picker};
    use super::*;
    use crate::host_settings::Entry;

    fn menu() -> Result<Setup> {
        let mut setup = Setup::new(crate::options::parse(
            "skirmish".into(),
            ["--arena", "--players", "4", "--teams", "1,1,2,2", "--fog"]
                .into_iter()
                .map(String::from),
        )?)?;
        assert!(setup.key(KeyCode::KeyM).is_none());
        let entries = (0..24)
            .map(|i| Entry {
                name: format!("maps/Field {i}.mis"),
                capacity: if i == 0 { 2 } else { 4 },
                terrain: 0,
            })
            .collect();
        setup.catalog = Catalog::with_maps(entries, 11);
        Ok(setup)
    }

    fn press(setup: &mut Setup, k: KeyCode) {
        let action = setup.key(k).unwrap();
        assert!(setup.apply(action).is_none());
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_setup_controls_preserve_preview_and_fit_the_dialog() -> Result<()> {
        let data = crate::archive(std::env::var("MOON_WD")?)?;
        let mut setup = menu()?;
        let before = setup.preview_save();
        for scheme in ["EDsolid", "UCSsolid", "LC"] {
            let mut c = Canvas::new(1200, 740);
            c.interface = Some(interface::Interface::load(&data, scheme)?.into());
            // Draw each page without the backdrop, so its texture vertices
            // have to come from the controls themselves.
            let check = |c: &mut Canvas| {
                assert!(c.vertices.iter().any(|v| v.uv[1] >= 2.));
                assert!(
                    c.vertices
                        .iter()
                        .all(|v| v.pos.iter().all(|p| p.abs() <= 1.001))
                );
                c.vertices.clear();
            };
            press(&mut setup, KeyCode::KeyM);
            let list = setup.maps.as_ref().unwrap();
            list.draw(&mut c, [0., 0.], 4, false, Some("Preview unavailable"));
            check(&mut c);
            press(&mut setup, KeyCode::Escape);
            press(&mut setup, KeyCode::KeyT);
            let draft = setup.draft.as_ref().unwrap();
            draft.draw(&mut c, [0., 0.], None);
            check(&mut c);
            super::super::preview::draw(
                &mut c,
                &setup.game,
                [730., 86.],
                Some((&draft.ids, draft.slot)),
            );
            check(&mut c);
            press(&mut setup, KeyCode::Escape);
            assert_eq!(setup.preview_save(), before);
        }
        Ok(())
    }

    #[test]
    fn generic_picker_confirms_indices_only_on_the_visible_page() {
        let mut list = List::<usize> {
            entries: (100..100 + ROWS + 2).collect(),
            cursor: ROWS - 1,
        };
        let [x, y, ..] = row(0);
        assert_eq!(list.click([1120., y + 20.]), Some(Input::Select(0)));
        let stale = list.click([x, y]).unwrap();
        assert_eq!(list.navigate(Input::Page(true)), None);
        assert_eq!(list.cursor, ROWS + 1);
        assert!(
            list.page()
                .map(|(i, &v)| (i, v))
                .eq([(ROWS, 100 + ROWS), (ROWS + 1, 101 + ROWS)])
        );
        assert_eq!(list.navigate(stale), None);
        assert_eq!(list.navigate(Input::Select(ROWS + 2)), None);
        assert_eq!(list.navigate(Input::Accept), Some(ROWS + 1));
        let current = list.click([x, y]).unwrap();
        assert_eq!(list.navigate(current), Some(ROWS));
        assert_eq!(list.cursor, ROWS);
        assert_eq!(list.navigate(Input::Cancel), None);
        assert_eq!(list.navigate(Input::Accept), Some(ROWS));
    }

    #[test]
    fn moving_focus_loads_the_exact_entry_and_cancel_preserves_setup() -> Result<()> {
        use super::super::map_archives;
        let mut setup = menu()?;
        let before = setup.preview_save();
        let teams = setup.opts.teams.clone();
        let data = crate::Archive::parse(map_archives::archive(false))?;
        let terrain = terrain_id(&data.mission("ADecoy")?.1);
        // Same visible stem; the second member does not exist under
        // this path. The third member shares the first one's terrain.
        let entries = ["ADecoy.mis", "missing/ADecoy.mis", "ZLocal.mis"].map(|name| Entry {
            name: name.into(),
            capacity: 4,
            terrain,
        });
        setup.catalog = Catalog::with_maps(entries.into(), 0);
        press(&mut setup, KeyCode::KeyM);
        let picker = setup.maps.as_mut().unwrap();
        assert!(picker.details.is_none());
        picker.archive = Some(data);
        picker.refresh(&setup.catalog);
        assert!(picker.details.is_some());
        let c = Canvas::new(1800, 1110);
        let hover = |setup: &mut Setup, x: f32, y: f32| {
            setup.hover(&c, [x * c.scale, y * c.scale]);
        };
        hover(&mut setup, 100., 174.);
        assert!(setup.maps.as_ref().unwrap().details.is_none());
        press(&mut setup, KeyCode::ArrowDown);
        assert!(setup.maps.as_ref().unwrap().details.is_some());
        hover(&mut setup, 900., 174.);
        assert_eq!(setup.maps.as_ref().unwrap().list.cursor, 2);
        assert_eq!(
            setup.maps.as_ref().unwrap().click([100., 222.]),
            Some(Input::Select(2))
        );
        assert_eq!(setup.preview_save(), before);
        press(&mut setup, KeyCode::Escape);
        assert!(setup.maps.is_none());
        assert_eq!(setup.opts.teams, teams);
        assert_eq!(setup.preview_save(), before);
        Ok(())
    }

    #[test]
    fn list_navigation_is_modal_and_leaves_the_current_setup_intact() -> Result<()> {
        use KeyCode::*;
        let mut setup = menu()?;
        let before = setup.preview_save();
        press(&mut setup, KeyM);
        assert_eq!(setup.maps.as_ref().unwrap().list.entries.len(), 23);
        for k in [KeyN, KeyT, KeyD, KeyF] {
            assert_eq!(setup.key(k), None);
        }
        for (k, at) in [
            (PageUp, 0),
            (ArrowUp, 22),
            (ArrowDown, 0),
            (ArrowRight, 10),
            (PageDown, 20),
            (End, 22),
            (Home, 0),
        ] {
            press(&mut setup, k);
            let list = &setup.maps.as_ref().unwrap().list;
            assert_eq!(list.cursor, at);
            assert_eq!(list.entries[at].index, at + 1);
            assert_eq!(setup.preview_save(), before);
        }
        // This test catalog is deliberately detached from an archive.
        // A failed preview must not route Enter to local/network launch.
        press(&mut setup, Enter);
        assert!(setup.error.is_some());
        assert!(setup.maps.is_some());
        press(&mut setup, Escape);
        assert!(setup.maps.is_none() && setup.error.is_none());
        assert_eq!(setup.preview_save(), before);
        assert_eq!(setup.key(Escape), Some(Action::Quit));
        Ok(())
    }

    #[test]
    fn mouse_targets_only_the_visible_page_and_its_controls() -> Result<()> {
        for (width, height) in [(900, 600), (2560, 1440)] {
            let mut c = Canvas::new(width, height);
            let mut setup = menu()?;
            let click = |menu: &Setup, [x, y, w, h]: [f32; 4]| {
                let u = (c.w - 1200.) * 0.5 + x + w * 0.5;
                let v = (c.h - 740.) * 0.5 + y + h * 0.5;
                menu.click(&c, [u * c.scale, v * c.scale])
            };
            let open = click(&setup, OPEN).unwrap();
            assert_eq!(Some(open), setup.key(KeyCode::KeyM));
            setup.apply(open);
            assert_eq!(click(&setup, [744., 112., 416., 43.]), None);
            assert_eq!(click(&setup, [LIST_RIGHT, 112., 14., 43.]), None);
            assert_eq!(click(&setup, row(2)), Some(Action::Maps(Input::Select(12))));
            let page = click(&setup, NEXT).unwrap();
            setup.apply(page);
            assert_eq!(click(&setup, NEXT), None);
            assert_eq!(click(&setup, row(3)), None);
            assert_eq!(click(&setup, row(2)), Some(Action::Maps(Input::Select(22))));
            assert_eq!(click(&setup, PREV), setup.key(KeyCode::PageUp));
            assert_eq!(click(&setup, ACCEPT), setup.key(KeyCode::Enter));
            let cancel = click(&setup, BACK).unwrap();
            assert_eq!(Some(cancel), setup.key(KeyCode::Escape));
            setup.draw(&mut c);
            assert!(
                c.vertices
                    .iter()
                    .all(|v| v.pos.iter().all(|n| n.abs() <= 1.001))
            );
            setup.apply(cancel);
            assert!(setup.maps.is_none());
        }
        Ok(())
    }
}
