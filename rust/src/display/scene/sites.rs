//! Project construction masks using the same anchors and dry-cell tests as the simulation.
mod weld;

use super::{Canvas, Footprint, GOLD, INK, Layer, ORE_IN_RANGE, View, art, foundation_symbol};
use crate::{
    Match,
    display::{App, facing::Facing},
};
use moon2510::world::{Building, Player, Pos, Unit};

const VALID: u32 = 0x75efff;
const BLOCKED: u32 = 0xff7964;

fn tile_center(p: Pos) -> [f32; 2] {
    [f32::from(p.x) + 0.5, f32::from(p.y) + 0.5]
}

impl App {
    pub(in crate::display) fn sites(&self, state: &Match) -> Vec<Pos> {
        let (Some(unit), Some(building)) = (self.single(), self.placing) else {
            return Vec::new();
        };
        let world = self.visible_world(state);
        let cancel = moon2510::world::Command::CancelConstruction { unit };
        if !self.inputs.contains(&cancel) {
            return crate::terminal::build_sites(world, unit, building);
        }
        // Release just this builder's reservation in the displayed tick.
        // Cache the anchors until the placement or tick changes so moving
        // the pointer never copies the world on each redraw. The full
        // batch is still validated on the confirmed state when clicked.
        self.replacement_sites
            .get_or_init(|| {
                let mut preview = world.clone();
                if preview.issue(state.player, cancel).is_err() {
                    return Vec::new();
                }
                crate::terminal::build_sites(&preview, unit, building)
            })
            .clone()
    }

    pub(super) fn placement(
        &self,
        c: &mut Canvas,
        view: &View,
        state: &Match,
    ) -> Option<(String, u32)> {
        let building = self.placing?;
        let world = self.visible_world(state);
        let player = state.player;
        let sites = self.sites(state);
        let cursor = self.cursor.map(|v| v / c.scale);
        let hover = view
            .pick(c, world, cursor)
            .zip(world.construction_footprint(building))
            .map(|(at, shape)| (at, shape, sites.contains(&at)));
        let owned = self
            .single()
            .and_then(|id| world.unit(id))
            .is_some_and(|unit| unit.player() == player);
        let preview = hover.is_some_and(|(at, _, valid)| {
            owned && valid && !c.no_hud && self.site_model(c, view, state, building, at, None)
        });
        for &site in &sites {
            if preview && hover.is_some_and(|(at, shape, _)| shape.contains(at, site)) {
                continue;
            }
            let [x, y] = tile_center(site);
            let point = |dx: f32, dy: f32| view.project_at([x + 0.33 * dx, y + 0.33 * dy]).0;
            let paint = if building == Building::Mine
                && world.preview_mine_deposit(player, site).is_some()
            {
                ORE_IN_RANGE
            } else {
                GOLD
            };
            for [dx, dy] in [[1., 1.], [1., -1.], [-1., 1.], [-1., -1.]] {
                let corner = point(dx, dy);
                c.line(corner, point(dx * 0.4, dy), 1.6, paint);
                c.line(corner, point(dx, dy * 0.4), 1.6, paint);
            }
        }

        let (anchor, shape, valid) = hover?;
        let paint = if valid { VALID } else { BLOCKED };
        let [ax, ay] = tile_center(anchor);
        let ([x, y], size) = view.project_at([ax, ay]);
        // Allow clipped masks. Project signed offsets without ever
        // converting an invalid tile to a world index.
        for (dx, dy) in shape.offsets() {
            let at = [ax + f32::from(dx), ay + f32::from(dy)];
            view.site_pad(c, at, paint, !preview);
        }
        // A single-cell preview already marks its anchor. Retain a
        // compact cross on larger pads to identify the placement tile.
        if preview && shape == Footprint::SINGLE {
            return view.site_power(c, world, player, building, anchor);
        }
        let r = if preview {
            (size * 0.24).min(6.)
        } else {
            size * 0.24
        };
        for (stroke, color) in [(4., INK), (2., paint)] {
            if valid {
                c.line([x - r, y], [x + r, y], stroke, color);
                c.line([x, y - r], [x, y + r], stroke, color);
            } else {
                c.line([x - r, y - r], [x + r, y + r], stroke, color);
                c.line([x - r, y + r], [x + r, y - r], stroke, color);
            }
        }
        if !valid || !owned {
            return None;
        }
        view.site_power(c, world, player, building, anchor)
    }

    pub(super) fn construction_model(
        &self,
        c: &mut Canvas,
        view: &View,
        state: &Match,
        unit: &Unit,
    ) -> bool {
        let world = self.visible_world(state);
        if !world.builder_skirmish()
            || unit.player() != state.player
            || unit.layer() != Layer::Surface
            || !world.visible_unit(state.player, unit)
        {
            return false;
        }
        let Some((building, anchor, left)) = unit.construction() else {
            return false;
        };
        let Some(total) = world.construction_ticks(building) else {
            return false;
        };
        let progress = 1. - f32::from(left) / f32::from(total);
        self.site_model(c, view, state, building, anchor, Some(progress))
    }

    fn site_model(
        &self,
        c: &mut Canvas,
        view: &View,
        state: &Match,
        building: Building,
        anchor: Pos,
        progress: Option<f32>,
    ) -> bool {
        if self.symbols_only || view.layer != Layer::Surface {
            return false;
        }
        let Some(models) = &self.model else {
            return false;
        };
        let player = state.player;
        let Some(index) = models.preview_index(player, building) else {
            return false;
        };
        let world = self.visible_world(state);
        let Some(shape) = world.construction_footprint(building) else {
            return false;
        };
        let ([x, y], span) = foundation_symbol(anchor, shape);
        let (center, tile_size) = view.project_at([x, y]);
        let size = span * tile_size;
        if size < 16. || !view.symbol_visible(c, (center, size)) {
            return false;
        }
        if !world
            .site_tiles(building, anchor)
            .is_some_and(|mut cells| cells.all(|p| world.visible(player, p)))
        {
            return false;
        }
        // The site check already excludes ground occupants. Aircraft and
        // vehicles still moving out of the pad can overlap a legal site.
        if world.visible_units_on(player, view.layer).any(|u| {
            shape.contains(anchor, u.pos())
                || view.offsets.get(&u.id()).is_some_and(|[dx, dy]| {
                    let radius = (span + 1.) * 0.5;
                    (f32::from(u.pos().x) + 0.5 + dx - x).abs() < radius
                        && (f32::from(u.pos().y) + 0.5 + dy - y).abs() < radius
                })
        }) {
            return false;
        }
        let model = &models.meshes[index];
        let mut instance =
            model.instance(c.model_rect(center, size), view.facing(Facing::default()));
        instance.depth_ratio = view.size / tile_size;
        let instance = if let Some(progress) = progress {
            view.construction_edge(c, anchor, shape, art::team(player));
            if tile_size >= 32. {
                weld::draw(c, model, center, size, progress, world.tick());
            }
            if !c.no_hud {
                let width = (size * 0.7).min(76.);
                let height = (size * 0.07).clamp(2., 4.);
                let x = center[0] - width * 0.5;
                let y = center[1] + size * 0.42 - height;
                c.rect(x - 1., y - 1., width + 2., height + 2., INK);
                if progress > 0. {
                    c.rect(x, y, (width * progress).max(1.), height, GOLD);
                }
            }
            instance.constructing(progress)
        } else {
            instance.preview()
        };
        c.placements
            .instances
            .entry(index)
            .or_default()
            .push(instance);
        true
    }
}

impl View {
    // Only outline exposed edges, leaving the mesh clear of internal grid lines.
    fn construction_edge(&self, c: &mut Canvas, anchor: Pos, shape: Footprint, color: u32) {
        let [x, y] = tile_center(anchor);
        for (dx, dy) in shape.offsets() {
            let cx = x + f32::from(dx);
            let cy = y + f32::from(dy);
            let (center, size) = self.project_at([cx, cy]);
            if !self.intersects(c, center) {
                continue;
            }
            let stroke = (size * 0.04).clamp(1., 2.);
            let point = |u: f32, v: f32| self.project_at([cx + u, cy + v]).0;
            for d in [-1, 1] {
                let edge = f32::from(d) * 0.5;
                if !shape.offsets().any(|p| p == (dx + d, dy)) {
                    c.line(point(edge, -0.5), point(edge, 0.5), stroke, color);
                }
                if !shape.offsets().any(|p| p == (dx, dy + d)) {
                    c.line(point(-0.5, edge), point(0.5, edge), stroke, color);
                }
            }
        }
    }

    // Report the grid on the presented tick. A placement does not reserve
    // capacity. Construction may finish after other sites have come online.
    fn site_power(
        &self,
        c: &mut Canvas,
        world: &moon2510::world::World,
        player: Player,
        building: Building,
        at: Pos,
    ) -> Option<(String, u32)> {
        let grid = world.builder_power(player)?;
        if building == Building::PowerPlant {
            super::grid::outline(c, self, world, &grid, at);
            return Some((
                format!("OUTPUT {}   REACH {}", grid.capacity, grid.reach),
                ORE_IN_RANGE,
            ));
        }
        let demand = world.construction_demand(building)?;
        if demand == 0 {
            return None;
        }
        if let Some(id) = grid.supply_at(at, demand) {
            let from = self.center(world.unit(id)?.pos());
            let to = self.center(at);
            // Short dashes distinguish the preview from confirmed links.
            let steps = ((from[0] - to[0]).hypot(from[1] - to[1]) / 12.).clamp(2., 128.) as u32;
            let point =
                |i: f32| std::array::from_fn(|j| from[j] + (to[j] - from[j]) * i / steps as f32);
            for i in 1..steps {
                c.line(point(i as f32), point(i as f32 + 0.5), 2., VALID);
            }
            Some((format!("NOW  {demand} POWER VIA #{}", id.get()), VALID))
        } else {
            let reason = if grid.plants.iter().any(|plant| grid.covers(plant.at, at)) {
                "GRID FULL"
            } else {
                "NO PLANT IN RANGE"
            };
            Some((format!("{demand} POWER  {reason}"), GOLD))
        }
    }

    pub(super) fn site_cell(&self, c: &mut Canvas, at: Pos, color: u32) {
        self.site_pad(c, tile_center(at), color, true);
    }

    fn site_pad(&self, c: &mut Canvas, [x, y]: [f32; 2], color: u32, fill: bool) {
        let size = self.project_at([x, y]).1;
        let stroke = (size * 0.07).clamp(1., 3.);
        let [nw, ne, se, sw] = [[-1., -1.], [1., -1.], [1., 1.], [-1., 1.]]
            .map(|[u, v]| self.project_at([x + u * 0.46, y + v * 0.46]).0);
        if fill {
            let start = c.vertices.len();
            c.tri(nw, ne, se, color);
            c.tri(nw, se, sw, color);
            for v in &mut c.vertices[start..] {
                v.color[3] = 0.28;
            }
        }
        for (from, to) in [(nw, sw), (nw, ne), (ne, se), (sw, se)] {
            c.line(from, to, stroke, color);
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
            let [x, y] = tile_center(cell);
            self.site_pad(c, [x, y], art::team(player), true);
            let r = 0.3_f32;
            for d in [-r, 0., r] {
                c.line(
                    self.project_at([x - r + d.max(0.), y + r + d.min(0.)]).0,
                    self.project_at([x + r + d.min(0.), y - r + d.max(0.)]).0,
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

    #[test]
    fn perspective_reservation_keeps_all_four_corners_on_its_tile() -> Result<()> {
        let game = moon2510::skirmish::builders(2, 12)?;
        let world = game.world();
        let owner = Player(0);
        let at = Pos { x: 30, y: 30 };
        let mut camera = super::super::Camera::new(world, owner);
        camera.perspective = true;
        camera.focus = [32., 32.];
        let mut c = Canvas::new(1200, 740);
        let view = camera.view(&c, world);
        view.reservation(&mut c, owner, std::iter::once(at));
        let mut corners = BTreeSet::new();
        for v in c.vertices.iter().filter(|v| v.color[3] == 0.28) {
            let pixel = [(v.pos[0] + 1.) * c.w * 0.5, (1. - v.pos[1]) * c.h * 0.5];
            assert_eq!(view.pick(&c, world, pixel), Some(at));
            let [x, y] = view.map_at(pixel);
            let [cx, cy] = tile_center(at);
            assert!(((x - cx).abs() - 0.46).abs() < 0.001);
            assert!(((y - cy).abs() - 0.46).abs() < 0.001);
            corners.insert((x > cx, y > cy));
        }
        assert_eq!(corners.len(), 4);
        Ok(())
    }

    #[test]
    fn construction_edge_follows_the_footprint_without_lines_across_the_model() {
        let app = client();
        let world = app.state.as_ref().unwrap().game.world();
        let mut c = Canvas::new(1200, 740);
        let view = app.camera.view(&c, world);
        let at = Pos { x: 14, y: 6 };
        for (mask, edges) in [(0x8000, 4), (0xcc00, 8), (0xc800, 8)] {
            c.vertices.clear();
            view.construction_edge(&mut c, at, Footprint::decode(mask).unwrap(), GOLD);
            assert_eq!(c.vertices.len(), edges * 6);
        }
    }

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
    fn placement_click_cannot_probe_terrain_scouted_later_in_the_turn() -> Result<()> {
        use moon2510::{
            land::Land,
            skirmish,
            world::{Command, World},
        };
        let at = Pos { x: 16, y: 12 };
        let building = Building::PowerPlant;
        let snapshot = skirmish::builders(2, 12)?.world().snapshot();
        let click = |app: &mut App| -> Result<()> {
            app.choose_building(building)?;
            let c = Canvas::new(1200, 740);
            let world = app.visible_world(app.state.as_ref().unwrap());
            app.cursor = app.board_view(&c, world).center(at);
            app.click(PhysicalSize::new(1200, 740), MouseButton::Right)
        };
        let mut errors = Vec::new();
        for height in [0, 180] {
            // Only the far corner of the proposed single-tile site changes.
            let mut bytes = vec![0; 32 + 7 * 64 * 64 + 4];
            bytes[0] = 64;
            bytes[4] = 64;
            bytes[32 + 2 * (13 * 64 + 17)] = height;
            let world = World::restore(Land::parse(&bytes, None)?, &snapshot)?;
            let mut state = client().state.unwrap();
            state.game = crate::Session::new(world, 2)?.with_fog()?;
            let mut app = App::new(state);
            let unit = app.single().unwrap();
            for x in [10, 15] {
                app.queue(&[Command::Move {
                    unit,
                    to: Pos { x, y: 11 },
                }])?;
                app.submit()?;
                if x == 10 {
                    app.show_frame(TICKS_PER_TURN);
                }
            }
            let state = app.state.as_ref().unwrap();
            let shown = app.visible_world(state);
            assert_eq!(shown.unit(unit).unwrap().pos(), Pos { x: 11, y: 11 });
            assert!(!shown.explored(state.player, at));
            let confirmed = state.game.world();
            assert_eq!(confirmed.unit(unit).unwrap().pos(), Pos { x: 15, y: 11 });
            assert!(confirmed.explored_corners(state.player, at));
            assert_eq!(confirmed.can_place(unit, building, at), height == 0);
            errors.push(click(&mut app).unwrap_err().to_string());
            assert!(app.inputs.is_empty());

            app.show_frame(TICKS_PER_TURN);
            if height == 0 {
                click(&mut app)?;
                assert_eq!(app.inputs, [Command::Construct { unit, building, at }]);
            } else {
                assert!(click(&mut app).is_err());
                assert!(app.inputs.is_empty());
            }
        }
        assert_eq!(errors[0], errors[1]);
        Ok(())
    }

    #[test]
    fn site_power_follows_the_presented_grid_without_reserving_supply() -> Result<()> {
        use moon2510::world::Command;
        let mut state = client().state.unwrap();
        state.game = moon2510::skirmish::builders(2, 12)?.with_fog()?;
        let mut app = App::new(state);
        let builder = app.single().unwrap();
        let select = |app: &mut App, kind| -> Result<_> {
            app.placing = None;
            app.choose_building(kind)?;
            let state = app.state.as_ref().unwrap();
            let before = state.game.save();
            let mut c = Canvas::new(1200, 740);
            let world = app.visible_world(state);
            let view = app.board_view(&c, world);
            let at = app.sites(state)[0];
            app.cursor = view.center(at).map(|v| v * c.scale);
            let (text, color) = app.placement(&mut c, &view, state).unwrap();
            assert!(state.game.save() == before);
            Ok((at, text, color))
        };
        let (_, text, color) = select(&mut app, Building::Factory)?;
        assert_eq!(color, GOLD);
        assert!(text.contains("NO PLANT"));
        let building = Building::PowerPlant;
        let (at, text, _) = select(&mut app, building)?;
        assert!(text.contains("REACH"));
        let ticks = app
            .state
            .as_ref()
            .unwrap()
            .game
            .world()
            .construction_ticks(building)
            .unwrap();
        app.queue(&[Command::Construct {
            unit: builder,
            building,
            at,
        }])?;
        app.placing = None;
        for _ in (0..ticks).step_by(TICKS_PER_TURN) {
            app.submit()?;
        }
        app.show_frame(TICKS_PER_TURN);
        let (at, text, color) = select(&mut app, Building::Factory)?;
        let state = app.state.as_ref().unwrap();
        let world = app.visible_world(state);
        let demand = world.construction_demand(Building::Factory).unwrap();
        let grid = world.builder_power(state.player).unwrap();
        let source = grid.supply_at(at, demand).unwrap();
        assert_eq!(text, format!("NOW  {demand} POWER VIA #{}", source.get()));
        assert_eq!(color, VALID);
        app.cursor = [-1.; 2];
        let mut c = Canvas::new(1200, 740);
        let view = app.board_view(&c, world);
        assert_eq!(app.placement(&mut c, &view, state), None);
        Ok(())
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
    fn installed_plant_preview_matches_the_finished_building() -> Result<()> {
        use crate::display::models::{Models, Stage};
        use moon2510::{skirmish, world::Command};
        use std::sync::Arc;

        let wd = std::path::PathBuf::from(std::env::var("MOON_WD")?);
        let data = crate::Archive::open(&wd)?;
        let (mission, land) = data.mission("Every Army")?;
        let mut state = client().state.unwrap();
        state.game =
            skirmish::installed_builders(land, &mission, &data.parameters()?, 2, 12)?.with_fog()?;
        let building = Building::PowerPlant;
        let ticks = state.game.world().construction_ticks(building).unwrap();
        state.remaining = u32::from(ticks).div_ceil(TICKS_PER_TURN as u32) + 1;
        let models = Arc::new(Models::builders(&data, &state.game)?);
        let mut app = App::new(state);
        app.model = Some(models.clone());
        let unit = app.single().unwrap();
        app.choose_building(building)?;
        let state = app.state.as_ref().unwrap();
        let w = state.game.world();
        let mut c = Canvas::new(1200, 740);
        let mut view = app.board_view(&c, w);
        let p = w.unit(unit).unwrap().pos();
        let shape = w.construction_footprint(building).unwrap();
        let at = app
            .sites(state)
            .into_iter()
            .find(|&anchor| {
                let ([x, y], span) = foundation_symbol(anchor, shape);
                let adjacent = (span + 1.) * 0.5;
                (x - f32::from(p.x) - 0.5).abs() <= adjacent
                    && (y - f32::from(p.y) - 0.5).abs() <= adjacent
                    && view.on_board(&c, view.center(anchor))
                    && w.site_tiles(building, anchor)
                        .unwrap()
                        .all(|tile| w.visible(state.player, tile))
            })
            .unwrap();
        app.cursor = view.center(at);
        let index = models.preview_index(state.player, building).unwrap();
        let power = app.placement(&mut c, &view, state);
        assert!(power.as_ref().unwrap().0.contains("REACH"));
        let preview = c.placements.instances[&index][0];
        assert_eq!(preview.stage, Stage::Preview);
        assert!(!c.vertices.iter().any(|v| v.uv[1] <= -2.));

        // A constructor still moving off a legal pad should remain visible.
        let ([x, y], span) = foundation_symbol(at, shape);
        let offset = |to: f32, from: u16| (to - f32::from(from) - 0.5).clamp(-0.5, 0.5);
        view.offsets.insert(unit, [offset(x, p.x), offset(y, p.y)]);
        let mut moving = Canvas::new(1200, 740);
        assert_eq!(app.placement(&mut moving, &view, state), power);
        assert!(moving.placements.instances.is_empty());

        app.queue(&[Command::Construct { unit, at, building }])?;
        app.placing = None;
        app.submit()?;
        let state = app.state.as_ref().unwrap();
        let w = app.visible_world(state);
        let builder = w.unit(unit).unwrap();
        let (_, _, left) = builder.construction().unwrap();
        let progress = 1. - f32::from(left) / f32::from(ticks);
        let active = |no_hud| {
            let mut c = Canvas::new(1200, 740);
            c.no_hud = no_hud;
            let view = app.board_view(&c, w);
            assert!(app.construction_model(&mut c, &view, state, builder));
            let mut expected = preview.constructing(progress);
            if no_hud {
                // The clean board fills the whole window. Project the same
                // footprint into its viewport without the HUD margins.
                let center = [view.x + x * view.size, view.y + y * view.size];
                expected.rect = c.model_rect(center, span * view.size);
            }
            assert_eq!(c.placements.instances[&index], [expected]);
            c.vertices.len()
        };
        // Both modes outline the pad. Only the HUD has the two bar quads.
        let outline = active(true);
        assert!(outline > 0);
        assert_eq!(active(false), outline + 12);
        // Even when supplied the builder directly, a different observer
        // gets neither a staged model nor its welding light.
        let owner = state.player;
        let mut close = app.board_view(&c, w);
        close.size = 96.;
        close.x = c.w * 0.5 - x * close.size;
        close.y = c.h * 0.5 - y * close.size;
        app.state.as_mut().unwrap().player = Player(owner.0 ^ 1);
        let state = app.state.as_ref().unwrap();
        let builder = app.visible_world(state).unit(unit).unwrap();
        let mut other = Canvas::new(1200, 740);
        assert!(!app.construction_model(&mut other, &close, state, builder));
        assert!(other.vertices.is_empty() && other.placements.instances.is_empty());
        app.state.as_mut().unwrap().player = owner;
        for _ in (TICKS_PER_TURN..usize::from(ticks)).step_by(TICKS_PER_TURN) {
            app.submit()?;
        }
        app.show_frame(TICKS_PER_TURN);
        let mut finished = Canvas::new(1200, 740);
        app.frame(&mut finished, app.state.as_ref().unwrap());
        let built = finished.placements.instances[&index][0];
        assert_eq!(built.stage, Stage::Complete);
        assert_eq!(built.preview(), preview);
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
