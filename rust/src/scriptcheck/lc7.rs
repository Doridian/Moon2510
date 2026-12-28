//! Compare the LC7 orbital drop against installed ECO observations each tick.
use super::{Archive, Player, Result, automatic_orders, ed4::placement, local_turn};
use crate::{Command, Objective, Pos, Session};
use moon2510::{
    eco::{
        lc7::{Event, Inputs, MissionRun},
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

const ED: Player = Player(0);
const LC: Player = Player(1);
const LABS: Player = Player(2);

fn pos(at: Location) -> Pos {
    Pos { x: at.x, y: at.y }
}

fn observe(w: &World) -> Inputs {
    let mut i = Inputs {
        scout: w.lc7_scout().and_then(|id| w.unit(id)).map(|u| Location {
            x: u.pos().x,
            y: u.pos().y,
            layer: u.layer(),
        }),
        ed_cash: w.credits(ED),
        labs: [7, 8, 9].map(|j| {
            w.lc7_point(j)
                .and_then(|p| w.unit_at(p))
                .is_some_and(|u| u.building().is_some())
        }),
        random: w.random_state(),
        ..Inputs::default()
    };
    for u in w.units() {
        let armed = u.weapon_damage().is_some() || u.anti_air_damage().is_some();
        match (u.player(), u.building().is_some()) {
            (ED, true) => i.ed_buildings += 1,
            (ED, false) if armed && w.lc7_arrival(u) != Some(2) => i.ed_armed += 1,
            (LC, true) => i.lc_buildings += 1,
            (LC, false) => {
                i.lc_units += 1;
                i.lc_armed += u32::from(armed);
            }
            _ => {}
        }
    }
    i
}

fn profile(s: &Spawn) -> Result<usize> {
    if s.player != 2 || s.script.is_some() {
        return Err("unexpected LC7 arrival".into());
    }
    match (
        s.hull.as_str(),
        s.shield,
        s.parts.each_ref().map(|p| p.as_deref()),
    ) {
        ("EDUA22", -1, [Some("EDWAR2"), None, None, None]) => Ok(0),
        ("EDUBT2", 3, [Some("EDWHC1"), Some("EDBANNER"), Some("EDWSR3"), None]) => Ok(1),
        (
            "EDUBT2",
            3,
            [
                Some("EDWHC1"),
                Some("EDWHC1"),
                Some("EDWSR3"),
                Some("EDSCREAMER3"),
            ],
        ) => Ok(2),
        _ => Err("unexpected LC7 arrival profile".into()),
    }
}

fn arrivals(before: &World, w: &World, events: &[Event]) -> Result<()> {
    let spawned = events
        .iter()
        .filter_map(|e| {
            if let Event::Deploy(s) = e {
                Some(s)
            } else {
                None
            }
        })
        .collect::<Vec<_>>();
    // An LC order may finish on the same tick as an ED deployment.
    let mut new = w
        .units()
        .filter(|u| u.player() == ED && u.id().get() > before.last_issued());
    if spawned.is_empty() {
        return if new.next().is_none() {
            Ok(())
        } else {
            Err("unexpected LC7 arrival".into())
        };
    }
    let patrol = events
        .iter()
        .filter_map(|e| {
            if let Event::Patrol(p) = e {
                Some(pos(*p))
            } else {
                None
            }
        })
        .collect::<Vec<_>>();
    if !patrol.is_empty()
        && !patrol
            .iter()
            .copied()
            .map(Some)
            .eq([5, 5, 2].map(|i| w.lc7_point(i)))
    {
        return Err("unexpected LC7 scout route".into());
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
    for request in spawned {
        let u = new.next().ok_or("missing LC7 arrival")?;
        let key = profile(request)?;
        let at = placement(before, pos(request.at), &occupied).ok_or("blocked LC7 arrival")?;
        occupied.insert(at);
        let to = if key == 0 {
            patrol.first().copied()
        } else {
            attack.map(pos)
        };
        if w.lc7_arrival(u) != Some(key)
            || u.pos() != at
            || u.airborne() != (key == 0)
            || to.is_none()
            || u.command() != to.map(|to| Command::Move { unit: u.id(), to })
        {
            return Err(format!("LC7 tick {} expected profile {key} at {at:?} moving to {to:?}, observed {:?} at {:?} with {:?}",w.tick(),w.lc7_arrival(u),u.pos(),u.command()).into());
        }
    }
    if new.next().is_some() {
        return Err("unexpected LC7 arrival".into());
    }
    Ok(())
}

#[derive(Default)]
struct Trace {
    ai: bool,
    artifact: Option<Location>,
    mouse: bool,
    clicks: bool,

    waves: u32,
}

impl Trace {
    fn events(
        &mut self,
        before: &World,
        w: &World,
        map: &moon2510::mission::Mission,
        events: &[Event],
    ) -> Result<()> {
        let mut random = before.random_state();
        let mut cash = before.credits(ED);
        for e in events {
            match *e {
                Event::Funding { slot, amount } => {
                    let player = match slot {
                        0 => LABS,
                        2 => ED,
                        3 => LC,
                        _ => return Err("invalid LC7 player".into()),
                    };
                    if before.credits(player) != amount {
                        return Err("wrong LC7 initial credits".into());
                    }
                }
                Event::AddEdCash(amount) => {
                    cash = cash.checked_add(amount).ok_or("LC7 funding overflow")?
                }
                Event::Artefact(at) => {
                    if Some(pos(at)) != w.lc7_point(10) {
                        return Err("wrong LC7 artefact site".into());
                    }
                    self.artifact = Some(at);
                }
                Event::Random(r) => random = r,
                Event::Attack(_) => self.waves += 1,
                Event::EnemyAi { slot: 2, enabled } => self.ai = enabled,
                Event::ViewMouse(v) => self.mouse = v,
                Event::MapClicks(v) => self.clicks = v,
                Event::Reveal { at, .. }
                    if (at.x != 0 || at.y != 0) && !w.explored(LC, pos(at)) =>
                {
                    return Err(format!("missing LC7 reveal at tick {} {at:?}", w.tick()).into());
                }
                Event::AssignCarrier { point, target } => {
                    let locate = |id: u8| map.point(id.into()).and_then(|p| before.unit_at(pos(p)));
                    if !locate(point).is_some_and(|u| u.player() == ED && u.building().is_none())
                        || !locate(target)
                            .is_some_and(|u| u.player() == ED && u.building().is_some())
                    {
                        return Err("incorrect LC7 logistics setup".into());
                    }
                }
                _ => {}
            }
        }
        if random != w.random_state() || cash != w.credits(ED) {
            return Err(format!("LC7 tick {} unexpected ED balance or RNG", w.tick()).into());
        }
        arrivals(before, w, events)
    }
}

pub fn verify_lc7(dir: &Path) -> Result<()> {
    check(dir, true, true, |game| automatic_orders(game, LC))
}

fn check(
    dir: &Path,
    fog: bool,
    expected: bool,
    orders: impl Fn(&Session) -> Vec<Command>,
) -> Result<()> {
    let a = Archive::open(dir)?;
    let (map, land) = a.mission("!ds_lcmission7")?;
    let script = a.script("ds_lc_M0701")?;
    let mut eco = MissionRun::new(&script, &map)?;
    let mut game = Session::lc7(land, &map, &a.parameters()?, &a, 12)?;
    if fog {
        game = game.with_fog()?;
    }
    let mut trace = Trace {
        mouse: true,
        clicks: true,
        ..Trace::default()
    };
    game.capture_frames();
    while !game.finished() && game.world().tick() < 400_000 {
        let turn = local_turn(&game, LC, orders(&game))?;
        let start = game.world().clone();
        let mut before = &start;
        let mut checkpoint = false;
        for (index, tick) in game.advance(turn)?.iter().enumerate() {
            let t = tick.number;
            let w = game.frame(index);
            let Objective::Lc7(goal) = game.frame_objective(index) else {
                return Err("missing LC7 objective".into());
            };
            let previous = (eco.goals(), eco.enabled(), trace.ai, trace.waves);
            let inputs = observe(before);
            let events = eco.step(inputs)?;
            trace.events(before, w, &map, &events)?;
            if before.units().count() != w.units().count()
                || w.last_issued() != before.last_issued()
            {
                for u in before.units().filter(|u| w.unit(u.id()).is_none()) {
                    eco.casualty(u.building().is_some())?;
                }
            }
            if let Some(site) = trace.artifact
                && w.unit_at(pos(site))
                    .is_some_and(|u| u.player() == LC && u.building().is_none())
                && eco.pickup(3, site)?
            {
                trace.artifact = None;
            }
            let outcome = eco.outcome();
            let result = eco.result_tick().map(u64::from);
            if goal.goals() != eco.goals()
                || goal.enabled() != eco.enabled()
                || goal.timers() != eco.timers()
                || goal.outcome() != outcome
                || goal.result_tick() != result
                || goal.enemy_ai() != trace.ai
                || goal.controls() != trace.clicks
                || goal.controls() != trace.mouse
                || result.is_none() && u64::from(eco.tick()) != t
                || eco.campaign_message() != outcome.map(|win| (6, if win { 1 } else { 2 }))
                || game.frame_complete(index) != (outcome == Some(true))
                || game.frame_finished(index) != outcome.is_some()
            {
                return Err(format!("LC7 tick {t} expected goals {:?}, enabled {:?}, timers {:?}, AI {:?}, controls {}, result {outcome:?} at {result:?}, inputs {inputs:?}, observed {goal:?}",eco.goals(),eco.enabled(),eco.timers(),trace.ai,trace.clicks).into());
            }
            if previous != (eco.goals(), eco.enabled(), trace.ai, trace.waves) {
                checkpoint = true;
                writeln!(
                    stdout(),
                    "Tick {t}   LC goals {:?}   ED structures {}   {} waves",
                    eco.goals(),
                    inputs.ed_buildings,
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
                    format!("LC7 checkpoint changed at tick {}", game.world().tick()).into(),
                );
            }
            game.capture_frames();
        }
    }
    let t = eco
        .result_tick()
        .ok_or("LC7 demonstration did not finish by tick 400000")?;
    let cash = game.world().credits(LC);
    if eco.finish(cash)? != [3, i32::try_from(cash)?, 0, 0] {
        return Err("unexpected LC7 payout".into());
    }
    if eco.outcome() != Some(expected) {
        return Err(format!("unexpected LC7 result {:?} at tick {t}", eco.outcome()).into());
    }
    let result = if expected { "victory" } else { "defeat" };
    writeln!(
        stdout(),
        "LC7 {result} at tick {t}. Goals, timers, arrivals and campaign result matched. Script forwarded {cash} credits."
    )?;
    Ok(())
}

#[test]
#[ignore = "release only, set MOON_WD to local WDFiles"]
fn installed_verify_lc7() -> Result<()> {
    verify_lc7(Path::new(&std::env::var_os("MOON_WD").unwrap()))
}

#[test]
#[ignore = "release only, set MOON_WD to local WDFiles"]
fn installed_lc7_no_foothold() -> Result<()> {
    check(
        Path::new(&std::env::var_os("MOON_WD").unwrap()),
        true,
        false,
        |_| Vec::new(),
    )
}

#[test]
#[ignore = "release only, set MOON_WD to local WDFiles"]
fn installed_lc7_open_early_pickup() -> Result<()> {
    check(
        Path::new(&std::env::var_os("MOON_WD").unwrap()),
        false,
        true,
        |game| automatic_orders(game, LC),
    )
}
