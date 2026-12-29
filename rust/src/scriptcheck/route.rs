//! Exercise the two UCS1 routes with real player orders. The ECO host samples
//! the previous frame, before this tick's movement and exploration updates.
use super::{Archive, Deployment, Player, Result, local_turn};
use crate::{Command, Objective, Session};
use moon2510::eco::ucs::{Design, Request, Route};
use moon2510::mission::{Layer, Location};
use moon2510::world::{UnitId, World};
use std::io::{Write, stdout};
use std::path::Path;

const UCS: Player = Player(1);

pub(crate) fn ucs(dir: &Path) -> Result<()> {
    compare(dir, false, 0)
}

pub(crate) fn ucs_tunnels(dir: &Path) -> Result<()> {
    compare(dir, true, 0)
}

fn position(world: &World, id: UnitId) -> Option<Location> {
    world.unit(id).map(|u| Location {
        x: u.pos().x,
        y: u.pos().y,
        layer: u.layer(),
    })
}

fn orders(game: &Session) -> Result<Vec<Command>> {
    let Objective::Ucs(m) = game.objective() else {
        return Err("missing UCS objective".into());
    };
    Ok(crate::scout_orders(game, UCS, m, true))
}

fn arrivals(world: &World, last: &mut UnitId, requests: &[Request]) -> Result<()> {
    let previous = *last;
    let mut units = world.units().filter(|u| u.id() > previous);
    for request in requests.iter().filter(|r| r.design == Design::Cruiser) {
        let u = units.next().ok_or("missing UCS reinforcement")?;
        if u.player() != Player(0)
            || u.layer() != Layer::Surface
            || u.is_aircraft()
            || u.anti_air_damage().is_some()
            || !world.ucs_reinforcement(u)
            || u.pos().x.abs_diff(request.at.x) > 8
            || u.pos().y.abs_diff(request.at.y) > 8
            || u.command()
                != Some(Command::Move {
                    unit: u.id(),
                    to: request.to,
                })
        {
            return Err(format!(
                "wrong UCS reinforcement #{} at tick {}",
                u.id().get(),
                world.tick()
            )
            .into());
        }
        *last = u.id();
    }
    if units.next().is_some() {
        return Err(format!("unexpected UCS reinforcement at tick {}", world.tick()).into());
    }
    Ok(())
}

fn compare(dir: &Path, tunnels: bool, depart: u64) -> Result<()> {
    let data = Archive::open(dir)?;
    let (mission, land) = data.mission("!ds_ucsmission1")?;
    let script = data.script("ls_ucs_m01")?;
    let mut route = Route::new(&script, &mission)?;
    let params = data.parameters()?;
    let mut game = if tunnels {
        Session::ucs_with_tunnels(land, &mission, &params, 12)?
    } else {
        Deployment::ucs(land, &mission, &params, 12)?
    }
    .with_fog()?;
    let Objective::Ucs(m) = game.objective() else {
        return Err("missing UCS objective".into());
    };
    let unit = m.tracked();
    let mut current = position(game.world(), unit);
    let mut random = game.world().random_state();
    let explored = |w: &World| {
        m.tunnel()
            .is_some_and(|at| w.explored_on(UCS, Layer::Tunnel, at))
    };
    let mut seen = explored(game.world());
    let mut crossings = 0;
    let mut last_id = game
        .world()
        .units()
        .map(|u| u.id())
        .max()
        .ok_or("empty UCS deployment")?;
    game.capture_frames();
    while !game.finished() && game.world().tick() < depart + 20_000 {
        let commands = if game.world().tick() < depart {
            Vec::new()
        } else {
            orders(&game)?
        };
        let mut checkpoint = commands.iter().any(|c| matches!(c, Command::Enter { .. }));
        let turn = local_turn(&game, UCS, commands)?;
        for (i, tick) in game.advance(turn)?.iter().enumerate() {
            let prior = route.discovered();
            let period = route.group_period();
            route.step_with_random(current, seen, Some(random))?;
            let Objective::Ucs(actual) = game.frame_objective(i) else {
                return Err("missing UCS frame objective".into());
            };
            if game.frame_destination(i).map(|(_, p)| p) != route.destination()
                || game.frame_finished(i) != route.outcome().is_some()
                || game.frame_complete(i) != (route.outcome() == Some(true))
                || actual.enabled() != route.enabled()
                || actual.goals() != route.goals()
                || actual.group_period(tick.number) != route.group_period()
                || actual.discovered() != route.discovered()
                || actual.result_tick() != route.outcome().map(|_| u64::from(route.ticks()))
            {
                return Err(format!("UCS route mismatch at tick {}", tick.number).into());
            }
            let world = game.frame(i);
            if tick.number == u64::from(route.ticks()) {
                arrivals(world, &mut last_id, route.wave())?;
                if tick.number == 54_000 {
                    let count = route
                        .wave()
                        .iter()
                        .filter(|r| r.design == Design::Cruiser)
                        .count();
                    if route.wave().len() != 40 || count != 20 {
                        return Err("unexpected UCS reinforcement wave".into());
                    }
                    writeln!(
                        stdout(),
                        "Tick {}   {count} LC reinforcements from 40 requests",
                        tick.number
                    )?;
                    checkpoint = true;
                }
                let attack = if period != 0 && tick.number.is_multiple_of(u64::from(period)) {
                    // In this UCS1 scenario neither side has an AI attack group.
                    // The order consumes RNG but the LC units remain stationary.
                    let base = if actual.goals()[0] { 12 } else { 10 };
                    let draw = world.random_state();
                    let index = base + ((draw >> 16) & 1);
                    let target = mission
                        .point(index)
                        .filter(|p| p.layer == Layer::Surface)
                        .ok_or("missing UCS attack point")?;
                    Some((
                        draw,
                        moon2510::world::Pos {
                            x: target.x,
                            y: target.y,
                        },
                    ))
                } else {
                    None
                };
                if route.attack() != attack {
                    return Err(format!("UCS attack timer mismatch at tick {}", tick.number).into());
                }
            }
            random = world.random_state();
            let next = position(world, unit);
            if current.zip(next).is_some_and(|(a, b)| a.layer != b.layer) {
                crossings += 1;
                checkpoint = true;
                writeln!(stdout(), "Tick {}   Gate transfer {crossings}", tick.number)?;
            }
            if !prior && route.discovered() {
                checkpoint = true;
                writeln!(
                    stdout(),
                    "Tick {}   Script detected tunnel exploration",
                    tick.number
                )?;
            }
            current = next;
            seen = explored(world);
        }
        if checkpoint || game.finished() {
            let saved = game.save();
            game = Session::restore(game.world().land().clone(), &saved)?;
            if game.save() != saved {
                return Err(
                    format!("UCS checkpoint changed at tick {}", game.world().tick()).into(),
                );
            }
            game.capture_frames();
        }
    }
    if route.outcome() != Some(true)
        || route.goals() != [true; 3]
        || route.message() != Some((1, 1))
        || route.discovered() != tunnels
        || crossings != if tunnels { 2 } else { 0 }
    {
        return Err("UCS demonstration did not finish on the requested route".into());
    }
    writeln!(
        stdout(),
        "All three UCS goals complete. Route and outcome matched on all {} ticks",
        game.world().tick()
    )?;
    Ok(())
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_verify_ucs_surface() {
    ucs(Path::new(&std::env::var_os("MOON_WD").unwrap())).unwrap();
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_verify_ucs_tunnels() {
    ucs_tunnels(Path::new(&std::env::var_os("MOON_WD").unwrap())).unwrap();
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_verify_ucs_delayed_tunnels() {
    // Stay at the start through the first group timer. The second fires
    // after goal 0 changes the pair of eligible attack targets.
    compare(Path::new(&std::env::var_os("MOON_WD").unwrap()), true, 7000).unwrap();
}

#[test]
#[ignore = "release only, set MOON_WD to local WDFiles"]
fn installed_verify_ucs_reinforcements() {
    // Cross the original wave, then the first tick of the new timer.
    compare(
        Path::new(&std::env::var_os("MOON_WD").unwrap()),
        true,
        64_000,
    )
    .unwrap();
}
