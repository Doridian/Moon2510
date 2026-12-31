//! Prepare the live Docker test via ordinary turns and provide an independent
//! first-leg checkpoint with slot 0's new design already paid for.
use moon2510::archive::Archive;
use moon2510::research::{Mode, Queue};
use moon2510::session::{Session, TICKS_PER_TURN};
use moon2510::skirmish;
use moon2510::turns::{Host, MachineId, OrderSource};
use moon2510::world::{Building, Command, Player, Pos, World};
use std::{env, fs, path::PathBuf};

const OWNER: Player = Player(0);

fn advance(game: &mut Session, mut orders: impl FnMut(&World, Player) -> Vec<Command>) {
    let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
    for (slot, &seq) in game.next_sequences().iter().enumerate() {
        let mut source = OrderSource::new(MachineId(slot as u8), seq).unwrap();
        for command in orders(game.world(), Player(slot as u8)) {
            assert!(host.submit(source.issue(command).unwrap()).unwrap());
        }
    }
    game.advance(host.seal().unwrap()).unwrap();
}

fn issue(game: &mut Session, order: Command) {
    advance(game, |_, p| if p == OWNER { vec![order] } else { vec![] });
}

#[test]
#[ignore = "tests/live_docker.py --factory WDFILES"]
fn split_factory_checkpoints() -> Result<(), Box<dyn std::error::Error>> {
    let dir = PathBuf::from(env::var_os("MOON_TEST_OUTPUT").unwrap());
    let data = Archive::open(&dir)?;
    let (mission, land) = data.mission("marenectaris")?;
    let params = data.parameters()?;
    let game = skirmish::installed_builders(land.clone(), &mission, &params, 4, 12)?;
    let queue = Queue::new(2, Mode::Skirmish)?;
    let design = params.ground_design(&queue, "EDUOH1", "EDWCH1")?;
    let mut game = game
        .with_builder_design_slots(&params, design.ids, 0b0001)?
        .with_teams(&[0, 1, 0, 1])?
        .with_fog()?;
    let unit = game
        .world()
        .units()
        .find(|u| u.player() == OWNER && u.is_builder())
        .unwrap()
        .id();
    let builder = unit;
    for building in [Building::PowerPlant, Building::Factory] {
        let world = game.world();
        let at = (0..land.height())
            .flat_map(|y| (0..land.width()).map(move |x| Pos { x, y }))
            .find(|&at| world.can_place(unit, building, at))
            .unwrap();
        let ticks = usize::from(world.construction_ticks(building).unwrap());
        issue(&mut game, Command::Construct { unit, building, at });
        for _ in 1..ticks.div_ceil(TICKS_PER_TURN) {
            advance(&mut game, |_, _| vec![]);
        }
    }
    let unit = game
        .world()
        .units()
        .find(|u| u.player() == OWNER && u.is_factory())
        .unwrap()
        .id();
    let buy = Command::Produce { unit };
    let select = |alternate| Command::FactoryDesign { unit, alternate };
    // Leave one of each hull on the map, with the current design different
    // from the opening assignment before the live host takes over.
    for alternate in [true, false] {
        if !alternate {
            issue(&mut game, select(false));
        }
        let ticks = usize::from(game.world().vehicle_ticks(unit));
        issue(&mut game, buy);
        for _ in 1..ticks.div_ceil(TICKS_PER_TURN) {
            advance(&mut game, |_, _| vec![]);
        }
    }
    let start = game.save();
    let mut game = Session::restore(land.clone(), &start)?;
    let w = game.world();
    let tanks: Vec<_> = w
        .units()
        .filter(|u| u.player() == OWNER && !u.is_builder() && u.building().is_none())
        .map(|u| w.alternate_vehicle(u.id()))
        .collect();
    assert_eq!(tanks, [true, false]);
    assert_eq!(w.factory_choice(OWNER), Some(false));
    let balance = w.credits(OWNER);
    fs::write(dir.join("factory-start.save"), start)?;
    fs::write(dir.join("factory-start.tick"), w.tick().to_string())?;
    let id = unit.get();
    let building = Building::Tower;
    let at = (0..land.height())
        .flat_map(|y| (0..land.width()).map(move |x| Pos { x, y }))
        .find(|&at| w.can_place(builder, building, at))
        .ok_or("no space for a tower")?;
    let site = Command::Construct {
        unit: builder,
        building,
        at,
    };
    let tower_price = w.construction_cost(building).unwrap();
    let tower_ticks = w.construction_ticks(building).unwrap();
    fs::write(
        dir.join("factory.order"),
        format!(
            "design {id} alternate, build {id}, tower {} {} {}",
            builder.get(),
            at.x,
            at.y
        ),
    )?;

    // The native terminal sends these orders as text. A rejected switch
    // or wrong design must fail even when both products cost the same.
    let turns = env::var("MOON_FACTORY_TURNS")?.parse::<usize>()?;
    for turn in 0..turns {
        advance(&mut game, |w, p| {
            if p != OWNER {
                skirmish::bot(w, p)
            } else if turn == 0 {
                vec![select(true), buy, site]
            } else {
                vec![]
            }
        });
    }
    let w = game.world();
    assert_eq!(w.factory_choice(OWNER), Some(true));
    assert_eq!(w.credits(OWNER), balance - design.price() - tower_price);
    let remaining = design.ticks() - u16::try_from(turns * TICKS_PER_TURN)?;
    assert_eq!(w.unit(unit).unwrap().production(), Some((1, remaining)));
    let left = tower_ticks - u16::try_from(turns * TICKS_PER_TURN)?;
    assert_eq!(
        w.unit(builder).unwrap().construction(),
        Some((building, at, left))
    );
    let paid = game.save();
    assert_eq!(Session::restore(land.clone(), &paid)?.save(), paid);
    fs::write(dir.join("factory-paid.save"), paid)?;
    let total = env::var("MOON_FACTORY_TOTAL")?.parse::<usize>()?;
    for _ in turns..total {
        advance(&mut game, |w, p| {
            if p == OWNER {
                vec![]
            } else {
                skirmish::bot(w, p)
            }
        });
    }
    let w = game.world();
    let tower = w.unit_at(at).unwrap();
    assert_eq!(tower.building(), Some(building));
    assert!(w.powered(tower.id()));
    assert_eq!(tower.player(), OWNER);
    assert_eq!(tower.anti_air_reload(), Some(tower.reload_ticks()));
    let complete = game.save();
    assert_eq!(Session::restore(land, &complete)?.save(), complete);
    fs::write(dir.join("factory-complete.save"), complete)?;
    Ok(())
}
