//! Camera gestures live entirely on the presentation side. The captured
//! point is in map tiles so the same math works on a scaled display.
use super::{Canvas, View};
use crate::display::{App, Grab, MouseScrollDelta, PhysicalSize};
use winit::event::TouchPhase;

impl super::Camera {
    pub(in crate::display) fn scaled(&self, factor: f32) -> f32 {
        (self.zoom * factor).clamp(0.4, 5.)
    }
}

impl View {
    fn focus_for(&self, c: &Canvas, cursor: [f32; 2], [u, v]: [f32; 2]) -> [f32; 2] {
        if let Some(projection) = &self.projection
            && let Some(focus) = projection.focus_for(cursor, [u, v])
        {
            return focus;
        }
        // A pixel spans a different distance at each depth. Measure the
        // cursor's offset on the map for flat views and long drags that
        // leave the cached terrain.
        let center = [c.w * 0.5, (c.board_top() + c.board_bottom()) * 0.5];
        let [cx, cy] = self.map_at(center);
        let [x, y] = self.map_at(cursor);
        [u + (cx - x), v + (cy - y)]
    }
}

impl App {
    /// Show the first selected object once, without enabling follow mode.
    pub(in crate::display) fn center_selection(&mut self) -> crate::Result<()> {
        let Some((world, player)) = self.selection_frame() else {
            return Ok(());
        };
        let unit = self
            .selected
            .iter()
            .filter_map(|&id| world.unit(id))
            .find(|u| u.player() == player && u.layer() == self.camera.layer)
            .ok_or("Select a unit on this layer to center the camera")?;
        // Use the displayed position between ticks, and the visual center
        // of irregular buildings rather than an unoccupied anchor tile.
        let [x, y] = super::symbol(unit).0;
        let [dx, dy] = self.headings.offset(unit.id(), self.phase);
        self.center_view([x + dx, y + dy]);
        Ok(())
    }

    pub(in crate::display) fn center_view(&mut self, focus: [f32; 2]) {
        self.camera.focus = focus;
        self.camera.following = None;
        self.camera.subject = None;
        self.drag_start = None;
        self.panning_map = false;
        self.grab = None;
        self.clicks = Default::default();
    }

    pub(in crate::display) fn saved_views(&self) -> &[Option<super::Camera>] {
        &self.camera_views[usize::from(self.camera.layer == moon2510::mission::Layer::Tunnel)]
    }

    pub(in crate::display) fn camera_view(&mut self, slot: usize, save: bool) {
        let Some(state) = &self.state else { return };
        if state.auto
            || state.playback.is_some()
            || state.game.objective() != crate::Objective::None
        {
            return;
        }
        let layer = usize::from(self.camera.layer == moon2510::mission::Layer::Tunnel);
        if slot >= self.camera_views[layer].len() {
            return;
        }
        let key = (slot + 1) % 10;
        if save {
            // Freeze the rendered position even between two movement ticks.
            self.camera_views[layer][slot] = Some(super::Camera {
                focus: self.board_focus(self.visible_world(state)),
                zoom: self.camera.zoom,
                perspective: self.camera.perspective,
                yaw: self.camera.yaw,
                viewer: self.camera.viewer,
                layer: self.camera.layer,
                following: None,
                subject: None,
            });
            self.notice = Some(format!("VIEW {key} SAVED"));
        } else if let Some(view) = self.camera_views[layer][slot] {
            self.camera = view;
            self.center_view(view.focus);
        } else {
            let modifier = if cfg!(target_os = "macos") {
                "CMD"
            } else {
                "CTRL"
            };
            self.notice = Some(format!("NO VIEW SAVED   {modifier}+ALT+{key} TO SAVE"));
        }
    }

    pub(in crate::display) fn camera_shortcut(&mut self, key: super::KeyCode) -> crate::Result<()> {
        let Some(state) = &self.state else {
            return Ok(());
        };
        if state.game.objective() != crate::Objective::None {
            return Ok(());
        }
        let world = self.visible_world(state);
        self.drag_start = None;
        self.panning_map = false;
        if key == super::KeyCode::F3 {
            let focus = {
                let mut alerts = self
                    .headings
                    .combat_history(world, state.player, self.camera.layer)
                    .map(|(at, _)| [f32::from(at.x) + 0.5, f32::from(at.y) + 0.5]);
                let latest = alerts.next().ok_or("No recent visible shots")?;
                // F3 always returns to the minimap pulse. Shift steps back
                // from the centered tile, wrapping to the newest location.
                let mut focus = latest;
                if self.shift {
                    let current = self.board_focus(world);
                    let mut all = std::iter::once(latest).chain(alerts);
                    if all.any(|at| at == current) {
                        focus = all.next().unwrap_or(latest);
                    }
                }
                focus
            };
            self.center_view(focus);
            return Ok(());
        }
        let active = self.camera.following.and(self.camera.subject);
        if active.is_some() && (self.single().is_none() || self.single() == active) {
            self.camera.focus = self.board_focus(world);
            self.camera.following = None;
            self.camera.subject = None;
            return Ok(());
        }
        let unit = self
            .single()
            .and_then(|id| world.unit(id))
            .filter(|u| {
                u.player() == state.player
                    && u.layer() == self.camera.layer
                    && u.building().is_none()
            })
            .ok_or("Select one vehicle to follow")?;
        self.camera.focus = [f32::from(unit.pos().x) + 0.5, f32::from(unit.pos().y) + 0.5];
        self.camera.following = Some(state.player);
        self.camera.subject = Some(unit.id());
        Ok(())
    }

    fn camera_gesture_blocked(&self) -> bool {
        self.bookmarks.open
            || self.dock.menu
            || self.help_open
            || self.viewing_results()
            || self.grab.is_some()
            || self.drag_start.is_some()
            || self.panning_map
            || self.options.is_some()
            || self.save_dialog.is_some()
            || self.rescue.is_some()
    }

    pub(in crate::display) fn rotate_gesture(&mut self, size: PhysicalSize<u32>, degrees: f32) {
        if self.camera_gesture_blocked() || !degrees.is_finite() || degrees == 0. {
            return;
        }
        let Some(state) = &self.state else { return };
        let world = self.visible_world(state);
        let (c, view, cursor) = self.pointer(size, world);
        if view.projection.is_none() || view.pick(&c, world, cursor).is_none() {
            return;
        }
        // Winit reports positive angles counterclockwise. Map Y points down.
        self.camera.yaw =
            (self.camera.yaw - degrees.to_radians()).rem_euclid(std::f32::consts::TAU);
    }

    pub(in crate::display) fn wheel_zoom(
        &mut self,
        size: PhysicalSize<u32>,
        delta: MouseScrollDelta,
        phase: TouchPhase,
        scale_factor: f64,
    ) {
        if self.dock.menu {
            self.scroll_roster(size, delta, phase);
            return;
        }
        if phase == TouchPhase::Cancelled {
            return;
        }
        // Winit reports precise scrolling in physical pixels. Use the
        // monitor scale so resizing a window never changes sensitivity.
        let dy = match delta {
            MouseScrollDelta::LineDelta(_, lines) => lines,
            MouseScrollDelta::PixelDelta(p) => {
                if !scale_factor.is_normal() || scale_factor <= 0. {
                    return;
                }
                (p.to_logical::<f64>(scale_factor).y / 40.) as f32
            }
        };
        self.scroll(size, dy);
    }

    pub(in crate::display) fn scroll(&mut self, size: PhysicalSize<u32>, dy: f32) {
        if self.camera_gesture_blocked() || !dy.is_finite() {
            return;
        }
        let Some(state) = &self.state else { return };
        let world = self.visible_world(state);
        let (c, before, cursor) = self.pointer(size, world);
        if !before.on_board(&c, cursor) {
            return;
        }
        let zoom = self.camera.scaled(1.14f32.powf(dy));
        if zoom == self.camera.zoom {
            return;
        }
        self.camera.zoom = zoom;
        if self.camera.following.is_none() && before.pick(&c, world, cursor).is_some() {
            let after = self.board_view(&c, world);
            self.anchor(&c, &after, cursor, before.map_at(cursor));
        }
    }

    fn anchor(&mut self, c: &Canvas, view: &View, cursor: [f32; 2], point: [f32; 2]) {
        let Some(state) = &self.state else { return };
        let land = state.game.world().land();
        let [x, y] = view.focus_for(c, cursor, point);
        if !x.is_finite() || !y.is_finite() {
            return;
        }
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
            || self.dock.menu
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
            self.grab = Some(if self.shift && view.projection.is_some() {
                Grab::Turn {
                    start_x: self.cursor[0],
                    yaw: self.camera.yaw,
                }
            } else {
                Grab::Pan(view.layer, view.map_at(cursor))
            });
        }
    }

    pub(in crate::display) fn pan_board(&mut self, size: PhysicalSize<u32>) {
        let Some(grab) = self.grab else { return };
        if self.viewing_results() || self.bookmarks.open {
            self.grab = None;
            return;
        }
        match grab {
            Grab::Pan(layer, point) if layer == self.camera.layer => {
                let Some(state) = &self.state else { return };
                let (c, view, cursor) = self.pointer(size, self.visible_world(state));
                self.anchor(&c, &view, cursor, point);
            }
            Grab::Turn { start_x, yaw }
                if self.camera.perspective
                    && self.camera.layer == super::Layer::Surface
                    && size.width > 0 =>
            {
                // Absolute displacement keeps the angle independent of
                // event coalescing, display scale and modifier release.
                let delta = (self.cursor[0] - start_x) / size.width as f32 * std::f32::consts::PI;
                if delta.is_finite() {
                    self.camera.yaw = (yaw + delta).rem_euclid(std::f32::consts::TAU);
                }
            }
            _ => self.grab = None,
        }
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
        view.map_at(cursor)
    }

    fn close([x, y]: [f32; 2], [u, v]: [f32; 2]) {
        assert!(
            (x - u).abs() < 0.0001 && (y - v).abs() < 0.0001,
            "{x},{y} vs {u},{v}"
        );
    }

    fn tracking_halfway() -> crate::Result<(App, [f32; 2])> {
        use moon2510::world::{Command, Pos};
        let mut app = open();
        let unit = app.single().unwrap();
        let from = app
            .state
            .as_ref()
            .unwrap()
            .game
            .world()
            .unit(unit)
            .unwrap()
            .pos();
        app.queue(&[Command::Move {
            unit,
            to: Pos {
                x: from.x + 7,
                ..from
            },
        }])?;
        let orders = app.inputs.clone();
        app.key(KeyCode::F2)?;
        assert_eq!(app.inputs, orders);
        app.submit()?;
        app.phase = 0.5;
        let state = app.state.as_ref().unwrap();
        let w = app.visible_world(state);
        let p = w.unit(unit).unwrap().pos();
        assert_ne!(p, from);
        let halfway = [
            f32::from(from.x + p.x + 1) * 0.5,
            f32::from(from.y + p.y + 1) * 0.5,
        ];
        close(app.board_focus(w), halfway);
        Ok((app, halfway))
    }

    #[test]
    fn centering_once_freezes_the_displayed_position_and_keeps_orders() -> crate::Result<()> {
        let (mut app, halfway) = tracking_halfway()?;
        let unit = app.single().unwrap();
        app.queue(&[moon2510::world::Command::Stop { unit }])?;
        let orders = app.inputs.clone();
        let before = app.state.as_ref().unwrap().game.save();
        app.camera.perspective = true;
        app.camera.yaw = 1.25;
        app.camera.zoom = 3.;
        app.center_selection()?;
        close(app.camera.focus, halfway);
        assert!(app.camera.following.is_none() && app.camera.subject.is_none());
        assert!(app.camera.perspective);
        assert_eq!((app.camera.yaw, app.camera.zoom), (1.25, 3.));
        app.phase = 1.;
        let state = app.state.as_ref().unwrap();
        close(app.board_focus(app.visible_world(state)), halfway);
        assert_eq!(state.game.save(), before);
        assert_eq!(app.single(), Some(unit));
        assert_eq!(app.inputs, orders);
        app.key(KeyCode::Backspace)?;
        assert!(app.inputs.is_empty());
        Ok(())
    }

    #[test]
    fn center_uses_first_owned_survivor_on_this_layer_only() -> crate::Result<()> {
        use moon2510::{
            mission::Layer,
            session::Session,
            world::{Player, Pos, World},
        };
        let mut state = open().state.unwrap();
        let mut world = World::new(Land::flat(64, 32)?, 12);
        let enemy = world.spawn(Player(1), Pos { x: 8, y: 8 })?;
        let first = world.spawn(state.player, Pos { x: 7, y: 8 })?;
        let next = world.spawn(state.player, Pos { x: 10, y: 8 })?;
        let building = world.spawn_factory(state.player, Pos { x: 12, y: 9 })?;
        state.game = Session::new(world, 2)?;
        let mut app = App::new(state);
        app.camera.focus = [31., 16.];
        app.selected = [enemy].into();
        assert!(app.center_selection().is_err());
        assert_eq!(app.camera.focus, [31., 16.]);
        app.selected = [next, enemy, first].into();
        app.camera.layer = Layer::Tunnel;
        assert!(app.center_selection().is_err());
        assert_eq!(app.camera.focus, [31., 16.]);
        app.camera.layer = Layer::Surface;
        app.center_selection()?;
        assert_eq!(app.camera.focus, [7.5, 8.5]);
        app.selected = [building].into();
        app.center_selection()?;
        assert_eq!(app.camera.focus, [12.5, 9.5]);
        app.state.as_mut().unwrap().auto = true;
        app.selected = [next].into();
        app.center_selection()?;
        assert_eq!(app.camera.focus, [12.5, 9.5]);
        Ok(())
    }

    #[test]
    fn tracking_a_vehicle_uses_the_drawn_position_and_never_issues_an_order() -> crate::Result<()> {
        let (mut app, halfway) = tracking_halfway()?;
        let save = app.state.as_ref().unwrap().game.save();
        app.key(KeyCode::F2)?;
        assert!(app.camera.following.is_none());
        close(app.camera.focus, halfway);
        app.key(KeyCode::F2)?;
        app.key(KeyCode::ArrowRight)?;
        assert!(app.camera.following.is_none());
        assert!(app.key(KeyCode::F3).is_err());
        assert_eq!(app.state.as_ref().unwrap().game.save(), save);
        Ok(())
    }

    fn save_view(app: &mut App, slot: KeyCode) -> crate::Result<()> {
        app.assign_group = true;
        app.key(slot)?;
        app.assign_group = false;
        Ok(())
    }

    #[test]
    fn camera_slots_capture_the_drawn_focus_without_recalling_orders() -> crate::Result<()> {
        use KeyCode::{Backspace, BracketLeft, BracketRight};
        let (mut app, halfway) = tracking_halfway()?;
        let save = app.state.as_ref().unwrap().game.save();
        let selected = app.selected.clone();
        app.camera.zoom = 2.;
        save_view(&mut app, BracketLeft)?;
        assert!(app.camera.following.is_some());
        app.show_frame(1);
        let world = app.visible_world(app.state.as_ref().unwrap());
        assert_ne!(app.board_focus(world), halfway);

        app.key(KeyCode::KeyW)?;
        let hold = app.inputs.clone();
        app.key(KeyCode::KeyS)?;
        let orders = app.inputs.clone();
        assert_eq!(app.undo.len(), 2);
        app.camera.zoom = 3.;
        app.key(BracketLeft)?;
        assert!(app.camera.following.is_none() && app.camera.subject.is_none());
        close(app.camera.focus, halfway);
        assert_eq!(app.camera.zoom, 2.);
        assert_eq!(app.selected, selected);

        let distant = [93.25, 70.75];
        app.camera.focus = distant;
        app.camera.zoom = 1.25;
        save_view(&mut app, BracketRight)?;
        app.selected.clear();
        for (slot, focus, zoom) in [(BracketLeft, halfway, 2.), (BracketRight, distant, 1.25)] {
            app.key(slot)?;
            close(app.camera.focus, focus);
            assert_eq!(app.camera.zoom, zoom);
            assert!(app.selected.is_empty());
            assert_eq!(app.inputs, orders);
            assert_eq!(app.undo.len(), 2);
        }
        app.key(Backspace)?;
        assert_eq!(app.inputs, hold);
        assert!(app.undo[0].hold);
        app.key(Backspace)?;
        assert!(app.inputs.is_empty() && app.undo.is_empty());
        assert_eq!(app.state.as_ref().unwrap().game.save(), save);
        Ok(())
    }

    #[test]
    fn camera_slots_are_local_to_each_layer_and_empty_recall_only_notifies() -> crate::Result<()> {
        use KeyCode::{BracketLeft, KeyL};
        use moon2510::{mission::Layer, session::Session};
        let mut state = open().state.unwrap();
        state.game = Session::new(crate::terminal::tunnel_fixture(), 2)?;
        let mut app = App::new(state);
        let surface = [11.25, 5.5];
        let tunnel = [21.5, 9.75];
        app.camera.focus = surface;
        save_view(&mut app, BracketLeft)?;
        app.key(KeyL)?;
        app.camera.focus = tunnel;
        app.notice = None;
        app.key(BracketLeft)?;
        assert!(app.notice.is_some());
        assert_eq!(app.camera.layer, Layer::Tunnel);
        close(app.camera.focus, tunnel);
        save_view(&mut app, BracketLeft)?;
        for (layer, focus) in [(Layer::Surface, surface), (Layer::Tunnel, tunnel)] {
            app.key(KeyL)?;
            app.key(BracketLeft)?;
            assert_eq!(app.camera.layer, layer);
            close(app.camera.focus, focus);
        }
        Ok(())
    }

    #[test]
    fn camera_slots_leave_help_and_automatic_play_alone() -> crate::Result<()> {
        let mut app = open();
        let original = app.camera.focus;
        save_view(&mut app, KeyCode::BracketLeft)?;
        let elsewhere = [35., 29.];
        app.camera.focus = elsewhere;
        app.key(KeyCode::F1)?;
        assert!(app.help_open);
        app.key(KeyCode::BracketLeft)?;
        close(app.camera.focus, elsewhere);
        assert!(app.help_open);
        app.key(KeyCode::F1)?;
        app.state.as_mut().unwrap().auto = true;
        app.key(KeyCode::BracketLeft)?;
        close(app.camera.focus, elsewhere);
        save_view(&mut app, KeyCode::BracketLeft)?;
        app.state.as_mut().unwrap().auto = false;
        app.key(KeyCode::BracketLeft)?;
        close(app.camera.focus, original);
        Ok(())
    }

    #[test]
    fn recent_shot_jump_targets_the_displayed_tile_and_preserves_pending_orders()
    -> crate::Result<()> {
        use moon2510::{
            session::Session,
            world::{Command, Player, Pos, World},
        };
        let mut w = World::new(Land::flat(96, 96)?, 7);
        let unit = w.spawn(Player(0), Pos { x: 41, y: 48 })?;
        let at = Pos { x: 43, y: 49 };
        let target = w.spawn(Player(1), at)?;
        let mut state = open().state.unwrap();
        state.game = Session::new(w, 2)?.with_fog()?;
        let mut app = App::new(state);
        app.queue(&[Command::Attack { unit, target }])?;
        app.submit()?;
        app.key(KeyCode::F2)?;
        app.key(KeyCode::KeyS)?;
        let before = app.inputs.clone();
        let selection = app.selected.clone();
        app.key(KeyCode::F3)?;
        let state = app.state.as_ref().unwrap();
        let world = app.visible_world(state);
        let last = world.shots()[0].1;
        assert_eq!(
            app.camera.focus,
            [f32::from(last.x) + 0.5, f32::from(last.y) + 0.5]
        );
        assert_eq!(app.camera.following, None);
        assert_eq!(app.inputs, before);
        assert_eq!(app.selected, selection);
        Ok(())
    }

    #[test]
    fn shift_f3_visits_three_distinct_recent_alerts_without_changing_the_turn() -> crate::Result<()>
    {
        use moon2510::{
            session::Session,
            world::{Command, Player, Pos, World},
        };
        let mut world = World::new(Land::flat(96, 96)?, 7);
        let mut pairs = vec![];
        for x in [16, 32, 48, 64] {
            let unit = world.spawn(Player(0), Pos { x, y: 48 })?;
            let target = world.spawn(Player(1), Pos { x: x + 2, y: 48 })?;
            pairs.push((unit, target));
        }
        let mut state = open().state.unwrap();
        state.game = Session::new(world, 2)?.with_fog()?;
        let mut app = App::new(state);
        // Leave P1 idle so its bot cannot fire back and replace the alert.
        use moon2510::turns::{MachineId, OrderNo, OrderSource, Turn};
        let mut source = OrderSource::new(MachineId(0), OrderNo(0))?;
        let mut orders = Vec::new();
        for (unit, target) in pairs {
            orders.push(source.issue(Command::Attack { unit, target })?);
            let game = &mut app.state.as_mut().unwrap().game;
            game.advance(Turn {
                number: game.next_turn(),
                orders: std::mem::take(&mut orders),
            })?;
            for frame in 0..crate::display::TICKS_PER_TURN {
                app.show_frame(frame);
            }
            orders.push(source.issue(Command::Stop { unit })?);
        }
        app.key(KeyCode::KeyS)?;
        let saved = app.state.as_ref().unwrap().game.save();
        let inputs = app.inputs.clone();
        for (shift, x) in [
            (false, 66.5),
            (true, 50.5),
            (true, 34.5),
            (true, 66.5),
            (true, 50.5),
            (false, 66.5),
        ] {
            app.shift = shift;
            app.key(KeyCode::F3)?;
            close(app.camera.focus, [x, 48.5]);
        }
        assert_eq!(app.inputs, inputs);
        assert_eq!(app.state.as_ref().unwrap().game.save(), saved);
        Ok(())
    }

    #[test]
    fn wheel_and_pinch_skip_fallback_hud_but_focus_keys_still_zoom() -> crate::Result<()> {
        let size = PhysicalSize::new(2400, 1480);
        for perspective in [false, true] {
            let mut app = open();
            app.camera.perspective = perspective;
            let focus = app.camera.focus;
            for y in [40., 1440.] {
                app.cursor = [1200., y];
                app.wheel_zoom(
                    size,
                    MouseScrollDelta::LineDelta(0., 1.),
                    TouchPhase::Moved,
                    2.,
                );
                assert_eq!(app.camera.zoom, 1.);
                app.scroll(size, -0.5);
                assert_eq!(app.camera.zoom, 1.);
                app.key(KeyCode::Equal)?;
                assert_eq!(app.camera.zoom, 1.25);
                app.key(KeyCode::Minus)?;
                assert_eq!(app.camera.zoom, 1.);
                assert_eq!(app.camera.focus, focus);
            }
            app.cursor = [1200., 740.];
            let before = coords(&app, size);
            app.scroll(size, 1.);
            assert!(app.camera.zoom > 1.);
            close(coords(&app, size), before);
        }
        Ok(())
    }

    #[test]
    fn hiding_replay_hud_releases_both_bars_for_pointer_zoom() -> crate::Result<()> {
        crate::display::watch_test::replay("hud-zoom", |mut app, _| {
            let size = PhysicalSize::new(1200, 740);
            app.camera.perspective = true;
            app.camera.focus = [24., 8.];
            for y in [20., 720.] {
                app.cursor = [600., y];
                let zoom = app.camera.zoom;
                app.scroll(size, 1.);
                assert_eq!(app.camera.zoom, zoom);
                app.key(KeyCode::KeyH)?;
                assert!(app.replay_clean());
                app.scroll(size, 1.);
                assert!(app.camera.zoom > zoom);
                app.key(KeyCode::KeyH)?;
            }
            Ok(())
        })
    }

    #[test]
    fn wheel_zoom_matches_one_line_across_display_scales_and_window_sizes() {
        use MouseScrollDelta::{LineDelta, PixelDelta};
        use winit::dpi::PhysicalPosition;
        for (width, height, scale, pixels) in [
            (1200, 740, 1., 40.),
            (1800, 1110, 1.5, 60.),
            (2400, 1480, 2., 80.),
            (1200, 740, 2., 80.),
        ] {
            let size = PhysicalSize::new(width, height);
            for delta in [
                PixelDelta(PhysicalPosition::new(0., pixels)),
                LineDelta(0., 1.),
            ] {
                let mut app = open();
                app.cursor = [width as f32 * 0.63, height as f32 * 0.32];
                let before = coords(&app, size);
                app.wheel_zoom(size, delta, TouchPhase::Moved, scale);
                assert!((app.camera.zoom - 1.14).abs() < 0.00001);
                close(coords(&app, size), before);
            }
        }
    }

    #[test]
    fn wheel_zoom_ignores_cancelled_or_invalid_scrolls_and_keeps_fractions() {
        use winit::dpi::PhysicalPosition;
        let size = PhysicalSize::new(1200, 740);
        let mut app = open();
        app.cursor = [720., 320.];
        let focus = app.camera.focus;
        let pixels = |y| MouseScrollDelta::PixelDelta(PhysicalPosition::new(0., y));
        app.wheel_zoom(size, pixels(80.), TouchPhase::Cancelled, 2.);
        app.wheel_zoom(size, pixels(f64::NAN), TouchPhase::Moved, 2.);
        app.wheel_zoom(size, pixels(80.), TouchPhase::Moved, 0.);
        assert_eq!(app.camera.zoom, 1.);
        assert_eq!(app.camera.focus, focus);
        app.wheel_zoom(size, pixels(-40.), TouchPhase::Moved, 2.);
        assert!((app.camera.zoom - 1.14f32.powf(-0.5)).abs() < 0.00001);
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
    fn perspective_zoom_and_drag_hold_the_projected_ground_point() -> crate::Result<()> {
        use std::f32::consts::{FRAC_PI_3, FRAC_PI_4, PI};
        let small = PhysicalSize::new(800, 500);
        let large = PhysicalSize::new(2400, 1480);
        for (size, yaw) in [
            (small, 0.),
            (large, FRAC_PI_4),
            (small, -FRAC_PI_3),
            (large, PI),
        ] {
            let mut app = open();
            let save = app.state.as_ref().unwrap().game.save();
            app.camera.perspective = true;
            app.camera.yaw = yaw;
            save_view(&mut app, KeyCode::BracketLeft)?;
            app.camera.perspective = false;
            app.camera.yaw = 0.;
            app.key(KeyCode::BracketLeft)?;
            assert!(app.camera.perspective);
            assert_eq!(app.camera.yaw, yaw);
            let ground = [65.25, 47.875];
            let (canvas, view, _) = app.pointer(size, app.state.as_ref().unwrap().game.world());
            assert!(view.projection.is_some());
            assert_eq!(view.yaw(), yaw);
            app.cursor = view.project_at(ground).0.map(|v| v * canvas.scale);
            close(coords(&app, size), ground);
            for dy in [3., -1., 0.4] {
                app.scroll(size, dy);
                close(coords(&app, size), ground);
            }
            assert!(app.camera.zoom > 1.);
            app.middle_button(size, true);
            assert!(app.grab.is_some());
            for [x, y] in [[0.45, 0.55], [0.57, 0.30]] {
                app.cursor = [size.width as f32 * x, size.height as f32 * y];
                app.pan_board(size);
                close(coords(&app, size), ground);
                let (_, view, cursor) = app.pointer(size, app.state.as_ref().unwrap().game.world());
                let (projected, _) = view.project_at(ground);
                for (actual, expected) in projected.into_iter().zip(cursor) {
                    assert!((actual - expected).abs() < 0.01, "{actual} vs {expected}");
                }
            }
            app.middle_button(size, false);
            assert!(app.inputs.is_empty());
            assert_eq!(app.state.as_ref().unwrap().game.save(), save);
        }
        Ok(())
    }

    #[test]
    fn rotated_zoom_and_drag_hold_a_raised_basin_tile() -> crate::Result<()> {
        let size = PhysicalSize::new(1200, 740);
        let mut app = client_on(Land::basin());
        app.camera.focus = [10.5, 10.5];
        let save = app.state.as_ref().unwrap().game.save();
        for _ in 0..3 {
            app.key(KeyCode::Semicolon)?;
        }
        assert!(app.camera.perspective);
        assert_eq!(app.camera.yaw.to_degrees().round(), 315.);
        let ground = [11.25, 12.5];
        let (c, view, _) = app.pointer(size, app.state.as_ref().unwrap().game.world());
        app.cursor = view.project_at(ground).0.map(|v| v * c.scale);
        app.scroll(size, 3.);
        assert!(app.camera.zoom > 1.);
        close(coords(&app, size), ground);
        app.middle_button(size, true);
        assert!(app.grab.is_some());
        app.cursor = [c.w * 0.5, (c.board_top() + c.board_bottom()) * 0.5].map(|v| v * c.scale);
        app.pan_board(size);
        close(app.camera.focus, ground);
        close(coords(&app, size), ground);
        app.middle_button(size, false);
        app.key(KeyCode::Quote)?;
        assert_eq!(app.camera.yaw.to_degrees().round(), 330.);
        app.key(KeyCode::Backslash)?;
        assert_eq!(app.camera.yaw, 0.);
        assert!(app.inputs.is_empty());
        assert_eq!(app.state.as_ref().unwrap().game.save(), save);
        Ok(())
    }

    #[test]
    fn shift_drag_rotates_from_the_grab_point_at_any_display_scale() -> crate::Result<()> {
        for (width, height) in [(600, 370), (1200, 740), (2400, 1480)] {
            let mut app = open();
            let size = PhysicalSize::new(width, height);
            let w = width as f32;
            app.camera.perspective = true;
            app.key(KeyCode::KeyS)?;
            let pending = app.inputs.clone();
            assert!(!pending.is_empty());
            let selected = app.selected.clone();
            let opening = app.state.as_ref().unwrap().game.save();
            let focus = app.camera.focus;
            app.cursor = [0.25 * w, height as f32 * 0.5];
            app.shift = true;
            app.middle_button(size, true);
            assert!(matches!(app.grab, Some(Grab::Turn { .. })));
            app.shift = false;
            for (fraction, expected) in [(0.5, 45.), (0.75, 90.), (0.125, 337.5), (0.25, 0.)] {
                app.cursor[0] = w * fraction;
                app.pan_board(size);
                app.rotate_gesture(size, 20.);
                assert!((app.camera.yaw.to_degrees() - expected).abs() < 0.001);
            }
            app.middle_button(size, false);
            assert!(app.grab.is_none());
            assert_eq!(app.camera.focus, focus);
            assert_eq!(app.selected, selected);
            assert_eq!(app.inputs, pending);
            assert_eq!(app.state.as_ref().unwrap().game.save(), opening);
        }
        Ok(())
    }

    #[test]
    fn trackpad_turn_is_surface_only_and_keeps_camera_tracking() -> crate::Result<()> {
        let (mut app, _) = tracking_halfway()?;
        let size = PhysicalSize::new(1200, 740);
        app.cursor = [600., 340.];
        app.camera.perspective = false;
        app.rotate_gesture(size, 30.);
        assert_eq!(app.camera.yaw, 0.);
        app.camera.perspective = true;
        let tracked = (app.camera.subject, app.camera.following);
        assert!(tracked.1.is_some());
        let before = app.state.as_ref().unwrap().game.save();
        app.rotate_gesture(size, 30.);
        assert!((app.camera.yaw.to_degrees() - 330.).abs() < 0.001);
        let yaw = app.camera.yaw;
        app.rotate_gesture(size, f32::NAN);
        app.dock.menu = true;
        app.rotate_gesture(size, 45.);
        app.dock.menu = false;
        app.cursor = [600., 730.];
        app.rotate_gesture(size, 45.);
        app.cursor = [600., 340.];
        app.camera.layer = super::super::Layer::Tunnel;
        app.rotate_gesture(size, 45.);
        app.camera.layer = super::super::Layer::Surface;
        assert_eq!(app.camera.yaw, yaw);
        app.rotate_gesture(size, -45.);
        assert!((app.camera.yaw.to_degrees() - 15.).abs() < 0.001);
        assert_eq!((app.camera.subject, app.camera.following), tracked);
        assert_eq!(app.state.as_ref().unwrap().game.save(), before);
        Ok(())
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
