//! Only the local presentation changes here. Start rules are still
//! validated when the player enters setup.
use super::{App, Canvas, Home, Preferences, STYLES, Screen, button, frame, interface, label};

// Even with sound and profile saving enabled, keep the hint above the
// bottom error banner at the minimum logical height of 740 pixels.
const ROW_STEP: f32 = 32.;

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
enum Setting {
    Start,
    Scheme,
    Rotation,
    View,
    Units,
    Map,
    Panel,
    Tips,
    Cursor,
    EdgeScroll,
    #[cfg(feature = "sound")]
    Sound,
    Compass,
    Orders,
    Health,
    Save,
    Back,
}

impl Preferences {
    pub(super) fn apply_display(&self, app: &mut App) {
        if self.overhead {
            app.camera.perspective = false;
        }
        app.symbols_only = self.symbols;
        app.dock.map = !self.hide_map;
        app.dock.panel = !self.hide_panel;
        app.dock.no_tips = self.no_tips;
        app.dock.system_cursor = self.system_cursor;
        app.edge.enabled = self.edge_scroll;
        app.dock.hide_compass = self.hide_compass;
        app.order_display = self.order_display;
        app.health_bars = self.health_bars;
    }

    pub(super) fn rect(c: &Canvas, i: usize) -> [f32; 4] {
        [
            c.w * 0.5 - 300.,
            c.h * 0.5 - 290. + i as f32 * ROW_STEP,
            600.,
            ROW_STEP - 4.,
        ]
    }

    fn frame_and_hint(c: &Canvas, rows: usize) -> [[f32; 4]; 2] {
        let [x, y, w, _] = Self::rect(c, 0);
        let h = rows as f32 * ROW_STEP;
        [
            [x - 22., y - 64., w + 44., h + 120.],
            [x, y + h + 4., w, 30.],
        ]
    }

    fn describe(&self, row: Setting) -> (&'static str, String) {
        let toggle = |on| if on { "On" } else { "Off" };
        let (name, value) = match row {
            Setting::Start => (
                "Skirmish start",
                if self.builders {
                    "Builders"
                } else {
                    "Map placements"
                },
            ),
            Setting::Scheme => ("Interface", STYLES[self.style]),
            Setting::Rotation => return ("Camera heading", format!("{} degrees", self.yaw)),
            Setting::View => (
                "Camera view",
                if self.overhead {
                    "Overhead"
                } else {
                    "Perspective"
                },
            ),
            Setting::Units => ("Units", if self.symbols { "Symbols" } else { "Models" }),
            Setting::Map => ("Minimap", toggle(!self.hide_map)),
            Setting::Panel => ("Selection panel", toggle(!self.hide_panel)),
            Setting::Tips => ("Command hints", toggle(!self.no_tips)),
            Setting::Cursor => (
                "Pointer",
                if self.system_cursor { "System" } else { "Game" },
            ),
            Setting::EdgeScroll => ("Edge scrolling", toggle(self.edge_scroll)),
            #[cfg(feature = "sound")]
            Setting::Sound => ("Sound effects", toggle(self.sound)),
            Setting::Compass => ("Compass", toggle(!self.hide_compass)),
            Setting::Orders => ("Order markers", self.order_display.label()),
            Setting::Health => ("Health and shields", self.health_bars.label()),
            Setting::Save | Setting::Back => unreachable!("actions have no value"),
        };
        (name, value.to_owned())
    }

    fn change(&mut self, row: Setting, forward: bool) {
        let step = |n| if forward { 1 } else { n - 1 };
        match row {
            Setting::Start => self.builders = !self.builders,
            Setting::Scheme => self.style = (self.style + step(STYLES.len())) % STYLES.len(),
            Setting::Rotation => self.yaw = (self.yaw + if forward { 30 } else { 330 }) % 360,
            Setting::View => self.overhead = !self.overhead,
            Setting::Units => self.symbols = !self.symbols,
            Setting::Map => self.hide_map = !self.hide_map,
            Setting::Panel => self.hide_panel = !self.hide_panel,
            Setting::Tips => self.no_tips = !self.no_tips,
            Setting::Cursor => self.system_cursor = !self.system_cursor,
            Setting::EdgeScroll => self.edge_scroll = !self.edge_scroll,
            #[cfg(feature = "sound")]
            Setting::Sound => self.sound = !self.sound,
            Setting::Compass => self.hide_compass = !self.hide_compass,
            Setting::Orders => self.order_display.cycle(forward),
            Setting::Health => self.health_bars.cycle(forward),
            Setting::Save | Setting::Back => unreachable!("actions have no value"),
        }
    }
}

impl Home {
    fn settings_rows(&self) -> impl Iterator<Item = Setting> {
        use Setting::*;
        [
            Start,
            Scheme,
            Rotation,
            View,
            Units,
            Map,
            Panel,
            Tips,
            Cursor,
            EdgeScroll,
            #[cfg(feature = "sound")]
            Sound,
            Compass,
            Orders,
            Health,
        ]
        .into_iter()
        .chain((!self.name.is_empty()).then_some(Save))
        .chain([Back])
    }

    pub(super) fn is_setting_action(&self, i: usize) -> bool {
        matches!(
            self.settings_rows().nth(i),
            Some(Setting::Save | Setting::Back)
        )
    }

    pub(super) fn settings_count(&self) -> usize {
        self.settings_rows().count()
    }

    pub(super) fn settings(&mut self, i: usize, forward: bool) {
        let row = self.settings_rows().nth(i);
        let Some(row) = row else { return };
        self.screen = Screen::Settings(i);
        match row {
            Setting::Back => self.back(),
            Setting::Save => {
                let saved = match &mut self.profiles {
                    Ok(profiles) => profiles
                        .save(&self.name, &self.prefs)
                        .map_err(|e| e.to_string()),
                    Err(e) => Err(e.to_string()),
                };
                match saved {
                    Ok(()) => self.back(),
                    Err(error) => self.error = Some(error),
                }
            }
            _ => {
                self.prefs.change(row, forward);
                if row == Setting::Scheme {
                    self.theme(0);
                }
            }
        }
    }

    pub(super) fn draw_settings(&self, c: &mut Canvas, focus: usize) {
        let [x, y, w, _] = Preferences::rect(c, 0);
        let [panel, footer] = Preferences::frame_and_hint(c, self.settings_count());
        frame(c, 0, 0, panel);
        interface::heading(c, [x, y - 52., w, 40.], "Settings", 0xffd066);
        for (i, row) in self.settings_rows().enumerate() {
            let rect = Preferences::rect(c, i);
            let [x, y, w, h] = rect;
            let cursor = [f32::NAN; 2];
            match row {
                Setting::Back => {
                    button(c, rect, cursor, "ESC   BACK", i == focus);
                }
                Setting::Save => {
                    button(
                        c,
                        rect,
                        cursor,
                        &format!("F5   SAVE FOR {}", self.name),
                        i == focus,
                    );
                }
                _ => {
                    let (name, value) = self.prefs.describe(row);
                    let hover = button(c, rect, cursor, "", i == focus);
                    let color = if i == focus || hover {
                        0xffd066
                    } else {
                        0xfff3ce
                    };
                    label(c, [x + 8., y, w * 0.5 - 16., h], name, color);
                    label(c, [x + w * 0.5 + 8., y, w * 0.5 - 16., h], &value, color);
                }
            }
        }
        let hint = if self.name.is_empty() {
            "Choose Save & play in the player dialog to remember changes."
        } else {
            "Left / Right changes the value. F5 saves this profile."
        };
        label(c, footer, hint, 0xfff3ce);
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::display::{art::HealthBars, scene::OrderDisplay, tests::client};

    #[test]
    fn display_preferences_are_local_and_reversible() {
        let mut app = client();
        let before = app.state.as_ref().unwrap().game.save();
        let mut p = Preferences::default();
        assert!(!p.edge_scroll);
        for setting in [
            Setting::Rotation,
            Setting::Scheme,
            Setting::Units,
            Setting::View,
            Setting::Map,
            Setting::Panel,
            Setting::Tips,
            Setting::Cursor,
            Setting::EdgeScroll,
        ] {
            p.change(setting, false);
        }
        assert_eq!((p.style, p.yaw), (3, 330));
        app.camera.perspective = true;
        p.apply_display(&mut app);
        assert!(!app.camera.perspective && app.symbols_only);
        assert!(!app.dock.map && !app.dock.panel && app.dock.no_tips && app.dock.system_cursor);
        assert!(app.edge.enabled);
        p.change(Setting::EdgeScroll, true);
        p.apply_display(&mut app);
        assert!(!app.edge.enabled);
        assert_eq!(before, app.state.as_ref().unwrap().game.save());
        p.change(Setting::Rotation, true);
        p.change(Setting::Scheme, true);
        assert_eq!((p.style, p.yaw), (0, 0));
    }

    #[test]
    fn compass_orders_and_health_use_match_labels_and_cycle_both_ways() {
        let mut app = client();
        let before = app.state.as_ref().unwrap().game.save();
        let mut p = Preferences::default();
        assert_eq!(p.describe(Setting::Compass), ("Compass", "On".into()));
        p.change(Setting::Compass, true);
        p.apply_display(&mut app);
        assert!(app.dock.hide_compass);
        assert_eq!(p.describe(Setting::Compass).1, "Off");
        p.change(Setting::Compass, false);
        for orders in [
            OrderDisplay::All,
            OrderDisplay::Off,
            OrderDisplay::Selection,
        ] {
            p.change(Setting::Orders, true);
            p.apply_display(&mut app);
            assert_eq!(app.order_display, orders);
            assert_eq!(p.describe(Setting::Orders).1, orders.label());
        }
        for bars in [
            HealthBars::Hidden,
            HealthBars::Owned,
            HealthBars::Damaged,
            HealthBars::Context,
        ] {
            p.change(Setting::Health, false);
            p.apply_display(&mut app);
            assert_eq!(app.health_bars, bars);
            assert_eq!(p.describe(Setting::Health).1, bars.label());
        }
        assert!(!app.dock.hide_compass);
        assert_eq!(p, Preferences::default());
        assert_eq!(before, app.state.as_ref().unwrap().game.save());
    }

    #[test]
    fn full_settings_frame_clears_the_error_banner() {
        // Include Sound, Save and Back even when testing a graphics-only build.
        for (w, h) in [(1200, 740), (800, 500), (1920, 1080)] {
            let c = Canvas::new(w, h);
            let [[_, top, _, panel], [_, hint, _, text]] = Preferences::frame_and_hint(&c, 16);
            let [_, last, _, height] = Preferences::rect(&c, 15);
            assert!(top >= 0.);
            assert!(last + height < hint);
            assert!(hint + text <= top + panel);
            assert!(top + panel < c.h - 74.);
        }
    }
}
