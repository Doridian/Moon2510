use super::*;
use crate::research::{Mode, Queue};
use crate::turns::{Host, MachineId, OrderSource};
use crate::world::{Building, Command, Unit};

fn factory(w: &World, p: Player) -> &Unit {
    w.units()
        .find(|u| u.player() == p && u.is_factory())
        .unwrap()
}

fn submit(host: &mut Host<Command>, game: &Session, slot: u8, command: Command) {
    let mut source =
        OrderSource::new(MachineId(slot), game.next_sequences()[usize::from(slot)]).unwrap();
    assert!(host.submit(source.issue(command).unwrap()).unwrap());
}

fn opening(land: &Land, params: &Parameters) -> io::Result<Session> {
    // Keep the two sparse mission starts. The other fourteen positions
    // must come from the same connected set of clearings near ore.
    let mut bytes = crate::mission::tests::fixture(true);
    bytes[21..25].copy_from_slice(&800u32.to_le_bytes());
    bytes[25..27].copy_from_slice(&land.width().to_le_bytes());
    let mission = Mission::parse(&bytes, None)?;
    let mut teams = std::array::from_fn::<_, 16, _>(|i| i as u8);
    teams[0] = 15;
    installed_builders(land.clone(), &mission, params, 16, 12)?
        .with_teams(&teams)?
        .with_fog()
}

fn construct(w: &World, p: Player) -> Command {
    let builder = w
        .units()
        .find(|u| u.player() == p && u.is_builder())
        .unwrap();
    let Pos { x, y } = builder.pos();
    let (building, at) = if w.tick() == 0 {
        (Building::PowerPlant, Pos { x, y: y - 1 })
    } else {
        (Building::Factory, Pos { x: x + 1, y })
    };
    Command::Construct {
        unit: builder.id(),
        building,
        at,
    }
}

#[test]
fn tower_interchange_widebuilders() -> io::Result<()> {
    let land = crate::interchange::wide_land();
    let params = Parameters::parse(&crate::parameters::tests::ed_fixture())?;
    let game = opening(&land, &params)?;
    let end = crate::interchange::mission_with_orders(game, "widebuilders", 1100, |game| {
        let w = game.world();
        let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
        if w.tick() == 1100 {
            // The last five ticks of work were suspended only for slot 14.
            assert!(w.fog_enabled() && w.production_paused(Player(14)));
            assert_eq!(factory(w, Player(14)).production(), Some((1, 26)));
            assert_eq!(factory(w, Player(15)).production(), Some((1, 21)));
            assert_eq!(w.team(Player(15)), Some(15));
            assert!(w.visible(Player(0), factory(w, Player(15)).pos()));
            assert!(w.units().any(|u| !w.visible(Player(0), u.pos())));
        }
        // Submit in reverse order to exercise canonical machine ordering.
        for slot in (0..16).rev() {
            let p = Player(slot);
            let command = match (w.tick(), slot) {
                (0 | 400, _) => construct(w, p),
                (800, _) => Command::Produce {
                    unit: factory(w, p).id(),
                },
                (805, 15) => Command::Give {
                    to: Player(0),
                    amount: 321,
                },
                (1095, 14) => Command::PauseProduction { paused: true },
                (1100, 14) => Command::PauseProduction { paused: false },
                (1100, 13) => Command::CancelProduction {
                    unit: factory(w, p).id(),
                },
                _ => continue,
            };
            submit(&mut host, game, slot, command);
        }
        host.seal().unwrap()
    });
    let copy = Session::restore(land, &end.save())?;
    assert_eq!(copy.save(), end.save());
    let w = copy.world();
    assert_eq!(w.credits(Player(0)), 19_750 + 321);
    assert_eq!(w.credits(Player(15)), 19_750 - 321);
    assert_eq!(w.credits(Player(13)), 19_750 + 73);
    assert!(!w.production_paused(Player(14)));
    assert_eq!(factory(w, Player(14)).production(), Some((1, 1)));
    for slot in 0..16 {
        let p = Player(slot);
        let launched = w
            .units()
            .filter(|u| u.player() == p && u.weapon_damage().is_some())
            .count();
        assert_eq!(
            launched,
            usize::from(!matches!(slot, 13 | 14)),
            "slot {slot}"
        );
    }
    wide_products()
}

fn wide_products() -> io::Result<()> {
    let land = crate::interchange::wide_land();
    let params = crate::world::builder_params(false);
    let queue = Queue::new(2, Mode::Skirmish).unwrap();
    let default = params.ground_design(&queue, "hull", "wrong_mask")?;
    let alternate = params.ground_design(&queue, "hull", "gun")?;
    let design = |alt| if alt { alternate } else { default };
    // Slots 7 and 15 occupy the same bit in different bytes. Switch both
    // after the first launches, leaving the original lobby mask intact.
    let slots = 0x8001;
    let game = opening(&land, &params)?.with_builder_design_slots(&params, alternate.ids, slots)?;
    let end = crate::interchange::mission_with_orders(game, "wideproducts", 1430, |game| {
        let w = game.world();
        assert_eq!(w.factory_slots(), slots);
        assert_eq!(w.factory_choice(Player(0)), Some(true));
        assert_eq!(w.factory_choice(Player(8)), Some(false));
        let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
        for slot in [7, 15] {
            let p = Player(slot);
            let selected = (slot == 15) ^ (w.tick() > 1125);
            assert_eq!(w.factory_choice(p), Some(selected));
            assert_eq!(w.factory_design_for(p), selected.then_some(alternate.ids));
            let command = match w.tick() {
                0 | 400 => construct(w, p),
                800 | 1130 => Command::Produce {
                    unit: factory(w, p).id(),
                },
                1125 => Command::FactoryDesign {
                    unit: factory(w, p).id(),
                    alternate: !selected,
                },
                1430 => {
                    let ticks = design(selected).ticks();
                    assert_eq!(factory(w, p).production(), Some((1, ticks - 300)));
                    continue;
                }
                _ => continue,
            };
            submit(&mut host, game, slot, command);
        }
        host.seal().unwrap()
    });
    let restored = Session::restore(land, &end.save())?;
    assert_eq!(restored.save(), end.save());
    let w = restored.world();
    assert_eq!(w.factory_slots(), slots);
    assert!(w.matches_factory_economy(&params)?);
    for p in [Player(7), Player(15)] {
        let first = p == Player(15);
        assert_eq!(w.factory_choice(p), Some(!first));
        assert_eq!(
            w.credits(p),
            20_000 - 83 - 94 - alternate.price() - default.price()
        );
        let actual: Vec<_> = w
            .units()
            .filter(|u| u.player() == p)
            .filter_map(|u| u.weapon_damage().map(|d| (w.alternate_vehicle(u.id()), d)))
            .collect();
        let expected = [first, !first].map(|alt| (alt, design(alt).damage()));
        assert_eq!(actual, expected);
    }
    Ok(())
}
