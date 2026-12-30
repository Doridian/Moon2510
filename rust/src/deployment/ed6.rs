//! LS ED slot six. Reserve the last four initial IDs for the builder
//! followed by the three trucks in script registration order.
use super::{
    Appearance, Land, Layer, Mission, Parameters, PlacementKind, Player, Pos, Roster, Session,
    World, invalid,
};
use crate::{
    archive::Archive,
    eco::ed6,
    parameters::ED_BUILDER,
    world::{AirWeapon, Building},
};
use std::io;

const ED: u8 = 2;
const HUMAN: Player = Player(1);

impl Session {
    pub fn ed6(
        land: Land,
        mission: &Mission,
        params: &Parameters,
        data: &Archive,
        seed: u64,
    ) -> io::Result<Self> {
        Self::ed6_with_roster(land, mission, params, data, seed).map(|(game, _)| game)
    }

    pub fn ed6_with_roster(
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
                .ok_or_else(|| invalid(format!("missing ED6 surface point {n}")))
        };
        let mut points = [point(0)?; 18];
        for n in (4..=8).chain(10..=17) {
            points[n] = point(n as u32)?;
        }
        for (index, slot) in [(1, 0), (2, 2), (3, 8)] {
            let start = mission
                .starts()
                .iter()
                .find(|s| s.slot == slot)
                .ok_or_else(|| invalid("missing ED6 start"))?;
            points[index] = Pos {
                x: start.x,
                y: start.y,
            };
        }
        let script = data.script("ls_ed_m06")?;
        let report = ed6::opening(&script, mission, params, data)?;
        if report.funding != [(ED, 15_000), (0, 500_000), (8, 200_000)].into() {
            return Err(invalid("unexpected ED6 opening state"));
        }
        let mut world = World::for_script(land, seed);
        super::ed_landing(&mut world, params, &script, &report)?;
        let mut shape = super::structure_shapes(data, params);
        let mut roster = Roster::new();
        let mut builder = None;
        let mut facilities = [0usize; 5];
        let setup = |e: crate::world::Error| invalid(e.to_string());
        for (kind, u) in mission.units_by_kind(|key| params.kind(key)) {
            if u.hp == 0 {
                continue;
            }
            let owner = match (u.player, u.at.layer) {
                (ED, Layer::Surface) => HUMAN,
                (0, Layer::Surface) => Player(0),
                (8, Layer::Surface) => Player(2),
                _ => return Err(invalid("unexpected ED6 placement")),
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
                (ED, PlacementKind::Vehicle)
                    if u.entry == ED_BUILDER && combat.weapon.is_none() && builder.is_none() =>
                {
                    builder = Some((at, design, combat, u.hp));
                    continue;
                }
                (ED, PlacementKind::Building) if u.entry != "EDBST" && u.hp == 100 => {
                    let (slot, kind) = match u.entry.as_str() {
                        "EDBBA" => (0, Building::Base),
                        "EDBFA" => (1, Building::Factory),
                        "EDBMI" => (2, Building::Mine),
                        "EDBPP" => (3, Building::PowerPlant),
                        "EDBRE" => (4, Building::Refinery),
                        _ => return Err(invalid("unknown ED6 facility")),
                    };
                    facilities[slot] += 1;
                    let id = world
                        .ed6_facility(at, kind, combat, shape(u)?)
                        .map_err(setup)?;
                    roster.push((id, owner, design));
                    continue;
                }
                (_, PlacementKind::Building) if owner != HUMAN || u.entry == "EDBST" => {
                    world.hostile_outpost(owner, at, false, shape(u)?)
                }
                (_, PlacementKind::Vehicle)
                    if combat.weapon.is_none()
                        && (owner != HUMAN || u.entry == "EDUOH1" && u.parts == ["EDSCA1"]) =>
                {
                    world.spawn(owner, at)
                }
                _ => return Err(invalid(format!("unexpected ED6 object {}", u.entry))),
            }
            .map_err(setup)?;
            world.set_initial_profile(id, combat, u.hp).map_err(setup)?;
            if let Some(rotor) = params.aircraft_rotor(&u.entry) {
                world
                    .configure_aviation(id, Some(rotor), AirWeapon::None)
                    .map_err(setup)?;
            }
            roster.push((id, owner, design));
        }
        if facilities != [2, 5, 8, 10, 4] {
            return Err(invalid("unexpected ED6 facilities"));
        }
        let (at, design, combat, hp) = builder.ok_or_else(|| invalid("missing ED6 constructor"))?;
        let id = world.spawn(Player(1), at).map_err(setup)?;
        world.set_initial_profile(id, combat, hp).map_err(setup)?;
        roster.push((id, Player(1), design));

        let mut trucks = [id; 3];
        let combat = params.combat_with_shield("EDUMM11", &[], 3)?;
        for (index, request) in report.spawns.iter().enumerate() {
            if request.player != ED
                || request.hull != "EDUMM11"
                || request.at.layer != Layer::Surface
                || request.parts.iter().any(Option::is_some)
                || request.shield != 3
            {
                return Err(invalid("unexpected ED6 truck"));
            }
            let truck = world
                .spawn(
                    HUMAN,
                    Pos {
                        x: request.at.x,
                        y: request.at.y,
                    },
                )
                .map_err(setup)?;
            world
                .set_initial_profile(truck, combat, 100)
                .map_err(setup)?;
            trucks[index] = truck;
            roster.push((
                truck,
                HUMAN,
                Appearance {
                    hull: request.hull.clone(),
                    parts: request.parts.clone(),
                },
            ));
        }
        let profiles = [
            params.combat_with_shield("EDUHT3", &["EDWHC2".into(), "EDBANNER".into()], 3)?,
            params.combat_with_shield("EDUHT3", &["EDWHL3".into(), "EDWSR3".into()], 3)?,
            params.combat_with_shield("EDUA41", &["EDWAMR2".into()], 3)?,
        ];
        let AirWeapon::Separate(launcher) =
            params.air_weapon(&["EDWHL3".into(), "EDWSR3".into()])?
        else {
            return Err(invalid("unexpected ED6 launcher"));
        };
        if params.aircraft_rotor("EDUA41") != Some(true)
            || params.air_weapon(&["EDWAMR2".into()])? != AirWeapon::Shared
            || params.air_weapon(&["EDWHC2".into(), "EDBANNER".into()])? != AirWeapon::None
        {
            return Err(invalid("unexpected ED6 wave equipment"));
        }
        let game = Self::start_ed6(
            world,
            params.timed_ed_recipe()?,
            points,
            profiles,
            launcher,
            trucks,
        )?;
        Ok((game, roster))
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_ed6_sites_and_trucks() -> io::Result<()> {
        let dir = std::env::var_os("MOON_WD").unwrap();
        let data = Archive::open(std::path::Path::new(&dir))?;
        let (mission, land) = data.mission("!ds_edmission6")?;
        let (game, roster) =
            Session::ed6_with_roster(land, &mission, &data.parameters()?, &data, 12)?;
        let w = game.world();
        assert_eq!(
            w.construction_cost(crate::world::Building::LandingZone),
            Some(500)
        );
        assert_eq!(roster.len(), 417);
        assert_eq!(w.units().filter(|u| u.is_aircraft()).count(), 12);
        assert!(w.units().map(|u| u.id()).eq(roster.iter().map(|r| r.0)));
        let vehicles = w
            .units()
            .filter(|u| u.player() == HUMAN && u.building().is_none())
            .collect::<Vec<_>>();
        assert_eq!(vehicles.len(), 12);
        assert!(vehicles[..8].iter().all(|u| u.is_carrier()));
        assert!(vehicles[8].is_builder());
        assert!(vehicles[9..].iter().all(|u| u.weapon_damage().is_none()));
        assert_eq!(w.conquest_counts(Player(0)), (20, 214));
        assert_eq!(w.conquest_counts(Player(2)), (6, 125));
        assert_eq!(
            w.units()
                .filter(|u| u.player() == HUMAN && u.is_factory())
                .count(),
            5
        );
        let b = game.save();
        assert_eq!(Session::restore(w.land().clone(), &b)?.save(), b);
        Ok(())
    }
}
