//! Materialize the surface combat units requested by a campaign's first
//! script state. The session handles money, objectives and later events.
use super::{
    Appearance, Deployment, Land, Layer, Mission, Parameters, Player, Pos, Roster, World, invalid,
};
use crate::eco::startup::{Report, Spawn};
use crate::world::UnitId;
use std::io;

pub struct CampaignDeployment {
    pub world: World,
    /// Mission slot at each compact player index.
    pub slots: Vec<u8>,
    /// One live unit per startup request, in script call order.
    pub spawned: Vec<UnitId>,
    /// Includes both preplaced units and script requests. Presentation only.
    pub roster: Roster,
}

impl Deployment {
    /// Campaign slots can have no map placements and join via script alone.
    /// Apply the explicit slot order before claiming occupied tiles. The
    /// current ground simulation does not model AI scripts or shields.
    pub fn campaign(
        land: Land,
        mission: &Mission,
        params: &Parameters,
        report: &Report,
        slots: &[u8],
        seed: u64,
    ) -> io::Result<CampaignDeployment> {
        if !(2..=16).contains(&slots.len())
            || slots
                .iter()
                .enumerate()
                .any(|(i, s)| *s >= 16 || slots[..i].contains(s))
        {
            return Err(invalid("invalid campaign player slots"));
        }
        if report.unsupported.is_some() {
            return Err(invalid("incomplete campaign startup"));
        }
        let mut deployment = Self::read_for(land, mission, params, seed, Some(slots))?;
        deployment.slots = slots.to_vec();
        let (mut world, mut roster) = deployment.deploy(slots.len() as u8)?;
        let mut spawned = Vec::with_capacity(report.spawns.len());
        for spawn in &report.spawns {
            let owner = slots
                .iter()
                .position(|&slot| slot == spawn.player)
                .ok_or_else(|| invalid("unmapped campaign spawn owner"))?;
            let id = place_request(
                &mut world,
                &mut roster,
                mission,
                params,
                spawn,
                Player(owner as u8),
            )?;
            spawned.push(id);
        }
        if world.players().count() != slots.len() {
            return Err(invalid("campaign player has no usable units"));
        }
        Ok(CampaignDeployment {
            world,
            slots: slots.to_vec(),
            spawned,
            roster,
        })
    }
}

/// Script-created vehicles use the same nearest-free-tile search as waves.
/// Record the actual ID only after the placement and its profile succeeded.
pub(super) fn place_request(
    world: &mut World,
    roster: &mut Roster,
    mission: &Mission,
    params: &Parameters,
    spawn: &Spawn,
    owner: Player,
) -> io::Result<UnitId> {
    if spawn.at.layer != Layer::Surface
        || spawn.at.x >= mission.width()
        || spawn.at.y >= mission.height()
        || !params.drives_on_land(&spawn.hull)
        || params.is_builder(&spawn.hull)
    {
        return Err(invalid("unsupported campaign vehicle or location"));
    }
    let parts: Vec<_> = spawn.parts.iter().flatten().cloned().collect();
    let combat = params.combat_with_shield(&spawn.hull, &parts, spawn.shield)?;
    if combat.weapon.is_none() {
        return Err(invalid("campaign vehicle has no supported weapon"));
    }
    let at = world
        .arrival_tiles(Pos {
            x: spawn.at.x,
            y: spawn.at.y,
        })
        .into_iter()
        .next()
        .ok_or_else(|| invalid("no vacant campaign spawn tile"))?;
    let id = world.spawn(owner, at).map_err(|e| invalid(e.to_string()))?;
    world
        .set_initial_profile(id, combat, 100)
        .map_err(|e| invalid(e.to_string()))?;

    roster.push((
        id,
        owner,
        Appearance {
            hull: spawn.hull.clone(),
            parts: spawn.parts.clone(),
        },
    ));
    Ok(id)
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::mission::{Location, tests::fixture_with_body};
    use crate::parameters::tests::armed_fixture;

    fn deploy(report: &Report, slots: &[u8]) -> io::Result<CampaignDeployment> {
        let mission = Mission::parse(
            &fixture_with_body(
                false,
                &[],
                &[
                    b"2,2,0,0,15,100,0,0,-1 hull # gun",
                    b"2,2,0,0,2,50,0,0,-1 hull # gun",
                    b"1,1,0,0,2,100,0,0,-1 hull",
                    b"1,2,0,0,2,100,0,0,-1 base",
                ],
            ),
            None,
        )?;
        let params = Parameters::parse(&armed_fixture(false, 18, b"round"))?;
        Deployment::campaign(
            Land::flat(32, 64).unwrap(),
            &mission,
            &params,
            report,
            slots,
            2510,
        )
    }

    fn request(player: u8) -> Spawn {
        Spawn {
            player,
            at: Location {
                x: 2,
                y: 2,
                layer: Layer::Surface,
            },
            hull: "HULL".into(),
            parts: [None, Some("gun".into()), None, None],
            script: None,
            shield: 1,
        }
    }

    #[test]
    fn shared_entry_assigns_distinct_tiles_in_request_order() {
        let report = Report {
            spawns: vec![request(2), request(3), request(3)],
            ..Report::default()
        };
        // Slot 3 has only script requests. Ignore slot 15 before reserving
        // its tile. The unarmed chassis must not turn into a skirmish tank.
        let mut game = deploy(&report, &[3, 2]).unwrap();
        assert_eq!(game.slots, [3, 2]);
        assert_eq!(
            game.spawned.iter().map(|id| id.get()).collect::<Vec<_>>(),
            [3, 4, 5]
        );
        assert_eq!(
            game.world
                .units()
                .map(|u| (
                    u.player().0,
                    u.pos().x,
                    u.pos().y,
                    u.hp(),
                    u.weapon_damage()
                ))
                .collect::<Vec<_>>(),
            [
                (1, 2, 2, 16000, Some(50)),
                (1, 1, 2, 900, None),
                (1, 1, 1, 32000, Some(50)),
                (0, 2, 1, 32000, Some(50)),
                (0, 3, 1, 32000, Some(50)),
            ]
        );
        let bytes = game.world.snapshot();
        assert_eq!(
            game.roster
                .iter()
                .map(|(id, p, a)| (id.get(), p.0, a.hull.as_str()))
                .collect::<Vec<_>>(),
            [
                (1, 1, "hull"),
                (2, 1, "base"),
                (3, 1, "HULL"),
                (4, 0, "HULL"),
                (5, 0, "HULL")
            ]
        );
        assert_eq!(game.roster[0].2.parts[0].as_deref(), Some("gun"));
        assert_eq!(game.roster[2].2.parts, report.spawns[0].parts);
        game.roster.clear();
        assert_eq!(game.world.snapshot(), bytes);
        assert_eq!(deploy(&report, &[3, 2]).unwrap().world.snapshot(), bytes);
        assert_eq!(
            World::restore(game.world.land().clone(), &bytes)
                .unwrap()
                .snapshot(),
            bytes
        );
    }

    #[test]
    fn rejects_unmappable_or_partial_startup() {
        let mut report = Report {
            spawns: vec![request(3)],
            ..Report::default()
        };
        for slots in [&[2][..], &[2, 2], &[2, 16], &[2, 15], &[2, 3, 4]] {
            assert!(deploy(&report, slots).is_err());
        }
        report.unsupported = Some(99);
        assert!(deploy(&report, &[2, 3]).is_err());
        report.unsupported = None;
        report.spawns[0].at.layer = Layer::Tunnel;
        assert!(deploy(&report, &[2, 3]).is_err());
        report.spawns[0].at.layer = Layer::Surface;
        report.spawns[0].parts[1] = None;
        assert!(deploy(&report, &[2, 3]).is_err());
    }
}
