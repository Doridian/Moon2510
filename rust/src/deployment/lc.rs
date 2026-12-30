//! LC surface missions. Slot three controls LC, slot two controls ED.
use super::{
    Appearance, Land, Layer, Mission, Parameters, PlacementKind, Player, Pos, Roster, Session,
    World, invalid,
};
use crate::{archive::Archive, eco::startup};
use std::io;

const ED: u8 = 2;
const LC: u8 = 3;

#[derive(Clone, Copy, PartialEq, Eq)]
enum Opening {
    Defense,
    Assault,
    Artillery,
    Invasion,
    Golan,
    Relief,
}

impl Session {
    pub fn lc(
        land: Land,
        mission: &Mission,
        params: &Parameters,
        data: &Archive,
        seed: u64,
    ) -> io::Result<Self> {
        Self::lc_with_roster(land, mission, params, data, seed).map(|(game, _)| game)
    }

    pub fn lc_with_roster(
        land: Land,
        mission: &Mission,
        params: &Parameters,
        data: &Archive,
        seed: u64,
    ) -> io::Result<(Self, Roster)> {
        Self::lc_map(land, mission, params, data, seed, Opening::Defense)
    }

    pub fn lc2_with_roster(
        land: Land,
        mission: &Mission,
        params: &Parameters,
        data: &Archive,
        seed: u64,
    ) -> io::Result<(Self, Roster)> {
        Self::lc_map(land, mission, params, data, seed, Opening::Assault)
    }

    pub fn lc3_with_roster(
        land: Land,
        mission: &Mission,
        params: &Parameters,
        data: &Archive,
        seed: u64,
    ) -> io::Result<(Self, Roster)> {
        Self::lc_map(land, mission, params, data, seed, Opening::Artillery)
    }

    pub fn lc8(
        land: Land,
        mission: &Mission,
        params: &Parameters,
        data: &Archive,
        seed: u64,
    ) -> io::Result<Self> {
        Self::lc8_with_roster(land, mission, params, data, seed).map(|(s, _)| s)
    }
    pub fn lc8_with_roster(
        land: Land,
        mission: &Mission,
        params: &Parameters,
        data: &Archive,
        seed: u64,
    ) -> io::Result<(Self, Roster)> {
        Self::lc_map(land, mission, params, data, seed, Opening::Invasion)
    }

    pub fn lc9(
        land: Land,
        mission: &Mission,
        params: &Parameters,
        data: &Archive,
        seed: u64,
    ) -> io::Result<Self> {
        Self::lc9_with_roster(land, mission, params, data, seed).map(|(s, _)| s)
    }
    pub fn lc9_with_roster(
        land: Land,
        mission: &Mission,
        params: &Parameters,
        data: &Archive,
        seed: u64,
    ) -> io::Result<(Self, Roster)> {
        Self::lc_map(land, mission, params, data, seed, Opening::Golan)
    }

    pub fn lc10(
        land: Land,
        mission: &Mission,
        params: &Parameters,
        data: &Archive,
        seed: u64,
    ) -> io::Result<Self> {
        Self::lc10_with_roster(land, mission, params, data, seed).map(|(s, _)| s)
    }
    pub fn lc10_with_roster(
        land: Land,
        mission: &Mission,
        params: &Parameters,
        data: &Archive,
        seed: u64,
    ) -> io::Result<(Self, Roster)> {
        Self::lc_map(land, mission, params, data, seed, Opening::Relief)
    }

    fn lc_map(
        land: Land,
        mission: &Mission,
        params: &Parameters,
        data: &Archive,
        seed: u64,
        opening: Opening,
    ) -> io::Result<(Self, Roster)> {
        mission.validate_land(&land)?;
        let point = |n| {
            mission
                .point(n)
                .filter(|p| p.layer == Layer::Surface)
                .map(|p| Pos { x: p.x, y: p.y })
                .ok_or_else(|| invalid(format!("missing LC surface point {n}")))
        };
        let (script, funding, arrivals) = match opening {
            Opening::Relief => ("ds_lc_m1001", [(1, 999999), (LC, 5000)].into(), 0),
            Opening::Golan => ("ds_lc_m0901", [(1, 600000), (LC, 2000)].into(), 0),
            Opening::Invasion => ("ds_lc_m0801", [(LC, 10000)].into(), 0),
            Opening::Defense => ("ds_lc_m0101", [(LC, 3000)].into(), 0),
            Opening::Assault => ("ds_lc_m0201", [(ED, 20_000), (LC, 2000)].into(), 0),
            Opening::Artillery => ("ds_lc_m0301", [(ED, 20_000), (LC, 3000)].into(), 4),
        };
        let report = startup::audit_with_assets(&data.script(script)?, mission, params, data)?;
        if report.unsupported.is_some()
            || report.wait.is_none()
            || report.funding != funding
            || report.spawns.len() != arrivals
            || report.timers != [0; 8]
        {
            return Err(invalid("unexpected LC opening state"));
        }
        let mut world = World::for_script(land, seed);
        let mut shape = super::structure_shapes(data, params);
        let mut roster = Roster::new();
        let install = |e: crate::world::Error| invalid(e.to_string());
        let enemy = if matches!(
            opening,
            Opening::Invasion | Opening::Golan | Opening::Relief
        ) {
            1
        } else {
            ED
        };
        for (kind, unit) in mission.units_by_kind(|key| params.kind(key)) {
            if unit.hp == 0
                || unit.at.layer != Layer::Surface
                || ![enemy, LC].contains(&unit.player)
            {
                continue;
            }
            let at = Pos {
                x: unit.at.x,
                y: unit.at.y,
            };
            let player = Player(u8::from(unit.player == LC));
            let (id, combat, parts) = match (unit.player, kind) {
                (LC, PlacementKind::Building) if opening != Opening::Artillery => {
                    let d = params
                        .lc_facility(unit, shape(unit)?)
                        .map_err(|e| invalid(format!("{}: {e}", unit.entry)))?;
                    if matches!(opening, Opening::Defense | Opening::Assault) && d.site.guns > 0 {
                        for mount in d.parts.iter().flatten() {
                            if params.air_weapon(std::slice::from_ref(mount))?
                                != crate::world::AirWeapon::Shared
                            {
                                return Err(invalid("LC tower requires dual-purpose mounts"));
                            }
                        }
                    }
                    (
                        world.lc_structure(at, d.site, d.combat).map_err(install)?,
                        d.combat,
                        d.parts,
                    )
                }
                (_, PlacementKind::Building) if opening != Opening::Defense => (
                    world.outpost(at, false, shape(unit)?).map_err(install)?,
                    params.placed_combat(unit)?,
                    std::array::from_fn(|i| unit.parts.get(i).cloned()),
                ),
                (_, PlacementKind::Vehicle)
                    if opening != Opening::Defense || params.drives_on_land(&unit.entry) =>
                {
                    let combat = params.placed_combat(unit)?;
                    if opening == Opening::Defense && combat.weapon.is_none() {
                        return Err(invalid("unarmed ED attacker"));
                    }
                    let parts = std::array::from_fn(|i| unit.parts.get(i).cloned());
                    let id = if opening == Opening::Relief {
                        world
                            .spawn_profile(player, at, combat, unit.hp)
                            .map_err(|e| invalid(format!("{} at {:?}: {e}", unit.entry, at)))?
                    } else {
                        world.spawn(player, at).map_err(install)?
                    };
                    (id, combat, parts)
                }
                _ => {
                    return Err(invalid(format!(
                        "unexpected LC scenario object {}",
                        unit.entry
                    )));
                }
            };
            if opening != Opening::Relief || kind != PlacementKind::Vehicle {
                world
                    .set_initial_profile(id, combat, unit.hp)
                    .map_err(|e| invalid(format!("{}: {e}", unit.entry)))?;
            }
            if opening != Opening::Defense && kind == PlacementKind::Vehicle {
                world
                    .configure_aviation(
                        id,
                        params.aircraft_rotor(&unit.entry),
                        params.air_weapon(&unit.parts)?,
                    )
                    .map_err(install)?;
            }
            roster.push((
                id,
                player,
                Appearance {
                    hull: unit.entry.clone(),
                    parts,
                },
            ));
        }
        if opening == Opening::Relief {
            return Ok((super::lc10::relief(world, mission, params)?, roster));
        }
        if opening == Opening::Golan {
            return Ok((super::lc9::golan(world, mission, params, &roster)?, roster));
        }
        if opening == Opening::Invasion {
            return Ok((super::lc8::invasion(world, mission, params)?, roster));
        }
        if opening == Opening::Artillery {
            for request in &report.spawns {
                if request.player != LC {
                    return Err(invalid("unexpected LC3 arrival owner"));
                }
                let id = super::campaign::place_request(
                    &mut world,
                    &mut roster,
                    mission,
                    params,
                    request,
                    Player(1),
                )?;
                let parts = request.parts.iter().flatten().cloned().collect::<Vec<_>>();
                world
                    .configure_aviation(
                        id,
                        params.aircraft_rotor(&request.hull),
                        params.air_weapon(&parts)?,
                    )
                    .map_err(install)?;
            }
            let mut anchors = [Pos { x: 0, y: 0 }; 16];
            let mut seen = std::collections::BTreeSet::new();
            for (i, at) in anchors.iter_mut().enumerate() {
                *at = point(30 + i as u32)?;
                let gun = world
                    .unit_at(*at)
                    .filter(|u| u.player() == Player(0) && u.is_outpost())
                    .ok_or_else(|| invalid("missing LC3 artillery emplacement"))?;
                if !seen.insert(gun.id()) {
                    return Err(invalid("duplicate LC3 artillery emplacement"));
                }
            }
            let reveals = [point(1)?, point(2)?, point(3)?, point(4)?];
            return Ok((Self::start_lc3(world, anchors, reveals)?, roster));
        }
        if params.air_weapon(&[crate::parameters::LC_DEFENDER_GUN.into()])?
            != crate::world::AirWeapon::Shared
        {
            return Err(invalid("LC defender requires a dual-purpose mount"));
        }
        if opening == Opening::Assault {
            return Ok((
                Self::start_lc2(world, params.lc_defender()?, [point(0)?, point(1)?])?,
                roster,
            ));
        }
        let points = [point(0)?, point(1)?, point(2)?, point(3)?, point(4)?];
        let profiles = params.lc_raiders()?.map(|r| r.combat);
        Ok((
            Self::start_lc(world, params.lc_defender()?, profiles, points)?,
            roster,
        ))
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn check_air(w: &World, counts: [(usize, usize); 2]) {
        for (owner, (planes, aa)) in counts.into_iter().enumerate() {
            let units = || {
                w.units()
                    .filter(|u| u.player() == Player(owner as u8) && u.building().is_none())
            };
            assert_eq!(units().filter(|u| u.is_aircraft()).count(), planes);
            assert_eq!(
                units().filter(|u| u.anti_air_damage().is_some()).count(),
                aa
            );
        }
    }

    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_lc_artillery() -> io::Result<()> {
        let dir = std::env::var_os("MOON_WD").unwrap();
        let data = Archive::open(std::path::Path::new(&dir))?;
        let (mission, land) = data.mission("!ds_lcmission3")?;
        let (game, roster) =
            Session::lc3_with_roster(land, &mission, &data.parameters()?, &data, 12)?;
        let w = game.world();
        assert!(w.lc3() && w.lc() && !w.lc2());
        check_air(w, [(6, 2), (5, 5)]);
        assert_eq!(roster.len(), 180);
        assert_eq!(w.conquest_counts(Player(0)), (19, 144));
        assert_eq!(w.conquest_counts(Player(1)), (17, 0));
        for n in 30..46 {
            let p = mission.point(n).unwrap();
            let gun = w.unit_at(Pos { x: p.x, y: p.y }).unwrap();
            assert_eq!(gun.player(), Player(0));
            assert!(gun.is_outpost());
            assert!(roster.iter().any(|(id, _, appearance)| *id == gun.id()
                && appearance.hull.eq_ignore_ascii_case("EDBART")));
        }
        for (id, owner, appearance) in roster.iter().rev().take(4) {
            assert_eq!(*owner, Player(1));
            assert!(appearance.parts[0].is_some());
            assert_eq!(w.unit(*id).unwrap().anti_air_damage(), Some(40));
        }
        let restored = Session::restore(w.land().clone(), &game.save())?;
        assert_eq!(restored.save(), game.save());
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_lc_assault() -> io::Result<()> {
        let dir = std::env::var_os("MOON_WD").unwrap();
        let data = Archive::open(std::path::Path::new(&dir))?;
        let (mission, land) = data.mission("!ds_lcmission2")?;
        let (game, roster) =
            Session::lc2_with_roster(land, &mission, &data.parameters()?, &data, 12)?;
        let w = game.world();
        assert_eq!(roster.len(), 251);
        check_air(w, [(2, 13), (3, 4)]);
        assert_eq!(
            w.units()
                .filter(|u| u.lc_kind() == Some(0) && u.anti_air_damage() == Some(15))
                .count(),
            16
        );
        assert_eq!(
            w.units()
                .filter(|u| u.weapon_damage().is_none() && u.anti_air_damage() == Some(100))
                .count(),
            6
        );
        assert_eq!(w.conquest_counts(Player(0)), (55, 116));
        assert_eq!(w.conquest_counts(Player(1)), (11, 69));
        let restored = Session::restore(w.land().clone(), &game.save())?;
        assert_eq!(restored.save(), game.save());
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_lc_surface_defenses() -> io::Result<()> {
        let dir = std::env::var_os("MOON_WD").unwrap();
        let data = Archive::open(std::path::Path::new(&dir))?;
        let (mission, land) = data.mission("!ds_lcmission1")?;
        let (game, roster) =
            Session::lc_with_roster(land, &mission, &data.parameters()?, &data, 12)?;
        let w = game.world();
        assert_eq!(roster.len(), 92);
        assert_eq!(w.units().filter(|u| u.player() == Player(0)).count(), 28);
        assert_eq!(w.research_centers(), 3);
        assert_eq!(w.units().filter(|u| u.is_factory()).count(), 3);
        let sites = || w.units().filter(|u| u.lc_kind().is_some());
        assert_eq!(sites().flat_map(|u| u.tiles()).count(), 130);
        assert_eq!(sites().filter(|u| u.weapon_damage().is_some()).count(), 20);
        assert!(sites().all(|u| u.anti_air_damage() == u.weapon_damage()));
        assert!(sites().all(|u| w.powered(u.id())));
        assert_eq!(w.spare_power(Player(1)), Some(985));
        let restored = Session::restore(w.land().clone(), &game.save())?;
        assert_eq!(restored.save(), game.save());
        Ok(())
    }
}
