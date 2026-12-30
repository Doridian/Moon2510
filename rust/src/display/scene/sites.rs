//! Project construction masks using the same anchors and dry-cell tests as the simulation.
use super::{Canvas, GOLD, INK, ORE_IN_RANGE, View, art};
use crate::{Match, display::App};
use moon2510::world::{Building, Player, Pos};

const VALID: u32 = 0x75efff;
const BLOCKED: u32 = 0xff7964;

impl App {
    pub(in crate::display) fn sites(&self, state: &Match) -> Vec<Pos> {
        let (Some(unit), Some(building)) = (self.single(), self.placing) else {
            return Vec::new();
        };
        crate::terminal::build_sites(self.visible_world(state), unit, building)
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
                && world.visible_mine_deposit(player, site).is_some()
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
    use std::collections::BTreeSet;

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
    fn seeing_the_reservation_without_its_builder_only_reveals_the_hatched_cell() -> Result<()> {
        use moon2510::{
            turns::{Host, MachineId, OrderNo, OrderSource},
            world::Command,
        };
        let mut state = client().state.unwrap();
        state.game = moon2510::skirmish::builders(2, 12)?.with_fog()?;
        let owner = Player(1);
        let [scout, builder] = [state.player, owner].map(|p| {
            state
                .game
                .world()
                .units()
                .find(|u| u.player() == p)
                .unwrap()
                .id()
        });
        let mut host = Host::new(2)?;
        let mut observer = OrderSource::new(MachineId(0), OrderNo(0))?;
        let mut enemy = OrderSource::new(MachineId(1), OrderNo(0))?;
        let tile = |x| Pos { x, y: 9 };
        let at = tile(15);
        let origin = tile(16);
        let move_to = |unit, to| Command::Move { unit, to };
        host.submit(observer.issue(move_to(scout, tile(3)))?)?;
        host.submit(enemy.issue(move_to(builder, origin))?)?;
        for _ in 0..16 {
            state.game.advance(host.seal()?)?;
        }
        assert_eq!(state.game.world().unit(builder).unwrap().pos(), origin);
        let building = Building::PowerPlant;
        host.submit(enemy.issue(Command::Construct {
            unit: builder,
            building,
            at,
        })?)?;
        let mut app = App::new(state);
        app.camera.focus = [16., 9.5];
        app.camera.zoom = 2.;

        // The adjacent tiles straddle the edge of a four-tile vision cell.
        for (x, site_seen, builder_seen) in [(3, false, false), (7, true, false), (8, true, true)] {
            if x != 3 {
                host.submit(observer.issue(move_to(scout, tile(x)))?)?;
            }
            app.state.as_mut().unwrap().game.advance(host.seal()?)?;
            let state = app.state.as_ref().unwrap();
            let w = app.visible_world(state);
            let u = w.unit(builder).unwrap();
            assert_eq!(w.unit(scout).unwrap().pos(), tile(x));
            assert_eq!(w.visible(state.player, at), site_seen);
            assert_eq!(w.visible_unit(state.player, u), builder_seen);
            let (_, _, left) = u.construction().unwrap();
            let mut frame = Canvas::new(1200, 740);
            let view = app.board_view(&frame, w);
            app.frame(&mut frame, state);
            let mut expected = Canvas::new(1200, 740);
            if site_seen {
                view.reservation(&mut expected, owner, std::iter::once(at));
            }
            if builder_seen {
                let total = w.construction_ticks(building).unwrap();
                art::site(
                    &mut expected,
                    view.center(at),
                    view.size,
                    building,
                    owner,
                    1. - f32::from(left) / f32::from(total),
                );
            }
            // Compare the team tint, gold hatching and any progress fill
            // without depending on unrelated terrain or HUD geometry.
            let paints = [art::team(owner), GOLD]
                .map(|rgb| [16, 8, 0].map(|shift| ((rgb >> shift) & 255u32) as f32 / 255.));
            let marks = |c: &Canvas, p| {
                c.vertices
                    .iter()
                    .filter(|v| {
                        paints.iter().any(|rgb| v.color[..3] == *rgb)
                            && view.pick(
                                c,
                                w,
                                [(v.pos[0] + 1.) * c.w * 0.5, (1. - v.pos[1]) * c.h * 0.5],
                            ) == Some(p)
                    })
                    .map(|v| (v.pos, v.color))
                    .collect::<Vec<_>>()
            };
            assert_eq!(marks(&frame, at), marks(&expected, at));
            assert_eq!(!marks(&frame, origin).is_empty(), builder_seen);
        }
        Ok(())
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
