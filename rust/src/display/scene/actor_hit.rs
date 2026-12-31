//! Sprite overhang is an actor target only. Terrain orders, placements and
//! the minimap continue to use the original projected ground tile.
use super::{Building, Player, Unit, View, World, partial_contact};
use crate::display::App;

// Opaque backing rectangles in Sprite::{hangar,factory,small_building}.
// Leave the gaps above the roof and all status overlays out of the hit area.
fn factory_pixel(([cx, cy], size): ([f32; 2], f32), [px, py]: [f32; 2]) -> bool {
    let x = 16. + (px - cx) * 32. / size;
    let y = 16. + (py - cy) * 32. / size;
    let inside =
        |left, top, right, bottom| (left..right).contains(&x) && (top..bottom).contains(&y);
    if size >= 48. {
        inside(2., 6., 30., 27.) || inside(3., 4., 8., 6.) || inside(24., 4., 29., 6.)
    } else if size >= 16. {
        inside(2., 5., 29., 27.)
            || inside(3., 7., 30., 29.)
            || inside(3., 4., 10., 5.)
            || inside(21., 4., 28., 5.)
    } else {
        inside(2., 3., 30., 29.)
    }
}

impl App {
    pub(in crate::display) fn actor_hit<'a>(
        &self,
        view: &View,
        world: &'a World,
        player: Player,
        cursor: [f32; 2],
        tile: Option<&'a Unit>,
    ) -> Option<&'a Unit> {
        // Visible occupants (including split stacks) and motion have priority.
        let hit = view.hit(world, cursor, tile);
        if hit.is_some() || view.projection.is_none() || self.placing.is_some() {
            return hit;
        }
        // A pitched, rotated tile can be narrower than the upright symbol.
        // Use draw order and test the actual factory, even when the ray hits
        // fog just behind it. Never expand a partial contact or split symbol.
        let models = self.model.as_deref().filter(|_| !self.symbols_only);
        world
            .units()
            .filter(|u| {
                if u.layer() != view.layer
                    || u.building() != Some(Building::Factory)
                    || !world.visible_unit(player, u)
                    || view.survivors.contains_key(&u.id())
                {
                    return false;
                }
                let sprite = view.unit_symbol(u);
                factory_pixel(sprite, cursor)
                    && partial_contact(world, player, u).is_none()
                    && (sprite.1 < 16.
                        || models.is_none_or(|m| m.visible_index(u, world, player).is_none()))
                    && !u
                        .tiles()
                        .any(|at| world.visible_aircraft_at(player, at).is_some())
            })
            .last()
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::display::{Canvas, MouseButton, PhysicalSize, art, models::Models, tests::client};
    use moon2510::{
        land::Land,
        session::Session,
        world::{Command, Pos, UnitId},
    };
    use std::f32::consts::FRAC_PI_4;

    const ME: Player = Player(0);
    const THEM: Player = Player(1);
    const SITE: Pos = Pos { x: 16, y: 16 };
    const NORTH: Pos = Pos { x: 16, y: 15 };
    const SIZE: PhysicalSize<u32> = PhysicalSize::new(1200, 740);

    fn setup(owner: Player, tank_y: u16, occupied: bool) -> crate::Result<(App, UnitId, UnitId)> {
        let mut world = World::new(Land::flat(32, 32)?, 12);
        let tank = world.spawn(ME, Pos { x: 16, y: tank_y })?;
        world.spawn(THEM, Pos { x: 2, y: 2 })?;
        let site = world.spawn_factory(owner, SITE)?;
        if occupied {
            world.spawn(THEM, NORTH)?;
        }
        let mut state = client().state.unwrap();
        state.game = Session::new(world, 2)?.with_fog()?;
        let mut app = App::new(state);
        app.camera.perspective = true;
        app.camera.yaw = FRAC_PI_4;
        app.camera.focus = [16.5, 16.5];
        app.camera.zoom = 1.;
        app.symbols_only = true;
        let c = Canvas::new(SIZE.width, SIZE.height);
        let world = app.visible_world(app.state.as_ref().unwrap());
        let view = app.board_view(&c, world);
        let ([x, y], size) = view.unit_symbol(world.unit(site).unwrap());
        // The outer corner of the right stack lies over the tile behind it.
        let cursor = [x + 11.5 * size / 32., y - 11.5 * size / 32.];
        assert_eq!(view.pick(&c, world, cursor), Some(NORTH));
        app.cursor = cursor;
        app.selected = [tank].into();
        Ok((app, tank, site))
    }

    fn hover(app: &App) -> Option<UnitId> {
        let world = app.visible_world(app.state.as_ref().unwrap());
        let view = app.board_view(&Canvas::new(SIZE.width, SIZE.height), world);
        let tile = app.hover_unit(world, ME, NORTH, app.cursor[1] < view.center(NORTH)[1]);
        app.actor_hit(&view, world, ME, app.cursor, tile)
            .map(Unit::id)
    }

    #[test]
    fn friendly_stack_selects_and_enemy_stack_attacks_even_over_unseen_ground() -> crate::Result<()>
    {
        let (mut app, _, factory) = setup(ME, 24, false)?;
        assert_eq!(hover(&app), Some(factory));
        app.click(SIZE, MouseButton::Left)?;
        assert_eq!(app.single(), Some(factory));

        for occupied in [false, true] {
            let (mut app, unit, target) = setup(THEM, 24, occupied)?;
            let world = app.state.as_ref().unwrap().game.world();
            assert!(world.visible(ME, SITE));
            assert!(!world.visible(ME, NORTH));
            assert_eq!(hover(&app), Some(target));
            app.click(SIZE, MouseButton::Right)?;
            assert_eq!(app.inputs, [Command::Attack { unit, target }]);
        }
        Ok(())
    }

    #[test]
    fn hidden_factory_and_forced_ground_both_move_to_the_original_tile() -> crate::Result<()> {
        for shift in [false, true] {
            let (mut app, unit, factory) = setup(THEM, if shift { 18 } else { 29 }, false)?;
            assert_eq!(hover(&app), shift.then_some(factory));
            app.shift = shift;
            app.click(SIZE, MouseButton::Right)?;
            assert_eq!(app.inputs, [Command::Move { unit, to: NORTH }]);
        }
        Ok(())
    }

    #[test]
    fn visible_neighbor_wins_and_a_mesh_has_no_sprite_target() -> crate::Result<()> {
        let (app, _, _) = setup(THEM, 18, true)?;
        let world = app.state.as_ref().unwrap().game.world();
        assert_eq!(hover(&app), Some(world.unit_at(NORTH).unwrap().id()));

        let (mut app, _, id) = setup(THEM, 18, false)?;
        let world = app.state.as_ref().unwrap().game.world();
        let mut models = Models::default();
        models.add_skirmish_models(world);
        assert!(
            models
                .visible_index(world.unit(id).unwrap(), world, ME)
                .is_some()
        );
        app.model = Some(std::sync::Arc::new(models));
        assert_eq!(hover(&app), Some(id));
        app.symbols_only = false;
        assert_eq!(hover(&app), None);
        Ok(())
    }

    #[test]
    fn every_pickable_factory_pixel_is_painted_at_each_detail_level() -> crate::Result<()> {
        let (app, _, id) = setup(THEM, 18, false)?;
        let world = app.state.as_ref().unwrap().game.world();
        for size in [12., 32., 64.] {
            let mut c = Canvas::new(SIZE.width, SIZE.height);
            c.no_hud = true;
            let sprite = ([600., 370.], size);
            art::unit(
                &mut c,
                world,
                world.unit(id).unwrap(),
                ME,
                sprite,
                Default::default(),
            );
            for row in 0..32 {
                for col in 0..32 {
                    let x = 600. + (col as f32 - 15.5) * size / 32.;
                    let y = 370. + (row as f32 - 15.5) * size / 32.;
                    if !factory_pixel(sprite, [x, y]) {
                        continue;
                    }
                    let u = 2. * x / c.w - 1.;
                    let v = 1. - 2. * y / c.h;
                    let covers = |[ax, ay]: [f32; 2], [bx, by]: [f32; 2]| {
                        (bx - ax) * (v - ay) - (by - ay) * (u - ax) <= 1e-8
                    };
                    assert!(
                        c.vertices.as_chunks::<3>().0.iter().any(|[a, b, d]| {
                            covers(a.pos, b.pos) && covers(b.pos, d.pos) && covers(d.pos, a.pos)
                        }),
                        "size={size} col={col} row={row}"
                    );
                }
            }
        }
        Ok(())
    }
}
