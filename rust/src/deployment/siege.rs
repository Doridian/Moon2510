//! UCS4 starts with a lone constructor. The slot-five base occupies its
//! normal footprint until the escort arrives but does not belong to ED.
use super::{
    Appearance, Land, Layer, Mission, Parameters, PlacementKind, Player, Pos, Roster, Session,
    World, invalid,
};
use crate::archive::Archive;
use crate::parameters::UCS_BUILDER;
use std::io;

impl Session {
    pub fn ucs_siege(
        land: Land,
        mission: &Mission,
        params: &Parameters,
        data: &Archive,
        seed: u64,
    ) -> io::Result<Self> {
        Self::ucs_siege_with_roster(land, mission, params, data, seed).map(|(game, _)| game)
    }

    pub fn ucs_siege_with_roster(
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
                .ok_or_else(|| invalid("missing UCS4 surface point"))
        };
        let points = [
            point(10)?,
            point(11)?,
            point(12)?,
            point(13)?,
            point(14)?,
            point(15)?,
        ];
        let gate = points[1];
        let side = |layer, key: &str| {
            let mut found = mission.placements().iter().filter(|u| {
                u.hp > 0
                    && u.player == 8
                    && u.at.layer == layer
                    && u.at.x == gate.x
                    && u.at.y == gate.y
            });
            match (found.next(), found.next()) {
                (Some(u), None) if u.entry == key => Ok(u.facing),
                _ => Err(invalid("invalid UCS4 tunnel entrance")),
            }
        };
        if side(Layer::Surface, "UCSBEN1")? != side(Layer::Tunnel, "UCSBEN2")? {
            return Err(invalid("misaligned UCS4 tunnel entrance"));
        }

        let mut kit = params.conquest_kit()?;
        let mut roster = Roster::new();
        let mut world = World::for_script(land, seed);
        super::conquest::ucs_opening(&mut world, mission, params, data, "ls_ucs_m04")?;
        let setup = |e: crate::world::Error| invalid(e.to_string());
        world.setup_tunnels(&[gate]).map_err(setup)?;
        let mut shape = super::structure_shapes(data, params);
        let mut builder = None;
        for u in mission.placements() {
            if u.hp == 0 || u.at.layer != Layer::Surface || !matches!(u.player, 1 | 2 | 5) {
                continue;
            }
            // A missing ED hull would silently shorten the victory condition.
            let kind = params
                .kind(&u.entry)
                .and_then(PlacementKind::from_parameter_kind)
                .ok_or_else(|| invalid("unknown UCS4 placement"))?;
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
                (1, PlacementKind::Vehicle)
                    if u.entry == UCS_BUILDER && u.hp == 100 && builder.is_none() =>
                {
                    // Keep the installed shield level instead of the
                    // scripted constructor's level in the UCS3 kit.
                    kit.builder = combat;
                    builder = Some((at, design));
                    continue;
                }
                (2, PlacementKind::Vehicle) => world.spawn(Player(0), at),
                (2 | 5, PlacementKind::Building) => world.outpost(at, u.player == 5, shape(u)?),
                _ => return Err(invalid("unexpected UCS4 placement")),
            }
            .map_err(setup)?;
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
            roster.push((id, Player(0), design));
        }
        let (at, design) = builder.ok_or_else(|| invalid("missing UCS4 constructor"))?;
        let escort =
            |part: &str| params.combat_with_shield("UCSUHL3", &["UCSWBHP3".into(), part.into()], 3);
        let crate::world::AirWeapon::Separate(launcher) =
            params.air_weapon(&["UCSWBHP3".into(), "UCSWSMR1".into()])?
        else {
            return Err(invalid("missing UCS4 escort launcher"));
        };
        let game = Self::start_siege(
            world,
            kit,
            [escort("UCSBANNER")?, escort("UCSWSMR1")?],
            launcher,
            at,
            points,
        )?;
        let builder = game
            .world()
            .units()
            .last()
            .filter(|u| u.is_builder() && u.pos() == at && u.player() == Player(1))
            .ok_or_else(|| invalid("invalid UCS4 constructor placement"))?;
        roster.push((builder.id(), Player(1), design));
        Ok((game, roster))
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_siege_opens() -> io::Result<()> {
        let dir = std::env::var_os("MOON_WD").unwrap();
        let data = Archive::open(std::path::Path::new(&dir))?;
        let (mission, land) = data.mission("!ds_ucsmission4")?;
        let (game, roster) =
            Session::ucs_siege_with_roster(land, &mission, &data.parameters()?, &data, 12)?;
        let w = game.world();
        assert_eq!(w.units().filter(|u| u.is_aircraft()).count(), 4);
        assert_eq!(
            w.units().filter(|u| u.anti_air_damage().is_some()).count(),
            14
        );
        assert_eq!(
            w.units()
                .filter(|u| u.anti_air_damage().is_some() && !u.can_attack_ground())
                .count(),
            8
        );
        assert_eq!(
            w.construction_cost(crate::world::Building::LandingZone),
            Some(500)
        );
        assert_eq!(w.conquest_counts(Player(0)), (29, 125));
        assert_eq!(w.conquest_counts(Player(1)), (1, 0));
        assert_eq!(w.units().filter(|u| u.is_dormant()).count(), 42);
        assert_eq!(w.credits(Player(1)), 15_000);
        assert_eq!(w.credits(Player(0)), 100_000);
        assert!(w.gates().eq([Pos { x: 122, y: 36 }]));
        assert!(w.units().map(|u| u.id()).eq(roster.iter().map(|a| a.0)));
        assert_eq!(roster.last().unwrap().2.hull, UCS_BUILDER);
        assert_eq!(
            Session::restore(w.land().clone(), &game.save())?.save(),
            game.save()
        );
        Ok(())
    }
}
