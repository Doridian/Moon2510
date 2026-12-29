//! Verify a UCS7 demonstration against the installed script. Observe
//! losses on the displayed simulation tick, including the two blasts.
use super::{Archive, Player, Result, automatic_orders, ed4::placement, local_turn};
use crate::{Command, Objective, Pos, Session};
use moon2510::{
    eco::{
        startup::Spawn,
        ucs7::{Effects, Inputs, MissionRun},
    },
    mission::{Layer, Location, Mission},
    world::{Unit, World},
};
use std::{
    collections::{BTreeSet, VecDeque},
    io::{Write, stdout},
    path::Path,
};

const UCS: Player = Player(1);
const ED: Player = Player(0);
const LC: Player = Player(2);
const LIMIT: u64 = 400_000;

fn pos(at: Location) -> Pos {
    Pos { x: at.x, y: at.y }
}

fn observe(w: &World) -> Inputs {
    let mut i = Inputs::default();
    for u in w.units() {
        if u.building().is_some() {
            match u.player() {
                UCS => i.human_buildings += 1,
                ED => i.ed_buildings += 1,
                LC => i.lc_buildings += 1,
                _ => {}
            }
        } else if u.player() == ED && u.is_ship() && u.weapon_damage().is_some() {
            i.ed_ships += 1;
        }
    }
    i
}

fn profile(s: &Spawn) -> Result<(Player, usize)> {
    let parts = s.parts.each_ref().map(|p| p.as_deref().unwrap_or_default());
    if s.shield != 2 || s.at.layer != Layer::Surface {
        return Err("unexpected UCS7 arrival setup".into());
    }
    Ok(match (s.player, s.hull.as_str(), parts) {
        (3, "LCUCU3", ["LCWHL2", "LCWHL2", "LCWSL2", "LCWSL2"]) => (LC, 0),
        (3, "LCUCR3", ["LCWHL2", "", "LCWSL2", ""]) => (LC, 1),
        (3, "LCUCR3", ["LCWMR3", "", "", ""]) => (LC, 2),
        (2, "EDUBT2", ["EDWHC2", "EDWHC2", "EDWCA2", "EDWCA2"]) => (ED, 3),
        (2, "EDUHT3", ["EDWHC2", "", "EDWCA2", ""]) => (ED, 4),
        (2, "EDUHT3", ["EDWMR3", "", "", ""]) => (ED, 5),
        (2, "EDUSS3", ["EDWSR3", "", "", ""]) => (ED, 6),
        _ => return Err("unexpected UCS7 wave design".into()),
    })
}

// Ships use the same native order of neighbouring cells but require a
// navigable water square rather than a dry vehicle tile.
fn ship_tile(w: &World, u: &Unit, at: Pos, occupied: &BTreeSet<Pos>) -> Option<Pos> {
    let mut seen = BTreeSet::from([at]);
    let mut queue = VecDeque::from([at]);
    while let Some(p) = queue.pop_front() {
        if w.can_stand(u, p) && !occupied.contains(&p) {
            return Some(p);
        }
        for (dx, dy) in [
            (1, 0),
            (-1, 0),
            (0, 1),
            (0, -1),
            (1, 1),
            (-1, 1),
            (1, -1),
            (-1, -1),
        ] {
            if let (Some(x), Some(y)) = (p.x.checked_add_signed(dx), p.y.checked_add_signed(dy))
                && x < w.land().width()
                && y < w.land().height()
                && seen.insert(Pos { x, y })
            {
                queue.push_back(Pos { x, y });
            }
        }
    }
    None
}

fn arrivals(w: &World, before: &World, e: &Effects) -> Result<()> {
    let mut new = w
        .units()
        .filter(|u| u.player() != UCS && u.id().get() > before.last_issued());
    let mut occupied = before
        .units()
        .flat_map(|u| u.reserved_tiles())
        .collect::<BTreeSet<_>>();
    let mut ships = 0;
    for (s, to) in &e.arrivals {
        let (player, key) = profile(s)?;
        let u = new.next().ok_or("missing UCS7 arrival")?;
        let tile = if key == 6 {
            ships += 1;
            ship_tile(before, u, pos(s.at), &occupied)
        } else {
            placement(before, pos(s.at), &occupied)
        }
        .ok_or("blocked UCS7 arrival")?;
        occupied.insert(tile);
        let order = to.map(|p| Command::Move {
            unit: u.id(),
            to: pos(p),
        });
        if u.player() != player
            || w.ucs7_arrival(u) != Some(key)
            || u.is_ship() != (key == 6)
            || u.anti_air_damage().is_some() != matches!(key, 2 | 5 | 6)
            || u.pos() != tile
            || u.command() != order
        {
            return Err(format!("UCS7 tick {} expected profile {key} at {tile:?} with {order:?}, observed {:?} at {:?} with {:?}",w.tick(),w.ucs7_arrival(u),u.pos(),u.command()).into());
        }
    }
    if new.next().is_some() || ships != e.rejected.len() * 2 {
        return Err("unexpected UCS7 arrival count".into());
    }
    Ok(())
}

fn logistics(w: &World, m: &Mission, e: &Effects) -> Result<()> {
    if e.logistics.len() != 30 {
        return Err("incomplete UCS7 logistics setup".into());
    }
    let locate = |k| m.point(k).and_then(|p| w.unit_at(pos(p)));
    for &(action, from, to) in &e.logistics {
        let carrier = locate(from).ok_or("missing ED carrier")?;
        let target = locate(to).ok_or("missing ED facility")?;
        if carrier.player() != ED
            || target.player() != ED
            || carrier.building().is_some()
            || target.building().is_none()
            || !matches!((action, to % 5), (1199, 2) | (1201, 1 | 4))
        {
            return Err(format!("unexpected ED route at points {from} and {to}").into());
        }
    }
    Ok(())
}

pub(crate) fn verify_ucs7(dir: &Path) -> Result<()> {
    let a = Archive::open(dir)?;
    let (m, land) = a.mission("!ds_ucsmission7")?;
    let params = a.parameters()?;
    let script = a.script("ls_ucs_m07")?;
    let mut reference = MissionRun::new(&script, &m, &params, &a)?;
    let mut game = Session::ucs7(land, &m, &params, &a, 12)?.with_fog()?;
    let funds = [UCS, ED, LC].map(|s| game.world().credits(s));
    let mut ai = [false; 2];
    let mut controls = false;
    let mut result = None;
    let mut arrivals_seen = 0;
    let mut blasts = 0;
    let mut ship_launched = false;
    game.capture_frames();
    while !game.finished() && game.world().tick() < LIMIT {
        let turn = local_turn(&game, UCS, automatic_orders(&game, UCS))?;
        let first = game.world().clone();
        let mut before = &first;
        let mut checkpoint = false;
        for (index, tick) in game.advance(turn)?.iter().enumerate() {
            let w = game.frame(index);
            let t = tick.number;
            let Objective::Ucs7(goal) = game.frame_objective(index) else {
                return Err("missing UCS7 objective".into());
            };
            let prev = (reference.goals(), reference.enabled(), controls);
            let e = reference.step(observe(before))?;
            if t == 1 && e.funding != [(1, funds[0]), (2, funds[1]), (3, funds[2])].into() {
                return Err("UCS7 funding mismatch".into());
            }
            if t == 3 {
                logistics(before, &m, &e)?;
            }
            ai = [e.ed_ai.unwrap_or(ai[0]), e.lc_ai.unwrap_or(ai[1])];
            controls = e.controls.unwrap_or(controls);
            for &(at, _, _) in &e.show {
                if !w.explored(UCS, pos(at)) {
                    return Err(format!("missing UCS7 reveal at tick {t}").into());
                }
            }
            if !e.arrivals.is_empty() || w.last_issued() != before.last_issued() {
                arrivals(w, before, &e)?;
                // The player's paid ships have no #462 and never contribute
                // to the script's count of hostile naval units.
                for u in w.units().filter(|u| {
                    u.player() == UCS && u.is_ship() && u.id().get() > before.last_issued()
                }) {
                    let id = before.ucs7_harbor().ok_or("missing UCS harbor")?;
                    let yard = before.unit(id).ok_or("missing UCS harbor")?;
                    if !yard
                        .production()
                        .is_some_and(|(q, left)| q > 0 && left <= 1)
                        || !u.shared_anti_air()
                        || w.ucs7_arrival(u).is_some()
                    {
                        return Err(format!("unexpected UCS7 ship at {t}").into());
                    }
                    ship_launched = true;
                }
                arrivals_seen += e.arrivals.len();
            }
            if let Some((at, radius)) = e.kill {
                blasts += 1;
                for u in before.units().filter(|u| u.player() == UCS) {
                    let x = u.pos().x.abs_diff(at.x);
                    let y = u.pos().y.abs_diff(at.y);
                    if x.max(y) + x.min(y) / 2 <= u16::from(radius) && w.unit(u.id()).is_some() {
                        return Err(format!("incomplete UCS7 blast at tick {t}").into());
                    }
                }
            }
            if before.units().count() != w.units().count()
                || w.last_issued() != before.last_issued()
            {
                let survivors = observe(w).human_buildings;
                for u in before.units().filter(|u| w.unit(u.id()).is_none()) {
                    reference.casualty(u.building().is_some(), survivors)?;
                }
            }
            let outcome = reference.outcome();
            if outcome.is_some() {
                result.get_or_insert(t);
            }
            if goal.goals() != reference.goals()
                || goal.enabled() != reference.enabled()
                || goal.controls() != controls
                || [goal.enemy_ai(); 2] != ai
                || goal.timers() != reference.timers()
                || goal.outcome() != outcome
                || goal.result_tick() != result
                || reference.campaign_message() != outcome.map(|win| (7, if win { 1 } else { 2 }))
                || game.frame_complete(index) != (outcome == Some(true))
                || game.frame_finished(index) != outcome.is_some()
            {
                return Err(format!("UCS7 tick {t} expected goals {:?}, enabled {:?}, controls {controls}, AI {ai:?}, timers {:?}, outcome {outcome:?} at {result:?}, observed {goal:?}",reference.goals(),reference.enabled(),reference.timers()).into());
            }
            if prev != (reference.goals(), reference.enabled(), controls)
                || !e.arrivals.is_empty()
                || e.kill.is_some()
            {
                let counts = observe(w);
                checkpoint = true;
                writeln!(
                    stdout(),
                    "Tick {t}   UCS7 goals {:?}   ED {} buildings and {} ships   LC {} buildings   {} arrivals",
                    reference.goals(),
                    counts.ed_buildings,
                    counts.ed_ships,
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
                return Err("UCS7 save changed on restore".into());
            }
            game.capture_frames();
        }
    }
    let at = result.ok_or("UCS7 demonstration did not finish")?;
    if reference.outcome() != Some(true) || blasts != 2 || !ship_launched {
        return Err(format!("UCS7 failed at tick {at} after {blasts} blasts").into());
    }
    writeln!(
        stdout(),
        "UCS7 victory at tick {at}. Goals, {arrivals_seen} arrivals, two blasts and the campaign result matched."
    )?;
    Ok(())
}

#[test]
#[ignore = "release only, set MOON_WD to local WDFiles"]
fn installed_verify_ucs7() -> Result<()> {
    verify_ucs7(Path::new(&std::env::var_os("MOON_WD").unwrap()))
}
