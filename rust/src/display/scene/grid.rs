//! Power is private to one builder economy, even when teammates share sight.
use super::{Canvas, GOLD, INK, Layer, Player, Pos, Unit, View, World, reach};
use moon2510::world::PowerGrid;
use std::collections::BTreeSet;

const RANGE: u32 = 0x76e9ac;

pub(super) fn draw(c: &mut Canvas, view: &View, world: &World, player: Player, selected: &Unit) {
    if c.no_hud
        || view.layer != Layer::Surface
        || selected.player() != player
        || selected.layer() != view.layer
        || (!selected.is_builder() && selected.building().is_none())
    {
        return;
    }
    let Some(grid) = world.builder_power(player) else {
        return;
    };
    let local = |id| {
        world
            .unit(id)
            .filter(|u| u.player() == player && u.layer() == view.layer)
    };
    let mut sources = Vec::new();
    for plant in &grid.plants {
        let all = selected.is_builder() || selected.id() == plant.id;
        if !all && !plant.consumers.contains(&selected.id()) {
            continue;
        }
        let Some(source) = local(plant.id) else {
            continue;
        };
        sources.push(plant.at);
        // Links follow actual allocation, not the nearest visible plant.
        // Use symbol centers for installed buildings with large foundations.
        let from = view.unit_symbol(source).0;
        for &id in &plant.consumers {
            if (all || selected.id() == id)
                && let Some(consumer) = local(id)
            {
                link(c, from, view.unit_symbol(consumer).0, view.size);
            }
        }
    }
    contour(c, view, world, &grid, &sources);
}

fn link(c: &mut Canvas, a: [f32; 2], b: [f32; 2], size: f32) {
    // One or both endpoints can be offscreen while the cable crosses the view.
    let width = (size * 0.065).clamp(1.5, 3.5);
    if a[0].max(b[0]) < -width
        || a[0].min(b[0]) > c.w + width
        || a[1].max(b[1]) < c.board_top() - width
        || a[1].min(b[1]) > c.board_bottom() + width
    {
        return;
    }
    c.line(a, b, width + 2., INK);
    c.line(a, b, width, GOLD);
}

/// Geometric coverage is independent of the plant's remaining capacity.
pub(super) fn outline(c: &mut Canvas, view: &View, world: &World, grid: &PowerGrid, at: Pos) {
    contour(c, view, world, grid, &[at]);
}

fn contour(c: &mut Canvas, view: &View, world: &World, grid: &PowerGrid, sources: &[Pos]) {
    if sources.is_empty() || c.no_hud || view.layer != Layer::Surface || !world.builder_skirmish() {
        return;
    }
    let size = view.size;
    // Keep one neighbor beyond each side so clipping never invents an edge.
    let left = ((-view.x / size).floor() as u16).saturating_sub(1);
    let top = (((c.board_top() - view.y) / size).floor() as u16).saturating_sub(1);
    let right = (((c.w - view.x) / size).floor() as u16)
        .saturating_add(1)
        .min(world.land().width() - 1);
    let bottom = (((c.board_bottom() - view.y) / size).floor() as u16)
        .saturating_add(1)
        .min(world.land().height() - 1);
    // Combine overlapping sources before emitting geometry. Only each
    // plant's clipped bounding box needs the simulation's distance test.
    let mut covered = BTreeSet::new();
    let r = grid.reach;
    for &source in sources {
        let first = left.max(source.x.saturating_sub(r));
        let last = right.min(source.x.saturating_add(r));
        if first > last {
            continue;
        }
        for y in top.max(source.y.saturating_sub(r))..=bottom.min(source.y.saturating_add(r)) {
            for x in first..=last {
                let at = Pos { x, y };
                if grid.covers(source, at) {
                    covered.insert(at);
                }
            }
        }
    }
    for &at in &covered {
        let center = view.center(at);
        if !view.intersects(c, center) {
            continue;
        }
        for (dx, dy) in [(0, -1), (1, 0), (0, 1), (-1, 0)] {
            if let (Some(x), Some(y)) = (at.x.checked_add_signed(dx), at.y.checked_add_signed(dy))
                && covered.contains(&Pos { x, y })
            {
                continue;
            }
            reach::edge(c, center, size, [f32::from(dx), f32::from(dy)], RANGE);
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use moon2510::world::{Building, Command};

    const OWNER: Player = Player(0);
    const PLANT: Pos = Pos { x: 9, y: 8 };
    const BASE: Pos = Pos { x: 10, y: 9 };

    fn view() -> View {
        View {
            layer: Layer::Surface,
            x: 0.,
            y: 100.,
            size: 20.,
            minimap: None,
            offsets: Default::default(),
            survivors: Default::default(),
        }
    }

    #[test]
    fn only_the_owner_sees_completed_enabled_connections() -> crate::Result<()> {
        let game = moon2510::skirmish::builders(3, 12)?
            .with_teams(&[0, 0, 1])?
            .with_fog()?;
        let mut w = game.world().clone();
        let builder = w.units().find(|u| u.player() == OWNER).unwrap().id();
        let mut c = Canvas::new(1200, 740);
        let mut v = view();
        for (building, at) in [
            (Building::PowerPlant, PLANT),
            (Building::Base, BASE),
            (Building::Mine, Pos { x: 9, y: 10 }),
        ] {
            w.issue(
                OWNER,
                Command::Construct {
                    unit: builder,
                    at,
                    building,
                },
            )?;
            if building == Building::PowerPlant {
                draw(&mut c, &v, &w, OWNER, w.unit(builder).unwrap());
                assert!(c.vertices.is_empty());
            }
            for _ in 0..w.construction_ticks(building).unwrap() {
                w.step()?;
            }
        }
        let plant = w.unit_at(PLANT).unwrap().id();
        let base = w.unit_at(BASE).unwrap().id();
        for player in [Player(1), Player(2)] {
            draw(&mut c, &v, &w, player, w.unit(plant).unwrap());
        }
        v.layer = Layer::Tunnel;
        draw(&mut c, &v, &w, OWNER, w.unit(builder).unwrap());
        v.layer = Layer::Surface;
        c.no_hud = true;
        draw(&mut c, &v, &w, OWNER, w.unit(builder).unwrap());
        c.no_hud = false;
        assert!(c.vertices.is_empty());

        let grid = w.builder_power(OWNER).unwrap();
        outline(&mut c, &v, &w, &grid, PLANT);
        let edges = c.vertices.len();
        // Two borders per row and column, with two quads per border.
        assert_eq!(edges, 4 * (2 * usize::from(grid.reach) + 1) * 12);
        let count = |w: &World, id| {
            let mut c = Canvas::new(1200, 740);
            draw(&mut c, &v, w, OWNER, w.unit(id).unwrap());
            c.vertices.len()
        };
        assert_eq!(count(&w, builder), edges + 24);
        assert_eq!(count(&w, plant), edges + 24);
        assert_eq!(count(&w, base), edges + 12);
        w.issue(
            OWNER,
            Command::Power {
                unit: base,
                enabled: false,
            },
        )?;
        assert_eq!(count(&w, base), 0);
        assert_eq!(count(&w, plant), edges + 12);
        w.issue(
            OWNER,
            Command::Power {
                unit: plant,
                enabled: false,
            },
        )?;
        assert_eq!(count(&w, builder), 0);
        assert_eq!(count(&w, plant), 0);
        Ok(())
    }

    #[test]
    fn overlapping_reach_draws_one_outline_and_never_outlines_the_viewport() -> crate::Result<()> {
        let game = moon2510::skirmish::builders(2, 12)?;
        let w = game.world();
        let grid = w.builder_power(OWNER).unwrap();
        let mut c = Canvas::new(1200, 740);
        let mut v = view();
        outline(&mut c, &v, w, &grid, PLANT);
        let single = c.vertices.len();
        c.vertices.clear();
        let other = Pos {
            x: PLANT.x + 1,
            ..PLANT
        };
        contour(&mut c, &v, w, &grid, &[PLANT, other, PLANT]);
        assert_eq!(c.vertices.len(), single + 2 * 12);
        c.vertices.clear();
        v.size = 200.;
        v.x = 600. - 9.5 * v.size;
        v.y = 350. - 8.5 * v.size;
        outline(&mut c, &v, w, &grid, PLANT);
        assert!(c.vertices.is_empty());
        Ok(())
    }
}
