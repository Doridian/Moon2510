//! Built-in vehicles, mine and factory. Each facet samples one palette entry, so
//! recoloring a player needs neither a texture pack nor extra draw calls.
mod carrier;
mod constructor;
mod factory;
mod mine;
mod tank;

use super::{Building, Kind, Models, Player, Product, Result, World};
use crate::{
    display::{
        art,
        models::{Model, Picture},
    },
    geometry::{Node, Vertex},
};

type Point = [f32; 3];

#[derive(Clone, Copy)]
enum Paint {
    Rubber,
    Iron,
    Steel,
    Silver,
    Team,
    Shade,
    Gold,
    Ore,
    Glass,
    Lamp,
    Tail,
    Bronze,
    Copper,
    Sand,
    Soot,
}

fn palette(player: Player) -> Picture {
    let team = art::team(player);
    let colors: [u32; 16] = [
        0x212834,
        0x424e5b,
        0x82929c,
        0xcbdbda,
        team,
        (team & 0xfefefe) >> 1,
        0xffb42c,
        0xe47735,
        0x16405c,
        0xfff6c0,
        0xff543b,
        0x906940,
        0xc0834d,
        0xdab784,
        0x372e2b,
        0,
    ];
    let pixels = colors
        .into_iter()
        .flat_map(|rgb| {
            let [_, r, g, b] = rgb.to_be_bytes();
            [r, g, b, 255]
        })
        .collect();
    Picture::new([16, 1], pixels)
}

fn cross([a, b, c]: Point, [x, y, z]: Point) -> Point {
    [b * z - c * y, c * x - a * z, a * y - b * x]
}

fn unit(p: Point) -> Point {
    let norm = p[0].hypot(p[1]).hypot(p[2]);
    p.map(|v| v / norm)
}

fn diff(a: Point, b: Point) -> Point {
    std::array::from_fn(|i| a[i] - b[i])
}

struct Rig {
    parts: Vec<Node>,
}

fn part(turret: Option<[f32; 2]>) -> Node {
    Node {
        vertices: Vec::new(),
        faces: Vec::new(),
        texture: "palette".into(),
        turret,
        muzzles: [None; 4],
    }
}

impl Rig {
    fn turret(&mut self) {
        self.parts.push(part(Some([0., 0.])));
    }

    fn muzzle(&mut self, at: Point) {
        self.parts
            .last_mut()
            .expect("each rig starts with a hull")
            .muzzles[0] = Some(at);
    }

    fn face(&mut self, points: &[Point], paint: Paint) {
        let part = self.parts.last_mut().expect("each rig starts with a hull");
        let normal = unit(cross(
            diff(points[1], points[0]),
            diff(points[2], points[0]),
        ));
        let uv = [(paint as u8 as f32 + 0.5) / 16., 0.5];
        let start = u16::try_from(part.vertices.len()).expect("fixed vehicle mesh");
        for (i, &position) in points.iter().enumerate() {
            part.vertices.push(Vertex {
                position,
                normal,
                uv,
            });
            if i >= 2 {
                let last = start + i as u16;
                part.faces.push([start, last - 1, last]);
            }
        }
    }

    fn shell<const N: usize>(&mut self, mut lower: [Point; N], upper: [Point; N], paint: Paint) {
        self.face(&upper, paint);
        for i in 0..N {
            let j = (i + 1) % N;
            self.face(&[lower[i], lower[j], upper[j], upper[i]], paint);
        }
        lower.reverse();
        self.face(&lower, paint);
    }

    // Forward +X, track separation along Y, height above ground +Z.
    fn plate(&mut self, [x, y, z]: Point, size: Point, bevel: f32, paint: Paint) {
        let [a, b, h] = size.map(|s| s * 0.5);
        let d = bevel.min(a.min(b) * 0.95);
        if d <= 0. {
            let cap = |w| {
                [
                    [x - a, y - b, w],
                    [x + a, y - b, w],
                    [x + a, y + b, w],
                    [x - a, y + b, w],
                ]
            };
            self.shell(cap(z - h), cap(z + h), paint);
        } else {
            let cap = |w| {
                [
                    [x - a + d, y - b, w],
                    [x + a - d, y - b, w],
                    [x + a, y - b + d, w],
                    [x + a, y + b - d, w],
                    [x + a - d, y + b, w],
                    [x - a + d, y + b, w],
                    [x - a, y + b - d, w],
                    [x - a, y - b + d, w],
                ]
            };
            self.shell(cap(z - h), cap(z + h), paint);
        }
    }

    fn beam(&mut self, from: Point, to: Point, width: f32, paint: Paint) {
        let along = unit(diff(to, from));
        let up = if along[2].abs() > 0.99 {
            [0., 1., 0.]
        } else {
            [0., 0., 1.]
        };
        let u = unit(cross(up, along));
        let v = cross(along, u);
        let cap = |p: Point| {
            [[-1., -1.], [1., -1.], [1., 1.], [-1., 1.]]
                .map(|[a, b]| std::array::from_fn(|i| p[i] + 0.5 * width * (a * u[i] + b * v[i])))
        };
        self.shell(cap(from), cap(to), paint);
    }

    fn chassis(&mut self) {
        use Paint::*;
        for y in [-0.51, 0.51] {
            self.plate([0., y, 0.155], [1.62, 0.28, 0.31], 0.068, Rubber);
            self.plate([0., y * 1.22, 0.15], [1.43, 0.086, 0.19], 0.025, Iron);
            for i in -4..=4 {
                let x = i as f32 * 0.17;
                self.plate([x, y, 0.306], [0.105, 0.29, 0.04], 0., Steel);
            }
        }
    }
}

fn model(player: Player, kind: Kind) -> Result<Model> {
    let mut r = Rig {
        parts: vec![part(None)],
    };
    let mobile = !matches!(kind, Kind::Structure(_));
    if mobile {
        r.chassis();
    }
    let mut bay = None;
    match kind {
        Kind::Constructor => constructor::build(&mut r),
        Kind::AlternateVehicle => return Err("alternate vehicle requires installed art".into()),
        Kind::Vehicle | Kind::LoadedVehicle => tank::build(&mut r, kind == Kind::LoadedVehicle),
        Kind::Carrier | Kind::LoadedCarrier => carrier::build(&mut r, kind == Kind::LoadedCarrier),
        Kind::Structure(Building::Factory) => bay = Some(factory::build(&mut r)),
        Kind::Structure(Building::Mine) => mine::build(&mut r),
        Kind::Structure(_) => return Err("no procedural mesh for this building".into()),
    }
    let mut mesh = Model::build(&r.parts, mobile, |_| Ok(palette(player)))?;
    if let Some([shutter, lamps]) = bay {
        // Negative tags share the turret flag slot without changing the
        // texture coordinates, bounds, batch count or mobile gun flags.
        for (range, tag) in [(shutter, -1.), (lamps, -2.)] {
            for vertex in &mut mesh.vertices[range] {
                vertex[10] = tag;
            }
        }
    }
    Ok(mesh)
}

impl Models {
    pub(in crate::display) fn add_skirmish_models(&mut self, world: &World) {
        let mut used: usize = self.meshes.iter().map(Model::bytes).sum();
        for kind in [
            Kind::Constructor,
            Kind::Vehicle,
            Kind::LoadedVehicle,
            Kind::Carrier,
            Kind::LoadedCarrier,
            Kind::Structure(Building::Factory),
            Kind::Structure(Building::Mine),
        ] {
            let include = match kind {
                Kind::LoadedVehicle => !world.builder_skirmish(),
                Kind::Vehicle | Kind::Structure(Building::Factory) => true,
                _ => world.builder_skirmish(),
            };
            if !include {
                continue;
            }
            for owner in world.players() {
                if let Ok(mesh) = model(owner, kind)
                    && used + mesh.bytes() <= crate::display::models::MODEL_BUDGET
                {
                    used += mesh.bytes();
                    self.products
                        .push((Product::Skirmish(owner, kind), self.meshes.len()));
                    self.meshes.push(mesh);
                }
            }
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::display::facing::Facing;

    #[test]
    fn arena_resolves_every_spawn_by_slot_and_kind() -> Result<()> {
        use moon2510::{land::Land, skirmish};
        let arena = skirmish::start_match(Land::arena(), 16, None, 12)?;
        let world = arena.world();
        assert!(world.stock_skirmish());
        let mut models = Models::default();
        models.add_skirmish_models(world);
        assert_eq!(models.meshes.len(), 48);
        let mut seen = std::collections::BTreeSet::new();
        for u in world.units() {
            let index = models.visible_index(u, world, Player(0)).unwrap();
            assert!(seen.insert(index));
            assert_eq!(models.meshes[index].muzzles.is_empty(), u.is_factory());
        }
        assert_eq!(seen.len(), 32);
        Ok(())
    }

    #[test]
    fn only_factory_shutter_and_signal_faces_use_negative_tags() -> Result<()> {
        let owner = Player(0);
        for kind in [
            Kind::Constructor,
            Kind::Vehicle,
            Kind::LoadedVehicle,
            Kind::Carrier,
            Kind::LoadedCarrier,
            Kind::Structure(Building::Mine),
        ] {
            assert!(model(owner, kind)?.vertices.iter().all(|v| v[10] >= 0.));
        }

        let factory = model(owner, Kind::Structure(Building::Factory))?;
        assert_eq!(factory.batches.len(), 1);
        let mut door = [0usize; 16];
        let mut signals = [false; 2];
        let mut headlights = [false; 2];
        for face in factory.vertices.as_chunks::<3>().0 {
            let tag = face[0][10];
            assert!(face.iter().all(|v| v[10] == tag));
            let paint = (face[0][6] * 16.) as usize;
            let side = usize::from(face[0][1] > 0.08);
            if tag == -1. {
                door[paint] += 1;
                assert!(face.iter().all(|v| v[2] + 0.48 >= 0.6399));
            } else if tag == -2. {
                assert_eq!(paint, Paint::Lamp as usize);
                assert!(face.iter().all(|v| v[2] > 0.64));
                signals[side] = true;
            } else {
                assert_eq!(tag, 0.);
                if paint == Paint::Lamp as usize {
                    assert!(face.iter().all(|v| v[0] < 0.735 && v[2] < 0.4));
                    headlights[side] = true;
                }
            }
        }
        // Five slats, one window strip, two dividers and one backing.
        for (paint, boxes) in [
            (Paint::Steel, 5),
            (Paint::Glass, 1),
            (Paint::Iron, 2),
            (Paint::Soot, 1),
        ] {
            assert_eq!(door[paint as usize], 12 * boxes);
        }
        assert_eq!(door.iter().sum::<usize>(), 12 * 9);
        assert_eq!(signals, [true; 2]);
        assert_eq!(headlights, [true; 2]);
        Ok(())
    }

    #[test]
    fn basin_tracks_keep_silhouettes_and_weapon_identity() -> Result<()> {
        let owner = Player(0);
        let empty = model(owner, Kind::Carrier)?;
        let loaded = model(owner, Kind::LoadedCarrier)?;
        assert_eq!(empty.bounds, loaded.bounds);
        assert!(loaded.vertices.len() > empty.vertices.len());
        let digger = model(owner, Kind::Constructor)?;
        let tank = model(owner, Kind::Vehicle)?;
        let cargo = model(owner, Kind::LoadedVehicle)?;
        assert_eq!(tank.bounds, cargo.bounds);
        assert_eq!(tank.muzzles, cargo.muzzles);
        assert_ne!(tank.vertices, cargo.vertices);
        let factory = model(owner, Kind::Structure(Building::Factory))?;
        let mine = model(owner, Kind::Structure(Building::Mine))?;
        for rig in [&empty, &loaded, &digger, &tank, &factory, &mine] {
            assert_eq!(rig.batches.len(), 1);
            assert!(rig.vertices.iter().all(|v| v.iter().all(|n| n.is_finite())));
            assert!(
                rig.vertices
                    .iter()
                    .all(|v| (v[3].hypot(v[4]).hypot(v[5]) - 1.).abs() < 0.0001)
            );
        }
        for n in 0..32 {
            let f = Facing {
                hull: 0.,
                turret: n as f32 * std::f32::consts::TAU / 32.,
            };
            let [x, y] = tank.muzzle(f, 0).unwrap();
            assert!(x.abs() < 0.5 && y.abs() < 0.5);
            assert!(empty.muzzle(f, 0).is_none());
            assert!(loaded.muzzle(f, 0).is_none());
            assert!(digger.muzzle(f, 0).is_none());
        }
        let other = model(Player(1), Kind::Vehicle)?;
        assert_eq!(tank.vertices, other.vertices);
        assert_ne!(tank.batches[0].1.pixels, other.batches[0].1.pixels);
        Ok(())
    }
}
