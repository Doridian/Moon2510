//! Golan’s surface base includes the upper half of the tunnel entrance.
use super::{
    Appearance, Land, Layer, Mission, Parameters, PlacementKind, Player, Pos, Roster, Session,
    World, invalid,
};
use crate::world::AirWeapon;
use crate::{archive::Archive, eco::ucs8, parameters::UCS_BUILDER};
use std::io;

const UCS: u8 = 1;
const HUMAN: Player = Player(1);

impl Session {
    pub fn ucs8(
        land: Land,
        mission: &Mission,
        params: &Parameters,
        data: &Archive,
        seed: u64,
    ) -> io::Result<Self> {
        Self::ucs8_with_roster(land, mission, params, data, seed).map(|(game, _)| game)
    }

    pub fn ucs8_with_roster(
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
                .ok_or_else(|| invalid(format!("missing UCS8 surface point {n}")))
        };

        let mut points = [Pos { x: 0, y: 0 }; 20];
        for (i, p) in points[..17].iter_mut().enumerate() {
            *p = point(i as u32)?;
        }
        let start = mission
            .starts()
            .iter()
            .find(|s| s.slot == UCS)
            .ok_or_else(|| invalid("missing UCS8 start"))?;
        points[17] = Pos {
            x: start.x,
            y: start.y,
        };
        for i in 0..2 {
            points[18 + i] = if mission.point(21 + i as u32).is_some() {
                point(21 + i as u32)?
            } else {
                Pos {
                    x: mission.width() / 2,
                    y: mission.height() / 2,
                }
            };
        }
        let report = ucs8::opening(&data.script("ls_ucs_m08")?, mission, params, data)?;
        if report.funding != [(1, 20000), (3, 150000), (5, 9999999)].into() {
            return Err(invalid("unexpected UCS8 funding"));
        }
        let (world, roster) = alliance(
            land,
            mission,
            params,
            data,
            seed,
            &report.spawns[0],
            Alliance::Lc(points[9]),
        )?;
        let [a, b, c, d] = raiders(params)?;
        let launcher = launcher(params)?;
        let make = |hull: &str, parts: &[&str], level| {
            let parts = parts.iter().map(|p| p.to_string()).collect::<Vec<_>>();
            if params.aircraft_rotor(hull).is_some()
                || params.air_weapon(&parts)? != AirWeapon::None
            {
                return Err(invalid("unexpected UCS8 opening armament"));
            }
            params.combat_with_shield(hull, &parts, level)
        };
        let profiles = [
            make("LCUHERO", &["LCWHC1"], 3)?,
            make("LCUCU3", &["LCWHL2", "LCWHS2", "LCBANNER"], 3)?,
            make("UCSUHL3", &["UCSWBHC2", "UCSBANNER"], 1)?,
            a,
            b,
            c,
            d,
        ];
        let mut kit = params.conquest_kit()?;
        kit.vehicle = params.ucs5_guard()?;
        let game = Self::start_ucs8(world, kit, profiles, points, launcher)?;
        Ok((game, roster))
    }
}

#[derive(Clone, Copy, PartialEq, Eq)]
pub(super) enum Alliance {
    Lc(Pos),
    Ed,
    Both,
}
pub(super) fn alliance(
    land: Land,
    mission: &Mission,
    params: &Parameters,
    data: &Archive,
    seed: u64,
    pc: &crate::eco::startup::Spawn,
    allies: Alliance,
) -> io::Result<(World, Roster)> {
    let entrance = match allies {
        Alliance::Lc(at) => Some(at),
        _ => None,
    };
    let mut world = World::new(land, seed);
    let mut shape = super::structure_shapes(data, params);
    let mut roster = Roster::new();
    let mut builder = None;
    let mut gate = [false; 2];
    let setup = |e: crate::world::Error| invalid(e.to_string());
    for (kind, u) in mission.units_by_kind(|key| params.kind(key)) {
        if u.hp == 0 {
            continue;
        }
        let at = Pos {
            x: u.at.x,
            y: u.at.y,
        };
        if u.player == 5 && kind == PlacementKind::Building && Some(at) == entrance {
            let i = match (u.entry.as_str(), u.at.layer) {
                ("UCSBEN1", Layer::Surface) => 0,
                ("UCSBEN2", Layer::Tunnel) => 1,
                _ => return Err(invalid("unexpected Golan gate half")),
            };
            if std::mem::replace(&mut gate[i], true) {
                return Err(invalid("duplicate Golan gate half"));
            }
            if i == 1 {
                continue;
            }
        }
        let owner = match (u.player, u.at.layer) {
            (1, Layer::Surface) => HUMAN,
            (5, Layer::Surface) => Player(0),
            (3, Layer::Surface) if allies == Alliance::Both => Player(3),
            (3, Layer::Surface) if entrance.is_some() => Player(2),
            (2, Layer::Surface) if entrance.is_none() => Player(2),
            _ => return Err(invalid("unexpected Golan placement")),
        };
        let design = Appearance {
            hull: u.entry.clone(),
            parts: std::array::from_fn(|i| u.parts.get(i).cloned()),
        };
        let combat = params.placed_combat(u)?;

        let id = match (u.player, kind) {
            (UCS, PlacementKind::Vehicle)
                if u.entry == UCS_BUILDER && combat.weapon.is_none() && builder.is_none() =>
            {
                builder = Some((at, design, combat, u.hp));
                continue;
            }

            (UCS, PlacementKind::Building)
                if allies == Alliance::Both && matches!(u.entry.as_str(), "UCSBFA" | "UCSBPP") =>
            {
                use crate::world::Building;
                world.ucs7_facility(
                    at,
                    if u.entry == "UCSBFA" {
                        Building::Factory
                    } else {
                        Building::PowerPlant
                    },
                    combat,
                    shape(u)?,
                )
            }
            (_, PlacementKind::Building) => world.hostile_outpost(owner, at, false, shape(u)?),
            (_, PlacementKind::Vehicle) => world.spawn(owner, at),
        }
        .map_err(setup)?;
        world.set_initial_profile(id, combat, u.hp).map_err(setup)?;
        if entrance.is_some() && kind == PlacementKind::Vehicle {
            world
                .configure_aviation(
                    id,
                    params.aircraft_rotor(&u.entry),
                    params.air_weapon(&u.parts)?,
                )
                .map_err(setup)?;
        }
        roster.push((id, owner, design));
    }

    if entrance.is_some() && !gate.into_iter().all(|b| b) {
        return Err(invalid("missing Golan paired entrance"));
    }

    if pc.at.layer != Layer::Surface || pc.parts[0].as_deref() != Some("UCSWDHP2") || pc.shield != 3
    {
        return Err(invalid("unexpected Golan commander"));
    }
    let spot = Pos {
        x: pc.at.x,
        y: pc.at.y,
    };
    let id = world.spawn(HUMAN, spot).map_err(setup)?;
    let combat = params.combat_with_shield(
        &pc.hull,
        &pc.parts.iter().flatten().cloned().collect::<Vec<_>>(),
        pc.shield,
    )?;
    world.set_initial_profile(id, combat, 100).map_err(setup)?;
    roster.push((
        id,
        HUMAN,
        Appearance {
            hull: pc.hull.clone(),
            parts: pc.parts.clone(),
        },
    ));
    let (at, design, combat, hp) = builder.ok_or_else(|| invalid("missing Golan constructor"))?;
    let id = world.spawn(HUMAN, at).map_err(setup)?;
    world.set_initial_profile(id, combat, hp).map_err(setup)?;
    roster.push((id, HUMAN, design));

    Ok((world, roster))
}
pub(super) fn launcher(params: &Parameters) -> io::Result<crate::world::Weapon> {
    let AirWeapon::Separate(launcher) =
        params.air_weapon(&["UCSWBHC2".into(), "UCSWSSR3".into(), "UCSBANNER".into()])?
    else {
        return Err(invalid("missing Golan rebel launcher"));
    };
    if params.air_weapon(&["UCSWBHG2".into(), "UCSWSSR3".into(), "UCSWSH3".into()])?
        != AirWeapon::Separate(launcher)
        || params.air_weapon(&["UCSWBHP3".into(), "UCSBANNER".into(), "UCSWSH3".into()])?
            != AirWeapon::None
    {
        return Err(invalid("unexpected Golan rebel launcher"));
    }
    Ok(launcher)
}

pub(super) fn raiders(params: &Parameters) -> io::Result<[crate::world::Combat; 4]> {
    let make = |hull: &str, parts: &[&str], level| {
        params.combat_with_shield(
            hull,
            &parts.iter().map(|p| p.to_string()).collect::<Vec<_>>(),
            level,
        )
    };
    Ok([
        make("UCSUBL2", &["UCSWBHP3", "UCSBANNER", "UCSBANNER"], 3)?,
        make("UCSUBL2", &["UCSWBHP3", "UCSBANNER", "UCSWSH3"], 3)?,
        make("UCSUBL2", &["UCSWBHC2", "UCSWSSR3", "UCSBANNER"], 3)?,
        make("UCSUBL2", &["UCSWBHG2", "UCSWSSR3", "UCSWSH3"], 3)?,
    ])
}
#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_ucs8_commanders() -> io::Result<()> {
        let dir = std::env::var_os("MOON_WD").unwrap();
        let data = Archive::open(std::path::Path::new(&dir))?;
        let (mission, land) = data.mission("!ds_ucsmission8")?;
        let (game, roster) =
            Session::ucs8_with_roster(land, &mission, &data.parameters()?, &data, 12)?;
        let w = game.world();
        assert_eq!(roster.len(), 471);
        assert!(w.units().map(|u| u.id()).eq(roster.iter().map(|r| r.0)));
        assert!(w.units().last().unwrap().is_builder());
        assert_eq!(w.conquest_counts(HUMAN), (13, 0));
        assert_eq!(w.conquest_counts(Player(0)), (62, 257));
        assert_eq!(w.conquest_counts(Player(2)), (7, 132));
        let bytes = game.save();
        assert_eq!(Session::restore(w.land().clone(), &bytes)?.save(), bytes);
        Ok(())
    }
}
