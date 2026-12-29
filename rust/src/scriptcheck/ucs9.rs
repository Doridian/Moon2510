//! Compare ED logistics, commander protection and Golan waves against the ECO script.
use super::{Archive, Player, Result, automatic_orders, ed4::placement, local_turn};
use crate::{Command, Objective, Pos, Session};
use moon2510::{
    eco::{
        startup::Spawn,
        ucs9::{Inputs, Loss, MissionRun},
    },
    mission::{Layer, Location},
    world::World,
};
use std::{
    collections::BTreeSet,
    io::{Write, stdout},
    path::Path,
};

const UCS: Player = Player(1);
const GOLAN: Player = Player(0);
const ED: Player = Player(2);
const LIMIT: u64 = 400_000;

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
fn profile(s: &Spawn) -> Result<usize> {
    let parts = s.parts.each_ref().map(|p| p.as_deref().unwrap_or_default());
    Ok(match (s.player, s.hull.as_str(), parts, s.shield) {
        (5, "UCSUBL2", ["UCSWBHP3", "UCSBANNER", "UCSBANNER", ""], 3) => 0,
        (5, "UCSUBL2", ["UCSWBHP3", "UCSBANNER", "UCSWSH3", ""], 3) => 1,
        (5, "UCSUBL2", ["UCSWBHC2", "UCSWSSR3", "UCSBANNER", ""], 3) => 2,
        (5, "UCSUBL2", ["UCSWBHG2", "UCSWSSR3", "UCSWSH3", ""], 3) => 3,
        _ => return Err("unexpected Golan design".into()),
    })
}
pub(super) fn arrivals(
    w: &World,
    before: &World,
    spawns: &[Spawn],
    attack: Option<Location>,
) -> Result<()> {
    let mut new = w
        .units()
        .filter(|u| u.id().get() > before.last_issued() && w.ucs9_arrival(u).is_some());
    let mut occupied = before
        .units()
        .filter(|u| !u.airborne())
        .flat_map(|u| u.reserved_tiles())
        .collect::<BTreeSet<_>>();
    for s in spawns {
        let key = profile(s)?;
        let u = new.next().ok_or("missing Golan arrival")?;
        let origin = pos(s.at);
        if s.at.layer != Layer::Surface {
            return Err("unexpected Golan tunnel wave".into());
        }
        let tile = placement(before, origin, &occupied).ok_or("no Golan arrival tile")?;
        occupied.insert(tile);
        let to = pos(attack.ok_or("missing Golan assault")?);
        if u.player() != GOLAN
            || w.ucs9_arrival(u) != Some(key)
            || u.is_aircraft()
            || u.anti_air_damage().is_some() != (key >= 2)
            || u.pos() != tile
            || u.command() != Some(Command::Move { unit: u.id(), to })
                && !(u.command().is_none() && tile.x.abs_diff(to.x).max(tile.y.abs_diff(to.y)) <= 3)
        {
            return Err(format!("Golan tick {} expected profile {key} at {tile:?} going to {to:?}, observed {:?} at {:?} with {:?}",w.tick(),w.ucs9_arrival(u),u.pos(),u.command()).into());
        }
    }
    if new.next().is_some() {
        return Err("extra Golan arrivals".into());
    }
    Ok(())
}

pub(crate) fn verify_ucs9(dir: &Path) -> Result<()> {
    run(dir, false)
}
fn run(dir: &Path, passive: bool) -> Result<()> {
    let a = Archive::open(dir)?;
    let (m, land) = a.mission("!ds_ucsmission9")?;
    let params = a.parameters()?;
    let script = a.script("ls_ucs_m09")?;
    let mut reference = MissionRun::new(&script, &m, &params, &a)?;
    let mut game = Session::ucs9(land, &m, &params, &a, 12)?.with_fog()?;
    let funds = [UCS, ED, GOLAN].map(|s| game.world().credits(s));
    let mut ai = [false; 2];
    let mut controls = false;
    let mut result = None;
    let mut arrivals_seen = 0;
    let mut host = crate::Host::new(3)?;
    game.capture_frames();
    while !game.finished() && game.world().tick() < LIMIT {
        let turn = if passive {
            host.seal()?
        } else {
            local_turn(&game, UCS, automatic_orders(&game, UCS))?
        };
        let first = game.world().clone();
        let mut before = &first;
        let mut checkpoint = false;
        for (index, tick) in game.advance(turn)?.iter().enumerate() {
            let w = game.frame(index);
            let t = tick.number;
            let Objective::Ucs9(goal) = game.frame_objective(index) else {
                return Err("missing UCS9 objective".into());
            };
            let prev = (reference.goals(), reference.enabled(), controls);
            let e = reference.step(observe(before))?;
            if t == 1 && e.funding != [(1, funds[0]), (2, funds[1]), (5, funds[2])].into() {
                return Err("UCS9 funding mismatch".into());
            }
            if w.random_state() != e.random.unwrap_or_else(|| before.random_state()) {
                return Err(format!("UCS9 tick {t} random mismatch").into());
            }
            if e.logistics.len() != if t == 3 { 18 } else { 0 } {
                return Err("wrong UCS9 carrier order count".into());
            }
            for &(action, from, to) in &e.logistics {
                let lookup = |n| m.point(n).and_then(|p| before.unit_at(pos(p)));
                if !lookup(from).is_some_and(|u| u.player() == ED && u.building().is_none())
                    || !lookup(to).is_some_and(|u| u.player() == ED && u.building().is_some())
                {
                    return Err(
                        format!("UCS9 invalid ED route {action} from {from} to {to}").into(),
                    );
                }
            }
            ai = [e.enemy_ai.unwrap_or(ai[0]), e.ed_ai.unwrap_or(ai[1])];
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
                || [goal.enemy_ai(), goal.enemy_ai()] != ai
                || goal.timers() != reference.timers()
                || goal.outcome() != outcome
                || goal.result_tick() != result
                || reference.campaign_message() != outcome.map(|win| (9, if win { 1 } else { 2 }))
                || game.frame_complete(index) != (outcome == Some(true))
                || game.frame_finished(index) != outcome.is_some()
            {
                return Err(format!("UCS9 tick {t} expected goals {:?}, enabled {:?}, controls {controls}, AI {ai:?}, timers {:?}, outcome {outcome:?} at {result:?}, observed {goal:?}",reference.goals(),reference.enabled(),reference.timers()).into());
            }
            if prev != (reference.goals(), reference.enabled(), controls) || !e.arrivals.is_empty()
            {
                let counts = observe(w);
                checkpoint = true;
                writeln!(
                    stdout(),
                    "Tick {t}   UCS9 goals {:?}   Golan {} buildings and {} vehicles   ED {} buildings   {} arrivals",
                    reference.goals(),
                    counts.golan_buildings,
                    counts.golan_units,
                    counts.ed_buildings,
                    e.arrivals.len()
                )?;
            }
            before = w;
        }
        if checkpoint || game.finished() {
            let bytes = game.save();
            game = Session::restore(game.world().land().clone(), &bytes)?;
            if game.save() != bytes {
                return Err("UCS9 save changed on restore".into());
            }
            game.capture_frames();
        }
        if passive && arrivals_seen > 0 {
            return Ok(());
        }
    }
    let at = result.ok_or("UCS9 demonstration did not finish")?;
    if reference.outcome() != Some(true) {
        return Err(format!("UCS9 failed at tick {at} with {arrivals_seen} arrivals").into());
    }
    writeln!(
        stdout(),
        "UCS9 victory at tick {at}. Goals, {arrivals_seen} arrivals, ED logistics and the campaign result matched."
    )?;
    Ok(())
}

#[test]
#[ignore = "release only, set MOON_WD to local WDFiles"]
fn installed_verify_ucs9() -> Result<()> {
    run(Path::new(&std::env::var_os("MOON_WD").unwrap()), true)?;
    verify_ucs9(Path::new(&std::env::var_os("MOON_WD").unwrap()))
}
