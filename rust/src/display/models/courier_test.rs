use super::*;
use moon2510::{
    session::TICKS_PER_TURN,
    turns::{Host, MachineId, OrderNo, OrderSource},
    world::Command,
};

#[test]
#[ignore = "set MOON_WD to the installed WDFiles directory"]
fn installed_aegeansea_couriers_keep_faction_and_owner_after_restore() -> Result<()> {
    let dir = std::env::var("MOON_WD")?;
    let data = Archive::open(std::path::Path::new(&dir))?;
    let (mission, land) = data.mission("aegeansea")?;
    let params = data.parameters()?;
    let opening = Deployment::read(land.clone(), &mission, &params, 12)?
        .start(4)?
        .with_teams(&[0, 1, 0, 1])?
        .with_fog()?;
    let art = Artwork::default();
    let initial = Models::with_art(&data, &opening, &mission, &art)?;
    let mut indices = std::collections::BTreeSet::new();
    // Update21 couriers cost 800 against 600 starting credits. Each
    // player receives a gift from the opposite slot in one of two games.
    for slots in [[0, 1], [2, 3]] {
        let mut game = Session::restore(land.clone(), &opening.save())?;
        let mut host = Host::new(4)?;
        for slot in slots {
            let mut giver = OrderSource::new(MachineId(slot ^ 2), OrderNo(0))?;
            host.submit(giver.issue(Command::Give {
                to: Player(slot),
                amount: 200,
            })?)?;
        }
        game.advance(host.seal()?)?;
        let w = game.world();
        let mut ticks = 0;
        for slot in slots {
            let owner = Player(slot);
            let unit = w
                .units()
                .find(|u| {
                    u.player() == owner
                        && u.is_factory()
                        && w.is_airfield(u.id()) == (slot != 2)
                        && w.powered(u.id())
                })
                .expect("powered airfield or LC bay")
                .id();
            let mut source = OrderSource::new(MachineId(slot), OrderNo(0))?;
            host.submit(source.issue(Command::ProduceCourier { unit })?)?;
            ticks = ticks.max(w.courier_terms(unit).unwrap().1);
        }
        for _ in (0..ticks).step_by(TICKS_PER_TURN) {
            game.advance(host.seal()?)?;
        }
        let saved = game.save();
        let restored = Session::restore(land.clone(), &saved)?;
        let w = restored.world();
        let mut after = Models::with_art(&data, &restored, &mission, &art)?;
        // An artwork lookup with no surviving producer in the roster must
        // still know the faction. Two separate UCS owners share a design.
        let products = builders::placed_products(&params, w, &Roster::new());
        for slot in slots {
            let owner = Player(slot);
            let courier = w
                .units()
                .find(|u| u.player() == owner && w.placed_courier(u.id()))
                .expect("launched courier");
            assert!(courier.is_aircraft());
            let key = Product::PlacedCourier(owner);
            let name = ["UCSUAS1", "EDUAS1", "LCUAS1", "UCSUAS1"][usize::from(slot)];
            let appearance = design(name, None);
            assert!(products.contains(&(key, appearance.clone())));
            let expected = Model::load(&data, &params, &appearance, owner, None)?;
            let index = initial.resolve(courier, w).expect("preloaded courier");
            assert!(indices.insert(index));
            assert_eq!(after.visible_index(courier, w, owner), Some(index));
            let actual = &after.meshes[index];
            assert_eq!(actual.vertices, expected.vertices);
            assert_eq!(actual.batches.len(), expected.batches.len());
            for ((_, surface), (_, original)) in actual.batches.iter().zip(&expected.batches) {
                assert!(surface.pixels == original.pixels);
            }
            // Missing optional art must never substitute a tank, or the
            // ED campaign's courier for another owner's aircraft.
            after.products.retain(|&(p, _)| p != key);
            assert_eq!(after.resolve(courier, w), None);
        }
        assert_eq!(restored.save(), saved);
    }
    assert_eq!(indices.len(), 4);
    Ok(())
}
