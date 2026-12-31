//! Local camera motion, independent of the simulation and playback clocks.
use super::{App, Canvas, Duration, Instant, PhysicalSize, facing, interface::Leave};
use moon2510::mission::Layer;

#[derive(Default)]
pub(super) struct Scroll {
    pub(super) enabled: bool,
    last: Option<Instant>,
}

impl Scroll {
    pub(super) fn reset(&mut self) {
        self.last = None;
    }
}

// Like at_edge in gameinterface.cpp, one axis must reach the edge to
// activate. The other axis blends toward a diagonal in the outer eighth.
// Use four logical pixels instead of requiring a one-pixel cursor target.
fn at_edge(p: f32, length: f32) -> f32 {
    if p < 4. {
        -1.
    } else if p >= length - 4. {
        1.
    } else {
        let eighth = length / 8.;
        (1. - (length - p) / eighth).max(0.) - (1. - p / eighth).max(0.)
    }
}

impl App {
    pub(super) fn edge_scroll(&mut self, now: Instant, size: PhysicalSize<u32>) -> bool {
        // Probe on entry without charging time spent away from the border.
        // A slow frame or suspended window must not launch the camera.
        let elapsed = self
            .edge
            .last
            .take()
            .map(|last| now.saturating_duration_since(last));
        let dt = elapsed
            .filter(|d| !d.is_zero())
            .unwrap_or(Duration::from_millis(16));
        let distance = 600. * dt.min(Duration::from_millis(50)).as_secs_f32();
        let Some(focus) = self.edge_target(size, distance) else {
            return false;
        };
        self.edge.last = Some(now);
        if elapsed.is_some_and(|d| !d.is_zero()) {
            self.camera.focus = focus;
            self.camera.following = None;
        }
        true
    }

    fn edge_target(&self, size: PhysicalSize<u32>, distance: f32) -> Option<[f32; 2]> {
        if !self.edge.enabled
            || !self.focused
            || self.cursor_size != Some(size)
            || size.width == 0
            || size.height == 0
            || self.exchange.is_some()
            || self.rescue.is_some()
            || self.dock.menu
            || self.save_dialog.is_some()
            || self.options.is_some()
            || !matches!(self.dock.leave, Leave::Disabled | Leave::Playing)
            || self.help_open
            || self.bookmarks.open
            || self.drag_start.is_some()
            || self.grab.is_some()
            || self.panning_map
        {
            return None;
        }
        let state = self.state.as_ref()?;
        let mut c = Canvas::new(size.width, size.height);
        c.no_hud = self.replay_clean();
        self.configure_dock(&mut c);
        let [x, y] = self.cursor.map(|p| p / c.scale);
        let top = c.board_top();
        let bottom = c.board_bottom();
        if !(0. ..c.w).contains(&x) || !(top..bottom).contains(&y) {
            return None;
        }
        let dx = at_edge(x, c.w);
        let dy = at_edge(y - top, bottom - top);
        if dx.abs().max(dy.abs()) < 1. || self.viewing_results() {
            return None;
        }

        let world = self.visible_world(state);
        let mut camera = self.camera;
        camera.focus = self.board_focus(world);
        camera.following = None;
        let view = camera.view(&c, world);
        if !view.on_board(&c, [x, y]) {
            return None;
        }
        let pitched = camera.perspective && camera.layer == Layer::Surface;
        let tiles = distance / view.project_at(camera.focus).1;
        let [u, v] = camera.camera_delta([dx, if pitched { dy / facing::SIN } else { dy }]);

        // Flat maps can already be pinned against a viewport edge while
        // the nominal focus follows a unit at the map boundary. Pan from
        // the visible center and stop waking once the projection stops.
        let center = [c.w * 0.5, (top + bottom) * 0.5];
        let from = if pitched {
            camera.focus
        } else {
            view.map_at(center)
        };
        let land = world.land();
        camera.focus = [
            (from[0] + u * tiles).clamp(0., f32::from(land.width())),
            (from[1] + v * tiles).clamp(0., f32::from(land.height())),
        ];
        if !pitched {
            camera.focus = camera.view(&c, world).map_at(center);
        }
        camera
            .focus
            .iter()
            .zip(from)
            .any(|(&next, old)| (next - old).abs() > 0.00001)
            .then_some(camera.focus)
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::display::{NO_CURSOR, tests::client_on};
    use moon2510::land::Land;

    fn open(size: PhysicalSize<u32>) -> App {
        let mut app = client_on(Land::flat(128, 96).unwrap());
        app.camera.focus = [64., 48.];
        app.focused = true;
        app.edge.enabled = true;
        app.cursor_size = Some(size);
        app.cursor = [1197., 357.].map(|p| p * Canvas::new(size.width, size.height).scale);
        app
    }

    #[test]
    fn paused_motion_depends_on_elapsed_time_and_logical_pixels_only() {
        for (scale, interval) in [(1, 40), (2, 10)] {
            let size = PhysicalSize::new(1200 * scale, 740 * scale);
            let mut app = open(size);
            let before = app.state.as_ref().unwrap().game.save();
            assert!(!app.running);
            let now = app.next;
            assert!(app.edge_scroll(now, size));
            assert_eq!(app.camera.focus, [64., 48.]);
            for i in 1..=40 / interval {
                assert!(app.edge_scroll(now + Duration::from_millis(interval * i), size));
            }
            let [x, y] = app.camera.focus;
            assert!(((x - 64.) * 22. - 24.).abs() < 0.001);
            assert_eq!(y, 48.);
            assert_eq!(app.state.as_ref().unwrap().game.save(), before);
            assert!(app.inputs.is_empty());
        }
    }

    #[test]
    fn pitched_pan_rotates_with_the_camera_and_stops_at_the_map_edge() {
        let size = PhysicalSize::new(1200, 740);
        let mut app = open(size);
        app.camera.perspective = true;
        app.camera.yaw = std::f32::consts::FRAC_PI_2;
        let now = app.next;
        assert!(app.edge_scroll(now, size));
        assert!(app.edge_scroll(now + Duration::from_secs(2), size));
        let [x, y] = app.camera.focus;
        assert_eq!(x, 64.);
        assert!((47.5..48.).contains(&y));
        app.camera.focus = [64., 0.01];
        assert!(app.edge_scroll(now + Duration::from_secs(3), size));
        assert_eq!(app.camera.focus, [64., 0.]);
        assert!(!app.edge_scroll(now + Duration::from_secs(4), size));
    }

    #[test]
    fn flat_pan_starts_at_the_visible_center_and_blends_at_corners() {
        let size = PhysicalSize::new(1200, 740);
        let mut app = open(size);
        app.camera.focus = [0., 48.];
        app.cursor = [0., 357.];
        let now = app.next;
        assert!(!app.edge_scroll(now, size));
        app.cursor = [1199., 100.];
        assert!(app.edge_scroll(now, size));
        assert!(app.edge_scroll(now + Duration::from_millis(20), size));
        let [x, y] = app.camera.focus;
        assert!(x > 580. / 22.);
        assert!(y < 48. && 48. - y < x - 580. / 22.);
        app.cursor = [600., 648.];
        assert!(app.edge_scroll(now + Duration::from_millis(40), size));
        assert!(app.camera.focus[1] > 48.);
    }

    #[test]
    fn overlays_and_interrupted_gestures_clear_the_clock() {
        let size = PhysicalSize::new(1200, 740);
        let mut app = open(size);
        let now = app.next;
        for cursor in [
            NO_CURSOR,
            [1200., 357.],
            [0., 63.],
            [1199., 650.],
            [1195., 70.],
        ] {
            app.cursor = cursor;
            assert!(!app.edge_scroll(now, size));
        }
        app.cursor = [1197., 357.];
        assert!(app.edge_scroll(now, size));
        app.focused = false;
        assert!(!app.edge_scroll(now, size));
        app.focused = true;
        app.drag_start = Some(app.cursor);
        assert!(!app.edge_scroll(now, size));
        app.drag_start = None;
        app.grab = Some(crate::display::Grab::Pan(Layer::Surface, app.camera.focus));
        assert!(!app.edge_scroll(now, size));
        app.grab = None;
        app.panning_map = true;
        assert!(!app.edge_scroll(now, size));
        app.panning_map = false;
        app.dock.menu = true;
        assert!(!app.edge_scroll(now, size));
        app.dock.menu = false;
        app.dock.leave = Leave::Confirm;
        assert!(!app.edge_scroll(now, size));
        app.dock.leave = Leave::Playing;
        assert!(!app.edge_scroll(now, PhysicalSize::new(900, 600)));
        assert!(app.edge_scroll(now + Duration::from_secs(4), size));
        assert_eq!(app.camera.focus, [64., 48.]);
        app.edge.reset();
        assert!(app.edge.enabled);
        app.edge.enabled = false;
        assert!(!app.edge_scroll(now, size));
    }
}
