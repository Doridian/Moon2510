//! A turn at a time. Only the commands leave this terminal.
use moon2510::mission::Layer;
use moon2510::turns::ORDERS_PER_MACHINE;
use moon2510::world::{
    Building, Command, FireObstruction, FlightPhase, GridKind, MAX_WAYPOINTS, Orbital, Player, Pos,
    Unit, UnitId, World,
};
use std::collections::BTreeMap;
use std::io::{self, BufRead, Write};

pub(crate) const ION_GUN: &str = "ION GUN  ELECTRONICS ONLY";

pub(super) fn results(mut out: impl Write, world: &World) -> io::Result<()> {
    let Some(rows) = world.skirmish_results() else {
        return Ok(());
    };
    let draw = !rows.iter().any(|row| row.won);
    writeln!(out, "Skirmish results")?;
    writeln!(
        out,
        "Slot Team Result Vehicles Buildings Queued     Ore  Net gifts Net spent  Credits"
    )?;
    for row in rows {
        let slot = format!("P{}", row.player.0);
        let team = row
            .team
            .map_or_else(|| "-".to_owned(), |id| format!("T{id}"));
        let result = if draw {
            "Draw"
        } else if row.won {
            "Win"
        } else {
            "Loss"
        };
        writeln!(
            out,
            "{slot:<4} {team:<4} {result:<6} {:>8} {:>9} {:>6} {:>7} {:+10} {:>9} {:>8}",
            row.vehicles, row.buildings, row.queued, row.income, row.gifts, row.spent, row.credits
        )?;
    }
    Ok(())
}

pub(crate) fn teammate(world: &World, viewer: Player, other: Player) -> bool {
    viewer != other && world.team(viewer).is_some() && !world.hostile(viewer, other)
}

// Seeing one tile makes a structure targetable by ID, but its other cells
// can still be hidden. LC3 also marks previously scouted emplacements.
pub(crate) fn structure_visible(
    world: &World,
    player: Player,
    owner: Player,
    layer: Layer,
    at: Pos,
) -> bool {
    owner == player
        || world.visible_on(player, layer, at)
        || world.lc3() && player == Player(1) && world.explored_on(player, layer, at)
}

fn team_roster(world: &World, viewer: Player, out: &mut impl Write) -> io::Result<()> {
    if world.team(viewer).is_none() {
        return Ok(());
    }
    // List configured slots, including eliminated players. No hidden unit
    // counts or locations enter the roster.
    for (i, p) in world.players().enumerate() {
        if i > 0 {
            if i.is_multiple_of(4) {
                writeln!(out)?;
            } else {
                write!(out, "   ")?;
            }
        }
        let role = if p == viewer {
            "YOU"
        } else if teammate(world, viewer, p) {
            "ALLY"
        } else {
            "ENEMY"
        };
        if let Some(team) = world.team(p) {
            write!(out, "P{} T{team} {role}", p.0)?;
        }
    }
    writeln!(
        out,
        "\nT = team    & = ally    Shared sight, separate orders and credits"
    )
}

/// Shared with the graphical selection panel. Touching down changes which
/// weapons can hit the aircraft, even if its tile stays the same.
pub(crate) fn flight_status(unit: &Unit) -> Option<String> {
    let phase = match unit.flight_phase()? {
        FlightPhase::Grounded => "LANDED",
        FlightPhase::SpinUp => "SPIN UP",
        FlightPhase::Rising => "RISING",
        FlightPhase::Flying => "FLYING",
        FlightPhase::Landing => "LANDING",
    };
    Some(format!("{phase} ALT {}/8", unit.altitude()))
}

pub(crate) fn weapon_label(unit: &Unit) -> Option<String> {
    if let Some(kind) = unit.grid_kind() {
        let damage = unit.weapon_damage()?;
        if kind == GridKind::EdHeavy {
            let flank = unit.anti_air_damage()?;
            return Some(format!("{damage} GND 2x{flank} DUAL R{}", unit.range()));
        }
        return Some(format!("{}x{damage} DMG R{}", kind.guns(), unit.range()));
    }
    if let Some(damage) = unit.anti_air_damage() {
        let range = unit.anti_air_range()?;
        let role = if unit.shared_anti_air() {
            "DUAL"
        } else if unit.can_attack_ground() {
            "SEPARATE AA"
        } else {
            "AA ONLY"
        };
        return Some(format!("{role}  AIR {damage} DMG R{range}"));
    }
    unit.is_aircraft().then(|| {
        if unit.can_attack_ground() {
            "GROUND ONLY"
        } else {
            "UNARMED"
        }
        .into()
    })
}

// Only external magazines need a courier. The primary weapon may
// regenerate while the secondary launcher needs delivery.
fn supply_guns(
    missing: [u16; 2],
    capacity: [Option<u16>; 2],
    empty: [bool; 2],
    shared: bool,
    depot_wait: Option<u8>,
) -> Option<String> {
    let mut status = String::new();
    let main = if shared { "SHARED" } else { "MAIN" };
    for (i, name) in [main, "AA"].into_iter().enumerate() {
        let Some(size) = capacity[i] else {
            continue;
        };
        if !status.is_empty() {
            status.push_str("   ");
        }
        status.push_str(&format!("{name} {}/{size}", size - missing[i]));
        if empty[i] {
            status.push_str(" DRY");
        } else if missing[i] > 0 {
            status.push_str(&format!(" MISSING {}", missing[i]));
        }
        if shared {
            break;
        }
    }
    if status.is_empty() {
        return None;
    }
    if missing == [0, 0] {
        status.push_str("   SUPPLY FULL");
    } else if let Some(ticks) = depot_wait {
        status.insert_str(0, &format!("DEPOT CHECK {ticks}T   "));
    }
    Some(status)
}

fn mine_line(ticks: u16, stored: u8, powered: bool) -> String {
    // Blackouts stop the cycle, but carriers can collect a finished load.
    if ticks == World::ED_MINE_TICKS {
        return format!("{stored} ORE READY");
    }
    let pause = if powered { "" } else { "  NO POWER" };
    let extraction = World::ED_EXTRACTION_TICKS;
    if ticks < extraction {
        format!("DIG {ticks}/{extraction}{pause}")
    } else {
        let elapsed = ticks - extraction;
        let duration = World::ED_MINE_TICKS - extraction;
        format!("LIFT {elapsed}/{duration}{pause}")
    }
}

pub(crate) fn mine_status(world: &World, mine: &Unit, viewer: Player) -> Option<String> {
    if !world.timed_ed_economy()
        || viewer != Player(1)
        || mine.player() != viewer
        || mine.building() != Some(Building::Mine)
    {
        return None;
    }
    let (ticks, stored) = world.ed_mining_at(mine.id())?;
    if ticks == 0 && stored == 0 && world.mine_deposit(mine.pos()).is_none() {
        return Some("DEPLETED".into());
    }
    Some(mine_line(ticks, stored, world.powered(mine.id())))
}

fn transfer_line(kind: Building, id: u32, elapsed: u8) -> Option<String> {
    let (site, action, handoff) = match kind {
        Building::Mine => ("MINE", "PICKUP", World::ED_PICKUP_TICK),
        Building::Refinery => ("REFINERY", "DELIVERY", World::ED_DELIVERY_TICK),
        _ => return None,
    };
    let duration = World::ED_TRANSFER_TICKS;
    if elapsed >= duration {
        return None;
    }
    let phase = if elapsed < handoff {
        let left = handoff - elapsed;
        format!("{action} IN {left}T  ARM {elapsed}/{duration}  REDIRECT CANCELS")
    } else {
        // The dock releases after movement, so the carrier acts one tick later.
        let next = duration - elapsed + 1;
        format!("RETRACT {elapsed}/{duration}  NEXT ACTION IN {next}T")
    };
    Some(format!("{site} #{id}  {phase}"))
}

pub(crate) fn transfer_status(world: &World, carrier: &Unit, viewer: Player) -> Option<String> {
    if !carrier.is_carrier()
        || viewer != Player(1)
        || carrier.player() != viewer
        || !world.timed_ed_economy()
    {
        return None;
    }
    let (dock, elapsed) = world.ed_transfer_at(carrier.id())?;
    let site = world.unit(dock).filter(|u| u.player() == viewer)?;
    transfer_line(site.building()?, dock.get(), elapsed)
}

fn refinery_line(unloading: Option<u8>, sale: Option<(u32, u8)>, powered: bool) -> String {
    let mut line = "REFINERY".to_owned();
    if let Some(elapsed) = unloading {
        line.push_str(&format!("  UNLOAD {elapsed}/{}", World::ED_UNLOAD_TICKS));
    }
    if let Some((loads, paid)) = sale {
        // The load on the dock is not part of the sale queue yet.
        let noun = if loads == 1 { "LOAD" } else { "LOADS" };
        line.push_str(&format!("  {loads} {noun}  SELL {paid}/50"));
        if powered {
            line.push_str(if paid == 50 {
                "  CLOSING 1T"
            } else {
                "  +5 CR/T"
            });
        }
    }
    if unloading.is_none() && sale.is_none() {
        line.push_str(if powered { "  IDLE" } else { "  NO POWER" });
    } else if !powered {
        line.push_str("  PAUSED - NO POWER");
    }
    line
}

pub(crate) fn refinery_status(world: &World, site: &Unit, viewer: Player) -> Option<String> {
    if !world.timed_ed_economy()
        || viewer != Player(1)
        || site.player() != viewer
        || site.building() != Some(Building::Refinery)
    {
        return None;
    }
    let id = site.id();
    Some(refinery_line(
        world.ed_unloading_at(id),
        world.ed_refining_at(id),
        world.powered(id),
    ))
}

fn courier_line(load: u16, service: Option<(UnitId, bool, u8, u8)>) -> String {
    let mut line = format!("COURIER LOAD {load}/{}", World::COURIER_ROOM);
    if let Some((target, center, elapsed, required)) = service {
        let action = if center { "LOAD" } else { "DELIVER" };
        line.push_str(&format!(
            "  {action} #{} {elapsed}/{required}T",
            target.get()
        ));
    }
    line
}

pub(crate) fn supply_status(world: &World, u: &Unit, viewer: Player) -> Option<String> {
    if u.player() != viewer {
        return None;
    }
    let id = u.id();
    if let Some(load) = world.courier_load(id) {
        let service = world
            .courier_service(id)
            .and_then(|(target, elapsed, required)| {
                let site = world.unit(target).filter(|u| u.player() == viewer)?;
                Some((target, site.is_supply_center(), elapsed, required))
            });
        return Some(courier_line(load, service));
    }
    if viewer != Player(1) || !(world.ed7() || world.ed10()) {
        return None;
    }
    if u.is_outpost() && world.supply_depots().contains(&id) {
        let state = if world.powered(id) {
            "POWERED"
        } else {
            "OFFLINE"
        };
        return Some(format!("AMMO DEPOT {state}"));
    }
    if let Some(load) = world.supply_payload(id) {
        return Some(format!("COURIER LOAD {load}/500 WEIGHT"));
    }
    supply_guns(
        world.supply_stock(id)?,
        [false, true].map(|air| world.supply_capacity(id, air)),
        [false, true].map(|air| world.supply_empty(id, air)),
        u.shared_anti_air(),
        world.depot_wait(id),
    )
}

fn electronics_line(
    owner: Player,
    viewer: Player,
    (damage, limit): (u16, u16),
    permanent: bool,
) -> Option<String> {
    if owner != viewer || damage == 0 {
        return None;
    }
    let mut line = format!("ELECTRONIC DAMAGE {damage}   DISABLED ABOVE {limit}");
    if damage == 1024 {
        line.push_str("   SATURATED");
    }
    if permanent {
        line.push_str("   FROZEN   NO RECOVERY");
    } else {
        if damage > limit {
            line.push_str(&format!("   FROZEN {}T", damage - limit));
        } else {
            line.push_str("   ONLINE");
        }
        line.push_str("   -1/TICK");
    }
    Some(line)
}

pub(crate) fn electronics_status(unit: &Unit, viewer: Player) -> Option<String> {
    electronics_line(
        unit.player(),
        viewer,
        unit.electronics()?,
        unit.electronics_permanent(),
    )
}

fn thermal_line(
    world: &World,
    owner: Player,
    viewer: Player,
    temperature: Option<(u16, u16)>,
) -> Option<String> {
    let (heat, limit) = temperature?;
    (viewer == owner && heat > 0).then(|| {
        let floor = world.ambient_temperature(limit);
        format!("HEAT {heat}/{limit}  FLOOR {floor}")
    })
}

pub(crate) fn thermal_status(world: &World, unit: &Unit, viewer: Player) -> Option<String> {
    thermal_line(world, unit.player(), viewer, unit.temperature())
}

// This is the hull's capability. A pulse can be skipped, e.g. during movement.
pub(crate) fn repair_status(unit: &Unit, viewer: Player) -> Option<String> {
    let rate = unit.self_repair();
    (unit.player() == viewer && rate != 0).then(|| format!("REPAIR +{rate}/16T"))
}

pub(crate) fn linked_gun_status(unit: &Unit, viewer: Player) -> Option<String> {
    let count = unit.linked_guns();
    (unit.player() == viewer && count > 1).then(|| format!("{count} LINKED GUNS"))
}

pub(crate) fn rank_status(unit: &Unit, viewer: Player) -> Option<String> {
    (unit.player() == viewer && unit.building().is_none() && unit.rank() > 0 && unit.kills() > 0)
        .then(|| format!("R{} KILLS {}", unit.rank(), unit.kills()))
}

// A save need not have a matching local parameter archive. PAR IDs alone
// cannot reliably name a hull or weapon across releases.
pub(crate) fn placed_vehicle(world: &World, owner: Player) -> Option<&'static str> {
    match world.placed_faction(owner)? {
        1 => Some("UCS VEHICLE"),
        2 => Some("ED VEHICLE"),
        3 => Some("LC VEHICLE"),
        _ => None,
    }
}

fn placed_factory_status(world: &World, viewer: Player, id: UnitId) -> Option<String> {
    if world.is_airfield(id) {
        return None;
    }
    let product = placed_vehicle(world, viewer)?;
    let profile = world.factory_profile(viewer, id)?;
    let shared = world.placed_aa(viewer)?;
    let targets = if shared {
        "GROUND + AIR"
    } else {
        "GROUND ONLY"
    };
    Some(format!(
        "{product} ({} credits, {} ticks)  {targets}  HP {}  ARMOR {}  RANGE {}  VOLLEY {}  SHOTS {}  DELAY {}T  {}  {} {}",
        world.vehicle_cost(id),
        world.vehicle_ticks(id),
        profile.hp,
        profile.armor,
        profile.range_text(),
        profile.damage,
        profile.rounds,
        profile.delay,
        profile.effect,
        vehicle_magazine(shared),
        world.placed_capacity(viewer)?,
    ))
}

/// Owner-only warning for external magazines on towers and vehicles.
/// An empty vehicle can still move and keep its attack order.
pub(crate) fn empty_defense(unit: &Unit, viewer: Player) -> bool {
    unit.player() == viewer
        && unit
            .placed_ammo()
            .zip(unit.placed_ammo_cost())
            .is_some_and(|((left, _), cost)| left < cost)
        && unit.flank_ammo().is_none_or(|(rounds, _)| rounds == 0)
}

fn vehicle_magazine(shared: bool) -> &'static str {
    if shared { "SHARED AMMO" } else { "GROUND AMMO" }
}

fn gun_timers(mut line: String, reload: u8, hold: u8) -> String {
    if reload > 0 {
        line.push_str(&format!(" R{reload}T"));
    }
    if hold > 0 {
        line.push_str(&format!(" AIM{hold}T"));
    }
    line
}

fn vehicle_ammo_status(
    shared: bool,
    (rounds, capacity): (u16, u16),
    cost: u16,
    guns: u8,
    reload: u8,
    hold: u8,
) -> String {
    let kind = vehicle_magazine(shared);
    let per_gun = if guns > 1 { "/GUN" } else { "" };
    let mut line = format!("{kind}{per_gun} {rounds}/{capacity}");
    if cost > 1 {
        line.push_str(&format!(" {cost}/SHOT"));
    }
    if rounds < cost {
        line.push_str(" EMPTY");
    }
    gun_timers(line, reload, hold)
}

// Counts are per barrel. The ED heavy tower's twin chain guns can fire
// without the center cannon, including when the target is airborne.
fn placed_gun_status(
    grid: Option<GridKind>,
    (rounds, capacity): (u16, u16),
    flank: Option<(u16, u16)>,
    reload: u8,
    hold: u8,
) -> String {
    let line = if let Some((left, size)) = flank {
        let power = GridKind::EdHeavy.demand();
        let dry = if rounds == 0 && left > 0 { " DRY" } else { "" };
        let status = if left > 0 {
            ""
        } else if rounds > 0 {
            " NO AA"
        } else {
            " EMPTY"
        };
        format!("AUTO {power} PWR AMMO/GUN {rounds}/{capacity} GND{dry} {left}/{size} DUAL{status}")
    } else {
        let mut line = if grid.is_some_and(GridKind::ed) {
            "AUTO GROUND".to_owned()
        } else {
            "AUTO GROUND + AIR".to_owned()
        };
        if let Some(kind) = grid {
            line.push_str(&format!("   {} PWR", kind.demand()));
        }
        line.push_str(&format!("  AMMO/GUN {rounds}/{capacity}"));
        if rounds == 0 {
            line.push_str(" EMPTY");
        }
        line
    };
    gun_timers(line, reload, hold)
}

/// A secondary launcher may have its own magazine and reload clock.
/// A zero mechanical cooldown alone cannot guarantee a shot next tick.
pub(crate) fn aa_status(unit: &Unit, viewer: Player) -> Option<String> {
    if unit.player() != viewer {
        return None;
    }
    if let Some(ammo) = unit.placed_ammo() {
        if unit.building().is_none() {
            return Some(vehicle_ammo_status(
                unit.shared_anti_air(),
                ammo,
                unit.placed_ammo_cost()?,
                unit.linked_guns(),
                unit.reload_ticks(),
                unit.fire_check_ticks(),
            ));
        }
        return Some(placed_gun_status(
            unit.grid_kind(),
            ammo,
            unit.flank_ammo(),
            unit.reload_ticks(),
            unit.fire_check_ticks(),
        ));
    }
    let reload = unit.anti_air_reload()?;
    // The first line already shows the shared magazine. Only a separate
    // launcher needs a second ammunition display.
    let ammo = unit.anti_air_ammo().filter(|_| !unit.shared_anti_air());
    let automatic = unit.lc_kind().is_some();
    let hold = unit.fire_check_ticks();
    let mut line = if automatic {
        "AUTO AA"
    } else if unit.building() == Some(Building::Tower) && reload > 0 {
        "GROUND/AA"
    } else if ammo.is_some() || reload > 0 {
        "AA"
    } else {
        ""
    }
    .to_owned();
    if let Some((rounds, max)) = ammo {
        line.push_str(&format!(" AMMO {rounds}/{max}"));
        if let ticks @ 1.. = unit.anti_air_ammo_timer() {
            line.push_str(&format!(" +1 IN {ticks}T"));
        }
    }
    if reload > 0 {
        line.push_str(&format!(" RELOAD {reload}T"));
    }
    if !unit.shared_anti_air() && unit.reload_ticks() > 0 {
        line.push_str(&format!("   GROUND RELOAD {}T", unit.reload_ticks()));
    }
    // The aim check applies to the current target, even when the
    // mechanical timer has finished or a different gun is in use.
    if hold > 0 {
        line.push_str(&format!("   AIM HOLD {hold}T"));
    }
    (!line.is_empty()).then(|| line.trim_start().to_owned())
}

// A generic skirmish weapon can roll damage rather than have a fixed value.
// Conversely, a dedicated anti-air mount has no ground attack.
pub(crate) fn unarmed(unit: &Unit) -> bool {
    !unit.can_attack_ground() && unit.anti_air_damage().is_none()
}

// The guard can close the only exit from the rendezvous. Only report
// its position after the radar changes hands and LC can see the guard.
pub(crate) fn blocking_guard(world: &World) -> Option<UnitId> {
    let radar = world.unit(world.lc6_target()?)?;
    if radar.player() != Player(1) || radar.pos() != world.lc6_point(0)? {
        return None;
    }
    let guard = world.unit(world.lc6_guard()?)?;
    (world.visible_unit(Player(1), guard) && guard.pos() == world.lc6_point(2)?)
        .then_some(guard.id())
}

// A stationary artifact remains known once explored. On open maps
// it is already visible when the mission creates it on the first tick.
pub(crate) fn lc7_artifact(w: &World, player: Player) -> Option<Pos> {
    w.lc7_point(10).filter(|&p| {
        w.tick() > 0 && player == Player(1) && (w.visible(player, p) || w.explored(player, p))
    })
}

pub fn prompt(game: &crate::Session, player: Player) -> io::Result<Option<Vec<Command>>> {
    let mut out = io::stdout().lock();
    if let crate::Objective::Ucs10(goal) = game.objective() {
        if !goal.may_order(player) {
            writeln!(out, "Scripted sequence. Pass to advance.")?;
        } else if player == Player(1)
            && let Some(id) = game.world().ucs9_commander()
            && let Some(u) = game.world().unit(id)
        {
            writeln!(
                out,
                "Protect commander #{} at {},{} and the ED and LC bases. {} ticks left to defeat Golan.",
                id.get(),
                u.pos().x,
                u.pos().y,
                goal.remaining()
            )?;
        }
    }
    if let crate::Objective::TutorialUcs(goal) = game.objective()
        && player == Player(1)
    {
        writeln!(out, "{}", goal.description())?;
        if goal.active() == Some(5) {
            writeln!(
                out,
                "Use harvest ID X Y on ore. Harvesters return to the refinery."
            )?;
        }
    }
    if let crate::Objective::Ucs9(goal) = game.objective() {
        if !goal.may_order(player) {
            writeln!(out, "Scripted sequence. Pass to advance.")?;
        } else if player == Player(1)
            && let Some(id) = game.world().ucs9_commander()
            && let Some(u) = game.world().unit(id)
        {
            writeln!(
                out,
                "Protect commander #{} at {},{} and preserve the ED base. Destroy all Golan forces.",
                id.get(),
                u.pos().x,
                u.pos().y
            )?;
        }
    }
    if let crate::Objective::Ucs8(goal) = game.objective() {
        if !goal.may_order(player) {
            writeln!(out, "Scripted sequence. Pass to advance.")?;
        } else if player == Player(1) {
            for (name, id) in ["Commander", "Fang"]
                .into_iter()
                .zip(game.world().ucs8_heroes())
            {
                if let Some(unit) = id
                    .and_then(|id| game.world().unit(id))
                    .filter(|u| u.player() == player)
                {
                    writeln!(
                        out,
                        "{name} #{} at {},{}   hull {}",
                        unit.id().get(),
                        unit.pos().x,
                        unit.pos().y,
                        unit.hp()
                    )?;
                }
            }
            writeln!(
                out,
                "Reduce Golan to fewer than ten structures and vehicles combined."
            )?;
        }
    }
    if let crate::Objective::Ucs7(goal) = game.objective() {
        let world = game.world();
        if !goal.may_order(player) {
            writeln!(out, "Scripted sequence. Pass to advance.")?;
        } else if player == Player(1) {
            if let Some(at) = world.ucs7_home() {
                writeln!(
                    out,
                    "Keep a building outside the quake radius of 20 from {},{}.",
                    at.x, at.y
                )?;
            }
            if let Some(id) = world.ucs7_airfield() {
                writeln!(out, "Use build {} at the airfield for a bomber.", id.get())?;
            }
            if let Some(id) = world.ucs7_harbor() {
                writeln!(
                    out,
                    "Use build {} at the harbor for a missile ship ({} credits, {} ticks).",
                    id.get(),
                    world.vehicle_cost(id),
                    world.vehicle_ticks(id)
                )?;
            }
            if goal.enabled()[2] {
                writeln!(out, "Destroy the armed ED ships.")?;
            } else {
                writeln!(
                    out,
                    "Clear all ED and LC buildings. Prepare ships or bombers for the fleet."
                )?;
            }
        } else {
            writeln!(out, "Destroy all UCS buildings.")?;
        }
    }
    if let crate::Objective::Ed7(goal) = game.objective() {
        if !goal.may_order(player) {
            writeln!(out, "Scripted sequence. Pass to advance.")?;
        } else if player != Player(1) {
            writeln!(
                out,
                "Destroy the defenders' buildings. Both attacking sides are allies."
            )?;
        } else {
            if goal.countdown() > 0 {
                writeln!(
                    out,
                    "Defend the dam for {} more ticks. Keep at least one building standing.",
                    goal.countdown()
                )?;
            } else {
                writeln!(
                    out,
                    "Keep a building standing and reduce the attacking force to fewer than ten vehicles."
                )?;
            }
            let visible = game
                .world()
                .visible_units(player)
                .filter(|u| u.player() != player)
                .count();
            writeln!(
                out,
                "{visible} enemies in sight. Build heavy tanks for ground and air defense."
            )?;
        }
    }
    if let crate::Objective::Ed10(goal) = game.objective() {
        if !goal.may_order(player) {
            writeln!(out, "Orders paused during briefing")?
        } else if player == Player(1) {
            writeln!(
                out,
                "Build a factory and destroy all LC vehicles and structures."
            )?
        }
    }
    if let crate::Objective::Salvage(_) = game.objective() {
        let w = game.world();
        let hint = match w.salvage_stage() {
            0 => "Recycle vehicles 3-5 with attack ID 2, targeting the friendly recycler.",
            1 => "Sell both buildings with sell 1, sell 2.",
            2 => {
                "Use attack 10 TARGET to disable the vehicles and buildings near 53,70. Follow with attack 9 TARGET to capture."
            }
            _ => "Send the Taiga north. Use attack 8 TARGET on both buildings near 28,38.",
        };
        writeln!(out, "{hint}")?;
        for u in w.visible_units(player).filter(|u| w.disabled(u)) {
            writeln!(out, "Target {} disabled", u.id().get())?;
        }
    }
    if let crate::Objective::Ed9(goal) = game.objective() {
        let w = game.world();
        if !goal.may_order(player) {
            writeln!(out, "Orders paused during briefing")?;
        } else if player == Player(1) {
            if goal.enabled()[2] {
                if let Some(p) = w.ed9_point(2) {
                    writeln!(
                        out,
                        "Park an idle builder or carrier beside the headquarters at {},{}. Use stop ID to end a hauling order.",
                        p.x, p.y
                    )?;
                }
            } else if let Some(p) = w.ed9_point(25) {
                write!(out, "Escort both radars to {},{}. Radar IDs", p.x, p.y)?;
                for id in w.ed9_radars().into_iter().flatten() {
                    write!(out, " {}", id.get())?;
                }
                writeln!(out)?;
            }
        }
    }
    if let crate::Objective::Ed8(goal) = game.objective() {
        let world = game.world();
        if !goal.may_order(player) {
            writeln!(out, "Orders paused during briefing")?;
        } else if player == Player(1) && goal.enabled()[2] {
            for i in 10..14 {
                if let Some(p) = world.ed8_point(i) {
                    writeln!(
                        out,
                        "RCC {} at {},{}   {}",
                        i - 9,
                        p.x,
                        p.y,
                        if world.unit_at(p).is_some_and(|u| u.player() == Player(1)) {
                            "captured"
                        } else {
                            "park an idle carrier or builder alongside"
                        }
                    )?;
                }
            }
        }
    }
    if let crate::Objective::Ed6(goal) = game.objective() {
        let world = game.world();
        if !goal.may_order(player) {
            writeln!(out, "Scripted sequence. Pass to advance.")?;
        } else if player != Player(1) {
            writeln!(out, "Defend the dam. Stop the ED trucks.")?;
        } else {
            write!(out, "Keep two mission trucks alive. IDs")?;
            for id in world.ed6_trucks().into_iter().flatten() {
                write!(out, " {}", id.get())?;
            }
            writeln!(out)?;
            if goal.goals()[0] == 1 {
                for (i, parked) in world.ed6_parked().into_iter().enumerate() {
                    if let Some(at) = world.ed6_point(7 + i) {
                        let status = if parked {
                            "truck in position"
                        } else {
                            "park one truck here"
                        };
                        writeln!(out, "Dam site {},{}   {status}", at.x, at.y)?;
                    }
                }
            } else {
                writeln!(
                    out,
                    "Use build FACTORY_ID to produce tanks. Destroy all P0 buildings. P2 buildings are optional."
                )?;
            }
        }
    }
    if let crate::Objective::Lc3(goal) = game.objective() {
        lc3_briefing(game.world(), player, goal, &mut out)?;
    }
    if let crate::Objective::Lc10(goal) = game.objective() {
        if !goal.may_order(player) {
            writeln!(out, "Scripted sequence. Pass to advance.")?;
        } else if player == Player(0) {
            writeln!(out, "Destroy the LC bases before ED arrives.")?;
        } else {
            writeln!(
                out,
                "Build defenders with build FACTORY_ID. ED reinforcements move automatically."
            )?;
        }
    }
    if let crate::Objective::Lc9(goal) = game.objective() {
        let w = game.world();
        if !goal.may_order(player) {
            writeln!(out, "Scripted sequence. Pass to advance.")?;
        } else if player == Player(0) {
            writeln!(
                out,
                "Protect Golan. Intercept the technician or destroy all three ion tanks."
            )?;
        } else if let (Some(lo), Some(hi)) = (w.lc9_point(4), w.lc9_point(5)) {
            writeln!(
                out,
                "Move the technician into ({},{}) through ({},{}). Attack Golan with ion tanks only. Keep one alive.",
                lo.x, lo.y, hi.x, hi.y
            )?;
        }
    }
    if let crate::Objective::Lc8(goal) = game.objective() {
        if !goal.may_order(player) {
            writeln!(out, "Scripted sequence. Pass to advance.")?;
        } else if player == Player(0) {
            writeln!(
                out,
                "Destroy the LC base. Underground quake tanks fire automatically."
            )?;
        } else {
            writeln!(
                out,
                "Build defenders with build FACTORY_ID and enter the tunnels to intercept quake tanks."
            )?;
        }
    }
    if let crate::Objective::TutorialLc(g) = game.objective() {
        if player == Player(0) {
            writeln!(
                out,
                "{}",
                if g.enemy_ai() {
                    "Defend the UCS ships."
                } else {
                    "UCS orders locked until LC builds a factory."
                }
            )?;
        } else if game.world().tick() < 603 {
            writeln!(
                out,
                "Explore while waiting for the solar controller at tick 603."
            )?;
        } else {
            writeln!(
                out,
                "{}    Completed {} of 8",
                g.hint(),
                g.goals().iter().sum::<u8>()
            )?;
        }
    }
    if let crate::Objective::Lc7(goal) = game.objective() {
        let w = game.world();
        if !goal.may_order(player) {
            writeln!(out, "Scripted sequence. Pass to advance.")?;
        } else if player == Player(0) {
            writeln!(out, "Defend your base and defeat LC.")?;
        } else if goal.goals()[1] == 0 {
            writeln!(
                out,
                "Protect the labs. Search the northeast for the artifact and defeat ED."
            )?;
            if let Some(at) = lc7_artifact(w, player) {
                writeln!(out, "Collect it with move ID {} {}.", at.x, at.y)?;
            }
        } else {
            writeln!(out, "Artifact secured. Destroy the remaining ED buildings.")?;
        }
    }
    if let crate::Objective::Lc6(goal) = game.objective() {
        let world = game.world();
        if !goal.may_order(player) {
            writeln!(out, "Scripted sequence. Pass to advance.")?;
        } else if player == Player(0) {
            writeln!(out, "Stop the rescue or destroy the LC headquarters.")?;
        } else if !world.lc6_released() {
            writeln!(
                out,
                "Send an escort southeast. Approach the radar vehicle from the east and defend the HQ."
            )?;
        } else if let (Some(id), Some(at)) = (world.lc6_target(), world.lc6_point(30)) {
            if let Some(guard) = blocking_guard(world) {
                writeln!(out, "Clear the exit with attack UNIT {}.", guard.get())?;
            }
            writeln!(
                out,
                "Protect the HQ. Escort the radar vehicle home with move {} {} {}.",
                id.get(),
                at.x,
                at.y
            )?;
        }
    }
    if let crate::Objective::Lc5(goal) = game.objective() {
        let world = game.world();
        if !goal.may_order(player) {
            writeln!(out, "Scripted sequence. Pass to advance.")?;
        } else if player == Player(0) {
            writeln!(out, "Defend the UCS base. Attack the colony (P2).")?;
        } else if !world.lc5_contacted() {
            if let Some(p) = world.lc5_point(2) {
                writeln!(out, "Scout north to {},{} to reach the colony.", p.x, p.y)?;
            }
        } else {
            writeln!(
                out,
                "Keep at least 10 colony buildings (P2) alive. Destroy all hostile UCS buildings (P0)."
            )?;
        }
    }
    if let crate::Objective::Lc4(goal) = game.objective() {
        let world = game.world();
        if !goal.may_order(player) {
            writeln!(out, "Scripted sequence. Pass to advance.")?;
        } else if player == Player(0) {
            writeln!(out, "Protect the UCS headquarters.")?;
        } else if world.lc4_captured() {
            writeln!(
                out,
                "Headquarters captured. Move clear of the final strike."
            )?;
        } else if let Some(ticks) = world.lc4_requisition() {
            if ticks == 0 {
                writeln!(out, "Clear the landing zone for the replacement hacker.")?;
            } else {
                writeln!(out, "Replacement hacker arrives in {ticks} ticks.")?;
            }
        } else if world.lc4_can_replace()
            && let Some(lz) = world.lc4_lz()
        {
            writeln!(
                out,
                "Order a replacement hacker with 'build {}' for {} credits in {} ticks.",
                lz.get(),
                world.vehicle_cost(lz),
                world.vehicle_ticks(lz)
            )?;
        } else if let Some(id) = world.lc4_hacker() {
            if let Some(hq) = world
                .visible_units(player)
                .find(|u| Some(u.id()) == world.lc4_hq())
            {
                writeln!(
                    out,
                    "Capture the HQ with 'attack {} {}'. Keep it intact.",
                    id.get(),
                    hq.id().get()
                )?;
            } else {
                writeln!(
                    out,
                    "Find the UCS headquarters and escort hacker #{}.",
                    id.get()
                )?;
            }
        }
    }
    if let crate::Objective::Ed3(goal) = game.objective()
        && player == Player(1)
    {
        let (pos, label) = escort_goal(game.world(), goal);
        writeln!(out, "{label}")?;
        if let Some(at) = pos {
            writeln!(out, "Objective {},{}", at.x, at.y)?;
        }
        writeln!(
            out,
            "Idle repair crews work next to friendly structures. Escort four trucks within 15 tiles of the exit."
        )?;
    }
    if let crate::Objective::Ucs(g) = game.objective()
        && let Some(site) = g.tunnel()
        && player == Player(1)
    {
        let first = g.first();
        let exit = g.exit();
        writeln!(
            out,
            "Command #{}   First gate {},{}   Exit {},{} on surface",
            g.tracked().get(),
            first.x,
            first.y,
            exit.x,
            exit.y
        )?;
        if g.discovered()
            && game
                .world()
                .unit(g.tracked())
                .is_some_and(|u| u.layer() == Layer::Surface)
        {
            writeln!(out, "Site found. Move to the surface exit.")?;
        } else if g.discovered() {
            writeln!(
                out,
                "Site found. Return through the first gate, then move to the exit."
            )?;
        } else {
            writeln!(
                out,
                "Optional detour through the first gate to {},{} below. Return by the same gate.",
                site.x, site.y
            )?;
        }
        return read_at(
            game.world(),
            player,
            io::stdin().lock(),
            out,
            Some(g.tracked()),
        );
    }
    read_turn(game.world(), player, io::stdin().lock(), out)
}

/// Player 1 only. Shared by the client and terminal, with no host-only
/// enemy counts or locations. The exit is a mission landmark.
pub(crate) fn escort_goal(w: &World, g: moon2510::objective::Ed3) -> (Option<Pos>, String) {
    let player = Player(1);
    let goals = g.goals();
    if goals.contains(&2) || g.outcome() == Some(false) {
        return (None, "ED 3  MISSION FAILED".into());
    }
    if goals[3] == 1 {
        return (None, "ED 3  CONVOY SAFE".into());
    }
    if goals[0] == 0 {
        let mut hostiles = w
            .visible_units(player)
            .filter(|u| {
                u.player() != player && u.weapon_damage().is_some() && u.building().is_none()
            })
            .peekable();
        let target = hostiles.peek().map(|u| u.pos());
        return (
            target,
            format!("ED 3  REPEL ATTACK   {} ARMED IN SIGHT", hostiles.count()),
        );
    }
    if goals[2] == 1 {
        let dest = g.exit();
        let (trucks, near) = g.convoy_counts(w);
        return (
            Some(dest),
            format!(
                "ED 3  ESCORT {trucks} TRUCKS   {near}/4 AT EXIT {},{}",
                dest.x, dest.y
            ),
        );
    }
    let allies = || w.units().filter(|u| w.ed3_allied(u));
    let center = g.sites()[1];
    if goals[1] == 0 {
        let target = allies().find(|u| w.disabled(u)).map_or(center, |u| u.pos());
        let left = g
            .repair_deadline()
            .unwrap_or_default()
            .saturating_sub(w.tick());
        let online = allies().filter(|u| !w.disabled(u)).count();
        return (
            Some(target),
            format!("ED 3  REPAIR ALLIES   {online}/3 ONLINE   {left}T LEFT"),
        );
    }
    let left = g.defense_end().unwrap_or_default().saturating_sub(w.tick());
    let wave = match g.timer() {
        0 => "WAVE IMMINENT".to_string(),
        t => format!("WAVE IN {}T", t.saturating_sub(w.tick())),
    };
    (
        g.target().or(Some(center)),
        format!(
            "ED 3  DEFEND {}/3   {left}T LEFT   {wave}",
            allies().count()
        ),
    )
}

/// ShowArea reveals buildings, but never the vehicles crossing their ruins.
pub(crate) fn artillery(
    world: &World,
    viewer: Player,
    goal: moon2510::objective::Lc3,
) -> Vec<(Pos, UnitId)> {
    goal.anchors()
        .into_iter()
        .filter_map(|at| {
            let unit = world.visible_unit_at(viewer, at)?;
            unit.building().is_some().then_some((at, unit.id()))
        })
        .collect()
}

fn lc3_briefing(
    world: &World,
    player: Player,
    goal: moon2510::objective::Lc3,
    out: &mut impl Write,
) -> io::Result<()> {
    if player == Player(0) {
        writeln!(out, "Defend the ED base. Eliminate the LC vehicles.")?;
    } else if goal.goals()[0] == 1 {
        let known = world
            .visible_units(player)
            .filter(|u| u.player() != player && u.building().is_some())
            .count();
        return writeln!(
            out,
            "Goal 2 of 2. Destroy all ED buildings. {known} marked."
        );
    } else {
        writeln!(
            out,
            "Goal 1 of 2. Destroy the artillery and keep vehicles off the gun positions."
        )?;
    }
    for (at, id) in artillery(world, player, goal) {
        writeln!(out, "Artillery #{} at {},{}", id.get(), at.x, at.y)?;
    }
    Ok(())
}

pub(crate) fn lc_site_name(kind: i32) -> &'static str {
    match kind {
        0 => "DEFENSE TOWER",
        2 => "SOLAR CONTROLLER",
        4 => "BATTERY",
        8 => "LC SUPPLY CENTER",
        12 => "RESEARCH CENTER",
        23 => "SOLAR PANEL",
        27 => "LASER WALL",
        31 => "AUTOMATIC MINE",
        33 => "FACTORY",
        _ => "INSTALLATION",
    }
}

pub(crate) fn grid_site_name(kind: GridKind) -> &'static str {
    match kind {
        GridKind::EdPlant => "ED POWER PLANT",
        GridKind::EdTower => "ED TOWER",
        GridKind::EdHeavy => "ED HEAVY TOWER",
        GridKind::EdSupply => "ED SUPPLY CENTER",
        GridKind::UcsPlant => "UCS POWER PLANT",
        GridKind::UcsReactor => "UCS REACTOR",
        GridKind::UcsRelay => "UCS RELAY",
        GridKind::UcsSupply => "UCS SUPPLY CENTER",
        GridKind::UcsTower => "UCS TOWER",
        GridKind::UcsTriple => "UCS TRIPLE TOWER",
        GridKind::UcsQuad => "UCS QUAD TOWER",
    }
}

pub(crate) fn fixed_defense(unit: &Unit) -> bool {
    unit.lc_kind() == Some(0) || unit.grid_kind().is_some_and(|k| k.guns() != 0)
}

fn owns_supply_center(world: &World, player: Player) -> bool {
    world
        .units()
        .any(|u| u.player() == player && u.is_supply_center() && world.can_switch_power(u.id()))
}

pub(crate) struct PlacedGrid {
    player: Player,
    supplies_factories: bool,
    powered: std::collections::BTreeSet<UnitId>,
    pub(crate) active: u64,
    pub(crate) guns: u64,
}

impl PlacedGrid {
    pub(crate) fn power_for(&self, unit: &Unit) -> Option<bool> {
        (self.player == unit.player() && unit.grid_kind().is_some())
            .then(|| self.powered.contains(&unit.id()))
    }

    pub(crate) fn factory_power(&self, unit: &Unit) -> Option<bool> {
        (self.supplies_factories && self.player == unit.player() && unit.is_factory())
            .then(|| self.powered.contains(&unit.id()))
    }
}

/// Resolve the grid once for the whole roster. Count barrels belonging
/// to this player only, even when allies share vision.
pub(crate) fn placed_grid(world: &World, player: Player) -> Option<PlacedGrid> {
    let mut grid = None;
    let supplies_factories = matches!(world.placed_faction(player), Some(1 | 2));
    for u in world.units().filter(|u| u.player() == player) {
        let guns = match u.grid_kind() {
            Some(kind) => u64::from(kind.guns()),
            None if supplies_factories && u.is_factory() => 0,
            None => continue,
        };
        let stats = grid.get_or_insert_with(|| PlacedGrid {
            player,
            supplies_factories,
            powered: world.grid_power(),
            active: 0,
            guns: 0,
        });
        stats.guns += guns;
        if stats.powered.contains(&u.id()) {
            stats.active += guns;
        }
    }
    grid
}

/// Placed solar installations have independent grids, even for allies.
/// A controller, defense or surviving factory still has a grid without storage.
pub(crate) fn placed_solar(world: &World, player: Player) -> Option<(u64, u64)> {
    if world.lc() {
        return None;
    }
    let mut total = (world.placed_faction(player) == Some(3)).then_some((0, 0));
    for u in world
        .units()
        .filter(|u| u.player() == player && u.lc_kind().is_some())
    {
        let (energy, capacity) = total.get_or_insert((0, 0));
        if let Some((stored, room)) = u.battery() {
            *energy += u64::from(stored);
            *capacity += u64::from(room);
        }
    }
    total
}

/// Both interfaces report the local shipment from the presented world only.
/// Other players may see a landing pad, but cannot inspect its manifest.
pub(crate) fn pad_status(world: &World, viewer: Player, done: bool) -> Option<String> {
    if viewer != Player(1) {
        return None;
    }
    let cash = world.pad_cargo();
    let total = world.pad_carriers();
    let waiting = world.pad_carriers_in_transit();
    if cash == 0 && total == 0 {
        return None;
    }
    let mut load = String::new();
    if cash != 0 {
        load = format!("{cash} CR");
        if waiting > 0 && world.pad_in_transit() == 0 {
            load.push_str(" PAID");
        }
    }
    if total != 0 {
        if !load.is_empty() {
            load.push_str("   ");
        }
        if waiting != 0 && waiting < total {
            load.push_str(&format!("{waiting} OF {total} CARRIERS ABOARD"));
        } else {
            let kind = if total == 1 { "CARRIER" } else { "CARRIERS" };
            load.push_str(&format!("{total} {kind}"));
        }
    }
    let status = if world.pad_in_transit() == 0 && waiting == 0 {
        "DELIVERED"
    } else if done {
        "RETURNING HOME"
    } else {
        match world.pad_eta() {
            None => "WAITING FOR PAD",
            Some(0) => "KEEP EXIT CLEAR",
            Some(ticks) => return Some(format!("{load}   FLIGHT   {ticks} TICKS LEFT")),
        }
    };
    Some(format!("{load}   {status}"))
}

/// Both clients preview only placements next to the selected builder.
pub(crate) fn build_sites(world: &World, unit: UnitId, building: Building) -> Vec<Pos> {
    let (Some(builder), Some(shape)) = (world.unit(unit), world.construction_footprint(building))
    else {
        return Vec::new();
    };
    // Any occupied cell may touch the builder. Invert each offset to
    // find all possible anchors and visit each candidate once by row.
    let center = builder.pos();
    let mut anchors = std::collections::BTreeSet::new();
    for (sx, sy) in shape.offsets() {
        for dy in -1..=1 {
            for dx in -1..=1 {
                if let (Some(x), Some(y)) = (
                    center.x.checked_add_signed(dx - sx),
                    center.y.checked_add_signed(dy - sy),
                ) {
                    anchors.insert((y, x));
                }
            }
        }
    }
    anchors
        .into_iter()
        .map(|(y, x)| Pos { x, y })
        .filter(|&at| {
            world
                .check_site_sight(builder.player(), building, at)
                .is_ok()
                && world.can_place(unit, building, at)
        })
        .collect()
}

fn guard_setting(enabled: bool) -> &'static str {
    if enabled { "ON" } else { "OFF" }
}

fn read_turn(
    world: &World,
    player: Player,
    input: impl BufRead,
    out: impl Write,
) -> io::Result<Option<Vec<Command>>> {
    read_at(world, player, input, out, None)
}

fn read_at(
    world: &World,
    player: Player,
    mut input: impl BufRead,
    mut out: impl Write,
    tracked: Option<UnitId>,
) -> io::Result<Option<Vec<Command>>> {
    let command = tracked.and_then(|id| world.unit(id));
    let mut layer = command.map_or(Layer::Surface, |u| u.layer());
    draw_on(world, player, layer, command.map(|u| u.pos()), &mut out)?;
    let courier = world
        .units()
        .filter(|u| u.player() == player)
        .find_map(|u| world.courier_terms(u.id()).map(|terms| (u.id(), terms)));
    let regular_producer = world.units().any(|u| {
        u.player() == player && world.skirmish_producer(u.id()) && !world.is_airfield(u.id())
    });
    if (world.ed7() || world.ed10()) && player == Player(1) {
        if let Some((_, (cost, ticks))) = courier {
            writeln!(
                out,
                "courier BASE_ID orders an ammo helicopter at an idle powered base ({cost} credits, {ticks} ticks)."
            )?;
        }
        let has_courier = world
            .units()
            .any(|u| world.supply_payload(u.id()).is_some());
        if has_courier {
            writeln!(
                out,
                "move COURIER_ID X Y within 2 tiles of a tank to supply missing rounds. DRY means the gun cannot fire."
            )?;
        } else {
            writeln!(out, "No ammo couriers left.")?;
        }
        let depots = world.supply_depots();
        if depots.is_empty() {
            writeln!(out, "No ammo depots left. Couriers cannot reload.")?;
        } else {
            writeln!(
                out,
                "Park a tank beside a powered depot for a direct reload. DEPOT CHECK counts ticks until the next attempt."
            )?;
            if has_courier {
                writeln!(out, "Reload couriers within 2 tiles of a powered depot.")?;
            }
            for depot in depots.into_iter().filter_map(|id| world.unit(id)) {
                let state = if world.powered(depot.id()) {
                    "powered"
                } else {
                    "offline"
                };
                writeln!(
                    out,
                    "Depot #{} at {},{} is {state}.",
                    depot.id().get(),
                    depot.pos().x,
                    depot.pos().y
                )?;
            }
        }
    }
    if let Some(status) = pad_status(world, player, false) {
        writeln!(out, "Home shipment   {status}")?;
    }
    if world.lc() && !world.lc_outposts() && player == Player(1) {
        if world.has_orbit() {
            if let Some(at) = world.lc7_point(11) {
                writeln!(
                    out,
                    "Landing zone {} {}. Land by tick 6000. Start with a controller, solar panels and a factory.",
                    at.x, at.y
                )?;
            }
            for building in Orbital::ALL
                .into_iter()
                .filter(|&k| world.orbital_unlocked(k))
            {
                if let (Some(cost), Some(time)) =
                    (world.orbital_cost(building), world.orbital_ticks(building))
                {
                    writeln!(
                        out,
                        "orbit {} X Y    {cost} credits, {time} ticks",
                        orbital_name(building)
                    )?;
                }
            }
            for (kind, at, ticks) in world.orbiting() {
                writeln!(
                    out,
                    "{} at {} {} lands in {ticks} ticks",
                    orbital_name(kind),
                    at.x,
                    at.y
                )?;
            }
        } else if !world.lc2() {
            writeln!(out, "Protect all three research centers.")?;
        }
        let (stored, capacity) = world.lc_energy();
        writeln!(
            out,
            "Spare power {}    Solar {}%    Storage {stored}/{capacity}",
            world.spare_power(player).unwrap_or_default(),
            world.solar_percent()
        )?;
        if world.tick() == 0 && !world.has_orbit() {
            writeln!(out, "Press Enter for starting credits.")?;
        } else if let Some(factory) = world
            .units()
            .find(|u| u.is_factory() && u.player() == player)
        {
            writeln!(
                out,
                "build FACTORY_ID queues a defender for {} credits in {} ticks.",
                world.vehicle_cost(factory.id()),
                world.vehicle_ticks(factory.id())
            )?;
        }
    } else if world.tutorial_ed3() {
        if player != Player(1) {
            writeln!(out, "Transport training. Pass to observe.")?;
        } else if let Some((id, p, amount)) = world.delivery() {
            writeln!(
                out,
                "Delivered builder {} at {},{} with {amount} credits. Pass for the inspection.",
                id.get(),
                p.x,
                p.y
            )?;
        } else if world.landing_zone().is_some() {
            writeln!(
                out,
                "dispatch BUILDER_ID sends the adjacent builder and 5000 credits after inspection."
            )?;
        } else {
            writeln!(
                out,
                "base BUILDER_ID X Y builds the landing zone. Cost {} credits.",
                world.construction_cost(Building::Base).unwrap_or_default()
            )?;
        }
    } else if let Some((stored, capacity)) = placed_solar(world, player) {
        let spare = world.spare_power(player).unwrap_or_default();
        writeln!(
            out,
            "Solar {}%    Spare power {spare}    Storage {stored}/{capacity}",
            world.solar_percent()
        )?;
        if world
            .units()
            .any(|u| u.player() == player && u.lc_guns() > 0)
        {
            writeln!(
                out,
                "Powered defense towers engage ground and air targets automatically."
            )?;
        }
    } else if let Some(spare) = world.spare_power(player) {
        writeln!(
            out,
            "Power available {spare}    Place next to the builder with plant ID X Y"
        )?;
        for (name, kind) in SITES {
            if let Some(cost) = world.construction_cost(kind) {
                write!(out, "{name} {cost}   ")?;
            }
        }
        writeln!(out)?;
        if world.builder_skirmish()
            && let Some((cost, ticks)) = world.factory_terms_for(player)
        {
            if let Some(alternate) = world.factory_choice(player) {
                let design = if alternate { "alternate" } else { "default" };
                writeln!(
                    out,
                    "Your factory design is {design} ({cost} credits, {ticks} powered ticks)."
                )?;
            } else if world.players().count() > 4 {
                writeln!(
                    out,
                    "All players share one factory design ({cost} credits, {ticks} powered ticks)."
                )?;
            }
        }
        if world.builder_skirmish()
            && world
                .units()
                .any(|u| u.player() == player && world.construction_refund(u.id()).is_some())
        {
            writeln!(
                out,
                "abort UNIT cancels construction for a full refund. Use the builder's ID."
            )?;
        }
        if world
            .units()
            .any(|u| u.player() == player && world.can_switch_power(u.id()))
        {
            writeln!(
                out,
                "power UNIT off or power UNIT on switches a completed building. Use the building's ID."
            )?;
            writeln!(
                out,
                "Turning off a plant can leave nearby buildings without power."
            )?;
        }
        if world
            .units()
            .any(|u| u.player() == player && world.sale_price(u.id()).is_some())
        {
            writeln!(
                out,
                "sell UNIT removes a completed building after 100 ticks (5 seconds) for half its cost."
            )?;
            writeln!(
                out,
                "Empty its queue and turn repeat off first. Use unsell UNIT to cancel before the sale finishes."
            )?;
        }
        if let Some(ticks) = world.construction_ticks(Building::Harbor) {
            writeln!(
                out,
                "harbor BUILDER_ID X Y builds a harbor in {ticks} ticks. Place it on powered land along the coast and leave a water exit open."
            )?;
            for builder in world
                .units()
                .filter(|u| u.player() == player && u.is_builder())
            {
                for at in build_sites(world, builder.id(), Building::Harbor) {
                    writeln!(
                        out,
                        "Available site   harbor {} {} {}",
                        builder.id().get(),
                        at.x,
                        at.y
                    )?;
                }
            }
        }
        if let Some(ticks) = world.construction_ticks(Building::LandingZone) {
            writeln!(
                out,
                "pad BUILDER_ID X Y builds a landing pad in {ticks} ticks. Keep an exit clear."
            )?;
        }
        if let Some(ticks) = world.construction_ticks(Building::Tower) {
            writeln!(
                out,
                "tower BUILDER_ID X Y builds a small tower in {ticks} ticks. No plant required."
            )?;
            writeln!(
                out,
                "One gun fires automatically at ground and air targets. Use power UNIT off to disable it."
            )?;
        }
        if world.tutorial_ucs() {
            writeln!(
                out,
                "build BASE_ID for a harvester, then harvest ID ORE_X ORE_Y"
            )?;
            writeln!(out, "build FACTORY_ID for an armed walker")?;
        } else if world.conquest() {
            writeln!(
                out,
                "build FACTORY_ID for a vehicle, then harvest VEHICLE_ID ORE_X ORE_Y"
            )?;
        } else {
            writeln!(
                out,
                "build BASE_ID for a carrier, then harvest CARRIER_ID MINE_X MINE_Y"
            )?;
            if world.timed_ed_economy() && player == Player(1) {
                writeln!(
                    out,
                    "Place mines within 3 tiles of ore. Each mine digs for 160 powered ticks, then lifts one load for 32 powered ticks. Carriers can collect ready ore without power."
                )?;
                writeln!(
                    out,
                    "One carrier per dock. Lowest ID goes first. Each reservation starts at tick 0. Pickup at tick {}, delivery at tick {}, release at tick {}. Transfers work without power.",
                    World::ED_PICKUP_TICK,
                    World::ED_DELIVERY_TICK,
                    World::ED_TRANSFER_TICKS
                )?;
                writeln!(
                    out,
                    "Redirect before handoff to cancel. After handoff, the carrier must finish retracting before it can move."
                )?;
                writeln!(
                    out,
                    "After delivery the refinery takes {} powered ticks to queue the load. It can sell earlier loads while unloading.",
                    World::ED_UNLOAD_TICKS
                )?;
                writeln!(
                    out,
                    "Each load pays 5 credits per powered tick for 50 ticks, then takes one tick to close."
                )?;
            }
        }
    }
    if world.tunnels_enabled() {
        if let Some([_, _, entrance, exit, flag]) = world.passage_points() {
            if world.passage_aboard() {
                writeln!(
                    out,
                    "Gruz aboard. Drop near the flag with move 2 {} {}",
                    flag.x, flag.y
                )?;
            } else if world.transporter().is_some() {
                if let Some(u) = world.gruz() {
                    writeln!(out, "Pick up Gruz with move 2 {} {}", u.pos().x, u.pos().y)?;
                }
            } else if let Some((l, at)) = world.passage_site() {
                if world.gruz().is_some_and(|u| u.layer() != l) {
                    writeln!(
                        out,
                        "Descend with enter 1 {} {}, then type layer",
                        entrance.x, entrance.y
                    )?;
                } else {
                    writeln!(
                        out,
                        "Move Gruz to {},{} and issue shaft 1 {} {}. Each job costs 500.",
                        at.x, at.y, at.x, at.y
                    )?;
                }
            } else {
                writeln!(
                    out,
                    "Return to the surface with enter 1 {} {}",
                    exit.x, exit.y
                )?;
            }
        }
        if let Some(id) = world.shaft_builder().filter(|_| player == Player(1)) {
            if let Some((at, left)) = world.shaft_progress() {
                writeln!(out, "Shaft {},{} opens in {left} ticks.", at.x, at.y)?;
            } else if world.gates().next().is_none() && !world.tutorial_ed1() {
                write!(
                    out,
                    "shaft {} X Y costs {} and takes {} ticks. Available sites",
                    id.get(),
                    World::SHAFT_PRICE,
                    World::SHAFT_TICKS
                )?;
                for at in world.shaft_tiles(id) {
                    write!(out, "  {},{}", at.x, at.y)?;
                }
                writeln!(out)?;
            }
        }
        if let Some(f) = world
            .units()
            .find(|u| u.player() == player && u.is_factory())
        {
            writeln!(
                out,
                "build FACTORY_ID for {} credits    harvest ID X Y",
                world.vehicle_cost(f.id())
            )?;
        }
        writeln!(
            out,
            "enter ID X Y changes layer at a gate. Type layer to switch views. A move stays on this layer."
        )?;
        writeln!(out, "move ID X Y    attack ID TARGET    stop ID")?;
    } else if world.ed3() || world.ucs7() && player != Player(1) {
        writeln!(out, "move ID X Y    attack ID TARGET    stop ID")?;
    } else if world.lc() {
        if world.lc2() {
            let opponent = if player == Player(0) { "LC" } else { "ED" };
            let visible = world
                .visible_units(player)
                .filter(|u| u.player() != player && u.building().is_some())
                .count();
            writeln!(out, "Destroy all {opponent} buildings. {visible} in sight.")?;
        } else if !world.lc9() && !world.has_orbit() && !world.lc_outposts() && player == Player(0)
        {
            writeln!(out, "Destroy a research center before the last wave ends.")?;
        }
        writeln!(out, "move ID X Y    attack ID TARGET    stop ID")?;
    } else if !regular_producer && courier.is_some_and(|(id, _)| world.is_airfield(id)) {
        writeln!(
            out,
            "move ID X Y    attack ID TARGET    harvest ID X Y    stop ID"
        )?;
    } else {
        writeln!(
            out,
            "move ID X Y    attack ID TARGET    harvest ID X Y    stop ID    build ID"
        )?;
    }
    if world
        .units()
        .any(|u| u.player() == player && world.can_waypoint(u.id()))
    {
        writeln!(
            out,
            "waypoint UNIT X Y starts an idle unit moving or adds a stop to a move."
        )?;
        writeln!(
            out,
            "Queue up to {MAX_WAYPOINTS} stops including the current destination."
        )?;
        writeln!(
            out,
            "Use move UNIT X Y to replace the route or stop UNIT to clear it."
        )?;
    }
    if world
        .units()
        .any(|u| u.player() == player && world.can_attack_move(u.id()))
    {
        writeln!(
            out,
            "advance UNIT X Y sends an armed ground vehicle or ship to guard X,Y."
        )?;
        writeln!(
            out,
            "patrol UNIT X Y sends it back and forth between its current tile and X,Y."
        )?;
        writeln!(
            out,
            "Both orders pause to fire at visible enemies in range, then resume."
        )?;
        writeln!(
            out,
            "hold UNIT guards its current tile and fires at visible enemies in range."
        )?;
        writeln!(
            out,
            "Use stop UNIT or move UNIT X Y to end any of these orders."
        )?;
    }
    if world.can_guard_idle(player) {
        writeln!(
            out,
            "guard on lets your idle armed ground vehicles and ships fire at visible enemies in range without pursuit."
        )?;
        writeln!(
            out,
            "Use guard off to disable idle fire. Both settings leave existing orders intact."
        )?;
    }
    if owns_supply_center(world, player) {
        writeln!(
            out,
            "Use power UNIT off or power UNIT on to switch a supply center. Each draws {} power while supplied.",
            GridKind::EdSupply.demand()
        )?;
        writeln!(
            out,
            "Supply centers load landed couriers. Couriers resupply towers and vehicles."
        )?;
    }
    let can_supply = courier.is_some_and(|(id, _)| world.skirmish_producer(id))
        || world
            .units()
            .any(|u| u.player() == player && world.placed_courier(u.id()));
    let magazines = || {
        world
            .units()
            .filter(|u| u.player() == player && u.building().is_none() && u.placed_ammo().is_some())
    };
    if magazines().any(|u| u.placed_ammo_cost() == Some(2)) {
        writeln!(
            out,
            "2/SHOT costs two rounds per gun. AMMO/GUN shows the rounds left in each linked gun."
        )?;
    }
    if magazines().any(Unit::shared_anti_air) {
        writeln!(out, "SHARED AMMO feeds both ground and air fire.")?;
    }
    if !can_supply && magazines().next().is_some() {
        writeln!(
            out,
            "No courier or courier producer available. Vehicles cannot restock."
        )?;
    }
    if magazines().any(|u| empty_defense(u, player)) {
        writeln!(
            out,
            "EMPTY vehicles can move and keep attack orders. They need a courier delivery before firing again."
        )?;
    }
    if can_supply {
        writeln!(
            out,
            "Couriers launch empty. Use supply COURIER_ID TARGET_ID for one move to a clear landing tile near your supply center, depleted tower or vehicle."
        )?;
        writeln!(
            out,
            "The courier will not follow a moving target. Use move COURIER_ID X Y to choose a tile within 2 tiles, including diagonals."
        )?;
        writeln!(
            out,
            "Leave the courier idle for {} powered ticks near your supply center to fill its load to {}.",
            World::COURIER_LOAD_TICKS,
            World::COURIER_ROOM
        )?;
        writeln!(
            out,
            "Leave the loaded courier idle for {} ticks near your depleted tower or stationary vehicle to deliver complete ammunition sets.",
            World::COURIER_DELIVERY_TICKS
        )?;
        writeln!(
            out,
            "Keep the vehicle still during delivery. Attack orders can stay active."
        )?;
    }
    if world
        .units()
        .any(|u| u.player() == player && world.skirmish_producer(u.id()))
    {
        if world.units().any(|u| {
            u.player() == player && u.is_factory() && world.placed_factory_demand(u.id()).is_some()
        }) {
            writeln!(
                out,
                "power UNIT off pauses a placed factory or airfield and keeps paid orders. Use power UNIT on to reconnect it."
            )?;
        }
        if let Some((id, (cost, ticks))) = courier {
            if world.is_airfield(id) {
                writeln!(
                    out,
                    "courier AIRFIELD_ID orders one courier at an idle powered airfield ({cost} credits, {ticks} ticks)."
                )?;
                writeln!(
                    out,
                    "Airfields accept courier orders only. Build and repeat are unavailable there."
                )?;
            } else {
                writeln!(
                    out,
                    "courier FACTORY_ID orders one courier at an idle powered LC factory ({cost} credits, {ticks} ticks)."
                )?;
                writeln!(
                    out,
                    "Empty the queue and turn repeat off first. A courier occupies the whole queue."
                )?;
            }
        }
        writeln!(
            out,
            "rally UNIT X Y sends newly produced units to X,Y. Use rally UNIT off to clear."
        )?;
        writeln!(
            out,
            "cancel UNIT refunds the last queued order, even during production or while waiting for an exit."
        )?;
        if regular_producer {
            writeln!(
                out,
                "repeat UNIT on buys one vehicle on the next powered, unpaused tick when the queue is empty and funds allow."
            )?;
            writeln!(
                out,
                "repeat UNIT off keeps paid orders. Cancelling the last paid order also turns repeat off."
            )?;
        }
        if let Some((price, ticks)) = world.factory_choice_terms(false)
            && let Some((alt_price, alt_ticks)) = world.factory_choice_terms(true)
            && world
                .units()
                .any(|u| u.player() == player && u.is_factory())
        {
            writeln!(
                out,
                "design UNIT default or design UNIT alternate sets the vehicle produced by build UNIT."
            )?;
            writeln!(
                out,
                "Empty the factory queue, turn repeat off and cancel any sale before switching."
            )?;
            writeln!(
                out,
                "Default {price} credits, {ticks} powered ticks    Alternate {alt_price} credits, {alt_ticks} powered ticks"
            )?;
        }
    }
    if world.can_pause_production(player) {
        writeln!(
            out,
            "production pause freezes timers, launches and repeat purchases at all your factories and bases."
        )?;
        writeln!(
            out,
            "Use production resume to continue. Powered sites still accept orders. You can cancel even without power."
        )?;
    }
    if world.players().any(|to| world.can_give(player, to)) {
        writeln!(
            out,
            "give SLOT AMOUNT sends credits to a surviving teammate, up to your available balance."
        )?;
    }
    if world.separated_placement_bases() {
        writeln!(
            out,
            "No land route connects opposing bases. The match may end in a stalemate."
        )?;
        writeln!(
            out,
            "You can play on, or restart on a connected map or with LC hovercraft."
        )?;
    }
    writeln!(
        out,
        "Separate commands with commas. Enter passes. Type quit to leave."
    )?;
    loop {
        write!(out, "P{} > ", player.0)?;
        out.flush()?;
        let mut line = String::new();
        if input.read_line(&mut line)? == 0 || line.trim() == "quit" {
            return Ok(None);
        }
        if line.trim() == "layer" && world.tunnels_enabled() {
            layer = if layer == Layer::Tunnel {
                Layer::Surface
            } else {
                Layer::Tunnel
            };
            draw_on(world, player, layer, command.map(|u| u.pos()), &mut out)?;
            if let Some(status) = pad_status(world, player, false) {
                writeln!(out, "Home shipment   {status}")?;
            }
            continue;
        }
        match commands_on(world, player, layer, line.trim()) {
            Ok(turn) => {
                // Only announce the final setting once the entire batch is valid.
                if let Some(enabled) = turn.iter().rev().find_map(|command| match command {
                    Command::GuardIdle { enabled } => Some(*enabled),
                    _ => None,
                }) {
                    writeln!(
                        out,
                        "Queued idle guard {} for the next turn.",
                        guard_setting(enabled)
                    )?;
                }
                return Ok(Some(turn));
            }
            Err(error) => writeln!(out, "{error}. Re-enter the whole turn.")?,
        }
    }
}

const SITES: [(&str, Building); 8] = [
    ("harbor", Building::Harbor),
    ("pad", Building::LandingZone),
    ("plant", Building::PowerPlant),
    ("base", Building::Base),
    ("mine", Building::Mine),
    ("refinery", Building::Refinery),
    ("factory", Building::Factory),
    ("tower", Building::Tower),
];

fn orbital_name(building: Orbital) -> &'static str {
    match building {
        Orbital::Factory => "factory",
        Orbital::Controller => "controller",
        Orbital::Panel => "panel",
        Orbital::Battery => "battery",
        Orbital::Mine => "mine",
        Orbital::Tower => "tower",
    }
}

fn parse_command(
    input: &str,
    owned_position: impl Fn(UnitId) -> Option<Pos>,
    supply_landing: impl FnOnce(UnitId, UnitId) -> Option<Pos>,
) -> Result<Command, &'static str> {
    let id = |s: &str| {
        s.parse()
            .ok()
            .and_then(UnitId::new)
            .ok_or("expected a positive unit ID")
    };
    let coord = |s: &str| s.parse().map_err(|_| "expected a map coordinate");
    Ok(
        match input.split_whitespace().collect::<Vec<_>>().as_slice() {
            [action @ ("sell" | "unsell"), unit] => Command::Sell {
                unit: id(unit)?,
                enabled: *action == "sell",
            },
            ["sell" | "unsell", ..] => return Err("expected sell UNIT or unsell UNIT"),
            ["power", unit, setting @ ("on" | "off")] => Command::Power {
                unit: id(unit)?,
                enabled: *setting == "on",
            },
            ["power", ..] => return Err("expected power UNIT on or power UNIT off"),
            ["guard", setting @ ("on" | "off")] => Command::GuardIdle {
                enabled: *setting == "on",
            },
            ["guard", ..] => return Err("expected guard on or guard off"),
            ["production", action @ ("pause" | "resume")] => Command::PauseProduction {
                paused: *action == "pause",
            },
            ["production", ..] => return Err("expected production pause or production resume"),
            ["repeat", unit, setting @ ("on" | "off")] => Command::RepeatProduction {
                unit: id(unit)?,
                enabled: *setting == "on",
            },
            ["repeat", ..] => return Err("expected repeat UNIT on or repeat UNIT off"),
            ["design", unit, choice @ ("default" | "alternate")] => Command::FactoryDesign {
                unit: id(unit)?,
                alternate: *choice == "alternate",
            },
            ["design", ..] => return Err("expected design UNIT default or design UNIT alternate"),
            ["cancel", unit] => Command::CancelProduction { unit: id(unit)? },
            ["cancel", ..] => return Err("expected cancel UNIT"),
            ["abort", unit] => Command::CancelConstruction { unit: id(unit)? },
            ["abort", ..] => return Err("expected abort UNIT"),
            ["rally", unit, "off"] => Command::Rally {
                unit: id(unit)?,
                to: None,
            },
            ["rally", unit, x, y] => Command::Rally {
                unit: id(unit)?,
                to: Some(Pos {
                    x: coord(x)?,
                    y: coord(y)?,
                }),
            },
            ["rally", ..] => return Err("expected rally UNIT X Y or rally UNIT off"),
            ["give", slot, amount] => Command::Give {
                to: Player(
                    slot.parse::<u8>()
                        .ok()
                        .filter(|&n| n < 16)
                        .ok_or("expected a teammate slot from 0 to 15")?,
                ),
                amount: amount
                    .parse::<u32>()
                    .ok()
                    .filter(|&n| n > 0)
                    .ok_or("expected a positive credit amount")?,
            },
            ["give", ..] => return Err("expected give SLOT AMOUNT"),
            ["orbit", kind, x, y] => Command::Orbit {
                building: Orbital::ALL
                    .into_iter()
                    .find(|&k| orbital_name(k) == *kind)
                    .ok_or("unknown orbital building")?,
                at: Pos {
                    x: coord(x)?,
                    y: coord(y)?,
                },
            },
            ["stop", unit] => Command::Stop { unit: id(unit)? },
            ["dispatch", unit] => Command::Dispatch { unit: id(unit)? },
            ["build", unit] => Command::Produce { unit: id(unit)? },
            ["courier", unit] => Command::ProduceCourier { unit: id(unit)? },
            ["supply", unit, target] => {
                let unit = id(unit)?;
                let target = id(target)?;
                if owned_position(unit).is_none() || owned_position(target).is_none() {
                    return Err("unknown player unit");
                }
                let to = supply_landing(unit, target)
                    .ok_or("no supply landing available. Check the courier's load, target and nearby clear tiles")?;
                Command::Move { unit, to }
            }
            ["supply", ..] => return Err("expected supply COURIER_ID TARGET_ID"),
            ["attack", unit, target] => Command::Attack {
                unit: id(unit)?,
                target: id(target)?,
            },
            ["harvest", unit, x, y] => Command::Harvest {
                unit: id(unit)?,
                at: Pos {
                    x: coord(x)?,
                    y: coord(y)?,
                },
            },
            ["shaft", unit, x, y] => Command::Shaft {
                unit: id(unit)?,
                at: Pos {
                    x: coord(x)?,
                    y: coord(y)?,
                },
            },
            ["enter", unit, x, y] => Command::Enter {
                unit: id(unit)?,
                to: Pos {
                    x: coord(x)?,
                    y: coord(y)?,
                },
            },
            ["advance", unit, x, y] => Command::AttackMove {
                unit: id(unit)?,
                to: Pos {
                    x: coord(x)?,
                    y: coord(y)?,
                },
            },
            ["advance", ..] => return Err("expected advance UNIT X Y"),
            ["hold", unit] => {
                let unit = id(unit)?;
                let to = owned_position(unit).ok_or("unknown player unit")?;
                Command::AttackMove { unit, to }
            }
            ["hold", ..] => return Err("expected hold UNIT"),
            ["patrol", unit, x, y] => Command::Patrol {
                unit: id(unit)?,
                to: Pos {
                    x: coord(x)?,
                    y: coord(y)?,
                },
            },
            ["patrol", ..] => return Err("expected patrol UNIT X Y"),
            ["waypoint", unit, x, y] => Command::Waypoint {
                unit: id(unit)?,
                to: Pos {
                    x: coord(x)?,
                    y: coord(y)?,
                },
            },
            ["waypoint", ..] => return Err("expected waypoint UNIT X Y"),
            ["move", unit, x, y] => Command::Move {
                unit: id(unit)?,
                to: Pos {
                    x: coord(x)?,
                    y: coord(y)?,
                },
            },
            [name, unit, x, y] => Command::Construct {
                building: SITES
                    .into_iter()
                    .find(|(key, _)| key == name)
                    .ok_or("unknown construction order")?
                    .1,
                unit: id(unit)?,
                at: Pos {
                    x: coord(x)?,
                    y: coord(y)?,
                },
            },
            _ => {
                return Err(
                    "expected move, attack, harvest, stop, build, courier or a construction order",
                );
            }
        },
    )
}

#[cfg(test)]
fn commands(world: &World, player: Player, line: &str) -> Result<Vec<Command>, String> {
    commands_on(world, player, Layer::Surface, line)
}

fn commands_on(
    world: &World,
    player: Player,
    layer: Layer,
    line: &str,
) -> Result<Vec<Command>, String> {
    if line.is_empty() {
        return Ok(Vec::new());
    }
    // Resolve hold and supply against the confirmed map, including in a batch.
    let owned_position = |id| {
        world
            .unit(id)
            .filter(|u| u.player() == player && u.layer() == layer)
            .map(Unit::pos)
    };
    // Try the entire batch on a private copy. Two build requests can each
    // be affordable alone while the pair would overdraw the same account.
    let mut preview = world.preview_orders(player, world);
    let mut orders = Vec::new();
    for (i, text) in line.split(',').enumerate() {
        let n = i + 1;
        if n > ORDERS_PER_MACHINE as usize {
            return Err(format!(
                "Each turn allows up to {ORDERS_PER_MACHINE} commands"
            ));
        }
        let order = parse_command(text, owned_position, |unit, target| {
            world.supply_landing(player, unit, target)
        })
        .map_err(|e| format!("Command {n}, {e}"))?;
        // The recycling lesson encodes an immediate scripted sale as Produce.
        let order = match order {
            Command::Sell {
                unit,
                enabled: true,
            } if world.tutorial_ed2() => Command::Produce { unit },
            Command::Produce { .. } if world.tutorial_ed2() => {
                return Err("Use sell ID after recycling".into());
            }
            order => order,
        };
        if world.fog_enabled() || world.tunnels_enabled() {
            // Do not reveal hidden IDs through distinct owner/lookup errors.
            let unit = match order {
                Command::Move { unit, .. }
                | Command::Waypoint { unit, .. }
                | Command::AttackMove { unit, .. }
                | Command::Patrol { unit, .. }
                | Command::Shaft { unit, .. }
                | Command::Enter { unit, .. }
                | Command::Stop { unit }
                | Command::Attack { unit, .. }
                | Command::Harvest { unit, .. }
                | Command::Rally { unit, .. }
                | Command::Dispatch { unit }
                | Command::Produce { unit }
                | Command::CancelProduction { unit }
                | Command::CancelConstruction { unit }
                | Command::Sell { unit, .. }
                | Command::Power { unit, .. }
                | Command::RepeatProduction { unit, .. }
                | Command::FactoryDesign { unit, .. }
                | Command::ProduceCourier { unit }
                | Command::Construct { unit, .. } => Some(unit),
                Command::Orbit { .. }
                | Command::Give { .. }
                | Command::GuardIdle { .. }
                | Command::PauseProduction { .. } => None,
            };
            if let Some(unit) = unit
                && preview
                    .unit(unit)
                    .is_none_or(|u| u.player() != player || u.layer() != layer)
            {
                return Err(format!("Command {n}, unknown player unit"));
            }
            if let Command::Attack { target, .. } = order
                && preview
                    .unit(target)
                    .is_none_or(|u| u.layer() != layer || !world.visible_unit(player, u))
            {
                return Err(format!("Command {n}, target not visible"));
            }
            // Gate validation distinguishes a real entrance from bare ground.
            // Check knowledge on the departure layer before probing the tile.
            if let Command::Enter { to, .. } = order
                && world.tunnels_enabled()
                && !world.visible_on(player, layer, to)
                && !world.explored_on(player, layer, to)
            {
                return Err(format!("Command {n}, scout this tile on this layer first"));
            }
        }
        if let Err(e) = preview.push(order) {
            if let Command::Produce { unit } | Command::RepeatProduction { unit, .. } = order
                && preview.unit(unit).is_some_and(|u| u.player() == player)
                && world.is_airfield(unit)
            {
                return Err(format!(
                    "Command {n}, use courier {} at this airfield. Build and repeat are unavailable",
                    unit.get()
                ));
            }
            if let Command::ProduceCourier { unit } = order
                && preview.unit(unit).is_some_and(|u| u.player() == player)
                && world.skirmish_producer(unit)
                && world.courier_terms(unit).is_some()
                && matches!(
                    e,
                    moon2510::world::Error::Busy | moon2510::world::Error::QueueFull
                )
            {
                let action = if world.is_airfield(unit) {
                    "empty the airfield queue"
                } else {
                    "empty the factory queue and turn repeat off"
                };
                return Err(format!("Command {n}, {action} before ordering a courier"));
            }
            if matches!(order, Command::GuardIdle { .. }) && !world.can_guard_idle(player) {
                return Err(format!(
                    "Command {n}, idle guard is available only in skirmishes"
                ));
            }
            if let Command::Attack { unit, .. } = order
                && preview
                    .unit(unit)
                    .is_some_and(|u| u.building().is_some() && empty_defense(u, player))
            {
                return Err(format!(
                    "Command {n}, tower out of ammunition. Land a loaded courier within 2 tiles to resupply it"
                ));
            }
            if let Command::Attack { unit, .. } = order
                && !world.lc()
                && preview
                    .unit(unit)
                    .is_some_and(|u| u.player() == player && fixed_defense(u))
            {
                return Err(format!(
                    "Command {n}, powered defense towers choose targets automatically"
                ));
            }
            if let Command::Construct {
                building: Building::Tower,
                ..
            } = order
                && world.construction_cost(Building::Tower).is_none()
            {
                return Err(format!(
                    "Command {n}, small towers require an installed builder skirmish"
                ));
            }
            if let Command::Attack { unit, .. } = order
                && preview
                    .unit(unit)
                    .is_some_and(|u| u.player() == player && u.building() == Some(Building::Tower))
            {
                let mut message = format!("Command {n}, small towers choose targets automatically");
                if world.can_switch_power(unit) {
                    message.push_str(&format!(". Use power {} on to enable fire", unit.get()));
                }
                return Err(message);
            }
            if e == moon2510::world::Error::Busy && world.builder_skirmish() {
                match order {
                    Command::FactoryDesign { unit, .. } => {
                        if preview
                            .unit(unit)
                            .is_some_and(|u| u.player() == player && u.sale_ticks().is_some())
                        {
                            return Err(format!(
                                "Command {n}, use unsell {} before switching designs",
                                unit.get()
                            ));
                        }
                        return Err(format!(
                            "Command {n}, empty the queue and turn repeat off before switching designs"
                        ));
                    }
                    Command::Sell {
                        unit,
                        enabled: true,
                    } => {
                        return Err(format!(
                            "Command {n}, empty the queue and turn repeat off before selling building {}",
                            unit.get()
                        ));
                    }
                    Command::Produce { unit }
                    | Command::RepeatProduction {
                        unit,
                        enabled: true,
                    } if preview
                        .unit(unit)
                        .is_some_and(|u| u.player() == player && u.sale_ticks().is_some()) =>
                    {
                        return Err(format!(
                            "Command {n}, use unsell {} before starting production",
                            unit.get()
                        ));
                    }
                    _ => {}
                }
            }
            if e == moon2510::world::Error::WrongUnitType
                && matches!(order, Command::FactoryDesign { .. })
            {
                return Err(format!(
                    "Command {n}, use your completed factory in a builder skirmish configured with --factory-slots"
                ));
            }
            if e == moon2510::world::Error::WrongUnitType
                && matches!(order, Command::Power { .. } | Command::Sell { .. })
            {
                if world.placed_design(player).is_some() || owns_supply_center(world, player) {
                    let reason = if matches!(order, Command::Sell { .. }) {
                        "placed buildings cannot be sold"
                    } else {
                        "use the ID of a placed factory, airfield or supply center you own"
                    };
                    return Err(format!("Command {n}, {reason}"));
                }
                return Err(format!(
                    "Command {n}, use the ID of a completed building you own in a builder skirmish"
                ));
            }
            if e == moon2510::world::Error::QueueEmpty
                && let Command::CancelConstruction { unit } = order
            {
                return Err(format!(
                    "Command {n}, builder {} has no unfinished building",
                    unit.get()
                ));
            }
            if let Command::Waypoint { unit, .. } = order {
                match e {
                    moon2510::world::Error::QueueFull => {
                        return Err(format!(
                            "Command {n}, the route already has {MAX_WAYPOINTS} stops"
                        ));
                    }
                    moon2510::world::Error::Busy => {
                        return Err(format!(
                            "Command {n}, unit {} is busy. Add waypoints only while idle or following a move",
                            unit.get()
                        ));
                    }
                    moon2510::world::Error::Blocked => {
                        return Err(format!(
                            "Command {n}, choose a different stop on terrain this unit can cross"
                        ));
                    }
                    _ => {}
                }
            }
            if e == moon2510::world::Error::WrongUnitType
                && let Command::Attack { unit, target } = order
                && let (Some(shooter), Some(victim)) = (preview.unit(unit), preview.unit(target))
                && shooter.player() == player
                && world.hostile(player, victim.player())
                && world.visible_unit(player, victim)
                && !shooter.can_attack(victim)
            {
                if victim.airborne() {
                    return Err(format!(
                        "Command {n}, airborne target requires an anti-air gun"
                    ));
                }
                if shooter.anti_air_damage().is_some() {
                    return Err(format!(
                        "Command {n}, ground target requires a ground weapon"
                    ));
                }
            }
            return Err(format!("Command {n}, {e}"));
        }
        orders.push(order);
    }
    Ok(orders)
}

#[cfg(test)]
fn draw(world: &World, player: Player, out: &mut impl Write) -> io::Result<()> {
    draw_on(world, player, Layer::Surface, None, out)
}

fn draw_on(
    world: &World,
    player: Player,
    layer: Layer,
    focus: Option<Pos>,
    out: &mut impl Write,
) -> io::Result<()> {
    let map = world.land();
    let focus = focus
        .or_else(|| {
            world
                .units()
                .find(|u| u.player() == player && u.layer() == layer)
                .map(|u| u.pos())
        })
        .or_else(|| world.lc7_point(11).filter(|_| player == Player(1)))
        .unwrap_or(Pos {
            x: map.width() / 2,
            y: map.height() / 2,
        });
    let gates: std::collections::BTreeSet<_> = world.gates().collect();
    let mut cells = BTreeMap::new();
    let mut aircraft = false;
    let mut heavy_tower = false;
    let mut width = map.width().to_string().len() + 1;
    let known = |unit: &Unit, at| structure_visible(world, player, unit.player(), layer, at);
    for unit in world.visible_units_on(player, layer) {
        let base = if unit.building().is_some() {
            b'A'
        } else {
            b'a'
        };
        let letter = char::from(base + unit.player().0);
        aircraft |= unit.is_aircraft();
        let ally = if teammate(world, player, unit.player()) {
            "&"
        } else {
            ""
        };
        let mut label = format!("{ally}{letter}{}", unit.id().get());
        if unit.grid_kind() == Some(GridKind::EdHeavy) {
            label.push('!');
            heavy_tower = true;
        }
        for at in unit.tiles().filter(|&at| known(unit, at)) {
            // Keep both visible IDs, always ground first, regardless of
            // which was spawned first.
            let cell = cells.entry((at.x, at.y)).or_insert_with(String::new);
            if unit.airborne() {
                cell.push('^');
                cell.push_str(&label);
            } else {
                cell.insert_str(0, &label);
            }
            width = width.max(cell.len() + 1);
        }
    }
    let cols = map.width().min((74 / width) as u16);
    let rows = map.height().min(16);
    let left = focus.x.saturating_sub(cols / 2).min(map.width() - cols);
    let top = focus.y.saturating_sub(rows / 2).min(map.height() - rows);
    let xs = left..left + cols;
    let border = map.border();
    let interior_x = border..map.width() - border;
    let interior_y = border..map.height() - border;
    writeln!(
        out,
        "\nTick {}    P{}    {} credits    Map {} x {}",
        world.tick(),
        player.0,
        world.credits(player),
        map.width(),
        map.height()
    )?;
    let guard = world.guard_idle(player);
    if world.can_guard_idle(player) {
        writeln!(out, "Idle guard {}", guard_setting(guard))?;
    }
    let production_paused = world.production_paused(player);
    if production_paused {
        writeln!(
            out,
            "Production PAUSED    Use production resume to continue."
        )?;
    }
    team_roster(world, player, out)?;
    let grid = placed_grid(world, player);
    if let Some(summary) = &grid
        && summary.guns > 0
    {
        writeln!(
            out,
            "Grid guns powered {}/{}    Powered towers fire automatically.",
            summary.active, summary.guns
        )?;
    }
    writeln!(
        out,
        "a/A P0, b/B P1, ...    Uppercase buildings    ~ water  # border  + ore"
    )?;
    if heavy_tower {
        writeln!(
            out,
            "! ED heavy tower   Center cannon hits ground. Twin guns hit ground and air."
        )?;
    }
    if aircraft {
        writeln!(
            out,
            "^ airborne    a1^b2 means unit 2 flies over unit 1. Attack by ID."
        )?;
    }
    if world.tunnels_enabled() {
        writeln!(out, "{layer:?}   G gate   # impassable")?;
    }
    if world.fog_enabled() {
        writeln!(
            out,
            "Fog    ? unexplored    , previously seen ground    . visible ground"
        )?;
    }
    write!(out, " y\\x")?;
    for x in xs.clone() {
        write!(out, "{x:>width$}")?;
    }
    writeln!(out)?;
    for y in top..top + rows {
        write!(out, "{y:>4}")?;
        for x in xs.clone() {
            let at = Pos { x, y };
            let visible = world.visible_on(player, layer, at);
            let label = match cells.get(&(x, y)) {
                Some(id) => id.as_str(),
                None if !visible && !world.explored_on(player, layer, at) => "?",
                None if layer == Layer::Surface
                    && world.shaft_site() == Some(at)
                    && (player == Player(1) || visible) =>
                {
                    "*"
                }
                None if gates.contains(&at) => "G",
                None if layer == Layer::Tunnel => {
                    if !world.standable_on(layer, at) {
                        "#"
                    } else if visible {
                        "."
                    } else {
                        ","
                    }
                }
                None if map.bridge(x, y).is_some() && world.standable(at) => "=",
                None => match map.point(x, y) {
                    Some(p) if p.water > p.height => "~",
                    // Map bounds are public. A dry cliff can depend on
                    // elevations across the edge of explored terrain.
                    _ if !interior_x.contains(&x) || !interior_y.contains(&y) => "#",
                    _ if world.known_cliff(player, at) => "#",
                    _ if !visible => ",",
                    Some(_) if world.resources(at) > 0 => "+",
                    _ => ".",
                },
            };
            write!(out, "{label:>width$}")?;
        }
        writeln!(out)?;
    }
    writeln!(out, "  ID Side   X   Y     Hull HP      Shield  Unit")?;
    for u in world.visible_units_on(player, layer) {
        let Some(pos) = std::iter::once(u.pos())
            .chain(u.tiles())
            .find(|&at| known(u, at))
        else {
            continue;
        };
        // Production and cargo stay private even with shared sight.
        let details = u.player() == player || !world.fog_enabled();
        let shield = match u.shield() {
            Some((charge, max)) => format!("{charge}/{max}"),
            None => "-".into(),
        };
        write!(
            out,
            "{:>4}  P{:<2} {:>3} {:>3} {:>11} {shield:>11}  ",
            u.id().get(),
            u.player().0,
            pos.x,
            pos.y,
            format!("{}/{}", u.hp(), u.max_hp())
        )?;
        if details && let ticks @ 1.. = u.shield_timer() {
            write!(out, "+1 in {ticks}t  ")?;
        }
        // External stocks have their own private row below.
        if details
            && u.placed_ammo().is_none()
            && (u.player() == player
                || !(world.ed7() || world.ed10() || u.shared_anti_air() || u.grid_kind().is_some()))
            && let Some((rounds, capacity)) = u.ammo()
        {
            write!(out, "Ammo {rounds}/{capacity}  ")?;
            if let ticks @ 1.. = u.ammo_timer() {
                write!(out, "+1 in {ticks}t  ")?;
            }
        }
        if let Some(phase) = flight_status(u) {
            write!(out, "{phase}  ")?;
        }
        if u.player() == player && u.ion_weapon() {
            write!(out, "{ION_GUN}  ")?;
        }
        if let Some(weapon) = weapon_label(u) {
            write!(out, "{weapon}  ")?;
        }
        if let Some(status) = aa_status(u, player) {
            write!(out, "{status}  ")?;
        }
        if let Some(status) = electronics_status(u, player) {
            write!(out, "{status}  ")?;
        }
        if let Some(status) = thermal_status(world, u, player) {
            write!(out, "{status}  ")?;
        }
        if let Some(status) = repair_status(u, player) {
            write!(out, "{status}  ")?;
        }
        if let Some(status) = linked_gun_status(u, player) {
            write!(out, "{status}  ")?;
        }
        if let Some(status) = rank_status(u, player) {
            write!(out, "{status}  ")?;
        }
        if let Some(supply) = supply_status(world, u, player) {
            write!(out, "{supply}  ")?;
        }
        if let Some(transfer) = transfer_status(world, u, player) {
            write!(out, "{transfer}  ")?;
        }
        if u.player() == player {
            match u.command() {
                None if guard && world.can_attack_move(u.id()) && !u.electronics_offline() => {
                    write!(out, "Guarding while idle  ")?;
                }
                Some(Command::Attack { target, .. })
                    if let Some(block) = world.fire_obstruction(player, u.id(), target) =>
                {
                    let (cause, at) = match block {
                        FireObstruction::Friendly(at) => ("Friendly", at),
                        FireObstruction::Terrain(at) => ("Terrain", at),
                    };
                    write!(out, "{cause} blocking fire at {},{}  ", at.x, at.y)?;
                }
                Some(Command::Move { to, .. }) if world.can_waypoint(u.id()) => {
                    if let Some((first, rest)) = u.waypoints().split_first() {
                        write!(out, "Route {},{}", first.x, first.y)?;
                        for stop in rest {
                            write!(out, " -> {},{}", stop.x, stop.y)?;
                        }
                        write!(out, "  ")?;
                    } else {
                        write!(out, "Move {},{}  ", to.x, to.y)?;
                    }
                }
                Some(Command::AttackMove { to, .. }) => {
                    let action = if u.pos() == to { "Guard" } else { "Advance" };
                    write!(out, "{action} {},{}  ", to.x, to.y)?;
                }
                Some(Command::Patrol { to, .. }) => write!(out, "Patrol {},{}  ", to.x, to.y)?,
                _ => {}
            }
        }
        if u.player() == player
            && let Some(price) = world.sale_price(u.id())
        {
            if let Some(ticks) = u.sale_ticks() {
                let suffix = if ticks == 1 { "" } else { "s" };
                write!(out, "Selling for {price} credits in {ticks} tick{suffix}  ")?;
            } else {
                write!(out, "Sale value {price} credits  ")?;
            }
        }
        let powered = || {
            grid.as_ref()
                .and_then(|g| g.power_for(u).or_else(|| g.factory_power(u)))
                .unwrap_or_else(|| world.powered(u.id()))
        };
        if u.player() == player && world.can_switch_power(u.id()) {
            let state = if !world.power_enabled(u.id()) {
                "off"
            } else if !powered() {
                "on, no supply"
            } else {
                "on"
            };
            write!(out, "Power switch {state}  ")?;
            if let Some(demand) = world
                .placed_factory_demand(u.id())
                .or_else(|| u.is_supply_center().then(|| GridKind::EdSupply.demand()))
            {
                write!(out, "Demand {demand} PWR  ")?;
            }
        }
        if u.player() == player && world.skirmish_producer(u.id()) {
            if let Some(product) = placed_factory_status(world, player, u.id()) {
                write!(out, "{product}  ")?;
            } else if u.is_factory()
                && let Some(alternate) = world.factory_choice(player)
                && let Some((price, ticks)) = world.factory_choice_terms(alternate)
            {
                let design = if alternate { "alternate" } else { "default" };
                write!(
                    out,
                    "Design {design} ({price} credits, {ticks} powered ticks)  "
                )?;
            }
            if let Some((price, ticks)) = world.courier_terms(u.id()) {
                write!(out, "COURIER ({price} credits, {ticks} ticks)  ")?;
            }
            if !world.is_airfield(u.id()) && !world.courier_queued(u.id()) {
                let repeat = if world.repeat_production(u.id()) {
                    "on"
                } else {
                    "off"
                };
                write!(out, "Repeat {repeat}  ")?;
            }
            if let Some(to) = world.rally_point(u.id()) {
                write!(out, "Rally {},{}  ", to.x, to.y)?;
            } else {
                write!(out, "Rally off  ")?;
            }
        }
        if u.player() == player && world.alternate_vehicle(u.id()) {
            write!(out, "Alternate design  ")?;
        }
        if u.player() == player && u.building().is_none() && world.step_ticks(u) > 1 {
            write!(
                out,
                "Step {}t, straight {}t, diagonal {}t  ",
                u.travel_progress(),
                world.step_ticks(u),
                world.diagonal_ticks(u)
            )?;
        }
        if let Some(kind) = u.grid_kind() {
            write!(out, "{}", grid_site_name(kind))?;
            if let Some(powered) = grid.as_ref().and_then(|g| g.power_for(u)) {
                let status = if powered { "powered" } else { "offline" };
                write!(out, " {status}")?;
            }
            writeln!(out)?;
            continue;
        }
        if let Some(kind) = u.lc_kind()
            && (!details || (!world.lc() || u.is_supply_center()) && u.player() != player)
        {
            writeln!(out, "{}", lc_site_name(kind))?;
            continue;
        }
        if let Some(kind) = u.lc_kind()
            && u.production().is_none()
        {
            if !world.lc()
                && let Some((stored, capacity)) = u.battery()
            {
                let usage = if u.discharging() { " discharging" } else { "" };
                writeln!(out, "BATTERY {stored}/{capacity}{usage}")?;
                continue;
            }
            let state = if world.powered(u.id()) {
                "powered"
            } else {
                "offline"
            };
            writeln!(out, "{} {state}", lc_site_name(kind))?;
            continue;
        }
        match u.production() {
            None if u.building() == Some(Building::Tower) => {
                if !world.can_switch_power(u.id()) {
                    write!(out, "Auto fire  ")?;
                }
                writeln!(out, "Small tower")?;
            }
            None if world.ed6_arrival(u) == Some(3) => writeln!(out, "Unarmed mission truck")?,
            None if world.lc10_scripted(u.id()) => writeln!(out, "ED ally   scripted orders")?,
            None if world.lc9_tech() == Some(u.id()) => writeln!(out, "Technician")?,
            None if world.lc9_hq() == Some(u.id()) => {
                let (d, t) = world
                    .lc9_electronics()
                    .ok_or_else(|| io::Error::other("missing Golan status"))?;
                writeln!(
                    out,
                    "Golan HQ   electronics damage {d}   disabled above {t}"
                )?
            }
            None if u.player() == player && world.lc9_is_ion(u.id()) => {
                writeln!(out, "Ion tank   attack Golan HQ")?
            }
            None if world.lc6_target() == Some(u.id()) => writeln!(out, "Unarmed radar vehicle")?,
            None if world.lc4_hq() == Some(u.id()) || world.lc6_hq() == Some(u.id()) => {
                writeln!(out, "Headquarters")?
            }
            None if world.lc4_hacker() == Some(u.id()) && u.player() == player => {
                writeln!(out, "Hacker, capture progress {}/200", world.lc4_work())?
            }
            None if world.lc4_hacker() == Some(u.id()) => writeln!(out, "Hacker")?,
            None if world.lc4_arrival(u) == Some(0) => writeln!(out, "Scripted bomber")?,
            None if world.lc4_lz() == Some(u.id()) => writeln!(out, "Landing zone")?,
            None if world.ed3_allied(u) && u.player() == player => writeln!(
                out,
                "Allied building, {}",
                if world.disabled(u) {
                    "disabled"
                } else {
                    "online"
                }
            )?,
            None if u.player() == player && world.disabled(u) && !u.electronics_offline() => {
                writeln!(out, "Outpost, disabled")?
            }
            None if world.repairer(u) => writeln!(out, "Repair crew")?,
            None if world.truck(u) => writeln!(out, "Convoy truck")?,
            None if world.ed3_arrival(u) == Some(1) => writeln!(out, "Builder, move only")?,
            None if u.is_dormant() => writeln!(out, "Dormant outpost")?,
            None if u.building() == Some(Building::LandingZone) => writeln!(out, "Landing pad")?,
            None if u.is_outpost() => writeln!(out, "Outpost")?,
            None if u.is_power_plant() => writeln!(out, "Power plant")?,
            None if !details && u.is_carrier() => writeln!(out, "Carrier")?,
            None if u.is_carrier() && world.tutorial_ucs() => {
                writeln!(out, "Harvester, cargo {}", u.cargo())?
            }
            None if u.is_carrier()
                && player == Player(1)
                && u.player() == player
                && (0..2).any(|i| {
                    world.ed4_carrier_id(i) == Some(u.id())
                        || world.pad_carrier_id(i) == Some(u.id())
                }) =>
            {
                writeln!(out, "Home carrier, cargo {}", u.cargo())?
            }
            None if u.is_carrier() => writeln!(out, "Carrier, cargo {}", u.cargo())?,
            None if !details && u.building() == Some(Building::Mine) => writeln!(out, "Mine")?,
            None if world.timed_ed_economy() && u.building() == Some(Building::Mine) => {
                if let Some(status) = mine_status(world, u, player) {
                    writeln!(out, "Mine  {status}")?;
                } else {
                    writeln!(out, "Mine")?;
                }
            }
            None if u.building() == Some(Building::Mine) => {
                match world.preview_mine_deposit(player, u.pos()) {
                    Some(at) => writeln!(out, "Mine, visible ore at {},{}", at.x, at.y)?,
                    None => writeln!(out, "Mine, no ore in sight")?,
                }
            }
            None if u.building() == Some(Building::Refinery) => {
                if let Some(status) = refinery_status(world, u, player) {
                    writeln!(out, "{status}")?;
                } else {
                    writeln!(out, "Refinery")?;
                }
            }
            None if u.is_builder() => match u.construction() {
                Some((building, at, ticks))
                    if u.player() == player || world.visible(player, at) =>
                {
                    write!(
                        out,
                        "Builder, {building:?} at {},{} in {ticks} ticks",
                        at.x, at.y
                    )?;
                    if u.player() == player
                        && let Some(cost) = world.construction_refund(u.id())
                    {
                        write!(out, "  abort {} refunds {cost} credits", u.id().get())?;
                    }
                    writeln!(out)?
                }
                _ => writeln!(out, "Builder")?,
            },
            None if world.ucs7() && u.is_aircraft() && u.can_attack_ground() => {
                writeln!(out, "Bomber")?
            }
            None if u.is_ship() && unarmed(u) => writeln!(out, "Unarmed ship")?,
            None if u.is_ship() => writeln!(out, "Armed ship")?,
            None if u.player() != player && world.placed_courier(u.id()) => {
                writeln!(out, "Courier")?
            }
            None if u.is_aircraft() => writeln!(out, "Aircraft")?,
            None if (world.lc2()
                || world.lc_outposts()
                || world.ed3()
                || world.ed6()
                || world.ed7()
                || world.ed8()
                || world.ed9()
                || world.ed10())
                && unarmed(u) =>
            {
                writeln!(out, "Unarmed vehicle, move or stop")?
            }
            None if world.lc2()
                || world.lc_outposts()
                || world.ed3()
                || world.ed6()
                || world.ed7()
                || world.ed8()
                || world.ed9()
                || world.ed10() =>
            {
                writeln!(out, "Armed vehicle")?
            }
            None => {
                let name = if unarmed(u) {
                    "Unarmed vehicle"
                } else {
                    "Vehicle"
                };
                if details {
                    writeln!(out, "{name}, cargo {}", u.cargo())?;
                } else {
                    writeln!(out, "{name}")?;
                }
            }
            Some(_) if u.is_harbor() && u.player() != player => writeln!(out, "Harbor")?,
            Some((n, t)) if u.is_harbor() => {
                let status = if !world.powered(u.id()) {
                    "without power"
                } else if n > 0 && t == 0 {
                    "waiting for water exit"
                } else {
                    "powered"
                };
                writeln!(out, "Harbor {status}, {n} ships queued, {t} ticks left")?;
            }
            Some(_) if world.ucs7_airfield() == Some(u.id()) && !details => {
                writeln!(out, "Airfield")?
            }
            Some((n, t)) if world.ucs7_airfield() == Some(u.id()) => {
                let status = if world.powered(u.id()) {
                    "powered"
                } else {
                    "without power"
                };
                writeln!(out, "Airfield {status}, {n} bombers queued, {t} ticks left")?;
            }
            Some(_) if world.tutorial_ed3() => writeln!(out, "Landing zone")?,
            Some(_) if world.is_airfield(u.id()) && u.player() != player => {
                writeln!(out, "Airfield")?
            }
            Some(_)
                if !details
                    || u.player() != player && world.placed_design(u.player()).is_some() =>
            {
                let label = if u.is_factory() { "Factory" } else { "Base" };
                writeln!(out, "{label}")?;
            }
            Some((n, t))
                if u.player() == player
                    && world.skirmish_producer(u.id())
                    && (world.is_airfield(u.id()) || world.courier_queued(u.id())) =>
            {
                let label = if world.is_airfield(u.id()) {
                    "Airfield"
                } else {
                    "Factory"
                };
                let status = if !powered() {
                    "without power"
                } else if n == 0 {
                    "idle"
                } else if production_paused {
                    "paused"
                } else if t == 0 {
                    "waiting for exit"
                } else {
                    "building"
                };
                if n == 0 {
                    writeln!(out, "{label} {status}")?;
                } else {
                    writeln!(out, "{label} {status}, courier queued, {t} ticks left")?;
                }
            }
            Some((n, t))
                if production_paused && u.player() == player && world.skirmish_producer(u.id()) =>
            {
                let label = if u.is_factory() { "Factory" } else { "Base" };
                let power = if powered() { "" } else { " without power" };
                writeln!(out, "{label}{power}, {n} queued, {t} ticks left")?;
            }
            Some((n, t)) if u.building() == Some(Building::Base) => {
                if (world.ed7() || world.ed10()) && u.player() != player {
                    writeln!(out, "Base")?;
                    continue;
                }
                let status = if !world.powered(u.id()) {
                    "without power"
                } else if n > 0 && t == 0 {
                    "waiting for exit"
                } else {
                    "powered"
                };
                if world.courier_queued(u.id()) {
                    writeln!(out, "Base {status}, courier queued, {t} ticks left")?;
                } else {
                    writeln!(out, "Base {status}, {n} carriers queued, {t} ticks left")?;
                }
            }
            Some((n, t)) if !powered() => {
                if n > 0 && u.player() == player && world.placed_factory_demand(u.id()).is_some() {
                    writeln!(out, "Factory without power, {n} queued, {t} ticks left")?;
                } else {
                    writeln!(out, "Factory without power")?;
                }
            }
            Some((0, _)) => writeln!(out, "Factory idle")?,
            Some((n, 0)) => writeln!(out, "Factory waiting for exit, {n} queued")?,
            Some((n, t)) => writeln!(out, "Factory building, {n} queued, {t} ticks left")?,
        }
    }
    Ok(())
}

#[cfg(test)]
pub(crate) fn team_fixture() -> crate::Result<crate::Session> {
    let mut world = World::new(moon2510::land::Land::flat(32, 16)?, 12);
    for (slot, x, y) in [(0, 3, 3), (0, 3, 4), (1, 10, 3), (2, 14, 3), (2, 28, 3)] {
        world.spawn(Player(slot), Pos { x, y })?;
    }
    Ok(crate::Session::new(world, 3)?
        .with_teams(&[15, 15, 0])?
        .with_fog()?)
}

#[cfg(test)]
pub(crate) fn tunnel_fixture() -> World {
    // Flat LND4 with both planes accessible and two co-located scouts.
    let mut bytes = vec![0; 32 + 7 * 32 * 16 + 4];
    bytes[0] = 32;
    bytes[4] = 16;
    let land = moon2510::land::Land::parse(&bytes, None).unwrap();
    let mut w = World::new(land, 9);
    w.setup_tunnels(&[Pos { x: 6, y: 6 }]).unwrap();
    let at = Pos { x: 5, y: 6 };
    w.spawn(Player(0), at).unwrap();
    w.spawn_tunnel(Player(0), at).unwrap();
    w.spawn(Player(1), Pos { x: 28, y: 6 }).unwrap();
    w.enable_fog().unwrap();
    w
}

#[cfg(test)]
mod factory_design;
#[cfg(test)]
mod fleet;
#[cfg(test)]
mod guard;
#[cfg(test)]
mod supply;
#[cfg(test)]
pub(crate) use fleet::{promoted_tank, repair_fleet, ship_fixture};

#[cfg(test)]
pub(crate) fn placed_towers() -> crate::Result<crate::Session> {
    let data = crate::archive(std::env::var("MOON_WD")?)?;
    let (mission, land) = data.mission("aegeansea")?;
    Ok(crate::Deployment::read(land, &mission, &data.parameters()?, 12)?.start(2)?)
}

#[cfg(test)]
pub(crate) fn placed_solar_fixture() -> crate::Result<crate::Session> {
    let data = crate::archive(std::env::var("MOON_WD")?)?;
    let (mission, land) = data.mission("aegeansea")?;
    Ok(
        crate::Deployment::read(land, &mission, &data.parameters()?, 12)?
            .start(4)?
            .with_teams(&[1, 2, 1, 3])?,
    )
}

/// Mare Nectaris has linked launchers as well as single guns. Keep all
/// units visible so both clients can check magazine privacy across teams.
#[cfg(test)]
pub(crate) fn placed_magazines() -> crate::Result<crate::Session> {
    let data = crate::archive(std::env::var("MOON_WD")?)?;
    let (mission, land) = data.mission("marenectaris")?;
    Ok(
        crate::Deployment::read(land, &mission, &data.parameters()?, 12)?
            .start(5)?
            .with_teams(&[0, 1, 0, 1, 0])?,
    )
}

/// Launch one vehicle per faction from the first powered ground factory.
/// The UCS and LC owners are allies on this Aegean Sea opening.
#[cfg(test)]
pub(crate) fn armed_products() -> crate::Result<(World, [UnitId; 3])> {
    let mut w = placed_solar_fixture()?.world().clone();
    let last = w.last_issued();
    let owners = [Player(0), Player(1), Player(2)];
    let mut wait = 0;
    for owner in owners {
        let unit = w
            .units()
            .find(|u| {
                u.player() == owner && u.is_factory() && !w.is_airfield(u.id()) && w.powered(u.id())
            })
            .unwrap()
            .id();
        w.issue(owner, Command::Produce { unit })?;
        wait = wait.max(w.vehicle_ticks(unit));
    }
    for _ in 0..wait {
        w.step()?;
    }
    let products = owners.map(|owner| {
        w.units()
            .find(|u| u.player() == owner && u.id().get() > last)
            .expect("paid vehicle at the factory exit")
            .id()
    });
    Ok((w, products))
}

/// An empty UCS courier on Aegean Sea with ally and enemy observers.
#[cfg(test)]
pub(crate) fn empty_courier() -> crate::Result<(crate::Session, UnitId)> {
    use moon2510::turns::{Host, MachineId, OrderNo, OrderSource};
    let mut game = placed_solar_fixture()?;
    let mut host = Host::new(4)?;
    let w = game.world();
    let owner = Player(0);
    let unit = w
        .units()
        .find(|u| u.player() == owner && w.is_airfield(u.id()))
        .unwrap()
        .id();
    let (price, ticks) = w.courier_terms(unit).unwrap();
    if price > w.credits(owner) {
        let mut ally = OrderSource::new(MachineId(2), OrderNo(0))?;
        assert!(host.submit(ally.issue(Command::Give {
            to: owner,
            amount: price - w.credits(owner),
        })?)?);
    }
    game.advance(host.seal()?)?;
    let launch = game.world().tick() + u64::from(ticks);
    let mut buyer = OrderSource::new(MachineId(owner.0), OrderNo(0))?;
    assert!(host.submit(buyer.issue(Command::ProduceCourier { unit })?)?);
    while game.world().tick() < launch {
        game.advance(host.seal()?)?;
    }
    let w = game.world();
    let courier = w.units().find(|u| w.placed_courier(u.id())).unwrap().id();
    assert_eq!(w.courier_load(courier), Some(0));
    Ok((game, courier))
}

/// Both front ends exercise movement, landing and loading.
#[cfg(test)]
pub(crate) fn loading_courier() -> crate::Result<(World, UnitId)> {
    let (game, courier) = empty_courier()?;
    let mut w = game.world().clone();
    let owner = w.unit(courier).unwrap().player();
    let from = w.unit(courier).unwrap().pos();
    let (target, to) = w
        .units()
        .filter(|u| u.player() == owner && u.is_supply_center())
        .filter_map(|u| Some((u.id(), w.supply_landing(owner, courier, u.id())?)))
        .min_by_key(|(_, at)| at.x.abs_diff(from.x) + at.y.abs_diff(from.y))
        .unwrap();
    let order = format!("supply {} {}", courier.get(), target.get());
    let orders = commands(&w, owner, &order).unwrap();
    assert_eq!(orders, [Command::Move { unit: courier, to }]);
    w.issue(owner, orders[0])?;
    for _ in 0..1000 {
        w.step()?;
        if let Some((site, _, _)) = w.courier_service(courier) {
            assert_eq!(site, target);
            return Ok((w, courier));
        }
    }
    panic!("courier from {from:?} failed to start loading at {to:?}");
}

/// Move a landed aircraft over a friendly dual-purpose tank using ordinary
/// lockstep turns. The two front ends can inspect the very same stack.
#[cfg(test)]
pub(crate) fn aircraft_stack(
    data: &crate::Archive,
    fog: bool,
) -> crate::Result<(crate::Session, UnitId, UnitId)> {
    use moon2510::turns::{Host, MachineId, OrderNo, OrderSource};
    let (mission, land) = data.mission("!ds_lcmission2")?;
    let mut game = crate::Deployment::read(land, &mission, &data.parameters()?, 12)?.start(2)?;
    if fog {
        game = game.with_fog()?;
    }
    let w = game.world();
    let ground = w
        .units()
        .find(|u| {
            u.player() == Player(1)
                && u.anti_air_damage().is_some()
                && u.can_attack_ground()
                && !u.is_aircraft()
        })
        .ok_or("no dual weapon")?;
    let (side, tank, to) = (ground.player(), ground.id(), ground.pos());
    let air = w
        .units()
        .find(|u| u.player() == side && u.is_aircraft() && !u.can_attack_ground())
        .ok_or("no support aircraft")?;
    assert!(flight_status(air).unwrap().contains("LANDED"));
    let unit = air.id();
    let mut host = Host::new(2)?;
    let mut source = OrderSource::new(MachineId(side.0), OrderNo(0))?;
    host.submit(source.issue(Command::Move { unit, to })?)?;
    for _ in 0..80 {
        game.advance(host.seal()?)?;
        if game
            .world()
            .unit(unit)
            .is_some_and(|u| u.airborne() && u.pos() == to)
        {
            return Ok((game, unit, tank));
        }
    }
    Err("aircraft never reached friendly tank".into())
}

#[cfg(test)]
pub(crate) mod fog_tests;

#[cfg(test)]
mod tests {
    use super::*;
    use moon2510::land::Land;

    fn command(input: &str) -> Result<Command, &'static str> {
        parse_command(input, |_| None, |_, _| None)
    }

    fn duel_results(mut w: World, a: UnitId, b: UnitId) -> crate::Result<Vec<String>> {
        w.issue(Player(0), Command::Attack { unit: a, target: b })?;
        w.issue(Player(1), Command::Attack { unit: b, target: a })?;
        let mut out = Vec::new();
        w.step()?;
        results(&mut out, &w)?;
        assert!(out.is_empty());
        // Seed 1 gives both vehicles a lethal fourth shot on tick 16.
        for _ in 1..16 {
            w.step()?;
        }
        results(&mut out, &w)?;
        let text = String::from_utf8(out)?;
        let mut lines = text
            .lines()
            .map(|line| line.split_whitespace().collect::<Vec<_>>().join(" "));
        assert_eq!(lines.next().as_deref(), Some("Skirmish results"));
        assert_eq!(
            lines.next().as_deref(),
            Some("Slot Team Result Vehicles Buildings Queued Ore Net gifts Net spent Credits")
        );
        Ok(lines.collect())
    }

    #[test]
    fn results_hide_live_balances_and_include_eliminated_winning_teammates() -> crate::Result<()> {
        let mut w = World::new(Land::flat(16, 16)?, 1);
        let a = w.spawn(Player(0), Pos { x: 1, y: 1 })?;
        let b = w.spawn(Player(1), Pos { x: 2, y: 2 })?;
        let factory = w.spawn_factory(Player(2), Pos { x: 12, y: 12 })?;
        w.spawn(Player(2), Pos { x: 12, y: 13 })?;
        let game = crate::Session::new(w, 3)?
            .with_teams(&[15, 3, 15])?
            .with_fog()?;
        let mut w = game.world().clone();
        w.issue(
            Player(0),
            Command::Give {
                to: Player(2),
                amount: 25,
            },
        )?;
        w.issue(Player(2), Command::Produce { unit: factory })?;
        assert_eq!(
            duel_results(w, a, b)?,
            [
                "P0 T15 Win 0 0 0 0 -25 0 475",
                "P1 T3 Loss 0 0 0 0 +0 0 500",
                "P2 T15 Win 1 1 1 0 +25 100 425",
            ]
        );
        Ok(())
    }

    #[test]
    fn results_show_a_draw_without_teams_after_mutual_destruction() -> crate::Result<()> {
        let mut w = World::new(Land::flat(16, 16)?, 1);
        let a = w.spawn(Player(0), Pos { x: 1, y: 1 })?;
        let b = w.spawn(Player(1), Pos { x: 2, y: 2 })?;
        assert_eq!(
            duel_results(w, a, b)?,
            ["P0 - Draw 0 0 0 0 +0 0 500", "P1 - Draw 0 0 0 0 +0 0 500"]
        );
        Ok(())
    }

    #[test]
    fn heat_is_private_and_hidden_until_the_unit_heats_up() {
        let world = World::new(Land::arena(), 12);
        let owner = Player(1);
        assert_eq!(thermal_line(&world, owner, owner, None), None);
        assert_eq!(thermal_line(&world, owner, owner, Some((0, 500))), None);
        assert_eq!(
            thermal_line(&world, owner, Player(0), Some((500, 500))),
            None
        );
        assert_eq!(
            thermal_line(&world, owner, owner, Some((1, 500))).as_deref(),
            Some("HEAT 1/500  FLOOR 0")
        );
        assert_eq!(
            thermal_line(&world, owner, owner, Some((500, 500))).as_deref(),
            Some("HEAT 500/500  FLOOR 0")
        );
    }

    #[test]
    fn heat_floor_tracks_the_current_weather_and_hull_limit() {
        // Flat LND3 with the seventh stock terrain set.
        let mut bytes = b"LD\0\x03".to_vec();
        for n in [16u32, 16, 0, 0, 6] {
            bytes.extend(n.to_le_bytes());
        }
        bytes.extend(b"teren7");
        bytes.resize(bytes.len() + 7 * 16 * 16 + 4, 0);
        let mut world = World::new(Land::parse(&bytes, None).unwrap(), 12);
        let owner = Player(1);
        let reading = |w: &World, limit| thermal_line(w, owner, owner, Some((145, limit))).unwrap();
        assert_eq!(reading(&world, 345), "HEAT 145/345  FLOOR 145");
        assert_eq!(reading(&world, 200), "HEAT 145/200  FLOOR 84");
        assert_eq!(
            thermal_line(&world, owner, Player(0), Some((145, 345))),
            None
        );
        world.spawn(owner, Pos { x: 1, y: 1 }).unwrap();
        world.spawn(Player(0), Pos { x: 12, y: 12 }).unwrap();
        for _ in 0..(184 - 96) * 64 {
            world.step().unwrap();
        }
        assert_eq!(reading(&world, 345), "HEAT 145/345  FLOOR 139");
    }

    #[test]
    fn electronics_readout_is_private_and_resumes_at_equality() {
        let owner = Player(1);
        assert_eq!(electronics_line(owner, Player(0), (1024, 69), true), None);
        assert_eq!(electronics_line(owner, owner, (0, 69), false), None);
        let label =
            |damage, permanent| electronics_line(owner, owner, (damage, 69), permanent).unwrap();
        assert_eq!(
            label(70, false),
            "ELECTRONIC DAMAGE 70   DISABLED ABOVE 69   FROZEN 1T   -1/TICK"
        );
        assert_eq!(
            label(69, false),
            "ELECTRONIC DAMAGE 69   DISABLED ABOVE 69   ONLINE   -1/TICK"
        );
        assert!(label(1024, false).ends_with("SATURATED   FROZEN 955T   -1/TICK"));
        assert!(label(1024, true).ends_with("SATURATED   FROZEN   NO RECOVERY"));
    }

    #[test]
    fn mine_shows_both_powered_phases_and_ready_loads_during_blackouts() {
        assert_eq!(mine_line(0, 0, true), "DIG 0/160");
        assert_eq!(mine_line(159, 0, false), "DIG 159/160  NO POWER");
        assert_eq!(mine_line(160, 3, true), "LIFT 0/32");
        assert_eq!(mine_line(191, 3, false), "LIFT 31/32  NO POWER");
        assert_eq!(mine_line(192, 3, false), "3 ORE READY");
        assert_eq!(mine_line(192, 8, true), "8 ORE READY");
    }

    #[test]
    fn carrier_transfers_switch_from_cancellable_to_retracting_at_the_handoff() {
        for (kind, name, action, handoff) in [
            (Building::Mine, "MINE", "PICKUP", 26),
            (Building::Refinery, "REFINERY", "DELIVERY", 25),
        ] {
            for elapsed in [0, handoff - 1] {
                let left = handoff - elapsed;
                assert_eq!(
                    transfer_line(kind, 72, elapsed),
                    Some(format!(
                        "{name} #72  {action} IN {left}T  ARM {elapsed}/50  REDIRECT CANCELS"
                    ))
                );
            }
            for elapsed in [handoff, 49] {
                let next = 51 - elapsed;
                assert_eq!(
                    transfer_line(kind, 72, elapsed),
                    Some(format!(
                        "{name} #72  RETRACT {elapsed}/50  NEXT ACTION IN {next}T"
                    ))
                );
            }
            assert_eq!(transfer_line(kind, 72, 50), None);
        }
        assert_eq!(transfer_line(Building::Factory, 72, 0), None);
    }

    #[test]
    fn refinery_progress_counts_active_load_and_distinguishes_closing_from_payment() {
        assert_eq!(
            refinery_line(None, Some((2, 0)), true),
            "REFINERY  2 LOADS  SELL 0/50  +5 CR/T"
        );
        assert_eq!(
            refinery_line(None, Some((1, 49)), false),
            "REFINERY  1 LOAD  SELL 49/50  PAUSED - NO POWER"
        );
        assert_eq!(
            refinery_line(None, Some((1, 50)), true),
            "REFINERY  1 LOAD  SELL 50/50  CLOSING 1T"
        );
        assert!(refinery_line(None, Some((1, 50)), false).contains("PAUSED"));
    }

    #[test]
    fn unloading_is_separate_from_sales_and_both_pause_without_power() {
        assert_eq!(refinery_line(None, None, true), "REFINERY  IDLE");
        assert_eq!(refinery_line(None, None, false), "REFINERY  NO POWER");
        assert_eq!(refinery_line(Some(0), None, true), "REFINERY  UNLOAD 0/32");
        assert_eq!(
            refinery_line(Some(31), None, false),
            "REFINERY  UNLOAD 31/32  PAUSED - NO POWER"
        );
        assert_eq!(
            refinery_line(Some(31), Some((1, 15)), true),
            "REFINERY  UNLOAD 31/32  1 LOAD  SELL 15/50  +5 CR/T"
        );
        assert_eq!(
            refinery_line(Some(31), Some((1, 15)), false),
            "REFINERY  UNLOAD 31/32  1 LOAD  SELL 15/50  PAUSED - NO POWER"
        );
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_aa_reload_is_private_even_when_the_gun_is_visible() -> crate::Result<()> {
        use moon2510::turns::{Host, MachineId, OrderSource};
        let dir = std::path::PathBuf::from(std::env::var_os("MOON_WD").unwrap());
        let data = crate::Archive::open(&dir)?;
        let (mut game, plane, _) = aircraft_stack(&data, false)?;
        let aa = game
            .world()
            .units()
            .find(|u| {
                u.player() == Player(0) && u.anti_air_damage().is_some() && !u.can_attack_ground()
            })
            .ok_or("no dedicated air defense")?;
        let (to, id) = (aa.pos(), aa.id());
        let w = game.world();
        let side = aa.player();
        let ground = w
            .units()
            .find(|u| u.player() == side && u.can_attack_ground() && u.anti_air_damage().is_none())
            .unwrap()
            .id();
        let tank = w
            .visible_unit_at(side, w.unit(plane).unwrap().pos())
            .unwrap()
            .id();
        let attack = |unit: UnitId, target: UnitId| {
            commands(w, side, &format!("attack {} {}", unit.get(), target.get()))
        };
        assert!(attack(id, tank).unwrap_err().contains("ground target"));
        assert!(
            attack(ground, plane)
                .unwrap_err()
                .contains("airborne target")
        );
        assert!(attack(id, plane).is_ok());
        assert!(attack(ground, tank).is_ok());
        let mut host = Host::resume(game.next_turn(), game.next_sequences())?;
        for (slot, cmd) in [
            (1, Command::Move { unit: plane, to }),
            (
                0,
                Command::Attack {
                    unit: id,
                    target: plane,
                },
            ),
        ] {
            let mut source =
                OrderSource::new(MachineId(slot), game.next_sequences()[usize::from(slot)])?;
            host.submit(source.issue(cmd)?)?;
        }
        for _ in 0..250 {
            game.advance(host.seal()?)?;
            let w = game.world();
            let gun = w.unit(id).ok_or("gun lost")?;
            if let Some(ticks @ 1..) = gun.anti_air_reload() {
                assert_eq!(gun.reload_ticks(), 0);
                let hold = gun.fire_check_ticks();
                assert!(hold > 0);
                for player in [Player(0), Player(1)] {
                    let mut out = Vec::new();
                    draw_on(w, player, Layer::Surface, Some(gun.pos()), &mut out)?;
                    let text = String::from_utf8(out)?;
                    assert!(text.contains("AA ONLY"));
                    assert_eq!(
                        text.contains(&format!("AIM HOLD {hold}T")),
                        player == gun.player()
                    );
                    assert_eq!(
                        text.contains(&format!("AA RELOAD {ticks}T")),
                        player == gun.player()
                    );
                }
                return Ok(());
            }
        }
        Err("air defense never fired".into())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_aa_independent_and_shared_mounts_are_distinct() -> crate::Result<()> {
        let dir = std::path::PathBuf::from(std::env::var_os("MOON_WD").unwrap());
        let data = crate::Archive::open(&dir)?;
        let (mission, land) = data.mission("!ds_lcmission10")?;
        let game = crate::Deployment::read(land, &mission, &data.parameters()?, 12)?.start(2)?;
        let w = game.world();
        for player in [Player(0), Player(1)] {
            let mut out = Vec::new();
            draw(w, player, &mut out)?;
            let text = String::from_utf8(out)?;
            assert!(text.contains("DUAL  AIR"));
            assert!(text.contains("SEPARATE AA"));
            assert!(text.contains("AA ONLY"));
            assert_eq!(text.contains("AA AMMO 100/100"), player == Player(0));
        }
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_air_and_ground_share_a_terminal_cell_only_in_sight() -> crate::Result<()> {
        let path = std::path::PathBuf::from(std::env::var_os("MOON_WD").unwrap());
        let data = crate::Archive::open(&path)?;
        let (game, plane, tank) = aircraft_stack(&data, true)?;
        let w = game.world();
        let owner = w.unit(plane).unwrap().player();
        let at = w.unit(tank).unwrap().pos();
        let symbol = char::from(b'a' + owner.0);
        let cell = format!("{symbol}{}^{symbol}{}", tank.get(), plane.get());
        let mut out = Vec::new();
        draw_on(w, owner, Layer::Surface, Some(at), &mut out)?;
        let text = String::from_utf8(out)?;
        assert!(text.contains(&cell) && text.contains("FLYING ALT 8/8"));
        assert!(text.contains("DUAL") && text.contains("UNARMED"));
        let mut hidden = Vec::new();
        draw_on(
            w,
            Player(1 - owner.0),
            Layer::Surface,
            Some(at),
            &mut hidden,
        )?;
        let other = String::from_utf8(hidden)?;
        let enemy = Player(1 - owner.0);
        let ground = w
            .units()
            .find(|u| u.player() == enemy && u.can_attack_ground())
            .unwrap();
        for target in [tank, plane] {
            let order = format!("attack {} {}", ground.id().get(), target.get());
            assert!(
                commands(w, enemy, &order)
                    .unwrap_err()
                    .contains("target not visible")
            );
        }
        assert!(!other.contains(&cell) && !other.contains("FLYING ALT"));
        assert!(other.contains("AA ONLY"));
        assert!(other.contains("Unarmed vehicle, cargo 0"));
        assert!(
            !other
                .lines()
                .any(|line| line.contains("AA ONLY") && line.contains("Unarmed"))
        );
        Ok(())
    }

    #[test]
    fn orbital_orders_have_no_builder_id() {
        let at = Pos { x: 7, y: 2 };
        for building in Orbital::ALL {
            assert_eq!(
                command(&format!("orbit {} 7 2", orbital_name(building))),
                Ok(Command::Orbit { building, at })
            );
        }
        assert!(command("orbit panel 1 2 3").is_err());
        assert!(command("orbit plant 1 2").is_err());
    }

    #[test]
    fn courier_order_requires_one_positive_base_id() {
        let unit = UnitId::new(9).unwrap();
        assert_eq!(command("courier 9"), Ok(Command::ProduceCourier { unit }));
        assert_eq!(command("build 9"), Ok(Command::Produce { unit }));
        for input in ["courier", "courier 0", "courier -1", "courier 9 9"] {
            assert!(command(input).is_err(), "{input}");
        }
    }

    #[test]
    fn deployed_ships_show_armament_instead_of_vehicle_cargo() -> crate::Result<()> {
        let game = ship_fixture()?;
        assert_eq!(game.world().units().count(), 4);
        assert!(game.world().units().all(Unit::is_ship));
        let mut out = Vec::new();
        draw(game.world(), Player(0), &mut out)?;
        let rows = String::from_utf8(out)?;
        assert_eq!(rows.matches("Armed ship").count(), 2);
        assert_eq!(rows.matches("Unarmed ship").count(), 2);
        assert!(!rows.contains("cargo"));
        assert!(!rows.contains("REPAIR"));
        assert!(!rows.contains("LINKED GUNS"));
        Ok(())
    }

    #[test]
    fn rank_and_kills_are_private_even_with_all_tanks_visible() -> crate::Result<()> {
        let (game, id) = promoted_tank()?;
        let world = game.world();
        let owner = world.unit(id).unwrap().player();
        assert!(teammate(world, owner, Player(1)));
        assert!(world.hostile(owner, Player(2)));
        let number = id.get().to_string();
        for viewer in [owner, Player(1), Player(2)] {
            let rows = roster(world, viewer)?;
            let row = rows
                .lines()
                .find(|row| row.split_whitespace().next() == Some(number.as_str()))
                .unwrap();
            assert_eq!(row.contains("R1 KILLS 1"), viewer == owner, "{row}");
            assert_eq!(rows.matches("KILLS").count(), usize::from(viewer == owner));
        }
        Ok(())
    }

    #[test]
    fn self_repair_and_linked_guns_are_private_even_with_all_ships_visible() -> crate::Result<()> {
        let game = repair_fleet()?;
        let world = game.world();
        assert!(teammate(world, Player(0), Player(1)));
        assert!(world.hostile(Player(0), Player(2)));
        for viewer in [Player(0), Player(1), Player(2)] {
            let mut out = Vec::new();
            draw(world, viewer, &mut out)?;
            let text = String::from_utf8(out)?;
            let rows: Vec<_> = text.lines().filter(|s| s.contains(" ship")).collect();
            assert_eq!(rows.len(), 6);
            let side = format!("P{}", viewer.0);
            for row in rows {
                let own = row.split_whitespace().nth(1) == Some(side.as_str());
                assert_eq!(row.contains("REPAIR +3/16T"), own, "{row}");
                assert_eq!(
                    row.contains("3 LINKED GUNS"),
                    own && row.ends_with("Armed ship"),
                    "{row}"
                );
            }
        }
        Ok(())
    }

    #[test]
    fn shaft_order_is_distinct_from_gate_crossing() {
        let unit = UnitId::new(7).unwrap();
        let at = Pos { x: 11, y: 4 };
        assert_eq!(command("shaft 7 11 4"), Ok(Command::Shaft { unit, at }));
        assert_eq!(command("enter 7 11 4"), Ok(Command::Enter { unit, to: at }));
    }

    #[test]
    fn enter_requires_a_known_tile_on_the_departure_layer() -> crate::Result<()> {
        let mut w = tunnel_fixture();
        let owner = Player(1);
        let unit = UnitId::new(3).unwrap();
        let to = Pos { x: 6, y: 6 };
        // The player can see the underground exit, but the surface scout
        // cannot use preflight to locate it from across the map.
        w.spawn_tunnel(owner, to)?;
        assert!(w.visible_on(owner, Layer::Tunnel, to));
        assert!(!w.explored(owner, to));
        let before = w.snapshot();
        for line in ["stop 3, enter 3 6 6", "stop 3, enter 3 7 6"] {
            assert_eq!(
                commands(&w, owner, line).unwrap_err(),
                "Command 2, scout this tile on this layer first"
            );
        }
        assert_eq!(w.snapshot(), before);
        for x in [12, 28] {
            w.issue(
                owner,
                Command::Move {
                    unit,
                    to: Pos { x, y: 6 },
                },
            )?;
            for _ in 0..16 {
                w.step()?;
            }
            assert_eq!(w.unit(unit).unwrap().pos().x, x);
            assert_eq!(w.visible(owner, to), x == 12);
            assert!(w.explored(owner, to));
            assert_eq!(
                commands(&w, owner, "enter 3 6 6").unwrap(),
                [Command::Enter { unit, to }]
            );
            assert!(commands(&w, owner, "enter 3 7 6").is_err());
        }
        Ok(())
    }

    #[test]
    fn layer_switch_is_local_and_scopes_orders_and_visibility() {
        let w = tunnel_fixture();
        let input = &b"layer\nenter 1 6 6\nenter 2 6 6\n"[..];
        let mut out = Vec::new();
        let orders = read_turn(&w, Player(0), input, &mut out).unwrap().unwrap();
        assert_eq!(
            orders,
            [Command::Enter {
                unit: UnitId::new(2).unwrap(),
                to: Pos { x: 6, y: 6 }
            }]
        );
        let text = String::from_utf8(out).unwrap();
        let (above, below) = text.split_once("Tunnel   G gate").unwrap();
        assert!(above.contains("a1") && !above.contains("a2"));
        assert!(below.contains("a2") && !below.contains("a1"));
        assert!(below.contains("unknown player unit"));
        assert!(!text.contains("b3"));
        assert_eq!(w.tick(), 0);
    }

    fn game() -> World {
        let mut w = World::new(Land::flat(16, 16).unwrap(), 1);
        w.spawn(Player(0), Pos { x: 3, y: 4 }).unwrap();
        w.spawn_factory(Player(0), Pos { x: 2, y: 4 }).unwrap();
        w.spawn(Player(1), Pos { x: 8, y: 4 }).unwrap();
        w
    }

    #[test]
    fn power_requires_a_completed_building_in_a_builder_skirmish() -> crate::Result<()> {
        let owner = Player(0);
        for invalid in [
            "power",
            "power off",
            "power 0 on",
            "power 1 yes",
            "power 1 on now",
        ] {
            assert!(command(invalid).is_err(), "{invalid}");
        }
        let arena = game();
        assert!(commands(&arena, owner, "power 2 off").is_err());
        let mut w = moon2510::skirmish::builders(2, 12)?.world().clone();
        w.issue(owner, command("plant 1 10 9").unwrap())?;
        for world in [&arena, &w] {
            let mut out = Vec::new();
            read_turn(world, owner, &b"\n"[..], &mut out)?;
            let text = String::from_utf8(out)?;
            assert!(!text.contains("power UNIT") && !text.contains("Power switch"));
        }
        assert!(
            commands(&w, owner, "power 1 off")
                .unwrap_err()
                .contains("completed building")
        );
        assert!(commands(&w, owner, "power 3 off").is_err());
        Ok(())
    }

    fn builder_grid() -> crate::Result<World> {
        let game = moon2510::skirmish::builders(3, 12)?
            .with_teams(&[0, 0, 1])?
            .with_fog()?;
        let mut w = game.world().clone();
        let owner = Player(0);
        for (order, kind) in [
            ("plant 1 10 9", Building::PowerPlant),
            ("factory 1 9 10", Building::Factory),
        ] {
            w.issue(owner, command(order).unwrap())?;
            for _ in 0..w.construction_ticks(kind).unwrap() {
                w.step()?;
            }
        }
        Ok(w)
    }

    fn roster(world: &World, player: Player) -> crate::Result<String> {
        let mut out = Vec::new();
        draw(world, player, &mut out)?;
        let view = String::from_utf8(out)?;
        Ok(view.split_once("Shield  Unit\n").unwrap().1.to_owned())
    }

    #[test]
    fn visible_mine_does_not_report_ore_beyond_sight() -> crate::Result<()> {
        let mut w = builder_grid()?;
        let owner = Player(0);
        let enemy = Player(2);
        let mine = Pos { x: 10, y: 10 };
        // A scout two vision cells north can see the mine but neither
        // deposit in the neighboring cells to its east and south.
        w.issue(enemy, command("move 3 9 1").unwrap())?;
        w.issue(owner, command("mine 1 10 10").unwrap())?;
        for _ in 0..80 {
            w.step()?;
        }
        let ore = w.mine_deposit(mine).unwrap();
        assert!(w.visible(enemy, mine) && !w.visible(enemy, ore));
        let barren = World::restore(Land::flat(64, 64)?, &w.snapshot())?;
        assert_eq!(barren.mine_deposit(mine), None);
        let seen = roster(&w, enemy)?;
        assert!(seen.lines().any(|line| line.ends_with("  Mine")));
        assert_eq!(seen, roster(&barren, enemy)?);
        assert!(!roster(&w, Player(1))?.contains("visible ore at"));
        assert!(roster(&w, owner)?.contains(&format!("Mine, visible ore at {},{}", ore.x, ore.y)));
        assert!(roster(&barren, owner)?.contains("Mine, no ore in sight"));
        Ok(())
    }

    #[test]
    fn shared_sight_hides_both_queues_outages_and_carrier_loads() -> crate::Result<()> {
        let mut w = builder_grid()?;
        let owner = Player(0);
        let ally = Player(1);
        let mine = Pos { x: 10, y: 10 };
        for (building, at) in [
            (Building::Base, Pos { x: 10, y: 8 }),
            (Building::Mine, mine),
            (Building::Refinery, Pos { x: 8, y: 9 }),
        ] {
            w.issue(
                owner,
                Command::Construct {
                    unit: UnitId::new(1).unwrap(),
                    building,
                    at,
                },
            )?;
            for _ in 0..w.construction_ticks(building).unwrap() {
                w.step()?;
            }
        }
        let base = w.unit_at(Pos { x: 10, y: 8 }).unwrap().id();
        let before = roster(&w, ally)?;
        assert!(before.lines().any(|line| line.ends_with("  Factory")));
        assert!(before.lines().any(|line| line.ends_with("  Base")));
        w.issue(owner, Command::Produce { unit: base })?;
        w.issue(owner, command("build 5").unwrap())?;
        assert_eq!(roster(&w, ally)?, before);
        let own = roster(&w, owner)?;
        assert!(own.contains("Factory building, 1 queued"));
        assert!(own.contains("Base powered, 1 carriers queued"));
        w.issue(owner, command("power 4 off").unwrap())?;
        assert_eq!(roster(&w, ally)?, before);
        assert!(roster(&w, owner)?.contains("Factory without power"));
        w.issue(owner, command("power 4 on").unwrap())?;
        for _ in 0..w.vehicle_ticks(base) {
            w.step()?;
        }
        let unit = w.units().find(|u| u.is_carrier()).unwrap().id();
        let to = Pos { x: 11, y: 9 };
        w.issue(owner, Command::Move { unit, to })?;
        for _ in 0..5 {
            w.step()?;
        }
        assert_eq!(w.unit(unit).unwrap().pos(), to);
        let mut empty = w.clone();
        empty.step()?;
        w.issue(owner, Command::Harvest { unit, at: mine })?;
        w.step()?;
        assert!(w.unit(unit).unwrap().cargo() > 0);
        assert_ne!(roster(&w, owner)?, roster(&empty, owner)?);
        let seen = roster(&w, ally)?;
        assert!(seen.lines().any(|line| line.ends_with("  Carrier")));
        assert_eq!(seen, roster(&empty, ally)?);
        Ok(())
    }

    #[test]
    fn sell_preview_checks_busy_queues_and_unsell_reopens_production() -> crate::Result<()> {
        let owner = Player(0);
        for invalid in ["sell", "unsell", "sell 0", "sell 1 on", "unsell 1 2"] {
            assert!(command(invalid).is_err(), "{invalid}");
        }
        let arena = game();
        assert!(commands(&arena, owner, "sell 2").is_err());
        let mut out = Vec::new();
        read_turn(&arena, owner, &b"\n"[..], &mut out)?;
        let text = String::from_utf8(out)?;
        assert!(!text.contains("sell UNIT") && !text.contains("Sale value"));

        let mut w = builder_grid()?;
        let factory = UnitId::new(5).unwrap();
        assert!(commands(&w, owner, "sell 1").is_err());
        let before = w.snapshot();
        for input in ["build 5, sell 5", "repeat 5 on, sell 5"] {
            assert!(
                commands(&w, owner, input)
                    .unwrap_err()
                    .contains("empty the queue")
            );
        }
        for input in ["sell 5, build 5", "sell 5, repeat 5 on"] {
            assert!(commands(&w, owner, input).unwrap_err().contains("unsell 5"));
        }
        let orders = commands(&w, owner, "build 5, cancel 5, sell 5").unwrap();
        assert_eq!(
            orders[2],
            Command::Sell {
                unit: factory,
                enabled: true
            }
        );
        assert_eq!(w.snapshot(), before);
        for order in orders {
            w.issue(owner, order)?;
        }
        assert_eq!(w.unit(factory).unwrap().sale_ticks(), Some(100));
        w.step()?;
        let orders = commands(&w, owner, "unsell 5, build 5").unwrap();
        assert_eq!(
            orders[0],
            Command::Sell {
                unit: factory,
                enabled: false
            }
        );
        for order in orders {
            w.issue(owner, order)?;
        }
        assert_eq!(w.unit(factory).unwrap().sale_ticks(), None);
        assert_eq!(
            w.unit(factory).unwrap().production(),
            Some((1, w.vehicle_ticks(factory)))
        );
        Ok(())
    }

    #[test]
    fn sale_price_and_countdown_are_private_until_payment() -> crate::Result<()> {
        let mut w = builder_grid()?;
        let owner = Player(0);
        let plant = UnitId::new(4).unwrap();
        let credits = w.credits(owner);
        let mut out = Vec::new();
        let orders = read_turn(&w, owner, &b"sell 4\n"[..], &mut out)?.unwrap();
        let text = String::from_utf8(out)?;
        assert!(text.contains("sell UNIT removes") && text.contains("unsell UNIT"));
        assert!(text.contains("Sale value 50 credits"));
        w.issue(owner, orders[0])?;
        for _ in 0..99 {
            w.step()?;
        }
        assert_eq!(w.credits(owner), credits);
        assert_eq!(w.unit(plant).unwrap().sale_ticks(), Some(1));
        for viewer in [owner, Player(1), Player(2)] {
            let mut out = Vec::new();
            read_turn(&w, viewer, &b"\n"[..], &mut out)?;
            let text = String::from_utf8(out)?;
            assert_eq!(text.contains("Power plant"), viewer != Player(2));
            assert_eq!(
                text.contains("Selling for 50 credits in 1 tick"),
                viewer == owner
            );
            assert_eq!(text.contains("Sale value 100 credits"), viewer == owner);
            assert_eq!(text.contains("unsell UNIT"), viewer == owner);
            if viewer != owner {
                for action in ["sell", "unsell"] {
                    assert_eq!(
                        commands(&w, viewer, &format!("{action} 4")).unwrap_err(),
                        commands(&w, viewer, &format!("{action} 99")).unwrap_err()
                    );
                }
            }
        }
        w.step()?;
        assert!(w.unit(plant).is_none());
        assert_eq!(w.credits(owner), credits + 50);
        Ok(())
    }

    #[test]
    fn power_preview_respects_order_and_only_the_owner_sees_the_switch() -> crate::Result<()> {
        let mut w = builder_grid()?;
        let owner = Player(0);
        let plant = UnitId::new(4).unwrap();
        let factory = UnitId::new(5).unwrap();
        assert!(w.powered(factory));
        let before = w.snapshot();
        let mut out = Vec::new();
        let input = b"power 4 off, build 5\npower 4 off\n";
        let orders = read_turn(&w, owner, &input[..], &mut out)?.unwrap();
        let text = String::from_utf8(out)?;
        assert!(text.contains("Command 2, production requires power"));
        assert!(text.contains("power UNIT on") && text.contains("power UNIT off"));
        assert_eq!(
            orders,
            [Command::Power {
                unit: plant,
                enabled: false
            }]
        );
        assert_eq!(w.snapshot(), before);
        w.issue(owner, orders[0])?;
        assert!(w.power_enabled(factory) && !w.powered(factory));

        for viewer in [owner, Player(1), Player(2)] {
            let mut out = Vec::new();
            read_turn(&w, viewer, &b"\n"[..], &mut out)?;
            let text = String::from_utf8(out)?;
            assert_eq!(text.contains("Power plant"), viewer != Player(2));
            assert_eq!(text.contains("Power switch off"), viewer == owner);
            assert_eq!(text.contains("Power switch on, no supply"), viewer == owner);
            assert_eq!(text.contains("power UNIT on"), viewer == owner);
            if viewer != owner {
                assert_eq!(
                    commands(&w, viewer, "power 4 on").unwrap_err(),
                    commands(&w, viewer, "power 99 on").unwrap_err()
                );
            }
        }
        // Reconnect the grid, buy a vehicle, then switch only the factory off.
        let orders = commands(&w, owner, "power 4 on, build 5, power 5 off").unwrap();
        assert_eq!(
            orders[0],
            Command::Power {
                unit: plant,
                enabled: true
            }
        );
        for order in orders {
            w.issue(owner, order)?;
        }
        assert!(w.powered(plant));
        assert!(!w.power_enabled(factory));
        w.step()?;
        let ticks = w.vehicle_ticks(factory);
        assert_eq!(w.unit(factory).unwrap().production(), Some((1, ticks)));
        w.issue(owner, command("power 5 on").unwrap())?;
        w.step()?;
        assert_eq!(w.unit(factory).unwrap().production(), Some((1, ticks - 1)));
        Ok(())
    }

    #[test]
    fn production_pause_stops_all_queues_but_accepts_manual_orders() -> crate::Result<()> {
        let mut w = game();
        let owner = Player(0);
        let manual = UnitId::new(2).unwrap();
        let repeat = w.spawn_factory(owner, Pos { x: 1, y: 10 })?;
        w.enable_fog()?;
        let credits = w.credits(owner);
        let ticks = w.vehicle_ticks(manual);
        for invalid in [
            "production",
            "production off",
            "production 2 pause",
            "production resume 2",
        ] {
            assert!(commands(&w, owner, invalid).is_err(), "{invalid}");
        }
        let mut out = Vec::new();
        let line = format!(
            "production pause, repeat {} on, build 2, build 2, cancel 2\n",
            repeat.get()
        );
        let orders = read_turn(&w, owner, line.as_bytes(), &mut out)?.unwrap();
        let text = String::from_utf8(out)?;
        assert!(text.contains("production pause") && text.contains("production resume"));
        assert!(!text.contains("PAUSED"));
        assert_eq!(orders[0], Command::PauseProduction { paused: true });
        assert!(!w.production_paused(owner));
        assert_eq!(w.credits(owner), credits);
        for order in orders {
            w.issue(owner, order)?;
        }
        w.step()?;
        assert!(w.production_paused(owner));
        assert!(w.repeat_production(repeat));
        assert_eq!(w.credits(owner), credits - w.vehicle_cost(manual));
        assert_eq!(w.unit(manual).unwrap().production(), Some((1, ticks)));
        assert_eq!(w.unit(repeat).unwrap().production(), Some((0, 0)));

        let mut out = Vec::new();
        let orders = read_turn(&w, owner, &b"production resume\n"[..], &mut out)?.unwrap();
        let text = String::from_utf8(out)?;
        assert!(text.contains("Production PAUSED") && !text.contains("Factory building"));
        assert_eq!(orders, [Command::PauseProduction { paused: false }]);
        w.issue(owner, orders[0])?;
        w.step()?;
        assert!(!w.production_paused(owner));
        for id in [manual, repeat] {
            assert_eq!(w.unit(id).unwrap().production(), Some((1, ticks - 1)));
        }
        Ok(())
    }

    #[test]
    fn production_pause_holds_a_ready_vehicle_when_the_exit_opens() -> crate::Result<()> {
        let mut w = game();
        let owner = Player(0);
        let factory = w.spawn_factory(owner, Pos { x: 0, y: 0 })?;
        let exit = Pos { x: 1, y: 0 };
        let blocker = w.spawn(owner, exit)?;
        w.spawn(owner, Pos { x: 0, y: 1 })?;
        w.spawn(owner, Pos { x: 1, y: 1 })?;
        w.issue(owner, Command::Produce { unit: factory })?;
        for _ in 0..w.vehicle_ticks(factory) {
            w.step()?;
        }
        assert_eq!(w.unit(factory).unwrap().production(), Some((1, 0)));
        let line = format!("production pause, move {} 2 0", blocker.get());
        for order in commands(&w, owner, &line).unwrap() {
            w.issue(owner, order)?;
        }
        w.step()?;
        assert!(w.unit_at(exit).is_none());
        assert_eq!(w.unit(factory).unwrap().production(), Some((1, 0)));
        w.issue(owner, command("production resume").unwrap())?;
        w.step()?;
        assert_eq!(w.unit_at(exit).unwrap().player(), owner);
        assert_eq!(w.unit(factory).unwrap().production(), Some((0, 0)));
        Ok(())
    }

    #[test]
    fn production_pause_is_private_even_with_shared_sight_and_no_factory() -> crate::Result<()> {
        let mut w = team_fixture()?.world().clone();
        let owner = Player(0);
        let orders = commands(&w, owner, "production pause").unwrap();
        w.issue(owner, orders[0])?;
        for viewer in [owner, Player(1), Player(2)] {
            let mut out = Vec::new();
            read_turn(&w, viewer, &b"\n"[..], &mut out)?;
            let text = String::from_utf8(out)?;
            assert_eq!(text.contains("Production PAUSED"), viewer == owner);
            assert!(text.contains("production pause"));
        }
        Ok(())
    }

    #[test]
    fn repeat_charges_on_tick_and_respects_paid_orders() -> crate::Result<()> {
        let mut w = game();
        let owner = Player(0);
        let unit = UnitId::new(2).unwrap();
        for invalid in [
            "repeat",
            "repeat 2",
            "repeat 0 on",
            "repeat 1 on",
            "repeat 2 yes",
            "repeat 2 off now",
        ] {
            assert!(commands(&w, owner, invalid).is_err(), "{invalid}");
        }
        let credits = w.credits(owner);
        let mut out = Vec::new();
        let orders = read_turn(&w, owner, &b"repeat 2 on\n"[..], &mut out)?.unwrap();
        let text = String::from_utf8(out)?;
        assert!(text.contains("Repeat off") && text.contains("repeat UNIT off"));
        assert_eq!(
            orders,
            [Command::RepeatProduction {
                unit,
                enabled: true
            }]
        );
        assert!(!w.repeat_production(unit));
        w.issue(owner, orders[0])?;
        assert!(w.repeat_production(unit));
        assert_eq!(w.credits(owner), credits);
        assert_eq!(w.unit(unit).unwrap().production(), Some((0, 0)));

        w.step()?;
        let paid = w.unit(unit).unwrap().production();
        assert_eq!(paid.unwrap().0, 1);
        w.issue(owner, command("repeat 2 off").unwrap())?;
        assert!(!w.repeat_production(unit));
        assert_eq!(w.unit(unit).unwrap().production(), paid);
        assert_eq!(w.credits(owner), credits - w.vehicle_cost(unit));

        for order in commands(&w, owner, "repeat 2 on, cancel 2").unwrap() {
            w.issue(owner, order)?;
        }
        assert!(!w.repeat_production(unit));
        w.step()?;
        assert_eq!(w.credits(owner), credits);
        assert_eq!(w.unit(unit).unwrap().production(), Some((0, 0)));
        Ok(())
    }

    #[test]
    fn abort_releases_the_site_for_a_move_in_the_same_turn() -> crate::Result<()> {
        let mut w = moon2510::skirmish::builders(2, 12)?.world().clone();
        let owner = Player(0);
        let unit = UnitId::new(1).unwrap();
        let at = Pos { x: 10, y: 9 };
        for invalid in ["abort", "abort 0", "abort 1", "abort 1 2", "abort 99"] {
            assert!(commands(&w, owner, invalid).is_err(), "{invalid}");
        }
        let before = w.snapshot();
        let credits = w.credits(owner);
        let mut out = Vec::new();
        let input = b"plant 1 10 9, abort 1, abort 1\nplant 1 10 9, abort 1, move 1 10 9\n";
        let orders = read_turn(&w, owner, &input[..], &mut out)?.unwrap();
        assert!(
            String::from_utf8(out)?.contains("Command 3, builder 1 has no unfinished building")
        );
        assert_eq!(w.snapshot(), before);
        assert_eq!(
            orders,
            [
                Command::Construct {
                    unit,
                    building: Building::PowerPlant,
                    at
                },
                Command::CancelConstruction { unit },
                Command::Move { unit, to: at },
            ]
        );
        for order in orders {
            w.issue(owner, order)?;
        }
        assert_eq!(w.credits(owner), credits);
        assert_eq!(w.construction_refund(unit), None);
        w.step()?;
        assert_eq!(w.unit(unit).unwrap().pos(), at);
        Ok(())
    }

    #[test]
    fn only_the_builder_owner_sees_and_can_claim_the_unfinished_site_refund() -> crate::Result<()> {
        let game = moon2510::skirmish::builders(3, 12)?
            .with_teams(&[0, 0, 1])?
            .with_fog()?;
        let mut w = game.world().clone();
        let owner = Player(0);
        let unit = UnitId::new(1).unwrap();
        let cost = w.construction_cost(Building::PowerPlant).unwrap();
        let credits = w.credits(owner);
        w.issue(owner, command("plant 1 10 9").unwrap())?;
        w.step()?;
        assert_eq!(w.construction_refund(unit), Some(cost));
        assert_eq!(w.credits(owner), credits - cost);
        assert!(commands(&w, owner, "cancel 1").is_err());
        for viewer in [owner, Player(1), Player(2)] {
            let mut out = Vec::new();
            read_turn(&w, viewer, &b"\n"[..], &mut out)?;
            let text = String::from_utf8(out)?;
            assert_eq!(
                text.contains("Builder, PowerPlant at 10,9"),
                viewer != Player(2)
            );
            assert_eq!(text.contains("abort UNIT"), viewer == owner);
            assert_eq!(
                text.contains(&format!("abort 1 refunds {cost} credits")),
                viewer == owner
            );
            if viewer != owner {
                assert_eq!(
                    commands(&w, viewer, "abort 1").unwrap_err(),
                    commands(&w, viewer, "abort 99").unwrap_err()
                );
            }
        }
        for order in commands(&w, owner, "abort 1, plant 1 10 9").unwrap() {
            w.issue(owner, order)?;
        }
        assert_eq!(w.credits(owner), credits - cost);
        for _ in 0..w.construction_ticks(Building::PowerPlant).unwrap() {
            w.step()?;
        }
        assert!(commands(&w, owner, "abort 1").is_err());
        let mut out = Vec::new();
        read_turn(&w, owner, &b"\n"[..], &mut out)?;
        assert!(!String::from_utf8(out)?.contains("abort UNIT"));
        Ok(())
    }

    #[test]
    fn cancel_refunds_the_last_order_before_the_active_one() -> crate::Result<()> {
        let mut w = game();
        let player = Player(0);
        let unit = UnitId::new(2).unwrap();
        let credits = w.credits(player);
        for invalid in ["cancel", "cancel 0", "cancel 1", "cancel 2", "cancel 2 3"] {
            assert!(commands(&w, player, invalid).is_err(), "{invalid}");
        }
        w.issue(player, Command::Produce { unit })?;
        w.step()?;
        assert!(commands(&w, player, "abort 2").is_err());
        let active = w.unit(unit).unwrap().production();
        let before = w.snapshot();
        let mut out = Vec::new();
        let input = b"cancel 2, cancel 2\nbuild 2, cancel 2\n";
        let orders = read_turn(&w, player, &input[..], &mut out)?.unwrap();
        let text = String::from_utf8(out)?;
        assert!(text.contains("cancel UNIT") && text.contains("Command 2"));
        assert_eq!(w.snapshot(), before);
        let cancel = Command::CancelProduction { unit };
        assert_eq!(orders, [Command::Produce { unit }, cancel]);
        for order in orders {
            w.issue(player, order)?;
        }
        assert_eq!(w.unit(unit).unwrap().production(), active);
        assert_eq!(w.credits(player), credits - w.vehicle_cost(unit));
        w.issue(player, cancel)?;
        assert_eq!(w.credits(player), credits);
        assert_eq!(w.unit(unit).unwrap().production(), Some((0, 0)));
        Ok(())
    }

    #[test]
    fn only_the_owner_can_cancel_a_blocked_launch() -> crate::Result<()> {
        let mut w = game();
        let owner = Player(0);
        let other = Player(1);
        let unit = w.spawn_factory(owner, Pos { x: 0, y: 0 })?;
        for (x, y) in [(1, 0), (0, 1), (1, 1)] {
            w.spawn(owner, Pos { x, y })?;
        }
        w.enable_fog()?;
        let credits = w.credits(owner);
        w.issue(owner, Command::Produce { unit })?;
        for _ in 0..w.vehicle_ticks(unit) {
            w.step()?;
        }
        assert_eq!(w.unit(unit).unwrap().production(), Some((1, 0)));
        let line = format!("cancel {}", unit.get());
        assert_eq!(
            commands(&w, other, &line).unwrap_err(),
            commands(&w, other, "cancel 99").unwrap_err()
        );
        let mut out = Vec::new();
        read_turn(&w, other, &b"\n"[..], &mut out)?;
        assert!(!String::from_utf8(out)?.contains("cancel UNIT"));
        let orders = commands(&w, owner, &line).unwrap();
        w.issue(owner, orders[0])?;
        assert_eq!(w.credits(owner), credits);
        assert_eq!(w.unit(unit).unwrap().production(), Some((0, 0)));
        Ok(())
    }

    #[test]
    fn advance_shows_private_route_then_guard_until_stopped() -> crate::Result<()> {
        let owner = Player(0);
        let ally = Player(1);
        let enemy = Player(2);
        let mut world = World::new(Land::flat(32, 16)?, 12);
        let unit = world.spawn(owner, Pos { x: 3, y: 4 })?;
        world.spawn_factory(ally, Pos { x: 2, y: 4 })?;
        world.spawn(enemy, Pos { x: 28, y: 4 })?;
        let game = crate::Session::new(world, 3)?.with_teams(&[0, 0, 1])?;
        let mut w = game.world().clone();
        let mut out = Vec::new();
        let orders = read_turn(&w, owner, &b"advance 1 4 4\n"[..], &mut out)?.unwrap();
        assert!(String::from_utf8(out)?.contains("advance UNIT X Y"));
        let to = Pos { x: 4, y: 4 };
        assert_eq!(orders, [Command::AttackMove { unit, to }]);
        assert_eq!(w.unit(unit).unwrap().command(), None);
        w.issue(owner, orders[0])?;
        for status in ["Advance 4,4", "Guard 4,4"] {
            for viewer in [owner, ally, enemy] {
                let mut out = Vec::new();
                read_turn(&w, viewer, &b"\n"[..], &mut out)?;
                let text = String::from_utf8(out)?;
                assert_eq!(text.matches("Vehicle, cargo").count(), 2);
                assert_eq!(text.contains(status), viewer == owner);
                assert_eq!(text.contains("advance UNIT X Y"), viewer != ally);
                assert_eq!(text.contains("hold UNIT"), viewer != ally);
                assert_eq!(text.contains("patrol UNIT X Y"), viewer != ally);
                assert_eq!(text.contains("waypoint UNIT X Y"), viewer != ally);
            }
            w.step()?;
        }
        w.issue(owner, command("stop 1").unwrap())?;
        let mut out = Vec::new();
        draw(&w, owner, &mut out)?;
        assert!(!String::from_utf8(out)?.contains("Guard 4,4"));
        Ok(())
    }

    #[test]
    fn hold_guards_the_confirmed_tile_even_after_another_move() -> crate::Result<()> {
        let mut w = game();
        let owner = Player(0);
        let unit = UnitId::new(1).unwrap();
        let destination = Pos { x: 7, y: 4 };
        let moving = Command::Move {
            unit,
            to: destination,
        };
        w.issue(owner, moving)?;
        w.step()?;
        let at = w.unit(unit).unwrap().pos();
        assert_ne!(at, destination);
        let mut out = Vec::new();
        let input = b"move 1 7 4, hold 1\n";
        let orders = read_turn(&w, owner, &input[..], &mut out)?.unwrap();
        assert!(String::from_utf8(out)?.contains("hold UNIT"));
        let guard = Command::AttackMove { unit, to: at };
        assert_eq!(orders, [moving, guard]);
        assert_eq!(w.unit(unit).unwrap().command(), Some(moving));
        for order in orders {
            w.issue(owner, order)?;
        }
        w.step()?;
        assert_eq!(w.unit(unit).unwrap().pos(), at);
        assert_eq!(w.unit(unit).unwrap().command(), Some(guard));
        Ok(())
    }

    #[test]
    fn hold_never_resolves_other_players_or_other_layers() -> crate::Result<()> {
        let owner = Player(0);
        let game = team_fixture()?;
        // Teammate, visible enemy, hidden enemy and absent ID all fail alike.
        for id in [3, 4, 5, 999] {
            let line = format!("stop 1, hold {id}");
            assert_eq!(
                commands(game.world(), owner, &line).unwrap_err(),
                "Command 2, unknown player unit"
            );
        }
        let w = tunnel_fixture();
        for (layer, line) in [(Layer::Surface, "hold 2"), (Layer::Tunnel, "hold 1")] {
            assert_eq!(
                commands_on(&w, owner, layer, line).unwrap_err(),
                "Command 1, unknown player unit"
            );
        }
        Ok(())
    }

    #[test]
    fn patrol_shows_only_the_owner_each_destination_until_stopped() -> crate::Result<()> {
        let owner = Player(0);
        let ally = Player(1);
        let mut w = team_fixture()?.world().clone();
        let unit = UnitId::new(1).unwrap();
        let to = Pos { x: 4, y: 3 };
        let orders = read_turn(&w, owner, &b"patrol 1 4 3\n"[..], io::sink())?.unwrap();
        assert_eq!(orders, [Command::Patrol { unit, to }]);
        assert_eq!(w.unit(unit).unwrap().command(), None);
        w.issue(owner, orders[0])?;
        for status in ["Patrol 4,3", "Patrol 3,3", "Patrol 4,3"] {
            for viewer in [owner, ally] {
                let mut out = Vec::new();
                draw(&w, viewer, &mut out)?;
                let text = String::from_utf8(out)?;
                assert!(text.contains("a1"));
                assert_eq!(text.contains(status), viewer == owner);
            }
            w.step()?;
        }
        w.issue(owner, command("stop 1").unwrap())?;
        let mut out = Vec::new();
        draw(&w, owner, &mut out)?;
        assert!(!String::from_utf8(out)?.contains("Patrol "));
        Ok(())
    }

    #[test]
    fn waypoints_chain_from_idle_and_show_remaining_stops_only_to_the_owner() -> crate::Result<()> {
        let owner = Player(0);
        let ally = Player(1);
        let enemy = Player(2);
        let mut world = World::new(Land::flat(16, 16)?, 12);
        let unit = world.spawn(owner, Pos { x: 3, y: 4 })?;
        world.spawn_factory(ally, Pos { x: 2, y: 4 })?;
        world.spawn(enemy, Pos { x: 10, y: 4 })?;
        let game = crate::Session::new(world, 3)?
            .with_teams(&[0, 0, 1])?
            .with_fog()?;
        let mut w = game.world().clone();
        let line = b"waypoint 1 4 4, waypoint 1 5 4, waypoint 1 6 4\n";
        let mut out = Vec::new();
        let orders = read_turn(&w, owner, &line[..], &mut out)?.unwrap();
        assert!(String::from_utf8(out)?.contains("waypoint UNIT X Y"));
        assert_eq!(
            orders,
            [4, 5, 6].map(|x| Command::Waypoint {
                unit,
                to: Pos { x, y: 4 }
            })
        );
        assert_eq!(w.unit(unit).unwrap().command(), None);
        for order in orders {
            w.issue(owner, order)?;
        }
        for status in ["Route 4,4 -> 5,4 -> 6,4", "Route 5,4 -> 6,4", "Move 6,4"] {
            for viewer in [owner, ally, enemy] {
                let mut out = Vec::new();
                draw(&w, viewer, &mut out)?;
                let text = String::from_utf8(out)?;
                assert!(text.contains("a1"));
                assert_eq!(text.contains(status), viewer == owner);
                assert_eq!(text.contains("6,4"), viewer == owner);
            }
            w.step()?;
        }
        assert_eq!(w.unit(unit).unwrap().command(), None);
        Ok(())
    }

    #[test]
    fn waypoint_preview_counts_the_current_move_and_rejects_busy_units() {
        let w = game();
        let owner = Player(0);
        let mut route = String::from("move 1 4 5");
        for i in 1..MAX_WAYPOINTS {
            route.push_str(&format!(", waypoint 1 {} 5", 4 + i));
        }
        assert_eq!(commands(&w, owner, &route).unwrap().len(), MAX_WAYPOINTS);
        let extra = format!("{route}, waypoint 1 12 5");
        let error = commands(&w, owner, &extra).unwrap_err();
        assert!(
            error.contains(&format!("already has {MAX_WAYPOINTS} stops")),
            "{error}"
        );
        for order in ["patrol", "advance"] {
            let line = format!("{order} 1 4 4, waypoint 1 5 4");
            let error = commands(&w, owner, &line).unwrap_err();
            assert!(error.contains("Command 2, unit 1 is busy"), "{error}");
            let replace = format!("{order} 1 4 4, stop 1, waypoint 1 5 4");
            assert!(commands(&w, owner, &replace).is_ok());
        }
        assert_eq!(w.unit(UnitId::new(1).unwrap()).unwrap().command(), None);
    }

    #[test]
    fn rally_orders_queue_with_production_and_clear_without_stopping_it() -> crate::Result<()> {
        let mut w = game();
        let player = Player(0);
        let unit = UnitId::new(2).unwrap();
        let to = Some(Pos { x: 5, y: 7 });
        let mut out = Vec::new();
        let input = b"rally 2 5 7, build 2, rally 2 off\n";
        let orders = read_turn(&w, player, &input[..], &mut out)?.unwrap();
        let text = String::from_utf8(out)?;
        assert!(text.contains("rally UNIT X Y") && text.contains("rally UNIT off"));
        assert!(text.contains("Rally off"));
        assert_eq!(
            orders,
            [
                Command::Rally { unit, to },
                Command::Produce { unit },
                Command::Rally { unit, to: None }
            ]
        );
        assert_eq!(w.rally_point(unit), None);
        for order in orders {
            w.issue(player, order)?;
        }
        assert_eq!(w.rally_point(unit), None);
        assert_eq!(w.unit(unit).unwrap().production().unwrap().0, 1);
        for invalid in [
            "rally",
            "rally 0 off",
            "rally 1 5 7",
            "rally 2 5",
            "rally 2 off 1",
            "rally 2 -1 0",
            "rally 2 0 16",
        ] {
            assert!(commands(&w, player, invalid).is_err(), "{invalid}");
        }
        Ok(())
    }

    #[test]
    fn rally_and_repeat_are_private_even_with_shared_sight() -> crate::Result<()> {
        let mut world = game();
        world.spawn(Player(2), Pos { x: 12, y: 4 })?;
        let game = crate::Session::new(world, 3)?.with_teams(&[0, 0, 1])?;
        let mut w = game.world().clone();
        let owner = Player(0);
        let ally = Player(1);
        w.issue(owner, command("rally 2 5 7").unwrap())?;
        w.issue(owner, command("repeat 2 on").unwrap())?;
        for viewer in [owner, ally, Player(2)] {
            let mut out = Vec::new();
            read_turn(&w, viewer, &b"\n"[..], &mut out)?;
            let text = String::from_utf8(out)?;
            assert!(text.contains("Factory idle"));
            assert_eq!(text.contains("Rally 5,7"), viewer == owner);
            assert_eq!(text.contains("rally UNIT"), viewer == owner);
            assert_eq!(text.contains("Repeat on"), viewer == owner);
            assert_eq!(text.contains("repeat UNIT on"), viewer == owner);
        }
        w.enable_fog()?;
        assert!(commands(&w, owner, "rally 2 off").is_ok());
        assert_eq!(
            commands(&w, ally, "rally 2 off").unwrap_err(),
            commands(&w, ally, "rally 99 off").unwrap_err()
        );
        assert!(commands(&w, owner, "repeat 2 off").is_ok());
        assert_eq!(
            commands(&w, ally, "repeat 2 off").unwrap_err(),
            commands(&w, ally, "repeat 99 off").unwrap_err()
        );
        Ok(())
    }

    #[test]
    fn give_requires_a_slot_and_positive_credit_amount() {
        assert_eq!(
            command("give 0 4294967295"),
            Ok(Command::Give {
                to: Player(0),
                amount: u32::MAX
            })
        );
        for input in [
            "give",
            "give 1",
            "give 1 1 1",
            "give -1 10",
            "give 16 10",
            "give 1 0",
            "give 1 -1",
            "give 1 4294967296",
        ] {
            assert!(command(input).is_err(), "{input}");
        }
    }

    #[test]
    fn gifts_queue_with_unit_orders_and_retry_without_spending() -> crate::Result<()> {
        let session = team_fixture()?;
        let w = session.world();
        let player = Player(0);
        let before = w.snapshot();
        for invalid in ["give 0 10", "give 2 10", "give 3 10"] {
            assert!(commands(w, player, invalid).is_err(), "{invalid}");
        }
        assert!(commands(&game(), player, "give 1 10").is_err());

        let amount = w.credits(player) + 1;
        let input = format!("give 1 1, give 2 1\nstop 1, give 1 {amount}\n");
        let mut out = Vec::new();
        let orders = read_turn(w, player, input.as_bytes(), &mut out)?.unwrap();
        assert_eq!(
            orders,
            [
                Command::Stop {
                    unit: UnitId::new(1).unwrap()
                },
                Command::Give {
                    to: Player(1),
                    amount
                }
            ]
        );
        assert_eq!(w.snapshot(), before);
        let text = String::from_utf8(out)?;
        assert!(text.contains("give SLOT AMOUNT") && text.contains("Command 2"));
        let mut solo = Vec::new();
        read_turn(w, Player(2), &b"\n"[..], &mut solo)?;
        assert!(!String::from_utf8(solo)?.contains("give SLOT AMOUNT"));
        Ok(())
    }

    #[test]
    fn explicit_attack_warns_only_the_owner_about_terrain_or_a_friendly() -> crate::Result<()> {
        let owner = Player(0);
        for (height, friendly, expected) in [
            (0, false, None),
            (0, true, Some("Friendly")),
            (180, false, Some("Terrain")),
        ] {
            let mut w = fleet::ridge_duel(height)?.world().clone();
            let [unit, target] = [11, 17].map(|x| w.unit_at(Pos { x, y: 7 }).unwrap().id());
            if friendly {
                w.spawn(owner, Pos { x: 15, y: 7 })?;
            }
            assert!(!roster(&w, owner)?.contains("blocking fire"));
            w.issue(owner, Command::Attack { unit, target })?;
            let text = roster(&w, owner)?;
            assert_eq!(
                text.matches("blocking fire").count(),
                usize::from(expected.is_some())
            );
            if let Some(cause) = expected {
                assert!(
                    text.contains(&format!("{cause} blocking fire at 15,7")),
                    "{text}"
                );
            }
            assert!(!roster(&w, Player(1))?.contains("blocking fire"));
            if !friendly {
                w.enable_fog()?;
                assert!(w.visible(owner, Pos { x: 17, y: 7 }));
                assert!(!w.visible(owner, Pos { x: 15, y: 7 }));
                assert_eq!(
                    w.unit(unit).unwrap().command(),
                    Some(Command::Attack { unit, target })
                );
                assert!(!roster(&w, owner)?.contains("blocking fire"));
            }
            w.issue(owner, Command::Stop { unit })?;
            assert!(!roster(&w, owner)?.contains("blocking fire"));
        }
        Ok(())
    }

    #[test]
    #[ignore = "requires the traced_fire_interchange files"]
    fn friendly_cover_hint_is_local_to_the_gunner() -> crate::Result<()> {
        let dir = std::path::PathBuf::from(
            std::env::var_os("MOON_TEST_OUTPUT").ok_or("missing interchange directory")?,
        );
        for name in ["screen-mid.save", "screen.save"] {
            let game =
                crate::Session::restore(Land::flat(16, 16)?, &std::fs::read(dir.join(name))?)?;
            for viewer in 0..3 {
                let mut output = Vec::new();
                draw(game.world(), Player(viewer), &mut output)?;
                let text = String::from_utf8(output)?;
                assert_eq!(
                    text.contains("Friendly blocking fire at 5,6"),
                    viewer == 0 && name == "screen-mid.save"
                );
            }
        }
        Ok(())
    }

    #[test]
    fn team_roster_shares_sight_without_sharing_control() -> crate::Result<()> {
        let game = team_fixture()?;
        let w = game.world();
        let p = Player(0);
        let mut out = Vec::new();
        draw(w, p, &mut out)?;
        let view = String::from_utf8(out)?;
        assert!(view.contains("P0 T15 YOU   P1 T15 ALLY   P2 T0 ENEMY"));
        assert!(view.contains("&b3") && view.contains("c4") && !view.contains("c5"));
        assert!(commands(w, p, "attack 1 4").is_ok());
        assert!(
            commands(w, p, "attack 1 3")
                .unwrap_err()
                .contains("friendly")
        );
        assert!(commands(w, p, "move 3 11 3").is_err());
        assert!(commands(w, p, "attack 1 5").is_err());
        Ok(())
    }

    #[test]
    fn fog_hides_roster_map_and_guessed_ids_but_allows_exploration() {
        let mut w = World::new(Land::flat(32, 16).unwrap(), 2);
        let player = Player(0);
        w.spawn(player, Pos { x: 0, y: 3 }).unwrap();
        w.spawn(Player(1), Pos { x: 8, y: 3 }).unwrap();
        w.spawn(Player(1), Pos { x: 16, y: 3 }).unwrap();
        w.enable_fog().unwrap();
        let mut out = Vec::new();
        draw(&w, player, &mut out).unwrap();
        let view = String::from_utf8(out).unwrap();
        assert!(view.contains("a1") && view.contains("b2"));
        assert!(!view.contains("b3"));
        assert_eq!(view.matches("Vehicle, cargo").count(), 1);
        assert!(
            view.lines()
                .any(|line| line.contains("P1 ") && line.ends_with("  Vehicle"))
        );
        assert!(view.lines().any(|s| s.contains("  ?  ?")));
        for cmd in ["attack 1", "stop", "hold"] {
            let error = |id| commands(&w, player, &format!("{cmd} {id}")).unwrap_err();
            assert_eq!(error(3), error(999));
        }
        assert!(commands(&w, player, "attack 1 2").is_ok());
        assert!(commands(&w, player, "move 1 16 3").is_ok());
        for route in ["advance", "patrol", "waypoint"] {
            assert!(commands(&w, player, &format!("{route} 1 16 3")).is_ok());
            let error = |id| commands(&w, player, &format!("{route} {id} 5 7")).unwrap_err();
            assert_eq!(error(3), error(999));
        }
    }

    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_ion_gun_details_are_private_even_without_fog() -> crate::Result<()> {
        let data = crate::Archive::open(std::path::Path::new(&std::env::var("MOON_WD")?))?;
        let (mission, land) = data.mission("!ds_lcmission9")?;
        let game = crate::Session::lc9(land, &mission, &data.parameters()?, &data, 12)?;
        let world = game.world();
        for player in [Player(1), Player(0)] {
            let mut out = Vec::new();
            draw(world, player, &mut out)?;
            let view = String::from_utf8(out)?;
            for tank in world.lc9_ions() {
                let id = tank.ok_or("missing ion tank")?;
                let prefix = format!("{:>4}  P1 ", id.get());
                let line = view
                    .lines()
                    .find(|s| s.starts_with(&prefix))
                    .ok_or("missing tank")?;
                assert_eq!(
                    line.contains("ION GUN  ELECTRONICS ONLY"),
                    player == Player(1)
                );
                assert_eq!(line.contains("attack Golan HQ"), player == Player(1));
            }
        }
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_ed3_marks_allied_electronics_only_for_owner() -> crate::Result<()> {
        let data = crate::Archive::open(std::path::Path::new(&std::env::var("MOON_WD")?))?;
        let (mission, land) = data.mission("!ds_edmission3")?;
        let (game, _) =
            crate::Session::ed3_with_roster(land, &mission, &data.parameters()?, &data, 12)?;
        let game = game.with_fog()?;
        for player in [Player(0), Player(1)] {
            let mut out = Vec::new();
            read_turn(game.world(), player, &b"\n"[..], &mut out)?;
            let text = String::from_utf8(out)?;
            assert!(!text.contains("harvest") && !text.contains("build ID"));
            if player == Player(1) {
                assert_eq!(text.matches("Allied building, disabled").count(), 1);
                assert_eq!(text.matches("Allied building, online").count(), 2);
            } else {
                assert!(!text.contains("Allied building"));
            }
        }
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_lc_grid_and_research_labels_are_private_in_fog() -> crate::Result<()> {
        let wd = std::path::PathBuf::from(std::env::var("MOON_WD")?);
        let data = crate::Archive::open(&wd)?;
        let (mission, land) = data.mission("!ds_lcmission1")?;
        let game =
            crate::Session::lc(land, &mission, &data.parameters()?, &data, 12)?.with_fog()?;
        let view = |viewer| -> crate::Result<String> {
            let mut out = Vec::new();
            read_turn(game.world(), viewer, &b"\n"[..], &mut out)?;
            Ok(String::from_utf8(out)?)
        };
        let owner = view(Player(1))?;
        assert_eq!(owner.matches("RESEARCH CENTER").count(), 3);
        assert!(!owner.contains("Step "));
        assert!(owner.contains("Spare power") && owner.contains("starting credits"));
        assert!(!owner.contains("carrier"));
        let ed = view(Player(0))?;
        assert_eq!(ed.matches("Step ").count(), 28);
        assert!(ed.contains("straight") && ed.contains("diagonal"));
        assert!(!ed.contains("RESEARCH CENTER"));
        assert!(!ed.contains("powered") && !ed.contains("Spare power"));
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_lc2_briefings_follow_the_viewer_and_visibility() -> crate::Result<()> {
        let wd = std::path::PathBuf::from(std::env::var("MOON_WD")?);
        let data = crate::Archive::open(&wd)?;
        let (mission, land) = data.mission("!ds_lcmission2")?;
        let (game, _) =
            crate::Session::lc2_with_roster(land, &mission, &data.parameters()?, &data, 12)?;
        let game = game.with_fog()?;
        for (player, enemy) in [(Player(0), "LC"), (Player(1), "ED")] {
            let mut out = Vec::new();
            read_turn(game.world(), player, &b"\n"[..], &mut out)?;
            let text = String::from_utf8(out)?;
            assert!(text.contains(&format!("Destroy all {enemy} buildings. 0 in sight.")));
            assert!(!text.contains("research center"));
            let (unarmed, aircraft, flak) = if player == Player(0) {
                (13, 2, 6)
            } else {
                (0, 3, 0)
            };
            assert_eq!(text.matches("Aircraft").count(), aircraft);
            assert_eq!(text.matches("AA ONLY").count(), flak);
            assert_eq!(text.matches("Unarmed vehicle").count(), unarmed);
            assert_eq!(text.contains("Spare power"), player == Player(1));
        }
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_lc3_artillery_briefing_respects_fog() -> crate::Result<()> {
        let wd = std::path::PathBuf::from(std::env::var("MOON_WD")?);
        let data = crate::Archive::open(&wd)?;
        let (mission, land) = data.mission("!ds_lcmission3")?;
        let (game, _) =
            crate::Session::lc3_with_roster(land, &mission, &data.parameters()?, &data, 12)?;
        let mut game = game.with_fog()?;
        let briefing = |game: &crate::Session, viewer| -> crate::Result<String> {
            let crate::Objective::Lc3(goal) = game.objective() else {
                panic!()
            };
            let mut out = Vec::new();
            lc3_briefing(game.world(), viewer, goal, &mut out)?;
            read_turn(game.world(), viewer, &b"\n"[..], &mut out)?;
            Ok(String::from_utf8(out)?)
        };
        let lc = briefing(&game, Player(1))?;
        assert!(!lc.contains("Artillery #") && !lc.contains("Spare power"));
        assert_eq!(lc.matches("Aircraft").count(), 5);
        assert!(!lc.contains("Unarmed vehicle"));
        let ed = briefing(&game, Player(0))?;
        assert_eq!(ed.matches("Artillery #").count(), 16);
        assert!(!ed.contains("research center"));
        let mut host = crate::Host::resume(game.next_turn(), game.next_sequences())?;
        game.advance(host.seal()?)?;
        assert_eq!(
            briefing(&game, Player(1))?.matches("Artillery #").count(),
            16
        );
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_ed_pad_help_only_on_eligible_builders() -> crate::Result<()> {
        use crate::Surface::{Ed2, Ed4, Ed5, Ed6, Ed7, Ed8, Ed9, Ed10};
        let wd = std::path::PathBuf::from(std::env::var("MOON_WD")?);
        let data = crate::Archive::open(&wd)?;
        for map in [Ed2, Ed4, Ed5, Ed6, Ed7, Ed8, Ed9, Ed10] {
            let (mission, land) = data.mission(map.name())?;
            let game = map.start(&data, land, &mission, 12)?;
            let game = if map.supports_pad() {
                game.with_pad_manifest(0, 1)?
            } else {
                game
            };
            for side in game.world().players() {
                let mut out = Vec::new();
                read_turn(game.world(), side, &b"\n"[..], &mut out)?;
                let text = String::from_utf8(out)?;
                let eligible =
                    matches!(map, Ed2 | Ed5 | Ed6 | Ed8 | Ed9 | Ed10) && side == Player(1);
                assert_eq!(text.contains("within 3 tiles of ore"), side == Player(1));
                assert_eq!(text.contains("160 powered ticks"), side == Player(1));
                assert_eq!(
                    text.contains("Pickup at tick 26, delivery at tick 25, release at tick 50"),
                    side == Player(1)
                );
                assert_eq!(
                    text.contains("32 powered ticks to queue the load"),
                    side == Player(1)
                );
                assert_eq!(
                    text.contains("5 credits per powered tick"),
                    side == Player(1)
                );
                assert_eq!(text.contains("pad BUILDER_ID X Y"), eligible);
                assert_eq!(
                    text.contains("Home shipment   1 CARRIER   WAITING FOR PAD"),
                    eligible
                );
            }
        }
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_ucs7_harbor_help() -> crate::Result<()> {
        let wd = std::path::PathBuf::from(std::env::var("MOON_WD")?);
        let data = crate::Archive::open(&wd)?;
        let (mission, land) = data.mission("!ds_ucsmission7")?;
        let game = crate::Session::ucs7(land, &mission, &data.parameters()?, &data, 12)?;
        let mut out = Vec::new();
        read_turn(game.world(), Player(1), &b"\n"[..], &mut out)?;
        let view = String::from_utf8(out)?;
        assert!(view.contains("harbor BUILDER_ID X Y"));
        assert!(view.contains("water exit"));
        assert!(!view.contains("pad BUILDER_ID X Y"));
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_pad_help_and_order() -> crate::Result<()> {
        let wd = std::path::PathBuf::from(std::env::var("MOON_WD")?);
        let data = crate::Archive::open(&wd)?;
        let (mission, land) = data.mission("!ds_ucsmission4")?;
        let game = crate::Session::ucs_siege(land, &mission, &data.parameters()?, &data, 12)?;
        let w = game.world();
        let builder = w
            .units()
            .find(|u| u.is_builder() && u.player() == Player(1))
            .unwrap();
        let pos = builder.pos();
        let building = Building::LandingZone;
        let at = (pos.y - 1..=pos.y + 1)
            .flat_map(|y| (pos.x - 1..=pos.x + 1).map(move |x| Pos { x, y }))
            .find(|&p| w.can_place(builder.id(), building, p))
            .unwrap();
        let command = format!("pad {} {} {}\n", builder.id().get(), at.x, at.y);
        let mut out = Vec::new();
        let turn = read_turn(w, Player(1), command.as_bytes(), &mut out)?;
        assert_eq!(
            turn.unwrap(),
            [Command::Construct {
                unit: builder.id(),
                building,
                at
            }]
        );
        let view = String::from_utf8(out)?;
        assert!(view.contains("pad BUILDER_ID X Y"));
        assert!(view.contains("Keep an exit clear"));
        assert!(!view.contains("Home shipment"));
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_ammo_and_outpost_labels() -> crate::Result<()> {
        let wd = std::path::PathBuf::from(std::env::var("MOON_WD")?);
        let data = crate::Archive::open(&wd)?;
        let (mission, land) = data.mission("!ds_ucsmission3")?;
        let game = crate::Session::ucs_conquest(land, &mission, &data.parameters()?, &data, 12)?;
        let mut out = Vec::new();
        draw(game.world(), Player(1), &mut out)?;
        let view = String::from_utf8(out)?;
        let rounds = game
            .world()
            .units()
            .filter(|u| u.ammo().is_some() && (u.player() == Player(1) || !u.shared_anti_air()))
            .count();
        assert!(rounds > 0);
        assert_eq!(view.matches("Ammo ").count(), rounds);
        assert_eq!(view.matches("Dormant outpost").count(), 3);
        Ok(())
    }

    #[test]
    fn retries_a_whole_turn_without_mutating_the_world() {
        let w = game();
        let before = w.snapshot();
        let mut out = Vec::new();
        let input = b"build 2, stop 3\nmove 1 4 4, build 2\n";
        let orders = read_turn(&w, Player(0), &input[..], &mut out)
            .unwrap()
            .unwrap();
        assert_eq!(
            orders,
            [
                Command::Move {
                    unit: UnitId::new(1).unwrap(),
                    to: Pos { x: 4, y: 4 }
                },
                Command::Produce {
                    unit: UnitId::new(2).unwrap()
                }
            ]
        );
        assert_eq!(w.snapshot(), before);
        let display = String::from_utf8(out).unwrap();
        assert!(!display.contains("Unarmed"));
        for text in [
            "Command 2",
            "a1",
            "A2",
            "b3",
            "Factory idle",
            "credits",
            "Hull HP",
            "Shield",
        ] {
            assert!(display.contains(text));
        }
    }

    #[test]
    fn supply_deficits_differ_from_remaining_ammo() {
        let both = [Some(100); 2];
        assert_eq!(
            supply_guns([0, 0], both, [false; 2], false, None).as_deref(),
            Some("MAIN 100/100   AA 100/100   SUPPLY FULL")
        );
        assert_eq!(
            supply_guns([12, 100], both, [false, true], false, None).as_deref(),
            Some("MAIN 88/100 MISSING 12   AA 0/100 DRY")
        );
        assert_eq!(
            supply_guns([0, 2], [None, Some(100)], [false; 2], false, None).as_deref(),
            Some("AA 98/100 MISSING 2")
        );
        // A custom shared gun can have rounds left but lack a full volley.
        assert_eq!(
            supply_guns([30, 0], [Some(31); 2], [true; 2], true, None).as_deref(),
            Some("SHARED 1/31 DRY")
        );
        assert_eq!(
            supply_guns([2, 0], [Some(18), None], [false; 2], false, None).as_deref(),
            Some("MAIN 16/18 MISSING 2")
        );
        assert!(supply_guns([0; 2], [None; 2], [false; 2], false, None).is_none());
        for ticks in [21, 1] {
            assert_eq!(
                supply_guns([12, 100], both, [false, true], false, Some(ticks)).unwrap(),
                format!("DEPOT CHECK {ticks}T   MAIN 88/100 MISSING 12   AA 0/100 DRY")
            );
        }
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_ed7_supply_is_private_even_without_fog() -> crate::Result<()> {
        supply_privacy(7, 2, 1)
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_ed10_supply_is_private_even_without_fog() -> crate::Result<()> {
        supply_privacy(10, 8, 2)
    }

    fn supply_privacy(map: u8, couriers: usize, sites: usize) -> crate::Result<()> {
        let dir = std::path::PathBuf::from(std::env::var("MOON_WD")?);
        let data = crate::Archive::open(&dir)?;
        let (mission, land) = data.mission(&format!("!ds_edmission{map}"))?;
        let mut game = if map == 7 {
            crate::Session::ed7(land, &mission, &data.parameters()?, &data, 12)?
        } else {
            crate::Session::ed10(land, &mission, &data.parameters()?, &data, 12)?
        };
        let world = game.world();
        let depots = world.supply_depots();
        assert_eq!(depots.len(), sites);
        for viewer in (0..game.next_sequences().len()).map(|p| Player(p as u8)) {
            let mut out = Vec::new();
            read_turn(world, viewer, &b"\n"[..], &mut out)?;
            let view = String::from_utf8(out)?;
            let own = viewer == Player(1);
            if map == 10 {
                assert_eq!(view.matches("Mine  ").count(), if own { 8 } else { 0 });
                assert_eq!(view.matches("REFINERY  ").count(), if own { 4 } else { 0 });
            }
            assert_eq!(
                view.matches("COURIER LOAD 500/500 WEIGHT").count(),
                if own { couriers } else { 0 }
            );
            assert_eq!(
                view.matches("AMMO DEPOT").count(),
                if own { sites } else { 0 }
            );
            for &id in &depots {
                let depot = world.unit(id).unwrap();
                let at = depot.pos();
                let state = if world.powered(id) {
                    "powered"
                } else {
                    "offline"
                };
                assert_eq!(
                    supply_status(world, depot, viewer),
                    own.then(|| format!("AMMO DEPOT {}", state.to_ascii_uppercase()))
                );
                let line = format!("Depot #{} at {},{} is {state}.", id.get(), at.x, at.y);
                assert_eq!(view.contains(&line), own);
            }
            for hint in [
                "SUPPLY FULL",
                "move COURIER_ID X Y",
                "courier BASE_ID",
                "Park a tank beside a powered depot",
                "DEPOT CHECK",
            ] {
                assert_eq!(view.contains(hint), own);
            }
            assert!(!view.contains("supply COURIER_ID TARGET_ID"));
            if map == 7 {
                assert_eq!(
                    view.matches("MAIN 100/100   AA 100/100").count(),
                    if own { 45 } else { 0 }
                );
            }
        }
        let base = world
            .units()
            .find(|u| {
                u.player() == Player(1)
                    && u.building() == Some(Building::Base)
                    && u.production().is_some()
                    && world.powered(u.id())
            })
            .unwrap()
            .id();
        let input = format!("courier {}", base.get());
        assert!(commands(world, Player(1), &input).is_err());
        let control_turn = if map == 7 { 880 } else { 1325 };
        while game.world().tick() < control_turn {
            game.advance(moon2510::turns::Turn {
                number: game.next_turn(),
                orders: vec![],
            })?;
        }
        let mut w = game.world().clone();
        let mixed = format!("{input}, build {}", base.get());
        assert!(commands(&w, Player(1), &mixed).is_err());
        assert!(!w.courier_queued(base));
        let order = Command::ProduceCourier { unit: base };
        assert_eq!(commands(&w, Player(1), &input).unwrap(), [order]);
        w.issue(Player(1), order)?;
        for viewer in [Player(0), Player(1)] {
            let mut out = Vec::new();
            draw(&w, viewer, &mut out)?;
            let view = String::from_utf8(out)?;
            assert_eq!(
                view.contains("courier queued, 300 ticks left"),
                viewer == Player(1)
            );
        }
        Ok(())
    }

    #[test]
    fn tower_orders_are_distinct_from_orbit_and_hidden_without_a_plan() -> crate::Result<()> {
        let at = Pos { x: 10, y: 9 };
        let order = "tower 1 10 9";
        assert_eq!(
            command(order),
            Ok(Command::Construct {
                building: Building::Tower,
                unit: UnitId::new(1).unwrap(),
                at,
            })
        );
        assert_eq!(
            command("orbit tower 10 9"),
            Ok(Command::Orbit {
                building: Orbital::Tower,
                at,
            })
        );
        let game = moon2510::skirmish::builders(2, 12)?;
        let w = game.world();
        let mut out = Vec::new();
        read_turn(w, Player(0), &b"\n"[..], &mut out)?;
        assert!(!String::from_utf8(out)?.contains("tower"));
        assert!(
            commands(w, Player(0), order)
                .unwrap_err()
                .contains("installed builder")
        );
        Ok(())
    }

    #[test]
    fn placed_gun_counts_fit_the_status_row_even_when_empty() {
        assert_eq!(
            placed_gun_status(None, (1, 40), None, 0, 0),
            "AUTO GROUND + AIR  AMMO/GUN 1/40"
        );
        assert_eq!(
            placed_gun_status(Some(GridKind::EdTower), (0, 90), None, 3, 1),
            "AUTO GROUND   20 PWR  AMMO/GUN 0/90 EMPTY R3T AIM1T"
        );
        for rounds in [0, u16::MAX] {
            let line =
                placed_gun_status(Some(GridKind::UcsQuad), (rounds, u16::MAX), None, 255, 255);
            assert_eq!(line.contains("EMPTY"), rounds == 0);
            assert!(line.len() * 9 <= 600, "{line}");
        }
    }

    #[test]
    fn heavy_tower_keeps_partial_and_total_depletion_distinct() {
        for (center, flank, text) in [
            (100, 200, "100/100 GND 200/200 DUAL"),
            (0, 100, "0/100 GND DRY 100/200 DUAL"),
            (100, 0, "100/100 GND 0/200 DUAL NO AA"),
            (0, 0, "0/100 GND 0/200 DUAL EMPTY"),
        ] {
            let line = placed_gun_status(
                Some(GridKind::EdHeavy),
                (center, 100),
                Some((flank, 200)),
                255,
                255,
            );
            assert_eq!(line, format!("AUTO 20 PWR AMMO/GUN {text} R255T AIM255T"));
            assert!(line.len() * 9 <= 600, "{line}");
        }
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_placed_defense_ammo_is_private_even_with_shared_sight() -> crate::Result<()> {
        let game = placed_solar_fixture()?;
        let world = game.world();
        for viewer in world.players() {
            let rows = roster(world, viewer)?;
            let by_id: BTreeMap<u32, _> = rows
                .lines()
                .filter_map(|row| Some((row.split_whitespace().next()?.parse().ok()?, row)))
                .collect();
            let mut shown = 0;
            for unit in world.units() {
                let armed = unit.building() == Some(Building::Tower) || fixed_defense(unit);
                let Some((rounds, capacity)) = unit.placed_ammo() else {
                    assert!(!armed, "{:?}", unit.id());
                    continue;
                };
                assert!(armed && capacity > 0);
                let row = by_id[&unit.id().get()];
                let own = unit.player() == viewer;
                assert_eq!(
                    row.contains(&format!("AMMO/GUN {rounds}/{capacity}")),
                    own,
                    "{row}"
                );
                if let Some((left, max)) = unit.flank_ammo() {
                    assert_eq!(row.contains(&format!("{left}/{max} DUAL")), own, "{row}");
                }
                assert_eq!(aa_status(unit, viewer).is_some(), own);
                shown += usize::from(own);
            }
            assert!(shown > 0);
            assert_eq!(rows.matches("AMMO/GUN").count(), shown);
        }
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_ed_heavy_towers_show_mixed_guns_and_private_power() -> crate::Result<()> {
        let game = placed_solar_fixture()?;
        let world = game.world();
        let owner = Player(1);
        let power = world.grid_power();
        let towers: Vec<_> = world
            .units()
            .filter(|u| u.grid_kind() == Some(GridKind::EdHeavy))
            .collect();
        assert_eq!(world.units().count(), 700);
        assert_eq!(towers.len(), 33);
        assert!(towers.iter().all(|u| u.player() == owner));
        assert_eq!(
            towers.iter().filter(|u| power.contains(&u.id())).count(),
            29
        );
        let tower = towers[0];
        for viewer in [owner, Player(0)] {
            let mut out = Vec::new();
            draw_on(world, viewer, Layer::Surface, Some(tower.pos()), &mut out)?;
            let view = String::from_utf8(out)?;
            let (map, units) = view.split_once("Shield  Unit\n").unwrap();
            assert!(map.contains(&format!("B{}!", tower.id().get())));
            assert!(map.contains("! ED heavy tower"));
            assert_eq!(map.contains("Grid guns powered 154/167"), viewer == owner);
            let rows: Vec<_> = units
                .lines()
                .filter(|line| line.contains("ED HEAVY TOWER"))
                .collect();
            assert_eq!(rows.len(), 33);
            for row in rows {
                assert!(row.contains("30 GND 2x15 DUAL R8"), "{row}");
                assert!(!row.contains("3x30"), "{row}");
                assert_eq!(
                    row.contains("AUTO 20 PWR AMMO/GUN 100/100 GND 200/200 DUAL"),
                    viewer == owner,
                    "{row}"
                );
                assert_eq!(
                    row.ends_with("powered") || row.ends_with("offline"),
                    viewer == owner,
                    "{row}"
                );
            }
        }
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_placed_grid_distinguishes_power_and_automatic_targets() -> crate::Result<()> {
        let game = placed_solar_fixture()?;
        let world = game.world();
        let power = world.grid_power();
        let ed = world
            .units()
            .find(|u| u.grid_kind() == Some(GridKind::EdTower) && power.contains(&u.id()))
            .unwrap();
        let ucs = world
            .units()
            .find(|u| u.grid_kind() == Some(GridKind::UcsTriple) && !power.contains(&u.id()))
            .unwrap();
        let heavy = world
            .units()
            .find(|u| u.grid_kind() == Some(GridKind::EdHeavy))
            .unwrap();
        for gun in [ed, ucs, heavy] {
            let target = world
                .units()
                .find(|u| world.hostile(gun.player(), u.player()))
                .unwrap();
            let attack = format!("attack {} {}", gun.id().get(), target.id().get());
            assert!(
                commands(world, gun.player(), &attack)
                    .unwrap_err()
                    .contains("automatically")
            );
        }
        for viewer in world.players() {
            let rows = roster(world, viewer)?;
            for (gun, barrels, targets, status) in [
                (ed, 1, "AUTO GROUND   ", "ED TOWER powered"),
                (ucs, 3, "AUTO GROUND + AIR", "UCS TRIPLE TOWER offline"),
            ] {
                let id = gun.id().get().to_string();
                let row = rows
                    .lines()
                    .find(|row| row.split_whitespace().next() == Some(id.as_str()))
                    .unwrap();
                assert!(
                    row.contains(&format!("{barrels}x{} DMG", gun.weapon_damage().unwrap())),
                    "{row}"
                );
                assert_eq!(row.contains(targets), gun.player() == viewer, "{row}");
                assert_eq!(row.contains(status), gun.player() == viewer, "{row}");
                assert!(!row.contains("Power switch") && !row.contains("Sale value"));
            }
            assert!(rows.contains("ED POWER PLANT") && rows.contains("UCS POWER PLANT"));
        }
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_isolated_grid_counts_each_barrel_for_its_owner() -> crate::Result<()> {
        let data = crate::archive(std::env::var("MOON_WD")?)?;
        let (mission, land) = data.mission("marevaporum")?;
        let placement = crate::Deployment::read(land, &mission, &data.parameters()?, 12)?;
        let players = u8::try_from(placement.slots().len())?;
        let game = placement.start(players)?;
        let world = game.world();
        assert_eq!(world.units().count(), 46);
        let mut owners = 0;
        for viewer in world.players() {
            let mut out = Vec::new();
            draw(world, viewer, &mut out)?;
            let text = String::from_utf8(out)?;
            let has_grid = world
                .units()
                .any(|u| u.player() == viewer && u.grid_kind().is_some());
            assert_eq!(text.contains("Grid guns powered 0/6"), has_grid);
            assert_eq!(
                text.matches("UCS TRIPLE TOWER offline").count(),
                if has_grid { 2 } else { 0 }
            );
            owners += usize::from(has_grid);
        }
        assert_eq!(owners, 2);
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_placed_solar_reports_storage_only_to_the_owner() -> crate::Result<()> {
        let game = placed_solar_fixture()?;
        let world = game.world();
        let owner = Player(2);
        let tower = world.units().find(|u| u.lc_kind() == Some(0)).unwrap();
        assert_eq!(tower.player(), owner);
        let target = world
            .units()
            .find(|u| world.hostile(owner, u.player()))
            .unwrap();
        let attack = format!("attack {} {}", tower.id().get(), target.id().get());
        assert!(
            commands(world, owner, &attack)
                .unwrap_err()
                .contains("automatically")
        );
        let (stored, capacity) = placed_solar(world, owner).unwrap();
        assert!(capacity > 0);
        let battery = world.units().find_map(Unit::battery).unwrap();
        for player in world.players() {
            let mut out = Vec::new();
            read_turn(world, player, &b"\n"[..], &mut out)?;
            let text = String::from_utf8(out)?;
            assert!(!text.contains("Place next to the builder"));
            assert!(text.contains("power UNIT off pauses a placed factory"));
            assert!(!text.contains("sell UNIT") && !text.contains("Sale value"));
            assert!(text.contains("DEFENSE TOWER") && text.contains("SOLAR CONTROLLER"));
            assert!(text.contains("SOLAR PANEL") && text.contains("BATTERY"));
            assert_eq!(
                text.contains(&format!("Storage {stored}/{capacity}")),
                player == owner
            );
            assert_eq!(
                text.contains(&format!("BATTERY {}/{}", battery.0, battery.1)),
                player == owner
            );
            assert_eq!(
                text.contains("DEFENSE TOWER powered") || text.contains("DEFENSE TOWER offline"),
                player == owner
            );
        }
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_placed_tower_has_no_factory_power_or_sale_controls() -> crate::Result<()> {
        let game = placed_towers()?;
        let w = game.world();
        let tower = w
            .units()
            .find(|u| u.building() == Some(Building::Tower))
            .unwrap();
        let owner = tower.player();
        let target = w.units().find(|u| w.hostile(owner, u.player())).unwrap();
        let manual = format!("attack {} {}", tower.id().get(), target.id().get());
        let message = commands(w, owner, &manual).unwrap_err();
        assert!(
            message.contains("automatically") && !message.contains("power"),
            "{message}"
        );
        let mut out = Vec::new();
        read_turn(w, owner, &b"\n"[..], &mut out)?;
        let help = String::from_utf8(out)?;
        assert!(help.contains("Auto fire  Small tower"));
        assert!(help.contains("power UNIT off pauses a placed factory"));
        assert!(!help.contains("sell UNIT"));
        let tower_id = tower.id().get();
        let number = tower_id.to_string();
        let row = help
            .split_once("Shield  Unit\n")
            .unwrap()
            .1
            .lines()
            .find(|line| line.split_whitespace().next() == Some(number.as_str()))
            .unwrap();
        assert!(!row.contains("Power switch") && !row.contains("Demand"));
        assert!(
            commands(w, owner, &format!("power {tower_id} off"))
                .unwrap_err()
                .contains("placed factory")
        );
        assert!(!help.contains("tower BUILDER_ID"));
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_tower_help_placement_and_private_power_switch() -> crate::Result<()> {
        let data = crate::archive(std::env::var("MOON_WD")?)?;
        let (mission, land) = data.mission("Every Army")?;
        let game =
            moon2510::skirmish::installed_builders(land, &mission, &data.parameters()?, 2, 12)?;
        let mut w = game.world().clone();
        let owner = Player(0);
        let builder = w
            .units()
            .find(|u| u.player() == owner && u.is_builder())
            .unwrap()
            .id();
        let building = Building::Tower;
        let at = build_sites(&w, builder, building)[0];
        let ticks = w.construction_ticks(building).unwrap();
        let cost = w.construction_cost(building).unwrap();
        let input = format!("tower {} {} {}\n", builder.get(), at.x, at.y);
        let mut out = Vec::new();
        let orders = read_turn(&w, owner, input.as_bytes(), &mut out)?.unwrap();
        let help = String::from_utf8(out)?;
        assert!(help.contains(&format!("tower {cost}")));
        assert!(help.contains(&format!(
            "tower BUILDER_ID X Y builds a small tower in {ticks} ticks"
        )));
        assert!(help.contains("No plant required") && help.contains("automatically"));
        assert_eq!(
            orders,
            [Command::Construct {
                unit: builder,
                building,
                at
            }]
        );
        w.issue(owner, orders[0])?;
        for _ in 0..ticks {
            w.step()?;
        }
        let tower = w.units().find(|u| u.building() == Some(building)).unwrap();
        assert!(tower.shared_anti_air());
        let id = tower.id();
        let enemy = w.units().find(|u| u.player() == Player(1)).unwrap().id();
        let manual = format!("attack {} {}", id.get(), enemy.get());
        let message = commands(&w, owner, &manual).unwrap_err();
        assert!(
            message.contains("automatically") && message.contains("power"),
            "{message}"
        );
        for mode in ["off", "on"] {
            let input = format!("power {} {mode}", id.get());
            let orders = commands(&w, owner, &input).unwrap();
            w.issue(owner, orders[0])?;
            assert_eq!(w.powered(id), mode == "on");
            for viewer in [owner, Player(1)] {
                let rows = roster(&w, viewer)?;
                let row = rows
                    .lines()
                    .find(|line| line.ends_with("Small tower"))
                    .unwrap();
                assert!(row.contains("DUAL  AIR"), "{row}");
                assert_eq!(
                    row.contains(&format!("Power switch {mode}  ")),
                    viewer == owner,
                    "{row}"
                );
                assert_eq!(row.contains("Power switch"), viewer == owner, "{row}");
            }
        }
        Ok(())
    }

    #[test]
    fn construction_order_names_are_distinct() {
        for (name, building) in SITES {
            assert_eq!(
                command(&format!("{name} 3 9 10")).unwrap(),
                Command::Construct {
                    unit: UnitId::new(3).unwrap(),
                    building,
                    at: Pos { x: 9, y: 10 }
                }
            );
            assert!(command(&format!("{name} 3 9")).is_err());
        }
        assert!(command("mines 3 9 10").is_err());
    }

    #[test]
    fn reject_invalid_batches() {
        let w = game();
        for bad in [
            "pad 1 2 3",
            "harbor 1 2 3",
            "stop 0",
            "build 1",
            "attack 1 2",
            "move 1 -1 2",
            "move 1 2 16",
            "advance 1 5",
            "advance 0 5 7",
            "advance 2 5 7",
            "advance 1 -1 7",
            "advance 1 5 16",
            "hold",
            "hold 0",
            "hold 2",
            "hold 3",
            "hold 1 5 7",
            "patrol 1 5",
            "patrol 0 5 7",
            "patrol 2 5 7",
            "patrol 1 -1 7",
            "patrol 1 5 16",
            "waypoint 1 5",
            "waypoint 0 5 7",
            "waypoint 2 5 7",
            "waypoint 1 -1 7",
            "waypoint 1 5 16",
            "waypoint 1 5 7 8",
            "waypoint 1 3 4",
            "move 1 5 7, waypoint 1 5 7",
            "waypoint 1 5 7, waypoint 1 6 7, waypoint 1 6 7",
            "stop 3",
            "stop 1,",
            "stop 1 now",
            "build 2,build 2,build 2,build 2,build 2,build 2",
        ] {
            assert!(commands(&w, Player(0), bad).is_err(), "{bad}");
        }
        assert!(commands(&w, Player(1), "stop 3, attack 3 1").is_ok());
    }

    #[test]
    fn passing_is_distinct_from_quit_and_eof() {
        let w = game();
        let read = |line: &str| read_turn(&w, Player(0), line.as_bytes(), io::sink()).unwrap();
        assert_eq!(read("   \n"), Some(Vec::new()));
        assert_eq!(read("quit\n"), None);
        assert_eq!(read(""), None);
    }

    #[test]
    fn clipped_map_uses_absolute_coordinates() {
        let mut w = World::new(Land::flat(256, 256).unwrap(), 5);
        w.spawn(Player(1), Pos { x: 255, y: 255 }).unwrap();
        let mut out = Vec::new();
        draw(&w, Player(1), &mut out).unwrap();
        let view = String::from_utf8(out).unwrap();
        assert!(
            view.lines()
                .any(|row| row.trim_start().starts_with("255 ") && row.ends_with("b1"))
        );
        assert!(view.lines().all(|row| row.len() <= 80));
    }
}
