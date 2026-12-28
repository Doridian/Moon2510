//! Verify the countdown, final Golan waves and terminal campaign message.
use super::{Archive, Player, Result, automatic_orders, local_turn, ucs9::arrivals};
use crate::{Objective, Pos, Session};
use moon2510::{
    eco::ucs10::{Inputs, Loss, MissionRun},
    mission::Location,
    world::World,
};
use std::{
    io::{Write, stdout},
    path::Path,
};

const UCS: Player = Player(1);
const GOLAN: Player = Player(0);
const ED: Player = Player(2);
const LIMIT: u64 = 90_100;
const LC: Player = Player(3);

fn pos(at: Location) -> Pos {
    Pos { x: at.x, y: at.y }
}

fn observe(w: &World) -> Inputs {
    let mut i = Inputs {
        random: w.random_state(),
        ..Inputs::default()
    };
    for u in w.units() {
        match (u.player(), u.building().is_some()) {
            (UCS, true) => i.human_buildings += 1,
            (GOLAN, true) => i.golan_buildings += 1,
            (ED, false) => i.ed_armed += u32::from(u.weapon_damage().is_some()),
            (LC, true) => i.lc_buildings += 1,
            (LC, false) => i.lc_armed += u32::from(u.weapon_damage().is_some()),
            (ED, true) => i.ed_buildings += 1,
            (UCS, false) => {
                i.human_units += 1;
                i.human_armed += u32::from(u.weapon_damage().is_some());
            }
            (GOLAN, false) => {
                i.golan_units += 1;
                i.golan_armed += u32::from(u.weapon_damage().is_some());
            }
            _ => {}
        }
    }
    i
}
pub(crate) fn verify_ucs10(dir: &Path) -> Result<()> {
    let a = Archive::open(dir)?;
    let (m, land) = a.mission("!ds_ucsmission10")?;
    let params = a.parameters()?;
    let script = a.script("ls_ucs_m10")?;
    let mut reference = MissionRun::new(&script, &m, &params, &a)?;
    let mut game = Session::ucs10(land, &m, &params, &a, 12)?.with_fog()?;
    let funds = [UCS, ED, LC, GOLAN].map(|s| game.world().credits(s));
    let mut ai = [false; 3];
    let mut controls = false;
    let mut result = None;
    let mut arrivals_seen = 0;

    game.capture_frames();
    while !game.finished() && game.world().tick() < LIMIT {
        let turn = local_turn(&game, UCS, automatic_orders(&game, UCS))?;
        let first = game.world().clone();
        let mut before = &first;
        let mut checkpoint = false;
        for (index, tick) in game.advance(turn)?.iter().enumerate() {
            let w = game.frame(index);
            let t = tick.number;
            let Objective::Ucs10(goal) = game.frame_objective(index) else {
                return Err("missing UCS10 objective".into());
            };
            let prev = (reference.goals(), reference.enabled(), controls);
            let e = reference.step(observe(before))?;
            if t == 1
                && e.funding != [(1, funds[0]), (2, funds[1]), (3, funds[2]), (5, funds[3])].into()
            {
                return Err("UCS10 funding mismatch".into());
            }
            if w.random_state() != e.random.unwrap_or_else(|| before.random_state()) {
                return Err(format!("UCS10 tick {t} random mismatch").into());
            }
            if e.show.len() != if t == 3 { 3 } else { 0 }
                || e.show.iter().any(|p| !w.explored(UCS, pos(*p)))
            {
                return Err("UCS10 opening reveal mismatch".into());
            }
            ai = [
                e.enemy_ai.unwrap_or(ai[0]),
                e.ed_ai.unwrap_or(ai[1]),
                e.lc_ai.unwrap_or(ai[2]),
            ];
            controls = e.controls.unwrap_or(controls);
            if !e.arrivals.is_empty() || w.last_issued() != before.last_issued() {
                arrivals(w, before, &e.arrivals, e.attack)?;
                arrivals_seen += e.arrivals.len();
            }
            if before.units().count() != w.units().count()
                || w.last_issued() != before.last_issued()
            {
                let pc = before.ucs9_commander();
                for u in before.units().filter(|u| w.unit(u.id()).is_none()) {
                    reference.casualty(if Some(u.id()) == pc {
                        Loss::Commander
                    } else if u.building().is_some() {
                        Loss::Building
                    } else {
                        Loss::Vehicle
                    })?;
                }
            }
            let outcome = reference.outcome();
            if outcome.is_some() {
                result.get_or_insert(t);
            }
            if goal.goals() != reference.goals()
                || goal.enabled() != reference.enabled()
                || goal.controls() != controls
                || [goal.enemy_ai(); 3] != ai
                || goal.timers() != reference.timers()
                || goal.outcome() != outcome
                || goal.result_tick() != result
                || reference.campaign_message() != outcome.map(|win| (10, if win { 4 } else { 2 }))
                || game.frame_complete(index) != (outcome == Some(true))
                || game.frame_finished(index) != outcome.is_some()
            {
                return Err(format!("UCS10 tick {t} expected goals {:?}, enabled {:?}, controls {controls}, AI {ai:?}, timers {:?}, outcome {outcome:?} at {result:?}, observed {goal:?}",reference.goals(),reference.enabled(),reference.timers()).into());
            }
            if prev != (reference.goals(), reference.enabled(), controls) || !e.arrivals.is_empty()
            {
                let counts = observe(w);
                checkpoint = true;
                writeln!(
                    stdout(),
                    "Tick {t}   UCS10 goals {:?}   Golan {} buildings and {} vehicles   ED {} and LC {} buildings   {} arrivals",
                    reference.goals(),
                    counts.golan_buildings,
                    counts.golan_units,
                    counts.ed_buildings,
                    counts.lc_buildings,
                    e.arrivals.len()
                )?;
            }
            before = w;
        }
        if checkpoint || game.finished() {
            let bytes = game.save();
            game = Session::restore(game.world().land().clone(), &bytes)?;
            if game.save() != bytes {
                return Err("UCS10 save changed on restore".into());
            }
            game.capture_frames();
        }
    }
    let at = result.ok_or("UCS10 demonstration did not finish")?;
    if reference.outcome() != Some(true) {
        return Err(format!("UCS10 failed at tick {at} with {arrivals_seen} arrivals").into());
    }
    writeln!(
        stdout(),
        "UCS10 victory at tick {at}. Goals, {arrivals_seen} arrivals, and the terminal campaign callback matched."
    )?;
    Ok(())
}

#[test]
#[ignore = "release only, set MOON_WD to local WDFiles"]
fn installed_verify_ucs10() -> Result<()> {
    verify_ucs10(Path::new(&std::env::var_os("MOON_WD").unwrap()))
}
