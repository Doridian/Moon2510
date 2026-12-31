//! Ground-level concrete and curb details for the surface layer.
use super::{Canvas, Footprint, Player, Pos, View, World, art, structure_visible};

impl View {
    pub(super) fn concrete_foundations(&self, c: &mut Canvas, world: &World, player: Player) {
        let start = c.vertices.len();
        let [left, top, right, bottom] = self.bounds(c, world);
        for unit in world
            .visible_units_on(player, self.layer)
            .filter(|u| u.building().is_some())
        {
            let known = |at| structure_visible(world, player, unit.player(), self.layer, at);
            for tile in unit.tiles().filter(|&at| known(at)) {
                if !(left..right).contains(&tile.x) || !(top..bottom).contains(&tile.y) {
                    continue;
                }
                let [x, y] = [tile.x, tile.y].map(|v| f32::from(v) + 0.5);
                let (center, size) = self.project_at([x, y]);
                let project = |[dx, dy]: [f32; 2]| {
                    if self.projection.is_some() {
                        self.project_at([x + dx / size, y + dy / size]).0
                    } else {
                        [center[0] + dx, center[1] + dy]
                    }
                };
                pad(
                    c,
                    project,
                    size,
                    tile,
                    exposed(unit.footprint(), unit.pos(), tile, known),
                    art::unit_color(unit),
                );
            }
        }
        // Terrain has already set the light for this visible frame.
        for v in &mut c.vertices[start..] {
            for (channel, light) in v.color[..3].iter_mut().zip(c.placements.light.ground) {
                *channel *= light;
            }
        }
    }
}

fn exposed(shape: Footprint, anchor: Pos, tile: Pos, known: impl Fn(Pos) -> bool) -> [bool; 4] {
    [(0, -1), (1, 0), (0, 1), (-1, 0)].map(|(dx, dy)| {
        let (Some(x), Some(y)) = (tile.x.checked_add_signed(dx), tile.y.checked_add_signed(dy))
        else {
            return true;
        };
        !known(Pos { x, y }) || !shape.contains(anchor, Pos { x, y })
    })
}

fn pad(
    c: &mut Canvas,
    project: impl Fn([f32; 2]) -> [f32; 2],
    size: f32,
    tile: Pos,
    edges: [bool; 4],
    team: u32,
) {
    // Work in tile-local pixels for the existing level-of-detail thresholds,
    // then put every corner (even a drain or curb) on the same ground plane.
    let rect = |c: &mut Canvas, x, y, w, h, color| {
        let [nw, ne, se, sw] = [[x, y], [x + w, y], [x + w, y + h], [x, y + h]].map(&project);
        c.tri(nw, ne, se, color);
        c.tri(nw, se, sw, color);
    };
    let [north, east, south, west] = edges;
    let gap = (size * 0.025).min(1.8);
    let inset = |outer| if outer { gap } else { 0. };
    let left = -size * 0.5 + inset(west);
    let top = -size * 0.5 + inset(north);
    let w = size * 0.5 - inset(east) - left;
    let h = size * 0.5 - inset(south) - top;

    // Let a little of the original surface texture show through the
    // weathered slab. Keep the variation fixed to the tile during pans.
    let key = u32::from(tile.x) | u32::from(tile.y) << 16;
    let noise = (key ^ key.rotate_left(9)).wrapping_mul(0x9e37_79b9);
    let stone = [0x827e71, 0x79786d, 0x838073, 0x7e7b70][(noise >> 30) as usize];
    let slab = c.vertices.len();
    rect(c, left, top, w, h, stone);
    for v in &mut c.vertices[slab..] {
        v.color[3] = 0.79;
    }

    // Only one tile draws a shared joint. At high zoom each slab is
    // divided into four smaller cast panels with a recessed seam.
    let seam = (size * 0.018).clamp(0.75, 1.4);
    if !north {
        rect(c, left, top, w, seam, 0x565549);
    }
    if !west {
        rect(c, left, top, seam, h, 0x565549);
    }
    if size >= 36. {
        rect(c, left, -seam, w, seam, 0x615f54);
        rect(c, left, 0., w, seam, 0x8b877b);
        rect(c, -seam, top, seam, h, 0x615f54);
        rect(c, 0., top, seam, h, 0x8b877b);
        // Recessed drain cover, inset on an alternating side of the slab.
        if noise & 1 == 0 {
            let u = size / 64.;
            let x = if noise & 2 == 0 { -20. } else { 8. } * u;
            let y = if noise & 4 == 0 { -22. } else { 16. } * u;
            rect(c, x, y, 12. * u, 7. * u, 0x939083);
            rect(c, x, y, 12. * u, 6. * u, 0x494b45);
            for i in [2., 5., 8.] {
                rect(c, x + i * u, y + u, 1.5 * u, 4. * u, 0x76786d);
            }
        }
    }

    // Each exposed edge has a dark foot and a sloped lip. Paint only
    // the ends that meet another exposed edge, including around gaps.
    let curb = (size * 0.065).clamp(1., 4.5);
    for (side, outer) in edges.into_iter().enumerate() {
        if !outer {
            continue;
        }
        let length = if side % 2 == 0 { w } else { h };
        let mut strip = |a: f32, span: f32, depth: f32, thickness: f32, color| {
            let (x, y, width, height) = match side {
                0 => (left + a, top + depth, span, thickness),
                1 => (left + w - depth - thickness, top + a, thickness, span),
                2 => (
                    left + w - a - span,
                    top + h - depth - thickness,
                    span,
                    thickness,
                ),
                _ => (left + depth, top + h - a - span, thickness, span),
            };
            rect(c, x, y, width, height, color);
        };
        let lip = if side == 0 || side == 3 {
            0xa39e8e
        } else {
            0x68665a
        };
        strip(0., length, 0., curb, 0x44423a);
        strip(0., length, curb * 0.32, curb * 0.56, lip);
        let tab = size * 0.14;
        let start = if size >= 28. { curb } else { 0. };
        if edges[(side + 3) % 4] {
            strip(start, tab, curb * 0.3, curb * 0.64, team);
        }
        if edges[(side + 1) % 4] {
            strip(length - start - tab, tab, curb * 0.3, curb * 0.64, team);
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::display::{App, MouseButton, facing, light::Light, scene::Camera, tests::client};
    use moon2510::{
        land::Land,
        mission::Layer,
        skirmish,
        world::{Building, Command},
    };

    fn check_contact(app: &App, w: &World, viewer: Player, hidden: Pos, tip: Pos) {
        let plant = w.unit_at(hidden).unwrap();
        assert!(plant.occupies(tip));
        assert!(w.visible_unit(viewer, plant));
        assert!(!w.visible(viewer, hidden));
        for (at, known) in [(hidden, false), (tip, true)] {
            assert_eq!(facing::seen(w, viewer, Layer::Surface, at), known);
            for upper in [false, true] {
                let pick = |p| {
                    app.click_unit(w, p, at, upper, MouseButton::Right)
                        .map(|u| u.id())
                };
                assert_eq!(pick(viewer), known.then_some(plant.id()));
                assert_eq!(pick(plant.player()), Some(plant.id()));
                assert_eq!(
                    app.hover_unit(w, viewer, at, upper).map(|u| u.id()),
                    known.then_some(plant.id())
                );
            }
        }
    }

    #[test]
    fn hidden_half_of_a_sighted_plant_accepts_no_target_or_shot_marker() -> crate::Result<()> {
        let (w, anchor, tip) = crate::terminal::fog_tests::partial_plant()?;
        check_contact(&client(), &w, Player(0), anchor, tip);
        Ok(())
    }

    #[test]
    fn curbs_follow_the_walkable_corner_without_crossing_tile_boundaries() -> crate::Result<()> {
        let shape = Footprint::decode(0xc800)?;
        let anchor = Pos { x: 5, y: 5 };
        let right = Pos { x: 6, y: 5 };
        let below = Pos { x: 5, y: 6 };
        let edges = |at| exposed(shape, anchor, at, |_| true);
        assert_eq!(edges(anchor), [true, false, false, true]);
        assert_eq!(edges(right), [true, true, true, false]);
        assert_eq!(edges(below), [false, true, true, true]);
        assert_eq!(
            exposed(shape, anchor, anchor, |at| at.x <= anchor.x),
            [true, true, false, true]
        );
        let mut c = Canvas::new(1200, 740);
        for tile in [anchor, right, below] {
            for size in [8., 22., 36., 64., 160.] {
                c.vertices.clear();
                pad(
                    &mut c,
                    |[x, y]| [600. + x, 370. + y],
                    size,
                    tile,
                    edges(tile),
                    0x48e6f4,
                );
                assert!(!c.vertices.is_empty());
                assert!(c.vertices.iter().all(|v| {
                    v.pos[0].abs() * c.w <= size + 0.001 && v.pos[1].abs() * c.h <= size + 0.001
                }));
            }
        }
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_partial_plant_shows_a_contact_without_mesh_or_shadow() -> crate::Result<()> {
        use crate::display::models::Models;
        use moon2510::{
            mission::Mission,
            session::TICKS_PER_TURN,
            turns::{Host, MachineId, OrderNo, OrderSource},
        };

        // Two dry starts with ore. P0 sees through row 19. The ED plant's
        // northern tile is in sight while its anchor is one row beyond.
        let data = crate::Archive::open(std::path::Path::new(&std::env::var("MOON_WD")?))?;
        let mut level = b"LD\0\x03".to_vec();
        for word in [16u32, 32, 0, 0, 0] {
            level.extend(word.to_le_bytes());
        }
        let mut header = vec![0; 21]; // v7 name, land ID and liquid
        header.extend(2u32.to_le_bytes());
        header.extend([16, 0, 32, 0, 0, 0, 0, 0]);
        let mut ore = [0; 16 * 32];
        for y in [8u8, 21] {
            ore[usize::from(y) * 16 + 9] = 1;
            header.extend([1, 0, 0, 0, 9, y]);
        }
        header.extend([0; 14 * 6 + 8]);
        level.extend([0; 4 * 16 * 32]);
        level.extend(ore);
        level.extend([0; 4 + 2 * 16 * 32]);
        let mut state = client().state.unwrap();
        state.game = skirmish::installed_builders(
            Land::parse(&level, None)?,
            &Mission::parse(&header, None)?,
            &data.parameters()?,
            2,
            12,
        )?
        .with_fog()?;
        let w = state.game.world();
        let unit = w.units().find(|u| u.player() == Player(1)).unwrap().id();
        let at = Pos { x: 9, y: 20 };
        let tip = Pos { x: 9, y: 19 };
        let building = Building::PowerPlant;
        let ticks = w.construction_ticks(building).unwrap();
        let mut host = Host::new(2)?;
        let mut source = OrderSource::new(MachineId(1), OrderNo(0))?;
        host.submit(source.issue(Command::Construct { unit, at, building })?)?;
        for _ in (0..ticks).step_by(TICKS_PER_TURN) {
            state.game.advance(host.seal()?)?;
        }
        let models = Models::builders(&data, &state.game)?;
        let mut app = App::new(state);
        app.model = Some(std::sync::Arc::new(models));
        app.camera.focus = [9.5, 20.];
        app.camera.zoom = 2.;
        let state = app.state.as_ref().unwrap();
        let w = state.game.world();
        let plant = w.unit_at(at).unwrap();
        let mesh = app.model.as_ref().unwrap().resolve(plant, w).unwrap();
        assert_eq!(
            super::super::partial_contact(w, state.player, plant),
            Some(tip)
        );
        check_contact(&app, w, state.player, at, tip);

        let mut c = Canvas::new(1200, 740);
        let view = app.camera.view(&c, w);
        let boundary = view.center(at)[1] - 0.5 * view.size;
        for concrete in [false, true] {
            if concrete {
                view.concrete_foundations(&mut c, w, state.player);
            } else {
                view.foundations(&mut c, w, state.player);
            }
            assert!(!c.vertices.is_empty());
            assert!(
                c.vertices
                    .iter()
                    .all(|v| (1. - v.pos[1]) * c.h * 0.5 <= boundary + 0.001)
            );
            c.vertices.clear();
        }
        // Hover reveals idle health only on the visible part of the plant.
        for (tile, count) in [(at, 0), (tip, 6)] {
            let mut c = Canvas::new(1200, 740);
            app.cursor = view.center(tile).map(|v| v * c.scale);
            app.frame(&mut c, state);
            // The GPU uses this same instance list for both passes.
            assert!(!c.placements.instances.contains_key(&mesh));
            let health = [118_f32, 233., 172.].map(|n| n / 255.);
            let bars: Vec<_> = c.vertices[c.placements.split..]
                .iter()
                .filter(|v| v.color[..3] == health)
                .map(|v| [(1. + v.pos[0]) * c.w * 0.5, (1. - v.pos[1]) * c.h * 0.5])
                .filter(|&[x, y]| {
                    (x - view.center(tip)[0]).abs() < view.size && (y - boundary).abs() < view.size
                })
                .collect();
            assert_eq!(bars.len(), count);
            assert!(bars.iter().all(|p| p[1] < view.center(tip)[1]));
        }

        let mut owner = Canvas::new(1200, 740);
        app.state.as_mut().unwrap().player = Player(1);
        app.frame(&mut owner, app.state.as_ref().unwrap());
        assert!(owner.placements.instances.contains_key(&mesh));
        Ok(())
    }

    #[test]
    fn projected_slab_and_all_its_details_stay_on_the_factory_tile() -> crate::Result<()> {
        let mut w = World::new(Land::flat(64, 64)?, 0);
        let tile = Pos { x: 32, y: 32 };
        w.spawn_factory(Player(0), tile)?;
        let mut c = Canvas::new(1200, 740);
        let mut camera = Camera::new(&w, Player(0));
        camera.perspective = true;
        let view = camera.view(&c, &w);
        view.concrete_foundations(&mut c, &w, Player(0));
        assert!(c.vertices.len() > 6);
        let slab = &c.vertices[..6];
        let far = slab[1].pos[0] - slab[0].pos[0];
        let near = slab[4].pos[0] - slab[5].pos[0];
        assert!(near > far);
        for v in &c.vertices {
            let [x, y] = view.map_at([(1. + v.pos[0]) * c.w * 0.5, (1. - v.pos[1]) * c.h * 0.5]);
            assert!((32. ..33.).contains(&x) && (32. ..33.).contains(&y));
        }
        Ok(())
    }

    #[test]
    fn concrete_follows_visibility_layer_and_daylight() -> crate::Result<()> {
        let mut w = World::new(Land::flat(32, 16)?, 4);
        w.spawn(Player(0), Pos { x: 3, y: 4 })?;
        w.spawn_factory(Player(1), Pos { x: 26, y: 4 })?;
        w.enable_fog()?;
        let mut c = Canvas::new(1200, 740);
        let mut view = Camera::new(&w, Player(1)).view(&c, &w);
        view.concrete_foundations(&mut c, &w, Player(0));
        assert!(c.vertices.is_empty());
        let mut sample = |view: &View, phase| {
            c.vertices.clear();
            c.placements.light = Light::phase(phase);
            view.concrete_foundations(&mut c, &w, Player(1));
            c.vertices.first().map(|v| v.color)
        };
        let day = sample(&view, 128).unwrap();
        let night = sample(&view, 0).unwrap();
        assert!(day[0] > day[2] && day[0] > night[0] && night[2] > night[0]);
        view.layer = Layer::Tunnel;
        assert!(sample(&view, 128).is_none());
        Ok(())
    }
}
