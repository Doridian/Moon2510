use super::*;
use crate::turns::{Host, MachineId, OrderSource};
use crate::world::{Building, Command, Unit};

fn factory(w: &World, p: Player) -> &Unit {
    w.units()
        .find(|u| u.player() == p && u.is_factory())
        .unwrap()
}

#[test]
fn tower_interchange_widebuilders() -> io::Result<()> {
    let land = crate::interchange::wide_land();
    // Keep the two sparse mission starts. The other fourteen positions
    // must come from the same connected set of clearings near ore.
    let mut bytes = crate::mission::tests::fixture(true);
    bytes[21..25].copy_from_slice(&800u32.to_le_bytes());
    bytes[25..27].copy_from_slice(&land.width().to_le_bytes());
    let mission = Mission::parse(&bytes, None)?;
    let params = Parameters::parse(&crate::parameters::tests::ed_fixture())?;
    let mut teams = std::array::from_fn::<_, 16, _>(|i| i as u8);
    teams[0] = 15;
    let game = installed_builders(land.clone(), &mission, &params, 16, 12)?
        .with_teams(&teams)?
        .with_fog()?;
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
                (0 | 400, _) => {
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
            let mut source =
                OrderSource::new(MachineId(slot), game.next_sequences()[usize::from(slot)])
                    .unwrap();
            assert!(host.submit(source.issue(command).unwrap()).unwrap());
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
    Ok(())
}
