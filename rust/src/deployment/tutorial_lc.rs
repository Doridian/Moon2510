//! TutorialLC uses slots 1 and 3, not the campaign's default ED opponent.
use super::{
    Appearance, Land, Layer, Mission, Parameters, PlacementKind, Player, Pos, Roster, Session,
    World, invalid, structure_shapes,
};
use crate::{archive::Archive, eco::startup};
use std::io;

impl Session {
    pub fn tutorial_lc(
        land: Land,
        m: &Mission,
        p: &Parameters,
        data: &Archive,
        seed: u64,
    ) -> io::Result<Self> {
        Self::tutorial_lc_with_roster(land, m, p, data, seed).map(|(game, _)| game)
    }
    pub fn tutorial_lc_with_roster(
        land: Land,
        m: &Mission,
        p: &Parameters,
        data: &Archive,
        seed: u64,
    ) -> io::Result<(Self, Roster)> {
        m.validate_land(&land)?;
        let start = |slot| {
            m.starts()
                .iter()
                .find(|s| s.slot == slot)
                .map(|s| Pos { x: s.x, y: s.y })
                .ok_or_else(|| invalid("missing LC tutorial start"))
        };
        let starts = [start(3)?, start(1)?];
        let report = startup::audit_with_assets(&data.script("TutorialLCmis")?, m, p, data)?;
        if report.unsupported.is_some()
            || report.wait != Some(100)
            || report.goals.len() != 8
            || !report.spawns.is_empty()
            || report.timers != [100, 0, 0, 0, 0, 0, 0, 0]
            || report.funding != [(1, 10000), (3, 20000)].into()
        {
            return Err(invalid("unexpected LC tutorial opening"));
        }
        let mut world = World::for_script(land, seed);
        let mut roster = Roster::new();
        let mut shape = structure_shapes(data, p);
        for (kind, u) in m.units_by_kind(|n| p.kind(n)) {
            let player = match u.player {
                1 => Player(0),
                3 => Player(1),
                _ => return Err(invalid("unknown LC tutorial player")),
            };
            if u.at.layer != Layer::Surface {
                return Err(invalid("expected surface units"));
            }
            let at = Pos {
                x: u.at.x,
                y: u.at.y,
            };
            let combat = p.placed_combat(u)?;
            let setup =
                |e: crate::world::Error| invalid(format!("LC tutorial {} at {at:?}: {e}", u.entry));
            let id = match kind {
                PlacementKind::Vehicle => world
                    .spawn_profile(player, at, combat, u.hp)
                    .map_err(setup)?,
                PlacementKind::Building => {
                    let id = world.ucs7_outpost(player, at, shape(u)?).map_err(setup)?;
                    world.set_initial_profile(id, combat, u.hp).map_err(setup)?;
                    id
                }
            };
            roster.push((
                id,
                player,
                Appearance {
                    hull: u.entry.clone(),
                    parts: std::array::from_fn(|i| u.parts.get(i).cloned()),
                },
            ));
        }
        let spare = p.combat("LCULU1", &["LCWCH1".into()])?;
        Ok((
            Self::start_tutorial_lc(world, starts, spare, p.lc7_plans(data)?, p.lc_defender()?)?,
            roster,
        ))
    }
}
#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_tutorial_lc_opening() -> io::Result<()> {
    let data = Archive::open(std::path::Path::new(&std::env::var_os("MOON_WD").unwrap()))?;
    let (m, l) = data.mission("!TutorialLC")?;
    let (g, roster) = Session::tutorial_lc_with_roster(l, &m, &data.parameters()?, &data, 12)?;
    assert_eq!(roster.len(), 15);
    let g = g.with_fog()?;
    assert!(Session::restore(g.world().land().clone(), &g.save())?.save() == g.save());
    Ok(())
}
