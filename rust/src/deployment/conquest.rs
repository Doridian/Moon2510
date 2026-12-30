//! The UCS3 surface branch keeps the two opposing armies. Map installations
//! occupy their rotated mesh cells. Slot six outposts join the enemy later.
use super::{
    Appearance, Land, Layer, Mission, Parameters, PlacementKind, Player, Pos, Roster, Session,
    World, invalid,
};
use crate::world::Error;
use crate::{archive::Archive, eco::startup, parameters::UCS_LANDING};
use std::io;

fn placement(e: Error) -> io::Error {
    invalid(e.to_string())
}

// A landing zone is available only on the surface whose own opening
// explicitly enabled it for UCS. Foreign bases have separate permissions.
pub(super) fn ucs_opening(
    world: &mut World,
    mission: &Mission,
    params: &Parameters,
    data: &Archive,
    name: &str,
) -> io::Result<startup::Report> {
    let script = data.script(name)?;
    let report = startup::audit_with_assets(&script, mission, params, data)?;
    if report.building_enabled(&script, 1, UCS_LANDING)? == Some(true) {
        world.allow_ucs_pad(params.ucs_landing()?)?;
    }
    Ok(report)
}

impl Session {
    pub fn ucs_conquest(
        land: Land,
        mission: &Mission,
        params: &Parameters,
        data: &Archive,
        seed: u64,
    ) -> io::Result<Self> {
        Self::ucs_conquest_with_roster(land, mission, params, data, seed).map(|(game, _)| game)
    }

    /// Use the IDs assigned by actual object placement, including the
    /// dormant structures. These local visual keys never enter a save.
    pub fn ucs_conquest_with_roster(
        land: Land,
        mission: &Mission,
        params: &Parameters,
        data: &Archive,
        seed: u64,
    ) -> io::Result<(Self, Roster)> {
        mission.validate_land(&land)?;
        let mut roster = Roster::new();
        let position = |n| {
            mission
                .point(n)
                .filter(|p| p.layer == Layer::Surface)
                .map(|p| Pos { x: p.x, y: p.y })
                .ok_or_else(|| invalid("missing UCS3 surface point"))
        };
        let start = mission
            .starts()
            .iter()
            .find(|s| s.slot == 1)
            .ok_or_else(|| invalid("missing UCS3 start"))?;
        let points = [
            Pos {
                x: start.x,
                y: start.y,
            },
            position(0)?,
            position(1)?,
            position(2)?,
        ];
        let outposts = [position(10)?, position(11)?, position(12)?];
        let mut ids = [None; 3];
        let mut world = World::for_script(land, seed);
        ucs_opening(&mut world, mission, params, data, "ls_ucs_m03")?;
        let mut shape = super::structure_shapes(data, params);
        for (kind, unit) in mission.units_by_kind(|key| params.kind(key)) {
            if unit.hp == 0 || unit.at.layer != Layer::Surface || !matches!(unit.player, 1 | 5 | 6)
            {
                continue;
            }
            let at = Pos {
                x: unit.at.x,
                y: unit.at.y,
            };
            let player = Player(u8::from(unit.player == 1));
            let id = match kind {
                PlacementKind::Vehicle if unit.player != 6 => {
                    world.spawn(player, at).map_err(placement)?
                }
                PlacementKind::Building if unit.player != 1 => {
                    let dormant = unit.player == 6;
                    let footprint = shape(unit)?;
                    let id = world.outpost(at, dormant, footprint).map_err(placement)?;
                    if dormant {
                        let index = outposts
                            .iter()
                            .position(|&p| footprint.contains(at, p))
                            .ok_or_else(|| invalid("no transfer point for outpost"))?;
                        if ids[index].replace(id).is_some() {
                            return Err(invalid("ambiguous UCS3 outpost"));
                        }
                    }
                    id
                }
                _ => return Err(invalid("unexpected UCS3 placement")),
            };
            world
                .set_initial_profile(id, params.placed_combat(unit)?, unit.hp)
                .map_err(placement)?;
            if kind == PlacementKind::Vehicle {
                world
                    .configure_aviation(
                        id,
                        params.aircraft_rotor(&unit.entry),
                        params.air_weapon(&unit.parts)?,
                    )
                    .map_err(placement)?;
            }
            roster.push((
                id,
                player,
                Appearance {
                    hull: unit.entry.clone(),
                    parts: std::array::from_fn(|i| unit.parts.get(i).cloned()),
                },
            ));
        }
        let [Some(a), Some(b), Some(c)] = ids else {
            return Err(invalid("missing UCS3 outposts"));
        };
        let aircraft = |weapon: &str| {
            let air = params.air_weapon(&[weapon.into()])?;
            if params.aircraft_rotor("UCSUA13") != Some(false)
                || air
                    != if weapon == "UCSWAP2" {
                        crate::world::AirWeapon::None
                    } else {
                        crate::world::AirWeapon::Shared
                    }
            {
                return Err(invalid("unexpected UCS3 aircraft equipment"));
            }
            params.combat_with_shield("UCSUA13", &[weapon.into()], 1)
        };
        let mut kit = params.conquest_kit()?;
        kit.vehicle = params.ucs3_guard()?;
        let game = Self::start_conquest(
            world,
            kit,
            [
                aircraft("UCSWACH2")?,
                aircraft("UCSWAP2")?,
                aircraft("UCSWASR2")?,
            ],
            points,
            [a, b, c],
        )?;
        Ok((game, roster))
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_conquest_opens() -> io::Result<()> {
        let dir = std::env::var_os("MOON_WD").unwrap();
        let data = Archive::open(std::path::Path::new(&dir))?;
        let (mission, land) = data.mission("!ds_ucsmission3")?;
        let params = data.parameters()?;
        let product = params.ucs3_guard()?;
        assert_eq!((product.price, product.ticks), (1850, 2400));
        assert_eq!((product.combat.max_hp, product.combat.armor), (1200, 75));
        let weapon = product.combat.weapon.unwrap();
        assert_eq!((weapon.damage, weapon.range.tiles()), (100, 12));
        let game = Session::ucs_conquest(land, &mission, &params, &data, 12)?;
        let w = game.world();
        assert_eq!(w.units().filter(|u| u.is_aircraft()).count(), 6);
        assert_eq!(
            w.units().filter(|u| u.anti_air_damage().is_some()).count(),
            2
        );
        assert!(
            w.units()
                .filter(|u| u.player() == Player(1))
                .all(|u| !u.is_aircraft() && u.anti_air_damage().is_none())
        );
        assert_eq!(
            w.construction_cost(crate::world::Building::LandingZone),
            Some(500)
        );
        eprintln!(
            "Initial UCS3 {:?} {:?} {:?}",
            w.conquest_counts(Player(0)),
            w.conquest_counts(Player(1)),
            game.objective()
        );
        assert_eq!(
            Session::restore(w.land().clone(), &game.save())?.save(),
            game.save()
        );
        Ok(())
    }
}
