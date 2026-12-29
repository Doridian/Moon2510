//! Compare the UCS3 surface simulation to the installed mission script.
//! The script sees original slots 1, 5 and 6. Only the first two fight.
use crate::{
    Archive, Command, Mission, Objective, Player, Pos, Result, Session, automatic_orders,
    local_turn,
};
use moon2510::eco::{
    ucs2::{Order, Request},
    ucs3::{Conquest, Inputs},
};
use moon2510::mission::{Layer, Location};
use moon2510::parameters::Parameters;
use moon2510::world::{Unit, UnitId, World};
use std::io::{Write, stdout};
use std::path::Path;

const HUMAN: Player = Player(1);
const ENEMY: Player = Player(0);
type Towers = [(Location, UnitId); 3];

// Query each script point independently of the IDs saved in the objective.
// A transfer can hit an occupied tile away from a building's anchor.
fn towers(data: &Archive, mission: &Mission, params: &Parameters, w: &World) -> Result<Towers> {
    let find = |n| -> Result<(Location, UnitId)> {
        let at = mission.point(n).ok_or("missing UCS3 outpost point")?;
        for u in w.units().filter(|u| u.is_dormant()) {
            let p = mission
                .placements()
                .iter()
                .find(|p| {
                    p.player == 6
                        && p.at.layer == Layer::Surface
                        && p.at.x == u.pos().x
                        && p.at.y == u.pos().y
                })
                .ok_or("unmapped UCS3 outpost")?;
            let mesh = data.mesh(
                params
                    .mesh_name(&p.entry)
                    .ok_or("missing UCS3 outpost model")?,
            )?;
            if mesh.occupies(
                p.facing,
                i32::from(at.x) - i32::from(p.at.x),
                i32::from(at.y) - i32::from(p.at.y),
            ) {
                return Ok((at, u.id()));
            }
        }
        Err(format!("no UCS3 tower at point {n}").into())
    };
    let towers = [find(10)?, find(11)?, find(12)?];
    let [a, b, c] = towers.map(|(_, id)| id);
    if a == b || b == c || a == c || w.units().filter(|u| u.is_dormant()).count() != 3 {
        return Err("expected three distinct UCS3 outposts".into());
    }
    Ok(towers)
}

fn observe(w: &World, base: Pos, contact: Pos, towers: &Towers) -> Inputs {
    let mut inputs = Inputs {
        base_explored: w.explored(HUMAN, base),
        contact_explored: w.explored(ENEMY, contact),
        occupied: towers.map(|(_, id)| w.unit(id).is_some()),
        ..Inputs::default()
    };
    for u in w.units().filter(|u| !u.is_dormant()) {
        let side = if u.player() == HUMAN {
            &mut inputs.human
        } else {
            &mut inputs.enemy
        };
        if u.building().is_some() {
            side.buildings += 1;
        } else {
            side.vehicles += 1;
        }
    }
    inputs
}

fn arrivals(t: u64, requests: &[Request], world: &World, previous: UnitId) -> Result<()> {
    // A factory delivery is not a script request, even in the same frame.
    let mut units = world
        .units()
        .filter(|u| u.id() > previous && (u.player() == ENEMY || u.is_builder()));
    for request in requests {
        let unit = units
            .next()
            .ok_or_else(|| format!("missing UCS3 arrival at tick {t}"))?;
        let at = request.spawn.at;
        let order = match request.order {
            None if request.spawn.player == 1 && unit.player() == HUMAN && unit.is_builder() => {
                None
            }
            Some(Order::Move(p))
                if request.spawn.player == 5 && unit.player() == ENEMY && !unit.is_builder() =>
            {
                let weapon = request.spawn.parts[0].as_deref();
                if request.spawn.hull != "UCSUA13"
                    || !unit.is_aircraft()
                    || !matches!(weapon, Some("UCSWACH2" | "UCSWAP2" | "UCSWASR2"))
                    || unit.anti_air_damage().is_some() != (weapon != Some("UCSWAP2"))
                {
                    return Err(format!("UCS3 aircraft mismatch at tick {t}").into());
                }
                Some(Command::Move {
                    unit: unit.id(),
                    to: Pos { x: p.x, y: p.y },
                })
            }
            _ => return Err(format!("UCS3 arrival type mismatch at tick {t}").into()),
        };
        // Eight tiles of placement search and at most one move before capture.
        if unit.building().is_some()
            || unit.command() != order
            || unit.pos().x.abs_diff(at.x) > 9
            || unit.pos().y.abs_diff(at.y) > 9
        {
            return Err(
                format!("UCS3 arrival mismatch for #{} at tick {t}", unit.id().get()).into(),
            );
        }
    }
    if units.next().is_some() {
        return Err(format!("extra UCS3 arrival at tick {t}").into());
    }
    if !requests.is_empty() {
        writeln!(
            stdout(),
            "Tick {t}   Scripted arrivals matched ({})",
            requests.len()
        )?;
    }
    Ok(())
}

pub(crate) fn verify(dir: &Path) -> Result<()> {
    let data = Archive::open(dir)?;
    let (mission, land) = data.mission("!ds_ucsmission3")?;
    let script = data.script("ls_ucs_m03")?;
    let params = data.parameters()?;
    let mut reference = Conquest::new(&script, &mission)?;
    let mut game = Session::ucs_conquest(land, &mission, &params, &data, 12)?.with_fog()?;
    let Objective::Conquest(initial) = game.objective() else {
        return Err("missing UCS3 objective".into());
    };
    let w = game.world();
    let towers = towers(&data, &mission, &params, w)?;
    for (point, pos) in [(0, initial.base()), (2, initial.contact())] {
        if !mission
            .point(point)
            .is_some_and(|p| p.layer == Layer::Surface && p.x == pos.x && p.y == pos.y)
        {
            return Err(format!("UCS3 exploration point {point} mismatch").into());
        }
    }
    let mut inputs = observe(w, initial.base(), initial.contact(), &towers);
    writeln!(
        stdout(),
        "UCS3 deployment   Vehicles / buildings   Player {} / {}   Enemy {} / {}   Dormant {}",
        inputs.human.vehicles,
        inputs.human.buildings,
        inputs.enemy.vehicles,
        inputs.enemy.buildings,
        towers.len()
    )?;
    let funding = [w.credits(HUMAN), w.credits(ENEMY)];
    let mut roster: Vec<_> = w
        .units()
        .map(|u| (u.id(), u.building().is_some()))
        .collect();
    let mut last_id = w
        .units()
        .map(Unit::id)
        .max()
        .ok_or("empty UCS3 deployment")?;
    let mut ai = false;
    let mut transferred = [false; 3];
    let mut end = None;
    let mut losses = 0;
    game.capture_frames();
    while !game.finished() && game.world().tick() < 40_000 {
        let turn = local_turn(&game, HUMAN, automatic_orders(&game, HUMAN))?;
        for (i, tick) in game.advance(turn)?.iter().enumerate() {
            let t = tick.number;
            let world = game.frame(i);
            let Objective::Conquest(actual) = game.frame_objective(i) else {
                return Err("lost UCS3 objective".into());
            };
            let before = reference.goals();
            let effects = reference.step(inputs)?;
            if t == 1 {
                if effects.funding.get(&1) != Some(&funding[0])
                    || effects.funding.get(&5) != Some(&funding[1])
                {
                    return Err("UCS3 initial funding mismatch".into());
                }
            } else if !effects.funding.is_empty() {
                return Err(format!("unexpected UCS3 funding at tick {t}").into());
            }
            if let Some(on) = effects.enemy_ai {
                ai = on;
            }
            arrivals(t, &effects.requests, world, last_id)?;
            for (n, (at, id)) in towers.into_iter().enumerate() {
                transferred[n] |= effects.transfers.contains(&at);
                if world
                    .unit(id)
                    .is_some_and(|u| u.is_dormant() == transferred[n])
                {
                    return Err(format!(
                        "UCS3 outpost #{} transfer mismatch at tick {t}",
                        id.get()
                    )
                    .into());
                }
            }
            if !effects.transfers.is_empty() {
                writeln!(
                    stdout(),
                    "Tick {t}   {} outposts transferred",
                    effects.transfers.len()
                )?;
            }
            inputs = observe(world, initial.base(), initial.contact(), &towers);
            for &(id, building) in &roster {
                if world.unit(id).is_none() {
                    reference.lost(building, inputs.human)?;
                    losses += 1;
                }
            }
            roster.clear();
            roster.extend(world.units().map(|u| (u.id(), u.building().is_some())));
            if let Some(&(id, _)) = roster.last() {
                last_id = last_id.max(id);
            }
            let outcome = reference.outcome();
            if outcome.is_some() {
                end.get_or_insert(t);
            }
            let message = actual.outcome().map(|won| (3, if won { 1 } else { 2 }));
            if actual.goals() != reference.goals()
                || actual.enabled() != reference.enabled()
                || actual.enemy_ai() != ai
                || actual.outcome() != outcome
                || actual.result_tick() != end
                || reference.campaign_message() != message
                || game.frame_finished(i) != outcome.is_some()
                || game.frame_complete(i) != (outcome == Some(true))
            {
                return Err(format!("UCS3 tick {t} expected goals {:?}, enabled {:?}, AI {ai}, outcome {outcome:?}, message {:?}. Observed {actual:?}",
                    reference.goals(),reference.enabled(), reference.campaign_message()).into());
            }
            if before != reference.goals() {
                writeln!(stdout(), "Tick {t}   UCS3 goals {:?}", reference.goals())?;
            }
        }
    }
    let t = end.ok_or("UCS3 demonstration did not finish by tick 40000")?;
    let cash = reference.finish(game.world().credits(HUMAN))?;
    let result = if reference.outcome() == Some(true) {
        "victory"
    } else {
        "defeat"
    };
    writeln!(
        stdout(),
        "UCS3 {result} at tick {t}. Goals, {losses} losses and campaign result matched. Script forwarded {cash} credits"
    )?;
    Ok(())
}

#[test]
#[ignore = "release only, set MOON_WD to local WDFiles"]
fn installed_verify_conquest() {
    verify(Path::new(&std::env::var_os("MOON_WD").unwrap())).unwrap();
}
