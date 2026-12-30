use super::{
    Appearance, Land, Layer, Mission, Parameters, PlacementKind, Player, Pos, Roster, Session,
    World, invalid,
};
use crate::archive::Archive;
use std::io;
impl Session {
    pub fn tutorial_ed2(
        land: Land,
        mission: &Mission,
        params: &Parameters,
        data: &Archive,
        seed: u64,
    ) -> io::Result<Self> {
        Ok(Self::salvage_roster(land, mission, params, data, seed)?.0)
    }
    pub fn salvage_roster(
        land: Land,
        mission: &Mission,
        params: &Parameters,
        data: &Archive,
        seed: u64,
    ) -> io::Result<(Self, Roster)> {
        mission.validate_land(&land)?;
        // Assign stable IDs by role, independent of .mis object order.
        let roster = [
            (2, "EDBPP", ""),
            (2, "EDBUC", ""),
            (2, "EDUOH1", "EDSCREAMER1"),
            (2, "EDUOH1", "EDSCREAMER1"),
            (2, "EDUOH1", "EDSCREAMER1"),
            (1, "EDBHQ", ""),
            (1, "EDBPP", ""),
            (4, "EDUOH1", "EDSBC1"),
            (3, "EDUOH1", "EDREPAIR2"),
            (3, "EDUHT3", "EDWHI2"),
            (1, "EDBPP", ""),
            (1, "EDUOH1", "EDSCA1"),
            (1, "EDUOH1", "EDSCA1"),
            (1, "EDUOH1", "EDSCA1"),
            (1, "EDBAB", ""),
        ];
        let mut objects: Vec<_> = mission.units_by_kind(|s| params.kind(s)).collect();
        // The first power plant belongs to the last lesson beside the HQ.
        objects.sort_by_key(|(_, u)| (u.at.y, u.at.x));
        let mut w = World::for_script(land, seed);
        let mut shapes = super::structure_shapes(data, params);
        let mut looks = Roster::new();
        for (slot, hull, part) in roster {
            let i = objects
                .iter()
                .position(|(_, u)| {
                    u.player == slot
                        && u.entry == hull
                        && u.parts.first().map_or("", String::as_str) == part
                })
                .ok_or_else(|| invalid("missing salvage actor"))?;
            let (kind, u) = objects.remove(i);
            if u.at.layer != Layer::Surface
                || u.hp != 100
                || u.parts.len() != usize::from(!part.is_empty())
            {
                return Err(invalid("unexpected salvage actor"));
            }
            let owner = match slot {
                1 => Player(0),
                2 => Player(1),
                _ => Player(2),
            };
            let at = Pos {
                x: u.at.x,
                y: u.at.y,
            };
            let profile = params.placed_combat(u)?;
            let error = |e: crate::world::Error| invalid(e.to_string());
            let id = if kind == PlacementKind::Building {
                let id = w
                    .hostile_outpost(owner, at, false, shapes(u)?)
                    .map_err(error)?;
                w.set_initial_profile(id, profile, 100).map_err(error)?;
                id
            } else {
                w.spawn_profile(owner, at, profile, 100).map_err(error)?
            };
            looks.push((
                id,
                owner,
                Appearance {
                    hull: hull.into(),
                    parts: std::array::from_fn(|i| u.parts.get(i).cloned()),
                },
            ));
        }
        if !objects.is_empty() {
            return Err(invalid("unexpected salvage roster"));
        }
        Ok((Self::start_salvage(w)?, looks))
    }
}
