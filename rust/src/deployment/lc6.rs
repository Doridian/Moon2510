//! DS LC slot five. The neutral radar starts at the mission script spawn.
use super::{
    Appearance, Combat, Land, Layer, Mission, Parameters, PlacementKind, Player, Pos, Roster,
    Session, World, invalid, structure_shapes,
};
use crate::{archive::Archive, eco::startup};
use std::io;

const UCS: Player = Player(0);
const LC: Player = Player(1);
const NEUTRAL: Player = Player(2);

fn points(m: &Mission) -> io::Result<[Pos; 8]> {
    let mut points = [Pos { x: 0, y: 0 }; 8];
    for (point, i) in points.iter_mut().zip([0, 1, 2, 3, 29, 30, 31, 32]) {
        let p = m
            .point(i)
            .filter(|p| p.layer == Layer::Surface)
            .ok_or_else(|| invalid(format!("missing LC6 point {i}")))?;
        *point = Pos { x: p.x, y: p.y };
    }
    Ok(points)
}

fn profiles(p: &Parameters) -> io::Result<[Combat; 7]> {
    let heavy = |weapon: &str, part: &str, shield| {
        p.combat_with_shield("UCSUHL3", &[weapon.into(), part.into()], shield)
    };
    let gun = p.combat_with_shield("UCSUHL3", &["UCSWBHG2".into()], 2)?;
    Ok([
        heavy("UCSWBHP3", "UCSWSSP1", 0)?,
        heavy("UCSWBHC2", "UCSBANNER", 2)?,
        heavy("UCSWBHC2", "UCSWSH1", 2)?,
        gun,
        heavy("UCSWBHP3", "UCSBANNER", 2)?,
        heavy("UCSWBHP3", "UCSWSH1", 2)?,
        gun,
    ])
}

impl Session {
    pub fn lc6(
        land: Land,
        mission: &Mission,
        params: &Parameters,
        data: &Archive,
        seed: u64,
    ) -> io::Result<Self> {
        Self::lc6_with_roster(land, mission, params, data, seed).map(|(game, _)| game)
    }

    pub fn lc6_with_roster(
        land: Land,
        mission: &Mission,
        params: &Parameters,
        data: &Archive,
        seed: u64,
    ) -> io::Result<(Self, Roster)> {
        mission.validate_land(&land)?;
        let points = points(mission)?;
        let report =
            startup::audit_with_assets(&data.script("ds_lc_m0601")?, mission, params, data)?;
        if report.unsupported.is_some()
            || report.wait != Some(1)
            || report.funding != [(1, 40000), (3, 10000)].into()
            || report.timers != [0; 8]
        {
            return Err(invalid("unexpected LC6 opening state"));
        }

        let mut world = World::for_script(land, seed);
        let mut roster = Roster::new();
        let mut hq = None;
        let mut shape = structure_shapes(data, params);

        for (kind, u) in mission.units_by_kind(|key| params.kind(key)) {
            if u.hp == 0 {
                continue;
            }
            let player = match (u.player, u.at.layer) {
                (1, Layer::Surface) => UCS,
                (3, Layer::Surface) => LC,
                _ => return Err(invalid("unexpected LC6 placement")),
            };
            let at = Pos {
                x: u.at.x,
                y: u.at.y,
            };
            let setup = |e: crate::world::Error| invalid(format!("LC6 {} at {at:?}: {e}", u.entry));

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
            if player == LC && u.entry.eq_ignore_ascii_case("LCBHQ") && hq.replace(id).is_some() {
                return Err(invalid("duplicate LC6 headquarters"));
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

        let hq = hq
            .filter(|&id| {
                world
                    .unit_at(points[7])
                    .is_some_and(|u| u.id() == id && u.is_outpost())
            })
            .ok_or_else(|| invalid("missing LC6 headquarters"))?;
        let [radar] = report.spawns.as_slice() else {
            return Err(invalid("unexpected LC6 deployment"));
        };
        if radar.player != 0
            || radar.at.layer != Layer::Surface
            || radar.hull != "UCSUCS"
            || radar.parts != [Some("UCSRADAR1".into()), None, None, None]
            || radar.shield != -1
            || !mission
                .starts()
                .iter()
                .any(|s| s.slot == 0 && (s.x, s.y) == (radar.at.x, radar.at.y))
        {
            return Err(invalid("unexpected LC6 radar"));
        }
        let combat = params.combat_with_shield(&radar.hull, &["UCSRADAR1".into()], radar.shield)?;
        let target = world
            .spawn(
                NEUTRAL,
                Pos {
                    x: radar.at.x,
                    y: radar.at.y,
                },
            )
            .map_err(|_| invalid("bad LC6 radar spawn"))?;
        world
            .set_initial_profile(target, combat, 100)
            .map_err(|_| invalid("invalid LC6 radar profile"))?;
        roster.push((
            target,
            NEUTRAL,
            Appearance {
                hull: radar.hull.clone(),
                parts: radar.parts.clone(),
            },
        ));
        Ok((
            Self::start_lc6(world, points, profiles(params)?, target, hq)?,
            roster,
        ))
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_lc6_radar_and_arrivals() -> io::Result<()> {
        let data = Archive::open(std::path::Path::new(&std::env::var_os("MOON_WD").unwrap()))?;
        let params = data.parameters()?;
        let (mission, land) = data.mission("!ds_lcmission6")?;
        let (game, roster) = Session::lc6_with_roster(land, &mission, &params, &data, 12)?;
        let w = game.world();
        assert_eq!(w.conquest_counts(NEUTRAL), (1, 0));
        assert_eq!(w.conquest_counts(UCS), (51, 291));
        assert_eq!(w.conquest_counts(LC), (11, 5));
        assert!(
            w.units()
                .map(|u| (u.id(), u.player()))
                .eq(roster.iter().map(|(id, p, _)| (*id, *p)))
        );
        for (side, planes, dual, flak) in [(UCS, 12, 9, 17), (LC, 1, 3, 0)] {
            let units = || w.units().filter(|u| u.player() == side);
            assert_eq!(units().filter(|u| u.is_aircraft()).count(), planes);
            let aa = || units().filter(|u| u.anti_air_damage().is_some());
            assert_eq!(aa().filter(|u| u.can_attack_ground()).count(), dual);
            assert_eq!(aa().filter(|u| !u.can_attack_ground()).count(), flak);
        }
        // The guard and both branches of the scripted wave are ground-only.
        for gun in ["UCSWBHP3", "UCSWSSP1", "UCSWBHC2", "UCSWSH1", "UCSWBHG2"] {
            assert_eq!(
                params.air_weapon(&[gun.into()])?,
                crate::world::AirWeapon::None
            );
        }
        let radar = w.unit(w.lc6_target().unwrap()).unwrap();
        assert_eq!(radar.id(), roster.last().unwrap().0);
        assert!(radar.weapon_damage().is_none());
        assert_eq!(
            w.lc6_hq(),
            w.unit_at(w.lc6_point(32).unwrap()).map(|u| u.id())
        );
        assert!(profiles(&params)?.iter().all(|p| p.weapon.is_some()));
        let bytes = game.save();
        assert_eq!(Session::restore(w.land().clone(), &bytes)?.save(), bytes);
        Ok(())
    }
}
