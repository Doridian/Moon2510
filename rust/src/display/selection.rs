//! Selection is local. Peers and replays receive ordinary per-unit commands.
use super::{Advance, App, Canvas, ElementState, KeyCode, MouseButton, PhysicalSize, Result};
use moon2510::mission::Layer;
use moon2510::skirmish;
use moon2510::turns::ORDERS_PER_MACHINE;
use moon2510::world::{Command, Player, Pos, Unit, UnitId, World};
use std::collections::BTreeSet;

use std::time::{Duration, Instant};

#[derive(Default)]
pub(super) struct Clicks {
    pressed: Option<Instant>,
    previous: Option<(Instant, UnitId, [f32; 2], bool)>,
}

impl Clicks {
    // Match the 200 ms click and 400 ms pair windows from input.cpp.
    // Require the same vehicle, even if another crosses under the pointer.
    pub(super) fn release(&mut self, id: UnitId, at: [f32; 2], shift: bool, now: Instant) -> bool {
        let previous = self.previous.take();
        if !self
            .pressed
            .take()
            .is_some_and(|start| now.duration_since(start) <= Duration::from_millis(200))
        {
            return false;
        }
        if let Some((last, unit, [x, y], adding)) = previous
            && id == unit
            && shift == adding
            && now.duration_since(last) <= Duration::from_millis(400)
            && (x - at[0]).abs().max((y - at[1]).abs()) < 5.
        {
            return true;
        }
        self.previous = Some((now, id, at, shift));
        false
    }
}

pub(super) enum GroupOrder {
    Move(Pos),
    Waypoint(Pos),
    Advance(Advance, Pos),
    Hold,
    Attack(UnitId),
    Stop,
}

fn vehicle(u: &Unit) -> bool {
    u.building().is_none()
}

// A single vehicle gets the exact tile. Squads use the same spread as a
// normal move, then submit every destination in one validated gesture.
fn destinations(
    world: &World,
    player: Player,
    units: &[UnitId],
    to: Pos,
    command: impl Fn(UnitId, Pos) -> Command,
) -> Result<Vec<Command>> {
    if let [unit] = units {
        return Ok(vec![command(*unit, to)]);
    }
    let mut formation = skirmish::planned_formation(world, player, units, to);
    for order in &mut formation {
        let Command::Move { unit, to } = *order else {
            return Err("Unexpected formation order".into());
        };
        *order = command(unit, to);
    }
    Ok(formation)
}

pub(super) fn ground_weapon(world: &World, u: &Unit) -> bool {
    u.can_attack_ground()
        && (!(world.conquest()
            || world.lc2()
            || world.lc_outposts()
            || world.ed3()
            || world.ed5()
            || world.ed6()
            || world.ed8()
            || world.ed9()
            || world.ed10())
            || u.weapon_damage().is_some())
}

pub(super) fn can_fire(world: &World, u: &Unit, target: &Unit) -> bool {
    if !world.hostile(u.player(), target.player()) {
        return false;
    }
    if world.lc9_is_ion(u.id()) {
        return world.lc9_hq() == Some(target.id());
    }
    u.can_attack(target) && (target.airborne() || ground_weapon(world, u))
}

pub(super) fn toggle(
    selected: &mut BTreeSet<UnitId>,
    world: &World,
    hit: Option<&Unit>,
    shift: bool,
) {
    if !shift {
        selected.clear();
    }
    let Some(unit) = hit.filter(|u| !world.lc10_scripted(u.id())) else {
        return;
    };
    if selected.remove(&unit.id()) {
        return;
    }
    // Buildings keep their own single-selection command panels.
    if vehicle(unit) {
        selected.retain(|&id| world.unit(id).is_some_and(vehicle));
    } else {
        selected.clear();
    }
    selected.insert(unit.id());
}

impl App {
    fn visible_pair<'a>(
        &self,
        world: &'a World,
        player: Player,
        at: Pos,
        upper: bool,
    ) -> [Option<&'a Unit>; 2] {
        // A visible corner identifies the building, but only its drawn
        // cells are targets. Keep remembered LC3 emplacements clickable.
        let layer = self.camera.layer;
        let ground = world.visible_unit_at_on(player, layer, at).filter(|u| {
            u.building().is_none()
                || super::scene::structure_visible(world, player, u.player(), layer, at)
        });
        let air = if layer == Layer::Surface {
            world.visible_aircraft_at(player, at)
        } else {
            None
        };
        if upper { [air, ground] } else { [ground, air] }
    }

    pub(super) fn hover_unit<'a>(
        &self,
        world: &'a World,
        player: Player,
        at: Pos,
        upper: bool,
    ) -> Option<&'a Unit> {
        if self.selected.is_empty() {
            self.visible_pair(world, player, at, upper)
                .into_iter()
                .flatten()
                .next()
        } else {
            self.click_unit(world, player, at, upper, MouseButton::Right)
        }
    }

    // A stack draws the airborne unit above its ground neighbor. Prefer
    // the clicked half, then try the other visible slot for this gesture.
    pub(super) fn click_unit<'a>(
        &self,
        world: &'a World,
        player: Player,
        at: Pos,
        upper: bool,
        button: MouseButton,
    ) -> Option<&'a Unit> {
        let [first, second] = self.visible_pair(world, player, at, upper);
        let (Some(a), Some(b)) = (first, second) else {
            return first.or(second);
        };
        let pair = [a, b];
        if button == MouseButton::Left {
            return pair.into_iter().find(|u| u.player() == player);
        }
        let hostile = |target: &&Unit| world.hostile(player, target.player());
        let mut enemies = pair.into_iter().filter(hostile);
        enemies
            .clone()
            .find(|target| {
                (world.lc4_hq() == Some(target.id())
                    && world
                        .lc4_hacker()
                        .is_some_and(|id| self.selected.contains(&id)))
                    || self
                        .selected
                        .iter()
                        .any(|&id| world.unit(id).is_some_and(|u| can_fire(world, u, target)))
            })
            .or_else(|| enemies.next())
            .or(Some(pair[0]))
    }

    pub(super) fn single(&self) -> Option<UnitId> {
        if self.selected.len() == 1 {
            self.selected.first().copied()
        } else {
            None
        }
    }

    pub(super) fn selection_frame(&self) -> Option<(&World, Player)> {
        let state = self.state.as_ref()?;
        if state.auto
            || state.playback.is_some()
            || state.game.objective() != crate::Objective::None
            || self.displayed_finished(state)
        {
            return None;
        }
        Some((self.visible_world(state), state.player))
    }

    // GameInterface::select_like (src/selection.cpp). Match the projected
    // centers used for box selection, including split air/ground stacks.
    pub(super) fn select_visible(&mut self, key: KeyCode, size: PhysicalSize<u32>) -> Result<()> {
        let Some((world, player)) = self.selection_frame() else {
            return Ok(());
        };
        let accepts: fn(&Unit) -> bool = match key {
            KeyCode::KeyA => |_| true,
            KeyCode::KeyG => |u| !u.is_aircraft(),
            KeyCode::KeyF => Unit::is_aircraft,
            KeyCode::KeyM => |u| !crate::terminal::unarmed(u),
            KeyCode::KeyC => crate::terminal::unarmed,
            _ => return Ok(()),
        };
        let (c, view, _) = self.pointer(size, world);
        let stacks = view.stacks(world, player);
        let owned = |u: &Unit| u.player() == player && u.layer() == self.camera.layer && vehicle(u);
        let mut chosen: BTreeSet<_> = world
            .units()
            .filter(|u| owned(u) && accepts(u) && view.on_board(&c, view.placement(u, &stacks).0))
            .map(Unit::id)
            .collect();
        // An empty filter leaves the previous selection and gesture intact.
        if chosen.is_empty() {
            return Err("No matching vehicles in view".into());
        }
        if self.shift {
            chosen.extend(
                self.selected
                    .iter()
                    .copied()
                    .filter(|&id| world.unit(id).is_some_and(owned)),
            );
        }
        self.selected = chosen;
        self.selection_page = None;
        self.clicks = Clicks::default();
        self.drag_start = None;
        self.grab = None;
        self.panning_map = false;
        self.placing = None;
        self.advance = None;
        self.orbital = None;
        Ok(())
    }

    pub(super) fn selection_box(&self, c: &Canvas) -> Option<[f32; 4]> {
        let [x, y] = self.drag_start?.map(|v| v / c.scale);
        let [u, v] = self.cursor.map(|v| v / c.scale);
        if (x - u).abs().max((y - v).abs()) < 5. {
            return None;
        }
        Some([x.min(u), y.min(v), x.max(u), y.max(v)])
    }

    pub(super) fn pan_minimap(&mut self, size: PhysicalSize<u32>) -> bool {
        if !self.panning_map || self.bookmarks.open || self.viewing_results() {
            return false;
        }
        let Some(state) = &self.state else {
            return false;
        };
        let (_, view, cursor) = self.pointer(size, self.visible_world(state));
        let Some(focus) = view.minimap_focus(cursor) else {
            return false;
        };
        self.camera.focus = focus;
        self.camera.following = None;
        true
    }

    pub(super) fn select_button(
        &mut self,
        size: PhysicalSize<u32>,
        button: ElementState,
    ) -> Result<()> {
        self.panning_map = false;
        if self.replay_clean() {
            return Ok(());
        }
        if self.help_open || self.dock.menu || self.bookmarks.open || self.viewing_results() {
            if button == ElementState::Pressed {
                self.click(size, MouseButton::Left)?;
            }
            return Ok(());
        }
        let Some(state) = &self.state else {
            self.drag_start = None;
            return Ok(());
        };
        let world = self.visible_world(state);
        let (c, view, cursor) = self.pointer(size, world);
        if button == ElementState::Pressed {
            self.drag_start = None;
            if view.on_board(&c, cursor) {
                self.clicks.pressed = Some(super::presentation_time());
                self.drag_start = Some(self.cursor);
                return Ok(());
            }
            // A minimap drag cannot turn into a selection on the board.
            self.panning_map = view.minimap_focus(cursor).is_some();
            return self.click(size, MouseButton::Left);
        }
        if self.drag_start.is_none() {
            return Ok(());
        }
        let rect = self.selection_box(&c);
        self.drag_start = None;
        let Some([left, top, right, bottom]) = rect else {
            // A press on the board can only become a board click. Even a
            // sub-threshold drag can end over a button on the collapsed dock.
            if !view.on_board(&c, cursor) {
                self.clicks = Clicks::default();
                return Ok(());
            }
            return self.click(size, MouseButton::Left);
        };
        self.clicks = Clicks::default();
        self.placing = None;
        self.advance = None;
        self.orbital = None;
        self.selected
            .retain(|&id| self.shift && world.unit(id).is_some_and(vehicle));
        let stacks = view.stacks(world, state.player);
        for unit in world.units().filter(|u| {
            u.player() == state.player
                && !world.lc10_scripted(u.id())
                && u.layer() == self.camera.layer
                && vehicle(u)
        }) {
            let [x, y] = view.placement(unit, &stacks).0;
            if (left..=right).contains(&x)
                && (top..=bottom).contains(&y)
                && view.on_board(&c, [x, y])
            {
                self.selected.insert(unit.id());
            }
        }
        Ok(())
    }

    pub(super) fn can_attack_move(&self, world: &World, player: Player) -> bool {
        self.selected.iter().any(|&id| {
            world
                .unit(id)
                .is_some_and(|u| u.player() == player && u.layer() == self.camera.layer)
                && world.can_attack_move(id)
        })
    }

    pub(super) fn begin_advance(&mut self, kind: Advance) -> Result<()> {
        let Some(state) = &self.state else {
            return Ok(());
        };
        if state.auto || state.finished() || state.game.objective() != crate::Objective::None {
            return Ok(());
        }
        if !self.can_attack_move(self.visible_world(state), state.player) {
            return Err("Select an armed vehicle for this order".into());
        }
        self.drag_start = None;
        self.placing = None;
        self.advance = Some(kind);
        Ok(())
    }

    pub(super) fn group_order(&mut self, order: GroupOrder) -> Result<()> {
        let Some(state) = &self.state else {
            return Ok(());
        };
        if state.auto || state.finished() {
            return Ok(());
        }
        // Holding targets the tile where the next turn starts. An earlier
        // presentation frame could otherwise send a moving unit backwards.
        let world = if matches!(order, GroupOrder::Hold) {
            state.game.world()
        } else {
            self.visible_world(state)
        };
        let units: Vec<_> = self
            .selected
            .iter()
            .filter_map(|&id| world.unit(id))
            .filter(|u| {
                u.player() == state.player
                    && !world.lc10_scripted(u.id())
                    && u.layer() == self.camera.layer
                    && vehicle(u)
                    && world.lc4_arrival(u) != Some(0)
                    && u.construction().is_none()
                    && !world.shaft_busy(u.id())
            })
            .filter(|u| match order {
                GroupOrder::Waypoint(_) => world.can_waypoint(u.id()),
                GroupOrder::Advance(..) | GroupOrder::Hold => world.can_attack_move(u.id()),
                GroupOrder::Attack(target) => {
                    world.unit(target).is_some_and(|t| can_fire(world, u, t))
                }
                _ => true,
            })
            .map(Unit::id)
            .collect();
        if units.len() > ORDERS_PER_MACHINE as usize {
            return Err(format!("Select at most {ORDERS_PER_MACHINE} vehicles").into());
        }
        let commands = match order {
            GroupOrder::Attack(target) => units
                .into_iter()
                .map(|unit| Command::Attack { unit, target })
                .collect(),
            GroupOrder::Move(at) => skirmish::planned_formation(world, state.player, &units, at),
            GroupOrder::Waypoint(to) => {
                destinations(world, state.player, &units, to, |unit, to| {
                    Command::Waypoint { unit, to }
                })?
            }
            GroupOrder::Advance(kind, to) => {
                destinations(world, state.player, &units, to, |unit, to| match kind {
                    Advance::AttackMove => Command::AttackMove { unit, to },
                    Advance::Patrol => Command::Patrol { unit, to },
                })?
            }
            GroupOrder::Hold => units
                .into_iter()
                .filter_map(|unit| world.unit(unit))
                .map(|u| Command::AttackMove {
                    unit: u.id(),
                    to: u.pos(),
                })
                .collect(),
            GroupOrder::Stop => units
                .into_iter()
                .map(|unit| Command::Stop { unit })
                .collect(),
        };
        self.queue_gesture(&commands, matches!(order, GroupOrder::Hold))
    }

    // Render a pending hold on the displayed vehicle. The destination in
    // the input buffer remains the confirmed position for the next turn.
    pub(super) fn displayed_inputs(&self, world: &World) -> std::borrow::Cow<'_, [Command]> {
        let mut inputs = std::borrow::Cow::Borrowed(self.inputs.as_slice());
        if self.frame_index < super::TICKS_PER_TURN {
            for gesture in self.undo.iter().filter(|g| g.hold) {
                for cmd in &mut inputs.to_mut()[gesture.range.clone()] {
                    if let Command::AttackMove { unit, to } = cmd
                        && let Some(u) = world.unit(*unit)
                    {
                        *to = u.pos();
                    }
                }
            }
        }
        inputs
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::display::tests::client;
    use moon2510::{land::Land, session::Session, world::Player};

    const SIZE: PhysicalSize<u32> = PhysicalSize::new(2400, 1480);

    fn point(app: &mut App, x: u16, y: u16) {
        let state = app.state.as_ref().unwrap();
        let (c, view, _) = app.pointer(SIZE, app.visible_world(state));
        app.cursor = view.center(Pos { x, y }).map(|p| p * c.scale);
    }

    fn left_click(app: &mut App, x: u16, y: u16) {
        point(app, x, y);
        app.select_button(SIZE, ElementState::Pressed).unwrap();
        app.select_button(SIZE, ElementState::Released).unwrap();
    }

    #[test]
    #[ignore = "requires installed interface assets"]
    fn short_board_drag_onto_run_does_not_start_play() -> Result<()> {
        let mut app = client();
        let data = crate::archive(std::env::var("MOON_WD")?)?;
        app.interface = crate::display::interface::load(&data, app.state.as_ref().unwrap());
        assert!(app.interface.is_some());
        app.dock.panel = false;
        for size in [PhysicalSize::new(1200, 740), SIZE] {
            let scale = Canvas::new(size.width, size.height).scale;
            let running = app.running;
            app.cursor = [1060. * scale, 707. * scale];
            app.select_button(size, ElementState::Pressed)?;
            assert!(app.drag_start.is_some());
            app.cursor[1] = 711. * scale;
            app.select_button(size, ElementState::Released)?;
            assert_eq!(app.running, running);
            assert!(app.drag_start.is_none() && app.clicks.pressed.is_none());

            // A new press on the same control must still toggle it exactly once.
            app.select_button(size, ElementState::Pressed)?;
            assert_ne!(app.running, running);
            app.select_button(size, ElementState::Released)?;
            assert_ne!(app.running, running);
        }
        Ok(())
    }

    #[test]
    fn perspective_orders_land_on_slopes_and_keep_the_same_turn() -> crate::Result<()> {
        let mut data = b"LD\0\x03".to_vec();
        for n in [32_u32, 16, 0, 0, 0] {
            data.extend(n.to_le_bytes());
        }
        for y in 0..16 {
            for x in 0..32 {
                let z = 1500_u16 + 19 * x + 30 * y;
                data.extend(z.to_le_bytes());
            }
        }
        data.extend([0; 5 * 32 * 16 + 4]);
        let mut w = World::new(Land::parse(&data, None)?, 4);
        let unit = w.spawn(Player(0), Pos { x: 13, y: 6 })?;
        w.spawn(Player(1), Pos { x: 24, y: 6 })?;
        let mut state = client().state.unwrap();
        state.game = Session::new(w, 2)?;
        let saved = state.game.save();
        let mut app = App::new(state);
        app.camera.focus = [14.5, 7.5];
        let to = Pos { x: 15, y: 8 };
        for _ in 0..6 {
            app.key(KeyCode::Quote)?;
        }
        app.key(KeyCode::ArrowRight)?;
        assert_eq!(app.camera.focus, [14.5, 3.5]);
        app.key(KeyCode::ArrowLeft)?;
        assert_eq!(app.camera.focus, [14.5, 7.5]);
        for zoom in [0.4, 1., 1.8] {
            app.camera.zoom = zoom;
            for _ in 0..2 {
                app.key(KeyCode::Backquote)?;
                app.selected.clear();
                left_click(&mut app, 13, 6);
                assert_eq!(app.single(), Some(unit));
                point(&mut app, to.x, to.y);
                app.click(SIZE, MouseButton::Right)?;
                assert_eq!(app.inputs, [Command::Move { unit, to }]);
                app.key(KeyCode::Backspace)?;
                assert_eq!(app.state.as_ref().unwrap().game.save(), saved);
            }
        }
        Ok(())
    }

    fn squad() -> (App, [UnitId; 2], UnitId) {
        let mut w = World::new(Land::flat(32, 16).unwrap(), 4);
        let a = w.spawn(Player(0), Pos { x: 3, y: 5 }).unwrap();
        let b = w.spawn(Player(0), Pos { x: 5, y: 5 }).unwrap();
        w.spawn_factory(Player(0), Pos { x: 4, y: 5 }).unwrap();
        let enemy = w.spawn(Player(1), Pos { x: 5, y: 7 }).unwrap();
        w.spawn(Player(1), Pos { x: 23, y: 5 }).unwrap();
        let mut state = client().state.unwrap();
        state.game = Session::new(w, 2).unwrap().with_fog().unwrap();
        let mut app = App::new(state);
        // Drag in reverse over a factory and an enemy on a high-DPI display.
        point(&mut app, 6, 8);
        app.select_button(SIZE, ElementState::Pressed).unwrap();
        point(&mut app, 2, 4);
        assert!(
            app.selection_box(&Canvas::new(SIZE.width, SIZE.height))
                .is_some()
        );
        app.select_button(SIZE, ElementState::Released).unwrap();
        assert_eq!(app.selected, BTreeSet::from([a, b]));
        (app, [a, b], enemy)
    }

    #[test]
    fn visible_filters_use_projected_centers_and_preserve_pending_orders() -> Result<()> {
        use KeyCode::{Backspace, KeyA, KeyC, KeyF, KeyG, KeyM, KeyW};
        let (mut app, [a, b], enemy) = squad();
        app.key(KeyW)?;
        let before = app.state.as_ref().unwrap().game.save();
        let orders = app.inputs.clone();
        assert!(!orders.is_empty());
        for key in [KeyA, KeyG, KeyM] {
            app.selected.clear();
            app.select_visible(key, SIZE)?;
            // The rectangle also contains a factory and an enemy.
            assert_eq!(app.selected, BTreeSet::from([a, b]));
        }
        app.advance = Some(Advance::Patrol);
        for key in [KeyC, KeyF] {
            assert!(app.select_visible(key, SIZE).is_err());
            assert_eq!(app.selected, BTreeSet::from([a, b]));
            assert_eq!(app.advance, Some(Advance::Patrol));
        }
        // A is two tiles away, just beyond the viewport at this zoom.
        app.camera.perspective = true;
        app.camera.yaw = std::f32::consts::PI;
        app.camera.focus = [5.5, 5.5];
        app.camera.zoom = 5.;
        app.select_visible(KeyA, SIZE)?;
        assert_eq!(app.single(), Some(b));
        assert!(app.advance.is_none());
        app.selected = [a, enemy].into();
        app.shift = true;
        app.select_visible(KeyG, SIZE)?;
        assert_eq!(app.selected, BTreeSet::from([a, b]));
        assert_eq!(app.camera.focus, [5.5, 5.5]);
        assert_eq!(app.inputs, orders);
        assert_eq!(app.state.as_ref().unwrap().game.save(), before);
        app.shift = false;
        app.key(Backspace)?;
        assert!(app.inputs.is_empty());
        Ok(())
    }

    #[test]
    fn visible_filters_respect_layer_ownership_and_manual_control() -> Result<()> {
        let mut state = client().state.unwrap();
        state.game = Session::new(crate::terminal::tunnel_fixture(), 2)?;
        let mut app = App::new(state);
        app.shift = true;
        for layer in [Layer::Surface, Layer::Tunnel] {
            app.camera.layer = layer;
            app.select_visible(KeyCode::KeyA, SIZE)?;
            let unit = app
                .state
                .as_ref()
                .unwrap()
                .game
                .world()
                .unit(app.single().unwrap())
                .unwrap();
            assert_eq!(unit.layer(), layer);
        }
        let mut state = client().state.unwrap();
        state.game = crate::terminal::team_fixture()?;
        let mut app = App::new(state);
        app.select_visible(KeyCode::KeyA, SIZE)?;
        let state = app.state.as_ref().unwrap();
        assert_eq!(app.selected.len(), 2);
        assert!(
            app.selected
                .iter()
                .all(|&id| state.game.world().unit(id).unwrap().player() == state.player)
        );

        let mut state = client().state.unwrap();
        state.game = skirmish::builders(2, 12)?;
        let mut app = App::new(state);
        let builder = app.single().unwrap();
        app.selected.clear();
        app.state.as_mut().unwrap().auto = true;
        app.select_visible(KeyCode::KeyC, SIZE)?;
        assert!(app.selected.is_empty());
        app.state.as_mut().unwrap().auto = false;
        app.select_visible(KeyCode::KeyC, SIZE)?;
        assert_eq!(app.single(), Some(builder));
        assert!(app.select_visible(KeyCode::KeyM, SIZE).is_err());
        assert_eq!(app.single(), Some(builder));
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_courier_is_a_visible_aircraft_even_on_the_ground() -> Result<()> {
        let mut state = client().state.unwrap();
        let (game, courier) = crate::terminal::empty_courier()?;
        let unit = game.world().unit(courier).unwrap();
        assert!(!unit.airborne());
        let at = unit.pos();
        state.player = unit.player();
        state.game = game;
        let mut app = App::new(state);
        app.camera.focus = [f32::from(at.x) + 0.5, f32::from(at.y) + 0.5];
        for key in [KeyCode::KeyF, KeyCode::KeyC] {
            app.selected.clear();
            app.select_visible(key, SIZE)?;
            assert!(app.selected.contains(&courier));
        }
        for key in [KeyCode::KeyG, KeyCode::KeyM] {
            app.selected.clear();
            let _ = app.select_visible(key, SIZE);
            assert!(!app.selected.contains(&courier));
        }
        Ok(())
    }

    #[test]
    fn repeated_click_requires_two_short_clicks_on_the_same_vehicle() {
        let (_, [a, b], _) = squad();
        let base = crate::display::presentation_time();
        let mut clicks = Clicks::default();
        let mut click = |start, end, id, x, shift| {
            clicks.pressed = Some(base + Duration::from_millis(start));
            clicks.release(id, [x, 40.], shift, base + Duration::from_millis(end))
        };
        assert!(!click(0, 200, a, 10., false));
        assert!(click(400, 600, a, 14., false));
        assert!(!click(650, 680, a, 10., false));
        assert!(!click(700, 901, a, 10., false));
        assert!(!click(910, 930, a, 10., false));
        assert!(!click(1300, 1331, a, 10., false));
        assert!(!click(1340, 1360, b, 10., false));
        assert!(!click(1370, 1390, b, 15., false));
        assert!(!click(1400, 1420, b, 15., true));
        assert!(click(1430, 1450, b, 15., true));
    }

    #[test]
    fn double_click_selects_matching_vehicles_in_view_and_leaves_orders_alone() -> crate::Result<()>
    {
        let (mut app, [a, b], _) = squad();
        app.key(KeyCode::KeyW)?;
        let orders = app.inputs.clone();
        let saved = app.state.as_ref().unwrap().game.save();
        left_click(&mut app, 3, 5);
        assert_eq!(app.single(), Some(a));
        left_click(&mut app, 3, 5);
        assert_eq!(app.selected, BTreeSet::from([a, b]));
        assert_eq!(app.inputs, orders);
        assert!(app.state.as_ref().unwrap().game.save() == saved);
        app.key(KeyCode::Backspace)?;
        assert!(app.inputs.is_empty());
        // Place the left edge of the view between the two tanks.
        app.camera.zoom = 5.;
        let state = app.state.as_ref().unwrap();
        let (c, view, _) = app.pointer(SIZE, state.game.world());
        app.camera.focus = [
            4.5 + c.w * 0.5
                / (view.center(Pos { x: 1, y: 0 })[0] - view.center(Pos { x: 0, y: 0 })[0]),
            5.5,
        ];
        let (_, view, _) = app.pointer(SIZE, state.game.world());
        assert!(!view.on_board(&c, view.center(Pos { x: 3, y: 5 })));
        left_click(&mut app, 5, 5);
        left_click(&mut app, 5, 5);
        assert_eq!(app.single(), Some(b));
        Ok(())
    }

    #[test]
    fn teammates_are_visible_but_cannot_be_selected_or_attacked() -> crate::Result<()> {
        let mut state = client().state.unwrap();
        state.game = crate::terminal::team_fixture()?;
        let mut app = App::new(state);
        left_click(&mut app, 10, 3);
        assert!(app.selected.is_empty());
        left_click(&mut app, 3, 3);
        for count in 1..=2 {
            assert_eq!(app.selected.len(), count);
            point(&mut app, 10, 3);
            assert!(
                app.click(SIZE, MouseButton::Right)
                    .unwrap_err()
                    .to_string()
                    .contains("allied")
            );
            assert!(app.inputs.is_empty());
            if count == 1 {
                app.shift = true;
                left_click(&mut app, 3, 4);
                app.shift = false;
            }
        }
        point(&mut app, 14, 3);
        app.click(SIZE, MouseButton::Right)?;
        assert_eq!(app.inputs.len(), 2);
        assert!(
            app.inputs
                .iter()
                .all(|cmd| matches!(cmd, Command::Attack { target, .. } if target.get() == 4))
        );
        Ok(())
    }

    #[test]
    fn shift_toggles_vehicles_and_buildings_keep_single_shortcuts() {
        let (mut app, [a, b], _) = squad();
        app.shift = true;
        left_click(&mut app, 3, 5);
        assert_eq!(app.single(), Some(b));
        left_click(&mut app, 3, 5);
        left_click(&mut app, 5, 7);
        assert_eq!(app.selected, BTreeSet::from([a, b]));
        left_click(&mut app, 4, 5);
        let factory = app.single().unwrap();
        app.key(KeyCode::KeyB).unwrap();
        assert_eq!(app.inputs, [Command::Produce { unit: factory }]);
    }

    #[test]
    fn control_click_appends_after_a_pending_move_and_shift_still_replaces() -> crate::Result<()> {
        let (mut app, [unit, _], _) = squad();
        left_click(&mut app, 3, 5);
        point(&mut app, 7, 6);
        app.click(SIZE, MouseButton::Right)?;
        assert_eq!(
            app.inputs,
            [Command::Move {
                unit,
                to: Pos { x: 7, y: 6 }
            }]
        );
        app.assign_group = true;
        // The pending first move already occupies one of the eight slots.
        for x in 8..=14 {
            point(&mut app, x, 6);
            app.click(SIZE, MouseButton::Right)?;
            assert_eq!(
                app.inputs.last(),
                Some(&Command::Waypoint {
                    unit,
                    to: Pos { x, y: 6 }
                })
            );
        }
        let full = app.inputs.clone();
        point(&mut app, 15, 6);
        assert!(app.click(SIZE, MouseButton::Right).is_err());
        assert_eq!(app.inputs, full);
        app.shift = true;
        app.click(SIZE, MouseButton::Right)?;
        assert_eq!(
            app.inputs.last(),
            Some(&Command::Move {
                unit,
                to: Pos { x: 15, y: 6 }
            })
        );
        app.shift = false;
        point(&mut app, 16, 6);
        app.click(SIZE, MouseButton::Right)?;
        assert_eq!(
            app.inputs.last(),
            Some(&Command::Waypoint {
                unit,
                to: Pos { x: 16, y: 6 }
            })
        );
        app.key(KeyCode::Backspace)?;
        app.key(KeyCode::Backspace)?;
        assert_eq!(app.inputs, full);
        app.key(KeyCode::Backspace)?;
        assert_eq!(app.inputs, full[..7]);
        Ok(())
    }

    #[test]
    fn control_routes_builders_without_overriding_active_placement() -> crate::Result<()> {
        use moon2510::world::Building;
        let mut state = client().state.unwrap();
        state.game = skirmish::builders(2, 5)?;
        let mut app = App::new(state);
        let unit = app.single().unwrap();
        let to = Pos { x: 10, y: 9 };
        app.assign_group = true;
        point(&mut app, to.x, to.y);
        app.click(SIZE, MouseButton::Right)?;
        assert_eq!(app.inputs, [Command::Waypoint { unit, to }]);
        app.key(KeyCode::Backspace)?;
        app.choose_building(Building::PowerPlant)?;
        app.click(SIZE, MouseButton::Right)?;
        assert_eq!(
            app.inputs,
            [Command::Construct {
                unit,
                at: to,
                building: Building::PowerPlant
            }]
        );
        Ok(())
    }

    #[test]
    fn waypoint_formation_skips_ineligible_slots_and_undoes_together() -> crate::Result<()> {
        let (mut app, units, enemy) = squad();
        let to = Pos { x: 23, y: 5 };
        point(&mut app, to.x, to.y);
        let state = app.state.as_ref().unwrap();
        let world = app.visible_world(state);
        assert!(!world.visible(state.player, to));
        let building = world.units().find(|u| u.is_factory()).unwrap().id();
        let formation = skirmish::formation(world, state.player, &units, to);
        let before = state.game.save();
        app.selected.extend([building, enemy]);
        app.assign_group = true;
        app.click(SIZE, MouseButton::Right)?;
        assert_eq!(app.inputs.len(), 2);
        for (actual, expected) in app.inputs.iter().zip(formation) {
            let Command::Move { unit, to } = expected else {
                panic!("expected a formation move")
            };
            assert_eq!(*actual, Command::Waypoint { unit, to });
        }
        let opening = app.inputs.clone();
        point(&mut app, 12, 8);
        app.click(SIZE, MouseButton::Right)?;
        assert_eq!(app.inputs.len(), 4);
        app.key(KeyCode::Backspace)?;
        assert_eq!(app.inputs, opening);
        app.key(KeyCode::Backspace)?;
        assert!(app.inputs.is_empty() && app.undo.is_empty());
        assert_eq!(app.state.as_ref().unwrap().game.save(), before);
        Ok(())
    }

    #[test]
    fn busy_member_rejects_a_waypoint_gesture_until_stopped() -> crate::Result<()> {
        let (mut app, [_, unit], target) = squad();
        let attack = Command::Attack { unit, target };
        app.queue(&[attack])?;
        app.assign_group = true;
        point(&mut app, 10, 6);
        assert!(app.click(SIZE, MouseButton::Right).is_err());
        assert_eq!(app.inputs, [attack]);
        app.queue(&[Command::Stop { unit }])?;
        app.click(SIZE, MouseButton::Right)?;
        assert!(matches!(
            &app.inputs[2..],
            [Command::Waypoint { .. }, Command::Waypoint { .. }]
        ));
        app.key(KeyCode::Backspace)?;
        app.key(KeyCode::Backspace)?;
        assert_eq!(app.inputs, [attack]);
        app.key(KeyCode::Backspace)?;
        assert!(app.inputs.is_empty());
        Ok(())
    }

    #[test]
    fn attack_move_uses_eligible_formation_slots_and_one_undo() -> crate::Result<()> {
        let (mut app, units, enemy) = squad();
        let to = Pos { x: 23, y: 5 };
        point(&mut app, to.x, to.y);
        let state = app.state.as_ref().unwrap();
        let w = app.visible_world(state);
        assert!(!w.visible(state.player, to));
        let moves = skirmish::formation(w, state.player, &units, to);
        let before = state.game.save();
        // Stale or ineligible entries must not reserve a formation slot.
        let building = w.units().find(|u| u.is_factory()).unwrap().id();
        app.selected.extend([building, enemy]);
        app.key(KeyCode::KeyA)?;
        assert_eq!(app.advance, Some(super::Advance::AttackMove));
        app.click(SIZE, MouseButton::Right)?;
        assert!(app.advance.is_none());
        assert_eq!(app.inputs.len(), 2);
        for (actual, movement) in app.inputs.iter().zip(moves) {
            let Command::Move { unit, to } = movement else {
                panic!("expected a formation move")
            };
            assert_eq!(*actual, Command::AttackMove { unit, to });
        }
        app.key(KeyCode::Backspace)?;
        assert!(app.inputs.is_empty());
        assert_eq!(app.state.as_ref().unwrap().game.save(), before);
        Ok(())
    }

    #[test]
    fn hold_guards_each_eligible_tile_and_undo_restores_pending_moves() -> crate::Result<()> {
        let (mut app, units, enemy) = squad();
        app.group_order(GroupOrder::Move(Pos { x: 17, y: 9 }))?;
        let moves = app.inputs.clone();
        assert_eq!(moves.len(), 2);
        let w = app.state.as_ref().unwrap().game.world();
        let factory = w.units().find(|u| u.is_factory()).unwrap().id();
        let expected = units.map(|unit| Command::AttackMove {
            unit,
            to: w.unit(unit).unwrap().pos(),
        });
        app.selected.extend([factory, enemy]);
        app.key(KeyCode::KeyW)?;
        assert_eq!(app.inputs[moves.len()..], expected);
        app.key(KeyCode::Backspace)?;
        assert_eq!(app.inputs, moves);
        app.selected = [factory, enemy].into();
        assert!(app.group_order(GroupOrder::Hold).is_err());
        assert_eq!(app.inputs, moves);
        Ok(())
    }

    #[test]
    fn hold_uses_the_confirmed_position_during_turn_playback() -> crate::Result<()> {
        let mut w = World::new(Land::flat(32, 16)?, 4);
        let unit = w.spawn(Player(0), Pos { x: 3, y: 5 })?;
        w.spawn(Player(1), Pos { x: 27, y: 5 })?;
        let mut state = client().state.unwrap();
        state.game = Session::new(w, 2)?;
        let mut app = App::new(state);
        app.queue(&[Command::Move {
            unit,
            to: Pos { x: 16, y: 5 },
        }])?;
        app.submit()?;
        let state = app.state.as_ref().unwrap();
        let to = state.game.world().unit(unit).unwrap().pos();
        assert_ne!(app.visible_world(state).unit(unit).unwrap().pos(), to);
        app.key(KeyCode::KeyW)?;
        let hold = Command::AttackMove { unit, to };
        assert_eq!(app.inputs, [hold]);
        let displayed = |app: &App| {
            let w = app.visible_world(app.state.as_ref().unwrap());
            (
                app.displayed_inputs(w).into_owned(),
                Command::AttackMove {
                    unit,
                    to: w.unit(unit).unwrap().pos(),
                },
            )
        };
        let (orders, marker) = displayed(&app);
        assert_eq!(orders, [marker]);
        assert_ne!(marker, hold);
        // An explicit destination at the very same tile remains visible.
        app.queue(&[hold])?;
        assert_eq!(displayed(&app).0, [marker, hold]);
        app.key(KeyCode::Backspace)?;
        for index in 1..=crate::display::TICKS_PER_TURN {
            app.show_frame(index);
            let (orders, marker) = displayed(&app);
            assert_eq!(orders, [marker]);
            assert_eq!(app.inputs, [hold]);
        }
        app.submit()?;
        let guard = app.state.as_ref().unwrap().game.world().unit(unit).unwrap();
        assert_eq!(guard.pos(), to);
        assert_eq!(guard.command(), Some(hold));
        Ok(())
    }

    #[test]
    fn patrol_replaces_the_pending_cursor_and_undo_clears_the_route_group() -> crate::Result<()> {
        let (mut app, units, _) = squad();
        point(&mut app, 23, 5);
        let state = app.state.as_ref().unwrap();
        let expected = skirmish::formation(
            app.visible_world(state),
            state.player,
            &units,
            Pos { x: 23, y: 5 },
        );
        app.key(KeyCode::KeyA)?;
        app.key(KeyCode::KeyQ)?;
        assert_eq!(app.advance, Some(super::Advance::Patrol));
        app.click(SIZE, MouseButton::Right)?;
        assert_eq!(app.inputs.len(), 2);
        for (actual, movement) in app.inputs.iter().zip(expected) {
            let Command::Move { unit, to } = movement else {
                panic!("expected a move")
            };
            assert_eq!(*actual, Command::Patrol { unit, to });
        }
        app.key(KeyCode::Backspace)?;
        assert!(app.inputs.is_empty());
        app.key(KeyCode::KeyQ)?;
        app.key(KeyCode::KeyQ)?;
        assert!(app.advance.is_none());
        Ok(())
    }

    #[test]
    fn attack_move_targets_terrain_and_cancel_preserves_prior_orders() -> crate::Result<()> {
        let (mut app, [unit, _], enemy) = squad();
        left_click(&mut app, 3, 5);
        point(&mut app, 5, 7);
        app.key(KeyCode::KeyA)?;
        app.click(SIZE, MouseButton::Right)?;
        let order = Command::AttackMove {
            unit,
            to: Pos { x: 5, y: 7 },
        };
        assert_eq!(app.inputs, [order]);
        for key in [KeyCode::Escape, KeyCode::KeyA, KeyCode::Backspace] {
            app.key(KeyCode::KeyA)?;
            app.key(key)?;
            assert!(app.advance.is_none());
            assert_eq!(app.inputs, [order]);
        }
        app.key(KeyCode::KeyA)?;
        left_click(&mut app, 4, 5);
        assert!(app.advance.is_none());
        assert!(app.key(KeyCode::KeyA).is_err());
        app.selected = [enemy].into();
        assert!(app.key(KeyCode::KeyA).is_err());
        assert!(app.advance.is_none());
        assert_eq!(app.inputs, [order]);
        Ok(())
    }

    #[test]
    fn group_orders_respect_fog_and_undo_whole_gestures() {
        let (mut app, units, target) = squad();
        point(&mut app, 23, 5);
        app.click(SIZE, MouseButton::Right).unwrap();
        let moves = app.inputs.clone();
        assert!(
            matches!(moves.as_slice(), [Command::Move{to:a,..}, Command::Move{to:b,..}] if a != b)
        );
        point(&mut app, 5, 7);
        app.click(SIZE, MouseButton::Right).unwrap();
        assert_eq!(
            app.inputs[2..],
            units.map(|unit| Command::Attack { unit, target })
        );
        app.shift = true;
        app.click(SIZE, MouseButton::Right).unwrap();
        assert!(matches!(
            &app.inputs[4..],
            [Command::Move { .. }, Command::Move { .. }]
        ));
        app.key(KeyCode::Backspace).unwrap();
        app.shift = false;
        app.key(KeyCode::KeyS).unwrap();
        assert_eq!(app.inputs[4..], units.map(|unit| Command::Stop { unit }));
        app.key(KeyCode::Backspace).unwrap();
        app.key(KeyCode::Backspace).unwrap();
        assert_eq!(app.inputs, moves);
        app.submit().unwrap();
        assert!(app.inputs.is_empty() && app.undo.is_empty());
    }

    #[test]
    fn casualties_leave_the_group_on_their_visible_tick() {
        let mut w = World::new(Land::flat(32, 16).unwrap(), 4);
        let target = w.spawn(Player(0), Pos { x: 8, y: 8 }).unwrap();
        let survivor = w.spawn(Player(0), Pos { x: 24, y: 8 }).unwrap();
        for (x, y) in [(2, 8), (14, 8), (8, 2), (8, 14), (2, 2), (14, 14)] {
            let unit = w.spawn(Player(1), Pos { x, y }).unwrap();
            w.issue(Player(1), Command::Attack { unit, target })
                .unwrap();
        }
        let mut state = client().state.unwrap();
        state.game = Session::new(w, 2).unwrap();
        let mut app = App::new(state);
        app.selected.insert(survivor);
        let game = &mut app.state.as_mut().unwrap().game;
        game.advance(crate::Host::new(2).unwrap().seal().unwrap())
            .unwrap();
        assert!(game.world().unit(target).is_none());
        app.after_turn();
        assert_eq!(app.selected, BTreeSet::from([target, survivor]));
        for _ in 1..super::super::TICKS_PER_TURN {
            app.present(app.next).unwrap();
            let visible = app.visible_world(app.state.as_ref().unwrap());
            assert_eq!(
                app.selected.contains(&target),
                visible.unit(target).is_some()
            );
        }
        assert_eq!(app.single(), Some(survivor));
    }

    #[test]
    fn group_over_budget_never_partially_queues() {
        let (mut app, [unit, _], _) = squad();
        let previous = vec![Command::Stop { unit }; ORDERS_PER_MACHINE as usize - 1];
        app.queue(&previous).unwrap();
        assert!(app.key(KeyCode::KeyS).is_err());
        assert_eq!(app.inputs, previous);
        app.key(KeyCode::Backspace).unwrap();
        assert!(app.inputs.is_empty());
    }
}
