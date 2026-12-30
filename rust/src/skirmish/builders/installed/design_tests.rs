//! Shared and per-slot opening designs survive refunds, launch and replay.
use super::{Parameters, Player, Session, installed_builders, invalid, io};
use crate::archive::Archive;
use crate::land::Land;
use crate::parameters::GroundDesign;
use crate::replay::{self, Recorder};
use crate::research::{Mode, Queue};
use crate::session::TICKS_PER_TURN;
use crate::skirmish;
use crate::turns::{MachineId, OrderSource, Turn};
use crate::world::{Building, Command};
use std::path::Path;

const PLAYERS: [Player; 2] = [Player(0), Player(1)];

fn opening(data: &Archive, params: &Parameters) -> io::Result<Session> {
    for name in data.missions().filter(|name| !name.starts_with('!')) {
        let (mission, land) = data.mission(name)?;
        match installed_builders(land, &mission, params, 2, 12) {
            Ok(game) => return Ok(game),
            Err(e) if e.kind() == io::ErrorKind::Unsupported => continue,
            Err(e) => return Err(e),
        }
    }
    Err(invalid("no installed two-player builder map"))
}

fn advance(
    game: &mut Session,
    tape: &mut Recorder<Vec<u8>>,
    commands: Option<[Command; 2]>,
) -> io::Result<()> {
    let mut orders = Vec::new();
    if let Some(commands) = commands {
        for (i, command) in commands.into_iter().enumerate() {
            let mut source =
                OrderSource::new(MachineId(i as u8), game.next_sequences()[i]).unwrap();
            orders.push(source.issue(command).unwrap());
        }
    }
    let turn = Turn {
        number: game.next_turn(),
        orders,
    };
    let ticks = game.advance(turn.clone())?;
    tape.record(&turn, &ticks)
}

fn production(
    mut game: Session,
    params: &Parameters,
    designs: [GroundDesign<'_>; 2],
) -> io::Result<()> {
    let land = game.world().land().clone();
    let mut tape = Recorder::start(Vec::new(), &game)?;
    // Build without ore traffic so credits change only on orders and refunds.
    for building in [Building::PowerPlant, Building::Factory] {
        let w = game.world();
        let ticks = usize::from(w.construction_ticks(building).unwrap());
        let orders = PLAYERS.map(|p| {
            let builder = w
                .units()
                .find(|u| u.player() == p && u.is_builder())
                .unwrap();
            let at = skirmish::layout::placement(w, builder, building).unwrap();
            Command::Construct {
                unit: builder.id(),
                at,
                building,
            }
        });
        advance(&mut game, &mut tape, Some(orders))?;
        for _ in 1..ticks.div_ceil(TICKS_PER_TURN) {
            advance(&mut game, &mut tape, None)?;
        }
    }
    let w = game.world();
    let factories = PLAYERS.map(|p| {
        let design = designs[usize::from(p.0)];
        let id = w
            .units()
            .find(|u| u.player() == p && u.is_factory())
            .unwrap()
            .id();
        assert!(w.powered(id));
        assert_eq!(w.vehicle_cost(id), design.price());
        assert_eq!(w.vehicle_ticks(id), design.ticks());
        id
    });
    let balances = PLAYERS.map(|p| w.credits(p));
    let buy = factories.map(|unit| Command::Produce { unit });
    advance(&mut game, &mut tape, Some(buy))?;
    let prepaid = game.save();
    game = Session::restore(land.clone(), &prepaid)?;
    assert_eq!(game.save(), prepaid);
    for (i, id) in factories.into_iter().enumerate() {
        let design = designs[i];
        assert_eq!(
            game.world().credits(PLAYERS[i]),
            balances[i] - design.price()
        );
        assert_eq!(
            game.world().unit(id).unwrap().production(),
            Some((1, design.ticks() - TICKS_PER_TURN as u16))
        );
    }
    let cancel = factories.map(|unit| Command::CancelProduction { unit });
    advance(&mut game, &mut tape, Some(cancel))?;
    assert_eq!(PLAYERS.map(|p| game.world().credits(p)), balances);
    for id in factories {
        assert_eq!(game.world().unit(id).unwrap().production(), Some((0, 0)));
    }

    advance(&mut game, &mut tape, Some(buy))?;
    let turns = designs.map(|d| usize::from(d.ticks()).div_ceil(TICKS_PER_TURN));
    for step in 1..=turns[0].max(turns[1]) {
        if step > 1 {
            advance(&mut game, &mut tape, None)?;
        }
        if turns.contains(&step) {
            for (i, id) in factories.into_iter().enumerate() {
                let left = usize::from(designs[i].ticks()).saturating_sub(step * TICKS_PER_TURN);
                assert_eq!(
                    game.world().unit(id).unwrap().production(),
                    Some((u8::from(left > 0), left as u16))
                );
            }
            game = Session::restore(land.clone(), &game.save())?;
        }
    }
    let replayed = replay::play(land.clone(), tape.finish()?.as_slice(), |_| {})?;
    assert_eq!(replayed.save(), game.save());
    let loaded = Session::restore(land, &game.save())?;
    assert_eq!(loaded.save(), game.save());
    let w = loaded.world();
    assert!(w.matches_factory_design(&designs[1]));
    assert!(w.matches_factory_economy(params)?);
    for (i, player) in PLAYERS.into_iter().enumerate() {
        let design = designs[i];
        assert_eq!(w.credits(player), balances[i] - design.price());
        assert_eq!(w.unit(factories[i]).unwrap().production(), Some((0, 0)));
        let mut vehicles = w
            .units()
            .filter(|u| u.player() == player && !u.is_builder() && u.building().is_none());
        let unit = vehicles.next().unwrap();
        assert!(vehicles.next().is_none());
        assert_eq!(unit.hp(), design.max_hp());
        assert_eq!(unit.armor(), design.armor());
        assert_eq!(unit.weapon_damage(), Some(design.damage()));
        assert_eq!(unit.fire_delay(), design.delay());
        assert_eq!(unit.range(), design.range());
    }
    Ok(())
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_builder_design_shared_and_per_slot_production() -> io::Result<()> {
    let dir = std::env::var_os("MOON_WD").expect("set MOON_WD");
    let data = Archive::open(Path::new(&dir))?;
    let params = data.parameters()?;
    let game = opening(&data, &params)?;
    let queue = Queue::new(2, Mode::Skirmish).unwrap();
    let designs = params.ground_designs(&queue)?.collect::<Vec<_>>();
    assert!(game.world().matches_default_factory_design(&params)?);
    for design in &designs {
        let selected = game.fork().with_builder_design(&params, design.ids)?;
        if params.is_builder_default(design)? {
            assert_eq!(selected.save(), game.save());
            continue;
        }
        assert_eq!(selected.world().factory_design(), Some(design.ids));
        assert!(selected.world().matches_factory_design(design));
        assert_eq!(
            selected.world().factory_terms(),
            Some((design.price(), design.ticks()))
        );
        assert!(selected.with_builder_design(&params, design.ids).is_err());
    }
    let default = params.ed_recipe()?.vehicle;
    let custom = designs
        .iter()
        .copied()
        .filter(|d| d.product != default)
        .max_by_key(|d| (d.price() != default.price, d.ticks() != default.ticks))
        .expect("alternative ED opening product");
    for other in [
        skirmish::builders(2, 12)?,
        skirmish::start(Land::arena(), None, 12)?,
    ] {
        assert!(other.with_builder_design(&params, custom.ids).is_err());
    }
    let ucs = Queue::new(1, Mode::Skirmish).unwrap();
    let foreign = params.ground_designs(&ucs)?.next().unwrap();
    let mut trained = queue.clone();
    let items = params.research_items();
    for item in items {
        if trained.is_enabled(items, item.id) {
            trained.grant(items, item.id).unwrap();
        }
    }
    let locked = params
        .ground_designs(&trained)?
        .find(|d| designs.iter().all(|opening| opening.ids != d.ids))
        .expect("ED design gated by research");
    for ids in [foreign.ids, locked.ids, [custom.ids[1], custom.ids[0]]] {
        assert!(game.fork().with_builder_design(&params, ids).is_err());
    }
    let mut late = game.fork();
    late.advance(Turn {
        number: late.next_turn(),
        orders: vec![],
    })?;
    assert!(late.with_builder_design(&params, custom.ids).is_err());
    let original = designs
        .iter()
        .find(|d| params.is_builder_default(d).unwrap())
        .unwrap();
    production(
        game.fork()
            .with_builder_design_slots(&params, custom.ids, 2)?,
        &params,
        [*original, custom],
    )?;
    production(
        game.with_builder_design(&params, custom.ids)?,
        &params,
        [custom, custom],
    )
}
