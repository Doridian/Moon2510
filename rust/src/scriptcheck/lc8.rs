//! Compare LC8's installed state machine, including simultaneous ground and
//! underground attacks, with the deterministic Rust implementation.
use super::{Archive, Player, Result, automatic_orders, local_turn};
use crate::{Objective, Session};
use moon2510::{
    deployment::lc8_design,
    eco::lc8::{Event, Inputs, MissionRun},
    mission::{Layer, Mission},
    world::World,
};
use std::{
    io::{Write, stdout},
    path::Path,
};

const LC: Player = Player(1);
const UCS: Player = Player(0);

fn observe(w: &World) -> Inputs {
    let mut i = Inputs {
        random: w.random_state(),
        lc_armed: w.lc8_armed(LC),
        ucs_armed: w.lc8_armed(UCS),
        ..Inputs::default()
    };
    for u in w.units() {
        match (u.player(), u.building().is_some()) {
            (LC, true) => i.lc_buildings += 1,
            (UCS, true) => i.ucs_buildings += 1,
            (UCS, false) => i.ucs_units += 1,
            _ => {}
        }
    }
    i
}

fn waves(before: &World, w: &World, map: &Mission, events: &[Event]) -> Result<()> {
    let mut origins = vec![];
    let mut targets = vec![];
    let mut random = before.random_state();
    for e in events {
        match e {
            Event::Deploy(s) => origins.push(s),
            Event::Attack(p) => targets.push(*p),
            Event::Random(r) => random = *r,
            _ => {}
        }
    }
    if w.random_state() != random {
        return Err(format!("LC8 random draw at {}", w.tick()).into());
    }
    let mut requested = origins.into_iter();
    let mut attacks = targets.into_iter();
    if w.tick() == 34 && attacks.next() != map.point(3) {
        return Err("unexpected LC8 opening attack".into());
    }
    for (lane, count) in w.lc8_waves().skip(before.lc8_waves().count()) {
        let t = w.tick();
        let lane = u32::from(lane);
        let quake = t % 20000 == 8000
            && attacks
                .as_slice()
                .first()
                .is_some_and(|p| p.layer == Layer::Tunnel);
        let bomber = t.is_multiple_of(20000);
        let (origin, dest) = if quake {
            (10 + lane, 12 + lane)
        } else if bomber {
            (1, 7)
        } else {
            (lane, 3 + lane)
        };
        for i in 0..count {
            let spawn = requested.next().ok_or("extra LC8 arrival")?;
            let index = if quake {
                0
            } else if bomber {
                1
            } else {
                2 + 4 * lane as usize + i as usize % 4
            };
            let expected = lc8_design(index).ok_or("unknown LC8 wave")?;
            if map.point(origin) != Some(spawn.at)
                || spawn.player != 1
                || spawn.script.is_some()
                || spawn.hull != expected.hull
                || spawn.parts != expected.parts
                || spawn.shield != if bomber { 0 } else { 3 }
            {
                return Err(format!("LC8 deployment mismatch at {t} profile {index}").into());
            }
            if (quake || bomber) && attacks.next() != map.point(dest) {
                return Err(format!("unexpected LC8 route at {t}").into());
            }
        }
        if !quake && !bomber && attacks.next() != map.point(dest) {
            return Err(format!("unexpected LC8 group attack at {t}").into());
        }
    }
    if requested.next().is_some() || attacks.next().is_some() {
        return Err(format!("missing LC8 arrival or attack at {}", w.tick()).into());
    }
    Ok(())
}
pub fn verify_lc8(dir: &Path) -> Result<()> {
    let a = Archive::open(dir)?;
    let (map, land) = a.mission("!ds_lcmission8")?;
    let script = a.script("ds_lc_m0801")?;
    let mut eco = MissionRun::new(&script, &map)?;
    let mut game = Session::lc8(land, &map, &a.parameters()?, &a, 12)?.with_fog()?;
    let mut controls = false;
    let mut ai = false;
    game.capture_frames();
    while !game.finished() && game.world().tick() < 160000 {
        let turn = local_turn(&game, LC, automatic_orders(&game, LC))?;
        let start = game.world().clone();
        let mut before = &start;
        for (index, tick) in game.advance(turn)?.iter().enumerate() {
            let t = tick.number;
            let w = game.frame(index);
            let Objective::Lc8(goal) = game.frame_objective(index) else {
                return Err("missing LC8 objective".into());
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
                || w.lc8_waves().count() != before.lc8_waves().count()
            {
                waves(before, w, &map, &events)?;
            }
            if before.units().count() != w.units().count()
                || before.last_issued() != w.last_issued()
            {
                for u in before.units().filter(|u| w.unit(u.id()).is_none()) {
                    eco.casualty(u.building().is_some())?;
                }
            }
            let outcome = eco.outcome();
            if goal.goals() != eco.goals()
                || goal.enabled() != eco.enabled()
                || goal.timers() != eco.timers()
                || goal.outcome() != outcome
                || goal.result_tick() != eco.result_tick().map(u64::from)
                || outcome.is_none() && (goal.controls() != controls || goal.enemy_ai() != ai)
                || eco.campaign_message() != outcome.map(|win| (7, if win { 1 } else { 2 }))
                || game.frame_complete(index) != (outcome == Some(true))
                || game.frame_finished(index) != outcome.is_some()
            {
                return Err(format!(
                    "LC8 divergence at {t}: {goal:?}, ECO goals {:?} timers {:?} outcome {:?}",
                    eco.goals(),
                    eco.timers(),
                    outcome
                )
                .into());
            }
            before = w;
        }
        if start.lc8_waves().count() != game.world().lc8_waves().count() || game.finished() {
            let bytes = game.save();
            game = Session::restore(game.world().land().clone(), &bytes)?;
            if game.save() != bytes {
                return Err("LC8 checkpoint changed on reload".into());
            }
            game.capture_frames();
        }
    }
    let cash = game.world().credits(LC);
    if eco.outcome() != Some(true) || eco.finish(cash)? != [3, i32::try_from(cash)?, 0, 0] {
        return Err(format!("LC8 failed at tick {}", eco.tick()).into());
    }
    writeln!(
        stdout(),
        "LC8 victory at tick {}. Goals, timers, arrivals and campaign payout of {cash} credits matched.",
        eco.tick()
    )?;
    Ok(())
}
#[test]
#[ignore = "release only, set MOON_WD to local WDFiles"]
fn installed_verify_lc8() -> Result<()> {
    verify_lc8(Path::new(&std::env::var_os("MOON_WD").unwrap()))
}
