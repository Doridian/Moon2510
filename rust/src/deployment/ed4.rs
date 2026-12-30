//! ED4 starts with a landing zone and two separately rotated bases.
//! Give the constructor the last initial ID for the production ledger.
use super::{
    Appearance, Land, Layer, Mission, Parameters, PlacementKind, Player, Pos, Roster, Session,
    World, invalid,
};
use crate::{archive::Archive, eco::startup, parameters::ED_BUILDER, world::Building};
use std::io;

const ED: u8 = 2;
const UCS: u8 = 1;

impl Session {
    pub fn ed4(
        land: Land,
        mission: &Mission,
        params: &Parameters,
        data: &Archive,
        seed: u64,
    ) -> io::Result<Self> {
        Self::ed4_with_roster(land, mission, params, data, seed).map(|(game, _)| game)
    }

    pub fn ed4_with_roster(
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
                .ok_or_else(|| invalid(format!("missing ED4 surface point {n}")))
        };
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
            point(9)?,
        ];
        let report = startup::audit_with_assets(&data.script("ls_ed_m04")?, mission, params, data)?;
        if report.unsupported.is_some()
            || report.wait.is_none()
            || report.funding != [(ED, 15_000), (UCS, 500_000)].into()
            || !report.spawns.is_empty()
        {
            return Err(invalid("unexpected ED4 opening state"));
        }
        let mut world = World::for_script(land, seed);
        let mut shape = super::structure_shapes(data, params);
        let mut roster = Roster::new();
        let mut builder = None;
        let mut facilities = [0usize; 3];
        let setup = |e: crate::world::Error| invalid(e.to_string());
        for u in mission.placements() {
            if u.hp == 0 || u.at.layer != Layer::Surface || !matches!(u.player, ED | UCS) {
                continue;
            }
            let kind = params
                .kind(&u.entry)
                .and_then(PlacementKind::from_parameter_kind)
                .ok_or_else(|| invalid("unknown ED4 object"))?;
            let at = Pos {
                x: u.at.x,
                y: u.at.y,
            };
            let design = Appearance {
                hull: u.entry.clone(),
                parts: std::array::from_fn(|i| u.parts.get(i).cloned()),
            };
            let combat = params.placed_combat(u)?;
            let owner = Player(u8::from(u.player == ED));
            let id = match (u.player, kind) {
                (ED, PlacementKind::Vehicle)
                    if u.entry == ED_BUILDER && combat.weapon.is_none() && builder.is_none() =>
                {
                    builder = Some((at, design, combat, u.hp));
                    continue;
                }
                (ED, PlacementKind::Building) if u.hp == 100 => {
                    let (slot, kind) = match u.entry.as_str() {
                        "EDBLZ" => (0, None),
                        "EDBPP" => (1, Some(Building::PowerPlant)),
                        "EDBBA" => (2, Some(Building::Base)),
                        _ => return Err(invalid("unexpected ED4 facility")),
                    };
                    facilities[slot] += 1;
                    world.ed4_facility(at, kind, combat, shape(u)?)
                }
                (UCS, PlacementKind::Building) => world.outpost(at, false, shape(u)?),
                (UCS, PlacementKind::Vehicle) if combat.weapon.is_none() => world.spawn(owner, at),
                _ => return Err(invalid(format!("unexpected ED4 object {}", u.entry))),
            }
            .map_err(setup)?;
            if u.player == UCS {
                world.set_initial_profile(id, combat, u.hp).map_err(setup)?;
                if kind == PlacementKind::Vehicle {
                    world
                        .configure_aviation(
                            id,
                            params.aircraft_rotor(&u.entry),
                            params.air_weapon(&u.parts)?,
                        )
                        .map_err(setup)?;
                }
            }
            roster.push((id, owner, design));
        }
        if facilities != [1, 1, 2] {
            return Err(invalid("missing or duplicate ED4 facilities"));
        }
        let (at, design, combat, hp) = builder.ok_or_else(|| invalid("missing ED4 constructor"))?;
        let id = world.spawn(Player(1), at).map_err(setup)?;
        world.set_initial_profile(id, combat, hp).map_err(setup)?;
        roster.push((id, Player(1), design));
        let [tank, jet] = params.ed4_raiders()?;
        if params.aircraft_rotor(tank.hull).is_some()
            || params.air_weapon(&[tank.gun.into(), "UCSBANNER".into()])?
                != crate::world::AirWeapon::None
            || params.aircraft_rotor(jet.hull) != Some(false)
            || params.air_weapon(&[jet.gun.into()])? != crate::world::AirWeapon::Shared
        {
            return Err(invalid("unexpected ED4 wave equipment"));
        }
        let profiles = [tank.combat, jet.combat];
        let game = Self::start_ed4(world, params.timed_ed_recipe()?, profiles, id, points)?;
        Ok((game, roster))
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_ed4_opens() -> io::Result<()> {
        let dir = std::env::var_os("MOON_WD").unwrap();
        let data = Archive::open(std::path::Path::new(&dir))?;
        let (mission, land) = data.mission("!ds_edmission4")?;
        let (game, roster) =
            Session::ed4_with_roster(land, &mission, &data.parameters()?, &data, 12)?;
        let w = game.world();
        assert_eq!(
            [w.credits(Player(0)), w.credits(Player(1))],
            [500_000, 15_000]
        );
        assert_eq!(roster.len(), 368);
        assert_eq!(w.units().filter(|u| u.is_aircraft()).count(), 9);
        assert!(w.units().all(|u| u.anti_air_damage().is_none()));
        assert!(w.units().map(|u| u.id()).eq(roster.iter().map(|p| p.0)));
        assert!(w.units().last().unwrap().is_builder());
        assert_eq!(
            w.units()
                .filter(|u| u.player() == Player(0) && u.building().is_some())
                .count(),
            334
        );
        let bases = w
            .units()
            .filter(|u| {
                u.player() == Player(1) && u.building() == Some(Building::Base) && !u.is_outpost()
            })
            .collect::<Vec<_>>();
        assert_eq!(bases.len(), 2);
        assert!(bases.iter().all(|u| w.powered(u.id())));
        assert_eq!(w.spare_power(Player(1)), Some(100));
        assert_eq!(
            game.save(),
            Session::restore(w.land().clone(), &game.save())?.save()
        );
        Ok(())
    }
}
