//! Compare each displayed LC5 tick against the installed ECO. Original
//! slot zero is the third live faction, independent of both input streams.
use super::{Archive, Player, Result, automatic_orders, ed4::placement, local_turn};
use crate::{Command, Objective, Pos, Session};
use moon2510::{
    eco::{
        lc5::{Event, Inputs, MissionRun, Relation},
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

fn observe(w: &World, contact: [Pos; 3]) -> Inputs {
    let mut i = Inputs {
        explored: contact.map(|p| w.explored(LC, p)),
        random: w.random_state(),
        ..Inputs::default()
    };
    for u in w.units() {
        match (u.player(), u.building().is_some()) {
            (UCS, true) => i.ucs_buildings += 1,
            (NEUTRAL, true) => i.neutral_buildings += 1,
            (LC, true) => i.lc_buildings += 1,
            (LC, false) => {
                i.lc_units += 1;
                if u.weapon_damage().is_some() && !u.is_builder() && !u.is_carrier() {
                    i.lc_armed += 1;
                }
            }
            _ => {}
        }
    }
    i
}

fn profile(s: &Spawn, ambush: bool) -> Result<usize> {
    let [a, b, c, d] = s.parts.each_ref().map(|p| p.as_deref());
    if s.shield != 0 || d.is_some() {
        return Err("unexpected LC5 shield or mount".into());
    }
    match (s.player, s.hull.as_str(), a, b, c) {
        (3, "LCUCR1", Some("LCWHL2"), None, Some("LCWSL2")) => Ok(0),
        (3, "LCUCR1", Some("LCWHL2"), None, Some("LCBANNER")) => Ok(1),
        (1, "UCSUHL3", Some("UCSWBHP3"), None, Some("UCSWSSP1")) => Ok(2),
        (1, "UCSUHL3", Some("UCSWBHP3"), None, Some("UCSBANNER")) => Ok(if ambush { 3 } else { 6 }),
        (1, "UCSUHL3", Some("UCSWBHP3"), None, Some("UCSWSSP2")) => Ok(4),
        (1, "UCSUA31", Some("UCSWAPB2"), None, None) => Ok(5),
        (1, "UCSUBL2", Some("UCSWBHP3"), Some("UCSWSSP2"), Some("UCSWSSP2")) => Ok(7),
        (1, "UCSUBL2", Some("UCSWBHP3"), Some("UCSWSSP2"), Some("UCSBANNER")) => Ok(8),
        _ => Err("unexpected LC5 arrival specification".into()),
    }
}

fn arrivals(before: &World, w: &World, events: &[Event]) -> Result<()> {
    let spawned = events
        .iter()
        .filter_map(|e| {
            if let Event::Deploy(s, to) = e {
                Some((s, *to))
            } else {
                None
            }
        })
        .collect::<Vec<_>>();
    if w.last_issued().checked_sub(before.last_issued()) != Some(spawned.len() as u32) {
        return Err(format!("LC5 tick {} expected {} arrivals", w.tick(), spawned.len()).into());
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
        let u = new.next().ok_or("missing LC5 reinforcement")?;
        let key = profile(request, to.is_some())?;
        let at =
            placement(before, pos(request.at), &occupied).ok_or("blocked LC5 reinforcement")?;
        occupied.insert(at);
        let order = to.or(attack).map(|p| Command::Move {
            unit: u.id(),
            to: pos(p),
        });
        if u.player() != if request.player == 3 { LC } else { UCS }
            || w.lc5_arrival(u) != Some(key)
            || u.pos() != at
            || u.airborne() != (key == 5)
            || u.command() != order
        {
            return Err(format!("LC5 tick {} expected profile {key} at {at:?} with {order:?}, observed {:?} at {:?} with {:?}",w.tick(),w.lc5_arrival(u),u.pos(),u.command()).into());
        }
    }
    Ok(())
}

#[derive(Default)]
struct Trace {
    ai: [bool; 2],
    mouse: bool,
    clicks: bool,
    allied: bool,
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
                Event::Funding { .. } => return Err("unknown LC5 funding slot".into()),
                Event::Random(n) => rng = n,
                Event::EnemyAi { slot, enabled } => self.ai[usize::from(slot)] = enabled,
                Event::Diplomacy {
                    from: 3,
                    to: 0,
                    relation: Relation::Ally,
                } => self.allied = true,
                Event::MapClicks(on) => self.clicks = on,
                Event::ViewMouse(on) => self.mouse = on,
                Event::Attack(_) => self.waves += 1,
                Event::Reveal { at, .. } if !w.explored(LC, pos(at)) => {
                    return Err(format!("LC5 tick {} missing reveal at {at:?}", w.tick()).into());
                }
                _ => {}
            }
        }
        if rng != w.random_state() || balance != [NEUTRAL, UCS, LC].map(|p| w.credits(p)) {
            return Err(format!(
                "LC5 tick {} expected balances {balance:?} and RNG {rng}",
                w.tick()
            )
            .into());
        }
        arrivals(before, w, events)
    }
}

pub fn verify_lc5(dir: &Path) -> Result<()> {
    check(dir, true, |game| automatic_orders(game, LC))
}

fn check(dir: &Path, win: bool, orders: impl Fn(&Session) -> Vec<Command>) -> Result<()> {
    let a = Archive::open(dir)?;
    let (map, land) = a.mission("!ds_lcmission5")?;
    let script = a.script("ds_lc_M0501")?;
    let mut eco = MissionRun::new(&script, &map)?;
    let mut game = Session::lc5(land, &map, &a.parameters()?, &a, 12)?.with_fog()?;
    let mut contact = [Pos { x: 0, y: 0 }; 3];
    for (n, p) in contact.iter_mut().enumerate() {
        *p = pos(map.point(n as u32).ok_or("missing LC5 contact point")?);
    }
    let mut trace = Trace::default();
    game.capture_frames();
    while !game.finished() && game.world().tick() < 100_000 {
        let turn = local_turn(&game, LC, orders(&game))?;
        let start = game.world().clone();
        let mut before = &start;
        let mut checkpoint = false;
        for (index, tick) in game.advance(turn)?.iter().enumerate() {
            let t = tick.number;
            let w = game.frame(index);
            let Objective::Lc5(goal) = game.frame_objective(index) else {
                return Err("missing LC5 objective".into());
            };
            let previous = (eco.goals(), eco.enabled(), trace.ai, trace.waves);
            let inputs = observe(before, contact);
            let events = eco.step(inputs)?;
            trace.events(before, w, &events)?;
            if before.units().count() != w.units().count()
                || w.last_issued() != before.last_issued()
            {
                for _ in before
                    .units()
                    .filter(|u| u.building().is_some() && w.unit(u.id()).is_none())
                {
                    eco.building_lost()?;
                }
            }
            let outcome = eco.outcome();
            let result = eco.result_tick().map(u64::from);
            if goal.goals() != eco.goals()
                || goal.enabled() != eco.enabled()
                || goal.timers() != eco.timers()
                || goal.outcome() != outcome
                || goal.result_tick() != result
                || [goal.ally_ai(), goal.enemy_ai()] != trace.ai
                || goal.controls() != trace.clicks
                || goal.controls() != trace.mouse
                || goal.contacted() != trace.allied
                || w.lc5_contacted() != trace.allied
                || result.is_none() && u64::from(eco.tick()) != t
                || eco.campaign_message() != outcome.map(|win| (4, if win { 1 } else { 2 }))
                || game.frame_complete(index) != (outcome == Some(true))
                || game.frame_finished(index) != outcome.is_some()
            {
                return Err(format!("LC5 tick {t} expected goals {:?}, enabled {:?}, timers {:?}, AI {:?}, controls {}, result {outcome:?} at {result:?}, inputs {inputs:?}, observed {goal:?}",eco.goals(),eco.enabled(),eco.timers(),trace.ai,trace.clicks).into());
            }
            if previous != (eco.goals(), eco.enabled(), trace.ai, trace.waves) {
                checkpoint = true;
                writeln!(
                    stdout(),
                    "Tick {t}   LC goals {:?}   {} allied buildings   {} hostile buildings   {} waves",
                    eco.goals(),
                    inputs.neutral_buildings,
                    inputs.ucs_buildings,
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
                    format!("LC5 checkpoint changed at tick {}", game.world().tick()).into(),
                );
            }
            game.capture_frames();
        }
    }
    let t = eco
        .result_tick()
        .ok_or("LC5 demonstration did not finish by tick 100000")?;
    let cash = game.world().credits(LC);
    if eco.finish(cash)? != [3, i32::try_from(cash)?, 0, 0] {
        return Err("unexpected LC5 payout".into());
    }
    if eco.outcome() != Some(win) {
        return Err(format!("unexpected LC5 result {:?} at tick {t}", eco.outcome()).into());
    }
    if !win && (trace.waves == 0 || eco.goals() != [1, 0, 2]) {
        return Err("missing LC5 wave or defeat".into());
    }
    let result = if win { "victory" } else { "defeat" };
    writeln!(
        stdout(),
        "LC5 {result} at tick {t}. Goals, timers, arrivals and campaign result matched. Script forwarded {cash} credits."
    )?;
    Ok(())
}

#[test]
#[ignore = "release only, set MOON_WD to local WDFiles"]
fn installed_verify_lc5() -> Result<()> {
    verify_lc5(Path::new(&std::env::var_os("MOON_WD").unwrap()))
}

#[test]
#[ignore = "release only, set MOON_WD to local WDFiles"]
fn installed_lc5_undefended_observer() -> Result<()> {
    // Drive through the hostile base without returning fire. The observer
    // stays behind, exposed to the first wave. Its loss alone cannot end
    // the mission. A subsequent building loss must wake the script poll.
    check(
        Path::new(&std::env::var_os("MOON_WD").unwrap()),
        false,
        |game| {
            let w = game.world();
            let Objective::Lc5(goal) = game.objective() else {
                unreachable!()
            };
            if !goal.controls() || !w.tick().is_multiple_of(200) {
                return Vec::new();
            }
            let army = w
                .units()
                .filter(|u| u.player() == LC && u.weapon_damage().is_some())
                .map(|u| u.id())
                .collect::<Vec<_>>();
            let target = if goal.contacted() {
                Pos { x: 32, y: 37 }
            } else {
                w.lc5_point(2).unwrap()
            };
            moon2510::skirmish::formation(w, LC, &army, target)
        },
    )
}
