//! Lost Souls ED mission 3. ED and its ally share a command side, but
//! the three allied structures keep separate identities for the script.
use super::{
    Appearance, Land, Layer, Mission, Parameters, PlacementKind, Player, Pos, Roster, Session,
    UnitId, World, invalid,
};
use crate::archive::Archive;
use crate::eco::startup;
use crate::world::{AirWeapon, Ed3Kit};
use std::collections::{BTreeMap, BTreeSet};
use std::io;

const ED: u8 = 2;
const LC: u8 = 3;
const ALLY: u8 = 4;
const HUMAN: Player = Player(1);
const ENEMY: Player = Player(0);

impl Session {
    pub fn ed3_with_roster(
        land: Land,
        mission: &Mission,
        params: &Parameters,
        data: &Archive,
        seed: u64,
    ) -> io::Result<(Self, Roster)> {
        mission.validate_land(&land)?;
        let mut points = [Pos { x: 0, y: 0 }; 12];
        for (p, n) in points.iter_mut().zip((0..=7).chain(9..=12)) {
            let loc = mission
                .point(n)
                .filter(|p| p.layer == Layer::Surface)
                .ok_or_else(|| invalid(format!("missing ED3 surface point {n}")))?;
            *p = Pos { x: loc.x, y: loc.y };
        }
        let report = startup::audit_with_assets(&data.script("ls_ed_m03")?, mission, params, data)?;
        if report.unsupported.is_some()
            || report.wait != Some(1)
            || report.funding != [(ED, 5_000), (LC, 100_000)].into()
            || report.timers != [0; 8]
            || report.spawns.len() != 15
        {
            return Err(invalid("unexpected ED3 opening state"));
        }
        let mut world = World::for_script(land, seed);
        let mut shape = super::structure_shapes(data, params);
        let mut roster = Roster::new();
        let mut disabled = BTreeMap::new();
        let mut allied = BTreeSet::new();
        let install = |e: crate::world::Error| invalid(e.to_string());
        for (kind, unit) in mission.units_by_kind(|name| params.kind(name)) {
            if unit.hp == 0
                || unit.at.layer != Layer::Surface
                || !matches!(unit.player, ED | LC | ALLY)
            {
                continue;
            }
            let at = Pos {
                x: unit.at.x,
                y: unit.at.y,
            };
            let owner = if unit.player == LC { ENEMY } else { HUMAN };
            let profile = params.placed_combat(unit)?;
            let excess = params.disabled_excess(&unit.entry, unit.electronics)?;
            let id = match kind {
                PlacementKind::Building => world.ed3_structure(owner, at, shape(unit)?),
                PlacementKind::Vehicle
                    if unit.player == LC
                        && profile.weapon.is_none()
                        && params.kind(&unit.entry) == Some(0x01c0_0101)
                        && excess == 0 =>
                {
                    world.spawn(owner, at)
                }
                _ => return Err(invalid(format!("unexpected ED3 object {}", unit.entry))),
            }
            .map_err(|e| invalid(format!("{} at {at:?}: {e}", unit.entry)))?;
            if unit.player == ALLY {
                allied.insert(id);
            }
            if excess != 0 {
                disabled.insert(id, excess);
            }
            world
                .set_initial_profile(id, profile, unit.hp)
                .map_err(install)?;
            let aircraft = params.aircraft_rotor(&unit.entry);
            if aircraft.is_some() {
                world
                    .configure_aviation(id, aircraft, AirWeapon::None)
                    .map_err(install)?;
            }
            roster.push((
                id,
                owner,
                Appearance {
                    hull: unit.entry.clone(),
                    parts: std::array::from_fn(|i| unit.parts.get(i).cloned()),
                },
            ));
        }
        // GetUnit reads a tile, which can be a rotated wing of a building.
        let mut resolve = |at: Pos| -> io::Result<UnitId> {
            world
                .unit_at(at)
                .map(|u| u.id())
                .filter(|id| allied.remove(id))
                .ok_or_else(|| invalid("missing or duplicate ED3 allied structure"))
        };
        let allies = [
            resolve(points[9])?,
            resolve(points[10])?,
            resolve(points[11])?,
        ];
        if !allied.is_empty() {
            return Err(invalid("unexpected extra ED3 allied structure"));
        }
        for (i, spawn) in report.spawns.into_iter().enumerate() {
            let (player, owner, origin, dx, dy) = if i < 10 {
                (ED, HUMAN, points[0], i / 2, i % 2)
            } else {
                (LC, ENEMY, points[1], 0, i - 10)
            };
            let at = Pos {
                x: spawn.at.x,
                y: spawn.at.y,
            };
            if spawn.player != player
                || spawn.at.layer != Layer::Surface
                || spawn.shield != 2
                || origin.x.checked_add(dx as u16) != Some(at.x)
                || origin.y.checked_add(dy as u16) != Some(at.y)
                || !params.drives_on_land(&spawn.hull)
            {
                return Err(invalid("unexpected ED3 assault placement"));
            }
            let parts: Vec<_> = spawn.parts.iter().flatten().cloned().collect();
            let profile = params.combat_with_shield(&spawn.hull, &parts, spawn.shield)?;
            if profile.weapon.is_none() || parts.iter().any(|key| params.kind(key).is_none()) {
                return Err(invalid("unsupported ED3 assault equipment"));
            }
            let vacant = world
                .shore_tiles(at, 1)
                .into_iter()
                .next()
                .ok_or_else(|| invalid("blocked ED3 assault placement"))?;
            let id = world.spawn(owner, vacant).map_err(install)?;
            world
                .set_initial_profile(id, profile, 100)
                .map_err(install)?;
            world
                .configure_aviation(id, None, params.air_weapon(&parts)?)
                .map_err(install)?;
            roster.push((
                id,
                owner,
                Appearance {
                    hull: spawn.hull,
                    parts: spawn.parts,
                },
            ));
        }
        let (repair_hp, repair_electronics) = params.building_repair("EDREPAIR2")?;
        if !params.is_builder(crate::parameters::ED_BUILDER)
            || ["EDUOH1", crate::parameters::ED_BUILDER, "EDUMM11"]
                .iter()
                .any(|hull| !params.drives_on_land(hull))
        {
            return Err(invalid("invalid ED3 support vehicle"));
        }
        let kit = Ed3Kit {
            allies,
            disabled,
            repair_hp,
            repair_electronics,
            repairer: params.combat_with_shield("EDUOH1", &["EDREPAIR2".to_owned()], 2)?,
            builder: params.combat_with_shield(crate::parameters::ED_BUILDER, &[], 2)?,
            truck: params.combat_with_shield("EDUMM11", &[], 0)?,
            wave: params.ed3_raiders()?.map(|r| r.combat),
        };
        Ok((Self::start_ed3(world, kit, points)?, roster))
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_ed3_placement_and_electronics() -> io::Result<()> {
        let dir = std::env::var_os("MOON_WD").unwrap();
        let data = Archive::open(std::path::Path::new(&dir))?;
        let (mission, land) = data.mission("!ds_edmission3")?;
        let params = data.parameters()?;
        let (game, roster) = Session::ed3_with_roster(land.clone(), &mission, &params, &data, 12)?;
        assert_eq!(roster.len(), 261);
        assert_eq!(game.world().units().filter(|u| u.is_aircraft()).count(), 6);
        assert_eq!(
            game.world()
                .units()
                .filter(|u| u.anti_air_damage().is_some())
                .count(),
            5
        );
        let w = game.world();
        assert_eq!(w.units().count(), roster.len());
        assert_eq!(w.units().filter(|u| w.disabled(u)).count(), 29);
        assert_eq!(w.units().filter(|u| w.ed3_allied(u)).count(), 3);
        assert_eq!(params.building_repair("EDREPAIR2")?, (25, 25));
        for (n, key) in [(10, "EDBBA"), (11, "EDBHQ"), (12, "EDBPP")] {
            let p = mission.point(n).unwrap();
            let u = w.unit_at(Pos { x: p.x, y: p.y }).unwrap();
            assert_eq!(u.player(), HUMAN);
            assert!(w.ed3_allied(u));
            assert_eq!(w.disabled(u), n == 12);
            assert_eq!(roster[(u.id().get() - 1) as usize].2.hull, key);
        }
        let spawns = &roster[roster.len() - 15..];
        for (i, (id, owner, appearance)) in spawns.iter().enumerate() {
            assert_eq!(*owner, if i < 10 { HUMAN } else { ENEMY });
            assert!(w.unit(*id).unwrap().weapon_damage().is_some());
            assert!(appearance.parts[2].is_some());
        }
        let save = game.save();
        assert_eq!(Session::restore(land, &save)?.save(), save);
        Ok(())
    }
}
