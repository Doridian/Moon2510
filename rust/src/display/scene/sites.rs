//! Project construction masks using the same anchors and dry-cell tests as the simulation.
use super::{Canvas, GOLD, INK, ORE_IN_RANGE, View, art};
use crate::{Match, display::App};
use moon2510::world::{Building, Player, Pos};
use std::collections::BTreeSet;

const VALID: u32 = 0x75efff;
const BLOCKED: u32 = 0xff7964;

impl App {
    pub(in crate::display) fn sites(&self, state: &Match) -> Vec<Pos> {
        let (Some(unit), Some(building)) = (self.single(), self.placing) else {
            return Vec::new();
        };
        let world = self.visible_world(state);
        let (Some(builder), Some(shape)) =
            (world.unit(unit), world.construction_footprint(building))
        else {
            return Vec::new();
        };
        // Any occupied cell may touch the builder. Invert each offset to
        // find all possible anchors and visit each candidate once by row.
        let center = builder.pos();
        let mut anchors = BTreeSet::new();
        for (sx, sy) in shape.offsets() {
            for dy in -1..=1 {
                for dx in -1..=1 {
                    if let (Some(x), Some(y)) = (
                        center.x.checked_add_signed(dx - sx),
                        center.y.checked_add_signed(dy - sy),
                    ) {
                        anchors.insert((y, x));
                    }
                }
            }
        }
        anchors
            .into_iter()
            .map(|(y, x)| Pos { x, y })
            .filter(|&at| world.can_place(unit, building, at))
            .collect()
    }

    pub(super) fn placement(&self, c: &mut Canvas, view: &View, state: &Match) {
        let Some(building) = self.placing else { return };
        let world = self.visible_world(state);
        let player = state.player;
        let sites = self.sites(state);
        for &site in &sites {
            let [x, y] = view.center(site);
            let r = view.size * 0.33;
            let paint = if building == Building::Mine
                && world
                    .mine_deposit(site)
                    .is_some_and(|at| world.visible(player, at))
            {
                ORE_IN_RANGE
            } else {
                GOLD
            };
            for [dx, dy] in [[1., 1.], [1., -1.], [-1., 1.], [-1., -1.]] {
                let corner = [x + r * dx, y + r * dy];
                c.line(corner, [x + r * dx * 0.4, corner[1]], 1.6, paint);
                c.line(corner, [corner[0], y + r * dy * 0.4], 1.6, paint);
            }
        }

        let cursor = self.cursor.map(|v| v / c.scale);
        let Some(anchor) = view.pick(c, world, cursor) else {
            return;
        };
        let Some(shape) = world.construction_footprint(building) else {
            return;
        };
        let valid = sites.contains(&anchor);
        let paint = if valid { VALID } else { BLOCKED };
        let [x, y] = view.center(anchor);
        // Hover is allowed over clipped masks. Project signed offsets in
        // screen space, never convert an invalid tile to a world index.
        for (dx, dy) in shape.offsets() {
            let at = [x + f32::from(dx) * view.size, y + f32::from(dy) * view.size];
            view.site_cell(c, at, paint);
        }
        let r = view.size * 0.24;
        for (stroke, color) in [(4., INK), (2., paint)] {
            if valid {
                c.line([x - r, y], [x + r, y], stroke, color);
                c.line([x, y - r], [x, y + r], stroke, color);
            } else {
                c.line([x - r, y - r], [x + r, y + r], stroke, color);
                c.line([x - r, y + r], [x + r, y - r], stroke, color);
            }
        }
    }
}

impl View {
    pub(super) fn site_cell(&self, c: &mut Canvas, [x, y]: [f32; 2], color: u32) {
        let r = self.size * 0.46;
        let start = c.vertices.len();
        c.rect(x - r, y - r, 2. * r, 2. * r, color);
        for v in &mut c.vertices[start..] {
            v.color[3] = 0.28;
        }
        let stroke = (self.size * 0.07).clamp(1., 3.);
        for d in [-r, r] {
            c.line([x + d, y - r], [x + d, y + r], stroke, color);
            c.line([x - r, y + d], [x + r, y + d], stroke, color);
        }
    }

    pub(super) fn reservation(
        &self,
        c: &mut Canvas,
        player: Player,
        cells: impl Iterator<Item = Pos>,
    ) {
        for cell in cells {
            let at = self.center(cell);
            if !self.intersects(c, at) {
                continue;
            }
            self.site_cell(c, at, art::team(player));
            let [x, y] = at;
            let r = self.size * 0.3;
            for d in [-r, 0., r] {
                c.line(
                    [x - r + d.max(0.), y + r + d.min(0.)],
                    [x + r + d.min(0.), y - r + d.max(0.)],
                    1.5,
                    GOLD,
                );
            }
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::{
        Result,
        display::{MouseButton, PhysicalSize, TICKS_PER_TURN, tests::client},
    };

    // Recover only the tinted mask quads, excluding the anchor reticle,
    // scaffold artwork and other symbols drawn over the site.
    fn mask(app: &App) -> BTreeSet<Pos> {
        let state = app.state.as_ref().unwrap();
        let world = app.visible_world(state);
        let mut c = Canvas::new(1200, 740);
        let view = app.camera.view(&c, world);
        app.frame(&mut c, state);
        c.vertices
            .iter()
            .filter(|v| v.color[3] == 0.28)
            .map(|v| {
                view.pick(
                    &c,
                    world,
                    [(v.pos[0] + 1.) * c.w / 2., (1. - v.pos[1]) * c.h / 2.],
                )
                .unwrap()
            })
            .collect()
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_hover_order_and_reservation_match_the_irregular_mine() -> Result<()> {
        let wd = std::path::PathBuf::from(std::env::var("MOON_WD")?);
        let data = crate::Archive::open(&wd)?;
        let params = data.parameters()?;
        let (mission, land) = data.mission("!TutorialED")?;
        let mut state = client().state.unwrap();
        state.game = crate::Deployment::read(land, &mission, &params, 2510)?
            .start_ed_tutorial(&params)?
            .with_fog()?;
        state.player = Player(1);
        let mut app = App::new(state);
        let unit = app.single().unwrap();
        app.choose_building(Building::Mine)?;
        let state = app.state.as_ref().unwrap();
        let world = state.game.world();
        let p = world.unit(unit).unwrap().pos();
        let at = Pos { x: p.x, y: p.y + 3 };
        let invalid = Pos { x: p.x, y: p.y + 1 };
        let sites = app.sites(state);
        assert!(sites.contains(&at));
        assert!(!sites.contains(&invalid)); // overlaps builder on a non-anchor cell
        let cells: BTreeSet<_> = world.site_tiles(Building::Mine, at).unwrap().collect();
        assert_eq!(cells.len(), 5);
        let c = Canvas::new(1200, 740);
        let size = PhysicalSize::new(1200, 740);
        let view = app.camera.view(&c, world);
        app.cursor = view.center(invalid);
        assert!(mask(&app).contains(&p));
        assert!(app.click(size, MouseButton::Right).is_err());
        assert!(app.inputs.is_empty());
        app.cursor = view.center(at);
        assert_eq!(mask(&app), cells);
        app.click(size, MouseButton::Right)?;
        assert_eq!(mask(&app), cells);
        app.submit()?;
        app.show_frame(TICKS_PER_TURN);
        assert_eq!(mask(&app), cells);
        let builder = app.state.as_ref().unwrap().game.world().unit(unit).unwrap();
        assert_eq!(builder.reserved_tiles().count(), cells.len() + 1);
        Ok(())
    }
}
