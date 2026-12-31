//! Use the dock's actual hovered action, except for the read-only
//! clock and resources and the separately dispatched Space control.
use super::{
    Action, App, Canvas, KeyCode, Leave, Match, Speed, TEXT, frame, inside, label, step_rect,
    timer_rect,
};

impl App {
    pub(super) fn strip_tips_hidden(&self, c: &Canvas, cursor: [f32; 2]) -> bool {
        !inside([0., c.h - 32., c.w, 32.], cursor)
            || c.dock.is_none()
            || c.no_hud
            || self.dock.no_tips
            || self.dock.diagnostic
            || self.dock.menu
            || !matches!(self.dock.leave, Leave::Disabled | Leave::Playing)
            || self.save_dialog.is_some()
            || self.options.is_some()
            || self.rescue.is_some()
            || self.help_open
            || self.bookmarks.open
            || self.grab.is_some()
            || self.panning_map
            || self.drag_start.is_some()
            || self.replay_clean()
            || self.viewing_results()
    }

    pub(super) fn strip_hint(
        &self,
        c: &Canvas,
        state: &Match,
        cursor: [f32; 2],
        hit: Option<Action>,
    ) -> Option<&'static str> {
        if self.strip_tips_hidden(c, cursor) {
            return None;
        }

        Some(match hit {
            Some(Action::Menu) if state.peer.is_some() => "Open the menu. Network play continues.",
            Some(Action::Menu) => "Open the menu and pause local play.",
            Some(Action::Views) => "Open saved camera views for this layer.",
            Some(Action::Key(KeyCode::KeyL)) => {
                if self.camera.layer == moon2510::mission::Layer::Tunnel {
                    "L   Return to the surface."
                } else {
                    "L   Show the tunnel layer."
                }
            }
            Some(Action::Map) if self.dock.map => "Hide the minimap.",
            Some(Action::Map) => "Show the minimap.",
            Some(Action::Panel) if state.auto || state.playback.is_some() => {
                if self.dock.panel {
                    "Hide the spectator panel."
                } else {
                    "Show the spectator panel."
                }
            }
            Some(Action::Panel) if self.dock.panel => "Hide selection details and commands.",
            Some(Action::Panel) => "Show selection details and commands.",
            Some(Action::Key(KeyCode::Home)) => "Home   Center the camera on your side.",
            Some(Action::Speed(Speed::Normal)) => "Use normal game speed.",
            Some(Action::Speed(Speed::Fast)) => "Use 8 times normal game speed.",
            Some(Action::Speed(Speed::Turbo)) => "Use 64 times normal game speed.",
            Some(Action::Key(KeyCode::Comma)) => "Review the previous verified tick.",
            Some(Action::Key(KeyCode::F4)) => "F4   Show final standings.",
            Some(Action::Leave) => "Escape   Confirm leaving this match.",
            Some(Action::Key(KeyCode::Enter)) if self.running => "Enter   Pause automatic turns.",
            Some(Action::Key(KeyCode::Enter)) => "Enter   Run turns automatically.",
            None if inside(timer_rect(c), cursor) => {
                "Elapsed game time in hours, minutes and seconds."
            }
            None if inside(step_rect(c), cursor) && self.show_time_controls(state) => {
                if self.show_latest() {
                    "Space   Return to the latest verified tick."
                } else {
                    "Space   Advance one turn and pause."
                }
            }
            _ => return None,
        })
    }
}

pub(super) fn area(c: &Canvas, cursor: [f32; 2]) -> [f32; 4] {
    // A detached minimap stays in the lower left when the panel is hidden.
    let left = if c.dock.is_some_and(|d| d.map && !d.panel) {
        176.
    } else {
        8.
    };
    let w = 488.;
    let x = (cursor[0] - w * 0.5).clamp(left, c.w - w - 8.);
    let bottom = c.board_bottom();
    let groups = c.over_group_strip([x + w, bottom - 1.]);
    [x, bottom - if groups { 88. } else { 46. }, w, 42.]
}

pub(super) fn draw(c: &mut Canvas, cursor: [f32; 2], hint: &str) {
    let rect @ [x, y, w, _] = area(c, cursor);
    frame(c, 35, 0, rect);
    label(c, [x + 8., y + 6., w - 16., 30.], hint, TEXT);
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::display::{tests::client, watch_test};

    fn hover(app: &App, x: f32, y: f32) -> Option<&'static str> {
        let mut c = Canvas::new(1200, 740);
        c.dock = Some(app.dock);
        let state = app.state.as_ref().unwrap();
        let hit = app.strip(&mut c, state, [x, y]);
        app.strip_hint(&c, state, [x, y], hit)
    }

    #[test]
    fn hints_follow_button_edges_and_toggles() {
        let mut app = client();
        for (x, hint) in [
            (4., "menu"),
            (94., "Hide the minimap"),
            (164., "Hide selection"),
            (211., "camera views"),
            (258., "Home"),
            (338., "Elapsed"),
            (840., "normal"),
            (896., "8 times"),
            (952., "64 times"),
            (1012., "Run turns"),
            (1118., "Advance one turn"),
        ] {
            assert!(hover(&app, x, 710.).unwrap().contains(hint));
            assert_eq!(hover(&app, x, 709.), None);
            assert_eq!(hover(&app, x, 738.), None);
        }
        for x in [
            90., 160., 254., 336., 462., 620., 894., 950., 1006., 1114., 1196.,
        ] {
            assert_eq!(hover(&app, x, 720.), None);
        }
        app.dock.map = false;
        app.dock.panel = false;
        app.running = true;
        assert!(hover(&app, 100., 720.).unwrap().starts_with("Show"));
        assert!(hover(&app, 180., 720.).unwrap().starts_with("Show"));
        assert!(hover(&app, 1100., 720.).unwrap().contains("Pause"));
        app.state.as_mut().unwrap().remaining = 0;
        for x in [870., 1100., 1150.] {
            assert_eq!(hover(&app, x, 720.), None);
        }
    }

    #[test]
    fn tips_respect_preferences_modals_and_gestures() {
        let mut app = client();
        let hidden = |app: &App| {
            for x in [100., 350., 1150.] {
                assert_eq!(hover(app, x, 720.), None);
            }
        };
        app.dock.no_tips = true;
        hidden(&app);
        app.dock.no_tips = false;
        app.dock.menu = true;
        hidden(&app);
        app.dock.menu = false;
        app.options = Some(0);
        hidden(&app);
        app.options = None;
        app.save_dialog = Some(crate::display::interface::SaveDialog::new(0, 0));
        hidden(&app);
        app.save_dialog = None;
        app.help_open = true;
        hidden(&app);
        app.help_open = false;
        app.dock.leave = Leave::Confirm;
        hidden(&app);
        app.dock.leave = Leave::Playing;
        app.drag_start = Some([20., 400.]);
        hidden(&app);
        app.drag_start = None;
        app.panning_map = true;
        hidden(&app);
        app.panning_map = false;
        assert!(hover(&app, 100., 720.).is_some());
    }

    #[test]
    fn results_hide_hints_until_dismissed() -> crate::Result<()> {
        let mut app = client();
        let state = app.state.as_mut().unwrap();
        state.game = crate::skirmish::start(moon2510::land::Land::arena(), None, 12)?.with_fog()?;
        state.game.capture_frames();
        state.auto = true;
        while !app.state.as_ref().unwrap().finished() {
            app.submit()?;
        }
        app.show_frame(crate::display::TICKS_PER_TURN);
        assert!(app.viewing_results());
        assert_eq!(hover(&app, 100., 720.), None);
        app.key(KeyCode::F4)?;
        assert!(hover(&app, 100., 720.).is_some());
        assert_eq!(hover(&app, 1150., 720.), None);
        Ok(())
    }

    #[test]
    fn reviewing_history_has_a_latest_hint_without_stepping() -> crate::Result<()> {
        watch_test::replay("strip-hint", |mut app, saves| {
            app.submit()?;
            app.submit()?;
            app.review_frame(1, 0);
            assert!(hover(&app, 180., 720.).unwrap().contains("spectator"));
            assert!(hover(&app, 1150., 720.).unwrap().contains("latest"));
            assert_eq!(app.review_back, 1);
            assert_eq!(app.state.as_ref().unwrap().game.save(), saves[1]);
            Ok(())
        })
    }

    #[test]
    fn hints_clear_the_panel_groups_and_detached_minimap() {
        let app = client();
        for size in [(600, 370), (1280, 1024), (2560, 1080)] {
            let mut c = Canvas::new(size.0, size.1);
            c.dock = Some(app.dock);
            c.group_strip = true;
            let [x, y, w, h] = area(&c, [c.w - 10., c.h - 10.]);
            assert!(x + w < c.w && y + h < c.board_bottom() - 42.);
            c.group_strip = false;
            c.dock.as_mut().unwrap().panel = false;
            let [x, y, w, h] = area(&c, [4., c.h - 10.]);
            assert!(x > 168. && x + w < c.w && y + h < c.board_bottom());
        }
    }
}
