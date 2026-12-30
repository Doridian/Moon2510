//! ED9 starts with 314 structures and 22 scripted vehicles.
use super::{
    Appearance, Land, Layer, Mission, Parameters, PlacementKind, Player, Pos, Roster, Session,
    World, invalid,
};
use crate::{archive::Archive, eco::startup::audit_with_assets, parameters::ED_BUILDER};
use std::io;

impl Session {
    pub fn ed9(
        land: Land,
        mission: &Mission,
        params: &Parameters,
        data: &Archive,
        seed: u64,
    ) -> io::Result<Self> {
        Self::ed9_with_roster(land, mission, params, data, seed).map(|v| v.0)
    }
    pub fn ed9_with_roster(
        land: Land,
        mission: &Mission,
        params: &Parameters,
        data: &Archive,
        seed: u64,
    ) -> io::Result<(Self, Roster)> {
        mission.validate_land(&land)?;
        let mut points = [Pos { x: 0, y: 0 }; 22];
        for (i, n) in (0..=8).chain(20..=31).enumerate() {
            let p = mission
                .point(n)
                .filter(|p| p.layer == Layer::Surface)
                .ok_or_else(|| invalid("missing ED9 point"))?;
            points[i] = Pos { x: p.x, y: p.y };
        }
        let start = mission
            .starts()
            .iter()
            .find(|p| p.slot == 2)
            .ok_or_else(|| invalid("missing ED9 landing zone"))?;
        points[21] = Pos {
            x: start.x,
            y: start.y,
        };
        let script = data.script("ls_ed_m09")?;
        let report = audit_with_assets(&script, mission, params, data)?;
        if report.funding != [(2, 18000), (3, 50000), (10, 0)].into()
            || report.spawns.len() != 22
            || report.unsupported.is_some()
        {
            return Err(invalid("unexpected ED9 opening"));
        }
        let mut world = World::new(land, seed);
        super::ed_landing(&mut world, params, &script, &report)?;
        let mut shape = super::structure_shapes(data, params);
        let mut roster = Roster::new();
        let error = |e: crate::world::Error| invalid(e.to_string());
        for (k, u) in mission.units_by_kind(|name| params.kind(name)) {
            if k != PlacementKind::Building || u.at.layer != Layer::Surface {
                return Err(invalid("unexpected ED9 object"));
            }
            let owner = match u.player {
                3 => Player(0),
                10 if u.entry == "LCBHQ" => Player(2),
                _ => return Err(invalid("unexpected ED9 owner")),
            };
            let at = Pos {
                x: u.at.x,
                y: u.at.y,
            };
            let id = world
                .hostile_outpost(owner, at, false, shape(u)?)
                .map_err(error)?;
            world
                .set_initial_profile(id, params.placed_combat(u)?, u.hp)
                .map_err(error)?;
            roster.push((
                id,
                owner,
                Appearance {
                    hull: u.entry.clone(),
                    parts: std::array::from_fn(|i| u.parts.get(i).cloned()),
                },
            ));
        }
        let profiles = [
            params.combat_with_shield(
                "LCUCU3",
                &[
                    "LCWHL2".into(),
                    "LCWHL2".into(),
                    "LCWSL2".into(),
                    "LCBANNER".into(),
                ],
                3,
            )?,
            params.combat_with_shield("LCUHT1", &["LCWHC1".into()], 3)?,
            params.combat_with_shield(ED_BUILDER, &[], 3)?,
            params.combat_with_shield("EDUSPY1", &[], 3)?,
            params.combat_with_shield(
                "EDUBT2",
                &[
                    "EDWHL3".into(),
                    "EDWHL3".into(),
                    "EDBANNER".into(),
                    "EDWSL3".into(),
                ],
                3,
            )?,
            params.combat_with_shield("EDUMW3", &["EDCAA1".into()], 1)?,
        ];
        for (i, s) in report.spawns.into_iter().enumerate() {
            let idx = if i < 2 { 3 } else { 4 + i % 2 };
            let at = Pos {
                x: s.at.x,
                y: s.at.y,
            };
            let parts = s.parts.iter().flatten().cloned().collect::<Vec<_>>();
            if s.player != 2
                || s.at.layer != Layer::Surface
                || s.hull != ["EDUSPY1", "EDUBT2", "EDUMW3"][idx - 3]
                // These guns have no airborne targets in ED9 but still
                // contribute to the script's weapon-count mask (#541).
                || idx == 5 && parts != ["EDCAA1"]
                || params.combat_with_shield(&s.hull, &parts, s.shield)? != profiles[idx]
            {
                return Err(invalid("unexpected ED9 escort"));
            }
            let id = world
                .spawn_profile(Player(1), at, profiles[idx], 100)
                .map_err(error)?;
            roster.push((
                id,
                Player(1),
                Appearance {
                    hull: s.hull,
                    parts: s.parts,
                },
            ));
        }
        params.validate_ed_timing()?;
        let g = Session::start_ed9(world, params.ed7_recipe()?, points, profiles)?;
        Ok((g, roster))
    }
}
#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_ed9_opens() -> io::Result<()> {
    let data = Archive::open(std::path::Path::new(&std::env::var_os("MOON_WD").unwrap()))?;
    let (m, l) = data.mission("!ds_edmission9")?;
    let params = data.parameters()?;
    let g = Session::ed9(l.clone(), &m, &params, &data, 12)?.with_fog()?;
    // No aircraft in the opening, or in either LC reinforcement profile.
    assert!(g.world().units().all(|u| !u.is_aircraft()));
    for hull in ["LCUCU3", "LCUHT1", "EDUBU1", "EDUSPY1", "EDUBT2", "EDUMW3"] {
        assert_eq!(params.aircraft_rotor(hull), None);
    }
    assert!(matches!(
        params.air_weapon(&["EDCAA1".into()])?,
        crate::world::AirWeapon::Separate(_)
    ));
    assert_eq!(
        g.world()
            .construction_cost(crate::world::Building::LandingZone),
        Some(500)
    );
    assert_eq!(g.world().units().count(), 336);
    assert_eq!(Session::restore(l, &g.save())?.save(), g.save());
    Ok(())
}
