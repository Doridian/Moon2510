//! LC9 starts with three borrowed ion tanks and a technician. These
//! designations come from the script's recorded point lookups.
use super::{Appearance, Layer, Mission, Parameters, Pos, Roster, Session, World, invalid};
use crate::world::{Golan, UnitId};
use std::io;

pub fn lc9_design(i: usize) -> Option<Appearance> {
    let index = *[10, 11, 12, 13, 6, 7, 8, 9, 2, 3].get(i)?;
    super::lc8_design(index)
}
pub(super) fn golan(
    world: World,
    m: &Mission,
    params: &Parameters,
    roster: &Roster,
) -> io::Result<Session> {
    let mut points = [Pos { x: 0, y: 0 }; 15];
    for (i, p) in points[..14].iter_mut().enumerate() {
        let at = m
            .point(i as u32)
            .filter(|p| p.layer == Layer::Surface)
            .ok_or_else(|| invalid("missing LC9 surface point"))?;
        *p = Pos { x: at.x, y: at.y };
    }
    let start = m
        .starts()
        .iter()
        .find(|s| s.slot == 0)
        .ok_or_else(|| invalid("missing support start"))?;
    points[14] = Pos {
        x: start.x,
        y: start.y,
    };
    let at = |n: usize, name: &str| -> io::Result<UnitId> {
        let u = world
            .unit_at(points[n])
            .ok_or_else(|| invalid("missing LC9 mission unit"))?;
        let d = roster
            .iter()
            .find(|(id, _, _)| *id == u.id())
            .map(|(_, _, d)| d)
            .ok_or_else(|| invalid("incomplete LC9 roster"))?;
        if !d.hull.eq_ignore_ascii_case(name)
            || n < 3
                && !d.parts[0]
                    .as_deref()
                    .is_some_and(|name| name.eq_ignore_ascii_case("EDWSI1"))
        {
            return Err(invalid("unrecognized LC9 mission unit"));
        }
        Ok(u.id())
    };
    let tracked = [
        at(0, "EDUMW3")?,
        at(1, "EDUMW3")?,
        at(2, "EDUMW3")?,
        at(3, "EDUSPY1")?,
        at(10, "UCSBHQ")?,
    ];
    let mut profiles = vec![];
    for i in 0..10 {
        let d = lc9_design(i).ok_or_else(|| invalid("unknown LC9 wave"))?;
        profiles.push(params.combat_with_shield(
            &d.hull,
            &d.parts.into_iter().flatten().collect::<Vec<_>>(),
            if i < 8 { 3 } else { 2 },
        )?);
    }
    let (threshold, recovers) = params.lc9_ion()?;
    let g = Golan {
        points,
        tracked,
        profiles: profiles
            .try_into()
            .map_err(|_| invalid("missing LC9 wave profiles"))?,
        threshold,
        recovers,
        damage: 0,
        issued: [0; 2],
        arrivals: Default::default(),
    };
    Session::start_lc9(world, g, params.lc8_defender()?)
}
#[test]
#[ignore = "set MOON_WD to WDFiles"]
fn installed_lc9_deployment() -> io::Result<()> {
    let a =
        crate::archive::Archive::open(std::path::Path::new(&std::env::var_os("MOON_WD").unwrap()))?;
    let (m, l) = a.mission("!ds_lcmission9")?;
    let (g, roster) = Session::lc9_with_roster(l, &m, &a.parameters()?, &a, 12)?;
    assert_eq!(roster.len(), 564);
    let s = g.save();
    assert_eq!(Session::restore(g.world().land().clone(), &s)?.save(), s);
    Ok(())
}
