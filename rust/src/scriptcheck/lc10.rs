//! Check LC10 controls, marked units, support and assault waves against ECO.
use super::{Archive, Player, Result, automatic_orders, local_turn};
use crate::{Objective, Session};
use moon2510::{
    deployment::lc10_design,
    eco::lc10::{Event, Inputs, MissionRun},
    mission::{Location, Mission},
    world::{Unit, World},
};
use std::{
    io::{Write, stdout},
    path::Path,
};

const LC: Player = Player(1);
const UCS: Player = Player(0);

fn location(u: &Unit) -> Location {
    Location {
        x: u.pos().x,
        y: u.pos().y,
        layer: u.layer(),
    }
}
fn observe(w: &World) -> Inputs {
    Inputs {
        lc_buildings: w
            .units()
            .filter(|u| u.player() == LC && u.building().is_some())
            .count() as u32,
        ucs_buildings: w
            .units()
            .filter(|u| u.player() == UCS && u.building().is_some())
            .count() as u32,
        lc_armed: w.lc10_armed(LC),
        ucs_armed: w.lc10_armed(UCS),
        random: w.random_state(),
        missiles: w
            .lc10_missiles()
            .map(|id| id.and_then(|id| w.unit(id)).map(location)),
    }
}
fn waves(
    before: &World,
    w: &World,
    map: &Mission,
    events: &[Event],
    attack: &mut u32,
) -> Result<()> {
    let mut counts = before.lc10_issued();
    let mut random = before.random_state();
    let t = w.tick();
    let mut opening = 0;
    let mut route = None;
    for e in events {
        match e {
            Event::Deploy(req) => {
                let (group, index, origin) = match (req.player, t) {
                    (1, 405) => {
                        let n = opening;
                        opening += 1;
                        if n < 15 {
                            (0, n % 3, Some(3 - n % 3))
                        } else {
                            let i = [3, 4, 5, 5][(n - 15) % 4];
                            (0, i, Some(0))
                        }
                    }
                    (1, _) => {
                        let i = 6 + (counts[1] as usize % 4);
                        (1, i, Some(if i < 8 && t <= 60000 { 0 } else { 15 }))
                    }
                    (3, _) => (2, 10 + counts[2] as usize % 2, None),
                    (0, 90000) => (3, 12 + counts[3] as usize % 2, Some(0)),
                    (0, 90400) => (4, 14, Some(0)),
                    _ => return Err(format!("unexpected LC10 owner at {t}").into()),
                };
                let design = lc10_design(index).ok_or("unknown LC10 design")?;
                let valid = if let Some(i) = origin {
                    Some(req.at) == map.point(i as u32)
                } else {
                    map.starts()
                        .iter()
                        .any(|s| s.slot == 2 && s.x == req.at.x && s.y == req.at.y)
                };
                if !valid
                    || design.hull != req.hull
                    || design.parts != req.parts
                    || req.shield != if group == 2 { 2 } else { 3 }
                {
                    return Err(
                        format!("LC10 profile mismatch at {t} index {index}: {req:?}").into(),
                    );
                }
                route = match group {
                    0 if index >= 3 => Some(if index == 5 { 5 } else { 4 }),
                    3 => Some(if counts[3].is_multiple_of(4) { 40 } else { 41 }),
                    4 => Some(39),
                    _ => None,
                };
                counts[group] += 1;
            }
            Event::Random(r) => {
                random = *r;
                let n = (random >> 16) & 0x7fff;
                *attack = if t >= 60000 && (t - 60000).is_multiple_of(8000) {
                    9 + n % 6
                } else {
                    4 + n % 8
                };
            }
            Event::Attack(to) => {
                if map
                    .point(*attack)
                    .is_none_or(|p| (p.x, p.y) != (to.x, to.y))
                {
                    return Err(
                        format!("LC10 attack at {t}: {to:?}, expected point {attack}").into(),
                    );
                }
            }
            Event::Route(to) => {
                let mut expected = route.and_then(|i| map.point(i));
                if route == Some(39)
                    && let Some(dest) = &mut expected
                {
                    let n = counts[4] - 1;
                    let step = (n / 3) as u16;
                    let (dx, dy) = [(step, 0), (0, step), (step, step)][n as usize % 3];
                    dest.x += dx;
                    dest.y += dy;
                }
                if expected != Some(*to) {
                    return Err(format!("LC10 route at {t}: {to:?}, expected {route:?}").into());
                }
                route = None;
            }
            Event::Strike(to) => {
                let target = if t == 90400 {
                    route = Some(0);
                    15 + counts[4]
                } else {
                    20
                };
                if map.point(target) != Some(*to) {
                    return Err(format!("LC10 strike at {t}").into());
                }
            }
            _ => {}
        }
    }
    if random != w.random_state() || counts != w.lc10_issued() || route.is_some() {
        return Err(format!(
            "LC10 wave at {t}, expected {counts:?}, got {:?}",
            w.lc10_issued()
        )
        .into());
    }
    Ok(())
}
pub fn verify_lc10(dir: &Path) -> Result<()> {
    let mut attack = 2;
    let a = Archive::open(dir)?;
    let (map, land) = a.mission("!ds_lcmission10")?;
    let script = a.script("ds_lc_m1001")?;
    let mut eco = MissionRun::new(&script, &map)?;
    let mut game = Session::lc10(land, &map, &a.parameters()?, &a, 12)?.with_fog()?;
    let mut controls = false;
    let mut ai = false;
    game.capture_frames();
    while !game.finished() && game.world().tick() < 96000 {
        let turn = local_turn(&game, LC, automatic_orders(&game, LC))?;
        let start = game.world().clone();
        let mut before = &start;
        for (index, tick) in game.advance(turn)?.iter().enumerate() {
            let t = tick.number;
            let w = game.frame(index);
            let Objective::Lc10(goal) = game.frame_objective(index) else {
                return Err("missing LC10 objective".into());
            };
            let input = observe(before);
            let events = eco.step(input)?;
            for e in &events {
                match e {
                    Event::Controls(on) => controls = *on,
                    Event::EnemyAi(on) => ai = *on,
                    _ => {}
                }
            }
            if !events.is_empty()
                || w.last_issued() != before.last_issued()
                || w.lc10_issued() != before.lc10_issued()
            {
                waves(before, w, &map, &events, &mut attack)?;
            }
            if before.units().count() != w.units().count()
                || before.last_issued() != w.last_issued()
            {
                for u in before.units().filter(|u| w.unit(u.id()).is_none()) {
                    eco.casualty(u.building().is_some(), u.player() == LC, location(u))?;
                }
            }
            let outcome = eco.outcome();
            if w.lc10_losses() != eco.losses()
                || goal.goals() != eco.goals()
                || goal.enabled() != eco.enabled()
                || goal.timers() != eco.timers()
                || goal.outcome() != outcome
                || goal.result_tick() != eco.result_tick().map(u64::from)
                || outcome.is_none() && (goal.controls() != controls || goal.enemy_ai() != ai)
                || eco.campaign_message() != outcome.map(|win| (9, if win { 4 } else { 2 }))
                || game.frame_complete(index) != (outcome == Some(true))
                || game.frame_finished(index) != outcome.is_some()
            {
                return Err(format!(
                    "LC10 divergence at {t}: counters {:?}/{:?}  {goal:?}, ECO goals {:?} timers {:?} outcome {:?}",
                    w.lc10_losses(),eco.losses(),eco.goals(),
                    eco.timers(),
                    outcome
                )
                .into());
            }
            before = w;
        }
        if start.lc10_issued() != game.world().lc10_issued() || game.finished() {
            let bytes = game.save();
            game = Session::restore(game.world().land().clone(), &bytes)?;
            if game.save() != bytes {
                return Err("LC10 checkpoint changed on reload".into());
            }
            game.capture_frames();
        }
    }
    if eco.outcome() != Some(true) {
        return Err(format!("LC10 failed at tick {}", eco.tick()).into());
    }
    writeln!(
        stdout(),
        "LC10 victory at tick {}. Goals, building losses, timers, reinforcements and final campaign message matched.",
        eco.tick()
    )?;
    Ok(())
}
#[test]
#[ignore = "release only, set MOON_WD to local WDFiles"]
fn installed_verify_lc10() -> Result<()> {
    verify_lc10(Path::new(&std::env::var_os("MOON_WD").unwrap()))
}
