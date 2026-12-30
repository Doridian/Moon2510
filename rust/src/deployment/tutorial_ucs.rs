//! TutorialUCSmis deploys a lone constructor against the ED base.
use super::{
    Appearance, Land, Layer, Mission, Parameters, PlacementKind, Player, Pos, Roster, Session,
    World, invalid,
};
use crate::{archive::Archive, parameters::UCS_BUILDER};
use std::io;

const UCS: u8 = 1;
const HUMAN: Player = Player(1);

impl Session {
    pub fn tutorial_ucs(
        land: Land,
        mission: &Mission,
        params: &Parameters,
        data: &Archive,
        seed: u64,
    ) -> io::Result<Self> {
        Self::tutorial_ucs_with_roster(land, mission, params, data, seed).map(|(game, _)| game)
    }

    pub fn tutorial_ucs_with_roster(
        land: Land,
        mission: &Mission,
        params: &Parameters,
        data: &Archive,
        seed: u64,
    ) -> io::Result<(Self, Roster)> {
        mission.validate_land(&land)?;

        let start = |slot| {
            mission
                .starts()
                .iter()
                .find(|s| s.slot == slot)
                .map(|s| Pos { x: s.x, y: s.y })
                .ok_or_else(|| invalid("missing UCS tutorial start"))
        };
        let mut world = World::for_script(land, seed);
        let mut shape = super::structure_shapes(data, params);
        let mut roster = Roster::new();
        let mut builder = None;

        let setup = |e: crate::world::Error| invalid(e.to_string());
        for (kind, u) in mission.units_by_kind(|key| params.kind(key)) {
            if u.hp == 0 {
                continue;
            }
            let at = Pos {
                x: u.at.x,
                y: u.at.y,
            };

            let owner = match (u.player, u.at.layer) {
                (UCS, Layer::Surface)
                    if kind == PlacementKind::Vehicle
                        && u.entry == UCS_BUILDER
                        && builder.is_none() =>
                {
                    HUMAN
                }
                (2, Layer::Surface) => Player(0),
                _ => return Err(invalid("unexpected UCS tutorial placement")),
            };
            let design = Appearance {
                hull: u.entry.clone(),
                parts: std::array::from_fn(|i| u.parts.get(i).cloned()),
            };
            let combat = params.placed_combat(u)?;

            let id = match kind {
                PlacementKind::Building => world.hostile_outpost(owner, at, false, shape(u)?),
                PlacementKind::Vehicle => world.spawn(owner, at),
            }
            .map_err(setup)?;
            world.set_initial_profile(id, combat, u.hp).map_err(setup)?;
            if kind == PlacementKind::Vehicle
                && let Some(rotor) = params.aircraft_rotor(&u.entry)
            {
                // Only the ED bring aircraft. Their four dual guns have no
                // hostile air targets in this lesson.
                world
                    .configure_aviation(id, Some(rotor), crate::world::AirWeapon::None)
                    .map_err(setup)?;
            }
            roster.push((id, owner, design));
            if owner == HUMAN {
                builder = Some(id);
            }
        }
        let builder = builder.ok_or_else(|| invalid("missing UCS tutorial builder"))?;
        let game = Self::start_tutorial_ucs(
            world,
            builder,
            params.tutorial_ucs_recipe()?,
            start(UCS)?,
            start(2)?,
        )?;
        Ok((game, roster))
    }
}
#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_tutorial_ucs() -> io::Result<()> {
        let dir = std::env::var_os("MOON_WD").unwrap();
        let data = Archive::open(std::path::Path::new(&dir))?;
        let (mission, land) = data.mission("!TutorialUCS")?;
        let params = data.parameters()?;
        let (game, roster) = Session::tutorial_ucs_with_roster(land, &mission, &params, &data, 12)?;
        let w = game.world();
        assert_eq!(roster.len(), 11);
        let flyers = w.units().filter(|u| u.is_aircraft()).collect::<Vec<_>>();
        assert_eq!(flyers.len(), 1);
        assert_eq!(flyers[0].player(), Player(0));
        let mut moving = w.clone();
        let unit = flyers[0].id();
        moving
            .issue(
                Player(0),
                crate::world::Command::Move {
                    unit,
                    to: w.tutorial_ucs_target().unwrap(),
                },
            )
            .unwrap();
        for _ in 0..10 {
            moving.step().unwrap();
        }
        assert_eq!(
            moving.unit(unit).unwrap().flight_phase(),
            Some(crate::world::FlightPhase::SpinUp)
        );
        let bytes = moving.snapshot();
        assert_eq!(
            World::restore(w.land().clone(), &bytes).unwrap().snapshot(),
            bytes
        );
        assert!(w.units().map(|u| u.id()).eq(roster.iter().map(|r| r.0)));
        let bytes = game.save();
        assert_eq!(Session::restore(w.land().clone(), &bytes)?.save(), bytes);
        let r = params.tutorial_ucs_recipe()?;
        assert_eq!((r.carrier.price, r.carrier.ticks), (700, 400));
        assert_eq!((r.vehicle.price, r.vehicle.ticks), (1400, 2000));
        Ok(())
    }
}
