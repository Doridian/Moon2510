//! LS UCS slot seven. The constructor is the final initial ID.
//! Only the placed airfield, power plants and factories produce.
use super::{
    Appearance, Land, Layer, Mission, Parameters, PlacementKind, Player, Pos, Roster, Session,
    World, invalid,
};
use crate::world::AirWeapon;
use crate::{archive::Archive, eco::ucs7, parameters::UCS_BUILDER, world::Building};
use std::io;

const UCS: u8 = 1;
const HUMAN: Player = Player(1);

impl Session {
    pub fn ucs7(
        land: Land,
        mission: &Mission,
        params: &Parameters,
        data: &Archive,
        seed: u64,
    ) -> io::Result<Self> {
        Self::ucs7_with_roster(land, mission, params, data, seed).map(|(game, _)| game)
    }

    pub fn ucs7_with_roster(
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
                .ok_or_else(|| invalid(format!("missing UCS7 surface point {n}")))
        };

        let mut points = [Pos { x: 0, y: 0 }; 8];
        for (n, p) in points.iter_mut().enumerate() {
            *p = point(n as u32)?;
        }
        let mut starts = [Pos { x: 0, y: 0 }; 3];
        for (slot, p) in (1..=3).zip(&mut starts) {
            let start = mission
                .starts()
                .iter()
                .find(|s| s.slot == slot)
                .ok_or_else(|| invalid("missing UCS7 start"))?;
            *p = Pos {
                x: start.x,
                y: start.y,
            };
        }
        let script = data.script("ls_ucs_m07")?;
        let report = ucs7::opening(&script, mission, params, data)?;
        if report.building_enabled(&script, UCS, crate::parameters::UCS7_HARBOR)? != Some(true) {
            return Err(invalid("UCS7 harbor not enabled"));
        }
        if report.funding != [(1, 5000), (2, 100000), (3, 100000)].into() {
            return Err(invalid("unexpected UCS7 funding"));
        }
        let mut world = World::for_script(land, seed);
        let mut shape = super::structure_shapes(data, params);
        let mut roster = Roster::new();
        let mut builder = None;
        let mut pad = None;
        let mut facilities = [0usize; 3];
        let setup = |e: crate::world::Error| invalid(e.to_string());
        for (kind, u) in mission.units_by_kind(|key| params.kind(key)) {
            if u.hp == 0 {
                continue;
            }
            let owner = match (u.player, u.at.layer) {
                (UCS, Layer::Surface) => HUMAN,
                (2, Layer::Surface) => Player(0),
                (3, Layer::Surface) => Player(2),
                _ => return Err(invalid("unexpected UCS7 placement")),
            };
            let at = Pos {
                x: u.at.x,
                y: u.at.y,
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
                    if matches!(u.entry.as_str(), "UCSBFA" | "UCSBPP" | "UCSBAB") =>
                {
                    if u.hp != 100 {
                        return Err(invalid("damaged UCS7 facility"));
                    }
                    let (slot, kind) = match u.entry.as_str() {
                        "UCSBFA" => (0, Building::Factory),
                        "UCSBPP" => (1, Building::PowerPlant),
                        _ => (2, Building::Base),
                    };
                    facilities[slot] += 1;
                    let id = world
                        .ucs7_facility(at, kind, combat, shape(u)?)
                        .map_err(setup)?;
                    roster.push((id, owner, design));
                    continue;
                }
                (_, PlacementKind::Building) => world.ucs7_outpost(owner, at, shape(u)?),
                (_, PlacementKind::Vehicle) if combat.weapon.is_none() => world.spawn(owner, at),
                _ => return Err(invalid(format!("unexpected UCS7 object {}", u.entry))),
            }
            .map_err(setup)?;
            if owner == HUMAN
                && u.entry.eq_ignore_ascii_case("UCSBLZ")
                && (pad.replace(id).is_some()
                    || u.hp != 100
                    || params.disabled_excess(&u.entry, u.electronics)? != 0)
            {
                return Err(invalid("expected one intact UCS7 landing zone"));
            }
            world.set_initial_profile(id, combat, u.hp).map_err(setup)?;
            if kind == PlacementKind::Vehicle {
                if params.air_weapon(&u.parts)? != AirWeapon::None {
                    return Err(invalid("unexpected UCS7 placed weapon"));
                }
                world
                    .configure_aviation(id, params.aircraft_rotor(&u.entry), AirWeapon::None)
                    .map_err(setup)?;
            }
            roster.push((id, owner, design));
        }

        if facilities != [3, 4, 1] {
            return Err(invalid("unexpected UCS7 facilities"));
        }
        let (at, design, combat, hp) =
            builder.ok_or_else(|| invalid("missing UCS7 constructor"))?;
        let id = world.spawn(HUMAN, at).map_err(setup)?;
        world.set_initial_profile(id, combat, hp).map_err(setup)?;
        roster.push((id, HUMAN, design));
        let make = |hull: &str, parts: &[&str], air: AirWeapon| {
            let parts = parts.iter().map(|s| (*s).to_owned()).collect::<Vec<_>>();
            if params.aircraft_rotor(hull).is_some() || params.air_weapon(&parts)? != air {
                return Err(invalid("unexpected UCS7 reinforcement armament"));
            }
            params.combat_with_shield(hull, &parts, 2)
        };
        let profiles = [
            make(
                "LCUCU3",
                &["LCWHL2", "LCWHL2", "LCWSL2", "LCWSL2"],
                AirWeapon::None,
            )?,
            make("LCUCR3", &["LCWHL2", "LCWSL2"], AirWeapon::None)?,
            make("LCUCR3", &["LCWMR3"], AirWeapon::Shared)?,
            make(
                "EDUBT2",
                &["EDWHC2", "EDWHC2", "EDWCA2", "EDWCA2"],
                AirWeapon::None,
            )?,
            make("EDUHT3", &["EDWHC2", "EDWCA2"], AirWeapon::None)?,
            make("EDUHT3", &["EDWMR3"], AirWeapon::Shared)?,
            make("EDUSS3", &["EDWSR3"], AirWeapon::Shared)?,
        ];
        if params.air_weapon(&[crate::parameters::UCS7_BOMB.into()])? != AirWeapon::None
            || params.aircraft_rotor(crate::parameters::UCS7_BOMBER) != Some(false)
        {
            return Err(invalid("unexpected UCS7 bomber"));
        }
        let mut kit = params.conquest_kit()?;
        kit.vehicle = params.ucs5_guard()?;
        let game = Self::start_ucs7(
            world,
            kit,
            params.ucs7_bomber()?,
            params.ucs7_harbor()?,
            profiles,
            points,
            starts,
        )?;
        if pad.is_none() || game.world().ucs7_pad() != pad {
            return Err(invalid("missing or displaced UCS7 landing zone"));
        }
        Ok((game, roster))
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_ucs7_sites_and_airfield() -> io::Result<()> {
        let dir = std::env::var_os("MOON_WD").unwrap();
        let data = Archive::open(std::path::Path::new(&dir))?;
        let (mission, land) = data.mission("!ds_ucsmission7")?;
        let (game, roster) =
            Session::ucs7_with_roster(land, &mission, &data.parameters()?, &data, 12)?;
        let w = game.world();
        assert_eq!(roster.len(), 554);
        let (plan, boat) = data.parameters()?.ucs7_harbor()?;
        assert_eq!((plan.price, plan.ticks, plan.demand), (1500, 500, 50));
        assert_eq!(plan.footprint.offsets().count(), 5);
        assert_eq!((boat.price, boat.ticks), (1050, 1600));
        let gun = boat.combat.weapon.unwrap();
        assert_eq!((gun.range.tiles(), gun.damage, gun.delay), (12, 100, 17));
        assert!(w.units().map(|u| u.id()).eq(roster.iter().map(|r| r.0)));
        assert!(w.units().last().unwrap().is_builder());
        assert_eq!(w.conquest_counts(HUMAN), (23, 41));
        assert_eq!(w.conquest_counts(Player(0)), (20, 249));
        assert_eq!(w.conquest_counts(Player(2)), (0, 221));
        assert_eq!(
            w.units()
                .filter(|u| u.player() == HUMAN && u.production().is_some())
                .count(),
            4
        );
        let b = game.save();
        assert_eq!(Session::restore(w.land().clone(), &b)?.save(), b);
        Ok(())
    }
}
