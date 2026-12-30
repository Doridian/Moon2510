//! The player always drives the base map. The remote level contains a
//! single receiving landing zone and no enemies, production or movement.
use super::{
    Appearance, Land, Layer, Mission, Parameters, PlacementKind, Player, Pos, Roster, Session,
    World, invalid,
};
use crate::archive::Archive;
use std::io;

fn only<'a>(
    m: &'a Mission,
    p: &Parameters,
    kind: PlacementKind,
    key: &str,
) -> io::Result<&'a crate::mission::Placement> {
    let mut all = m.units_by_kind(|n| p.kind(n));
    let (k, u) = all
        .next()
        .ok_or_else(|| invalid("missing transport lesson unit"))?;
    if k != kind
        || !u.entry.eq_ignore_ascii_case(key)
        || u.player != 2
        || u.hp != 100
        || u.at.layer != Layer::Surface
        || all.next().is_some()
    {
        return Err(invalid("unexpected transport lesson unit"));
    }
    Ok(u)
}

impl Session {
    pub fn tutorial_ed3(
        land: Land,
        m: &Mission,
        p: &Parameters,
        data: &Archive,
        seed: u64,
    ) -> io::Result<Self> {
        Self::tutorial_ed3_with_roster(land, m, p, data, seed).map(|a| a.0)
    }
    pub fn tutorial_ed3_with_roster(
        land: Land,
        m: &Mission,
        p: &Parameters,
        data: &Archive,
        seed: u64,
    ) -> io::Result<(Self, Roster)> {
        m.validate_land(&land)?;
        let u = only(m, p, PlacementKind::Vehicle, "EDUBU1")?;
        let at = Pos {
            x: u.at.x,
            y: u.at.y,
        };
        let mut w = World::for_script(land, seed);
        let id = w
            .spawn_profile(Player(1), at, p.placed_combat(u)?, 100)
            .map_err(|e| invalid(e.to_string()))?;
        let roster = vec![(
            id,
            Player(1),
            Appearance {
                hull: u.entry.clone(),
                parts: std::array::from_fn(|i| u.parts.get(i).cloned()),
            },
        )];

        let (surface, land) = data.mission("!TutorialED3")?;
        surface.validate_land(&land)?;
        let pad = only(&surface, p, PlacementKind::Building, "EDBLZ")?;
        let dest = Pos {
            x: pad.at.x,
            y: pad.at.y,
        };
        let shape = super::structure_shapes(data, p)(pad)?;
        if !shape.fits(dest, land.width(), land.height(), land.border()) {
            return Err(invalid("invalid receiving zone"));
        }
        let remote = World::for_script(land, seed);
        let drop = crate::world::tutorial_ed3_exit(&remote, shape, dest)
            .ok_or_else(|| invalid("no dry unloading tile"))?;
        Ok((
            Self::start_tutorial_ed3(w, p.tutorial_landing()?, drop)?,
            roster,
        ))
    }
}
