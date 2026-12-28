//! Compare the installed UCS6 mission with presented ticks, including
//! script-slot identity through combat, ownership changes and restores.
use crate::{
    Archive, Command, Objective, Player, Pos, Result, Session, automatic_orders, local_turn,
};
use moon2510::{
    eco::ucs6::{Event, Inputs, MissionRun},
    mission::{Layer, Location},
    world::{UnitId, World},
};
use std::{
    collections::BTreeSet,
    io::{Write, stdout},
    path::Path,
};

const HUMAN: Player = Player(1);
const ED: Player = Player(0);
const LC: Player = Player(2);
const NEUTRAL: Player = Player(3);

fn player(slot: u8) -> Result<Player> {
    match slot {
        1 => Ok(HUMAN),
        2 => Ok(ED),
        3 => Ok(LC),
        5 => Ok(NEUTRAL),
        _ => Err("unknown UCS6 slot".into()),
    }
}

fn pos(p: Location) -> Pos {
    Pos { x: p.x, y: p.y }
}

#[derive(Default)]
struct Trace {
    trucks: [Option<UnitId>; 5],
    transferred: [bool; 5],
    convoy: bool,
    wave: bool,
    ally: bool,
    ed: bool,
    lc: bool,
    mouse: bool,
    clicks: bool,
}

impl Trace {
    fn observe(&self, w: &World, points: &[Pos; 50]) -> Result<Inputs> {
        let mut input = Inputs {
            human_explored: std::array::from_fn(|i| w.explored(HUMAN, points[i + 10])),
            lc_explored: w.explored(
                LC,
                Pos {
                    x: points[7].x + 10,
                    ..points[7]
                },
            ),
            ..Inputs::default()
        };
        for u in w.units() {
            match (u.player(), u.building().is_some()) {
                (HUMAN, true) => input.human.buildings += 1,
                (HUMAN, false) => input.human.vehicles += 1,
                (ED, true) => input.ed_buildings += 1,
                (LC, true) => input.lc_buildings += 1,
                _ => (),
            }
        }
        let actual = w.ucs6_trucks();
        for (i, id) in self.trucks.iter().enumerate() {
            let truck = id.and_then(|id| w.unit(id));
            if truck.map(|u| u.id()) != actual[i] {
                return Err(format!("UCS6 tick {} wrong truck in slot {}", w.tick(), i + 1).into());
            }
            if let Some(u) = truck {
                if u.player() != if self.transferred[i] { HUMAN } else { NEUTRAL } {
                    return Err(
                        format!("UCS6 tick {} wrong owner of truck {}", w.tick(), i + 1).into(),
                    );
                }
                input.trucks[i] = Some(Location {
                    x: u.pos().x,
                    y: u.pos().y,
                    layer: u.layer(),
                });
            }
        }
        Ok(input)
    }

    fn events(&mut self, before: &World, w: &World, events: &[Event]) -> Result<usize> {
        let mut requested = 0;
        let mut occupied = BTreeSet::new();
        let mut added = w
            .units()
            .filter(|u| u.id().get() > before.last_issued() && u.player() != HUMAN);
        for event in events {
            match *event {
                Event::Funding { slot, amount } => {
                    if w.credits(player(slot)?) != amount {
                        return Err(
                            format!("UCS6 tick {} slot {slot} funding mismatch", w.tick()).into(),
                        );
                    }
                }
                Event::Ai { slot: 2, enabled } => self.ed = enabled,
                Event::Ai { slot: 3, enabled } => self.lc = enabled,
                Event::MapClicks(on) => self.clicks = on,
                Event::ViewMouse(on) => self.mouse = on,
                Event::Ally(a, b) | Event::Enemy(a, b) | Event::Neutral(a, b) => {
                    if w.hostile(player(a)?, player(b)?) != matches!(event, Event::Enemy(..)) {
                        return Err(
                            format!("UCS6 tick {} relation mismatch {event:?}", w.tick()).into(),
                        );
                    }
                    self.ally |= matches!(event, Event::Ally(1, 5));
                }
                Event::Transfer { truck } => {
                    let index = usize::from(truck - 1);
                    if self.transferred[index]
                        || self.trucks[index].and_then(|id| before.unit(id)).is_none()
                    {
                        return Err(format!("UCS6 invalid transfer of truck {truck}").into());
                    }
                    self.transferred[index] = true;
                }
                Event::Reveal { at, radius } => {
                    let p = pos(at);
                    let edge = radius.div_ceil(4) * 4;
                    let checks = [
                        p,
                        Pos {
                            x: p.x.saturating_sub(edge),
                            ..p
                        },
                        Pos {
                            y: p.y.saturating_sub(edge),
                            ..p
                        },
                    ];
                    if checks.into_iter().any(|at| !w.explored(HUMAN, at)) {
                        return Err(
                            format!("UCS6 tick {} missing reveal at {p:?}", w.tick()).into()
                        );
                    }
                }
                Event::Deploy(ref s, Some(to)) => {
                    if requested == 0 {
                        occupied.extend(before.units().flat_map(|u| u.reserved_tiles()));
                    }
                    let unit = added.next().ok_or("missing UCS6 arrival")?;
                    let expected = super::ed4::placement(before, pos(s.at), &occupied)
                        .ok_or("no free UCS6 placement")?;
                    occupied.insert(expected);
                    let (owner, profile, hull, gun, secondary) = match s.player {
                        5 if requested < 5 => {
                            self.convoy = true;
                            self.trucks[requested] = Some(unit.id());
                            (NEUTRAL, 0, "EDUMM11", None, None)
                        }
                        2 if requested < 13 => (ED, 1, "EDUHT3", Some("EDWHC2"), Some("EDWSR3")),
                        2 => (ED, 2, "EDUHT3", Some("EDWHC2"), Some("EDBANNER")),
                        3 => {
                            self.wave = true;
                            (LC, 3, "LCUCR3", Some("LCWHL2"), Some("LCBANNER"))
                        }
                        _ => return Err("invalid UCS6 arrival slot".into()),
                    };
                    if unit.player() != owner
                        || w.ucs6_arrival(unit) != Some(profile)
                        || s.hull != hull
                        || s.parts.each_ref().map(|p| p.as_deref()) != [gun, None, secondary, None]
                        || s.shield != if owner == NEUTRAL { 0 } else { 3 }
                        || s.script.is_some()
                        || unit.weapon_damage().is_some() != gun.is_some()
                        || unit.pos() != expected
                        || unit.layer() != s.at.layer
                        || to.layer != Layer::Surface
                        || unit.command()
                            != Some(Command::Move {
                                unit: unit.id(),
                                to: pos(to),
                            })
                    {
                        return Err(format!("UCS6 tick {} arrival {requested} expected {s:?} at {expected:?} moving to {to:?}, got unit {} at {:?} with {:?}",w.tick(),unit.id().get(),unit.pos(),unit.command()).into());
                    }
                    requested += 1;
                }
                Event::Deploy(_, None) => return Err("missing UCS6 arrival order".into()),
                _ => (),
            }
        }
        if added.next().is_some() {
            return Err(format!("UCS6 tick {} unexpected scripted arrival", w.tick()).into());
        }
        Ok(requested)
    }
}

pub(crate) fn verify(dir: &Path) -> Result<()> {
    scouting(dir)?;
    rescue(dir)
}

fn rescue(dir: &Path) -> Result<()> {
    let result = compare(dir, |game| automatic_orders(game, HUMAN), 160_000)?;
    // The installed script leaves the truck-protection goal active on victory.
    if result != (true, [1, 1, 1, 1, 0, 1]) {
        return Err(format!("UCS6 rescue did not end in victory, got {result:?}").into());
    }
    Ok(())
}

fn compare(
    dir: &Path,
    orders: impl Fn(&Session) -> Vec<Command>,
    limit: u64,
) -> Result<(bool, [u8; 6])> {
    let data = Archive::open(dir)?;
    let (mission, land) = data.mission("!ds_ucsmission6")?;
    let script = data.script("ls_ucs_m06")?;
    let mut oracle = MissionRun::new(&script, &mission)?;
    let mut game = Session::ucs6(land, &mission, &data.parameters()?, &data, 12)?.with_fog()?;
    let mut points = [Pos { x: 0, y: 0 }; 50];
    for (n, p) in points.iter_mut().enumerate() {
        *p = pos(mission.point(n as u32).ok_or("missing UCS6 point")?);
        if game.world().ucs6_point(n) != Some(*p) {
            return Err(format!("UCS6 point {n} differs").into());
        }
    }
    let mut state = Trace::default();
    let mut input = state.observe(game.world(), &points)?;
    let (mut spawned, mut losses, mut end) = (0, 0, None);
    writeln!(
        stdout(),
        "UCS6 deployment   {} UCS vehicles   {} ED buildings   {} LC buildings",
        input.human.vehicles,
        input.ed_buildings,
        input.lc_buildings
    )?;
    game.capture_frames();
    while !game.finished() && game.world().tick() < limit {
        let turn = local_turn(&game, HUMAN, orders(&game))?;
        let mut first = game.world().clone();
        if let Objective::Ucs6(m) = game.objective() {
            for order in &turn.orders {
                let p = Player(order.key.machine.0);
                if m.may_order(p) {
                    let _ = first.issue(p, order.command);
                }
            }
        }
        let mut checkpoint = false;
        for (i, frame) in game.advance(turn)?.iter().enumerate() {
            let t = frame.number;
            let before = i.checked_sub(1).map_or(&first, |j| game.frame(j));
            let w = game.frame(i);
            let Objective::Ucs6(m) = game.frame_objective(i) else {
                return Err("missing UCS6 objective".into());
            };
            let previous = (oracle.goals(), oracle.enabled());
            let events = oracle.step(input)?;
            if !events.is_empty() || w.last_issued() != before.last_issued() {
                let new = state.events(before, w, &events)?;
                if new > 0 {
                    writeln!(stdout(), "Tick {t}   {new} scripted arrivals")?;
                    spawned += new;
                    checkpoint = true;
                }
            }
            let next = state.observe(w, &points)?;
            if w.last_issued() != before.last_issued()
                || w.units().count() != before.units().count()
            {
                for dead in before.units().filter(|u| w.unit(u.id()).is_none()) {
                    oracle.lost(dead.building().is_some(), next.human, next.trucks)?;
                    losses += 1;
                }
            }
            let outcome = oracle.outcome();
            if outcome.is_some() {
                end.get_or_insert(t);
            }
            if m.goals() != oracle.goals()
                || m.enabled() != oracle.enabled()
                || state.ed != m.enemy_ai()
                || state.lc != m.lc_ai()
                || state.mouse != m.controls()
                || state.clicks != state.mouse
                || state.convoy != m.convoy()
                || state.ally != m.transferred()
                || state.wave != m.wave()
                || m.timers() != oracle.timers()
                || m.outcome() != outcome
                || m.result_tick() != end
                || oracle.campaign_message() != outcome.map(|win| (6, if win { 1 } else { 2 }))
                || game.frame_finished(i) != outcome.is_some()
                || game.frame_complete(i) != (outcome == Some(true))
            {
                return Err(format!("UCS6 tick {t} expected goals {:?} enabled {:?} controls {} ED {} LC {} convoy {} transfer {} wave {} outcome {outcome:?} at {end:?}, got {m:?}",oracle.goals(),oracle.enabled(),state.mouse,state.ed,state.lc,state.convoy,state.ally,state.wave).into());
            }
            if previous != (m.goals(), m.enabled()) {
                writeln!(
                    stdout(),
                    "Tick {t}   UCS6 goals {:?}   ED {} LC {} buildings",
                    m.goals(),
                    next.ed_buildings,
                    next.lc_buildings
                )?;
                checkpoint = true;
            }
            input = next;
        }
        if checkpoint || game.finished() {
            let bytes = game.save();
            game = Session::restore(game.world().land().clone(), &bytes)?;
            if game.save() != bytes {
                return Err("UCS6 save changed on restore".into());
            }
            game.capture_frames();
        }
    }
    let t = end.ok_or_else(|| {
        format!(
            "UCS6 still running at {} with goals {:?}, ED {} LC {} buildings",
            game.world().tick(),
            oracle.goals(),
            input.ed_buildings,
            input.lc_buildings
        )
    })?;
    let cash = game.world().credits(HUMAN);
    oracle.finish(cash)?;
    if oracle.payout() != Some(cash) {
        return Err("UCS6 campaign payout differs".into());
    }
    let won = oracle.outcome() == Some(true);
    if won && (spawned != 27 || input.trucks.iter().flatten().count() < 3) {
        return Err("UCS6 incomplete convoy or reinforcement wave".into());
    }
    let status = if won { "victory" } else { "defeat" };
    writeln!(
        stdout(),
        "UCS6 {status} at tick {t}. Matched goals, {spawned} arrivals, {losses} losses, campaign result and {cash} credits."
    )?;
    Ok((won, oracle.goals()))
}

#[test]
#[ignore = "release only, set MOON_WD to local WDFiles"]
fn installed_verify_ucs6() -> Result<()> {
    rescue(Path::new(&std::env::var_os("MOON_WD").unwrap()))
}

#[test]
#[ignore = "release only, set MOON_WD to local WDFiles"]
fn installed_verify_ucs6_scouting() -> Result<()> {
    scouting(Path::new(&std::env::var_os("MOON_WD").unwrap()))
}

fn scouting(dir: &Path) -> Result<()> {
    let result = compare(
        dir,
        |game| {
            let w = game.world();
            let (Objective::Ucs6(m), Some(to)) = (game.objective(), w.ucs6_point(14)) else {
                return vec![];
            };
            if !m.controls() || !w.tick().is_multiple_of(250) {
                return vec![];
            }
            let scouts = w
                .units()
                .filter(|u| u.player() == HUMAN && u.building().is_none() && !u.is_builder())
                .map(|u| u.id())
                .collect::<Vec<_>>();
            moon2510::skirmish::formation(w, HUMAN, &scouts, to)
        },
        24000,
    )?;
    if result != (false, [2, 0, 2, 0, 0, 0]) {
        return Err(format!("UCS6 scouting did not trigger discovery, got {result:?}").into());
    }
    Ok(())
}
