//! Match-local presentation options. Leave the player's profile and queued
//! commands untouched, including when a network turn is in flight.
use super::{App, Canvas, GOLD, KeyCode, Result, TEXT, button, frame, heading, inside, label};
use crate::display::scene::MUTED;
use moon2510::mission::Layer;

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
enum Setting {
    Camera,
    Models,
    Map,
    Panel,
    Orders,
    Health,
    Tips,
    Cursor,
    Edge,
    Compass,
    #[cfg(feature = "sound")]
    Volume,
    Back,
}

const ROWS: &[Setting] = &[
    Setting::Camera,
    Setting::Models,
    Setting::Map,
    Setting::Panel,
    Setting::Orders,
    Setting::Health,
    Setting::Tips,
    Setting::Cursor,
    Setting::Edge,
    Setting::Compass,
    #[cfg(feature = "sound")]
    Setting::Volume,
    Setting::Back,
];
const STEP: f32 = 46.;

fn row(c: &Canvas, i: usize) -> [f32; 4] {
    let top = (c.h - ROWS.len() as f32 * STEP) * 0.5 + 12.;
    [c.w * 0.5 - 270., top + i as f32 * STEP, 540., STEP - 4.]
}

/// Where the hidden window check clicks the minimap row and the way back.
pub(in crate::display) fn check_points(c: &Canvas) -> [[f32; 2]; 2] {
    [Setting::Map, Setting::Back].map(|setting| {
        let i = ROWS.iter().position(|&s| s == setting).unwrap_or_default();
        let [x, y, w, h] = row(c, i);
        [x + 0.5 * w, y + 0.5 * h]
    })
}

#[cfg(feature = "sound")]
fn volume_buttons([x, y, w, h]: [f32; 4]) -> [[f32; 4]; 2] {
    [[x + w * 0.5, y, 60., h], [x + w - 60., y, 60., h]]
}

#[cfg(feature = "sound")]
fn adjust(percent: u8, increase: bool) -> u8 {
    if increase {
        percent.saturating_add(10).min(100)
    } else {
        percent.saturating_sub(10)
    }
}

impl App {
    fn option_enabled(&self, setting: Setting) -> bool {
        match setting {
            Setting::Camera => self.camera.layer == Layer::Surface,
            Setting::Models => self.model.is_some(),
            #[cfg(feature = "sound")]
            Setting::Volume => self.sound_dir.is_some() || self.sound.is_some(),
            _ => true,
        }
    }

    fn option_text(&self, setting: Setting) -> (&'static str, &'static str) {
        let toggle = |on| if on { "On" } else { "Off" };
        match setting {
            Setting::Camera => (
                "Camera view",
                if self.camera.layer == Layer::Tunnel {
                    "Overhead in tunnels"
                } else if self.camera.perspective {
                    "Perspective"
                } else {
                    "Overhead"
                },
            ),
            Setting::Models => (
                "Units",
                if self.model.is_none() {
                    "No models loaded"
                } else if self.symbols_only {
                    "Symbols"
                } else {
                    "Models"
                },
            ),
            Setting::Map => ("Minimap", toggle(self.dock.map)),
            Setting::Panel => ("Selection panel", toggle(self.dock.panel)),
            Setting::Orders => ("Order markers", self.order_display.label()),
            Setting::Health => ("Health and shields", self.health_bars.label()),
            Setting::Tips => ("Command hints", toggle(!self.dock.no_tips)),
            Setting::Cursor => (
                "Pointer",
                if self.dock.system_cursor {
                    "System"
                } else {
                    "Game"
                },
            ),
            Setting::Edge => ("Edge scrolling", toggle(self.edge.enabled)),
            Setting::Compass => ("Compass", toggle(!self.dock.hide_compass)),
            #[cfg(feature = "sound")]
            Setting::Volume => ("Sound effects", "No sound files"),
            Setting::Back => ("Esc   Back", ""),
        }
    }

    pub(in crate::display) fn draw_options(&self, c: &mut Canvas, cursor: [f32; 2]) {
        let Some(focus) = self.options else { return };
        let start = c.vertices.len();
        c.rect(0., 0., c.w, c.h, 0x060a10);
        for v in &mut c.vertices[start..] {
            v.color[3] = 0.62;
        }
        let [x, y, w, _] = row(c, 0);
        let bottom = y + ROWS.len() as f32 * STEP;
        frame(c, 0, 0, [x - 24., y - 90., w + 48., bottom - y + 156.]);
        let title = [x, y - 74., w, 38.];
        frame(c, 23, 0, title);
        heading(c, title, "Match options", GOLD);
        label(
            c,
            [x, y - 34., w, 30.],
            "Changes apply to this window only.",
            TEXT,
        );
        for (i, &setting) in ROWS.iter().enumerate() {
            let rect = row(c, i);
            let [x, y, w, h] = rect;
            let (name, value) = self.option_text(setting);
            let active = i == focus;
            if setting == Setting::Back {
                button(c, rect, cursor, name, active);
                continue;
            }
            let enabled = self.option_enabled(setting);
            let color = if !enabled {
                MUTED
            } else if active || inside(rect, cursor) {
                GOLD
            } else {
                TEXT
            };
            #[cfg(feature = "sound")]
            if setting == Setting::Volume && enabled {
                let volume = self.sound.as_ref().map_or(0, |sound| sound.volume());
                frame(c, 35, 0, rect);
                label(c, [x + 8., y, w * 0.5 - 16., h], name, color);
                let [minus, plus] = volume_buttons(rect);
                button(c, minus, cursor, "-", false);
                button(c, plus, cursor, "+", false);
                label(
                    c,
                    [minus[0] + 60., y, w * 0.5 - 120., h],
                    &format!("{volume}%"),
                    color,
                );
                continue;
            }
            if enabled {
                button(c, rect, cursor, "", active);
            } else {
                frame(c, 35, 0, rect);
                if active {
                    c.rect(x + 6., y + 6., 3., h - 12., GOLD);
                }
            }
            label(c, [x + 8., y, w * 0.5 - 16., h], name, color);
            label(c, [x + w * 0.5 + 8., y, w * 0.5 - 16., h], value, color);
        }
        let footer = [x, bottom + 5., w, 37.];
        if let Some(notice) = &self.notice {
            let text: String = notice
                .chars()
                .take(60)
                .map(|ch| if ch.is_control() { ' ' } else { ch })
                .collect();
            label(c, footer, &text, GOLD);
        } else {
            label(
                c,
                footer,
                "Up / Down selects. Left / Right changes a value.",
                TEXT,
            );
        }
    }

    fn change_option(&mut self, setting: Setting, _forward: bool) -> Result<()> {
        if !self.option_enabled(setting) {
            return Ok(());
        }
        self.grab = None;
        self.drag_start = None;
        self.panning_map = false;
        self.clicks = Default::default();
        self.edge.reset();
        self.edge_wake = None;
        match setting {
            Setting::Camera => self.key(KeyCode::Backquote)?,
            Setting::Models => self.key(KeyCode::F10)?,
            Setting::Map => self.dock.map = !self.dock.map,
            Setting::Panel => self.dock.panel = !self.dock.panel,
            Setting::Orders => self.order_display.cycle(_forward),
            Setting::Health => self.health_bars.cycle(_forward),
            Setting::Tips => self.dock.no_tips = !self.dock.no_tips,
            Setting::Cursor => self.dock.system_cursor = !self.dock.system_cursor,
            Setting::Edge => self.edge.enabled = !self.edge.enabled,
            Setting::Compass => self.dock.hide_compass = !self.dock.hide_compass,
            #[cfg(feature = "sound")]
            Setting::Volume => {
                let volume = self.sound.as_ref().map_or(0, |sound| sound.volume());
                self.set_effect_volume(adjust(volume, _forward))?;
            }
            Setting::Back => self.close_options(),
        }
        Ok(())
    }

    pub(in crate::display) fn options_click(&mut self, c: &Canvas, cursor: [f32; 2]) -> Result<()> {
        if self.options.is_none() {
            return Ok(());
        }
        for (i, &setting) in ROWS.iter().enumerate() {
            let rect = row(c, i);
            if !inside(rect, cursor) {
                continue;
            }
            self.options = Some(i);
            #[cfg(feature = "sound")]
            if setting == Setting::Volume {
                let [minus, plus] = volume_buttons(rect);
                if inside(minus, cursor) || inside(plus, cursor) {
                    self.change_option(setting, inside(plus, cursor))?;
                }
                return Ok(());
            }
            return self.change_option(setting, true);
        }
        Ok(())
    }

    pub(in crate::display) fn options_key(&mut self, key: KeyCode) -> Result<()> {
        use KeyCode::*;
        let Some(i) = self.options else { return Ok(()) };
        let n = ROWS.len();
        let i = i.min(n - 1);
        let setting = ROWS[i];
        match key {
            Escape => self.close_options(),
            ArrowUp => self.options = Some((i + n - 1) % n),
            ArrowDown | Tab => self.options = Some((i + 1) % n),
            Home => self.options = Some(0),
            End => self.options = Some(n - 1),
            Enter | NumpadEnter | Space => self.change_option(setting, true)?,
            ArrowLeft | ArrowRight if setting != Setting::Back => {
                self.change_option(setting, key == ArrowRight)?
            }
            #[cfg(feature = "sound")]
            Minus | NumpadSubtract | Equal | NumpadAdd if setting == Setting::Volume => {
                self.change_option(setting, matches!(key, Equal | NumpadAdd))?;
            }
            _ => {}
        }
        Ok(())
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::display::tests::client;
    use KeyCode::*;
    use moon2510::world::Command;

    fn index(setting: Setting) -> usize {
        ROWS.iter().position(|&s| s == setting).unwrap()
    }

    fn center([x, y, w, h]: [f32; 4]) -> [f32; 2] {
        [x + 0.5 * w, y + 0.5 * h]
    }

    #[test]
    fn keyboard_changes_are_local_and_keep_the_current_orders() -> Result<()> {
        let mut app = client();
        let selected = app.selected.clone();
        let unit = app.single().unwrap();
        app.inputs.push(Command::Stop { unit });
        let before = app.state.as_ref().unwrap().game.save();
        let perspective = app.camera.perspective;
        app.open_options();
        app.grab = Some(crate::display::Grab::Pan(Layer::Surface, [2., 3.]));
        app.drag_start = Some([250., 300.]);
        app.panning_map = true;
        app.options_key(ArrowRight)?;
        assert_ne!(app.camera.perspective, perspective);
        assert!(app.grab.is_none() && app.drag_start.is_none() && !app.panning_map);
        app.options_key(ArrowLeft)?;
        assert_eq!(app.camera.perspective, perspective);
        app.options_key(Tab)?;
        assert_eq!(app.options, Some(index(Setting::Models)));
        let symbols = app.symbols_only;
        app.options_key(Space)?;
        assert!(app.model.is_none());
        assert_eq!(app.symbols_only, symbols);
        app.options_key(ArrowDown)?;
        app.options_key(Enter)?;
        assert!(!app.dock.map);
        app.camera.layer = Layer::Tunnel;
        app.options_key(Home)?;
        app.options_key(Enter)?;
        assert_eq!(app.camera.perspective, perspective);
        app.options_key(ArrowUp)?;
        assert_eq!(app.options, Some(index(Setting::Back)));
        app.options_key(NumpadEnter)?;
        assert!(app.options.is_none() && app.dock.menu);
        assert_eq!(app.selected, selected);
        assert_eq!(app.inputs, [Command::Stop { unit }]);
        assert_eq!(app.state.as_ref().unwrap().game.save(), before);
        Ok(())
    }

    #[test]
    fn logical_hits_follow_the_visible_rows_on_scaled_windows() -> Result<()> {
        for (width, height) in [(600, 370), (1920, 1080), (900, 1400)] {
            let mut c = Canvas::new(width, height);
            let mut app = client();
            app.open_options();
            let click =
                |app: &mut App, setting| app.options_click(&c, center(row(&c, index(setting))));
            app.options_click(&c, [0., 0.])?;
            assert_eq!(app.options, Some(0));
            for setting in [
                Setting::Panel,
                Setting::Orders,
                Setting::Health,
                Setting::Tips,
                Setting::Cursor,
                Setting::Edge,
                Setting::Compass,
            ] {
                click(&mut app, setting)?;
                assert_eq!(app.options, Some(index(setting)));
            }
            assert!(!app.dock.panel && app.dock.no_tips);
            assert_eq!(app.order_display, crate::display::scene::OrderDisplay::All);
            assert_eq!(app.health_bars, crate::display::art::HealthBars::Damaged);
            app.options = Some(index(Setting::Health));
            app.options_key(ArrowLeft)?;
            assert_eq!(app.health_bars, crate::display::art::HealthBars::Context);
            app.options_key(ArrowLeft)?;
            assert_eq!(app.health_bars, crate::display::art::HealthBars::Hidden);
            assert!(app.dock.system_cursor && app.edge.enabled && app.dock.hide_compass);
            app.notice = Some("Device unavailable\n".repeat(16));
            app.draw_options(&mut c, [0., 0.]);
            assert!(c.vertices[..6].iter().all(|v| v.color[3] == 0.62));
            assert!(
                c.vertices[6..]
                    .iter()
                    .all(|v| v.pos.iter().all(|n| n.abs() < 1.))
            );
            app.options_click(&c, center(row(&c, index(Setting::Back))))?;
            assert!(app.options.is_none() && app.dock.menu);
            assert!(app.inputs.is_empty());
        }
        Ok(())
    }

    #[cfg(feature = "sound")]
    #[test]
    fn volume_has_separate_targets_and_stops_at_both_limits() -> Result<()> {
        assert_eq!(adjust(0, false), 0);
        assert_eq!(adjust(10, false), 0);
        assert_eq!(adjust(0, true), 10);
        assert_eq!(adjust(98, true), 100);
        let c = Canvas::new(1920, 1080);
        let mut app = client();
        app.open_options();
        let i = index(Setting::Volume);
        let [minus, plus] = volume_buttons(row(&c, i));
        assert!(!inside(minus, center(plus)));
        for rect in [minus, plus] {
            app.options_click(&c, center(rect))?;
            assert_eq!(app.options, Some(i));
            assert!(app.sound.is_none());
        }
        Ok(())
    }
}
