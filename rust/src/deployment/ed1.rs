//! The first ED Lost Souls surface. The initial ECO state brings in
//! heavy tanks at point 0 after the placed LC and ED forces load.
use super::{
    Appearance, Land, Layer, Mission, Parameters, PlacementKind, Player, Pos, Roster, Session,
    World, campaign, invalid,
};
use crate::archive::Archive;
use crate::eco::startup::{self, Report};
use crate::parameters::ED_BUILDER;
use std::io;

const ED: u8 = 2;
const LC: u8 = 3;

fn validate_startup(report: &Report, mission: &Mission) -> io::Result<()> {
    let rally = mission
        .point(0)
        .filter(|at| at.layer == Layer::Surface)
        .ok_or_else(|| invalid("missing ED1 rally point"))?;
    if report.unsupported.is_some()
        || report.wait.is_none()
        || report.funding != [(ED, 15_000), (LC, 60_000)].into()
        || report.spawns.len() != 8
        || report.spawns[0].at != rally
        || report.spawns.iter().any(|u| u.player != ED)
    {
        return Err(invalid("unexpected ED1 opening state"));
    }
    Ok(())
}

impl Session {
    pub fn ed1(
        land: Land,
        mission: &Mission,
        params: &Parameters,
        data: &Archive,
        seed: u64,
    ) -> io::Result<Self> {
        Self::ed1_with_roster(land, mission, params, data, seed).map(|(game, _)| game)
    }

    /// Replaying the initial placements reconstructs the local artwork even
    /// when a save no longer contains every unit from the opening state.
    pub fn ed1_with_roster(
        land: Land,
        mission: &Mission,
        params: &Parameters,
        data: &Archive,
        seed: u64,
    ) -> io::Result<(Self, Roster)> {
        mission.validate_land(&land)?;
        let report = startup::audit_with_assets(&data.script("ls_ed_m01")?, mission, params, data)?;
        validate_startup(&report, mission)?;
        let point = |n| {
            mission
                .point(n)
                .filter(|p| p.layer == Layer::Surface)
                .map(|p| Pos { x: p.x, y: p.y })
                .ok_or_else(|| invalid(format!("missing ED1 surface point {n}")))
        };
        let points = [point(4)?, point(13)?, point(14)?, point(15)?];
        let mut world = World::for_script(land, seed);
        let mut shape = super::structure_shapes(data, params);
        let mut roster = Roster::new();
        for (kind, unit) in mission.units_by_kind(|key| params.kind(key)) {
            if unit.hp == 0 || unit.at.layer != Layer::Surface || !matches!(unit.player, ED | LC) {
                continue;
            }
            let player = Player(u8::from(unit.player == ED));
            let at = Pos {
                x: unit.at.x,
                y: unit.at.y,
            };
            let combat = params.placed_combat(unit)?;
            let id = match kind {
                PlacementKind::Building if unit.player == LC => {
                    world.outpost(at, false, shape(unit)?)
                }
                PlacementKind::Vehicle
                    if params.drives_on_land(&unit.entry) && combat.weapon.is_some() =>
                {
                    world.spawn(player, at)
                }
                _ => return Err(invalid(format!("unsupported ED1 placement {}", unit.entry))),
            }
            .map_err(|e| invalid(e.to_string()))?;
            world
                .set_initial_profile(id, combat, unit.hp)
                .map_err(|e| invalid(e.to_string()))?;
            roster.push((
                id,
                player,
                Appearance {
                    hull: unit.entry.clone(),
                    parts: std::array::from_fn(|i| unit.parts.get(i).cloned()),
                },
            ));
        }
        if !world.units().any(|u| u.is_outpost()) || !world.units().any(|u| u.player() == Player(1))
        {
            return Err(invalid("missing ED1 forces"));
        }
        for request in &report.spawns {
            campaign::place_request(&mut world, &mut roster, mission, params, request, Player(1))?;
        }
        // The later ECO calls use shield level 2 on each LC raider and
        // level 0 on the construction vehicle released after the assault.
        let [first, second] = params.ed1_raiders()?;
        if !params.is_builder(ED_BUILDER) {
            return Err(invalid("unsupported ED1 builder design"));
        }
        let profiles = [
            first.combat,
            second.combat,
            params.combat_with_shield(ED_BUILDER, &[], 0)?,
        ];
        let game = Self::start_ed1(world, params.timed_ed_recipe()?, profiles, points)?;
        Ok((game, roster))
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_opening_uses_script_vehicles_and_static_lc_buildings() -> io::Result<()> {
        let dir = std::env::var_os("MOON_WD").unwrap();
        let data = Archive::open(std::path::Path::new(&dir))?;
        let (mission, land) = data.mission("!ds_edmission1")?;
        let params = data.parameters()?;
        let (game, roster) = Session::ed1_with_roster(land, &mission, &params, &data, 12)?;
        let w = game.world();
        assert_eq!(w.credits(Player(1)), 15_000);
        assert_eq!(w.credits(Player(0)), 60_000);
        assert_eq!(w.units().filter(|u| u.is_outpost()).count(), 86);
        assert_eq!(
            w.units()
                .filter(|u| u.player() == Player(0) && !u.is_outpost())
                .count(),
            24
        );
        assert_eq!(w.units().filter(|u| u.player() == Player(1)).count(), 20);
        assert!(
            !w.units()
                .any(|u| u.is_builder() || u.is_carrier() || u.is_dormant())
        );
        assert_eq!(roster.len(), 130);
        let mut report =
            startup::audit_with_assets(&data.script("ls_ed_m01")?, &mission, &params, &data)?;
        for ((id, owner, design), request) in roster[122..].iter().zip(&report.spawns) {
            assert_eq!(*owner, Player(1));
            assert_eq!(design.hull, request.hull);
            assert_eq!(design.parts, request.parts);
            let u = w.unit(*id).unwrap();
            assert!(u.weapon_damage().is_some());
            assert_eq!(u.player(), *owner);
        }
        let restored = Session::restore(w.land().clone(), &game.save())?;
        assert_eq!(restored.save(), game.save());

        // The two post-deployment weapon fits must remain distinguishable
        // after loading, independently of a wave's unit IDs.
        let crate::objective::Objective::Ed1(goal) = restored.objective() else {
            panic!()
        };
        let mut wave = restored.world().clone();
        wave.send_wave(goal.entry(), goal.base(), &[0, 1]);
        let mut arrivals = wave.units().skip(roster.len());
        let [first, second] = params.ed1_raiders()?;
        let a = arrivals.next().unwrap();
        let b = arrivals.next().unwrap();
        assert!(first.matches(a) && !second.matches(a));
        assert!(second.matches(b) && !first.matches(b));
        report.spawns[0].player = LC;
        assert!(validate_startup(&report, &mission).is_err());
        Ok(())
    }
}
