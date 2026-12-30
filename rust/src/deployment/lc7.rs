//! DS LC slot six. The LC surface starts empty. Orbital construction
//! must establish a foothold before the installed mission's deadline.
use super::{
    Appearance, Combat, Land, Layer, Mission, Parameters, PlacementKind, Player, Pos, Roster,
    Session, World, invalid, structure_shapes,
};
use crate::{archive::Archive, eco::startup};
use std::io;

const ED: Player = Player(0);

const RESEARCH: Player = Player(2);

fn points(m: &Mission) -> io::Result<[Pos; 12]> {
    let mut points = [Pos { x: 0, y: 0 }; 12];
    for (point, i) in points.iter_mut().zip([0, 1, 2, 3, 4, 5, 6, 10, 11, 12]) {
        let p = m
            .point(i)
            .filter(|p| p.layer == Layer::Surface)
            .ok_or_else(|| invalid(format!("missing LC7 point {i}")))?;
        *point = Pos { x: p.x, y: p.y };
    }
    for (point, slot) in points[10..].iter_mut().zip([0, 3]) {
        let p = m
            .starts()
            .iter()
            .find(|p| p.slot == slot)
            .ok_or_else(|| invalid(format!("missing LC7 start {slot}")))?;
        *point = Pos { x: p.x, y: p.y };
    }
    Ok(points)
}

fn profiles(p: &Parameters) -> io::Result<[Combat; 3]> {
    Ok([
        p.combat("EDUA22", &["EDWAR2".into()])?,
        p.combat_with_shield(
            "EDUBT2",
            &["EDWHC1".into(), "EDBANNER".into(), "EDWSR3".into()],
            3,
        )?,
        p.combat_with_shield(
            "EDUBT2",
            &[
                "EDWHC1".into(),
                "EDWHC1".into(),
                "EDWSR3".into(),
                "EDSCREAMER3".into(),
            ],
            3,
        )?,
    ])
}

impl Session {
    pub fn lc7(
        land: Land,
        mission: &Mission,
        params: &Parameters,
        data: &Archive,
        seed: u64,
    ) -> io::Result<Self> {
        Self::lc7_with_roster(land, mission, params, data, seed).map(|(game, _)| game)
    }

    pub fn lc7_with_roster(
        land: Land,
        mission: &Mission,
        params: &Parameters,
        data: &Archive,
        seed: u64,
    ) -> io::Result<(Self, Roster)> {
        mission.validate_land(&land)?;
        let points = points(mission)?;
        let report =
            startup::audit_with_assets(&data.script("ds_lc_m0701")?, mission, params, data)?;
        if report.unsupported.is_some()
            || !report.spawns.is_empty()
            || report.wait != Some(1)
            || report.funding != [(0, 300000), (2, 120000), (3, 30000)].into()
            || report.timers != [0; 8]
        {
            return Err(invalid("unexpected LC7 opening state"));
        }

        let mut world = World::for_script(land, seed);
        let mut roster = Roster::new();
        let mut labs = std::collections::BTreeSet::new();
        let mut shape = structure_shapes(data, params);

        for (kind, u) in mission.units_by_kind(|key| params.kind(key)) {
            if u.hp == 0 {
                continue;
            }
            let player = match (u.player, u.at.layer) {
                (2, Layer::Surface) => ED,
                (0, Layer::Surface) if kind == PlacementKind::Building => RESEARCH,
                _ => return Err(invalid("unexpected LC7 placement")),
            };
            let at = Pos {
                x: u.at.x,
                y: u.at.y,
            };
            let setup = |e: crate::world::Error| invalid(format!("LC7 {} at {at:?}: {e}", u.entry));

            let id = match kind {
                PlacementKind::Vehicle => world.spawn(player, at),
                PlacementKind::Building => {
                    world.hostile_outpost(player, at, player == RESEARCH, shape(u)?)
                }
            }
            .map_err(setup)?;
            world
                .set_initial_profile(id, params.placed_combat(u)?, u.hp)
                .map_err(setup)?;
            if kind == PlacementKind::Vehicle {
                world
                    .configure_aviation(
                        id,
                        params.aircraft_rotor(&u.entry),
                        params.air_weapon(&u.parts)?,
                    )
                    .map_err(setup)?;
            } else if player == RESEARCH && u.entry.eq_ignore_ascii_case("EDBRC") {
                labs.insert(id);
            }
            roster.push((
                id,
                player,
                Appearance {
                    hull: u.entry.clone(),
                    parts: std::array::from_fn(|i| u.parts.get(i).cloned()),
                },
            ));
        }

        for &p in &points[7..10] {
            if !world.unit_at(p).is_some_and(|u| labs.remove(&u.id())) {
                return Err(invalid("missing or duplicate LC7 research station"));
            }
        }
        if !labs.is_empty() || !world.standable(points[10]) || world.unit_at(points[10]).is_some() {
            return Err(invalid("invalid LC7 artefact site"));
        }
        Ok((
            Self::start_lc7(
                world,
                points,
                profiles(params)?,
                params.lc7_plans(data)?,
                params.lc7_defender()?,
            )?,
            roster,
        ))
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_lc7_empty_foothold_and_labs() -> io::Result<()> {
        let data = Archive::open(std::path::Path::new(&std::env::var_os("MOON_WD").unwrap()))?;
        let params = data.parameters()?;
        let (mission, land) = data.mission("!ds_lcmission7")?;
        let (game, roster) = Session::lc7_with_roster(land, &mission, &params, &data, 12)?;
        let w = game.world();
        assert_eq!(
            w.units()
                .filter(|u| u.is_dormant() && u.player() == RESEARCH)
                .count(),
            6
        );
        assert_eq!(w.conquest_counts(ED), (32, 218));
        assert_eq!(w.conquest_counts(Player(1)), (0, 0));
        assert_eq!(w.units().filter(|u| u.is_aircraft()).count(), 17);
        assert!(
            w.units()
                .map(|u| (u.id(), u.player()))
                .eq(roster.iter().map(|(id, p, _)| (*id, *p)))
        );
        assert!(profiles(&params)?.iter().all(|p| p.weapon.is_some()));
        let bytes = game.save();
        assert_eq!(Session::restore(w.land().clone(), &bytes)?.save(), bytes);
        Ok(())
    }
}
