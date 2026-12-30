//! UCS5. The gate belongs to slot eight. The human column starts below
//! ground while the rebel and LC bases remain separate opponents above.
use super::{
    Appearance, Land, Layer, Mission, Parameters, PlacementKind, Player, Pos, Roster, Session,
    World, invalid,
};
use crate::{archive::Archive, eco::startup};
use std::io;

impl Session {
    pub fn ucs5(
        land: Land,
        mission: &Mission,
        params: &Parameters,
        data: &Archive,
        seed: u64,
    ) -> io::Result<Self> {
        Self::ucs5_with_roster(land, mission, params, data, seed).map(|(game, _)| game)
    }

    pub fn ucs5_with_roster(
        land: Land,
        mission: &Mission,
        params: &Parameters,
        data: &Archive,
        seed: u64,
    ) -> io::Result<(Self, Roster)> {
        mission.validate_land(&land)?;
        let mut points = [Pos { x: 0, y: 0 }; 20];
        for (i, at) in points.iter_mut().enumerate() {
            let layer = if i < 2 { Layer::Tunnel } else { Layer::Surface };
            let p = mission
                .point(i as u32)
                .filter(|p| p.layer == layer)
                .ok_or_else(|| invalid(format!("missing UCS5 point {i}")))?;
            *at = Pos { x: p.x, y: p.y };
        }
        let report =
            startup::audit_with_assets(&data.script("ls_ucs_m05")?, mission, params, data)?;
        if report.unsupported.is_some()
            || report.wait.is_none()
            || report.funding != [(1, 15_000), (3, 100_000), (5, 100_000)].into()
            || report.spawns.len() != 8
        {
            return Err(invalid("unexpected UCS5 opening state"));
        }
        let setup = |e: crate::world::Error| invalid(e.to_string());
        let mut world = World::for_script(land, seed);
        world.setup_tunnels(&[points[0]]).map_err(setup)?;
        let mut shape = super::structure_shapes(data, params);
        let mut roster = Roster::new();
        let mut gate = [None; 2];
        for u in mission
            .placements()
            .iter()
            .filter(|u| u.hp > 0 && u.player != 0)
        {
            let at = Pos {
                x: u.at.x,
                y: u.at.y,
            };
            let owner = match (u.player, u.at.layer) {
                (8, layer) if at == points[0] => {
                    let (i, name) = match layer {
                        Layer::Surface => (0, "UCSBEN1"),
                        Layer::Tunnel => (1, "UCSBEN2"),
                    };
                    if u.entry != name || gate[i].replace(u.facing).is_some() {
                        return Err(invalid("invalid UCS5 gate"));
                    }
                    continue;
                }
                (5, Layer::Surface) => Player(0),
                (3, Layer::Surface) => Player(2),
                _ => return Err(invalid("unexpected UCS5 placement")),
            };
            let kind = params
                .kind(&u.entry)
                .and_then(PlacementKind::from_parameter_kind);
            let id = match kind {
                Some(PlacementKind::Vehicle) => world.spawn(owner, at),
                Some(PlacementKind::Building) => world.hostile_outpost(owner, at, false, shape(u)?),
                None => return Err(invalid("unknown UCS5 object")),
            }
            .map_err(setup)?;
            world
                .set_initial_profile(id, params.placed_combat(u)?, u.hp)
                .map_err(setup)?;
            roster.push((
                id,
                owner,
                Appearance {
                    hull: u.entry.clone(),
                    parts: std::array::from_fn(|i| u.parts.get(i).cloned()),
                },
            ));
        }
        if gate[0].is_none() || gate[0] != gate[1] {
            return Err(invalid("misaligned UCS5 tunnel entrance"));
        }

        // The eight scripted requests share one tile. All fit within the
        // first ring of PartAi::put_on_map_near in the installed tunnel.
        let origin = points[1];
        let mut ring = [
            (0, 0),
            (1, 0),
            (-1, 0),
            (0, 1),
            (0, -1),
            (1, 1),
            (-1, 1),
            (1, -1),
            (-1, -1),
        ]
        .into_iter()
        .filter_map(|(dx, dy)| {
            Some(Pos {
                x: origin.x.checked_add_signed(dx)?,
                y: origin.y.checked_add_signed(dy)?,
            })
        });
        for spawn in report.spawns {
            if spawn.player != 1 || Some(spawn.at) != mission.point(1) || spawn.hull != "UCSUHL3" {
                return Err(invalid("unexpected UCS5 escort"));
            }
            let at = ring
                .find(|&at| world.standable_on(Layer::Tunnel, at))
                .ok_or_else(|| invalid("blocked UCS5 tunnel deployment"))?;
            let parts = spawn.parts.iter().flatten().cloned().collect::<Vec<_>>();
            let combat = params.combat_with_shield(&spawn.hull, &parts, spawn.shield)?;
            let id = world.spawn_tunnel(Player(1), at).map_err(setup)?;
            world.set_initial_profile(id, combat, 100).map_err(setup)?;
            roster.push((
                id,
                Player(1),
                Appearance {
                    hull: spawn.hull,
                    parts: spawn.parts,
                },
            ));
        }
        let profiles = params.ucs5_raiders()?.map(|r| r.combat);
        let mut kit = params.conquest_kit()?;
        kit.vehicle = params.ucs5_guard()?;
        let game = Self::start_ucs5(world, kit, profiles, points)?;
        Ok((game, roster))
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_ucs5_opens() -> io::Result<()> {
        let dir = std::env::var_os("MOON_WD").unwrap();
        let data = Archive::open(std::path::Path::new(&dir))?;
        let (mission, land) = data.mission("!ds_ucsmission5")?;
        let params = data.parameters()?;
        let guard = params.ucs5_guard()?;
        let gun = guard.combat.weapon.unwrap();
        assert_eq!((guard.price, guard.ticks), (1400, 2000));
        assert_eq!((gun.range.tiles(), gun.damage), (25, 72));
        let (game, roster) = Session::ucs5_with_roster(land, &mission, &params, &data, 12)?;
        // UCS escorts and rebels have anti-air launchers. Check that the
        // opening column and all scripted arrivals stay on the ground.
        for hull in roster
            .iter()
            .map(|(_, _, a)| a.hull.as_str())
            .chain([crate::parameters::UCS_BUILDER])
            .chain(params.ucs5_raiders()?.map(|r| r.hull))
        {
            assert_eq!(params.aircraft_rotor(hull), None, "{hull}");
        }
        let w = game.world();
        assert_eq!(w.conquest_counts(Player(0)), (18, 25));
        assert_eq!(w.conquest_counts(Player(1)), (8, 0));
        assert_eq!(w.conquest_counts(Player(2)), (18, 95));
        assert_eq!(w.credits(Player(1)), 15_000);
        assert!(w.gates().eq([Pos { x: 101, y: 184 }]));
        assert!(w.units().map(|u| u.id()).eq(roster.iter().map(|a| a.0)));
        for (i, (id, _, appearance)) in roster.iter().skip(156).enumerate() {
            let escort = w.unit(*id).unwrap();
            assert_eq!(escort.layer(), Layer::Tunnel);
            assert_eq!(escort.player(), Player(1));
            assert_eq!(
                appearance.parts[2].as_deref(),
                Some(if i & 2 == 0 { "UCSBANNER" } else { "UCSWSMR1" })
            );
        }
        assert_eq!(
            Session::restore(w.land().clone(), &game.save())?.save(),
            game.save()
        );
        Ok(())
    }
}
