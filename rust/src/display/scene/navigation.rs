//! Camera gestures live entirely on the presentation side. The captured
//! point is in map tiles so the same math works on a scaled display.
use super::{BOTTOM, Canvas, TOP, View};
use crate::display::{App, PhysicalSize};

impl super::Camera {
    pub(in crate::display) fn scaled(&self, factor: f32) -> f32 {
        (self.zoom * factor).clamp(0.4, 5.)
    }
}

impl View {
    fn coords(&self, [x, y]: [f32; 2]) -> [f32; 2] {
        [(x - self.x) / self.size, (y - self.y) / self.size]
    }

    fn focus_for(&self, c: &Canvas, [x, y]: [f32; 2], [u, v]: [f32; 2]) -> [f32; 2] {
        [
            u + (c.w * 0.5 - x) / self.size,
            v + ((c.h + TOP - BOTTOM) * 0.5 - y) / self.size,
        ]
    }
}

impl App {
    pub(in crate::display) fn scroll(&mut self, size: PhysicalSize<u32>, dy: f32) {
        if self.bookmarks.open
            || self.help_open
            || self.viewing_results()
            || self.grab.is_some()
            || self.drag_start.is_some()
            || self.panning_map
            || !dy.is_finite()
        {
            return;
        }
        let Some(state) = &self.state else { return };
        let world = self.visible_world(state);
        let (c, before, cursor) = self.pointer(size, world);
        if before.over_minimap(cursor) {
            return;
        }
        let zoom = self.camera.scaled(1.14f32.powf(dy));
        if zoom == self.camera.zoom {
            return;
        }
        self.camera.zoom = zoom;
        if self.camera.following.is_none() && before.pick(&c, world, cursor).is_some() {
            let after = self.camera.view(&c, world);
            self.anchor(&c, &after, cursor, before.coords(cursor));
        }
    }

    fn anchor(&mut self, c: &Canvas, view: &View, cursor: [f32; 2], point: [f32; 2]) {
        let Some(state) = &self.state else { return };
        let land = state.game.world().land();
        let [x, y] = view.focus_for(c, cursor, point);
        self.camera.focus = [
            x.clamp(0., f32::from(land.width())),
            y.clamp(0., f32::from(land.height())),
        ];
        self.camera.following = None;
    }

    pub(in crate::display) fn middle_button(&mut self, size: PhysicalSize<u32>, pressed: bool) {
        self.grab = None;
        if !pressed
            || self.bookmarks.open
            || self.help_open
            || self.viewing_results()
            || self.drag_start.is_some()
            || self.panning_map
        {
            return;
        }
        let Some(state) = &self.state else { return };
        let w = self.visible_world(state);
        let (c, view, cursor) = self.pointer(size, w);
        if view.pick(&c, w, cursor).is_some() {
            self.grab = Some((view.layer, view.coords(cursor)));
        }
    }

    pub(in crate::display) fn pan_board(&mut self, size: PhysicalSize<u32>) {
        let Some((layer, point)) = self.grab else {
            return;
        };
        if self.camera.layer != layer || self.viewing_results() || self.bookmarks.open {
            self.grab = None;
            return;
        }
        let Some(state) = &self.state else { return };
        let (c, view, cursor) = self.pointer(size, self.visible_world(state));
        self.anchor(&c, &view, cursor, point);
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::display::{KeyCode, tests::client_on};
    use moon2510::land::Land;

    fn open() -> App {
        let mut app = client_on(Land::flat(128, 96).unwrap());
        app.camera.focus = [62., 51.];
        app
    }

    fn coords(app: &App, size: PhysicalSize<u32>) -> [f32; 2] {
        let (_, view, cursor) = app.pointer(size, app.state.as_ref().unwrap().game.world());
        view.coords(cursor)
    }

    fn close([x, y]: [f32; 2], [u, v]: [f32; 2]) {
        assert!(
            (x - u).abs() < 0.0001 && (y - v).abs() < 0.0001,
            "{x},{y} vs {u},{v}"
        );
    }

    #[test]
    fn zoom_retains_the_fractional_point_under_the_pointer() {
        for size in [PhysicalSize::new(800, 500), PhysicalSize::new(2400, 1480)] {
            let mut app = open();
            app.cursor = [size.width as f32 * 0.63, size.height as f32 * 0.32];
            let before = coords(&app, size);
            for dy in [0.3, 5., -2., 12., 0., f32::NAN] {
                app.scroll(size, dy);
                close(coords(&app, size), before);
            }
            assert_eq!(app.camera.zoom, 5.);
            let focus = app.camera.focus;
            app.key(KeyCode::Minus).unwrap();
            assert_eq!(app.camera.focus, focus);
        }
    }

    #[test]
    fn middle_drag_translates_the_map_without_changing_orders_or_selection() {
        let size = PhysicalSize::new(2400, 1480);
        let mut app = open();
        let selected = app.selected.clone();
        let state = app.state.as_ref().unwrap().game.save();
        app.cursor = [890., 450.];
        let start = coords(&app, size);
        app.middle_button(size, true);
        for key in [
            KeyCode::AltLeft,
            KeyCode::ShiftRight,
            KeyCode::ControlLeft,
            KeyCode::SuperRight,
        ] {
            app.key(key).unwrap();
            assert!(app.grab.is_some());
        }
        for point in [[900., 501.], [560., 362.], [1070., 482.]] {
            app.cursor = point;
            app.pan_board(size);
            close(coords(&app, size), start);
            app.scroll(size, 1.);
            assert_eq!(app.camera.zoom, 1.);
        }
        app.middle_button(size, false);
        let focus = app.camera.focus;
        app.cursor = [50., 14.];
        app.middle_button(size, true);
        assert!(app.grab.is_none());
        app.pan_board(size);
        assert_eq!(app.camera.focus, focus);
        assert_eq!(app.selected, selected);
        assert!(app.inputs.is_empty());
        assert_eq!(app.state.as_ref().unwrap().game.save(), state);
    }
}
