//! Compare each ED6 simulation tick with the installed script. Supply
//! precombat observations before the script and truck survivors on loss.
use super::{Archive, Player, Result, automatic_orders, ed4::placement, local_turn};
use crate::{Command, Objective, Pos, Session};
use moon2510::{
    eco::ed6::{Dam, Effects, Inputs},
    mission::{Layer, Location},
    world::World,
};
use std::{
    collections::BTreeSet,
    io::{Write, stdout},
    path::Path,
};

const ED: Player = Player(1);
const GROUND: Player = Player(0);
const AIR: Player = Player(2);
const LIMIT: u64 = 400000;

fn pos(at: Location) -> Pos {
    Pos { x: at.x, y: at.y }
}

fn observe(w: &World) -> Inputs {
    let mut i = Inputs {
        random: w.random_state(),
        trucks: w.ed6_trucks().map(|id| {
            id.and_then(|id| w.unit(id)).map(|u| Location {
                x: u.pos().x,
                y: u.pos().y,
                layer: u.layer(),
            })
        }),
        ..Inputs::default()
    };
    for u in w.units() {
        if u.building().is_some() {
            match u.player() {
                GROUND => i.enemy_buildings += 1,
                AIR => i.south_buildings += 1,
                _ => {}
            }
        } else if u.weapon_damage().is_some() && !u.is_builder() && !u.is_carrier() {
            match u.player() {
                GROUND => i.enemy_armed += 1,
                AIR => i.south_armed += 1,
                ED => i.human_armed += 1,
                _ => {}
            }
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
    for s in &e.spawns {
        let u = new.next().ok_or("missing ED6 wave arrival")?;
        let [a, b, c, d] = s.parts.each_ref().map(|p| p.as_deref());
        let (owner, key) = match (s.player, s.hull.as_str(), a, c) {
            (0, "EDUHT3", Some("EDWHC2"), Some("EDBANNER")) => (GROUND, 0),
            (0, "EDUHT3", Some("EDWHL3"), Some("EDWSR3")) => (GROUND, 1),
            (8, "EDUA41", Some("EDWAMR2"), None) => (AIR, 2),
            _ => return Err("unexpected ED6 arrival request".into()),
        };
        let at = placement(before, pos(s.at), &occupied).ok_or("blocked ED6 arrival")?;
        occupied.insert(at);
        let to = e
            .attacks
            .iter()
            .find_map(|(slot, p)| (*slot == s.player).then_some(pos(*p)))
            .ok_or("missing ED6 attack")?;
        let ordered = u.command() == Some(Command::Move { unit: u.id(), to })
            || (u.command().is_none() && u.pos() == to);
        if b.is_some()
            || d.is_some()
            || s.shield != 3
            || u.player() != owner
            || w.ed6_arrival(u) != Some(key)
            || u.is_aircraft() != (key == 2)
            || u.anti_air_damage().is_some() != (key != 0)
            || u.pos() != at
            || u.layer() != Layer::Surface
            || !ordered
        {
            return Err(format!("ED6 tick {} expected profile {key} at {at:?} to {to:?}, found {:?} at {:?} with {:?}",w.tick(),w.ed6_arrival(u),u.pos(),u.command()).into());
        }
    }
    if new.next().is_some() {
        return Err("unexpected extra ED6 arrival".into());
    }
    Ok(())
}

pub(crate) fn verify_ed6(dir: &Path) -> Result<()> {
    compare(dir, true, |game| automatic_orders(game, ED))
}
fn compare(dir: &Path, win: bool, orders: impl Fn(&Session) -> Vec<Command>) -> Result<()> {
    let data = Archive::open(dir)?;
    let (map, land) = data.mission("!ds_edmission6")?;
    let script = data.script("ls_ed_m06")?;
    let params = data.parameters()?;
    let mut reference = Dam::new(&script, &map, &params, &data)?;
    let mut game = Session::ed6(land, &map, &params, &data, 12)?.with_fog()?;
    let w = game.world();
    let funds = [GROUND, ED, AIR].map(|p| w.credits(p));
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
        let first = reference.timers()[1..=2]
            .iter()
            .any(|v| u64::from(*v) == game.world().tick() + 1)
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
            let Objective::Ed6(actual) = game.frame_objective(index) else {
                return Err("missing ED6 objective".into());
            };
            let previous = (reference.goals(), reference.enabled(), controls);
            let e = reference.step(input)?;
            if t == 1 {
                if e.funding != [(0, funds[0]), (2, funds[1]), (8, funds[2])].into()
                    || e.spawns.len() != 3
                    || e.spawns.iter().enumerate().any(|(k, s)| {
                        input.trucks[k] != Some(s.at)
                            || s.hull != "EDUMM11"
                            || s.player != 2
                            || s.shield != 3
                    })
                {
                    return Err("ED6 opening mismatch".into());
                }
            } else if !e.spawns.is_empty() || !e.attacks.is_empty() {
                let before = index
                    .checked_sub(1)
                    .map(|i| game.frame(i))
                    .or(first.as_ref())
                    .ok_or("missing ED6 wave frame")?;
                arrivals(w, before, &e)?;
                waves += e.attacks.len();
                writeln!(
                    stdout(),
                    "Tick {t}   ED6 waves {waves}   {} arrivals",
                    e.spawns.len()
                )?;
                checkpoint = true;
            } else if last != w.last_issued()
                && w.units().any(|u| u.id().get() > last && u.player() != ED)
            {
                return Err(format!("unexpected ED6 arrivals at tick {t}").into());
            }
            if t == 3
                && (e.alliances != [(0, 8), (8, 0)]
                    || w.hostile(GROUND, AIR)
                    || w.hostile(AIR, GROUND))
            {
                return Err("ED6 alliance mismatch".into());
            }
            for (p, _) in &e.show {
                if !w.explored(ED, pos(*p)) {
                    return Err(format!("ED6 missing reveal at tick {t}").into());
                }
            }
            controls = e.controls.unwrap_or(controls);
            ai = [e.enemy_ai.unwrap_or(ai[0]), e.south_ai.unwrap_or(ai[1])];
            let next = observe(w);
            if last != w.last_issued() || roster.len() != w.units().count() {
                for &(id, building) in &roster {
                    if w.unit(id).is_none() {
                        reference.casualty(building, next.trucks)?;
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
                || [actual.enemy_ai(); 2] != ai
                || actual.timers() != reference.timers()[..4]
                || next.random != e.random.unwrap_or(input.random)
                || actual.result_tick() != result
                || actual.outcome() != outcome
                || game.frame_complete(index) != (outcome == Some(true))
                || game.frame_finished(index) != outcome.is_some()
                || reference.campaign_message() != outcome.map(|win| (6, if win { 1 } else { 2 }))
            {
                return Err(format!("ED6 tick {t} expected goals {:?}, enabled {:?}, controls {controls}, AI {ai:?}, timers {:?}, result {outcome:?} at {result:?}. Observed {actual:?}",reference.goals(),reference.enabled(),reference.timers()).into());
            }
            if previous != (reference.goals(), reference.enabled(), controls) {
                writeln!(
                    stdout(),
                    "Tick {t}   ED6 goals {:?}   {} dam buildings",
                    reference.goals(),
                    next.enemy_buildings
                )?;
                checkpoint = true;
            }
            input = next;
        }
        if checkpoint || game.finished() {
            let bytes = game.save();
            game = Session::restore(game.world().land().clone(), &bytes)?;
            if game.save() != bytes {
                return Err("ED6 checkpoint changed".into());
            }
            game.capture_frames();
        }
    }
    let at = result.ok_or("ED6 demonstration did not finish")?;
    reference.finish()?;
    if reference.outcome() != Some(win) {
        return Err(format!(
            "unexpected ED6 result {:?} at tick {at}",
            reference.outcome()
        )
        .into());
    }
    let label = if win { "victory" } else { "defeat" };
    writeln!(
        stdout(),
        "ED6 {label} at tick {at}. Goals, {waves} waves, {losses} losses and campaign result matched."
    )?;
    Ok(())
}

#[test]
#[ignore = "release only, set MOON_WD to local WDFiles"]
fn installed_verify_ed6() -> Result<()> {
    verify_ed6(Path::new(&std::env::var_os("MOON_WD").unwrap()))
}

#[test]
#[ignore = "release only, set MOON_WD to local WDFiles"]
fn installed_ed6_undefended_trucks() -> Result<()> {
    // The opening wave reaches the trucks if they stay at the base.
    compare(
        Path::new(&std::env::var_os("MOON_WD").unwrap()),
        false,
        |game| {
            let w = game.world();
            let trucks = w.ed6_trucks();
            automatic_orders(game, ED)
                .into_iter()
                .filter(
                    |cmd| !matches!(cmd,Command::Move{unit,..} if trucks.contains(&Some(*unit))),
                )
                .collect()
        },
    )
}
