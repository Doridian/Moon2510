//! Compare both hero callbacks, transfer and reinforcement orders tick by tick.
use super::{Archive, Player, Result, automatic_orders, ed4::placement, local_turn};
use crate::{Command, Objective, Pos, Session};
use moon2510::{
    eco::{
        startup::Spawn,
        ucs8::{Effects, Inputs, Loss, MissionRun},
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
const LC: Player = Player(2);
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
            (LC, true) => i.lc_buildings += 1,
            (UCS, false) => {
                i.human_units += 1;
                i.human_armed +=
                    u32::from(u.weapon_damage().is_some() || u.anti_air_damage().is_some());
            }
            (GOLAN, false) => {
                i.golan_units += 1;
                i.golan_armed +=
                    u32::from(u.weapon_damage().is_some() || u.anti_air_damage().is_some());
            }
            _ => {}
        }
    }
    i
}
fn profile(s: &Spawn) -> Result<usize> {
    let parts = s.parts.each_ref().map(|p| p.as_deref().unwrap_or_default());
    Ok(match (s.player, s.hull.as_str(), parts, s.shield) {
        (7, "LCUHERO", ["LCWHC1", "", "", ""], 3) => 0,
        (7, "LCUCU3", ["LCWHL2", "LCWHS2", "LCBANNER", ""], 3) => 1,
        (5, "UCSUHL3", ["UCSWBHC2", "", "UCSBANNER", ""], 1) => 2,
        (5, "UCSUBL2", ["UCSWBHP3", "UCSBANNER", "UCSBANNER", ""], 3) => 3,
        (5, "UCSUBL2", ["UCSWBHP3", "UCSBANNER", "UCSWSH3", ""], 3) => 4,
        (5, "UCSUBL2", ["UCSWBHC2", "UCSWSSR3", "UCSBANNER", ""], 3) => 5,
        (5, "UCSUBL2", ["UCSWBHG2", "UCSWSSR3", "UCSWSH3", ""], 3) => 6,
        _ => return Err("unexpected UCS8 design".into()),
    })
}
fn arrivals(w: &World, before: &World, e: &Effects) -> Result<()> {
    let mut new = w
        .units()
        .filter(|u| u.id().get() > before.last_issued() && w.ucs8_arrival(u).is_some());
    let mut occupied = before
        .units()
        .flat_map(|u| u.reserved_tiles())
        .collect::<BTreeSet<_>>();
    for s in &e.arrivals {
        let key = profile(s)?;
        let u = new.next().ok_or("missing UCS8 arrival")?;
        let mut origin = pos(s.at);
        if s.at.layer == Layer::Tunnel {
            origin.y = origin.y.checked_add(1).ok_or("UCS8 tunnel coordinate")?;
            if Some(origin) != w.ucs8_point(9) {
                return Err("UCS8 gate mismatch".into());
            }
        }
        let tile = placement(before, origin, &occupied).ok_or("no UCS8 arrival tile")?;
        occupied.insert(tile);
        let to = match w.tick() {
            56 => Pos {
                x: origin.x.checked_sub(12).ok_or("UCS8 approach")?,
                ..origin
            },
            309 => w.ucs8_point(10).ok_or("UCS8 sortie")?,
            624 => w.ucs8_point(14).ok_or("UCS8 strike")?,
            1695 => w.ucs8_point(17).ok_or("UCS8 base")?,
            _ => pos(e.attack.ok_or("missing UCS8 assault")?),
        };
        if u.player() != if key <= 1 { Player(3) } else { GOLAN }
            || w.ucs8_arrival(u) != Some(key)
            || u.anti_air_damage().is_some() != (key >= 5)
            || u.pos() != tile
            || u.command() != Some(Command::Move { unit: u.id(), to })
                && !(u.command().is_none() && tile.x.abs_diff(to.x).max(tile.y.abs_diff(to.y)) <= 3)
        {
            return Err(format!("UCS8 tick {} expected profile {key} at {tile:?} going to {to:?}, observed {:?} at {:?} with {:?}",w.tick(),w.ucs8_arrival(u),u.pos(),u.command()).into());
        }
    }
    if new.next().is_some() {
        return Err("extra UCS8 arrivals".into());
    }
    Ok(())
}

pub(crate) fn verify_ucs8(dir: &Path) -> Result<()> {
    let a = Archive::open(dir)?;
    let (m, land) = a.mission("!ds_ucsmission8")?;
    let params = a.parameters()?;
    let script = a.script("ls_ucs_m08")?;
    let mut reference = MissionRun::new(&script, &m, &params, &a)?;
    let mut game = Session::ucs8(land, &m, &params, &a, 12)?.with_fog()?;
    let funds = [UCS, LC, GOLAN].map(|s| game.world().credits(s));
    let mut ai = [false; 2];
    let mut controls = false;
    let mut result = None;
    let mut arrivals_seen = 0;
    let mut transferred = false;
    game.capture_frames();
    while !game.finished() && game.world().tick() < LIMIT {
        let turn = local_turn(&game, UCS, automatic_orders(&game, UCS))?;
        let first = game.world().clone();
        let mut before = &first;
        let mut checkpoint = false;
        for (index, tick) in game.advance(turn)?.iter().enumerate() {
            let w = game.frame(index);
            let t = tick.number;
            let Objective::Ucs8(goal) = game.frame_objective(index) else {
                return Err("missing UCS8 objective".into());
            };
            let prev = (reference.goals(), reference.enabled(), controls);
            let e = reference.step(observe(before))?;
            if t == 1 && e.funding != [(1, funds[0]), (3, funds[1]), (5, funds[2])].into() {
                return Err("UCS8 funding mismatch".into());
            }
            if w.random_state() != e.random.unwrap_or_else(|| before.random_state()) {
                return Err(format!("UCS8 tick {t} random mismatch").into());
            }
            transferred |= e.transfer;
            if w.ucs8_transferred() != transferred
                || e.transfer
                    && before
                        .units()
                        .filter(|u| u.player() == Player(3))
                        .any(|u| w.unit(u.id()).is_none_or(|g| g.player() != UCS))
            {
                return Err(format!("UCS8 tick {t} incorrect transfer").into());
            }
            ai = [e.enemy_ai.unwrap_or(ai[0]), e.lc_ai.unwrap_or(ai[1])];
            controls = e.controls.unwrap_or(controls);
            for &(at, _) in &e.show {
                if !w.explored(UCS, pos(at)) {
                    return Err(format!("missing UCS8 reveal at tick {t}").into());
                }
            }
            if !e.arrivals.is_empty() || w.last_issued() != before.last_issued() {
                arrivals(w, before, &e)?;
                arrivals_seen += e.arrivals.len();
            }
            if before.units().count() != w.units().count()
                || w.last_issued() != before.last_issued()
            {
                let [pc, fang] = before.ucs8_heroes();
                for u in before.units().filter(|u| w.unit(u.id()).is_none()) {
                    reference.casualty(if Some(u.id()) == pc {
                        Loss::Commander
                    } else if Some(u.id()) == fang {
                        Loss::Fang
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
                || [goal.enemy_ai(), goal.lc_ai()] != ai
                || goal.timers() != reference.timers()
                || goal.outcome() != outcome
                || goal.result_tick() != result
                || reference.campaign_message() != outcome.map(|win| (8, if win { 1 } else { 2 }))
                || game.frame_complete(index) != (outcome == Some(true))
                || game.frame_finished(index) != outcome.is_some()
            {
                return Err(format!("UCS8 tick {t} expected goals {:?}, enabled {:?}, controls {controls}, AI {ai:?}, timers {:?}, outcome {outcome:?} at {result:?}, observed {goal:?}",reference.goals(),reference.enabled(),reference.timers()).into());
            }
            if prev != (reference.goals(), reference.enabled(), controls)
                || !e.arrivals.is_empty()
                || e.transfer
            {
                let counts = observe(w);
                checkpoint = true;
                writeln!(
                    stdout(),
                    "Tick {t}   UCS8 goals {:?}   Golan {} buildings and {} vehicles   LC {} buildings   {} arrivals",
                    reference.goals(),
                    counts.golan_buildings,
                    counts.golan_units,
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
                return Err("UCS8 save changed on restore".into());
            }
            game.capture_frames();
        }
    }
    let at = result.ok_or("UCS8 demonstration did not finish")?;
    if reference.outcome() != Some(true) || !transferred {
        return Err(format!("UCS8 failed at tick {at} with {arrivals_seen} arrivals").into());
    }
    writeln!(
        stdout(),
        "UCS8 victory at tick {at}. Goals, {arrivals_seen} arrivals, Fang transfer and the campaign result matched."
    )?;
    Ok(())
}

#[test]
#[ignore = "release only, set MOON_WD to local WDFiles"]
fn installed_verify_ucs8() -> Result<()> {
    verify_ucs8(Path::new(&std::env::var_os("MOON_WD").unwrap()))
}
