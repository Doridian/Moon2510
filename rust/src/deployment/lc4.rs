//! DS LC slot three. Keep the opening armies separate until the scripted
//! strikes. The LC landing zone and UCS headquarters are mission landmarks.
use super::{
    Appearance, Combat, Land, Layer, Mission, Parameters, PlacementKind, Player, Pos, Roster,
    Session, World, invalid, structure_shapes,
};
use crate::{archive::Archive, eco::startup};
use std::io;

const UCS: Player = Player(0);
const LC: Player = Player(1);
const ED: Player = Player(2);

fn points(mission: &Mission) -> io::Result<[Pos; 14]> {
    let mut result = [Pos { x: 0, y: 0 }; 14];
    for (i, at) in result[..12].iter_mut().enumerate() {
        let p = mission
            .point(i as u32)
            .filter(|p| p.layer == Layer::Surface)
            .ok_or_else(|| invalid(format!("missing LC4 surface point {i}")))?;
        *at = Pos { x: p.x, y: p.y };
    }
    // The two KillArea centres come from player starts, not GetPointX/Y.
    for (at, slot) in result[12..].iter_mut().zip([2, 3]) {
        let start = mission
            .starts()
            .iter()
            .find(|s| s.slot == slot)
            .ok_or_else(|| invalid(format!("missing LC4 start {slot}")))?;
        *at = Pos {
            x: start.x,
            y: start.y,
        };
    }
    Ok(result)
}

fn profiles(params: &Parameters) -> io::Result<[Combat; 8]> {
    // Repair/capture attachments are unarmed. The general combat reader
    // tolerates unknown equipment, so check the specialist mount here.
    if params.kind("LCSBC1") != Some(0x202) {
        return Err(invalid("missing LC4 capture mount"));
    }
    if params.aircraft_rotor("UCSUA32") != Some(false)
        || params.air_weapon(&["UCSWAPB2".into()])? != crate::world::AirWeapon::None
    {
        return Err(invalid("unexpected LC4 bomber loadout"));
    }
    for key in ["LCWCH2", "LCWSR3"] {
        if params.air_weapon(&[key.into()])? != crate::world::AirWeapon::Shared {
            return Err(invalid("expected dual-purpose LC4 relief gun"));
        }
    }
    Ok([
        params.combat_with_shield("UCSUA32", &["UCSWAPB2".into()], 0)?,
        params.combat_with_shield("UCSUA32", &["UCSWAPB2".into()], 1)?,
        params.combat_with_shield("UCSUHL3", &["UCSWBHP3".into(), "UCSWSSP1".into()], 1)?,
        params.combat_with_shield("UCSUHL3", &["UCSWBHP3".into(), "UCSBANNER".into()], 1)?,
        params.combat_with_shield("UCSUHL3", &["UCSWBHC2".into()], 2)?,
        // Relief represents a home-base delivery. These are not ECO spawns.
        params.combat("LCULU3", &["LCWCH2".into()])?,
        params.combat("LCULU3", &["LCWSR3".into()])?,
        params.combat("LCULU1", &["LCSBC1".into()])?,
    ])
}

impl Session {
    pub fn lc4(
        land: Land,
        mission: &Mission,
        params: &Parameters,
        data: &Archive,
        seed: u64,
    ) -> io::Result<Self> {
        Self::lc4_with_roster(land, mission, params, data, seed).map(|(game, _)| game)
    }

    pub fn lc4_with_roster(
        land: Land,
        mission: &Mission,
        params: &Parameters,
        data: &Archive,
        seed: u64,
    ) -> io::Result<(Self, Roster)> {
        mission.validate_land(&land)?;
        let points = points(mission)?;
        let report =
            startup::audit_with_assets(&data.script("ds_lc_m0401")?, mission, params, data)?;
        if report.unsupported.is_some()
            || report.wait != Some(1)
            || report.funding != [(1, 4000), (3, 2000)].into()
            || !report.spawns.is_empty()
            || report.timers != [0; 8]
        {
            return Err(invalid("unexpected LC4 opening state"));
        }

        let mut world = World::for_script(land, seed);
        let mut roster = Roster::new();
        let mut shape = structure_shapes(data, params);
        for u in mission
            .placements()
            .iter()
            .filter(|u| u.hp > 0 && u.player != 0)
        {
            let player = match (u.player, u.at.layer) {
                (1, Layer::Surface) => UCS,
                (2, Layer::Surface) => ED,
                (3, Layer::Surface) => LC,
                _ => return Err(invalid("unexpected LC4 placement")),
            };
            let at = Pos {
                x: u.at.x,
                y: u.at.y,
            };
            let setup = |e: crate::world::Error| invalid(format!("LC4 {} at {at:?}: {e}", u.entry));
            let kind = params
                .kind(&u.entry)
                .and_then(PlacementKind::from_parameter_kind)
                .ok_or_else(|| invalid("unknown LC4 object"))?;
            let id = match kind {
                PlacementKind::Vehicle => world.spawn(player, at),
                PlacementKind::Building => world.hostile_outpost(player, at, false, shape(u)?),
            }
            .map_err(setup)?;
            world
                .set_initial_profile(id, params.placed_combat(u)?, u.hp)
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
            roster.push((
                id,
                player,
                Appearance {
                    hull: u.entry.clone(),
                    parts: std::array::from_fn(|i| u.parts.get(i).cloned()),
                },
            ));
        }

        // Several targets are offsets from the anchor. Match GetUnit using
        // the rotated footprint so the opening cannot silently skip a base.
        for (i, player, landmark) in [
            (1, ED, None),
            (2, ED, None),
            (3, ED, None),
            (5, LC, None),
            (6, LC, None),
            (7, LC, None),
            (8, UCS, Some("UCSBHQ")),
            (10, LC, Some("LCBLZ")),
        ] {
            let target = world
                .unit_at(points[i])
                .filter(|u| u.is_outpost() && u.player() == player)
                .ok_or_else(|| invalid(format!("missing LC4 target at point {i}")))?;
            if let Some(name) = landmark
                && !roster
                    .iter()
                    .any(|(id, _, a)| *id == target.id() && a.hull.eq_ignore_ascii_case(name))
            {
                return Err(invalid(format!("unexpected LC4 landmark at point {i}")));
            }
        }
        Ok((Self::start_lc4(world, points, profiles(params)?)?, roster))
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_lc4_armies_and_arrivals() -> io::Result<()> {
        let data = Archive::open(std::path::Path::new(&std::env::var_os("MOON_WD").unwrap()))?;
        let params = data.parameters()?;
        let (mission, land) = data.mission("!ds_lcmission4")?;
        let points = points(&mission)?;
        let (game, roster) = Session::lc4_with_roster(land, &mission, &params, &data, 12)?;
        let world = game.world();
        assert_eq!(world.conquest_counts(UCS), (42, 66));
        let planes = world
            .units()
            .filter(|u| u.is_aircraft())
            .collect::<Vec<_>>();
        assert_eq!(planes.len(), 4);
        for u in planes {
            assert_eq!(u.player(), UCS);
            assert!(u.weapon_damage().is_none());
            assert!(!u.airborne());
            assert!(
                roster
                    .iter()
                    .any(|(id, _, a)| *id == u.id() && a.hull == "UCSUAS1")
            );
        }
        assert!(world.units().all(|u| u.anti_air_damage().is_none()));
        assert_eq!(world.conquest_counts(ED), (23, 43));
        assert_eq!(world.conquest_counts(LC), (0, 42));
        assert!(
            world
                .units()
                .map(|u| (u.id(), u.player()))
                .eq(roster.iter().map(|(id, player, _)| (*id, *player)))
        );
        for n in [2, 3, 5, 7] {
            assert_ne!(world.unit_at(points[n]).unwrap().pos(), points[n]);
        }
        assert!(!world.standable(points[9]));
        assert_eq!(points[12], Pos { x: 54, y: 57 });
        assert_eq!(points[13], Pos { x: 154, y: 130 });

        let profiles = profiles(&params)?;
        let bomb = profiles[0].weapon.unwrap();
        assert_eq!(
            (bomb.damage, bomb.range.tiles(), bomb.harm, bomb.delay),
            (1000, 1, 5, 50)
        );
        assert_eq!(profiles[1].weapon, Some(bomb));
        assert!(profiles[..7].iter().all(|p| p.weapon.is_some()));
        assert!(profiles[7].weapon.is_none());
        let bytes = world.snapshot();
        assert_eq!(
            World::restore(world.land().clone(), &bytes)
                .unwrap()
                .snapshot(),
            bytes
        );
        Ok(())
    }
}
