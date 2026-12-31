use super::*;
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
    models.meshes.push(Model {
        vertices: Vec::new(),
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
    Ok(())
}
