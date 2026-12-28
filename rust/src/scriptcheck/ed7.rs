//! Compare each ED7 simulation tick with the installed script. Supply
//! precombat observations before the script and report each casualty after combat.
use super::{Archive, Player, Result, automatic_orders, ed4::placement, local_turn};
use crate::{Command, Objective, Pos, Session};
use moon2510::{
    eco::ed7::{Effects, Inputs, MissionRun},
    mission::{Layer, Location},
    world::World,
};
use std::{
    collections::BTreeSet,
    io::{Write, stdout},
    path::Path,
};

const ED: Player = Player(1);
const REBELS: Player = Player(0);
const UCS: Player = Player(2);
const LIMIT: u64 = 400000;

fn pos(at: Location) -> Pos {
    Pos { x: at.x, y: at.y }
}

fn observe(w: &World) -> Inputs {
    let mut i = Inputs {
        random: w.random_state(),
        occupied: if w.tick() == 365 {
            [7, 8, 9, 10, 11].map(|n| w.ed7_point(n).and_then(|p| w.unit_at(p)).is_some())
        } else {
            [false; 5]
        },
        ..Inputs::default()
    };
    for u in w.units() {
        match u.player() {
            ED if u.building().is_some() => i.human_buildings += 1,
            ED if u.weapon_damage().is_some() && !u.is_builder() && !u.is_carrier() => {
                i.human_armed += 1
            }
            REBELS => i.enemy_units += 1,
            UCS => i.ucs_units += 1,
            _ => {}
        }
    }
    i
}

fn arrivals(w: &World, before: &World, e: &Effects) -> Result<()> {
    let mut new = w
        .units()
        .filter(|u| u.id().get() > before.last_issued() && u.player() != ED);
    let mut occupied = before
        .units()
        .flat_map(|u| u.reserved_tiles())
        .collect::<BTreeSet<_>>();
    if !e.orders.is_empty() && e.orders.len() != e.spawns.len() {
        return Err("ED7 incomplete ambush orders".into());
    }
    for (idx, s) in e.spawns.iter().enumerate() {
        let u = new.next().ok_or("missing ED7 wave arrival")?;
        let [a, b, c, d] = s.parts.each_ref().map(|p| p.as_deref());
        let (owner, key) = match (s.player, s.hull.as_str(), a, b, c, d) {
            (0, "EDUHT3", Some("EDWHL3"), None, Some("EDWSR3"), None) => (REBELS, 0),
            (0, "EDUBT2", Some("EDWHL3"), Some("EDWHL3"), Some("EDWSI2"), Some("EDBANNER")) => {
                (REBELS, 1)
            }
            (0, "EDUA41", Some("EDWAMR2"), None, None, None) => (REBELS, 2),
            (1, "UCSUBL2", Some("UCSWBHP3"), Some("UCSBANNER"), Some("UCSBANNER"), None) => {
                (UCS, 3)
            }
            (1, "UCSUBL2", Some("UCSWBHP3"), Some("UCSBANNER"), Some("UCSWSH3"), None) => (UCS, 4),
            _ => return Err("unexpected ED7 wave request".into()),
        };
        let at = placement(before, pos(s.at), &occupied).ok_or("blocked ED7 arrival")?;
        occupied.insert(at);
        let to = if let Some((unit, via, targets)) = e.orders.get(idx) {
            if *unit != idx
                || !targets
                    .iter()
                    .map(|p| Some(pos(*p)))
                    .eq((7..=11).map(|n| before.ed7_point(n)))
            {
                return Err("ED7 unexpected queued factory targets".into());
            }
            pos(*via)
        } else {
            // Timer 5 immediately replaces timer 2's order at tick 72000.
            e.attacks
                .iter()
                .rev()
                .find_map(|(slot, p)| (*slot == s.player).then_some(pos(*p)))
                .ok_or("missing ED7 attack")?
        };
        let ordered = u.command() == Some(Command::Move { unit: u.id(), to })
            || (u.command().is_none() && u.pos() == to);
        if s.script.is_some()
            || u.is_aircraft() != (key == 2)
            || u.anti_air_damage().is_some() != matches!(key, 0 | 2)
            || s.shield != 3
            || u.player() != owner
            || w.ed7_arrival(u) != Some(key)
            || u.pos() != at
            || u.layer() != Layer::Surface
            || !ordered
        {
            return Err(format!("ED7 tick {} expected profile {key} at {at:?} to {to:?}, found {:?} at {:?} with {:?}",w.tick(),w.ed7_arrival(u),u.pos(),u.command()).into());
        }
    }
    if new.next().is_some() {
        return Err("unexpected extra ED7 arrival".into());
    }
    Ok(())
}

pub(crate) fn verify_ed7(dir: &Path) -> Result<()> {
    compare(dir, true, |game| automatic_orders(game, ED))
}
fn compare(dir: &Path, win: bool, orders: impl Fn(&Session) -> Vec<Command>) -> Result<()> {
    let data = Archive::open(dir)?;
    let (map, land) = data.mission("!ds_edmission7")?;
    let script = data.script("ls_ed_m07")?;
    let params = data.parameters()?;
    let mut reference = MissionRun::new(&script, &map, &params, &data)?;
    let mut game = Session::ed7(land, &map, &params, &data, 12)?.with_fog()?;
    let w = game.world();
    let funds = [REBELS, ED, UCS].map(|p| w.credits(p));
    let mut input = observe(w);
    let mut roster = w
        .units()
        .map(|u| (u.id(), u.building().is_some()))
        .collect::<Vec<_>>();
    let mut last = w.last_issued();
    let mut controls = false;
    let mut ai = [false; 2];
    let mut waves = 0;
    let mut losses = 0;
    let mut result = None;
    game.capture_frames();
    while !game.finished() && game.world().tick() < LIMIT {
        let turn = local_turn(&game, ED, orders(&game))?;
        let first = (game.world().tick() == 365
            || reference.timers()[1..=2]
                .iter()
                .any(|v| u64::from(*v) == game.world().tick() + 1))
        .then(|| {
            let mut initial = game.world().clone();
            for o in &turn.orders {
                let _ = initial.issue(Player(o.key.machine.0), o.command);
            }
            initial
        });
        let mut checkpoint = false;
        for (index, tick) in game.advance(turn)?.iter().enumerate() {
            let t = tick.number;
            let w = game.frame(index);
            let Objective::Ed7(actual) = game.frame_objective(index) else {
                return Err("missing ED7 objective".into());
            };
            let previous = (reference.goals(), reference.enabled(), controls);
            let e = reference.step(input)?;
            if t == 1 {
                if e.funding != [(0, funds[0]), (2, funds[1]), (1, funds[2])].into()
                    || e.spawns.len() != 45
                    || e.spawns.iter().any(|s| {
                        let expected = match s.hull.as_str() {
                            "EDUHT3" => [Some("EDWHC2"), None, Some("EDWSR3"), None],
                            "EDUBT2" => [
                                Some("EDWHC2"),
                                Some("EDWHC2"),
                                Some("EDWSR3"),
                                Some("EDBANNER"),
                            ],
                            _ => return true,
                        };
                        s.player != 2
                            || s.shield != 3
                            || s.parts.each_ref().map(|p| p.as_deref()) != expected
                            || w.unit_at(pos(s.at)).is_none_or(|u| {
                                u.player() != ED
                                    || u.weapon_damage().is_none()
                                    || u.anti_air_damage().is_none()
                            })
                    })
                {
                    return Err("ED7 opening mismatch".into());
                }
            } else if !e.spawns.is_empty() {
                let before = index
                    .checked_sub(1)
                    .map(|i| game.frame(i))
                    .or(first.as_ref())
                    .ok_or("missing ED7 wave frame")?;
                arrivals(w, before, &e)?;
                waves += 1;
                writeln!(
                    stdout(),
                    "Tick {t}   ED7 waves {waves}   {} arrivals",
                    e.spawns.len()
                )?;
                checkpoint = true;
            } else if last != w.last_issued()
                && w.units().any(|u| u.id().get() > last && u.player() != ED)
            {
                return Err(format!("unexpected ED7 arrivals at tick {t}").into());
            }
            if t == 3
                && (e.alliances != [(1, 0), (0, 1)]
                    || w.hostile(REBELS, UCS)
                    || w.hostile(UCS, REBELS))
            {
                return Err("ED7 alliance mismatch".into());
            }
            for (p, _) in &e.show {
                if !w.explored(ED, pos(*p)) {
                    return Err(format!("ED7 missing reveal at tick {t}").into());
                }
            }
            controls = e.controls.unwrap_or(controls);
            ai = [e.enemy_ai.unwrap_or(ai[0]), e.ucs_ai.unwrap_or(ai[1])];
            let next = observe(w);
            if last != w.last_issued() || roster.len() != w.units().count() {
                for &(id, building) in &roster {
                    if w.unit(id).is_none() {
                        reference.casualty(building)?;
                        losses += 1;
                    }
                }
                last = w.last_issued();
                roster.clear();
                roster.extend(w.units().map(|u| (u.id(), u.building().is_some())));
            }
            let outcome = reference.outcome();
            if outcome.is_some() {
                result.get_or_insert(t);
            }
            if actual.goals() != reference.goals()
                || actual.enabled() != reference.enabled()
                || actual.controls() != controls
                || [actual.enemy_ai(), actual.ucs_ai()] != ai
                || actual.timers() != reference.timers()
                || next.random != e.draws.last().copied().unwrap_or(input.random)
                || actual.result_tick() != result
                || actual.outcome() != outcome
                || game.frame_complete(index) != (outcome == Some(true))
                || game.frame_finished(index) != outcome.is_some()
                || reference.campaign_message() != outcome.map(|win| (7, if win { 1 } else { 2 }))
            {
                return Err(format!("ED7 tick {t} expected goals {:?}, enabled {:?}, controls {controls}, AI {ai:?}, timers {:?}, result {outcome:?} at {result:?}. Observed {actual:?}",reference.goals(),reference.enabled(),reference.timers()).into());
            }
            if previous != (reference.goals(), reference.enabled(), controls) {
                writeln!(
                    stdout(),
                    "Tick {t}   ED7 goals {:?}   {} defending structures",
                    reference.goals(),
                    next.human_buildings
                )?;
                checkpoint = true;
            }
            input = next;
        }
        if checkpoint || game.finished() {
            let bytes = game.save();
            game = Session::restore(game.world().land().clone(), &bytes)?;
            if game.save() != bytes {
                return Err("ED7 checkpoint changed".into());
            }
            game.capture_frames();
        }
    }
    let at = result.ok_or("ED7 demonstration did not finish")?;
    let cash = game.world().credits(ED);
    if reference.finish(cash)? != [3, i32::try_from(cash)?, 0, 0] {
        return Err("wrong ED7 payout".into());
    }
    if reference.outcome() != Some(win) {
        return Err(format!(
            "unexpected ED7 result {:?} at tick {at}",
            reference.outcome()
        )
        .into());
    }
    let label = if win { "victory" } else { "defeat" };
    writeln!(
        stdout(),
        "ED7 {label} at tick {at}. Goals, {waves} waves, {losses} losses and campaign result matched."
    )?;
    Ok(())
}

#[test]
#[ignore = "release only, set MOON_WD to local WDFiles"]
fn installed_verify_ed7() -> Result<()> {
    verify_ed7(Path::new(&std::env::var_os("MOON_WD").unwrap()))
}
