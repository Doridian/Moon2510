//! Use mission starts as preferences. Keep the terrain unchanged and replace
//! the mission's placements and scripts with the same setup for every player.

use super::{Land, Player, Pos, Session, World, invalid, io};
use crate::mission::Mission;
use crate::parameters::Parameters;
use crate::skirmish::{distance, perimeter};
use std::collections::BTreeMap;

pub fn installed_builders(
    land: Land,
    mission: &Mission,
    params: &Parameters,
    players: u8,
    seed: u64,
) -> io::Result<Session> {
    if !(2..=16).contains(&players) {
        return Err(invalid("installed builder skirmishes need 2 to 16 players"));
    }
    mission.validate_land(&land)?;
    let recipe = params.ed_recipe()?;
    let preferred: Vec<_> = (0..players)
        .map(|slot| {
            mission.starts().get(usize::from(slot)).map_or_else(
                || perimeter(&land, slot, players),
                |start| Pos {
                    x: start.x,
                    y: start.y,
                },
            )
        })
        .collect();
    let mut world = World::new(land, seed);
    let radius = if recipe
        .buildings
        .iter()
        .all(|plan| plan.footprint == crate::mesh::Footprint::SINGLE)
    {
        2
    } else {
        4
    };
    let starts = choose(&world, &preferred, radius).ok_or_else(|| {
        io::Error::new(
            io::ErrorKind::Unsupported,
            "mission lacks enough separated, connected dry building sites near ore",
        )
    })?;
    for (slot, at) in starts.into_iter().enumerate() {
        world
            .spawn(Player(slot as u8), at)
            .map_err(|e| invalid(e.to_string()))?;
    }
    world
        .set_installed_builders(recipe)
        .map_err(|e| invalid(e.to_string()))?;
    world
        .set_tower(params.ed_tower()?)
        .map_err(|e| invalid(e.to_string()))?;
    Session::new(world, players)
}

// Leave room for multi-tile sites, exits and carrier lanes around
// the constructor. Constrained maps can still use a smaller clearing.
// The single-cell test recipe needs only two rings.
fn sites(world: &World, radius: u16) -> Vec<Vec<Pos>> {
    let land = world.land();
    let mut pads = BTreeMap::new();
    for y in 2..land.height() - 2 {
        for x in 2..land.width() - 2 {
            let square = |d| {
                (y.saturating_sub(d)..=y + d)
                    .flat_map(move |y| (x.saturating_sub(d)..=x + d).map(move |x| Pos { x, y }))
            };
            if square(3).any(|p| world.resources(p) > 0 && world.standable(p))
                && square(radius).all(|p| world.standable(p))
            {
                pads.insert(Pos { x, y }, ());
            }
        }
    }
    // No units have spawned. Seed the same cardinal flood used for group
    // movement with the eligible sites so a match never straddles islands.
    let mut regions = world.movement_regions(Player(0), &pads);
    for region in &mut regions {
        region.retain(|p| pads.contains_key(p));
    }
    regions
}

fn layout(
    region: &[Pos],
    preferred: &[Pos],
    first: usize,
    anchor: Pos,
    spacing: u16,
) -> Option<Vec<Pos>> {
    let mut selected = Vec::with_capacity(preferred.len());
    for i in 0..preferred.len() {
        let target = if i == 0 {
            anchor
        } else {
            preferred[(first + i) % preferred.len()]
        };
        let at = region
            .iter()
            .copied()
            .filter(|p| selected.iter().all(|&at| p.distance(at) >= spacing))
            .min_by_key(|&p| (distance(p, target), p.y, p.x))?;
        selected.push(at);
    }
    selected.rotate_right(first);
    Some(selected)
}

fn choose(world: &World, preferred: &[Pos], radius: u16) -> Option<Vec<Pos>> {
    (2..=radius)
        .rev()
        .find_map(|radius| choose_in(world, preferred, radius))
}

fn choose_in(world: &World, preferred: &[Pos], radius: u16) -> Option<Vec<Pos>> {
    let regions = sites(world, radius);
    let x = world.land().width() - 1;
    let y = world.land().height() - 1;
    let corners = [
        Pos { x: 0, y: 0 },
        Pos { x, y: 0 },
        Pos { x: 0, y },
        Pos { x, y },
    ];
    // Prefer disjoint maximum mine reaches (one step plus four). Seven
    // tiles still guarantees a separate starting vein for each centre.
    for spacing in [11, 7] {
        let mut best = None;
        for region in regions.iter().filter(|r| r.len() >= preferred.len()) {
            // Rotate first choice to preserve a valid start even if an
            // earlier slot would otherwise relocate into its footprint.
            for (first, &start) in preferred.iter().enumerate() {
                // If a central start blocks every alternative, also try
                // growing a layout from each corner of the map.
                for anchor in std::iter::once(start).chain(corners) {
                    let Some(selected) = layout(region, preferred, first, anchor, spacing) else {
                        continue;
                    };
                    let mut moved = 0;
                    let mut tiles = 0;
                    for (&at, &target) in selected.iter().zip(preferred) {
                        moved += usize::from(at != target);
                        tiles += distance(at, target);
                    }
                    let candidate = (moved, tiles, selected);
                    if best.as_ref().is_none_or(|old| candidate < *old) {
                        best = Some(candidate);
                    }
                }
            }
        }
        if let Some((_, _, selection)) = best {
            return Some(selection);
        }
    }
    None
}

#[cfg(test)]
mod design_tests;
#[cfg(test)]
mod wide;

#[cfg(test)]
mod tests {
    use super::*;
    use crate::world::Building;

    fn builder_map() -> (Mission, Land) {
        let mut bytes = crate::mission::tests::fixture(true);
        bytes[21..25].copy_from_slice(&200u32.to_le_bytes());
        let mission = Mission::parse(&bytes, None).unwrap();
        let land = Land::flat(32, 64)
            .unwrap()
            .with_deposit(3, 5, 50)
            .with_deposit(10, 61, 50)
            .with_deposit(26, 7, 50)
            .with_deposit(26, 57, 50);
        (mission, land)
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_setup_keeps_the_small_tower_on_restore() -> io::Result<()> {
        let wd = std::env::var_os("MOON_WD").unwrap();
        let data = crate::archive::Archive::open(std::path::Path::new(&wd))?;
        let params = data.parameters()?;
        let (mission, land) = builder_map();
        let game = installed_builders(land.clone(), &mission, &params, 2, 21)?;
        let saved = game.save();
        let restored = Session::restore(land, &saved)?;
        assert_eq!(saved, restored.save());
        for world in [game.world(), restored.world()] {
            assert_eq!(world.construction_cost(Building::Tower), Some(200));
            assert_eq!(world.construction_ticks(Building::Tower), Some(300));
            assert_eq!(world.construction_demand(Building::Tower), Some(0));
            assert!(world.matches_factory_economy(&params)?);
        }
        Ok(())
    }

    #[test]
    fn installed_setup_preserves_sparse_starts_and_fills_missing_slots() {
        let params = Parameters::parse(&crate::parameters::tests::ed_fixture()).unwrap();
        let (mission, land) = builder_map();
        let start = |players| installed_builders(land.clone(), &mission, &params, players, 21);
        for count in [1, 5] {
            assert!(start(count).is_err());
        }
        for count in 2..=4 {
            let game = start(count).unwrap();
            let w = game.world();
            assert_eq!(w.units().count(), usize::from(count));
            assert_eq!(w.construction_cost(Building::Base), Some(40));
            assert_eq!(w.construction_cost(Building::Tower), None);
            for (i, unit) in w.units().enumerate() {
                assert!(unit.is_builder());
                assert_eq!(unit.player(), Player(i as u8));
                assert_eq!(w.credits(unit.player()), 20_000);
                if let Some(p) = mission.starts().get(i) {
                    assert_eq!(unit.pos(), Pos { x: p.x, y: p.y });
                }
                let at = unit.pos();
                for x in at.x - 1..=at.x + 1 {
                    for y in at.y - 1..=at.y + 1 {
                        assert!(w.mine_deposit(Pos { x, y }).is_some());
                    }
                }
            }
            let save = game.save();
            assert_eq!(start(count).unwrap().save(), save);
            assert_eq!(Session::restore(land.clone(), &save).unwrap().save(), save);
        }
    }

    #[test]
    fn footprint_interchange() -> Result<(), Box<dyn std::error::Error>> {
        use crate::{
            archive::tests::builder_archive,
            session::TICKS_PER_TURN,
            turns::{Host, MachineId, OrderNo, OrderSource},
            world::Command,
        };
        let mut bytes = crate::mission::tests::fixture(true);
        bytes[21..25].copy_from_slice(&200u32.to_le_bytes());
        let mission = Mission::parse(&bytes, None)?;
        let land = crate::interchange::footprint_land();
        let plain = builder_archive(false).parameters()?;
        let extra = builder_archive(true).parameters()?;
        let start = |params| installed_builders(land.clone(), &mission, params, 2, 21);
        let mut host = start(&plain)?;
        let opening = host.fork();
        let mut guest = start(&extra)?;
        assert_eq!(host.save(), guest.save());
        let building = Building::PowerPlant;
        let world = host.world();
        let shape = world.construction_footprint(building).unwrap();
        assert_eq!(shape.raw(), 0x3000_008c);
        let builder = world.units().find(|u| u.player() == Player(0)).unwrap();
        let unit = builder.id();
        let at = (0..land.height())
            .flat_map(|y| (0..land.width()).map(move |x| Pos { x, y }))
            .find(|&at| world.can_place(unit, building, at))
            .unwrap();
        let ticks = world.construction_ticks(building).unwrap();
        let mut machine = OrderSource::new(MachineId(0), OrderNo(0))?;
        let mut turns = Host::new(2)?;
        turns.submit(machine.issue(Command::Construct { unit, building, at })?)?;
        for _ in (0..ticks).step_by(TICKS_PER_TURN) {
            let turn = turns.seal()?;
            assert_eq!(host.advance(turn.clone())?, guest.advance(turn)?);
            assert_eq!(host.save(), guest.save());
            guest = Session::restore(land.clone(), &host.save())?;
            assert!(guest.world().matches_factory_economy(&extra)?);
        }
        // Resume from the last 25 ticks of construction on a different
        // platform, checking the resulting three-cell plant and final save.
        assert_eq!(ticks, 400);
        let replayed = crate::interchange::mission_with_orders(opening, "footprint", 375, |game| {
            let mut turns = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
            if game.world().tick() == 0 {
                let mut source = OrderSource::new(MachineId(0), OrderNo(0)).unwrap();
                turns
                    .submit(
                        source
                            .issue(Command::Construct { unit, building, at })
                            .unwrap(),
                    )
                    .unwrap();
            }
            turns.seal().unwrap()
        });
        assert_eq!(host.save(), replayed.save());
        let plant = guest.world().unit_at(at).unwrap();
        assert_eq!(plant.building(), Some(building));
        assert_eq!(plant.tiles().count(), 3);
        assert_eq!(guest.save(), host.save());
        Ok(())
    }

    #[test]
    fn disconnected_islands_cannot_host_a_match() {
        // Two dry halves, separated by a full water column.
        let mut bytes = Vec::new();
        for n in [32u32, 16, 0, 0] {
            bytes.extend(n.to_le_bytes());
        }
        bytes.extend([0; 16]);
        bytes.extend([0; 32 * 16 * 5 + 4]);
        for i in 0..32 * 16 {
            bytes.extend(u16::from(i % 32 == 16).to_le_bytes());
        }
        let land = Land::parse(&bytes, None)
            .unwrap()
            .with_deposit(4, 7, 100)
            .with_deposit(26, 7, 100);
        let starts = [Pos { x: 4, y: 7 }, Pos { x: 26, y: 7 }];
        assert!(choose(&World::new(land.clone(), 0), &starts, 2).is_none());
        let world = World::new(land.with_deposit(5, 14, 100), 0);
        let moved = choose(&world, &starts, 2).unwrap();
        assert!(moved.iter().all(|at| at.x < 16));
        assert!(moved[0].distance(moved[1]) >= 7);
    }
}
