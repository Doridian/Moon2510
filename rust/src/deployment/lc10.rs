//! The LC finale has a surface siege, a smaller underground garrison
//! and two columns of ED reinforcements. Keep the scripted order of mounts.
use super::{Appearance, Layer, Mission, Parameters, Pos, Session, World, invalid};
use crate::world::{Combat, Relief};
use std::io;

pub fn lc10_design(i: usize) -> Option<Appearance> {
    let (hull, parts) = match i {
        0..=2 => (
            "UCSUHL3",
            ["UCSWBHP3", "", ["UCSBANNER", "UCSWSSP2", "UCSWSH3"][i], ""],
        ),
        3..=5 => return super::lc8_design(10 + i - 3),
        6..=7 => (
            "UCSUBL2",
            [
                "UCSWBHP3",
                "UCSBANNER",
                if i == 6 { "UCSBANNER" } else { "UCSWSH3" },
                "",
            ],
        ),
        8 => ("UCSUBL2", ["UCSWBHC2", "UCSWSSR3", "UCSBANNER", ""]),
        9 => ("UCSUBL2", ["UCSWBHG2", "UCSWSSR3", "UCSWSH3", ""]),
        10..=11 => (
            "EDUHT1",
            [
                "EDWHC2",
                "",
                if i == 10 { "EDBANNER" } else { "EDWSR3" },
                "",
            ],
        ),
        12 => ("EDUBT2", ["EDWHC2", "EDWHC2", "EDBANNER", "EDSCREAMER3"]),
        13 => ("EDUHT3", ["EDWHC2", "", "EDWSR3", ""]),
        14 => ("EDUBT2", ["EDWHR1", "EDWHR1", "", ""]),
        _ => return None,
    };
    Some(Appearance {
        hull: hull.into(),
        parts: parts.map(|k| (!k.is_empty()).then(|| k.into())),
    })
}
pub(super) fn relief(world: World, m: &Mission, params: &Parameters) -> io::Result<Session> {
    let mut points = [Pos { x: 0, y: 0 }; 47];
    for (p, i) in points.iter_mut().zip((0..42).chain(50..54)) {
        let at = m
            .point(i)
            .filter(|a| {
                a.layer
                    == if (1..=3).contains(&i) {
                        Layer::Tunnel
                    } else {
                        Layer::Surface
                    }
            })
            .ok_or_else(|| invalid(format!("missing LC10 point {i}")))?;
        *p = Pos { x: at.x, y: at.y };
    }
    let start = m
        .starts()
        .iter()
        .find(|s| s.slot == 2)
        .ok_or_else(|| invalid("missing ED support start"))?;
    points[46] = Pos {
        x: start.x,
        y: start.y,
    };
    let mut profiles = Vec::<Combat>::new();
    for i in 0..15 {
        let d = lc10_design(i).ok_or_else(|| invalid("unknown LC10 design"))?;
        let c = params
            .combat_with_shield(
                &d.hull,
                &d.parts.into_iter().flatten().collect::<Vec<_>>(),
                if (10..=11).contains(&i) { 2 } else { 3 },
            )
            .map_err(|e| invalid(format!("LC10 profile {i}: {e}")))?;
        profiles.push(c);
    }
    let kit = Relief::new(
        points,
        profiles
            .try_into()
            .map_err(|_| invalid("incomplete LC10 designs"))?,
    );
    Session::start_lc10(world, kit, params.lc8_defender()?)
}

#[test]
#[ignore = "set MOON_WD to WDFiles"]
fn installed_lc10_deployment() -> io::Result<()> {
    let a =
        crate::archive::Archive::open(std::path::Path::new(&std::env::var_os("MOON_WD").unwrap()))?;
    let (m, l) = a.mission("!ds_lcmission10")?;
    let (g, roster) = Session::lc10_with_roster(l, &m, &a.parameters()?, &a, 12)?;
    assert_eq!(roster.len(), 782);
    let bytes = g.save();
    assert_eq!(
        Session::restore(g.world().land().clone(), &bytes)?.save(),
        bytes
    );
    Ok(())
}
