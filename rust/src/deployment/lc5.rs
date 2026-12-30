//! DS LC slot four. Slot zero shares ownership with scenery and contains
//! the live neutral force. Resolve object classes before mapping owners.
use super::{
    Appearance, Combat, Land, Layer, Mission, Parameters, PlacementKind, Player, Pos, Roster,
    Session, World, invalid, structure_shapes,
};
use crate::{archive::Archive, eco::startup};
use std::io;

const UCS: Player = Player(0);
const LC: Player = Player(1);

const NEUTRAL: Player = Player(2);

fn points(m: &Mission) -> io::Result<[Pos; 12]> {
    let mut points = [Pos {
        x: m.width() / 2,
        y: m.height() / 2,
    }; 12];
    for i in (0..=6).chain([10, 11]) {
        let p = m
            .point(i)
            .filter(|p| p.layer == Layer::Surface)
            .ok_or_else(|| invalid(format!("missing LC5 point {i}")))?;
        points[i as usize] = Pos { x: p.x, y: p.y };
    }
    let start = m
        .starts()
        .iter()
        .find(|s| s.slot == 3)
        .ok_or_else(|| invalid("missing LC5 start"))?;
    points[7] = Pos {
        x: start.x,
        y: start.y,
    };
    Ok(points)
}

fn profiles(p: &Parameters) -> io::Result<[Combat; 9]> {
    if p.aircraft_rotor("UCSUA31") != Some(false)
        || p.air_weapon(&["UCSWAPB2".into()])? != crate::world::AirWeapon::None
    {
        return Err(invalid("unexpected LC5 bomber loadout"));
    }
    let banner = p.combat_with_shield("UCSUHL3", &["UCSWBHP3".into(), "UCSBANNER".into()], 0)?;
    Ok([
        p.combat_with_shield("LCUCR1", &["LCWHL2".into(), "LCWSL2".into()], 0)?,
        p.combat_with_shield("LCUCR1", &["LCWHL2".into(), "LCBANNER".into()], 0)?,
        p.combat_with_shield("UCSUHL3", &["UCSWBHP3".into(), "UCSWSSP1".into()], 0)?,
        banner,
        p.combat_with_shield("UCSUHL3", &["UCSWBHP3".into(), "UCSWSSP2".into()], 0)?,
        p.combat_with_shield("UCSUA31", &["UCSWAPB2".into()], 0)?,
        banner,
        p.combat_with_shield(
            "UCSUBL2",
            &["UCSWBHP3".into(), "UCSWSSP2".into(), "UCSWSSP2".into()],
            0,
        )?,
        p.combat_with_shield(
            "UCSUBL2",
            &["UCSWBHP3".into(), "UCSWSSP2".into(), "UCSBANNER".into()],
            0,
        )?,
    ])
}
impl Session {
    pub fn lc5(
        land: Land,
        mission: &Mission,
        params: &Parameters,
        data: &Archive,
        seed: u64,
    ) -> io::Result<Self> {
        Self::lc5_with_roster(land, mission, params, data, seed).map(|(game, _)| game)
    }

    pub fn lc5_with_roster(
        land: Land,
        mission: &Mission,
        params: &Parameters,
        data: &Archive,
        seed: u64,
    ) -> io::Result<(Self, Roster)> {
        mission.validate_land(&land)?;
        let points = points(mission)?;
        let report =
            startup::audit_with_assets(&data.script("ds_lc_m0501")?, mission, params, data)?;
        if report.unsupported.is_some()
            || report.wait != Some(2)
            || report.funding != [(0, 40000), (1, 80000), (3, 5000)].into()
            || !report.spawns.is_empty()
            || report.timers != [0; 8]
        {
            return Err(invalid("unexpected LC5 opening state"));
        }

        let mut world = World::for_script(land, seed);
        let mut roster = Roster::new();
        let mut shape = structure_shapes(data, params);

        for (kind, u) in mission.units_by_kind(|key| params.kind(key)) {
            if u.hp == 0 {
                continue;
            }
            let player = match (u.player, u.at.layer) {
                (1, Layer::Surface) => UCS,
                (0, Layer::Surface) => NEUTRAL,
                (3, Layer::Surface) => LC,
                _ => return Err(invalid("unexpected LC5 placement")),
            };
            let at = Pos {
                x: u.at.x,
                y: u.at.y,
            };
            let setup = |e: crate::world::Error| invalid(format!("LC5 {} at {at:?}: {e}", u.entry));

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

        Ok((Self::start_lc5(world, points, profiles(params)?)?, roster))
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_lc5_neutral_army_and_arrivals() -> io::Result<()> {
        let data = Archive::open(std::path::Path::new(&std::env::var_os("MOON_WD").unwrap()))?;
        let params = data.parameters()?;
        let (mission, land) = data.mission("!ds_lcmission5")?;
        let (game, roster) = Session::lc5_with_roster(land, &mission, &params, &data, 12)?;
        let w = game.world();
        assert_eq!(w.conquest_counts(NEUTRAL), (20, 37));
        assert_eq!(w.conquest_counts(UCS), (30, 81));
        assert_eq!(w.conquest_counts(LC), (1, 0));
        assert!(
            w.units()
                .map(|u| (u.id(), u.player()))
                .eq(roster.iter().map(|(id, p, _)| (*id, *p)))
        );
        assert_eq!(w.lc5_point(7), Some(Pos { x: 76, y: 124 }));
        let observer = w.units().find(|u| u.player() == LC).unwrap();
        assert!(observer.weapon_damage().is_none());
        assert!(observer.is_aircraft());
        for (side, planes, guns) in [(LC, 1, 0), (UCS, 4, 7), (NEUTRAL, 3, 6)] {
            let units = || w.units().filter(|u| u.player() == side);
            assert_eq!(units().filter(|u| u.is_aircraft()).count(), planes);
            assert_eq!(
                units().filter(|u| u.anti_air_damage().is_some()).count(),
                guns
            );
            for u in units().filter(|u| u.anti_air_damage().is_some()) {
                assert_eq!(u.weapon_damage(), u.anti_air_damage());
                assert_eq!(u.reload_ticks(), u.anti_air_reload().unwrap());
            }
        }
        assert_eq!(w.lc5_arrival(observer), None);
        assert!(profiles(&params)?.iter().all(|p| p.weapon.is_some()));
        let bytes = game.save();
        assert_eq!(Session::restore(w.land().clone(), &bytes)?.save(), bytes);
        Ok(())
    }
}
