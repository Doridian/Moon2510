//! Installed skirmish controls. Layout, styling and pointer state belong to
//! the local client. Orders still go through the keyboard command handlers.
mod atlas;
mod backdrop;
mod commands;
mod cursors;
mod pointer;
pub(super) use cursors::Kind;
pub(super) use pointer::Pointer;
mod dialogs;
mod font;
mod icons;
mod save;
mod save_action;
pub(super) use save::{SaveAction, SaveDialog};
mod filters;
mod groups;
mod leave;
mod menu;
pub(super) mod options;
mod options_action;
mod resources;

#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub(super) enum Leave {
    #[default]
    Disabled,
    Playing,
    AfterExchange,
    Confirm,
    Accepted,
}
mod selection;
mod skin;
mod strip_hints;
#[cfg(test)]
mod tests;
mod watch;

use super::{App, Canvas, KeyCode, Match, MouseButton, Result, Speed, UnitId, facing, light};
pub(super) use atlas::Sheet;
use atlas::Sprite;
use std::sync::Arc;

const SCALE: f32 = 1.5;
const TEXT: u32 = 0xfff3ce;
const GOLD: u32 = 0xffcb59;

pub(super) struct Interface {
    dialogs: dialogs::Dialogs,
    textures: Vec<Vec<Sprite>>,
    sheet: Arc<Sheet>,
    compass: Vec<Sprite>,
    font: Option<font::Font>,
    cursors: Option<cursors::Cursors>,
    background: Option<(Sprite, u8)>,
}

pub(super) fn load(data: &crate::Archive, state: &Match) -> Option<Arc<Interface>> {
    if state.auto || state.playback.is_some() || state.game.objective() != crate::Objective::None {
        return None;
    }
    skirmish(data, state)
}

pub(super) fn skirmish(data: &crate::Archive, state: &Match) -> Option<Arc<Interface>> {
    let world = state.game.world();
    let scheme = match world.placed_faction(state.player) {
        Some(1) => "UCSsolid",
        Some(3) => "LC",
        _ if world.lc() => "LC",
        _ => "EDsolid",
    };
    match Interface::load(data, scheme) {
        Ok(ui) => Some(Arc::new(ui)),
        Err(e) => {
            eprintln!("Using basic skirmish controls: {e}");
            None
        }
    }
}

#[derive(Clone, Copy, Debug)]
pub(super) struct Dock {
    pub leave: Leave,
    pub map: bool,
    pub panel: bool,
    pub menu: bool,
    pub diagnostic: bool,
    pub no_tips: bool,
    pub hide_compass: bool,
    pub system_cursor: bool,
    pub portrait_stats: bool,
    resume: bool,
    roster: selection::roster::Page,
}

impl Default for Dock {
    fn default() -> Self {
        Self {
            leave: Leave::Disabled,
            map: true,
            panel: true,
            menu: false,
            diagnostic: false,
            no_tips: false,
            hide_compass: false,
            system_cursor: false,
            portrait_stats: false,
            resume: false,
            roster: Default::default(),
        }
    }
}

impl Dock {
    pub(super) fn height(self) -> f32 {
        if self.panel { 200. } else { 32. }
    }
}

pub(super) fn inside([x, y, w, h]: [f32; 4], [u, v]: [f32; 2]) -> bool {
    (x..x + w).contains(&u) && (y..y + h).contains(&v)
}

pub(super) fn frame(c: &mut Canvas, look: u8, state: u16, rect: [f32; 4]) {
    if let Some(ui) = c.interface.clone()
        && ui.frame(c, look, state, rect)
    {
        return;
    }
    let [x, y, w, h] = rect;
    c.rect(x, y, w, h, if state == 0 { 0x232d33 } else { 0x4f595d });
}

pub(super) fn heading(c: &mut Canvas, rect: [f32; 4], text: &str, color: u32) {
    if let Some(ui) = c.interface.clone()
        && let Some(font) = &ui.font
        && font.sized(c, rect, text, color, 24.)
    {
        return;
    }
    label(c, rect, text, color);
}

pub(super) fn label(c: &mut Canvas, [x, y, w, h]: [f32; 4], text: &str, color: u32) {
    if text.is_empty() || w <= 4. || h <= 2. {
        return;
    }
    if let Some(ui) = c.interface.clone()
        && let Some(font) = &ui.font
        && font.label(c, [x, y, w, h], text, color)
    {
        return;
    }
    let span = text.chars().count() as f32 * 9.;
    let s = ((w - 4.) / span).min((h - 2.) / 8.).min(1.45);
    let left = x + (w - span * s) * 0.5;
    let top = y + (h - 8. * s) * 0.5;
    c.text(left + 1., top + 1., text, s, 0x090a09);
    c.text(left, top, text, s, color);
}

pub(super) fn button(
    c: &mut Canvas,
    rect: [f32; 4],
    cursor: [f32; 2],
    text: &str,
    pressed: bool,
) -> bool {
    let hover = inside(rect, c.menu_cursor.unwrap_or(cursor));
    let state = if pressed {
        4
    } else if hover {
        8
    } else {
        0
    };
    frame(c, 3, state, rect);
    let font = c
        .interface
        .as_ref()
        .and_then(|ui| ui.dialogs.state(3, state)?.font(&ui.dialogs));
    let color = font.map_or(TEXT, |f| f.text_color.swap_bytes() >> 8);
    let [x, y, w, h] = rect;
    // Keep text off the side rails. Narrow buttons only hold a sign.
    let inset = (w * 0.08).clamp(2., 7.);
    label(
        c,
        [x + inset, y + f32::from(pressed), w - 2. * inset, h],
        text,
        if hover { GOLD } else { color },
    );
    hover
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
enum Action {
    Portrait,
    Menu,
    Views,
    Map,
    Panel,
    Speed(Speed),
    Key(KeyCode),
    Select(UnitId),
    SelectionPage(usize),
    Leave,
}

fn command_area(c: &Canvas) -> [f32; 4] {
    [c.w - 476., c.h - 188., 464., 144.]
}
fn step_rect(c: &Canvas) -> [f32; 4] {
    [c.w - 82., c.h - 30., 78., 28.]
}

fn timer_rect(c: &Canvas) -> [f32; 4] {
    [338., c.h - 30., 124., 28.]
}

impl App {
    pub(super) fn configure_dock(&self, c: &mut Canvas) {
        if c.no_hud || self.dock.diagnostic {
            return;
        }
        if let Some(ui) = &self.interface {
            c.attach_interface(ui);
            c.dock = Some(self.dock);
            c.group_strip = self.group_strip_visible(c);
        }
    }

    // A decided recording can still be paused before its terminator,
    // or being reviewed after verification. Keep playback accessible.
    fn show_time_controls(&self, state: &Match) -> bool {
        self.watching() || !self.displayed_finished(state)
    }

    pub(super) fn dock_step(&self, c: &Canvas, cursor: [f32; 2]) -> bool {
        !self.dock.menu
            && self.save_dialog.is_none()
            && self.options.is_none()
            && !self.replay_clean()
            && !self.help_open
            && !self.bookmarks.open
            && self.grab.is_none()
            && self.state.as_ref().is_some_and(|state| {
                (self.show_latest() || !state.finished()) && self.show_time_controls(state)
            })
            && inside(step_rect(c), cursor)
    }

    fn strip(&self, c: &mut Canvas, state: &Match, cursor: [f32; 2]) -> Option<Action> {
        let y = c.h - 30.;
        frame(c, 23, 0, [0., y - 2., c.w, 32.]);
        let world = self.visible_world(state);
        let layers = world.tunnels_enabled();
        let views = self.selection_frame().is_some();
        // Share the two existing icon slots. Home and the clock stay
        // anchored when an observer or a single-level map needs fewer.
        let mut hit = None;
        let mut toggle = |x, width, title, pressed, action| {
            if icons::toggle(c, [x, y, width, 28.], cursor, title, pressed) {
                hit = Some(action);
            }
        };
        toggle(4., 86., "MENU", self.dock.menu, Action::Menu);
        toggle(
            94.,
            if layers { 31. } else { 66. },
            "MAP",
            self.dock.map,
            Action::Map,
        );
        if layers {
            toggle(
                129.,
                31.,
                "LAYER",
                self.camera.layer == moon2510::mission::Layer::Tunnel,
                Action::Key(KeyCode::KeyL),
            );
        }
        toggle(
            164.,
            if views { 43. } else { 90. },
            "PANEL",
            self.dock.panel,
            Action::Panel,
        );
        if views {
            toggle(
                211.,
                43.,
                "VIEWS",
                self.dock.menu && self.dock.roster == selection::roster::Page::VIEWS,
                Action::Views,
            );
        }
        toggle(258., 78., "HOME", false, Action::Key(KeyCode::Home));
        let t = world.tick() / u64::from(super::TICKS_PER_SECOND);
        let timer = format!("{:02}:{:02}:{:02}", t / 3600, t / 60 % 60, t % 60);
        label(c, timer_rect(c), &timer, TEXT);
        if self.show_time_controls(state) {
            if state.peer.is_none() {
                for (i, (speed, title)) in [
                    (Speed::Normal, "1X"),
                    (Speed::Fast, "8X"),
                    (Speed::Turbo, "64X"),
                ]
                .into_iter()
                .enumerate()
                {
                    if button(
                        c,
                        [c.w - 360. + i as f32 * 56., y, 54., 28.],
                        cursor,
                        title,
                        self.speed == speed,
                    ) {
                        hit = Some(Action::Speed(speed));
                    }
                }
            }
            if button(
                c,
                [c.w - 188., y, 102., 28.],
                cursor,
                if self.running { "PAUSE" } else { "RUN" },
                self.running,
            ) {
                hit = Some(Action::Key(KeyCode::Enter));
            }
            // Dispatch Space in the window's fallible turn handler, like the keyboard.
            button(
                c,
                step_rect(c),
                cursor,
                if self.show_latest() { "LATEST" } else { "STEP" },
                false,
            );
        } else {
            // Keep the same area as the time controls so a minimap or
            // selection-panel toggle cannot hide the way back to setup.
            let history = self.at_home_replay_end()
                && state
                    .playback
                    .as_ref()
                    .and_then(|r| r.previous(1))
                    .is_some();
            for (i, title, action, enabled) in [
                (0., "REVIEW", Action::Key(KeyCode::Comma), history),
                (
                    1.,
                    "REPORT",
                    Action::Key(KeyCode::F4),
                    self.results_hidden && self.results().is_some(),
                ),
                (
                    2.,
                    "LEAVE",
                    Action::Leave,
                    self.dock.leave == Leave::Playing,
                ),
            ] {
                if enabled
                    && button(
                        c,
                        [c.w - 360. + i * 120., y, 116., 28.],
                        cursor,
                        title,
                        false,
                    )
                {
                    hit = Some(action);
                }
            }
        }
        hit
    }

    fn panels(
        &self,
        c: &mut Canvas,
        state: &Match,
        cursor: [f32; 2],
        grid: Option<&crate::terminal::PlacedGrid>,
    ) -> Option<Action> {
        if !self.dock.panel {
            return None;
        }
        if state.auto || state.playback.is_some() {
            return self.watch_panel(c, state, cursor).map(Action::Key);
        }
        let x = if self.dock.map { 168. } else { 0. };
        let y = c.h - 200.;
        let right = c.w - 488.;
        frame(c, 35, 0, [x, y, 464., 168.]);
        frame(c, 35, 0, [x + 464., y, right - x - 464., 168.]);
        frame(c, 35, 0, [right, y, 488., 168.]);
        let unit = self.dock_selection(c, state, [x + 12., y + 12., 440., 144.], cursor);
        let key = self.dock_commands(c, state, command_area(c), cursor);
        let left = x + 476.;
        let wide = right - left - 12.;
        let world = self.visible_world(state);
        let (bank, power) = light::resource_rows(world, state.player, grid);
        let narrow = wide < 150.;
        if !narrow {
            label(c, [left, y + 12., wide, 25.], &bank, GOLD);
            label(c, [left, y + 37., wide, 23.], power.trim(), TEXT);
            let queued = format!("{} ORDERS", self.inputs.len());
            label(c, [left, y + 65., wide, 22.], &queued, TEXT);
        }
        let half = (wide - 4.) * 0.5;
        let mut hit = None;
        for (i, (title, key)) in [
            (
                if self.placing.is_some() || self.advance.is_some() || self.orbital.is_some() {
                    "CANCEL"
                } else {
                    "UNDO"
                },
                KeyCode::Backspace,
            ),
            ("HELP", KeyCode::F1),
            ("TURN <", KeyCode::Semicolon),
            ("TURN >", KeyCode::Quote),
        ]
        .into_iter()
        .enumerate()
        {
            let rect = if narrow {
                [left - 3., y + 12. + i as f32 * 37., wide + 6., 33.]
            } else {
                [
                    left + (i % 2) as f32 * (half + 4.),
                    y + 94. + (i / 2) as f32 * 33.,
                    half,
                    30.,
                ]
            };
            if button(c, rect, cursor, title, false) {
                hit = Some(Action::Key(key));
            }
        }
        hit.or(unit).or_else(|| key.map(Action::Key))
    }

    pub(super) fn draw_dock(
        &self,
        c: &mut Canvas,
        state: &Match,
        cursor: [f32; 2],
        grid: Option<&crate::terminal::PlacedGrid>,
    ) {
        let mouse = if self.dock.menu || self.save_dialog.is_some() || self.options.is_some() {
            [f32::NAN; 2]
        } else {
            cursor
        };
        self.panels(c, state, mouse, grid);
        self.draw_group_strip(c, state, mouse);
        let strip_hit = self.strip(c, state, mouse);
        let world = self.visible_world(state);
        let (bank, power) = light::resource_rows(world, state.player, grid);
        let info = self.notice.as_deref().unwrap_or(&bank);
        let w = c.w - 830.;
        if self.notice.is_none() && (!power.trim().is_empty() || !self.inputs.is_empty()) {
            let second = self.resource_detail(state, &power);
            label(c, [465., c.h - 31., w, 15.], info, GOLD);
            label(c, [465., c.h - 16., w, 15.], &second, TEXT);
        } else {
            label(c, [465., c.h - 30., w, 28.], info, GOLD);
        }
        // No clock underground, as there is no daylight to follow.
        if self.camera.layer == moon2510::mission::Layer::Surface {
            let time = light::clock(world.tick());
            let top = c.board_top();
            label(c, [4., top + 4., 84., 18.], &time, TEXT);
        }
        if let Some(ui) = c.compass_interface()
            && let [base, needle, ..] = ui.compass[..]
        {
            let perspective =
                self.camera.perspective && self.camera.layer == moon2510::mission::Layer::Surface;
            let flat = if perspective { facing::SIN } else { 1. };
            let angle = if perspective { self.camera.yaw } else { 0. };
            let (sin, cos) = angle.sin_cos();
            let ([x, y], r) = c.compass_geometry();
            base.draw(c, [x - r, y - r * flat, 2. * r, 2. * r * flat]);
            let corners = [[-r, -r], [r, -r], [r, r], [-r, r]]
                .map(|[dx, dy]| [x + cos * dx - sin * dy, y + flat * (sin * dx + cos * dy)]);
            needle.quad(c, corners);
        }
        if self.dock.menu {
            self.menu(c, cursor);
            self.filter_menu(c, cursor);
            self.roster_menu(c, cursor);
        } else if self.resource_hover(c, mouse) {
            self.draw_resources(c, state, mouse, &power);
        } else if let Some(hint) = self.strip_hint(c, state, mouse, strip_hit) {
            strip_hints::draw(c, mouse, hint);
        } else if self.dock.panel
            && self.save_dialog.is_none()
            && self.options.is_none()
            && !self.dock.no_tips
            && !state.auto
            && state.playback.is_none()
            && self.dock.leave != Leave::Confirm
            && !self.viewing_results()
        {
            self.dock_tooltip(c, state, [c.w - 476., c.h - 188., 464., 144.], cursor);
        }
    }

    pub(super) fn close_menu(&mut self) {
        self.roster_wheel = Default::default();
        self.dock.menu = false;
        if std::mem::take(&mut self.dock.resume) && !self.presentation_finished() {
            self.running = true;
            self.next = super::presentation_time() + self.frame_time();
        }
    }

    pub(super) fn dock_click(
        &mut self,
        c: &mut Canvas,
        cursor: [f32; 2],
        which: MouseButton,
    ) -> Result<bool> {
        if self.dock.menu {
            if which == MouseButton::Left
                && let Some(action) = self.roster_menu(c, cursor)
            {
                self.roster_action(action)?;
                return Ok(true);
            }
            if which == MouseButton::Left
                && let Some(key) = self.filter_menu(c, cursor)
            {
                let size = super::PhysicalSize::new(
                    (c.w * c.scale).round() as u32,
                    (c.h * c.scale).round() as u32,
                );
                self.close_menu();
                self.apply_filter(key, size)?;
                return Ok(true);
            }
            let key = self.menu(c, cursor);
            if which == MouseButton::Left && key == Some(KeyCode::KeyO) {
                self.open_options();
                return Ok(true);
            }
            self.close_menu();
            if which == MouseButton::Left
                && let Some(key) = key
                && key != KeyCode::Escape
            {
                if key == KeyCode::End {
                    self.ask_leave();
                } else {
                    self.key(key)?;
                }
            }
            return Ok(true);
        }
        if self.group_strip_click(c, cursor, which)? {
            return Ok(true);
        }
        let strip = cursor[1] >= c.h - 32.;
        if !strip
            && (!self.dock.panel || cursor[1] < c.h - 200. || self.dock.map && cursor[0] < 168.)
        {
            return Ok(false);
        }
        let Some(state) = &self.state else {
            return Ok(true);
        };
        if which != MouseButton::Left {
            if which == MouseButton::Right
                && !strip
                && !c.no_hud
                && self.dock_refund(state, command_area(c), cursor)
            {
                self.key(KeyCode::KeyX)?;
            }
            return Ok(true);
        }
        let hit = if strip {
            self.strip(c, state, cursor)
        } else {
            self.panels(c, state, cursor, None)
        };
        match hit {
            Some(Action::Leave) => self.ask_leave(),
            Some(action @ (Action::Menu | Action::Views)) => {
                if action == Action::Views {
                    self.dock.roster = selection::roster::Page::VIEWS;
                }
                self.dock.menu = true;
                self.dock.resume = self.running && state.peer.is_none();
                if self.dock.resume {
                    self.running = false;
                }
                self.drag_start = None;
                self.panning_map = false;
            }
            Some(Action::Map) => self.dock.map = !self.dock.map,
            Some(Action::Panel) => self.dock.panel = !self.dock.panel,
            Some(Action::Speed(speed)) => self.set_speed(speed),
            Some(Action::Key(key)) => self.key(key)?,
            Some(Action::Portrait) => self.dock.portrait_stats = !self.dock.portrait_stats,
            Some(Action::SelectionPage(page)) => {
                self.selection_page = (page > 0).then(|| (self.selected.clone(), page));
            }
            Some(Action::Select(id)) => {
                if self.shift {
                    if let Some((members, _)) = &mut self.selection_page
                        && *members == self.selected
                    {
                        members.remove(&id);
                    }
                    self.selected.remove(&id);
                } else {
                    self.selection_page = None;
                    self.selected = [id].into_iter().collect();
                }
                self.advance = None;
                self.placing = None;
                self.camera.following = None;
            }
            None => {}
        }
        Ok(true)
    }
}

impl Canvas {
    fn compass_geometry(&self) -> ([f32; 2], f32) {
        ([self.w - 60., 56.], 42.)
    }

    // Rendering and picking must release this area in the same frame.
    fn compass_interface(&self) -> Option<&Interface> {
        if self.no_hud || self.dock?.hide_compass {
            return None;
        }
        self.interface.as_deref().filter(|ui| ui.compass.len() >= 2)
    }

    // The needle rotates within this square. Keep a stable input boundary
    // as the camera tilts and only reserve it while the art is visible.
    pub(super) fn over_compass(&self, point: [f32; 2]) -> bool {
        let ([x, y], r) = self.compass_geometry();
        self.compass_interface().is_some() && inside([x - r, y - r, 2. * r, 2. * r], point)
    }

    pub(super) fn attach_interface(&mut self, ui: &Arc<Interface>) {
        self.interface = Some(ui.clone());
        self.placements.interface = Some(ui.sheet.clone());
    }
}

pub(super) fn backdrop(c: &mut Canvas) {
    let (w, h) = (c.w, c.h);
    if let Some((sprite, page)) = c.interface.as_ref().and_then(|ui| ui.background) {
        let ratio = w / h;
        let width = (480. * ratio).min(640.).round().max(1.) as u16;
        let height = (640. / ratio).min(480.).round().max(1.) as u16;
        let x = (640 - width) / 2;
        let y = match page {
            0 => 0,
            0x86 | 0x87 => 100,
            _ => 90,
        }
        .min(480 - height);
        if let Some(region) = sprite.crop([x, y, x + width, y + height]) {
            region.draw(c, [0., 0., w, h]);
            return;
        }
    }
    if c.interface.is_some() {
        frame(c, 0, 0, [0., 0., w, h]);
    } else {
        c.rect(0., 0., w, h, super::scene::INK);
    }
}
