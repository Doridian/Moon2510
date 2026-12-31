//! Local range inspection. Only the selected gun and map dimensions
//! affect the outline. No target, terrain or fog queries are needed.
use super::{
    BOTTOM, Building, Canvas, GOLD, INK, Layer, MOVE, Player, Pos, TOP, Unit, View, World,
};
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
        let s = self.size;
        let left = min.x.saturating_sub(r).max((-self.x / s).floor() as u16);
        let top = min
            .y
            .saturating_sub(r)
            .max(((TOP - self.y) / s).floor() as u16);
        let right = max
            .x
            .saturating_add(r)
            .min(land.width() - 1)
            .min(((c.w - self.x) / s).floor() as u16);
        let bottom = max
            .y
            .saturating_add(r)
            .min(land.height() - 1)
            .min(((c.h - BOTTOM - self.y) / s).floor() as u16);
        for y in top..=bottom {
            for x in left..=right {
                let at = Pos { x, y };
                let center = self.center(at);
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
                        edge(c, center, s, [f32::from(dx), f32::from(dy)], color);
                    }
                }
            }
        }
    }
}

pub(super) fn edge(c: &mut Canvas, [x, y]: [f32; 2], s: f32, [dx, dy]: [f32; 2], color: u32) {
    // Leave the solid ground contour readable under a shared AA mount.
    let air = color == MOVE;
    let stroke = (s * 0.06).clamp(1., 2.);
    let radius = s * 0.5 - if air { 1.8 * stroke } else { 0. };
    let half = s * if air { 0.27 } else { 0.5 };
    let start = [x + dx * radius - dy * half, y + dy * radius + dx * half];
    let end = [x + dx * radius + dy * half, y + dy * radius - dx * half];
    c.line(start, end, stroke + 1.25, INK);
    c.line(start, end, stroke, color);
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::display::{App, tests::client_on};
    use moon2510::land::Land;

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
