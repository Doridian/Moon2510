//! Pointer feedback for an unselected unit at its on-screen hit target.
use super::{Canvas, INK, Player, Unit, World, art};

// A footprint in the same plane as the ground. Project the ring
// independently of the upright health and ammunition bars.
pub(super) fn surface(c: &mut Canvas, view: &super::View, [x, y]: [f32; 2], size: f32, color: u32) {
    let point = |i: u8| {
        let (v, u) = (f32::from(i) * std::f32::consts::TAU / 32.).sin_cos();
        view.project_at([x + 0.47 * u, y + 0.47 * v]).0
    };
    let stroke = (size * 0.024).clamp(1., 2.);
    for (width, tint) in [(stroke + 1.4, INK), (stroke, color)] {
        for i in 0..32 {
            c.line(point(i), point(i + 1), width, tint);
        }
    }
}

// A dark underlay for the selected mesh. Fine hull details would
// otherwise disappear into high-contrast ground textures.
pub(super) fn underlay(c: &mut Canvas, [x, y]: [f32; 2], size: f32, color: u32) {
    let r = size * 0.44;
    let stroke = (size * 0.025).clamp(1., 2.);
    let point = |i: u8| {
        let (v, u) = (f32::from(i) * std::f32::consts::TAU / 24.).sin_cos();
        [x + u * r, y + v * r]
    };
    let start = c.vertices.len();
    for i in 0..24 {
        c.tri([x, y], point(i), point(i + 1), INK);
    }
    for vertex in &mut c.vertices[start..] {
        vertex.color[3] = 0.58;
    }
    for (width, tint) in [(stroke + 1.4, INK), (stroke, color)] {
        for i in 0..24 {
            if matches!(i%12,0..=3|8..=11) {
                c.line(point(i), point(i + 1), width, tint);
            }
        }
    }
}

pub(super) fn mark(
    c: &mut Canvas,
    world: &World,
    player: Player,
    unit: &Unit,
    [x, y]: [f32; 2],
    size: f32,
) {
    if !world.visible_unit(player, unit) {
        return;
    }
    let color = if crate::terminal::teammate(world, player, unit.player()) {
        art::ALLY
    } else {
        art::team(unit.player())
    };
    // Keep the white selection corners distinct. These shorter arms sit
    // just outside the symbol, clear of the health and shield bars.
    let radius = size * 0.5 + 0.75;
    let arm = (size * 0.14).clamp(1.4, 9.);
    let stroke = (size * 0.033).clamp(1., 1.7);
    for (width, tint) in [(stroke + 1.25, INK), (stroke, color)] {
        for dx in [-1., 1.] {
            for dy in [-1., 1.] {
                let u = x + dx * radius;
                let v = y + dy * radius;
                c.line([u + dx * width * 0.5, v], [u - dx * arm, v], width, tint);
                c.line([u, v + dy * width * 0.5], [u, v - dy * arm], width, tint);
            }
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use moon2510::{land::Land, session::Session, world::Pos};

    #[test]
    fn full_frame_reveals_idle_health_only_on_hover_or_selection() {
        let mut app = crate::display::tests::client();
        app.selected.clear();
        let state = app.state.as_ref().unwrap();
        let w = state.game.world();
        let unit = w.units().find(|u| u.player() == state.player).unwrap();
        let c = Canvas::new(900, 555);
        let view = app.camera.view(&c, w);
        let center = view.center(unit.pos());
        let health = |app: &crate::display::App| {
            let mut c = Canvas::new(900, 555);
            app.frame(&mut c, state);
            c.vertices[c.placements.split..].iter().any(|v| {
                let x = (1. + v.pos[0]) * c.w / 2.;
                let y = (1. - v.pos[1]) * c.h / 2.;
                (x - center[0]).abs() < view.size * 0.5
                    && (y - center[1]).abs() < view.size * 0.5
                    && v.color[..3] == [118., 233., 172.].map(|value| value / 255.)
            })
        };
        app.cursor = [0., 0.];
        assert!(!health(&app));
        app.cursor = center.map(|v| v * c.scale);
        assert!(health(&app));
        app.cursor = [0., 0.];
        assert!(!health(&app));
        app.selected.insert(unit.id());
        assert!(health(&app));
    }

    #[test]
    fn hover_uses_visible_slot_colors_and_the_existing_ally_mark() -> crate::Result<()> {
        let mut world = World::new(Land::flat(32, 16)?, 3);
        let viewer = Player(0);
        let own = world.spawn(viewer, Pos { x: 1, y: 4 })?;
        let ally = world.spawn(Player(1), Pos { x: 2, y: 4 })?;
        let enemy = world.spawn(Player(2), Pos { x: 30, y: 4 })?;
        let game = Session::new(world, 3)?.with_teams(&[0, 0, 1])?;
        let draw = |w: &World, id| {
            let mut c = Canvas::new(1200, 740);
            mark(&mut c, w, viewer, w.unit(id).unwrap(), [180., 225.], 32.);
            c.vertices
        };
        for (id, rgb) in [
            (own, art::team(viewer)),
            (ally, art::ALLY),
            (enemy, art::team(Player(2))),
        ] {
            let vertices = draw(game.world(), id);
            let color = [16_u32, 8, 0].map(|shift| ((rgb >> shift) & 255) as f32 / 255.);
            assert!(vertices.iter().any(|v| v.color[..3] == color));
            assert!(vertices.iter().any(|v| v.color[..3] != color));
        }
        let fog = game.with_fog()?;
        assert!(draw(fog.world(), enemy).is_empty());
        Ok(())
    }

    #[test]
    fn corners_track_the_placed_size_and_leave_the_bars_clear() -> crate::Result<()> {
        let mut w = World::new(Land::flat(16, 16)?, 3);
        let owner = Player(0);
        let id = w.spawn(owner, Pos { x: 2, y: 3 })?;
        let unit = w.unit(id).unwrap();
        for size in [6., 16., 32., 96.] {
            let mut c = Canvas::new(1200, 740);
            let at = [462.5, 220.25];
            mark(&mut c, &w, owner, unit, at, size);
            let mut corners = [false; 4];
            for v in &c.vertices {
                let dx = (v.pos[0] + 1.) * c.w * 0.5 - at[0];
                let dy = (1. - v.pos[1]) * c.h * 0.5 - at[1];
                corners[usize::from(dx > 0.) + 2 * usize::from(dy > 0.)] = true;
                // art::unit paints the bars from 5/32 to 27/32.
                assert!(dx.abs() > size * 11. / 32.);
                assert!(dx.abs().max(dy.abs()) < size * 0.5 + 2.5);
            }
            assert_eq!(corners, [true; 4]);
        }
        Ok(())
    }
}
