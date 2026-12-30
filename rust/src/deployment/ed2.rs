//! ED Lost Souls mission 2. Both supply craft and the attack wing
//! start landed. Neither has a weapon capable of hitting airborne targets.
use super::{
    Appearance, Land, Layer, Mission, Parameters, PlacementKind, Player, Pos, Roster, Session,
    World, campaign, invalid,
};
use crate::archive::Archive;
use crate::eco::startup;
use crate::mission::Placement;
use crate::world::AirWeapon;
use std::io;

const ED: u8 = 2;
const UCS: u8 = 1;
const SUPPLY_VEHICLE: u32 = 0x01c0_0101; // OBJECT_SUPPLY_VEHICLE, src/objectkind.h

fn appearance(unit: &Placement) -> Appearance {
    Appearance {
        hull: unit.entry.clone(),
        parts: std::array::from_fn(|i| unit.parts.get(i).cloned()),
    }
}

impl Session {
    pub fn ed2(
        land: Land,
        mission: &Mission,
        params: &Parameters,
        data: &Archive,
        seed: u64,
    ) -> io::Result<Self> {
        Self::ed2_with_roster(land, mission, params, data, seed).map(|(game, _)| game)
    }

    pub fn ed2_with_roster(
        land: Land,
        mission: &Mission,
        params: &Parameters,
        data: &Archive,
        seed: u64,
    ) -> io::Result<(Self, Roster)> {
        mission.validate_land(&land)?;
        let point = |n| {
            mission
                .point(n)
                .filter(|p| p.layer == Layer::Surface)
                .map(|p| Pos { x: p.x, y: p.y })
                .ok_or_else(|| invalid(format!("missing ED2 surface point {n}")))
        };
        // Point 5 is in the water. The wave searches outward for land.
        let points = [
            point(0)?,
            point(1)?,
            point(2)?,
            point(3)?,
            point(4)?,
            point(5)?,
            point(6)?,
            point(7)?,
            point(8)?,
        ];
        let script = data.script("ls_ed_m02")?;
        let report = startup::audit_with_assets(&script, mission, params, data)?;
        if report.unsupported.is_some()
            || report.wait.is_none()
            || report.funding != [(ED, 16_000), (UCS, 50_000)].into()
            || report.spawns.len() != 6
            || Some(report.spawns[0].at) != mission.point(4)
            || report.spawns.iter().any(|s| s.player != ED)
        {
            return Err(invalid("unexpected ED2 opening state"));
        }
        let mut world = World::for_script(land, seed);
        super::ed_landing(&mut world, params, &script, &report)?;
        let mut shape = super::structure_shapes(data, params);
        let mut roster = Roster::new();
        let mut builder = None;
        for (kind, unit) in mission.units_by_kind(|name| params.kind(name)) {
            if unit.hp == 0 || unit.at.layer != Layer::Surface || !matches!(unit.player, ED | UCS) {
                continue;
            }
            let at = Pos {
                x: unit.at.x,
                y: unit.at.y,
            };
            let combat = params.placed_combat(unit)?;
            let id = match (unit.player, kind) {
                (ED, PlacementKind::Vehicle)
                    if params.is_builder(&unit.entry)
                        && params.aircraft_rotor(&unit.entry).is_none()
                        && params.air_weapon(&unit.parts)? == AirWeapon::None
                        && combat.weapon.is_none()
                        && builder.is_none() =>
                {
                    builder = Some((at, unit, combat));
                    continue;
                }
                (UCS, PlacementKind::Building) => world.outpost(at, false, shape(unit)?),
                (UCS, PlacementKind::Vehicle)
                    if params.kind(&unit.entry) == Some(SUPPLY_VEHICLE)
                        && params.aircraft_rotor(&unit.entry) == Some(false)
                        && params.air_weapon(&unit.parts)? == AirWeapon::None
                        && combat.weapon.is_none() =>
                {
                    world.spawn(Player(0), at)
                }
                _ => return Err(invalid(format!("unexpected ED2 object {}", unit.entry))),
            }
            .map_err(|e| invalid(e.to_string()))?;
            world
                .set_initial_profile(id, combat, unit.hp)
                .map_err(|e| invalid(e.to_string()))?;
            if kind == PlacementKind::Vehicle {
                world
                    .configure_aviation(id, Some(false), AirWeapon::None)
                    .map_err(|e| invalid(e.to_string()))?;
            }
            roster.push((id, Player(0), appearance(unit)));
        }
        let (at, unit, combat) = builder.ok_or_else(|| invalid("missing ED2 builder"))?;
        // Preserve the builder's fixed tile. Its ID marks the end of the
        // initial deployment for construction and production accounting.
        for request in &report.spawns {
            let parts: Vec<_> = request.parts.iter().flatten().cloned().collect();
            if params.aircraft_rotor(&request.hull).is_some()
                || params.air_weapon(&parts)? != AirWeapon::None
            {
                return Err(invalid("unexpected ED2 opening vehicle"));
            }
            campaign::place_request(&mut world, &mut roster, mission, params, request, Player(1))?;
        }
        let builder = world
            .spawn(Player(1), at)
            .map_err(|e| invalid(e.to_string()))?;
        world
            .set_initial_profile(builder, combat, unit.hp)
            .map_err(|e| invalid(e.to_string()))?;
        roster.push((builder, Player(1), appearance(unit)));
        let raiders = params.ed2_raiders()?;
        for (i, r) in raiders.iter().enumerate() {
            if params.aircraft_rotor(r.hull) != (i == 2).then_some(false)
                || params.air_weapon(&[r.gun.into()])? != AirWeapon::None
            {
                return Err(invalid("unexpected ED2 air profile"));
            }
        }
        let profiles = raiders.map(|r| r.combat);
        if profiles[..2].contains(&profiles[2]) {
            return Err(invalid("ambiguous ED2 attack aircraft"));
        }
        let game = Self::start_ed2(world, params.timed_ed_recipe()?, profiles, points, builder)?;
        Ok((game, roster))
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::collections::BTreeSet;

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_ed2_opening_and_footprints() -> io::Result<()> {
        let dir = std::env::var_os("MOON_WD").unwrap();
        let data = Archive::open(std::path::Path::new(&dir))?;
        let (mission, land) = data.mission("!ds_edmission2")?;
        let params = data.parameters()?;
        let (game, roster) = Session::ed2_with_roster(land, &mission, &params, &data, 12)?;
        let w = game.world();
        assert_eq!(
            w.construction_cost(crate::world::Building::LandingZone),
            Some(500)
        );
        assert_eq!(
            [w.credits(Player(0)), w.credits(Player(1))],
            [50_000, 16_000]
        );
        assert_eq!(roster.len(), 143);
        assert!(w.unit(roster.last().unwrap().0).unwrap().is_builder());
        assert_eq!(w.units().filter(|u| u.is_outpost()).count(), 132);
        assert_eq!(
            w.units()
                .filter(|u| u.player() == Player(0)
                    && u.is_aircraft()
                    && !u.airborne()
                    && u.weapon_damage().is_none())
                .count(),
            4
        );
        assert_eq!(
            w.units()
                .filter(|u| u.player() == Player(1) && u.weapon_damage().is_some())
                .count(),
            6
        );
        // Compare simulation occupancy with an independent lookup in the
        // rotated mesh, including cells away from building anchors.
        let mut occupied = BTreeSet::new();
        for (kind, unit) in mission.units_by_kind(|name| params.kind(name)) {
            let mesh = data.mesh(params.mesh_name(&unit.entry).unwrap())?;
            let placed = w
                .units()
                .find(|u| u.pos().x == unit.at.x && u.pos().y == unit.at.y)
                .unwrap();
            let mut count = 0;
            for y in -3..=3 {
                for x in -3..=3 {
                    if mesh.occupies(unit.facing, x, y) {
                        let pos = Pos {
                            x: (i32::from(unit.at.x) + x).try_into().unwrap(),
                            y: (i32::from(unit.at.y) + y).try_into().unwrap(),
                        };
                        assert!(placed.occupies(pos));
                        assert!(
                            occupied.insert((i32::from(unit.at.x) + x, i32::from(unit.at.y) + y))
                        );
                        count += 1;
                    }
                }
            }
            assert_eq!(placed.tiles().count(), count);
            if kind == PlacementKind::Vehicle {
                assert_eq!(count, 1);
            }
        }
        for unit in w
            .units()
            .filter(|u| u.player() == Player(1) && !u.is_builder())
        {
            assert!(!occupied.contains(&(i32::from(unit.pos().x), i32::from(unit.pos().y))));
        }
        let restored = Session::restore(w.land().clone(), &game.save())?;
        assert_eq!(restored.save(), game.save());
        let crate::objective::Objective::Ed2(goal) = restored.objective() else {
            panic!()
        };
        let mut wave = restored.world().clone();
        let entry = goal.point(5).unwrap();
        assert!(!wave.standable(entry));
        // Largest supported wave. Ensure all arrivals clear the actual
        // building shapes in addition to the tactical anchor positions.
        let mut orders = [0, 1].repeat(10);
        orders.extend([2; 8]);
        while wave.tick() + 1 < crate::objective::Ed2::WAVE_INTERVAL {
            wave.advance_clock().unwrap();
        }
        wave.send_wave(entry, goal.point(7).unwrap(), &orders);
        let raiders = params.ed2_raiders()?;
        assert_eq!(wave.units().count(), roster.len() + orders.len());
        for (unit, profile) in wave.units().skip(roster.len()).zip(orders) {
            assert!(raiders[profile].matches(unit));
            assert_eq!(unit.is_aircraft(), profile == 2);
            assert!(!occupied.contains(&(i32::from(unit.pos().x), i32::from(unit.pos().y))));
        }
        for _ in 0..9 {
            wave.step().unwrap();
        }
        assert_eq!(wave.units().filter(|u| u.in_flight()).count(), 8);
        assert!(wave.units().all(|u| u.anti_air_damage().is_none()));
        let saved = wave.snapshot();
        assert_eq!(
            World::restore(wave.land().clone(), &saved)
                .unwrap()
                .snapshot(),
            saved
        );
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_ed_pad_requires_explicit_permission() -> io::Result<()> {
        let dir = std::env::var_os("MOON_WD").unwrap();
        let data = Archive::open(std::path::Path::new(&dir))?;
        let params = data.parameters()?;
        let (mission, land) = data.mission("!ds_edmission2")?;
        let script = data.script("ls_ed_m02")?;
        let mut report = startup::audit_with_assets(&script, &mission, &params, &data)?;
        let mut world = World::new(land, 12);
        for call in report.calls.iter_mut().filter(|c| c.native == 506) {
            call.args[2] = 0;
        }
        let configure = |world: &mut World, report: &startup::Report| {
            super::super::ed_landing(world, &params, &script, report)
        };
        configure(&mut world, &report)?;
        report.calls.retain(|c| c.native != 506);
        configure(&mut world, &report)?;
        report.unsupported = Some(42);
        assert!(configure(&mut world, &report).is_err());

        // The world accepts a plan only once. Neither earlier report may
        // occupy the slot, and the original grant must now install a plan.
        let enabled = startup::audit_with_assets(&script, &mission, &params, &data)?;
        configure(&mut world, &enabled)?;
        assert!(configure(&mut world, &enabled).is_err());
        Ok(())
    }
}
