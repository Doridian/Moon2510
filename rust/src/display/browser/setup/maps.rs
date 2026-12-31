//! Local skirmish catalog. Walking the list leaves the preview intact
//! until the player explicitly picks one of the archive entries.
use super::{
    ACTIVE, CYAN, Canvas, GOLD, INK, KeyCode, MUTED, PANEL, PAPER, Result, Setup, catalog::Choice,
    terrain_id,
};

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

impl Setup {
    pub(super) fn edit_maps(&mut self, input: Input) -> Result<()> {
        if input == Input::Open {
            let entries = self.catalog.choices(self.opts.players.unwrap_or(2));
            if let Some(cursor) = entries.iter().position(|e| e.selected) {
                self.maps = Some(List { entries, cursor });
            }
            return Ok(());
        }
        if input == Input::Cancel {
            self.maps = None;
        } else if let Some(list) = &mut self.maps
            && let Some(index) = list.navigate(input)
        {
            let game = self
                .catalog
                .choose(&mut self.opts, list.entries[index].index)?;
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
        let message = error.unwrap_or(hint);
        c.text(
            x + 40.,
            y + 597.,
            &message.chars().take(80).collect::<String>(),
            1.5,
            if error.is_some() { GOLD } else { CYAN },
        );
        let labels = ["ESC  BACK", "PGUP  PREV", "PGDN  NEXT", accept];
        for (([l, t, w, h], input, active), label) in self.buttons().into_iter().zip(labels) {
            let accept = input == Input::Accept;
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

impl List<Choice> {
    pub(super) fn draw(
        &self,
        c: &mut Canvas,
        [x, y]: [f32; 2],
        players: u8,
        builders: bool,
        error: Option<&str>,
    ) {
        c.text(x + 40., y + 30., "SKIRMISH MAPS", 3.4, PAPER);
        let total = self.entries.len();
        let info = format!(
            "{players} PLAYERS    {total} MAPS    PAGE {}/{}",
            self.cursor / ROWS + 1,
            total.div_ceil(ROWS)
        );
        c.text(
            x + 1160. - info.len() as f32 * 9. * 1.7,
            y + 38.,
            &info,
            1.7,
            CYAN,
        );
        for (left, label) in [
            (60., "NO."),
            (162., "MAP"),
            (945., "SETUP"),
            (1055., if builders { "UP TO" } else { "SLOTS" }),
        ] {
            c.text(x + left, y + 84., label, 1.45, MUTED);
        }
        for (i, entry) in self.page() {
            let [left, top, width, height] = row(i % ROWS);
            let focused = i == self.cursor;
            let ink = if focused { GOLD } else { PAPER };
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
            c.text(
                x + 60.,
                mid,
                &format!("{:03}", i + 1),
                1.65,
                if focused { GOLD } else { MUTED },
            );
            // Keep both ends when a very long archive path must be shortened.
            let name = &entry.label;
            let label = if name.len() > 70 {
                format!("{}...{}", &name[..32], &name[name.len() - 35..])
            } else {
                name.clone()
            };
            let scale = (740. / (9. * label.len().max(1) as f32)).min(1.85);
            c.text(x + 162., mid, &label, scale, ink);
            if entry.selected {
                c.text(x + 922., mid + 1., "CURRENT", 1.35, CYAN);
            }
            c.text(x + 1069., mid, &format!("{:2}", entry.capacity), 1.65, ink);
        }
        self.footer(
            c,
            [x, y],
            "ENTER  USE MAP",
            if builders {
                "UP/DOWN SELECT   ENTER CHECKS FOR ENOUGH CONNECTED BUILDING SITES NEAR ORE"
            } else {
                "UP/DOWN SELECT   HOME/END FIRST/LAST   CLICK A MAP TO PREVIEW IT IN SETUP"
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
    fn generic_picker_confirms_indices_only_on_the_visible_page() {
        let mut list = List::<usize> {
            entries: (100..100 + ROWS + 2).collect(),
            cursor: ROWS - 1,
        };
        let [x, y, ..] = row(0);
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
    fn list_navigation_is_modal_and_leaves_the_current_setup_intact() -> Result<()> {
        use KeyCode::*;
        let mut setup = menu()?;
        let before = setup.preview_save();
        press(&mut setup, KeyM);
        assert_eq!(setup.maps.as_ref().unwrap().entries.len(), 23);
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
            let list = setup.maps.as_ref().unwrap();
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
