//! Compare the LC6 rescue against installed ECO observations each tick.
use super::{Archive, Player, Result, automatic_orders, ed4::placement, local_turn};
use crate::{Command, Objective, Pos, Session};
use moon2510::{
    eco::{
        lc6::{Event, Inputs, MissionRun},
        startup::Spawn,
    },
    mission::Location,
    world::World,
};
use std::{
    collections::BTreeSet,
    io::{Write, stdout},
    path::Path,
};

const UCS: Player = Player(0);
const LC: Player = Player(1);
const NEUTRAL: Player = Player(2);

fn pos(at: Location) -> Pos {
    Pos { x: at.x, y: at.y }
}

fn observe(w: &World) -> Inputs {
    Inputs {
        radar: w.lc6_target().and_then(|id| w.unit(id)).map(|u| Location {
            x: u.pos().x,
            y: u.pos().y,
            layer: u.layer(),
        }),
        guard_moving: w
            .lc6_guard()
            .and_then(|id| w.unit(id))
            .map(|u| matches!(u.command(), Some(Command::Move { .. }))),
        headquarters: w.lc6_hq().is_some(),
        lc_armed: w
            .units()
            .filter(|u| u.player() == LC && u.building().is_none() && u.weapon_damage().is_some())
            .count() as u32,
        random: w.random_state(),
    }
}

fn profile(s: &Spawn, plasma: bool) -> Result<usize> {
    let [a, b, c, d] = s.parts.each_ref().map(|p| p.as_deref());
    if s.player != 1 || s.hull != "UCSUHL3" || b.is_some() || d.is_some() {
        return Err("unexpected LC6 arrival".into());
    }
    match (s.shield, a, c, plasma) {
        (0, Some("UCSWBHP3"), Some("UCSWSSP1"), false) => Ok(0),
        (2, Some("UCSWBHC2"), Some("UCSBANNER"), false) => Ok(1),
        (2, Some("UCSWBHC2"), Some("UCSWSH1"), false) => Ok(2),
        (2, Some("UCSWBHG2"), None, false) => Ok(3),
        (2, Some("UCSWBHP3"), Some("UCSBANNER"), true) => Ok(4),
        (2, Some("UCSWBHP3"), Some("UCSWSH1"), true) => Ok(5),
        (2, Some("UCSWBHG2"), None, true) => Ok(6),
        _ => Err("unexpected LC6 arrival profile".into()),
    }
}

fn arrivals(before: &World, w: &World, events: &[Event]) -> Result<()> {
    let spawned = events
        .iter()
        .filter_map(|e| {
            if let Event::Deploy(s, to) = e {
                (s.player != 0).then_some((s, *to))
            } else {
                None
            }
        })
        .collect::<Vec<_>>();
    if w.last_issued().checked_sub(before.last_issued()) != Some(spawned.len() as u32) {
        return Err(format!("LC6 tick {} expected {} arrivals", w.tick(), spawned.len()).into());
    }
    if spawned.is_empty() {
        return Ok(());
    }
    // The port directs the new wave to the script's group attack target.
    let attack = events.iter().find_map(|e| {
        if let Event::Attack(p) = e {
            Some(*p)
        } else {
            None
        }
    });
    let mut occupied = before
        .units()
        .flat_map(|u| u.reserved_tiles())
        .collect::<BTreeSet<_>>();
    let mut new = w.units().filter(|u| u.id().get() > before.last_issued());
    for (request, to) in spawned {
        let u = new.next().ok_or("missing LC6 reinforcement")?;
        let key = profile(request, attack.map(pos) == w.lc6_point(30))?;
        let at =
            placement(before, pos(request.at), &occupied).ok_or("blocked LC6 reinforcement")?;
        occupied.insert(at);
        let order = to.or(attack).map(|p| Command::Move {
            unit: u.id(),
            to: pos(p),
        });
        if u.player() != UCS
            || w.lc6_arrival(u) != Some(key)
            || u.pos() != at
            || u.airborne()
            || (key == 0) != to.is_some()
            || u.command() != order
        {
            return Err(format!("LC6 tick {} expected profile {key} at {at:?} with {order:?}, observed {:?} at {:?} with {:?}",w.tick(),w.lc6_arrival(u),u.pos(),u.command()).into());
        }
    }
    Ok(())
}

#[derive(Default)]
struct Trace {
    ai: [bool; 2],
    mouse: bool,
    clicks: bool,

    waves: u32,
}

impl Trace {
    fn events(&mut self, before: &World, w: &World, events: &[Event]) -> Result<()> {
        let mut rng = before.random_state();
        let mut balance = [NEUTRAL, UCS, LC].map(|p| before.credits(p));
        for e in events {
            match *e {
                Event::Funding { slot: 0, amount } => balance[0] = amount,
                Event::Funding { slot: 1, amount } => balance[1] = amount,
                Event::Funding { slot: 3, amount } => balance[2] = amount,
                Event::Funding { .. } => return Err("unknown LC6 funding slot".into()),
                Event::Random(n) => rng = n,
                Event::EnemyAi { slot, enabled } => self.ai[usize::from(slot)] = enabled,
                // The opening vehicle is preplaced by deployment for stable IDs.
                Event::Deploy(ref s, to) if s.player == 0 => {
                    let radar = w
                        .lc6_target()
                        .and_then(|id| w.unit(id))
                        .ok_or("missing LC6 radar")?;
                    if w.tick() != 1
                        || radar.pos() != pos(s.at)
                        || to.is_some()
                        || s.hull != "UCSUCS"
                        || s.parts != [Some("UCSRADAR1".into()), None, None, None]
                        || s.shield != -1
                    {
                        return Err("unexpected LC6 radar spawn".into());
                    }
                }
                Event::MoveRadar(at) => {
                    let radar = w
                        .lc6_target()
                        .and_then(|id| w.unit(id))
                        .ok_or("missing radar")?;
                    if radar.pos() != pos(at)
                        && radar.command()
                            != Some(Command::Move {
                                unit: radar.id(),
                                to: pos(at),
                            })
                    {
                        return Err("incorrect LC6 radar approach".into());
                    }
                }
                Event::HoldRadar
                    if w.lc6_target()
                        .and_then(|id| w.unit(id))
                        .is_none_or(|u| u.command().is_some()) =>
                {
                    return Err("LC6 radar still moving".into());
                }
                Event::MapClicks(on) => self.clicks = on,
                Event::ViewMouse(on) => self.mouse = on,
                Event::Attack(_) => self.waves += 1,
                Event::Reveal { at, .. } if !w.explored(LC, pos(at)) => {
                    return Err(format!("LC6 tick {} missing reveal at {at:?}", w.tick()).into());
                }
                _ => {}
            }
        }
        if rng != w.random_state() || balance != [NEUTRAL, UCS, LC].map(|p| w.credits(p)) {
            return Err(format!(
                "LC6 tick {} expected balances {balance:?} and RNG {rng}",
                w.tick()
            )
            .into());
        }
        arrivals(before, w, events)
    }
}

pub fn verify_lc6(dir: &Path) -> Result<()> {
    check(dir, LC, Some(true), |game| automatic_orders(game, LC))
}

fn check(
    dir: &Path,
    player: Player,
    expected: Option<bool>,
    orders: impl Fn(&Session) -> Vec<Command>,
) -> Result<()> {
    let a = Archive::open(dir)?;
    let (map, land) = a.mission("!ds_lcmission6")?;
    let script = a.script("ds_lc_M0601")?;
    let mut eco = MissionRun::new(&script, &map)?;
    let mut game = Session::lc6(land, &map, &a.parameters()?, &a, 12)?.with_fog()?;
    let mut trace = Trace {
        mouse: true,
        clicks: true,
        ..Trace::default()
    };
    game.capture_frames();
    while !game.finished() && game.world().tick() < 100_000 {
        let turn = local_turn(&game, player, orders(&game))?;
        let start = game.world().clone();
        let mut before = &start;
        let mut checkpoint = false;
        for (index, tick) in game.advance(turn)?.iter().enumerate() {
            let t = tick.number;
            let w = game.frame(index);
            let Objective::Lc6(goal) = game.frame_objective(index) else {
                return Err("missing LC6 objective".into());
            };
            let previous = (eco.goals(), eco.enabled(), trace.ai, trace.waves);
            let inputs = observe(before);
            let events = eco.step(inputs)?;
            trace.events(before, w, &events)?;
            let outcome = eco.outcome();
            let result = eco.result_tick().map(u64::from);
            if goal.goals() != eco.goals()
                || goal.enabled() != eco.enabled()
                || goal.timers() != eco.timers()
                || goal.outcome() != outcome
                || goal.result_tick() != result
                || [false, goal.enemy_ai()] != trace.ai
                || goal.controls() != trace.clicks
                || goal.controls() != trace.mouse
                || w.lc6_released() != goal.enemy_ai()
                || w.lc6_target()
                    .and_then(|id| w.unit(id))
                    .is_some_and(|u| u.player() != if goal.enemy_ai() { LC } else { NEUTRAL })
                || result.is_none() && u64::from(eco.tick()) != t
                || eco.campaign_message() != outcome.map(|win| (5, if win { 1 } else { 2 }))
                || game.frame_complete(index) != (outcome == Some(true))
                || game.frame_finished(index) != outcome.is_some()
            {
                return Err(format!("LC6 tick {t} expected goals {:?}, enabled {:?}, timers {:?}, AI {:?}, controls {}, result {outcome:?} at {result:?}, inputs {inputs:?}, observed {goal:?}",eco.goals(),eco.enabled(),eco.timers(),trace.ai,trace.clicks).into());
            }
            if previous != (eco.goals(), eco.enabled(), trace.ai, trace.waves) {
                checkpoint = true;
                writeln!(
                    stdout(),
                    "Tick {t}   LC goals {:?}   radar {:?}   HQ {}   {} waves",
                    eco.goals(),
                    inputs.radar.map(pos),
                    inputs.headquarters,
                    trace.waves
                )?;
            }
            before = w;
        }
        if checkpoint || game.finished() {
            let bytes = game.save();
            game = Session::restore(game.world().land().clone(), &bytes)?;
            if game.save() != bytes {
                return Err(
                    format!("LC6 checkpoint changed at tick {}", game.world().tick()).into(),
                );
            }
            game.capture_frames();
            if expected.is_none() && trace.waves == 2 && !game.finished() {
                return Ok(());
            }
        }
    }
    let t = eco
        .result_tick()
        .ok_or("LC6 demonstration did not finish by tick 100000")?;
    let cash = game.world().credits(LC);
    if eco.finish(cash)? != [3, i32::try_from(cash)?, 0, 0] {
        return Err("unexpected LC6 payout".into());
    }
    if eco.outcome() != expected {
        return Err(format!("unexpected LC6 result {:?} at tick {t}", eco.outcome()).into());
    }
    let result = if expected == Some(true) {
        "victory"
    } else {
        "defeat"
    };
    writeln!(
        stdout(),
        "LC6 {result} at tick {t}. Goals, timers, arrivals and campaign result matched. Script forwarded {cash} credits."
    )?;
    Ok(())
}

#[test]
#[ignore = "release only, set MOON_WD to local WDFiles"]
fn installed_verify_lc6() -> Result<()> {
    verify_lc6(Path::new(&std::env::var_os("MOON_WD").unwrap()))
}

#[test]
#[ignore = "release only, set MOON_WD to local WDFiles"]
fn installed_lc6_waves_while_radar_waits() -> Result<()> {
    check(
        Path::new(&std::env::var_os("MOON_WD").unwrap()),
        LC,
        None,
        |_| Vec::new(),
    )
}

#[test]
#[ignore = "release only, set MOON_WD to local WDFiles"]
fn installed_lc6_ambush() -> Result<()> {
    check(
        Path::new(&std::env::var_os("MOON_WD").unwrap()),
        UCS,
        Some(false),
        |game| {
            let w = game.world();
            if !w.lc6_released() {
                return Vec::new();
            }
            let Some(radar) = w
                .lc6_target()
                .and_then(|id| w.unit(id))
                .filter(|u| w.visible_unit(UCS, u))
            else {
                return Vec::new();
            };
            w.units()
                .filter(|u| u.player() == UCS && u.can_attack(radar))
                .filter_map(|u| {
                    let c = Command::Attack {
                        unit: u.id(),
                        target: radar.id(),
                    };
                    (u.command() != Some(c)).then_some(c)
                })
                .collect()
        },
    )
}
