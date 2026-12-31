use super::*;
use crate::display::Canvas;
use crate::display::facing::{Headings, placed_angle};
use moon2510::{
    mission::Layer,
    parameters::{ED_TOWER, UCS_TOWER},
    turns::Host,
};

#[test]
fn tower_muzzle_uses_the_placed_socket_and_bounds_but_live_aim() {
    let id = UnitId::new(1).unwrap();
    let mut models = Models::default();
    let mut ground = [0.; 11];
    ground[2] = -1.;
    models.meshes.push(Model {
        vertices: vec![[0.; 11], ground],
        bounds: [0., 0., 0., 1.],
        muzzles: vec![[1., 0., 0., 2., 0.]],
        batches: Vec::new(),
        damage: Default::default(),
    });
    // The socket sits one unit east of center, regardless of the gun's aim.
    let hull = placed_angle(64);
    let bounds = [1., 0., 0., 0.125];
    models.foundations.insert(
        id,
        Foundation {
            hull,
            bounds,
            tower: true,
        },
    );
    for (turret, tip) in [(0., [0., 0.09 - SIN * 0.25]), (hull, [0.25, 0.09])] {
        let live = Facing { hull: 0., turret };
        let pose = models.board_instance(0, id, [0.; 4], live);
        assert_eq!(pose.bounds, bounds);
        assert_eq!(
            pose.angles,
            models.meshes[0]
                .instance([0.; 4], Facing { hull, turret })
                .angles
        );
        let muzzle = models.board_muzzle(0, id, live, 0).unwrap();
        for (actual, expected) in muzzle.into_iter().zip(tip) {
            assert!((actual - expected).abs() < 1e-6);
        }

        let mut c = Canvas::new(1200, 740);
        let symbol = ([800., 420.], 200.);
        let fire = |c: &Canvas| models.projected_muzzle(c, symbol, 0, id, live, 0).unwrap();
        let flat = fire(&c);
        for ((actual, center), offset) in flat.into_iter().zip(symbol.0).zip(tip) {
            assert!((actual - (center + offset * symbol.1)).abs() < 0.001);
        }
        // The barrel is one unit above the lowest vertex. Project it
        // directly using the placed base's scale and the gun's live aim.
        c.placements.perspective = Some([0.1, 1000., 740.]);
        for yaw in [0., std::f32::consts::FRAC_PI_2, -0.65] {
            c.placements.yaw = yaw;
            let [x, y] = fire(&c);
            let south = -2. * (turret + yaw).cos();
            let pixels = symbol.1 * bounds[3];
            let depth = 1. - (COS * south + SIN) * pixels / 1000.;
            let u = 600. + (200. + pixels * 2. * (turret + yaw).sin()) / depth;
            let v = 333. + (87. + pixels * (SIN * south - COS)) / depth;
            assert!((x - u).abs() < 0.001);
            assert!((y - v).abs() < 0.001);
        }
    }
}

#[test]
#[ignore = "set MOON_WD to the installed WDFiles directory"]
fn installed_aegeansea_tower_bearings_survive_restore_and_late_sight() -> Result<()> {
    let wd = std::env::var("MOON_WD")?;
    let data = Archive::open(std::path::Path::new(&wd))?;
    let (mission, land) = data.mission("aegeansea")?;
    let mut game = Deployment::read(land.clone(), &mission, &data.parameters()?, 12)?
        .start(4)?
        .with_fog()?;
    let opening = Models::load(&data, &game, &mission)?;
    game.advance(Host::new(4)?.seal()?)?;
    let restored = Session::restore(land, &game.save())?;
    let models = Models::load(&data, &restored, &mission)?;
    let world = restored.world();
    let mut headings = Headings::default();
    let mut angles = std::collections::BTreeSet::new();
    for (owner, hull) in [
        (Player(0), UCS_TOWER),
        (Player(1), ED_TOWER),
        (Player(3), UCS_TOWER),
    ] {
        headings.observe_placed(world, owner, Layer::Surface, Some(&models));
        let mut towers = world
            .units()
            .filter(|u| u.player() == owner && u.building() == Some(Building::Tower))
            .peekable();
        assert!(towers.peek().is_some());
        for tower in towers {
            let at = tower.pos();
            let placed = mission
                .placements()
                .iter()
                .find(|p| p.entry.eq_ignore_ascii_case(hull) && (p.at.x, p.at.y) == (at.x, at.y))
                .unwrap();
            let angle = placed_angle(placed.facing);
            angles.insert(placed.facing);
            let id = tower.id();
            let index = models.visible_index(tower, world, owner).unwrap();
            assert_eq!(opening.index(tower), Some(index));
            let facing = headings.get(id);
            assert_eq!(facing.hull, angle);
            assert_eq!(facing.turret, angle);
            let pose = models.board_instance(index, id, [0.; 4], facing);
            assert_eq!(pose, opening.board_instance(index, id, [0.; 4], facing));
            assert!(models.board_muzzle(index, id, facing, 0).is_some());
        }
    }
    assert!(angles.into_iter().eq([0, 64, 128, 192]));
    check_lc_foundations(&mission, world, &opening, &models);
    check_grid_foundations(world, &opening, &models);
    Ok(())
}

fn check_grid_foundations(world: &moon2510::world::World, opening: &Models, models: &Models) {
    use crate::display::art;

    let mut checked = std::collections::BTreeSet::new();
    let mut headings = Headings::default();
    for owner in world.players() {
        headings.observe_placed(world, owner, Layer::Surface, Some(models));
        for u in world.visible_units(owner).filter(|u| u.player() == owner) {
            let Some(kind) = u.grid_kind() else { continue };
            let id = u.id();
            let guns = usize::from(kind.guns());
            let index = models.visible_index(u, world, owner).unwrap();
            let mesh = &models.meshes[index];
            let hull = placed_angle(opening.opening[&id]);
            assert_eq!(headings.get(id).hull, hull);
            // Different live angles exercise the fixed footing and live
            // bearings of every socket, including the four-cell fort.
            let live = Facing {
                hull: hull + 1.,
                turret: hull + 2.,
            };
            let fixed = Facing {
                hull,
                turret: if guns > 0 { live.turret } else { hull },
            };
            let pose = models.board_instance(index, id, [0.; 4], live);
            assert_eq!(pose, opening.board_instance(index, id, [0.; 4], live));
            assert_eq!(pose.angles, mesh.instance([0.; 4], fixed).angles);
            assert_eq!(mesh.muzzles.len(), guns, "{kind:?}");
            for i in 0..guns {
                let tip = |n| models.board_muzzle(index, id, live, n).unwrap();
                let sprite = |n| art::lc_muzzle(u, [0.; 2], 32., fixed, n).unwrap();
                for j in 0..i {
                    assert_ne!(tip(i), tip(j), "{kind:?}");
                    assert_ne!(sprite(i), sprite(j), "{kind:?}");
                }
                assert_eq!(tip(i), tip(i + guns));
                assert_eq!(sprite(i), sprite(i + guns));
            }
            checked.insert(guns);
        }
    }
    assert!(checked.into_iter().eq([0, 1, 3, 4]));
}

fn check_lc_foundations(
    mission: &Mission,
    world: &moon2510::world::World,
    opening: &Models,
    models: &Models,
) {
    use crate::display::{art, scene};

    let owner = Player(2);
    let mut headings = Headings::default();
    headings.observe_placed(world, owner, Layer::Surface, Some(models));
    let mut checked = std::collections::BTreeSet::new();
    for u in world.units().filter(|u| u.lc_kind().is_some()) {
        let at = u.pos();
        let placed = mission
            .placements()
            .iter()
            .find(|p| {
                p.entry
                    .get(..3)
                    .is_some_and(|s| s.eq_ignore_ascii_case("LCB"))
                    && (p.at.x, p.at.y) == (at.x, at.y)
            })
            .unwrap();
        let hull = placed_angle(placed.facing);
        let key = placed.entry.to_ascii_uppercase();
        let guns = match key.as_str() {
            "LCBNE" => 1,
            "LCBGA" | "LCBDE" => 2,
            _ => 0,
        };
        assert_eq!(u.lc_guns(), guns);
        let cells = match key.as_str() {
            "LCBSB" | "LCBNE" => 1,
            "LCBAB" => 6,
            _ => 2,
        };
        assert_eq!(u.tiles().count(), cells);
        let (center, _) = scene::symbol(u);
        let x: u32 = u.tiles().map(|p| u32::from(p.x)).sum();
        let y: u32 = u.tiles().map(|p| u32::from(p.y)).sum();
        assert_eq!(center, [x, y].map(|v| v as f32 / cells as f32 + 0.5));
        let id = u.id();
        let index = models.visible_index(u, world, owner).unwrap();
        let mesh = &models.meshes[index];
        assert_eq!(mesh.muzzles.len(), usize::from(guns), "{key}");
        assert_eq!(headings.get(id).hull, hull);
        // Supply a misleading live hull angle. Only the weapon may turn.
        let live = Facing {
            hull: hull + 1.,
            turret: hull + 2.,
        };
        let fixed = Facing {
            hull,
            turret: if guns > 0 { live.turret } else { hull },
        };
        let instance = models.board_instance(index, id, [0.; 4], live);
        assert_eq!(instance.angles, mesh.instance([0.; 4], fixed).angles);
        assert_eq!(instance, opening.board_instance(index, id, [0.; 4], live));
        let muzzle = |n| models.board_muzzle(index, id, live, n);
        assert_eq!(muzzle(0).is_some(), guns > 0);
        if guns == 2 {
            assert_ne!(muzzle(0).unwrap(), muzzle(1).unwrap());
            let sprite = |n| art::lc_muzzle(u, center, 32., fixed, n).unwrap();
            assert_ne!(sprite(0), sprite(1));
        }
        checked.insert(key);
    }
    assert!(checked.into_iter().eq([
        "LCBAB", "LCBBA", "LCBDE", "LCBGA", "LCBNE", "LCBPP", "LCBSB"
    ]));
}

#[test]
#[ignore = "set MOON_WD to the installed WDFiles directory"]
fn installed_marevaporum_unpowered_lc_tower_only_warns_its_owner() -> Result<()> {
    use crate::display::{Canvas, art};
    let wd = std::env::var("MOON_WD")?;
    let data = Archive::open(std::path::Path::new(&wd))?;
    let (mission, land) = data.mission("marevaporum")?;
    let map = Deployment::read(land, &mission, &data.parameters()?, 12)?;
    let players = u8::try_from(map.slots().len())?;
    let game = map.start(players)?;
    let w = game.world();
    let solar = w.units().find(|u| u.lc_guns() > 0).unwrap();
    let grid = w.units().find(|u| u.grid_kind().is_some()).unwrap();
    for tower in [solar, grid] {
        assert!(!w.fog_enabled() && !w.powered(tower.id()));
        let outsider = w.players().find(|&owner| owner != tower.player()).unwrap();
        for modeled in [true, false] {
            let draw = |viewer, grid_power| {
                let mut c = Canvas::new(1200, 740);
                art::unit(
                    &mut c,
                    w,
                    tower,
                    viewer,
                    ([600., 370.], 48.),
                    art::UnitStyle {
                        modeled,
                        grid_power,
                        ..Default::default()
                    },
                );
                c.vertices.len()
            };
            assert!(draw(tower.player(), None) > draw(outsider, None));
            if tower.grid_kind().is_some() {
                assert_eq!(
                    draw(tower.player(), Some(false)),
                    draw(tower.player(), None)
                );
                assert!(draw(tower.player(), Some(true)) < draw(tower.player(), None));
                assert_eq!(draw(outsider, Some(false)), draw(outsider, Some(true)));
            }
        }
    }
    Ok(())
}
