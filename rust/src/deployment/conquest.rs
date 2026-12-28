//! The UCS3 surface branch keeps the two opposing armies. Map installations
//! are static, single-tile targets. Slot six outposts join the enemy later.
use super::{
    Appearance, Land, Layer, Mission, Parameters, PlacementKind, Player, Pos, Roster, Session,
    World, invalid,
};
use crate::archive::Archive;
use crate::world::Error;
use std::io;

fn placement(e: Error) -> io::Error {
    invalid(e.to_string())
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
        let mut world = World::new(land, seed);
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
                    let id = world.outpost(at, dormant).map_err(placement)?;
                    if dormant {
                        let mesh = data.mesh(
                            params
                                .mesh_name(&unit.entry)
                                .ok_or_else(|| invalid("missing outpost mesh"))?,
                        )?;
                        let index = outposts
                            .iter()
                            .position(|p| {
                                mesh.occupies(
                                    unit.facing,
                                    i32::from(p.x) - i32::from(at.x),
                                    i32::from(p.y) - i32::from(at.y),
                                )
                            })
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
        let aircraft = |weapon: &str| params.combat_with_shield("UCSUA13", &[weapon.into()], 1);
        let game = Self::start_conquest(
            world,
            params.conquest_kit()?,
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
        let game = Session::ucs_conquest(land, &mission, &data.parameters()?, &data, 12)?;
        let w = game.world();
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
