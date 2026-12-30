use super::{CLIFF, Canvas, Command, Land, Layer, Minimap, Player, Pos, World};

const VIEWER: Player = Player(0);
const START: Pos = Pos { x: 1, y: 4 };
const EDGE: Pos = Pos { x: 11, y: 4 };
const PEAK: Pos = Pos { x: 12, y: 4 };

fn ridge(height: u16) -> crate::Result<World> {
    let mut bytes = vec![0; 32 + 7 * 32 * 16 + 4];
    bytes[0] = 32;
    bytes[4] = 16;
    let offset = 32 + 2 * usize::from(PEAK.y * 32 + PEAK.x);
    bytes[offset..offset + 2].copy_from_slice(&height.to_le_bytes());
    let mut world = World::new(Land::parse(&bytes, None)?, 12);
    world.spawn(VIEWER, START)?;
    world.spawn(Player(1), Pos { x: 29, y: 4 })?;
    world.enable_fog()?;
    Ok(world)
}

// Sample the last rectangle covering this tile, whether the renderer
// combined adjacent cliffs into a run or painted them separately.
fn color_at(map: &Minimap, canvas: &Canvas, at: Pos) -> [f32; 4] {
    let [x, y, ..] = canvas.model_rect(map.center(at), 0.);
    let rect = canvas.vertices.as_chunks::<6>().0.iter().rev().find(|q| {
        let [left, top] = q[0].pos;
        let [right, bottom] = q[2].pos;
        (left..right).contains(&x) && (bottom..top).contains(&y)
    });
    rect.unwrap()[0].color
}

#[test]
fn cliff_needs_all_corners_then_dims_only_tiles_out_of_sight() -> crate::Result<()> {
    let flat = ridge(0)?;
    let mut world = ridge(180)?;
    let map = Minimap::new(&Canvas::new(1200, 740), world.land());
    let draw = |w: &World| {
        let mut c = Canvas::new(1200, 740);
        map.terrain(&mut c, w, VIEWER, Layer::Surface);
        c
    };
    assert!(flat.standable(EDGE) && !world.standable(EDGE));
    assert!(world.visible(VIEWER, EDGE) && !world.explored(VIEWER, PEAK));
    let before = draw(&world);
    let reference = draw(&flat);
    assert_eq!(before.vertices.len(), reference.vertices.len());
    for (a, b) in before.vertices.iter().zip(&reference.vertices) {
        assert_eq!((a.pos, a.color, a.uv), (b.pos, b.color, b.uv));
    }

    let color = |rgb: u32| {
        let [r, g, b] = [16, 8, 0].map(|shift| ((rgb >> shift) & 255u32) as f32 / 255.);
        [r, g, b, 1.]
    };
    assert_ne!(color_at(&map, &before, EDGE), color(CLIFF));
    let unit = world.unit_at(START).unwrap().id();
    for to in [Pos { x: 6, y: 4 }, START] {
        world.issue(VIEWER, Command::Move { unit, to })?;
        for _ in 0..6 {
            world.step()?;
        }
        // The ridge crosses a sight-cell boundary. On withdrawal the near
        // tile stays visible while the far one becomes remembered terrain.
        assert!(world.visible(VIEWER, EDGE) && world.explored_corners(VIEWER, PEAK));
        assert_eq!(world.visible(VIEWER, PEAK), to != START);
        let terrain = draw(&world);
        let far = if to == START {
            (CLIFF & 0xfefefe) >> 1
        } else {
            CLIFF
        };
        assert_eq!(color_at(&map, &terrain, EDGE), color(CLIFF));
        assert_eq!(color_at(&map, &terrain, PEAK), color(far));
    }
    Ok(())
}
