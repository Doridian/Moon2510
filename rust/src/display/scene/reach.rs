//! Local range inspection. Only the selected gun and map dimensions
//! affect the outline. No target, terrain or fog queries are needed.
use super::{Building, Canvas, GOLD, INK, Layer, MOVE, Player, Pos, Unit, View, World};
use crate::display::selection;

impl View {
    pub(super) fn weapon_reach(&self, c: &mut Canvas, world: &World, player: Player, unit: &Unit) {
        if unit.player() != player
            || unit.layer() != self.layer
            || !matches!(unit.building(), None | Some(Building::Tower))
                && (world.lc() || !crate::terminal::fixed_defense(unit))
        {
            return;
        }
        let ground = selection::ground_weapon(world, unit);
        let air = self.layer == Layer::Surface && unit.anti_air_range().is_some();
        if !ground && !air {
            return;
        }
        // The nearest occupied cell fires, which can be several cells
        // away from the anchor of a fixed defense.
        let mut min = unit.pos();
        let mut max = min;
        for p in unit.tiles() {
            min.x = min.x.min(p.x);
            min.y = min.y.min(p.y);
            max.x = max.x.max(p.x);
            max.y = max.y.max(p.y);
        }
        let r = unit.range().max(unit.anti_air_range().unwrap_or(0));
        let land = world.land();
        let [left, top, right, bottom] = self.bounds(c, world);
        let last = |p: u16| p.saturating_add(r).saturating_add(1);
        for y in top.max(min.y.saturating_sub(r))..bottom.min(last(max.y)) {
            for x in left.max(min.x.saturating_sub(r))..right.min(last(max.x)) {
                let at = Pos { x, y };
                for (enabled, reaches, color) in [
                    (ground, Unit::ground_reaches as fn(&Unit, Pos) -> bool, GOLD),
                    (air, Unit::anti_air_reaches, MOVE),
                ] {
                    if !enabled || !reaches(unit, at) {
                        continue;
                    }
                    for (dx, dy) in [(0, -1), (1, 0), (0, 1), (-1, 0)] {
                        if let (Some(x), Some(y)) =
                            (x.checked_add_signed(dx), y.checked_add_signed(dy))
                            && x < land.width()
                            && y < land.height()
                            && reaches(unit, Pos { x, y })
                        {
                            continue;
                        }
                        edge(c, self, at, [f32::from(dx), f32::from(dy)], color);
                    }
                }
            }
        }
    }
}

pub(super) fn edge(c: &mut Canvas, view: &View, at: Pos, [dx, dy]: [f32; 2], color: u32) {
    let [x, y] = [f32::from(at.x) + 0.5, f32::from(at.y) + 0.5];
    let (_, size) = view.project_at([x, y]);
    // Leave the solid ground contour readable under a shared AA mount.
    let air = color == MOVE;
    let stroke = (size * 0.06).clamp(1., 2.);
    let radius = if air { 0.5 - 1.8 * stroke / size } else { 0.5 };
    let half = if air { 0.27 } else { 0.5 };
    let start = view
        .project_at([x + dx * radius - dy * half, y + dy * radius + dx * half])
        .0;
    let end = view
        .project_at([x + dx * radius + dy * half, y + dy * radius - dx * half])
        .0;
    c.line(start, end, stroke + 1.25, INK);
    c.line(start, end, stroke, color);
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::display::{App, tests::client_on};
    use moon2510::land::Land;

    #[test]
    fn perspective_ground_contour_follows_projected_tile_boundaries() -> crate::Result<()> {
        let mut world = World::new(Land::flat(64, 64)?, 2);
        let owner = Player(0);
        let id = world.spawn(owner, Pos { x: 32, y: 32 })?;
        let mut camera = super::super::Camera::new(&world, owner);
        camera.perspective = true;
        let mut c = Canvas::new(1200, 740);
        let view = camera.view(&c, &world);
        assert!(view.projection.is_some());
        view.weapon_reach(&mut c, &world, owner, world.unit(id).unwrap());
        assert_eq!(c.vertices.len(), 28 * 12);
        for line in c.vertices.as_chunks::<12>().0 {
            // Average the two sides of the stroke to recover each endpoint.
            let endpoint = |a: usize, b: usize| {
                let [x, y] = std::array::from_fn(|i| (line[a].pos[i] + line[b].pos[i]) * 0.5);
                view.map_at([(x + 1.) * c.w * 0.5, (1. - y) * c.h * 0.5])
            };
            let [x, y] = endpoint(0, 4);
            let [u, v] = endpoint(1, 2);
            for coord in [x, y, u, v] {
                assert!((coord - coord.round()).abs() < 0.001);
            }
            assert!(((x - u).hypot(y - v) - 1.).abs() < 0.001);
        }
        Ok(())
    }

    #[test]
    fn diagonal_edge_matches_fire_tolerance() -> crate::Result<()> {
        let mut w = World::new(Land::flat(32, 32)?, 2);
        let id = w.spawn(Player(0), Pos { x: 10, y: 10 })?;
        let u = w.unit(id).unwrap();
        assert!(u.ground_reaches(Pos { x: 13, y: 11 }));
        assert!(!u.ground_reaches(Pos { x: 13, y: 12 }));
        assert!(!u.anti_air_reaches(u.pos()));
        let mut c = Canvas::new(1200, 740);
        let mut view = View {
            projection: None,
            x: 0.,
            y: 100.,
            size: 20.,
            minimap: None,
            offsets: Default::default(),
            survivors: Default::default(),
            layer: Layer::Surface,
        };
        view.weapon_reach(&mut c, &w, Player(1), u);
        view.layer = Layer::Tunnel;
        view.weapon_reach(&mut c, &w, Player(0), u);
        assert!(c.vertices.is_empty());
        view.layer = Layer::Surface;
        view.weapon_reach(&mut c, &w, Player(0), u);
        // Seven rows and columns, two exterior edges each, two quads per edge.
        assert_eq!(c.vertices.len(), 28 * 12);
        Ok(())
    }

    #[test]
    fn range_inspection_is_local_and_needs_a_single_armed_vehicle() -> crate::Result<()> {
        let mut app = client_on(Land::flat(48, 48)?);
        let draw = |app: &App| {
            let mut c = Canvas::new(1200, 740);
            app.frame(&mut c, app.state.as_ref().unwrap());
            c.vertices.len()
        };
        let normal = draw(&app);
        app.show_range = true;
        assert!(draw(&app) > normal);
        assert!(app.inputs.is_empty());
        app.selected.clear();
        let empty = draw(&app);
        app.show_range = false;
        assert_eq!(draw(&app), empty);
        Ok(())
    }
}
