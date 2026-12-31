//! Local checkpoints use the normal session codec. Only the presentation
//! data and local turn budget live beside the bytes, never in a command.
use super::{Camera, Canvas, GOLD, INK, KeyCode, MUTED, PAPER};
use crate::{
    Match, Result,
    display::{
        App, MouseButton, TICKS_PER_TURN, facing::Headings, groups::Groups, interface,
        presentation_time,
    },
};
use moon2510::{replay::MAX_SAVE, session::Session, world::UnitId};
use std::collections::BTreeSet;

const COUNT: usize = 3;
const WIDTH: f32 = 612.;
const HEIGHT: f32 = 352.;
const ACCENT: u32 = 0x79d6f1;
const BUTTON: u32 = 0x263c4b;
const SHORTCUTS: &str = "1-3 SELECT   F5 SAVE   F9 LOAD   F6 CLOSE";

struct Bookmark {
    tick: u64,
    bytes: Vec<u8>,
    remaining: u32,
    camera: Camera,
    headings: Headings,
    selected: BTreeSet<UnitId>,
    groups: Groups,
}

#[derive(Clone, Copy)]
enum Action {
    Save,
    Load,
}

#[derive(Default)]
pub(in crate::display) struct Bookmarks {
    slots: [Option<Bookmark>; COUNT],
    active: usize,
    pub(in crate::display) open: bool,
    pending: Option<Action>,
    message: Option<String>,
}

pub(in crate::display) fn enabled(state: &Match) -> bool {
    state.peer.is_none()
        && state.recovery.is_none()
        && state.recording.is_none()
        && state.playback.is_none()
}

fn launcher(state: &Match) -> [f32; 4] {
    let second_line = state.game.objective() != crate::Objective::None
        || state.game.world().builder_skirmish()
        || state.game.world().team(state.player).is_some();
    // The clock ends at x=921. Leave the status its own column and
    // keep the production button below this one, including its hitbox.
    if state.game.world().can_pause_production(state.player) && !state.auto {
        [928., if second_line { 1. } else { 17. }, 102., 15.]
    } else {
        [928., if second_line { 6. } else { 19. }, 102., 24.]
    }
}

fn origin(c: &Canvas) -> [f32; 2] {
    [(c.w - WIDTH) / 2., (c.h - HEIGHT) / 2.]
}

fn contains([x, y, w, h]: [f32; 4], [u, v]: [f32; 2]) -> bool {
    (x..x + w).contains(&u) && (y..y + h).contains(&v)
}

fn row(c: &Canvas, index: usize) -> [f32; 4] {
    let [x, y] = origin(c);
    [x + 22., y + 89. + index as f32 * 64., WIDTH - 44., 56.]
}

fn close_button(c: &Canvas) -> [f32; 4] {
    let [x, y] = origin(c);
    [x + WIDTH - 146., y + 17., 124., 30.]
}

fn actions(c: &Canvas, index: usize) -> [(Action, [f32; 4]); 2] {
    let [x, y, w, _] = row(c, index);
    [
        (Action::Save, [x + w - 236., y + 9., 108., 38.]),
        (Action::Load, [x + w - 118., y + 9., 108., 38.]),
    ]
}

impl App {
    fn open_bookmarks(&mut self, action: Option<Action>) -> Result<()> {
        if !self.state.as_ref().is_some_and(enabled) || self.exchange.is_some() {
            return Err("Bookmarks require a local match without recording or playback".into());
        }
        self.running = false;
        self.drag_start = None;
        self.advance = None;
        self.bookmarks.open = true;
        self.bookmarks.message = None;
        self.bookmarks.pending = action;
        self.finish_bookmark();
        Ok(())
    }

    fn close_bookmarks(&mut self) {
        self.bookmarks.open = false;
        self.bookmarks.pending = None;
        self.bookmarks.message = None;
    }

    // When opened mid-turn the renderer completes the already committed
    // frames. Pausing prevents another command batch from being submitted.
    pub(in crate::display) fn finish_bookmark(&mut self) {
        if self.frame_index != TICKS_PER_TURN {
            return;
        }
        let Some(action) = self.bookmarks.pending.take() else {
            return;
        };
        if !self.inputs.is_empty() {
            self.bookmarks.message = Some("Submit or undo your queued orders first.".into());
            return;
        }
        if let Err(error) = self.apply_bookmark(action) {
            self.bookmarks.message = Some(error.to_string());
        }
    }

    fn apply_bookmark(&mut self, action: Action) -> Result<()> {
        let state = self
            .state
            .as_mut()
            .filter(|s| enabled(s))
            .ok_or("Match unavailable")?;
        let i = self.bookmarks.active;
        let slot = &mut self.bookmarks.slots[i];
        match action {
            Action::Save => {
                let bytes = state.game.save();
                if bytes.len() > MAX_SAVE {
                    return Err("Checkpoint exceeds the save size limit".into());
                }
                let tick = state.game.world().tick();
                *slot = Some(Bookmark {
                    tick,
                    bytes,
                    remaining: state.remaining,
                    camera: self.camera,
                    headings: self.headings.clone(),
                    selected: self.selected.clone(),
                    groups: self.groups.clone(),
                });
                self.bookmarks.message = Some(format!("Saved slot {} at tick {tick}.", i + 1));
            }
            Action::Load => {
                let b = slot.as_ref().ok_or("This slot is empty.")?;
                let mut game = Session::restore(state.game.world().land().clone(), &b.bytes)?;
                game.capture_frames();
                state.game = game;
                #[cfg(feature = "sound")]
                self.sound_gate.reset(state.game.world().tick());
                self.results_hidden = false;
                state.remaining = b.remaining;
                self.camera = b.camera;
                self.headings.clone_from(&b.headings);
                self.phase = 1.;
                self.selected.clone_from(&b.selected);
                self.groups.clone_from(&b.groups);
                self.placing = None;
                self.orbital = None;
                self.undo.clear();
                self.running = false;
                self.next = presentation_time() + self.frame_time();
                self.close_bookmarks();
            }
        }
        Ok(())
    }

    pub(in crate::display) fn bookmark_key(&mut self, key: KeyCode) -> Result<()> {
        if self.bookmarks.open && matches!(key, KeyCode::Escape | KeyCode::F6) {
            self.close_bookmarks();
            return Ok(());
        }
        if self.bookmarks.pending.is_some() {
            return Ok(());
        }
        match key {
            KeyCode::F6 => self.open_bookmarks(None),
            KeyCode::F5 => self.open_bookmarks(Some(Action::Save)),
            KeyCode::F9 => self.open_bookmarks(Some(Action::Load)),
            _ => {
                if let Some(i) = [KeyCode::Digit1, KeyCode::Digit2, KeyCode::Digit3]
                    .iter()
                    .position(|k| *k == key)
                {
                    self.bookmarks.active = i;
                    self.bookmarks.message = None;
                }
                Ok(())
            }
        }
    }

    pub(in crate::display) fn bookmark_click(
        &mut self,
        c: &Canvas,
        cursor: [f32; 2],
        button: MouseButton,
    ) -> Result<bool> {
        if !self.bookmarks.open {
            if c.dock.is_none()
                && button == MouseButton::Left
                && let Some(state) = &self.state
                && enabled(state)
                && contains(launcher(state), cursor)
            {
                self.open_bookmarks(None)?;
                return Ok(true);
            }
            return Ok(false);
        }
        if button == MouseButton::Left {
            if contains(close_button(c), cursor) {
                self.close_bookmarks();
            } else if self.bookmarks.pending.is_none()
                && let Some(i) = (0..COUNT).find(|&i| contains(row(c, i), cursor))
            {
                self.bookmarks.active = i;
                self.bookmarks.message = None;
                if let Some((action, _)) = actions(c, i)
                    .into_iter()
                    .find(|(_, rect)| contains(*rect, cursor))
                {
                    self.open_bookmarks(Some(action))?;
                }
            }
        }
        Ok(true)
    }

    pub(super) fn draw_bookmarks(&self, c: &mut Canvas, state: &Match) {
        if !enabled(state) {
            return;
        }
        // The installed dock has its own launcher in the game menu.
        if c.interface.is_none() {
            let [x, y, w, h] = launcher(state);
            c.rect(x, y, w, h, BUTTON);
            c.text(x + 6., y + (h - 9.) * 0.5, "BOOKMARKS", 1.1, ACCENT);
        }
        let b = &self.bookmarks;
        if !b.open {
            return;
        }
        let start = c.vertices.len();
        c.rect(0., 0., c.w, c.h, INK);
        for vertex in &mut c.vertices[start..] {
            vertex.color[3] = 0.72;
        }
        let message = if self.frame_index < TICKS_PER_TURN {
            "Waiting for the end of the turn..."
        } else {
            b.message
                .as_deref()
                .unwrap_or("Paused. Choose a slot or close to return.")
        };
        if c.interface.is_some() {
            self.skinned_bookmarks(c, message);
            return;
        }
        let [x, y] = origin(c);
        c.rect(x - 2., y - 2., WIDTH + 4., HEIGHT + 4., 0x426474);
        c.rect(x, y, WIDTH, HEIGHT, INK);
        c.rect(x, y, WIDTH, 3., ACCENT);
        c.text(x + 24., y + 25., "BOOKMARKS", 2.25, PAPER);
        c.text(
            x + 24.,
            y + 59.,
            "Stored in memory until this window closes.",
            1.26,
            MUTED,
        );
        let [cx, cy, cw, ch] = close_button(c);
        c.rect(cx, cy, cw, ch, BUTTON);
        c.text(cx + 10., cy + 10., "ESC CLOSE", 1.28, PAPER);
        for (i, slot) in b.slots.iter().enumerate() {
            let [l, t, w, h] = row(c, i);
            let active = i == b.active;
            c.rect(l, t, w, h, if active { 0x213948 } else { 0x14242e });
            if active {
                c.rect(l, t, 3., h, ACCENT);
            }
            c.text(
                l + 16.,
                t + 21.,
                &format!("SLOT {}", i + 1),
                1.46,
                if active { ACCENT } else { PAPER },
            );
            if let Some(mark) = slot {
                c.text(
                    l + 126.,
                    t + 22.,
                    &format!("TICK {}", mark.tick),
                    1.28,
                    PAPER,
                );
            } else {
                c.text(l + 126., t + 22., "EMPTY", 1.28, MUTED);
            }
            for (action, [a, b, w, h]) in actions(c, i) {
                let (label, color) = match action {
                    Action::Save => ("SAVE", GOLD),
                    Action::Load => ("LOAD", if slot.is_some() { ACCENT } else { MUTED }),
                };
                c.rect(a, b, w, h, BUTTON);
                c.text(a + 26., b + 13., label, 1.5, color);
            }
        }
        c.text(
            x + 24.,
            y + 294.,
            message,
            (560. / (message.len() as f32 * 9.)).min(1.3),
            GOLD,
        );
        c.text(x + 24., y + 321., SHORTCUTS, 1.23, MUTED);
    }

    fn skinned_bookmarks(&self, c: &mut Canvas, message: &str) {
        use interface::{button, frame, heading, label};

        let cursor = self.cursor.map(|p| p / c.scale);
        let [x, y] = origin(c);
        frame(c, 0, 0, [x, y, WIDTH, HEIGHT]);
        let header = [x + 22., y + 17., WIDTH - 176., 30.];
        frame(c, 23, 0, header);
        heading(c, header, "BOOKMARKS", GOLD);
        let close = close_button(c);
        button(c, close, cursor, "ESC  CLOSE", false);
        let line = |top| [x + 22., y + top, WIDTH - 44., 24.];
        label(
            c,
            line(54.),
            "Bookmarks last until you leave this match.",
            PAPER,
        );

        // The close button remains active while the current turn finishes.
        let b = &self.bookmarks;
        let cursor = if b.pending.is_some() {
            [-1.; 2]
        } else {
            cursor
        };
        for (i, slot) in b.slots.iter().enumerate() {
            let rect @ [left, top, _, h] = row(c, i);
            frame(c, 35, 0, rect);
            let active = i == b.active;
            let highlight = active || contains(rect, cursor);
            let title = [left + 10., top + 9., 100., h - 18.];
            frame(c, 3, if active { 4 } else { 0 }, title);
            label(
                c,
                title,
                &format!("SLOT {}", i + 1),
                if highlight { GOLD } else { PAPER },
            );
            let status = [left + 118., top + 9., 204., h - 18.];
            if let Some(mark) = slot {
                label(c, status, &format!("TICK {}", mark.tick), PAPER);
            } else {
                label(c, status, "EMPTY", MUTED);
            }
            let [(_, save), (_, load)] = actions(c, i);
            button(c, save, cursor, "SAVE", false);
            // Empty slots still explain why loading failed when clicked.
            if slot.is_some() || contains(load, cursor) {
                button(c, load, cursor, "LOAD", false);
            } else {
                frame(c, 3, 0, load);
                label(c, load, "LOAD", MUTED);
            }
        }
        label(c, line(285.), message, GOLD);
        label(c, line(311.), SHORTCUTS, PAPER);
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::display::{ElementState, PhysicalSize, Speed, tests::client};
    use moon2510::world::Command;
    use std::time::Duration;

    fn saved(app: &App) -> Vec<u8> {
        app.state.as_ref().unwrap().game.save()
    }

    fn click(
        app: &mut App,
        c: &Canvas,
        size: PhysicalSize<u32>,
        [x, y, w, h]: [f32; 4],
    ) -> Result<()> {
        app.cursor = [(x + w / 2.) * c.scale, (y + h / 2.) * c.scale];
        app.select_button(size, ElementState::Pressed)?;
        app.select_button(size, ElementState::Released)
    }

    #[test]
    fn panel_digits_take_priority_and_restore_local_control_groups() -> Result<()> {
        let mut app = client();
        let unit = app.single().unwrap();
        app.assign_group = true;
        app.key(KeyCode::Digit1)?;
        app.key(KeyCode::F5)?;
        app.key(KeyCode::Digit2)?;
        assert_eq!(app.bookmarks.active, 1);
        assert!(app.groups[2].is_empty());
        app.key(KeyCode::Digit1)?;
        app.key(KeyCode::Escape)?;
        app.selected.clear();
        app.key(KeyCode::Digit1)?;
        assert!(app.groups[1].is_empty());
        app.assign_group = false;
        app.key(KeyCode::F9)?;
        app.selected.clear();
        app.key(KeyCode::Digit1)?;
        assert_eq!(app.single(), Some(unit));
        Ok(())
    }

    #[test]
    fn quick_keys_wait_for_confirmed_frames_and_restore_the_same_next_turn() -> Result<()> {
        let mut app = client();
        app.model = Some(Default::default());
        let unit = app.single().unwrap();
        app.inputs.push(Command::Move {
            unit,
            to: moon2510::world::Pos { x: 16, y: 8 },
        });
        app.set_speed(Speed::Turbo);
        app.running = true;
        app.submit()?;
        app.camera.zoom = 1.25;
        let selection = app.selected.clone();
        let before = saved(&app);
        let remaining = app.state.as_ref().unwrap().remaining;
        app.key(KeyCode::F5)?;
        assert!(app.bookmarks.open && !app.running);
        assert!(app.bookmarks.slots[0].is_none());
        app.present(app.next + Duration::from_secs(1))?;
        let slot = app.bookmarks.slots[0].as_ref().unwrap();
        assert_eq!(slot.tick, TICKS_PER_TURN as u64);
        assert_eq!(slot.bytes, before);
        let facing = app.headings.get(unit);
        app.key(KeyCode::Escape)?;
        app.camera.zoom = 2.;
        app.selected.clear();
        app.submit()?;
        let expected = saved(&app);
        assert_ne!(facing, app.headings.get(unit));
        assert_ne!(expected, before);
        app.key(KeyCode::F9)?;
        assert_eq!(saved(&app), expected);
        app.present(app.next + Duration::from_secs(1))?;
        assert!(!app.running && !app.bookmarks.open);
        assert_eq!(app.frame_index, TICKS_PER_TURN);
        assert_eq!(saved(&app), before);
        assert_eq!(app.state.as_ref().unwrap().remaining, remaining);
        assert_eq!(app.camera.zoom, 1.25);
        assert_eq!(facing, app.headings.get(unit));
        assert_eq!(app.selected, selection);
        app.submit()?;
        assert_eq!(saved(&app), expected);
        let state = app.state.as_ref().unwrap();
        assert_eq!(app.visible_world(state).tick(), TICKS_PER_TURN as u64 + 1);
        Ok(())
    }

    #[test]
    fn launcher_clears_clock_production_and_status() -> Result<()> {
        let mut state = client().state.unwrap();
        for game in [
            client().state.unwrap().game,
            crate::terminal::team_fixture()?,
            moon2510::skirmish::builders(2, 12)?,
        ] {
            state.game = game;
            let [x, y, w, h] = launcher(&state);
            let pause =
                super::super::production_pause_box(state.game.world(), state.player).unwrap();
            assert!(x > 793. + 128. && x + w < 1038.);
            assert!(y + h < pause[1]);
        }
        Ok(())
    }

    #[test]
    fn mouse_slots_do_not_pass_input_to_the_world() -> Result<()> {
        let mut app = client();
        let size = PhysicalSize::new(800, 500);
        let c = Canvas::new(size.width, size.height);
        let button = launcher(app.state.as_ref().unwrap());
        let zoom = app.camera.zoom;
        let focus = app.camera.focus;
        let chosen = app.selected.clone();
        let mut checkpoints = Vec::new();
        for i in 0..COUNT {
            checkpoints.push(saved(&app));
            click(&mut app, &c, size, button)?;
            assert!(app.bookmarks.open);
            click(&mut app, &c, size, actions(&c, i)[0].1)?;
            assert_eq!(app.bookmarks.active, i);
            let mut overlay = Canvas::new(size.width, size.height);
            app.draw_bookmarks(&mut overlay, app.state.as_ref().unwrap());
            assert!(
                overlay
                    .vertices
                    .iter()
                    .all(|v| v.pos.iter().all(|x| x.abs() <= 1.))
            );
            app.cursor = [140., 230.];
            app.select_button(size, ElementState::Pressed)?;
            app.select_button(size, ElementState::Released)?;
            app.click(size, MouseButton::Right)?;
            app.scroll(size, 2.);
            app.key(KeyCode::ArrowLeft)?;
            app.key(KeyCode::Enter)?;
            app.submit()?;
            assert_eq!(saved(&app), checkpoints[i]);
            assert!(app.drag_start.is_none() && app.inputs.is_empty() && !app.running);
            assert_eq!(app.selected, chosen);
            assert_eq!(app.camera.zoom, zoom);
            assert_eq!(app.camera.focus, focus);
            click(&mut app, &c, size, close_button(&c))?;
            app.submit()?;
            app.show_frame(TICKS_PER_TURN);
        }
        for (i, expected) in checkpoints.iter().enumerate().rev() {
            click(&mut app, &c, size, button)?;
            click(&mut app, &c, size, actions(&c, i)[1].1)?;
            assert!(!app.bookmarks.open && !app.running);
            assert_eq!(&saved(&app), expected);
        }
        Ok(())
    }

    #[test]
    #[ignore = "requires MOON_WD"]
    fn installed_bookmark_panel_keeps_the_original_slot_targets() -> Result<()> {
        let data = crate::archive(std::env::var("MOON_WD")?)?;
        for scheme in ["EDsolid", "LC", "UCSsolid"] {
            let mut app = client();
            app.interface = Some(std::sync::Arc::new(interface::Interface::load(
                &data, scheme,
            )?));
            let size = PhysicalSize::new(1920, 1080);
            let mut c = Canvas::new(size.width, size.height);
            app.configure_dock(&mut c);
            app.key(KeyCode::F6)?;
            let before = saved(&app);
            let [(_, save), (_, load)] = actions(&c, 2);
            click(&mut app, &c, size, save)?;
            assert_eq!(app.bookmarks.active, 2);
            assert!(app.bookmarks.slots[2].is_some());
            app.draw_bookmarks(&mut c, app.state.as_ref().unwrap());
            assert!(c.vertices.iter().any(|v| v.uv[1] >= 2.));
            let [x, y] = origin(&c);
            // The dimming quad covers the screen. The rest, including
            // every action, stays within the panel at any display scale.
            for v in &c.vertices[6..] {
                let u = (v.pos[0] + 1.) * c.w * 0.5;
                let v = (1. - v.pos[1]) * c.h * 0.5;
                assert!((x - 0.01..=x + WIDTH + 0.01).contains(&u));
                assert!((y - 0.01..=y + HEIGHT + 0.01).contains(&v));
            }
            click(&mut app, &c, size, load)?;
            assert!(!app.bookmarks.open);
            assert_eq!(saved(&app), before);
        }
        Ok(())
    }

    #[test]
    fn empty_corrupt_or_busy_slots_preserve_live_state_and_orders() -> Result<()> {
        let mut app = client();
        let before = saved(&app);
        app.key(KeyCode::F9)?;
        assert!(app.bookmarks.message.as_ref().unwrap().contains("empty"));
        app.key(KeyCode::Digit3)?;
        app.key(KeyCode::F5)?;
        app.key(KeyCode::F6)?;
        let unit = app.single().unwrap();
        let command = Command::Stop { unit };
        app.queue(&[command])?;
        for key in [KeyCode::F5, KeyCode::F9] {
            app.key(key)?;
            assert!(app.bookmarks.message.as_ref().unwrap().contains("queued"));
            assert_eq!(app.inputs, [command]);
        }
        app.key(KeyCode::Escape)?;
        app.key(KeyCode::Backspace)?;
        assert!(app.inputs.is_empty());
        app.bookmarks.slots[2].as_mut().unwrap().bytes[0] ^= 1;
        app.key(KeyCode::F9)?;
        assert!(app.bookmarks.open && app.bookmarks.message.is_some());
        assert_eq!(saved(&app), before);
        Ok(())
    }
}
