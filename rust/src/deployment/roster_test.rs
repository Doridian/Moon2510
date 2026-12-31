use super::*;
use crate::mission::tests::fixture_with_body;
use crate::parameters::tests::armed_fixture;
use crate::turns::{Host, MachineId, OrderNo, OrderSource};
use crate::world::{BUILD_TICKS, Command};

fn opening(seed: u64) -> io::Result<Deployment> {
    let params = Parameters::parse(&armed_fixture(false, 18, b"round"))?;
    let mission = Mission::parse(
        &fixture_with_body(
            false,
            &[],
            &[
                b"4,5,0,0,2,100,0,0,-1 hull # gun",
                b"9,6,0,0,15,100,0,0,-1 hull # gun",
                b"2,5,0,0,2,100,0,0,-1 base",
                b"11,5,0,0,15,1,0,0,-1 base",
            ],
        ),
        None,
    )?;
    Deployment::read(Land::flat(32, 64).unwrap(), &mission, &params, seed)
}

#[test]
fn restored_roster_keeps_original_ids_after_movement_damage_loss_and_production()
-> Result<(), Box<dyn std::error::Error>> {
    let mut game = opening(42)?.start(2)?;
    let expected = opening(42)?.roster(2)?;
    let unit = expected[0].0;
    let enemy = expected[1].0;
    let factory = expected[2].0;
    let target = expected[3].0;
    let from = game.world().unit(unit).unwrap().pos();
    let mut host = Host::new(2)?;
    let mut owner = OrderSource::new(MachineId(0), OrderNo(0))?;
    let mut opponent = OrderSource::new(MachineId(1), OrderNo(0))?;
    host.submit(owner.issue(Command::Attack { unit, target })?)?;
    host.submit(owner.issue(Command::Produce { unit: factory })?)?;
    host.submit(opponent.issue(Command::Attack {
        unit: enemy,
        target: unit,
    })?)?;
    while game.world().tick() < u64::from(BUILD_TICKS) {
        game.advance(host.seal()?)?;
    }
    let w = game.world();
    let survivor = w.unit(unit).unwrap();
    assert_ne!(survivor.pos(), from);
    assert!(survivor.hp() < survivor.max_hp());
    assert!(w.unit(target).is_none());
    assert!(w.unit(UnitId::new(5).unwrap()).is_some());
    let restored = Session::restore(w.land().clone(), &game.save())?;
    assert_eq!(opening(0)?.matching_roster(&restored)?, expected);
    Ok(())
}

#[test]
fn changed_terrain_and_immutable_placement_fields_reject_local_art() -> io::Result<()> {
    let game = opening(42)?.start(2)?.with_fog()?;
    assert_eq!(opening(0)?.matching_roster(&game)?, opening(42)?.roster(2)?);
    let changes: [fn(&mut Deployment); 8] = [
        |d| d.spawns[0].owner = 15,
        |d| d.spawns[0].combat.armor += 1,
        |d| d.spawns[0].air = AirWeapon::Shared,
        |d| d.spawns[2].self_repair = 1,
        |d| d.spawns[2].at.x += 1,
        |d| d.spawns[2].kind = SpawnKind::Vehicle,
        |d| d.spawns.truncate(3),
        |d| d.world = World::new(Land::flat(32, 64).unwrap().with_deposit(6, 8, 1), 0),
    ];
    for (index, change) in changes.into_iter().enumerate() {
        let mut altered = opening(42)?;
        change(&mut altered);
        let game = altered.start(2)?;
        assert!(
            opening(0)?.matching_roster(&game).is_err(),
            "change {index}"
        );
    }
    Ok(())
}

#[test]
fn later_profiled_vehicles_cannot_be_stock_factory_products()
-> Result<(), Box<dyn std::error::Error>> {
    let local = opening(0)?;
    let combat = local.spawns[0].combat;
    let mut world = local.into_world(2)?;
    world.spawn_profile(Player(0), Pos { x: 7, y: 7 }, combat, 100)?;
    let game = Session::new(world, 2)?;
    assert!(opening(0)?.matching_roster(&game).is_err());
    Ok(())
}
