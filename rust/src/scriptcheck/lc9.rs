//! Check LC9 controls, marked units, support and assault waves against ECO.
use super::{Archive, Player, Result, automatic_orders, local_turn};
use crate::{Objective, Session};
use moon2510::{
    deployment::lc9_design,
    eco::lc9::{Event, Inputs, MissionRun},
    mission::{Layer, Location, Mission},
    world::World,
};
use std::{
    io::{Write, stdout},
    path::Path,
};

const LC: Player = Player(1);
const UCS: Player = Player(0);

fn observe(w: &World) -> Inputs {
    Inputs {
        random: w.random_state(),
        lc_armed: w.lc8_armed(LC),
        ucs_armed: w.lc8_armed(UCS),
        hq: w.lc9_hq().is_some(),
        disabled: w.lc9_disabled(),
        ions: w.lc9_ions().map(|u| u.is_some()),
        tech: w.lc9_tech().and_then(|id| w.unit(id)).map(|u| Location {
            x: u.pos().x,
            y: u.pos().y,
            layer: u.layer(),
        }),
    }
}
fn waves(before: &World, w: &World, map: &Mission, events: &[Event]) -> Result<()> {
    let mut counts = [0u32; 3];
    let mut random = before.random_state();
    let mut attacks = 0;
    for e in events {
        match e {
            Event::Deploy(spawn) => {
                let side = if spawn.player == 3 {
                    2
                } else if Some(spawn.at) == map.point(6) {
                    0
                } else {
                    1
                };
                let n = counts[side] as usize;
                counts[side] += 1;
                let index = 4 * side + n % if side == 2 { 2 } else { 4 };
                let expected = lc9_design(index).ok_or("missing LC9 profile")?;
                let point = w.lc9_point([6, 11, 14][side]).ok_or("missing LC9 point")?;
                if spawn.at
                    != (Location {
                        x: point.x,
                        y: point.y,
                        layer: Layer::Surface,
                    })
                    || spawn.player != if side == 2 { 3 } else { 1 }
                    || spawn.hull != expected.hull
                    || spawn.parts != expected.parts
                    || spawn.shield != if side == 2 { 2 } else { 3 }
                {
                    return Err(format!(
                        "LC9 deployment mismatch at {} index {index}: {spawn:?}",
                        w.tick()
                    )
                    .into());
                }
            }
            Event::Random(r) => random = *r,
            Event::Attack(pos) => {
                attacks += 1;
                if Some(*pos) != map.point([8, 11, 12, 13][((random >> 16) & 3) as usize]) {
                    return Err(format!("LC9 target at {}", w.tick()).into());
                }
            }
            _ => {}
        }
    }
    let [a, b] = before.lc9_issued();
    if counts[0] != counts[1]
        || w.lc9_issued() != [a + counts[0] + counts[1], b + counts[2]]
        || random != w.random_state()
        || attacks != usize::from(w.tick().is_multiple_of(6000))
    {
        return Err(format!(
            "LC9 arrival or attack mismatch at {}: {counts:?} vs {:?}",
            w.tick(),
            w.lc9_issued()
        )
        .into());
    }
    Ok(())
}
pub fn verify_lc9(dir: &Path) -> Result<()> {
    check(dir, 0)
}
fn check(dir: &Path, delay: u64) -> Result<()> {
    let a = Archive::open(dir)?;
    let (map, land) = a.mission("!ds_lcmission9")?;
    let script = a.script("ds_lc_m0901")?;
    let mut eco = MissionRun::new(&script, &map)?;
    let mut game = Session::lc9(land, &map, &a.parameters()?, &a, 12)?.with_fog()?;
    let mut controls = false;
    let mut ai = false;
    game.capture_frames();
    while !game.finished() && game.world().tick() < delay + 10000 {
        let mut orders = automatic_orders(&game, LC);
        if game.world().tick() < delay {
            // Let the technician arrive first, hold ion fire until reinforcements.
            orders.retain(|o|!matches!(o,moon2510::world::Command::Attack{unit,..} if game.world().lc9_is_ion(*unit)));
        }
        let turn = local_turn(&game, LC, orders)?;
        let start = game.world().clone();
        let mut before = &start;
        for (index, tick) in game.advance(turn)?.iter().enumerate() {
            let t = tick.number;
            let w = game.frame(index);
            let Objective::Lc9(goal) = game.frame_objective(index) else {
                return Err("missing LC9 objective".into());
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
                || w.lc9_issued() != before.lc9_issued()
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
                || eco.campaign_message() != outcome.map(|win| (8, if win { 1 } else { 2 }))
                || game.frame_complete(index) != (outcome == Some(true))
                || game.frame_finished(index) != outcome.is_some()
            {
                return Err(format!(
                    "LC9 divergence at {t}: {goal:?}, ECO goals {:?} timers {:?} outcome {:?}",
                    eco.goals(),
                    eco.timers(),
                    outcome
                )
                .into());
            }
            before = w;
        }
        if start.lc9_issued() != game.world().lc9_issued() || game.finished() {
            let bytes = game.save();
            game = Session::restore(game.world().land().clone(), &bytes)?;
            if game.save() != bytes {
                return Err("LC9 checkpoint changed on reload".into());
            }
            game.capture_frames();
        }
    }
    let cash = game.world().credits(LC);
    if eco.outcome() != Some(true) || eco.finish(cash)? != [3, i32::try_from(cash)?, 0, 0] {
        return Err(format!("LC9 failed at tick {}", eco.tick()).into());
    }
    writeln!(
        stdout(),
        "LC9 victory at tick {}. Goals, timers, arrivals and campaign payout of {cash} credits matched.",
        eco.tick()
    )?;
    Ok(())
}
#[test]
#[ignore = "release only, set MOON_WD to local WDFiles"]
fn installed_verify_lc9() -> Result<()> {
    let dir = std::env::var_os("MOON_WD").unwrap();
    verify_lc9(Path::new(&dir))?;
    check(Path::new(&dir), 18000)
}
