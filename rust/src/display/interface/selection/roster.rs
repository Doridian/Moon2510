//! Browse owned units on the displayed layer. Rebuild the page from
//! the visible frame on every draw and click, including during LAN play.
use super::{App, Canvas, GOLD, TEXT, Unit, UnitId, button, frame, health, inside, label};
use crate::Result;
use moon2510::mission::Layer;

const ROWS: usize = 10;
const LEFT: f32 = 576.;
const WIDTH: f32 = 600.;
const ROW: f32 = 36.;
const HEIGHT: f32 = 20. + (ROWS + 3) as f32 * ROW;
const TABS: [(Tab, &str); 4] = [
    (Tab::Vehicles, "VEHICLES"),
    (Tab::Buildings, "BUILDINGS"),
    (Tab::Production, "PRODUCTION"),
    (Tab::Views, "VIEWS"),
];

#[derive(Debug, Default, Clone, Copy, PartialEq, Eq)]
enum Tab {
    #[default]
    Vehicles,
    Buildings,
    Production,
    Views,
}

#[derive(Debug, Default, Clone, Copy, PartialEq, Eq)]
pub(in crate::display::interface) struct Page {
    tab: Tab,
    index: usize,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub(in crate::display::interface) enum Browse {
    Page(Page),
    Select(UnitId),
    View { slot: usize, save: bool },
    Stay,
}

impl Page {
    pub(in crate::display::interface) const VIEWS: Self = Self {
        tab: Tab::Views,
        index: 0,
    };
}

impl App {
    fn roster_units(&self, tab: Tab) -> impl Iterator<Item = &Unit> {
        self.selection_frame()
            .into_iter()
            .flat_map(move |(world, player)| {
                world.units().filter(move |u| {
                    u.player() == player
                        && u.layer() == self.camera.layer
                        && match tab {
                            Tab::Views => false,
                            Tab::Vehicles => u.building().is_none(),
                            Tab::Buildings => u.building().is_some(),
                            Tab::Production => {
                                world.skirmish_producer(u.id()) && u.production().is_some()
                            }
                        }
                })
            })
    }

    fn page_roster(&mut self, earlier: bool) {
        let Page { tab, index } = self.dock.roster;
        if tab == Tab::Views {
            return;
        }
        let last = self.roster_units(tab).count().saturating_sub(1) / ROWS;
        let current = index.min(last);
        self.dock.roster.index = if earlier {
            current.saturating_sub(1)
        } else {
            (current + 1).min(last)
        };
    }

    pub(in crate::display) fn roster_key(&mut self, key: crate::display::KeyCode) -> bool {
        use crate::display::KeyCode;
        if self.selection_frame().is_none() {
            return false;
        }
        // The menu captures digits before the battlefield shortcuts. Only
        // its Views page offers Alt+1 through Alt+0, in that order.
        if self.dock.roster.tab == Tab::Views
            && self.show_range
            && let Some(digit) = crate::display::groups::DIGITS
                .iter()
                .position(|&k| k == key)
        {
            self.roster_view((digit + 9) % 10, self.assign_group);
            return true;
        }
        match key {
            KeyCode::Tab => {
                let n = TABS.len();
                let current = TABS
                    .iter()
                    .position(|&(t, _)| t == self.dock.roster.tab)
                    .unwrap_or(0);
                let next = (current + if self.shift { n - 1 } else { 1 }) % n;
                self.dock.roster = Page {
                    tab: TABS[next].0,
                    index: 0,
                };
            }
            KeyCode::PageUp | KeyCode::PageDown => self.page_roster(key == KeyCode::PageUp),
            _ => return false,
        }
        self.roster_wheel = Default::default();
        true
    }

    pub(in crate::display) fn scroll_roster(
        &mut self,
        size: crate::display::PhysicalSize<u32>,
        delta: winit::event::MouseScrollDelta,
        phase: winit::event::TouchPhase,
    ) {
        let c = Canvas::new(size.width, size.height);
        let cursor = self.cursor.map(|p| p / c.scale);
        let area = [LEFT, c.h - 32. - HEIGHT, WIDTH, HEIGHT];
        if self.selection_frame().is_none()
            || !inside(area, cursor)
            || self.dock.roster.tab == Tab::Views
        {
            self.roster_wheel = Default::default();
            return;
        }
        if let Some(rows) = self.roster_wheel.rows(delta, phase, c.scale) {
            self.page_roster(rows < 0);
        }
    }

    pub(in crate::display) fn next_vehicle(&mut self) -> Result<()> {
        if self.selection_frame().is_none() {
            return Ok(());
        }
        let current = self.single();
        let units = self.roster_units(Tab::Vehicles).map(Unit::id);
        let id = if self.shift {
            units.max_by_key(|&id| (current.is_some_and(|n| id < n), id))
        } else {
            units.min_by_key(|&id| (current.is_some_and(|n| id <= n), id))
        }
        .ok_or("No vehicles on this layer")?;
        self.roster_select(id)
    }

    fn roster_select(&mut self, id: UnitId) -> Result<()> {
        let Some((world, player)) = self.selection_frame() else {
            return Ok(());
        };
        if !world
            .unit(id)
            .is_some_and(|u| u.player() == player && u.layer() == self.camera.layer)
        {
            return Ok(());
        }
        self.selected = [id].into();
        self.selection_page = None;
        self.placing = None;
        self.advance = None;
        self.orbital = None;
        self.center_selection()
    }

    fn roster_view(&mut self, slot: usize, save: bool) {
        self.camera_view(slot, save);
        if !save && self.saved_views().get(slot).is_some_and(Option::is_some) {
            self.close_menu();
        }
    }

    pub(in crate::display::interface) fn roster_action(&mut self, action: Browse) -> Result<()> {
        match action {
            Browse::Page(page) => {
                self.roster_wheel = Default::default();
                self.dock.roster = page;
            }
            Browse::Select(id) => {
                self.roster_select(id)?;
                self.close_menu();
            }
            Browse::View { slot, save } => self.roster_view(slot, save),
            Browse::Stay => {}
        }
        Ok(())
    }

    pub(in crate::display::interface) fn roster_menu(
        &self,
        c: &mut Canvas,
        cursor: [f32; 2],
    ) -> Option<Browse> {
        let (world, player) = self.selection_frame()?;
        let Page { tab, index } = self.dock.roster;
        let count = if tab == Tab::Views {
            0
        } else {
            self.roster_units(tab).count()
        };
        let last = count.saturating_sub(1) / ROWS;
        let index = index.min(last);
        let h = HEIGHT;
        let top = c.h - 32. - h;
        let area = [LEFT, top, WIDTH, h];
        let row = |i: usize| top + 10. + ROW * i as f32;
        let x = LEFT + 10.;
        let w = WIDTH - 20.;
        let mut hit = inside(area, cursor).then_some(Browse::Stay);
        frame(c, 0, 0, area);
        for (i, (choice, text)) in TABS.into_iter().enumerate() {
            if button(
                c,
                [x + 142. * i as f32, row(0), 138., 32.],
                cursor,
                text,
                tab == choice,
            ) {
                hit = Some(Browse::Page(Page {
                    tab: choice,
                    index: 0,
                }));
            }
        }
        let layer = if self.camera.layer == Layer::Surface {
            "SURFACE"
        } else {
            "TUNNELS"
        };
        if tab == Tab::Views {
            label(
                c,
                [x, row(1), w, 28.],
                &format!("{layer}   SAVED CAMERA POSITIONS"),
                GOLD,
            );
            for (slot, view) in self.saved_views().iter().enumerate() {
                let digit = (slot + 1) % 10;
                let y = row(slot + 2);
                let info = view.map_or_else(
                    || format!("{digit}   EMPTY"),
                    |v| {
                        let [a, b] = v.focus.map(|p| p.floor() as i32);
                        let mode = if v.perspective { "3D" } else { "TOP" };
                        format!("{digit}   {a}, {b}   {mode}   {:.2}x", v.zoom)
                    },
                );
                label(
                    c,
                    [x, y, 300., 32.],
                    &info,
                    if view.is_some() { TEXT } else { super::MUTED },
                );
                if button(
                    c,
                    [x + 304., y, 134., 32.],
                    cursor,
                    if view.is_some() { "REPLACE" } else { "SAVE" },
                    false,
                ) {
                    hit = Some(Browse::View { slot, save: true });
                }
                if view.is_some() && button(c, [x + 442., y, 134., 32.], cursor, "GO TO", false) {
                    hit = Some(Browse::View { slot, save: false });
                }
            }
            let modifier = if cfg!(target_os = "macos") {
                "CMD"
            } else {
                "CTRL"
            };
            label(
                c,
                [x, row(ROWS + 2), w, 32.],
                &format!("ALT+NUMBER   GO TO     {modifier}+ALT+NUMBER   SAVE"),
                GOLD,
            );
            return hit;
        }
        let production = tab == Tab::Production;
        let supply = production.then(|| self.grid_supply(world, player));
        let columns = if production {
            [(4., 160.), (168., 170.), (342., 234.)]
        } else {
            [(4., 260.), (268., 150.), (422., 154.)]
        };
        let titles = if production {
            ["SITE", "QUEUE / TICKS", "STATUS"]
        } else {
            ["SELECT AND CENTER", "POSITION", "HEALTH"]
        };
        let column = |i: usize, y| [x + columns[i].0, y, columns[i].1, 28.];
        for (i, text) in titles.into_iter().enumerate() {
            label(c, column(i, row(1)), text, GOLD);
        }
        if count == 0 {
            label(c, [x, row(2), w, 32.], "NONE ON THIS LAYER", TEXT);
        }
        for (i, u) in self
            .roster_units(tab)
            .skip(index * ROWS)
            .take(ROWS)
            .enumerate()
        {
            let y = row(i + 2);
            let id = u.id();
            let hover = button(c, [x, y, w, 33.], cursor, "", self.selected.contains(&id));
            if hover {
                hit = Some(Browse::Select(id));
            }
            let color = if hover { GOLD } else { TEXT };
            let pos = u.pos();
            label(
                c,
                column(0, y),
                &format!("{} #{}", self.selection_title(world, u), id.get()),
                color,
            );
            if let Some(supply) = &supply {
                let details = self.details_with_supply(self.state.as_ref()?, u, supply(id));
                let [work, status] = details.production_summary();
                label(c, column(1, y), &work, color);
                label(c, column(2, y), &status, color);
                continue;
            }
            label(c, column(1, y), &format!("{}, {}", pos.x, pos.y), color);
            label(
                c,
                column(2, y),
                &format!("{} / {}", u.hp(), u.max_hp()),
                color,
            );
            health(c, [x + 432., y + 26., 134., 3.], u);
        }
        let bottom = row(ROWS + 2);
        if index > 0 && button(c, [x, bottom, 110., 32.], cursor, "PREV", false) {
            hit = Some(Browse::Page(Page {
                tab,
                index: index - 1,
            }));
        }
        if index < last && button(c, [x + w - 110., bottom, 110., 32.], cursor, "NEXT", false) {
            hit = Some(Browse::Page(Page {
                tab,
                index: index + 1,
            }));
        }
        let info = if production {
            format!("{layer}   {} / {}   * PLANNED", index + 1, last + 1)
        } else if last > 0 {
            format!("{layer} {count}   PAGE {} / {}", index + 1, last + 1)
        } else {
            format!("{layer}   {count}   N NEXT VEHICLE")
        };
        label(c, [x + 112., bottom, w - 224., 32.], &info, TEXT);
        hit
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::display::{KeyCode, MouseButton, tests::client};
    use moon2510::{
        land::Land,
        session::Session,
        world::{Command, Player, Pos, World},
    };

    fn army() -> Result<(App, Vec<UnitId>, UnitId, UnitId)> {
        let mut world = World::new(Land::flat(48, 16)?, 4);
        let enemy = world.spawn(Player(1), Pos { x: 5, y: 6 })?;
        let factory = world.spawn_factory(Player(0), Pos { x: 4, y: 6 })?;
        let mut units = Vec::new();
        for x in 3..26 {
            units.push(world.spawn(Player(0), Pos { x, y: 5 })?);
        }
        let mut state = client().state.unwrap();
        state.game = Session::new(world, 2)?.with_fog()?;
        let mut app = App::new(state);
        app.selected = [units[0]].into();
        app.queue(&[Command::Stop { unit: units[0] }])?;
        Ok((app, units, factory, enemy))
    }

    #[test]
    fn roster_pages_select_and_center_without_issuing_orders() -> Result<()> {
        for (w, h) in [(600, 370), (1200, 740), (1920, 1080), (1100, 1300)] {
            let (mut app, units, factory, _) = army()?;
            let before = app.state.as_ref().unwrap().game.save();
            let inputs = app.inputs.clone();
            let mut c = Canvas::new(w, h);
            let row = |i: usize| c.h - 32. - 20. - 13. * ROW + 26. + ROW * i as f32;
            let (first, tabs, controls) = (row(2), row(0), row(12));
            let mut click = |app: &mut App, x, y| -> Result<()> {
                assert!(app.dock_click(&mut c, [x, y], MouseButton::Left)?);
                Ok(())
            };
            app.dock.menu = true;
            click(&mut app, 1100., controls)?;
            click(&mut app, 1100., controls)?;
            click(&mut app, 700., first + 3. * ROW)?;
            assert!(app.dock.menu);
            click(&mut app, 700., first + 2. * ROW)?;
            assert!(!app.dock.menu);
            assert_eq!(app.single(), Some(units[22]));
            assert_eq!(app.camera.focus, [25.5, 5.5]);
            app.dock.menu = true;
            click(&mut app, 630., controls)?;
            click(&mut app, 700., first)?;
            assert_eq!(app.single(), Some(units[10]));
            app.dock.menu = true;
            click(&mut app, 850., tabs)?;
            assert!(app.dock.menu);
            click(&mut app, 700., first)?;
            assert_eq!(app.single(), Some(factory));
            assert!(!app.dock.menu);
            assert_eq!(app.inputs, inputs);
            assert_eq!(app.state.as_ref().unwrap().game.save(), before);
            app.key(KeyCode::Backspace)?;
            assert!(app.inputs.is_empty());
        }
        Ok(())
    }

    #[test]
    fn menu_navigation_cycles_tabs_and_pages_without_changing_zoom_or_speed() -> Result<()> {
        use crate::display::PhysicalSize;
        use winit::{
            dpi::PhysicalPosition,
            event::{MouseScrollDelta::*, TouchPhase::*},
        };
        for scale in [1., 2.] {
            let (mut app, _, _, _) = army()?;
            let selected = app.selected.clone();
            let inputs = app.inputs.clone();
            let size = PhysicalSize::new((1200. * scale) as u32, (740. * scale) as u32);
            let zoom = app.camera.zoom;
            let speed = app.speed;
            app.dock.menu = true;
            app.cursor = [800. * scale, 350. * scale];
            app.wheel_zoom(size, LineDelta(0., -4.), Moved, f64::from(scale));
            assert_eq!(app.dock.roster.index, 1);
            let half = PixelDelta(PhysicalPosition::new(0., -20. * f64::from(scale)));
            app.wheel_zoom(size, half, Started, f64::from(scale));
            app.wheel_zoom(size, half, Cancelled, f64::from(scale));
            app.wheel_zoom(size, half, Moved, f64::from(scale));
            assert_eq!(app.dock.roster.index, 1);
            app.wheel_zoom(size, half, Ended, f64::from(scale));
            assert_eq!(app.dock.roster.index, 2);
            app.key(KeyCode::PageDown)?;
            assert_eq!(app.dock.roster.index, 2);
            app.key(KeyCode::PageUp)?;
            assert_eq!(app.dock.roster.index, 1);
            app.cursor = [100. * scale, 350. * scale];
            app.wheel_zoom(size, LineDelta(0., 1.), Moved, f64::from(scale));
            assert_eq!(app.dock.roster.index, 1);
            for tab in [Tab::Buildings, Tab::Production, Tab::Views, Tab::Vehicles] {
                app.key(KeyCode::Tab)?;
                assert_eq!(app.dock.roster, Page { tab, index: 0 });
            }
            app.shift = true;
            app.key(KeyCode::Tab)?;
            assert_eq!(app.dock.roster.tab, Tab::Views);
            assert_eq!(app.speed, speed);
            assert_eq!(app.camera.zoom, zoom);
            assert_eq!(app.selected, selected);
            assert_eq!(app.inputs, inputs);
            assert!(app.dock.menu);
        }
        Ok(())
    }

    #[test]
    fn views_tab_shortcuts_keep_orders_and_groups_and_close_only_on_recall() -> Result<()> {
        let (mut app, units, _, _) = army()?;
        let size = crate::display::PhysicalSize::new(1200, 740);
        app.groups[1] = [units[1]].into();
        app.groups[0] = [units[2]].into();
        let groups = app.groups.clone();
        let selected = app.selected.clone();
        let inputs = app.inputs.clone();
        let before = app.state.as_ref().unwrap().game.save();
        app.dock.menu = true;
        app.shift = true;
        app.keyboard_action(KeyCode::Tab, size)?;
        app.shift = false;
        assert_eq!(app.dock.roster.tab, Tab::Views);
        app.show_range = true;
        for (key, slot) in [(KeyCode::Digit1, 0), (KeyCode::Digit0, 9)] {
            app.dock.menu = true;
            let focus = [10. + slot as f32, 9.];
            app.camera.focus = focus;
            app.keyboard_action(key, size)?;
            assert!(app.dock.menu && app.saved_views()[slot].is_none());
            assert_eq!(app.camera.focus, focus);
            app.assign_group = true;
            app.keyboard_action(key, size)?;
            assert_eq!(app.saved_views()[slot].unwrap().focus, focus);
            assert!(app.dock.menu);
            app.camera.focus = [26., 12.];
            app.assign_group = false;
            app.keyboard_action(key, size)?;
            assert!(!app.dock.menu);
            assert_eq!(app.camera.focus, focus);
        }
        assert_eq!(app.groups, groups);
        assert_eq!(app.inputs, inputs);
        assert_eq!(app.selected, selected);
        assert_eq!(app.state.as_ref().unwrap().game.save(), before);
        app.key(KeyCode::Backspace)?;
        assert!(app.inputs.is_empty());
        Ok(())
    }

    #[test]
    fn view_chords_stay_in_the_manual_views_tab_while_the_menu_is_open() -> Result<()> {
        let (mut app, _, _, _) = army()?;
        let size = crate::display::PhysicalSize::new(1200, 740);
        app.dock.menu = true;
        app.assign_group = true;
        app.show_range = true;
        app.keyboard_action(KeyCode::Digit1, size)?;
        assert!(app.saved_views()[0].is_none());
        app.dock.roster.tab = Tab::Views;
        app.show_range = false;
        app.keyboard_action(KeyCode::Digit1, size)?;
        assert!(app.saved_views()[0].is_none());
        app.show_range = true;
        app.state.as_mut().unwrap().auto = true;
        app.keyboard_action(KeyCode::Digit1, size)?;
        assert!(app.saved_views()[0].is_none());
        assert!(app.groups[1].is_empty() && app.dock.menu);
        Ok(())
    }

    #[test]
    fn views_tab_saves_and_replaces_positions_without_touching_selection() -> Result<()> {
        for (w, h) in [(600, 370), (1920, 1080), (1100, 1300)] {
            let (mut app, _, _, _) = army()?;
            let before = app.state.as_ref().unwrap().game.save();
            let selected = app.selected.clone();
            let inputs = app.inputs.clone();
            let mut c = Canvas::new(w, h);
            let top = c.h - 32. - 20. - 13. * ROW + 26.;
            let last = top + 11. * ROW;
            let mut click = |app: &mut App, x, y| -> Result<()> {
                assert!(app.dock_click(&mut c, [x, y], MouseButton::Left)?);
                Ok(())
            };
            app.dock.menu = true;
            click(&mut app, 1080., top)?;
            assert_eq!(app.dock.roster.tab, Tab::Views);
            click(&mut app, 1110., last)?;
            assert!(app.dock.menu);
            app.camera.focus = [10., 9.];
            click(&mut app, 940., last)?;
            assert_eq!(app.saved_views()[9].unwrap().focus, [10., 9.]);
            assert!(app.dock.menu);
            app.camera.focus = [15., 5.];
            app.camera.yaw = 0.55;
            click(&mut app, 940., last)?;
            app.camera.focus = [26., 12.];
            app.camera.yaw = 0.;
            click(&mut app, 1110., last)?;
            assert!(!app.dock.menu);
            assert_eq!(app.camera.focus, [15., 5.]);
            assert_eq!(app.camera.yaw, 0.55);
            assert_eq!(app.inputs, inputs);
            assert_eq!(app.selected, selected);
            assert_eq!(app.state.as_ref().unwrap().game.save(), before);
        }
        Ok(())
    }

    #[test]
    fn production_tab_centers_only_owned_sites_and_preserves_the_order_plan() -> Result<()> {
        for (width, height) in [(600, 370), (1200, 740), (2400, 1480), (1100, 1300)] {
            let mut app = client();
            let factory = app.roster_units(Tab::Production).next().unwrap().id();
            assert_eq!(app.roster_units(Tab::Production).count(), 1);
            app.selected = [factory].into();
            app.key(KeyCode::KeyB)?;
            app.key(KeyCode::KeyV)?;
            app.submit()?;
            let work = |app: &App| {
                let state = app.state.as_ref().unwrap();
                let world = app.visible_world(state);
                let supply = app.grid_supply(world, state.player);
                app.details_with_supply(state, world.unit(factory).unwrap(), supply(factory))
                    .production_summary()
            };
            let [jobs, status] = work(&app);
            assert_eq!(jobs, "1/5   1/20");
            assert!(status.contains("REPEAT"));
            app.key(KeyCode::KeyB)?;
            app.key(KeyCode::KeyU)?;
            let [jobs, status] = work(&app);
            assert_eq!(jobs, "*2/5   1/20");
            assert!(status.contains("PAUSED") && status.contains("REPEAT"));
            let original = app.inputs.clone();
            let world = app.state.as_ref().unwrap().game.world();
            let pos = world.unit(factory).unwrap().pos();
            let saved = app.state.as_ref().unwrap().game.save();
            app.selected.clear();
            app.camera.focus = [0., 0.];
            app.dock.menu = true;
            let mut c = Canvas::new(width, height);
            let tab_y = c.h - 32. - 20. - 13. * ROW + 26.;
            assert!(app.dock_click(&mut c, [935., tab_y], MouseButton::Left)?);
            assert_eq!(app.dock.roster.tab, Tab::Production);
            assert!(app.dock_click(&mut c, [935., tab_y + 2. * ROW], MouseButton::Left)?);
            assert_eq!(app.single(), Some(factory));
            assert_eq!(
                app.camera.focus,
                [f32::from(pos.x) + 0.5, f32::from(pos.y) + 0.5]
            );
            assert!(!app.dock.menu);
            assert_eq!(app.inputs, original);
            assert_eq!(app.state.as_ref().unwrap().game.save(), saved);
            app.key(KeyCode::Backspace)?;
            assert!(!work(&app)[1].contains("PAUSED"));
        }
        Ok(())
    }

    #[test]
    fn roster_skips_foreign_sites_and_cycles_only_current_layer_vehicles() -> Result<()> {
        let (mut app, units, factory, enemy) = army()?;
        assert_eq!(
            app.roster_units(Tab::Buildings)
                .map(Unit::id)
                .collect::<Vec<_>>(),
            [factory]
        );
        assert_eq!(
            app.roster_units(Tab::Vehicles)
                .map(Unit::id)
                .collect::<Vec<_>>(),
            units
        );
        app.roster_select(enemy)?;
        assert_eq!(app.single(), Some(units[0]));
        app.shift = true;
        app.dock.menu = true;
        app.key(KeyCode::KeyN)?;
        assert!(!app.dock.menu);
        assert_eq!(app.single(), units.last().copied());
        app.shift = false;
        app.key(KeyCode::KeyN)?;
        assert_eq!(app.single(), Some(units[0]));
        app.camera.layer = Layer::Tunnel;
        app.roster_select(factory)?;
        assert_eq!(app.single(), Some(units[0]));
        assert!(app.next_vehicle().is_err());
        assert_eq!(app.roster_units(Tab::Vehicles).count(), 0);
        app.camera.layer = Layer::Surface;
        app.state.as_mut().unwrap().auto = true;
        let mut c = Canvas::new(1200, 740);
        assert_eq!(app.roster_menu(&mut c, [700., 300.]), None);
        app.next_vehicle()?;
        assert_eq!(app.single(), Some(units[0]));
        Ok(())
    }
}
