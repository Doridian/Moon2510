//! LS ED slot seven. Keep the active constructor immediately before the
//! three opening tank formations in the installed script's request order.
use super::{
    Appearance, Land, Layer, Mission, Parameters, PlacementKind, Player, Pos, Roster, Session,
    World, invalid,
};
use crate::{
    archive::Archive,
    eco::ed7,
    parameters::{ED_BUILDER, ED_COURIER, ED_SUPPLY_CENTER},
    world::{AirWeapon, Building, COURIER_PRICE, COURIER_TICKS},
};
use std::io;

const ED: u8 = 2;
const HUMAN: Player = Player(1);

impl Session {
    pub fn ed7(
        land: Land,
        mission: &Mission,
        params: &Parameters,
        data: &Archive,
        seed: u64,
    ) -> io::Result<Self> {
        Self::ed7_with_roster(land, mission, params, data, seed).map(|(game, _)| game)
    }

    pub fn ed7_with_roster(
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
                .ok_or_else(|| invalid(format!("missing ED7 surface point {n}")))
        };
        let mut points = [point(0)?; 22];
        for (at, n) in points.iter_mut().zip((0..=13).chain(20..=27)) {
            *at = point(n)?;
        }
        let script = data.script("ls_ed_m07")?;
        let report = ed7::opening(&script, mission, params, data)?;
        let q = crate::research::Queue::new(2, crate::research::Mode::Campaign)
            .map_err(|_| invalid("ED queue"))?;
        let supply = params
            .ed_supply(data, &script, &report, &q)?
            .ok_or_else(|| invalid("ED7 supply unavailable"))?;
        if supply.room != 500
            || supply.center_demand() != World::DEPOT_DEMAND
            || supply.courier_price() != COURIER_PRICE
            || supply.courier_ticks() != COURIER_TICKS
            || [supply.heavy, supply.rockets]
                .iter()
                .any(|m| (m.capacity, m.rounds, m.weight, m.price) != (100, 2, 1, 0))
        {
            return Err(invalid("unsupported ED7 supply profile"));
        }
        let mut carriers = Vec::new();
        let mut world = World::for_script(land, seed);
        let mut shape = super::structure_shapes(data, params);
        let mut roster = Roster::new();
        let mut builder = None;
        let mut facilities = [0usize; 5];
        let setup = |e: crate::world::Error| invalid(e.to_string());
        for (kind, u) in mission.units_by_kind(|key| params.kind(key)) {
            if u.hp == 0 {
                continue;
            }
            if u.player != ED || u.at.layer != Layer::Surface {
                return Err(invalid("unexpected ED7 owner or layer"));
            }
            let at = Pos {
                x: u.at.x,
                y: u.at.y,
            };
            let design = Appearance {
                hull: u.entry.clone(),
                parts: std::array::from_fn(|i| u.parts.get(i).cloned()),
            };
            let combat = params.placed_combat(u)?;
            if u.entry == ED_COURIER && (!u.parts.is_empty() || combat != supply.courier.combat)
                || u.entry == ED_SUPPLY_CENTER && combat != supply.center.combat
            {
                return Err(invalid("unexpected ED7 supply placement"));
            }

            let id = match kind {
                PlacementKind::Vehicle
                    if u.entry == ED_BUILDER && combat.weapon.is_none() && builder.is_none() =>
                {
                    builder = Some((at, design, combat, u.hp));
                    continue;
                }
                PlacementKind::Vehicle
                    if combat.weapon.is_none()
                        && matches!(u.entry.as_str(), "EDUOH1" | "EDUBU1" | ED_COURIER) =>
                {
                    let id = world
                        .spawn_profile(HUMAN, at, combat, u.hp)
                        .map_err(setup)?;
                    if u.entry == "EDUOH1" && u.parts == ["EDSCA1"] {
                        carriers.push(id);
                    }
                    if let Some(rotor) = params.aircraft_rotor(&u.entry) {
                        world
                            .configure_aviation(id, Some(rotor), params.air_weapon(&u.parts)?)
                            .map_err(setup)?;
                    }
                    id
                }
                PlacementKind::Building
                    if matches!(u.entry.as_str(), "EDBST" | "EDBHT" | ED_SUPPLY_CENTER) =>
                {
                    let id = world
                        .hostile_outpost(HUMAN, at, false, shape(u)?)
                        .map_err(setup)?;
                    world.set_initial_profile(id, combat, u.hp).map_err(setup)?;
                    id
                }
                PlacementKind::Building if u.hp == 100 => {
                    let (slot, kind) = match u.entry.as_str() {
                        "EDBBA" => (0, Building::Base),
                        "EDBFA" => (1, Building::Factory),
                        "EDBMI" => (2, Building::Mine),
                        "EDBPP" => (3, Building::PowerPlant),
                        "EDBRE" => (4, Building::Refinery),
                        _ => return Err(invalid("unknown ED7 facility")),
                    };
                    facilities[slot] += 1;
                    world
                        .ed6_facility(at, kind, combat, shape(u)?)
                        .map_err(setup)?
                }
                _ => return Err(invalid(format!("unexpected ED7 object {}", u.entry))),
            };
            roster.push((id, HUMAN, design));
        }
        if facilities != [4, 25, 7, 24, 4] {
            return Err(invalid("unexpected ED7 facilities"));
        }
        let carriers = carriers
            .try_into()
            .map_err(|_| invalid("unexpected ED7 carrier count"))?;
        let (at, design, combat, hp) = builder.ok_or_else(|| invalid("missing ED7 constructor"))?;
        let id = world.spawn_profile(HUMAN, at, combat, hp).map_err(setup)?;
        roster.push((id, HUMAN, design));

        let AirWeapon::Separate(aa) = params.air_weapon(&["EDWHC2".into(), "EDWSR3".into()])?
        else {
            return Err(invalid("missing ED7 secondary air weapon"));
        };
        for (idx, s) in report.spawns.into_iter().enumerate() {
            if s.player != ED
                || s.at.layer != Layer::Surface
                || s.shield != 3
                || s.script.is_some()
                || s.hull != if idx < 30 { "EDUHT3" } else { "EDUBT2" }
            {
                return Err(invalid("unexpected ED7 opening vehicle"));
            }
            let parts = s.parts.iter().flatten().cloned().collect::<Vec<_>>();
            let combat = params.combat_with_shield(&s.hull, &parts, s.shield)?;
            let air = params.air_weapon(&parts)?;
            if air != AirWeapon::Separate(aa) {
                return Err(invalid("unexpected ED7 air defence"));
            }
            let at = Pos {
                x: s.at.x,
                y: s.at.y,
            };
            let id = world.spawn_profile(HUMAN, at, combat, 100).map_err(setup)?;
            world.configure_aviation(id, None, air).map_err(setup)?;
            roster.push((
                id,
                HUMAN,
                Appearance {
                    hull: s.hull,
                    parts: s.parts,
                },
            ));
        }
        let profiles = [
            params.combat_with_shield("EDUHT3", &["EDWHL3".into(), "EDWSR3".into()], 3)?,
            params.combat_with_shield(
                "EDUBT2",
                &[
                    "EDWHL3".into(),
                    "EDWHL3".into(),
                    "EDWSI2".into(),
                    "EDBANNER".into(),
                ],
                3,
            )?,
            params.combat_with_shield("EDUA41", &["EDWAMR2".into()], 3)?,
            params.combat_with_shield(
                "UCSUBL2",
                &["UCSWBHP3".into(), "UCSBANNER".into(), "UCSBANNER".into()],
                3,
            )?,
            params.combat_with_shield(
                "UCSUBL2",
                &["UCSWBHP3".into(), "UCSBANNER".into(), "UCSWSH3".into()],
                3,
            )?,
        ];
        let ids = |hull: &str| {
            roster
                .iter()
                .filter(|(_, _, a)| a.hull == hull)
                .map(|(id, _, _)| *id)
                .collect::<Vec<_>>()
        };
        let ([depot], [a, b]) = (
            <[crate::world::UnitId; 1]>::try_from(ids(ED_SUPPLY_CENTER))
                .map_err(|_| invalid("unexpected ED7 depot"))?,
            <[crate::world::UnitId; 2]>::try_from(ids(ED_COURIER))
                .map_err(|_| invalid("unexpected ED7 helicopters"))?,
        );
        let game = Self::start_ed7(
            world,
            params.ed7_recipe()?,
            points,
            profiles,
            aa,
            carriers,
            [depot, a, b],
        )?;
        Ok((game, roster))
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_ed7_factories_and_three_garrisons() -> io::Result<()> {
        let dir = std::env::var_os("MOON_WD").unwrap();
        let data = Archive::open(std::path::Path::new(&dir))?;
        let (mission, land) = data.mission("!ds_edmission7")?;
        let (game, roster) =
            Session::ed7_with_roster(land, &mission, &data.parameters()?, &data, 12)?;
        let w = game.world();
        assert_eq!(roster.len(), 131);
        assert!(w.units().map(|u| u.id()).eq(roster.iter().map(|r| r.0)));
        let vehicles = w
            .units()
            .filter(|u| u.player() == HUMAN && u.building().is_none())
            .collect::<Vec<_>>();
        assert_eq!(vehicles.len(), 56);
        assert_eq!(vehicles.iter().filter(|v| v.is_carrier()).count(), 6);
        assert_eq!(vehicles.iter().filter(|v| v.is_aircraft()).count(), 2);
        assert!(vehicles[10].is_builder());
        assert!(
            vehicles[11..]
                .iter()
                .all(|v| v.weapon_damage().is_some() && v.anti_air_damage().is_some())
        );
        assert_eq!(w.conquest_counts(HUMAN), (56, 75));
        for n in 7..=11 {
            assert!(w.unit_at(w.ed7_point(n).unwrap()).unwrap().is_factory());
        }
        let b = game.save();
        assert_eq!(Session::restore(w.land().clone(), &b)?.save(), b);
        Ok(())
    }
}
