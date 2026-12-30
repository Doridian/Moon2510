//! ED5 keeps the two bases on distinct command sides. The player's
//! squad is created by the opening state, after the level objects.
use super::{
    Appearance, Land, Layer, Mission, Parameters, PlacementKind, Player, Pos, Roster, Session,
    World, invalid,
};
use crate::world::AirWeapon;
use crate::{archive::Archive, eco::startup, parameters::ED_BUILDER};
use std::io;

const ENEMY: u8 = 0;
const ED: u8 = 2;
const ALLY: u8 = 7;

impl Session {
    pub fn ed5(
        land: Land,
        mission: &Mission,
        params: &Parameters,
        data: &Archive,
        seed: u64,
    ) -> io::Result<Self> {
        Self::ed5_with_roster(land, mission, params, data, seed).map(|(session, _)| session)
    }

    pub fn ed5_with_roster(
        land: Land,
        mission: &Mission,
        params: &Parameters,
        data: &Archive,
        seed: u64,
    ) -> io::Result<(Self, Roster)> {
        mission.validate_land(&land)?;
        let mut points = [Pos { x: 0, y: 0 }; 25];
        for (i, at) in points.iter_mut().enumerate() {
            let p = mission
                .point(i as u32)
                .filter(|p| p.layer == Layer::Surface)
                .ok_or_else(|| invalid(format!("missing ED5 surface point {i}")))?;
            *at = Pos { x: p.x, y: p.y };
        }
        let script = data.script("ls_ed_m05")?;
        let report = startup::audit_with_assets(&script, mission, params, data)?;
        if report.unsupported.is_some()
            || report.wait != Some(1)
            || report.funding != [(ENEMY, 500_000), (ED, 10_000), (ALLY, 200_000)].into()
            || report.timers != [0; 8]
            || report.spawns.len() != 20
        {
            return Err(invalid("unexpected ED5 opening state"));
        }
        let mut world = World::for_script(land, seed);
        super::ed_landing(&mut world, params, &script, &report)?;
        let mut roster = Roster::new();
        let mut shape = super::structure_shapes(data, params);
        let mut hq = [None; 2];
        let setup = |e: crate::world::Error| invalid(e.to_string());
        for (kind, u) in mission.units_by_kind(|name| params.kind(name)) {
            if u.hp == 0 || u.at.layer != Layer::Surface {
                continue;
            }
            let owner = match u.player {
                ENEMY => Player(0),
                ALLY => Player(2),
                ED => return Err(invalid("unexpected preplaced ED5 player unit")),
                _ => continue,
            };
            let at = Pos {
                x: u.at.x,
                y: u.at.y,
            };
            let profile = params.placed_combat(u)?;
            let id = match kind {
                PlacementKind::Building => world.hostile_outpost(owner, at, false, shape(u)?),
                PlacementKind::Vehicle => world.spawn(owner, at),
            }
            .map_err(|e| invalid(format!("{} at {at:?}: {e}", u.entry)))?;
            world
                .set_initial_profile(id, profile, u.hp)
                .map_err(setup)?;
            if kind == PlacementKind::Vehicle {
                world
                    .configure_aviation(
                        id,
                        params.aircraft_rotor(&u.entry),
                        params.air_weapon(&u.parts)?,
                    )
                    .map_err(setup)?;
            }
            if u.entry.eq_ignore_ascii_case("EDBHQ")
                && (kind != PlacementKind::Building
                    || hq[usize::from(u.player == ALLY)].replace(id).is_some())
            {
                return Err(invalid("unexpected or duplicate ED5 headquarters"));
            }
            roster.push((
                id,
                owner,
                Appearance {
                    hull: u.entry.clone(),
                    parts: std::array::from_fn(|i| u.parts.get(i).cloned()),
                },
            ));
        }
        let [Some(enemy), Some(ally)] = hq else {
            return Err(invalid("missing ED5 headquarters"));
        };

        // The opening script issues ten pairs, one pair on each row from
        // point 7. Keep the original slots of both the gun and banner.
        for (i, spawn) in report.spawns.into_iter().enumerate() {
            let at = Pos {
                x: spawn.at.x,
                y: spawn.at.y,
            };
            let expected = if i % 2 == 0 {
                [Some("EDWMR3"), None, None, None]
            } else {
                [Some("EDWHC2"), None, Some("EDBANNER"), None]
            };
            if spawn.player != ED
                || spawn.at.layer != Layer::Surface
                || points[7].x.checked_add((i % 2) as u16) != Some(at.x)
                || points[7].y.checked_add((i / 2) as u16) != Some(at.y)
                || spawn.shield != 3
                || spawn.hull != "EDUHT3"
                || spawn.parts.each_ref().map(|s| s.as_deref()) != expected
            {
                return Err(invalid("unexpected ED5 opening formation"));
            }
            let parts: Vec<_> = spawn.parts.iter().flatten().cloned().collect();
            let profile = params.combat_with_shield(&spawn.hull, &parts, spawn.shield)?;
            if profile.weapon.is_none() {
                return Err(invalid("unsupported ED5 opening weapon"));
            }
            let id = world.spawn(Player(1), at).map_err(setup)?;
            world.set_initial_profile(id, profile, 100).map_err(setup)?;
            let gun = params.air_weapon(&parts)?;
            if gun
                != if i % 2 == 0 {
                    AirWeapon::Shared
                } else {
                    AirWeapon::None
                }
            {
                return Err(invalid("unexpected ED5 opening gun"));
            }
            world.configure_aviation(id, None, gun).map_err(setup)?;
            roster.push((
                id,
                Player(1),
                Appearance {
                    hull: spawn.hull,
                    parts: spawn.parts,
                },
            ));
        }
        if !params.is_builder(ED_BUILDER) || !params.drives_on_land(ED_BUILDER) {
            return Err(invalid("invalid ED5 constructor"));
        }
        let builder = params.combat_with_shield(ED_BUILDER, &[], 3)?;
        let wave = params.ed5_raiders()?;
        for i in [1, 3] {
            if params.aircraft_rotor(wave[i].hull) != Some(true)
                || params.air_weapon(&[wave[i].gun.into()])? != AirWeapon::Shared
            {
                return Err(invalid("ED5 requires dual-purpose rotorcraft"));
            }
        }
        let AirWeapon::Separate(launcher) =
            params.air_weapon(&[wave[2].gun.into(), "EDWSR3".into()])?
        else {
            return Err(invalid("missing ED5 heavy tank launcher"));
        };
        let profiles = wave.map(|r| r.combat);
        let session = Self::start_ed5(
            world,
            params.timed_ed_recipe()?,
            profiles,
            launcher,
            builder,
            [enemy, ally],
            points,
        )?;
        Ok((session, roster))
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_ed5_opens() -> io::Result<()> {
        let dir = std::env::var_os("MOON_WD").unwrap();
        let data = Archive::open(std::path::Path::new(&dir))?;
        let (mission, land) = data.mission("!ds_edmission5")?;
        let (game, roster) =
            Session::ed5_with_roster(land, &mission, &data.parameters()?, &data, 12)?;
        let w = game.world();
        assert_eq!(
            w.construction_cost(crate::world::Building::LandingZone),
            Some(500)
        );
        assert_eq!(roster.len(), 376);
        assert!(
            w.units()
                .map(|u| (u.id(), u.player()))
                .eq(roster.iter().map(|p| (p.0, p.1)))
        );
        for (slot, buildings, vehicles) in [(0, 258, 28), (1, 0, 20), (2, 61, 9)] {
            let owned = || w.units().filter(|u| u.player() == Player(slot));
            assert_eq!(
                owned().filter(|u| u.building().is_some()).count(),
                buildings
            );
            assert_eq!(owned().filter(|u| u.building().is_none()).count(), vehicles);
        }
        for (slot, support, aa) in [(0, 9, 2), (1, 0, 10), (2, 3, 0)] {
            let units = || w.units().filter(|u| u.player() == Player(slot));
            assert_eq!(units().filter(|u| u.is_aircraft()).count(), support);
            assert_eq!(
                units().filter(|u| u.anti_air_damage().is_some()).count(),
                aa
            );
        }
        let mut squad = w.units().filter(|u| u.player() == Player(1));
        assert!(squad.all(|u| u.weapon_damage().is_some()));
        let save = game.save();
        assert_eq!(save, Session::restore(w.land().clone(), &save)?.save());
        Ok(())
    }
}
