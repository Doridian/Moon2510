//! Tactical view and minimap share the same owner and visibility checks.
use super::{
    BTreeMap, Canvas, Command, OrderMarker, Player, Pos, Unit, UnitId, World, visible_orders,
};
use crate::display::App;

#[derive(Debug, Clone, Copy, Default, PartialEq, Eq)]
pub(in crate::display) enum OrderDisplay {
    #[default]
    Selection,
    All,
    Off,
}

impl OrderDisplay {
    pub(in crate::display) fn label(self) -> &'static str {
        match self {
            Self::Selection => "Selection + pending",
            Self::All => "All owned units",
            Self::Off => "Off",
        }
    }

    pub(in crate::display) fn cycle(&mut self, forward: bool) {
        *self = match (*self, forward) {
            (Self::Selection, true) | (Self::Off, false) => Self::All,
            (Self::All, true) | (Self::Selection, false) => Self::Off,
            (Self::Off, true) | (Self::All, false) => Self::Selection,
        };
    }
}

// Projected endpoints may be hundreds of thousands of pixels outside
// the view. Intersect the ray with the board before generating geometry.
// Advance by whole dash periods to keep the same pattern when panning.
pub(super) fn dashed_order(c: &mut Canvas, [x, y]: [f32; 2], to: [f32; 2], gap: f32, color: u32) {
    let dx = to[0] - x;
    let dy = to[1] - y;
    let length = dx.hypot(dy);
    if length <= 2. * gap || !length.is_finite() {
        return;
    }
    let (u, v) = (dx / length, dy / length);
    let end = length - gap;
    let (mut first, mut last) = (gap, end);
    for (origin, step, min, max) in [
        (x, u, -1., c.w + 1.),
        (y, v, c.board_top() - 1., c.board_bottom() + 1.),
    ] {
        if step == 0. {
            if !(min..=max).contains(&origin) {
                return;
            }
            continue;
        }
        let a = (min - origin) / step;
        let b = (max - origin) / step;
        first = first.max(a.min(b));
        last = last.min(a.max(b));
    }
    if first > last {
        return;
    }
    let at = |d: f32| [x + d * u, y + d * v];
    let start = ((first - gap) / 11.).floor() as usize;
    let stop = ((last - gap) / 11.).ceil() as usize;
    for i in start..stop {
        let d = gap + i as f32 * 11.;
        c.line(at(d), at((d + 6.).min(end)), 1.8, color);
    }
}

impl App {
    pub(super) fn order_markers(
        &self,
        world: &World,
        player: Player,
    ) -> BTreeMap<UnitId, OrderMarker> {
        let pending = self.displayed_inputs(world);
        let mut markers = if self.order_display == OrderDisplay::All {
            let own = world
                .units()
                .filter(|u| u.player() == player && u.layer() == self.camera.layer)
                .map(Unit::id);
            visible_orders(world, player, own, &pending)
        } else {
            visible_orders(world, player, self.selected.iter().copied(), &pending)
        };
        if self.order_display != OrderDisplay::Off {
            return_sites(world, player, &mut markers);
        }
        markers
    }
}

// Resolve once for both maps, after merging unsent commands and filtering
// other players. The mine's own resource tile need never be inspected.
fn return_sites(world: &World, player: Player, markers: &mut BTreeMap<UnitId, OrderMarker>) {
    let mut docks = None;
    let mut factory = None;
    for (&id, marker) in markers {
        let Command::Harvest { at, .. } = marker.order else {
            continue;
        };
        let Some(unit) = world.unit(id) else { continue };
        if unit.cargo() == 0 || unit.player() != player {
            continue;
        }
        marker.delivery = if unit.is_carrier() && !world.tutorial_ucs() {
            docks
                .get_or_insert_with(|| {
                    world
                        .carrier_refineries(player)
                        .collect::<BTreeMap<Pos, Pos>>()
                })
                .get(&at)
                .copied()
        } else {
            *factory.get_or_insert_with(|| world.sole_unloader(player))
        };
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::display::{KeyCode, PhysicalSize, tests::client};
    use moon2510::{
        land::Land,
        mission::Layer,
        session::Session,
        world::{Command, Pos},
    };

    const SIZE: PhysicalSize<u32> = PhysicalSize::new(1200, 740);

    #[test]
    fn all_orders_includes_own_routes_and_rallies_but_keeps_enemy_orders_private()
    -> crate::Result<()> {
        let mut w = World::new(Land::flat(48, 32)?, 9);
        let owner = Player(0);
        let other = Player(1);
        let scout = w.spawn(owner, Pos { x: 4, y: 7 })?;
        let escort = w.spawn(owner, Pos { x: 4, y: 9 })?;
        let factory = w.spawn_factory(owner, Pos { x: 2, y: 4 })?;
        let enemy = w.spawn(other, Pos { x: 6, y: 9 })?;
        let hidden = w.spawn(other, Pos { x: 43, y: 27 })?;
        let a = Pos { x: 6, y: 7 };
        let b = Pos { x: 8, y: 10 };
        let rally = Command::Rally {
            unit: factory,
            to: Some(a),
        };
        w.issue(owner, rally)?;
        w.issue(owner, Command::Move { unit: scout, to: a })?;
        w.issue(owner, Command::Waypoint { unit: scout, to: b })?;
        w.issue(other, Command::Move { unit: enemy, to: b })?;
        w.issue(
            owner,
            Command::Attack {
                unit: escort,
                target: hidden,
            },
        )?;
        let mut state = client().state.unwrap();
        state.game = Session::new(w, 2)?.with_fog()?;
        let mut app = App::new(state);
        app.selected = [factory].into();
        let before = app.state.as_ref().unwrap().game.save();
        let markers = |app: &App, viewer| {
            let state = app.state.as_ref().unwrap();
            app.order_markers(app.visible_world(state), viewer)
        };
        assert_eq!(markers(&app, owner).len(), 1);
        app.assign_group = true;
        app.keyboard_action(KeyCode::KeyO, SIZE)?;
        assert_eq!(app.single(), Some(factory));
        let orders = markers(&app, owner);
        assert_eq!(orders.len(), 2);
        assert_eq!(orders[&scout].route, [a, b]);
        assert_eq!(orders[&factory].order, rally);
        assert!(!orders.contains_key(&enemy));
        assert!(!orders.contains_key(&escort));
        assert_eq!(
            markers(&app, other).keys().copied().collect::<Vec<_>>(),
            [enemy]
        );
        app.camera.layer = Layer::Tunnel;
        assert!(markers(&app, owner).is_empty());
        app.camera.layer = Layer::Surface;
        app.queue(&[Command::Rally {
            unit: factory,
            to: None,
        }])?;
        assert_eq!(markers(&app, owner)[&factory].order, app.inputs[0]);
        app.keyboard_action(KeyCode::KeyO, SIZE)?;
        assert_eq!(app.order_display, OrderDisplay::Off);
        // The order readout survives while board markers are hidden.
        assert_eq!(markers(&app, owner)[&factory].order, app.inputs[0]);
        app.keyboard_action(KeyCode::KeyO, SIZE)?;
        assert_eq!(app.order_display, OrderDisplay::Selection);
        assert!(!markers(&app, owner).contains_key(&scout));
        app.key(KeyCode::Backspace)?;
        assert_eq!(markers(&app, owner)[&factory].order, rally);
        assert!(app.inputs.is_empty());
        assert_eq!(app.state.as_ref().unwrap().game.save(), before);
        Ok(())
    }

    #[test]
    fn long_projected_order_has_only_viewport_sized_geometry() -> crate::Result<()> {
        let owner = Player(0);
        let mut w = World::new(Land::flat(256, 256)?, 12);
        let unit = w.spawn(owner, Pos { x: 5, y: 235 })?;
        let orders = visible_orders(
            &w,
            owner,
            None,
            &[Command::Move {
                unit,
                to: Pos { x: 245, y: 235 },
            }],
        );
        let mut camera = super::super::Camera::new(&w, owner);
        camera.perspective = true;
        camera.zoom = 5.;
        camera.following = None;
        camera.subject = None;
        let mut c = Canvas::new(1200, 740);
        camera.focus = [128., 16.];
        let view = camera.view(&c, &w);
        view.orders(&mut c, &w, &orders, &Default::default());
        assert!(c.vertices.is_empty());
        camera.focus = [128., 235.5];
        let view = camera.view(&c, &w);
        view.orders(&mut c, &w, &orders, &Default::default());
        assert!((6..1000).contains(&c.vertices.len()));
        assert!(c.vertices.iter().any(|v| v.pos[0].abs() < 0.02));
        Ok(())
    }

    #[test]
    fn clipped_dashes_preserve_their_phase_in_both_directions() {
        for sign in [1., -1.] {
            let render = |extra: f32| {
                let mut c = Canvas::new(1200, 740);
                let x = if sign > 0. { -30. } else { c.w + 30. };
                let y = c.h * 0.5;
                dashed_order(
                    &mut c,
                    [x - extra * sign, y],
                    [x + 2000. * sign, y],
                    5.,
                    0xffffff,
                );
                c.vertices.into_iter().map(|v| v.pos).collect::<Vec<_>>()
            };
            let near = render(0.);
            assert!(!near.is_empty());
            assert_eq!(near, render(110_000.));
        }
    }

    #[test]
    fn help_and_bookmarks_do_not_toggle_orders() -> crate::Result<()> {
        let mut app = client();
        app.assign_group = true;
        app.key(KeyCode::F1)?;
        app.keyboard_action(KeyCode::KeyO, SIZE)?;
        assert!(app.help_open && app.order_display == OrderDisplay::Selection);
        app.key(KeyCode::F1)?;
        app.key(KeyCode::F6)?;
        app.keyboard_action(KeyCode::KeyO, SIZE)?;
        assert!(app.bookmarks.open && app.order_display == OrderDisplay::Selection);
        assert!(app.inputs.is_empty());
        Ok(())
    }
}
