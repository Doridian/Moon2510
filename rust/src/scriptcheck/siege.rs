//! Run the installed UCS4 script alongside both layers of the Rust game.
//! Reconstruct counts, losses and the last four escorts from world frames.
use crate::{
    Archive, Command, Objective, Player, Pos, Result, Session, automatic_orders, local_turn,
};
use moon2510::eco::ucs4::{Inputs, Siege};
use moon2510::mission::{Layer, Location, PlacementKind};
use moon2510::world::{UnitId, World};
use std::io::{Write, stdout};
use std::path::Path;

const UCS: Player = Player(1);
const ED: Player = Player(0);
type Escorts = [Option<UnitId>; 16];

fn pos(at: Location) -> Pos {
    Pos { x: at.x, y: at.y }
}

fn observe(world: &World, gate: Pos, escorts: Escorts) -> Inputs {
    let mut inputs = Inputs {
        random: world.random_state(),
        tunnel_explored: world.explored_on(UCS, Layer::Tunnel, gate),
        escorts: std::array::from_fn(|n| {
            let unit = world.unit(escorts[12 + n]?)?;
            Some(Location {
                x: unit.pos().x,
                y: unit.pos().y,
                layer: unit.layer(),
            })
        }),
        ..Inputs::default()
    };
    for unit in world.units().filter(|u| !u.is_dormant()) {
        match (unit.player(), unit.building().is_some()) {
            (UCS, true) => inputs.human.buildings += 1,
            (UCS, false) => inputs.human.vehicles += 1,
            (ED, true) => inputs.ed_buildings += 1,
            _ => {}
        }
    }
    inputs
}

fn arrivals(world: &World, last: u32, entry: Pos, gate: Pos) -> Result<Escorts> {
    // Production can coincide with the convoy. Only the script sends
    // newly-created units straight into the entrance.
    let mut ids = [None; 16];
    let mut column = world
        .units()
        .filter(|u| u.id().get() > last && matches!(u.command(), Some(Command::Enter { .. })));
    for (index, id) in ids.iter_mut().enumerate() {
        let unit = column.next().ok_or("missing UCS4 escort")?;
        if unit.player() != UCS
            || world.siege_escort(unit.id()) != Some(index)
            || unit.is_aircraft()
            || unit.anti_air_damage().is_some() != (index % 4 >= 2)
            || unit.layer() != Layer::Surface
            || unit.building().is_some()
            || unit.command()
                != Some(Command::Enter {
                    unit: unit.id(),
                    to: gate,
                })
            || unit.pos().x.abs_diff(entry.x) > 9
            || unit.pos().y.abs_diff(entry.y) > 9
        {
            return Err(format!(
                "UCS4 escort #{} has unexpected placement or orders",
                unit.id().get()
            )
            .into());
        }
        *id = Some(unit.id());
    }
    if column.next().is_some() {
        return Err("extra UCS4 escort".into());
    }
    Ok(ids)
}

pub(crate) fn verify(dir: &Path) -> Result<()> {
    let data = Archive::open(dir)?;
    let (mission, land) = data.mission("!ds_ucsmission4")?;
    let script = data.script("ls_ucs_m04")?;
    let mut reference = Siege::new(&script, &mission)?;
    let entry = pos(mission.point(10).ok_or("missing UCS4 entry")?);
    let gate = pos(mission.point(11).ok_or("missing UCS4 entrance")?);
    let params = data.parameters()?;
    let mut game = Session::ucs_siege(land, &mission, &params, &data, 12)?.with_fog()?;
    let mut escorts = [None; 16];
    let w = game.world();
    let mut inputs = observe(w, gate, escorts);
    // The ECO uses GetUnit, including non-anchor building tiles. Validate
    // its opening container requests against the deployment before units
    // can move. Running ED's logistics AI is outside this comparison.
    let logistics: Vec<_> = w
        .units()
        .filter(|u| u.player() == ED && !u.is_dormant())
        .flat_map(|u| u.tiles().map(move |at| (at, u.building().is_some())))
        .collect();
    let funding = [w.credits(UCS), w.credits(ED)];
    let mut roster = Vec::new();
    let mut last = w.last_issued();
    let mut target = None;
    let mut cleared = false;
    let mut losses = 0;
    let mut attacks = 0;
    let mut ed_cleared = false;
    roster.extend(w.units().map(|u| (u.id(), u.building().is_some())));
    let dormant = w.units().filter(|u| u.is_dormant()).count();
    let base = mission
        .starts()
        .iter()
        .find(|s| s.slot == 5)
        .ok_or("missing UCS4 base start")?;
    let mut expected = [0; 4];
    for (kind, placement) in mission.units_by_kind(|key| params.kind(key)) {
        if placement.hp == 0 || placement.at.layer != Layer::Surface {
            continue;
        }
        match (placement.player, kind) {
            (1, PlacementKind::Vehicle) => expected[0] += 1,
            (2, PlacementKind::Vehicle) => expected[1] += 1,
            (2, PlacementKind::Building) => expected[2] += 1,
            (5, PlacementKind::Building) => {
                // The compact simulation removes this entire group. The
                // script's KillArea must cover every member of it.
                let dx = placement.at.x.abs_diff(base.x);
                let dy = placement.at.y.abs_diff(base.y);
                if u32::from(dx.max(dy)) + u32::from(dx.min(dy)) / 2 > 30 {
                    return Err("UCS4 base extends outside scripted area".into());
                }
                expected[3] += 1;
            }
            _ => {}
        }
    }
    let vehicles = w
        .units()
        .filter(|u| u.player() == ED && u.building().is_none())
        .count();
    if expected
        != [
            inputs.human.vehicles as usize,
            vehicles,
            inputs.ed_buildings as usize,
            dormant,
        ]
        || inputs.human.buildings != 0
        || !w.gates().eq([gate])
    {
        return Err("UCS4 opening forces or gate differ from mission".into());
    }
    writeln!(
        stdout(),
        "UCS4 deployment   {} UCS constructor   {vehicles} ED vehicles   {} ED buildings   {dormant} dormant",
        inputs.human.vehicles,
        inputs.ed_buildings
    )?;
    game.capture_frames();
    while !game.finished() && game.world().tick() < 100_000 {
        let mut checkpoint = false;
        let turn = local_turn(&game, UCS, automatic_orders(&game, UCS))?;
        for (i, tick) in game.advance(turn)?.iter().enumerate() {
            let t = tick.number;
            let world = game.frame(i);
            let Objective::Siege(actual) = game.frame_objective(i) else {
                return Err("missing UCS4 objective".into());
            };
            let old = reference.goals();
            let effects = reference.step(inputs)?;
            if effects.funding != (t == 1).then_some(funding[0])
                || effects.enemy_funding != (t == 1).then_some(funding[1])
            {
                return Err(format!("UCS4 funding mismatch at tick {t}").into());
            }
            for route in &effects.routes {
                if !logistics.contains(&(pos(route.carrier), false))
                    || !logistics.contains(&(pos(route.source), true))
                    || !logistics.contains(&(pos(route.destination), true))
                {
                    return Err("UCS4 logistics request targets a missing deployment".into());
                }
            }
            if let Some(at) = effects.attack {
                target = Some(pos(at));
                attacks += 1;
                writeln!(
                    stdout(),
                    "Tick {t}   ED attack {attacks} at {},{}",
                    at.x,
                    at.y
                )?;
            }
            if let Some(slot) = effects.clear {
                match slot {
                    2 if !ed_cleared => ed_cleared = true,
                    5 if !cleared => cleared = true,
                    _ => return Err(format!("unexpected UCS4 area kill at tick {t}").into()),
                }
                writeln!(stdout(), "Tick {t}   Clear slot {slot}")?;
                checkpoint = true;
            }
            if !effects.spawns.is_empty() {
                if escorts[0].is_some()
                    || effects.spawns.len() != 16
                    || effects.spawns.iter().enumerate().any(|(i, s)| {
                        s.player != 1
                            || pos(s.at) != entry
                            || s.hull != "UCSUHL3"
                            || s.parts[0].as_deref() != Some("UCSWBHP3")
                            || s.parts[2].as_deref()
                                != Some(if i % 4 < 2 { "UCSBANNER" } else { "UCSWSMR1" })
                    })
                {
                    return Err(format!("unexpected UCS4 arrival at tick {t}").into());
                }
                escorts = arrivals(world, last, entry, gate)?;
                writeln!(stdout(), "Tick {t}   16 escorts ordered into the tunnel")?;
                checkpoint = true;
            }
            let next = observe(world, gate, escorts);
            let mut base_count = 0;
            let mut active_ed = 0;
            // Observe only real releases. New structures and factory products
            // are independent of the script, even on ticks with casualties.
            if world.units().count() != roster.len() || world.last_issued() != last {
                for &(id, building) in &roster {
                    if world.unit(id).is_none() {
                        reference.lost(building, next.human)?;
                        losses += 1;
                    }
                }
                roster.clear();
                roster.extend(world.units().map(|u| (u.id(), u.building().is_some())));
                last = world.last_issued();
            }
            for unit in world.units().filter(|u| u.player() == ED) {
                if unit.is_dormant() {
                    base_count += 1;
                } else {
                    active_ed += 1;
                }
            }
            let outcome = reference.outcome();
            if actual.goals() != reference.goals()
                || actual.enabled() != reference.enabled()
                || actual.enemy_ai() != reference.enemy_ai()
                || actual.timer() != reference.timer()
                || actual.target() != target
                || actual.gate() != gate
                || actual.entry() != entry
                || actual.escorts() != escorts
                || actual.cleared() != cleared
                || base_count != if cleared { 0 } else { dormant }
                || (ed_cleared && active_ed != 0)
                || actual.outcome() != outcome
                || actual.result_tick() != reference.result_tick().map(u64::from)
                || reference.campaign_message() != outcome.map(|won| (4, if won { 1 } else { 2 }))
                || next.random != effects.random.unwrap_or(inputs.random)
                || game.frame_finished(i) != outcome.is_some()
                || game.frame_complete(i) != (outcome == Some(true))
            {
                return Err(format!("UCS4 tick {t} expected goals {:?}, enabled {:?}, AI {}, timer {}, target {target:?}, result {outcome:?}, cleared {cleared}, base count {base_count}, inputs {inputs:?}. Observed {actual:?}",reference.goals(),reference.enabled(),reference.enemy_ai(),reference.timer()).into());
            }
            if old != reference.goals() {
                checkpoint = true;
                writeln!(stdout(), "Tick {t}   UCS4 goals {:?}", reference.goals())?;
            }
            inputs = next;
        }
        if checkpoint || game.finished() {
            let saved = game.save();
            game = Session::restore(game.world().land().clone(), &saved)?;
            if game.save() != saved {
                return Err(
                    format!("UCS4 checkpoint changed at tick {}", game.world().tick()).into(),
                );
            }
            game.capture_frames();
        }
    }
    let at = reference
        .result_tick()
        .ok_or("UCS4 demonstration did not finish by tick 100000")?;
    let cash = game.world().credits(UCS);
    if reference.finish(cash)? != [3, i32::try_from(cash)?, 0, 0] {
        return Err("UCS4 campaign payout mismatch".into());
    }
    let result = if reference.outcome() == Some(true) {
        "victory"
    } else {
        "defeat"
    };
    writeln!(
        stdout(),
        "UCS4 {result} at tick {at}. Goals, {attacks} attacks, {losses} losses and campaign result matched. Script forwarded {cash} credits"
    )?;
    Ok(())
}

#[test]
#[ignore = "release only, set MOON_WD to local WDFiles"]
fn installed_verify_siege() {
    verify(Path::new(&std::env::var_os("MOON_WD").unwrap())).unwrap();
}
