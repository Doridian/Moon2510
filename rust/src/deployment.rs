//! Import the subset of mission objects that can act in the skirmish.
//! Class bits and building purposes come from the selected parameter file.
//! A mission owner keeps its relative slot order even if some slots are absent.
use crate::land::Land;
use crate::mission::{Layer, Mission, PlacementKind};
use crate::parameters::Parameters;
use crate::session::{Session, invalid};
use crate::world::{Combat, Player, Pos, World};
use std::collections::BTreeSet;
use std::io;

struct Spawn {
    owner: u8,
    at: Pos,
    factory: bool,
    builder: bool,
    hp: u8,
    combat: Combat,
}

pub struct Deployment {
    world: World,
    slots: Vec<u8>,
    spawns: Vec<Spawn>,
}

impl Deployment {
    pub fn read(land: Land, mission: &Mission, params: &Parameters, seed: u64) -> io::Result<Self> {
        mission.validate_land(&land)?;
        let world = World::new(land, seed);
        let mut spawns = Vec::new();
        let mut used = BTreeSet::new();
        let active: BTreeSet<_> = mission.starts().iter().map(|s| s.slot).collect();
        let mut owners = BTreeSet::new();
        for (kind, object) in mission.units_by_kind(|name| params.kind(name)) {
            if object.at.layer != Layer::Surface
                || object.hp == 0
                || !active.contains(&object.player)
            {
                continue;
            }
            let factory = match kind {
                PlacementKind::Building if params.is_factory(&object.entry) => true,
                PlacementKind::Vehicle if params.drives_on_land(&object.entry) => false,
                _ => continue,
            };
            let at = Pos {
                x: object.at.x,
                y: object.at.y,
            };
            // Units have single-tile footprints. First usable record wins.
            if !world.standable(at) || !used.insert(at) {
                continue;
            }
            owners.insert(object.player);
            spawns.push(Spawn {
                owner: object.player,
                at,
                factory,
                builder: params.is_builder(&object.entry),
                hp: object.hp,
                combat: params.combat(&object.entry, &object.parts)?,
            });
        }
        Ok(Self {
            world,
            slots: owners.into_iter().collect(),
            spawns,
        })
    }

    pub fn slots(&self) -> &[u8] {
        &self.slots
    }
    pub fn unit_count(&self) -> usize {
        self.spawns.len()
    }

    pub fn start(self, players: u8) -> io::Result<Session> {
        Session::new(self.into_world(players)?, players)
    }

    /// The mission gives its human side a single unarmed construction vehicle.
    /// Resolve the build options once, so remote peers agree on the recipe too.
    pub fn start_ed_tutorial(self, params: &Parameters) -> io::Result<Session> {
        let slots = self.slots.clone();
        let mut human = self.spawns.iter().filter(|s| s.owner == 2);
        if slots != [1, 2] || !human.next().is_some_and(|s| s.builder) || human.next().is_some() {
            return Err(invalid(
                "expected one ED construction vehicle in mission slot 2",
            ));
        }
        let mut world = self.into_world(2)?;
        let id = world
            .units()
            .find(|u| u.player() == Player(1))
            .ok_or_else(|| invalid("no ED builder in deployment"))?
            .id();
        world
            .set_construction(id, params.ed_recipe()?)
            .map_err(|e| invalid(e.to_string()))?;
        Session::new(world, 2)?.with_ed_tutorial(&slots)
    }

    fn into_world(mut self, players: u8) -> io::Result<World> {
        if !(2..=16).contains(&players) || usize::from(players) > self.slots.len() {
            return Err(invalid(format!(
                "need {players} players, found {} with usable placements",
                self.slots.len()
            )));
        }
        self.slots.truncate(usize::from(players));
        // Keep the existing vehicle-first ID assignment. The world accepts
        // all initial placements before enforcing a terminal result.
        self.spawns.sort_by_key(|s| s.factory);
        for spawn in self.spawns {
            let Ok(slot) = self.slots.binary_search(&spawn.owner) else {
                continue;
            };
            let player = Player(slot as u8);
            let id = if spawn.factory {
                self.world.spawn_factory(player, spawn.at)
            } else {
                self.world.spawn(player, spawn.at)
            }
            .map_err(|e| invalid(e.to_string()))?;
            self.world
                .set_initial_profile(id, spawn.combat, spawn.hp)
                .map_err(|e| invalid(e.to_string()))?;
        }
        Ok(self.world)
    }
}

#[cfg(test)]
mod tutorial_test;

#[cfg(test)]
mod tests {
    use super::*;
    use crate::{mission::tests::fixture_with_body, parameters::tests::fixture};

    #[test]
    fn placed_weapon_and_hull_survive_resume_during_reload() {
        use crate::parameters::tests::armed_fixture;
        use crate::world::{Command, UnitId};

        let mission = Mission::parse(
            &fixture_with_body(
                false,
                &[],
                &[
                    b"4,5,0,0,2,25,0,0,-1 hull # gun@extra",
                    b"11,5,0,0,15,80,0,0,-1 base",
                ],
            ),
            None,
        )
        .unwrap();
        for (bypass, damage) in [(false, 25), (true, 50)] {
            let params = Parameters::parse(&armed_fixture(bypass, 18, b"ROUND")).unwrap();
            let land = Land::flat(32, 64).unwrap();
            let game = Deployment::read(land.clone(), &mission, &params, 42)
                .unwrap()
                .start(2)
                .unwrap();
            let mut world = game.world().clone();
            let unit = UnitId::new(1).unwrap();
            let target = UnitId::new(2).unwrap();
            let vehicle = world.unit(unit).unwrap();
            assert_eq!(
                (vehicle.max_hp(), vehicle.hp(), vehicle.armor()),
                (32000, 8000, 25)
            );
            // Two rounds per burst, six tiles after scaling and 8+3 ticks to reload.
            assert_eq!(
                (
                    vehicle.weapon_damage(),
                    vehicle.range(),
                    vehicle.fire_delay()
                ),
                (Some(50), 6, 11)
            );
            assert_eq!(world.unit(target).unwrap().hp(), 720);
            world
                .issue(Player(0), Command::Attack { unit, target })
                .unwrap();
            world.step().unwrap();
            assert_eq!(world.unit(unit).unwrap().pos(), Pos { x: 5, y: 5 });
            assert_eq!(world.unit(target).unwrap().hp(), 720 - damage);
            let mut loaded = World::restore(land, &world.snapshot()).unwrap();
            for tick in 2..=12 {
                world.step().unwrap();
                loaded.step().unwrap();
                assert_eq!(loaded.snapshot(), world.snapshot());
                assert_eq!(world.shots().len(), usize::from(tick == 12));
            }
            assert_eq!(world.unit(target).unwrap().hp(), 720 - damage * 2);
        }
    }

    #[test]
    fn enclosed_first_factories_do_not_end_deployment() {
        // Flood the eight neighbours of each of the first two factories.
        const AREA: usize = 32 * 64;
        let mut bytes = vec![0; 32 + 7 * AREA + 4];
        bytes[0] = 32;
        bytes[4] = 64;
        for centre in [2, 8] {
            for x in centre - 1..=centre + 1 {
                for y in 1..=3 {
                    if (x, y) != (centre, 2) {
                        bytes[32 + 5 * AREA + 4 + 2 * (32 * y + x)] = 1;
                    }
                }
            }
        }
        let land = Land::parse(&bytes, None).unwrap();
        let params = Parameters::parse(&fixture()).unwrap();
        let objects: &[&[u8]] = &[
            b"2,2,0,0,2,100,0,0,-1 a",
            b"8,2,0,0,15,100,0,0,-1 a",
            b"16,4,0,0,2,100,0,0,-1 a",
        ];
        let deploy = |count| {
            let body = fixture_with_body(false, &[], &objects[..count]);
            let mission = Mission::parse(&body, None).unwrap();
            Deployment::read(land.clone(), &mission, &params, 1)
                .unwrap()
                .start(2)
                .unwrap()
        };
        let mut drawn = deploy(2).world().clone();
        assert!(drawn.finished());
        drawn.step().unwrap();
        assert_eq!(
            drawn.spawn_factory(Player(0), Pos { x: 16, y: 4 }),
            Err(crate::world::Error::Finished)
        );
        let session = deploy(3);
        assert_eq!(session.world().units().count(), 3);
        assert!(!session.world().finished());
    }

    #[test]
    fn sparse_owners_health_and_single_tile_priority() {
        let params = Parameters::parse(&fixture()).unwrap();
        let bytes = fixture_with_body(
            false,
            &[],
            &[
                b"8,9,0,0,15,65,0,0,-1 a", // factory
                b"8,9,0,0,2,100,0,0,-1 b", // blocked by earlier object
                b"7,9,0,0,2,81,0,0,-1 b",  // land vehicle
                b"6,9,0,0,2,100,0,0,-1 c", // aircraft
                b"5,9,1,0,2,100,0,0,-1 b", // tunnel
                b"4,9,0,0,4,100,0,0,-1 b", // inactive slot
                b"3,9,0,0,15,0,0,0,-1 b",  // destroyed
            ],
        );
        let mission = Mission::parse(&bytes, None).unwrap();
        let load = || Deployment::read(Land::flat(32, 64).unwrap(), &mission, &params, 42).unwrap();
        let d = load();
        assert_eq!(d.slots(), [2, 15]);
        assert_eq!(d.unit_count(), 2);
        assert!(load().start(3).is_err());
        let game = d.start(2).unwrap();
        let units: Vec<_> = game
            .world()
            .units()
            .map(|u| (u.player(), u.pos(), u.is_factory(), u.hp()))
            .collect();
        assert_eq!(
            units,
            [
                (Player(0), Pos { x: 7, y: 9 }, false, 81),
                (Player(1), Pos { x: 8, y: 9 }, true, 130),
            ]
        );
    }
}
