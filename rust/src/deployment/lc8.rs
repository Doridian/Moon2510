use super::{Appearance, Combat, Layer, Mission, Parameters, Pos, Session, World, invalid};
use std::io;

/// Spawn order within each of the three four-unit formations is significant.
pub fn lc8_design(i: usize) -> Option<Appearance> {
    let (hull, parts) = match i {
        0 => ("UCSUBL2", ["UCSWEQ2", "UCSBANNER", ""]),
        1 => ("UCSUA32", ["UCSWAPB2", "", ""]),
        2..=5 => (
            if i < 4 { "UCSUHL3" } else { "UCSUBL2" },
            [
                "UCSWBHP3",
                if i < 4 { "" } else { "UCSWSH3" },
                if i.is_multiple_of(2) {
                    "UCSBANNER"
                } else {
                    "UCSWSSR3"
                },
            ],
        ),
        6..=9 => (
            "UCSU4L3",
            [
                "UCSWDHP2",
                match i {
                    6 => "UCSBANNER",
                    8 => "UCSWSSP2",
                    _ => "UCSWSSR3",
                },
                "",
            ],
        ),
        10..=11 => (
            "UCSUHL3",
            [
                "UCSWBHC2",
                "",
                if i == 10 { "UCSBANNER" } else { "UCSWSH3" },
            ],
        ),
        12..=13 => ("UCSUBL2", ["UCSWBHG2", "UCSWSSR3", ""]),
        _ => return None,
    };
    Some(Appearance {
        hull: hull.into(),
        parts: std::array::from_fn(|i| {
            parts
                .get(i)
                .filter(|n| !n.is_empty())
                .map(|n| n.to_string())
        }),
    })
}
pub(super) fn invasion(world: World, m: &Mission, params: &Parameters) -> io::Result<Session> {
    let mut points = [Pos { x: 0, y: 0 }; 12];
    for (p, i) in points.iter_mut().zip((0..8).chain(10..14)) {
        let at = m
            .point(i)
            .filter(|a| a.layer == if i < 8 { Layer::Surface } else { Layer::Tunnel })
            .ok_or_else(|| invalid(format!("missing LC8 point {i}")))?;
        *p = Pos { x: at.x, y: at.y };
    }
    let mut profiles = Vec::<Combat>::new();
    for i in 0..14 {
        let d = lc8_design(i).ok_or_else(|| invalid("invalid LC8 wave design"))?;
        profiles.push(params.combat_with_shield(
            &d.hull,
            &d.parts.into_iter().flatten().collect::<Vec<_>>(),
            if i == 1 { 0 } else { 3 },
        )?);
    }
    Session::start_lc8(
        world,
        points,
        profiles
            .try_into()
            .map_err(|_| invalid("missing LC8 wave profiles"))?,
        params.lc8_defender()?,
    )
}
#[test]
#[ignore = "set MOON_WD to WDFiles"]
fn installed_lc8_deployment() -> io::Result<()> {
    let a =
        crate::archive::Archive::open(std::path::Path::new(&std::env::var_os("MOON_WD").unwrap()))?;
    let (m, l) = a.mission("!ds_lcmission8")?;
    let (g, roster) = Session::lc8_with_roster(l, &m, &a.parameters()?, &a, 12)?;
    assert_eq!(roster.len(), 153);
    let s = g.save();
    assert_eq!(Session::restore(g.world().land().clone(), &s)?.save(), s);
    Ok(())
}
