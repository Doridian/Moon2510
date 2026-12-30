//! LS_UCS_M06. Issue the builder last so new production follows its ID.
use super::*;
use crate::archive::Archive;
impl Session {
    pub fn ucs6(
        land: Land,
        mission: &Mission,
        params: &Parameters,
        data: &Archive,
        seed: u64,
    ) -> io::Result<Self> {
        Self::ucs6_with_roster(land, mission, params, data, seed).map(|(game, _)| game)
    }
    pub fn ucs6_with_roster(
        land: Land,
        mission: &Mission,
        params: &Parameters,
        data: &Archive,
        seed: u64,
    ) -> io::Result<(Self, Roster)> {
        mission.validate_land(&land)?;
        let mut points = [Pos { x: 0, y: 0 }; 50];
        for (i, at) in points.iter_mut().enumerate() {
            let p = mission
                .point(i as u32)
                .filter(|p| p.layer == Layer::Surface)
                .ok_or_else(|| invalid(format!("missing UCS6 point {i}")))?;
            *at = Pos { x: p.x, y: p.y };
        }
        let mut world = World::for_script(land, seed);
        let report = super::conquest::ucs_opening(&mut world, mission, params, data, "ls_ucs_m06")?;
        if report.unsupported.is_some()
            || report.wait.is_none()
            || report.funding != [(1, 20_000), (2, 50_000), (3, 100_000)].into()
            || !report.spawns.is_empty()
        {
            return Err(invalid("unexpected UCS6 opening state"));
        }
        let mut kit = params.conquest_kit()?;
        kit.vehicle = params.ucs5_guard()?;
        let mut roster = Roster::new();
        let mut shape = super::structure_shapes(data, params);
        let mut builder = None;
        for u in mission
            .placements()
            .iter()
            .filter(|u| u.hp > 0 && u.player != 0)
        {
            let owner = match (u.player, u.at.layer) {
                (1, Layer::Surface) => Player(1),
                (2, Layer::Surface) => Player(0),
                (3, Layer::Surface) => Player(2),
                _ => return Err(invalid("unexpected UCS6 placement")),
            };
            let at = Pos {
                x: u.at.x,
                y: u.at.y,
            };
            let appearance = Appearance {
                hull: u.entry.clone(),
                parts: std::array::from_fn(|i| u.parts.get(i).cloned()),
            };
            let combat = params.placed_combat(u)?;
            if owner == Player(1) && u.entry == "UCSUBU1" {
                if u.hp != 100 || builder.replace((at, appearance)).is_some() {
                    return Err(invalid("invalid UCS6 builder"));
                }
                kit.builder = combat;
                continue;
            }
            let setup =
                |e: crate::world::Error| invalid(format!("UCS6 {} at {at:?}: {e}", u.entry));
            let id = match params
                .kind(&u.entry)
                .and_then(PlacementKind::from_parameter_kind)
            {
                Some(PlacementKind::Vehicle) => world.spawn(owner, at),
                Some(PlacementKind::Building) => world.hostile_outpost(owner, at, false, shape(u)?),
                None => return Err(invalid("unknown UCS6 object")),
            }
            .map_err(setup)?;
            world.set_initial_profile(id, combat, u.hp).map_err(setup)?;
            roster.push((id, owner, appearance));
        }
        let profiles = [
            params.combat_with_shield("EDUMM11", &[], 0)?,
            params.combat_with_shield("EDUHT3", &["EDWHC2".into(), "EDWSR3".into()], 3)?,
            params.combat_with_shield("EDUHT3", &["EDWHC2".into(), "EDBANNER".into()], 3)?,
            params.combat_with_shield("LCUCR3", &["LCWHL2".into(), "LCBANNER".into()], 3)?,
        ];
        let (at, appearance) = builder.ok_or_else(|| invalid("missing UCS6 builder"))?;
        let game = Self::start_ucs6(world, kit, profiles, points, at)?;
        let id = game
            .world()
            .unit_at(at)
            .ok_or_else(|| invalid("missing UCS6 constructor"))?
            .id();
        roster.push((id, Player(1), appearance));
        Ok((game, roster))
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_ucs6_opens() -> io::Result<()> {
        let data = Archive::open(std::path::Path::new(&std::env::var_os("MOON_WD").unwrap()))?;
        let (m, l) = data.mission("!ds_ucsmission6")?;
        let params = data.parameters()?;
        let (game, roster) = Session::ucs6_with_roster(l, &m, &params, &data, 12)?;
        // The ED flak tanks have no airborne targets, even after the convoy
        // and LC reinforcements arrive.
        for hull in roster
            .iter()
            .map(|(_, _, a)| a.hull.as_str())
            .chain(["EDUMM11", "EDUHT3", "LCUCR3"])
        {
            assert_eq!(params.aircraft_rotor(hull), None, "{hull}");
        }
        let w = game.world();
        assert_eq!(
            w.construction_cost(crate::world::Building::LandingZone),
            Some(500)
        );
        assert_eq!(w.conquest_counts(Player(0)), (42, 207));
        assert_eq!(w.conquest_counts(Player(1)), (13, 22));
        assert_eq!(w.conquest_counts(Player(2)), (0, 168));
        assert!(w.units().map(|u| u.id()).eq(roster.iter().map(|v| v.0)));
        assert_eq!(w.ucs6_trucks(), [None; 5]);
        assert_eq!(
            World::restore(w.land().clone(), &w.snapshot())
                .unwrap()
                .snapshot(),
            w.snapshot()
        );
        Ok(())
    }
}
