//! LC mission controls use the currently presented tick, including the
//! first-tick credit grant and scripted attacks.
use super::{Canvas, GOLD, INK, Player, View, World, conquest::Guide};
use moon2510::{
    objective::{Lc, Lc2, Lc3, Lc4, Lc5, Lc6, Lc7},
    world::Unit,
};

const HUMAN: Player = Player(1);

pub(super) fn research_defense(world: &World) -> bool {
    world.lc()
        && !world.lc2()
        && !world.lc_outposts()
        && !world.has_orbit()
        && !world.lc8()
        && !world.lc9()
        && !world.lc10()
}

pub(super) fn labs(world: &World) -> impl Iterator<Item = &Unit> {
    world.units().filter(|u| u.lc_kind() == Some(12))
}

// Colony and attack markers must not expose unseen building anchors.
fn visible_site(world: &World, player: Player, owner: Player) -> Option<super::Pos> {
    world
        .visible_units(player)
        .filter(|u| u.player() == owner && u.building().is_some())
        .find_map(|u| u.tiles().find(|&at| world.visible(player, at)))
}

pub(super) fn colony(world: &World, player: Player) -> Option<super::Pos> {
    visible_site(world, player, Player(2))
}

impl Guide {
    pub(super) fn lc10(world: &World, goal: moon2510::objective::Lc10, player: Player) -> Self {
        if !goal.may_order(player) {
            return Self {
                target: None,
                label: "SCRIPTED SEQUENCE   ORDERS PAUSED".into(),
            };
        }
        if player != HUMAN {
            return Self {
                target: visible_site(world, player, HUMAN),
                label: "DESTROY LC BASES BEFORE ED ARRIVES".into(),
            };
        }
        let (target, label) = if world.tick() >= 90000 {
            (
                world.lc10_point(39),
                "PROTECT ED MISSILE TANKS   AUTOMATIC ROUTE".into(),
            )
        } else if goal.enabled()[1] {
            (
                world.lc10_point(53),
                format!("HOLD ONE BASE   ED IN {} TICKS", 90000 - world.tick()),
            )
        } else {
            (
                world.lc10_point(50),
                format!(
                    "DEFEND NORTHERN OUTPOST   ED IN {} TICKS",
                    90000 - world.tick()
                ),
            )
        };
        Self { target, label }
    }
    pub(super) fn lc9(world: &World, goal: moon2510::objective::Lc9, player: Player) -> Self {
        if !goal.may_order(player) {
            return Self {
                target: None,
                label: "SCRIPTED SEQUENCE   ORDERS PAUSED".into(),
            };
        }
        let target = world.lc9_point(10);
        let label = if player != HUMAN {
            "PROTECT GOLAN   STOP THE TECHNICIAN".into()
        } else if goal.goals()[3] == 1 {
            "MOVE TECHNICIAN BESIDE GOLAN".into()
        } else if let Some((damage, limit)) = world.lc9_electronics().filter(|_| {
            world
                .lc9_hq()
                .and_then(|id| world.unit(id))
                .is_some_and(|u| world.visible_unit(player, u))
        }) {
            format!("ION DAMAGE {damage}   DISABLE ABOVE {limit}   PROTECT HQ")
        } else {
            "ESCORT TECHNICIAN   USE ION TANKS ON GOLAN".into()
        };
        Self { target, label }
    }
    pub(super) fn lc8(world: &World, goal: moon2510::objective::Lc8, player: Player) -> Self {
        let (target, label) = if !goal.may_order(player) {
            (None, "SCRIPTED SEQUENCE   ORDERS PAUSED")
        } else if player != HUMAN {
            (
                visible_site(world, player, HUMAN),
                "DESTROY LC   QUAKE TANKS FIRE AUTOMATICALLY",
            )
        } else if goal.enabled()[1] {
            (
                visible_site(world, player, Player(0)),
                "DESTROY UCS BUILDINGS   LEAVE UNDER FIVE VEHICLES",
            )
        } else {
            (
                None,
                "DEFEND LC TO TICK 90000   INTERCEPT QUAKE TANKS BELOW",
            )
        };
        Self {
            target,
            label: label.into(),
        }
    }
    pub(super) fn lc7(world: &World, goal: Lc7, player: Player) -> Self {
        let (target, label) = if !goal.may_order(player) {
            (None, "SCRIPTED SEQUENCE   ORDERS PAUSED")
        } else if player != HUMAN {
            (visible_site(world, player, HUMAN), "DEFEND ED   DESTROY LC")
        } else if world.tick() < 6000 && !world.units().any(|u| u.player() == HUMAN) {
            (
                world.lc7_point(11),
                "LAND BEFORE TICK 6000   P CONTROLLER   V PANELS",
            )
        } else if goal.goals()[1] == 0 {
            let at = crate::terminal::lc7_artifact(world, player);
            if at.is_some() {
                (at, "MOVE ONTO ARTIFACT   PROTECT THE LABS")
            } else {
                (None, "SEARCH NORTHEAST FOR ARTIFACT   PROTECT LABS")
            }
        } else {
            (
                visible_site(world, player, Player(0)),
                "ARTIFACT SECURED   DESTROY ED BUILDINGS",
            )
        };
        Self {
            target,
            label: label.into(),
        }
    }

    pub(super) fn lc6(world: &World, goal: Lc6, player: Player) -> Self {
        let (target, label) = if !goal.may_order(player) {
            (None, "SCRIPTED SEQUENCE   ORDERS PAUSED")
        } else if player != HUMAN {
            let target = world
                .visible_units(player)
                .find(|u| Some(u.id()) == world.lc6_target())
                .map(Unit::pos)
                .or_else(|| visible_site(world, player, HUMAN));
            (target, "STOP THE RESCUE   DESTROY THE LC HQ")
        } else if !world.lc6_released() {
            (None, "SEND ARMY SOUTHEAST   DEFEND HQ")
        } else if world.lc6_target().is_none() || world.lc6_hq().is_none() {
            (None, "RESCUE FAILED")
        } else if crate::terminal::blocking_guard(world).is_some() {
            (
                world.lc6_point(30),
                "1 RADAR   ATTACK THE GUARD TO CLEAR THE EXIT",
            )
        } else {
            (
                world.lc6_point(30),
                "1 RADAR   ESCORT TO DROP-OFF   DEFEND HQ",
            )
        };
        Self {
            target,
            label: label.into(),
        }
    }

    pub(super) fn lc5(world: &World, goal: Lc5, player: Player) -> Self {
        let (target, label) = if !goal.may_order(player) {
            (None, "SCRIPTED SEQUENCE   ORDERS PAUSED")
        } else if player != HUMAN {
            (
                colony(world, player),
                "DEFEND YOUR BASE   ATTACK THE COLONY",
            )
        } else if !goal.contacted() {
            // A script waypoint, independent of any rival's movements.
            (world.lc5_point(2), "SCOUT NORTH   4 FIND THE COLONY")
        } else {
            (
                visible_site(world, player, Player(0)),
                "KEEP 10 COLONY BUILDINGS   RAZE THE UCS BASE",
            )
        };
        Self {
            target,
            label: label.into(),
        }
    }

    pub(super) fn lc4(world: &World, goal: Lc4, player: Player) -> Self {
        // Focus an actually visible tile. Seeing one corner of the HQ
        // doesn't make its anchor visible, or disclose it to a rival.
        let hq = world.lc4_hq();
        let target = world
            .visible_units(player)
            .filter(|u| world.hostile(player, u.player()))
            .filter_map(|u| {
                let at = u.tiles().find(|&at| world.visible(player, at))?;
                Some((Some(u.id()) != hq, u.id(), at))
            })
            .min()
            .map(|(_, _, at)| at);
        let label = if !goal.may_order(player) {
            "SCRIPTED SEQUENCE   ORDERS PAUSED".into()
        } else if player != HUMAN {
            "DEFEND THE HEADQUARTERS".into()
        } else if !goal.deployed() {
            "AIR RAID   AWAIT THE LANDING FORCE".into()
        } else if goal.captured() || world.lc4_captured() {
            "HQ CAPTURED   MOVE CLEAR FOR THE FINAL STRIKE".into()
        } else if let Some(left) = world.lc4_requisition() {
            if left == 0 {
                "CLEAR THE LANDING ZONE FOR THE HACKER".into()
            } else {
                format!("REPLACEMENT HACKER IN {left} TICKS")
            }
        } else if world.lc4_can_replace() {
            "HACKER LOST   3 LANDING ZONE   B REQUEST REPLACEMENT".into()
        } else if world.lc4_hacker().is_none() {
            "HACKER LOST   NO REPLACEMENT AVAILABLE".into()
        } else if world.lc4_work() != 0 {
            format!(
                "CAPTURING HQ   {}/200   PROTECT THE HACKER",
                world.lc4_work()
            )
        } else if goal.discovered() {
            "1 HACKER   RIGHT-CLICK THE HQ   KEEP IT INTACT".into()
        } else {
            "SCOUT FOR THE UCS HQ   PROTECT THE HACKER".into()
        };
        Self { target, label }
    }

    pub(super) fn lc3(world: &World, goal: Lc3, player: Player) -> Self {
        let origin = super::conquest::army(world, player).next().map(Unit::pos);
        let distance = |p: &super::Pos| origin.map(|o| o.x.abs_diff(p.x).max(o.y.abs_diff(p.y)));
        let guns = crate::terminal::artillery(world, player, goal);
        let nearest = guns.iter().map(|&(p, _)| p).min_by_key(distance);
        if player != HUMAN {
            let target = world
                .visible_units(player)
                .filter(|u| u.player() == HUMAN)
                .map(Unit::pos)
                .min_by_key(distance)
                .or(nearest);
            return Self {
                target,
                label: format!("DEFEND THE BASE   {} GUNS LEFT", guns.len()),
            };
        }
        let (target, label) = if goal.goals().contains(&2) {
            (None, "LC FORCE LOST".into())
        } else if goal.goals()[0] == 1 {
            let mut count = 0;
            let target = world
                .visible_units(player)
                .filter(|u| u.player() != player && u.building().is_some())
                .inspect(|_| count += 1)
                .map(Unit::pos)
                .min_by_key(distance);
            let label = if count == 0 {
                "2/2   SCOUT FOR ED BUILDINGS".into()
            } else {
                format!("2/2   DESTROY ED BUILDINGS   {count} MARKED")
            };
            (target, label)
        } else if let Some(at) = nearest {
            (
                Some(at),
                format!("1/2   CLEAR ARTILLERY POSITIONS   {} MARKED", guns.len()),
            )
        } else if !goal.enabled()[0] {
            (None, "LOCATING ED ARTILLERY".into())
        } else {
            let blocker = goal
                .anchors()
                .into_iter()
                .find(|&at| world.visible_unit_at(player, at).is_some());
            (blocker, "1/2   KEEP GUN POSITIONS CLEAR".into())
        };
        Self { target, label }
    }

    pub(super) fn lc2(world: &World, goal: Lc2, player: Player) -> Self {
        let origin = super::conquest::army(world, player)
            .next()
            .or_else(|| world.units().find(|u| u.player() == player))
            .map(Unit::pos);
        let own = world
            .units()
            .filter(|u| u.player() == player && u.building().is_some())
            .count();
        let mut seen = 0;
        let target = world
            .visible_units(player)
            .filter(|u| u.player() != player && u.building().is_some())
            .inspect(|_| seen += 1)
            .flat_map(Unit::tiles)
            .filter(|&p| world.visible(player, p))
            .min_by_key(|p| origin.map(|o| o.x.abs_diff(p.x).max(o.y.abs_diff(p.y))));
        let foe = if player == HUMAN { "ED" } else { "LC" };
        let mut label = format!("BUILDINGS {own}   {foe} IN SIGHT {seen}");
        // Only ED can see its scripted orders. Its own rally is a useful
        // fallback landmark while searching for the opposing base.
        if player == Player(0) {
            if target.is_none()
                && let Some(at) = goal.target()
            {
                label.push_str("   RALLY POINT");
                return Self {
                    target: Some(at),
                    label,
                };
            }
            if let period @ 1.. = goal.timer() {
                label.push_str(&format!("   RALLY {}T", period - world.tick() % period));
            }
        }
        if target.is_none() && world.fog_enabled() {
            label.push_str("   SCOUT");
        }
        Self { target, label }
    }

    pub(super) fn lc(world: &World, goal: Lc, player: Player) -> Self {
        if player == Player(0) {
            let aim = goal.target();
            let target = world
                .visible_units(player)
                .filter(|u| u.lc_kind() == Some(12))
                .min_by_key(|u| u.pos().x.abs_diff(aim.x).max(u.pos().y.abs_diff(aim.y)))
                .map(Unit::pos);
            let label = if target.is_some() {
                "ATTACK RESEARCH CENTER"
            } else {
                "ADVANCE TO THE ATTACK POINT"
            };
            return Self {
                target: Some(target.unwrap_or(aim)),
                label: label.into(),
            };
        }
        let status = if world.tick() == 0 {
            "SPACE FOR STARTING CREDITS".into()
        } else if world.research_centers() < 3 {
            "RESEARCH CENTER LOST".into()
        } else if !world.units().any(|u| u.lc_kind() == Some(2)) {
            "GRID OFFLINE   CONTROLLERS LOST".into()
        } else if !goal.enabled()[1] {
            "REPEL THE ED ATTACK".into()
        } else if goal.wave() < 6 {
            let left = goal.timers()[0].saturating_sub(world.tick());
            format!("WAVE {}/6 IN {left} TICKS", goal.wave() + 1)
        } else {
            "FINAL WAVE".into()
        };
        // The direction marker tracks visible threats first. Unseen enemies
        // cannot affect this ordering or disclose their arrival locations.
        let aim = goal.target();
        let target = world
            .visible_units(HUMAN)
            .filter(|u| u.player() != HUMAN)
            .map(Unit::pos)
            .min_by_key(|p| p.x.abs_diff(aim.x).max(p.y.abs_diff(aim.y)))
            .unwrap_or(aim);
        Self {
            target: Some(target),
            label: format!("DEFEND LABS {}/3   {status}", world.research_centers()),
        }
    }
}

impl crate::display::App {
    pub(super) fn known_guns(&self) -> Vec<super::Pos> {
        let Some(state) = &self.state else {
            return Vec::new();
        };
        let crate::Objective::Lc3(goal) = state.game.frame_objective(self.frame_index) else {
            return Vec::new();
        };
        crate::terminal::artillery(self.visible_world(state), state.player, goal)
            .into_iter()
            .map(|(p, _)| p)
            .collect()
    }
}

impl View {
    pub(super) fn mark_labs(&self, c: &mut Canvas, world: &World) {
        for lab in labs(world) {
            let ([x, y], size) = self.unit_symbol(lab);
            if !self.on_board(c, [x, y]) {
                continue;
            }
            let radius = size * 0.48;
            let width = (size * 0.05).clamp(1.5, 3.);
            for dx in [-1., 1.] {
                for dy in [-1., 1.] {
                    let corner = [x + dx * radius, y + dy * radius];
                    for (stroke, color) in [(width + 1.5, INK), (width, GOLD)] {
                        c.line(
                            corner,
                            [corner[0] - dx * size * 0.20, corner[1]],
                            stroke,
                            color,
                        );
                        c.line(
                            corner,
                            [corner[0], corner[1] - dy * size * 0.20],
                            stroke,
                            color,
                        );
                    }
                }
            }
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::{
        Result,
        display::{App, KeyCode, MouseButton, PhysicalSize, TICKS_PER_TURN, tests::client},
    };
    use moon2510::world::Command;

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_lc6_radar_changes_control_and_keeps_its_model() -> Result<()> {
        let wd = std::path::PathBuf::from(std::env::var("MOON_WD")?);
        let data = crate::Archive::open(&wd)?;
        let (mission, land) = data.mission("!ds_lcmission6")?;
        let mut state = client().state.unwrap();
        state.player = HUMAN;
        state.remaining = 1000;
        state.game =
            crate::Session::lc6(land, &mission, &data.parameters()?, &data, 12)?.with_fog()?;
        let models = crate::display::models::Models::load(&data, &state.game, &mission)?;
        let world = state.game.world();
        let radar = world.lc6_target().unwrap();
        let hq = world.lc6_hq();
        let model = models.resolve(world.unit(radar).unwrap(), world).unwrap();
        let mut app = App::new(state);
        app.key(KeyCode::Digit3)?;
        assert_eq!(app.single(), hq);
        assert!(app.key(KeyCode::Digit1).is_err());
        assert!(app.key(KeyCode::Digit4).is_err());
        let mut host = crate::Host::new(2)?;
        let game = &mut app.state.as_mut().unwrap().game;
        while !game.world().lc6_released() && game.world().tick() < 12_000 {
            game.advance(host.seal()?)?;
        }
        let world = game.world();
        let target = world.unit(radar).unwrap();
        assert_eq!(target.player(), HUMAN);
        assert_eq!(models.resolve(target, world), Some(model));
        assert_eq!(crate::terminal::blocking_guard(world), world.lc6_guard());
        let drop = world.lc6_point(30).unwrap();
        app.show_frame(TICKS_PER_TURN);
        app.key(KeyCode::Digit2)?;
        assert!(!app.selected.contains(&radar));
        app.key(KeyCode::Digit1)?;
        assert_eq!(app.single(), Some(radar));
        app.key(KeyCode::Digit4)?;
        assert_eq!(
            app.camera.focus,
            [f32::from(drop.x) + 0.5, f32::from(drop.y) + 0.5]
        );
        app.queue(&[Command::Move {
            unit: radar,
            to: drop,
        }])?;
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_lc5_scout_and_army_follow_presented_controls() -> Result<()> {
        let wd = std::path::PathBuf::from(std::env::var("MOON_WD")?);
        let data = crate::Archive::open(&wd)?;
        let (mission, land) = data.mission("!ds_lcmission5")?;
        let mut state = client().state.unwrap();
        state.player = HUMAN;
        state.remaining = 1000;
        state.game =
            crate::Session::lc5(land, &mission, &data.parameters()?, &data, 12)?.with_fog()?;
        let mut app = App::new(state);
        app.key(KeyCode::Digit1)?;
        let scout = app.single().unwrap();
        let mut host = crate::Host::new(2)?;
        let game = &mut app.state.as_mut().unwrap().game;
        while game.world().tick() < 95 {
            game.advance(host.seal()?)?;
        }
        let waypoint = game.world().lc5_point(2);
        assert_eq!(game.frame(TICKS_PER_TURN - 2).tick(), 94);
        app.show_frame(TICKS_PER_TURN - 2);
        let stop = Command::Stop { unit: scout };
        assert!(app.queue(&[stop]).is_err());
        assert!(app.key(KeyCode::Digit3).is_err());
        assert_eq!(
            app.mission_guide(app.state.as_ref().unwrap())
                .unwrap()
                .target,
            None
        );
        app.show_frame(TICKS_PER_TURN);
        assert_eq!(
            app.mission_guide(app.state.as_ref().unwrap())
                .unwrap()
                .target,
            waypoint
        );
        app.key(KeyCode::Digit2)?;
        assert_eq!(app.selected.len(), 5);
        assert!(!app.selected.contains(&scout));
        app.key(KeyCode::Digit1)?;
        assert_eq!(app.single(), Some(scout));
        app.queue(&[stop])?;
        assert_eq!(app.inputs, [stop]);
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_lc4_hacker_targets_only_visible_hq() -> Result<()> {
        let wd = std::path::PathBuf::from(std::env::var("MOON_WD")?);
        let data = crate::Archive::open(&wd)?;
        let (mission, land) = data.mission("!ds_lcmission4")?;
        let params = data.parameters()?;
        for fog in [true, false] {
            let (game, _) =
                crate::Session::lc4_with_roster(land.clone(), &mission, &params, &data, 12)?;
            let mut state = client().state.unwrap();
            state.player = HUMAN;
            state.remaining = 1000;
            state.game = if fog { game.with_fog()? } else { game };
            let mut app = App::new(state);
            assert!(app.key(KeyCode::Digit1).is_err());
            app.key(KeyCode::Digit3)?;
            let mut host = crate::Host::new(2)?;
            let game = &mut app.state.as_mut().unwrap().game;
            while game.world().lc4_hacker().is_none() && game.world().tick() < 2000 {
                game.advance(host.seal()?)?;
            }
            let hacker = game.world().lc4_hacker().unwrap();
            let hq = game.world().lc4_hq().unwrap();
            let at = game.world().lc4_point(8).unwrap();
            assert!(game.world().unit(hacker).unwrap().weapon_damage().is_none());
            app.show_frame(TICKS_PER_TURN);
            app.key(KeyCode::Digit2)?;
            let escort = *app.selected.first().unwrap();
            assert!(!app.selected.contains(&hacker));
            app.key(KeyCode::Digit1)?;
            assert_eq!(app.single(), Some(hacker));
            let state = app.state.as_ref().unwrap();
            let world = app.visible_world(state);
            let guide = app.mission_guide(state).unwrap();
            assert_eq!(world.visible(HUMAN, at), !fog);
            assert_eq!(
                guide
                    .target
                    .is_some_and(|tile| world.unit_at(tile).is_some_and(|u| u.id() == hq)),
                !fog
            );
            app.camera.focus = [f32::from(at.x) + 0.5, f32::from(at.y) + 0.5];
            let mut canvas = Canvas::new(1200, 740);
            app.frame(&mut canvas, state);
            app.cursor = app.camera.view(&canvas, world).center(at);
            let size = PhysicalSize::new(1200, 740);
            app.click(size, MouseButton::Right)?;
            if fog {
                assert_eq!(
                    app.inputs,
                    [Command::Move {
                        unit: hacker,
                        to: at
                    }]
                );
            } else {
                let capture = Command::Attack {
                    unit: hacker,
                    target: hq,
                };
                assert_eq!(app.inputs, [capture]);
                app.selected.insert(escort);
                app.click(size, MouseButton::Right)?;
                assert_eq!(app.inputs, [capture, capture]);
                replacement(&mut app, capture)?;
            }
        }
        Ok(())
    }

    fn replacement(app: &mut App, capture: Command) -> Result<()> {
        use moon2510::turns::{MachineId, OrderSource};

        // Send the hacker alone and order the opposing ground vehicles
        // to intercept it. No AI or manual world edits in this branch.
        app.key(KeyCode::Backspace)?;
        app.key(KeyCode::Backspace)?;
        let game = &mut app.state.as_mut().unwrap().game;
        let unit = game.world().lc4_hacker().unwrap();
        let mut host = crate::Host::resume(game.next_turn(), game.next_sequences())?;
        let mut orders = OrderSource::new(MachineId(0), game.next_sequences()[0])?;
        for u in game.world().units().filter(|u| {
            u.player() == Player(0)
                && u.building().is_none()
                && !u.is_aircraft()
                && u.weapon_damage().is_some()
        }) {
            host.submit(orders.issue(Command::Attack {
                unit: u.id(),
                target: unit,
            })?)?;
        }
        let mut human = OrderSource::new(MachineId(1), game.next_sequences()[1])?;
        host.submit(human.issue(capture)?)?;
        while game.world().lc4_hacker().is_some() && game.world().tick() < 6000 {
            game.advance(host.seal()?)?;
        }
        let lz = game.world().lc4_lz().unwrap();
        assert!(game.world().lc4_can_replace());
        app.show_frame(TICKS_PER_TURN);
        app.key(KeyCode::Digit3)?;
        assert_eq!(app.single(), Some(lz));
        app.key(KeyCode::KeyB)?;
        assert_eq!(app.inputs, [Command::Produce { unit: lz }]);
        assert!(app.key(KeyCode::KeyB).is_err());
        let w = app.state.as_ref().unwrap().game.world();
        assert_eq!(app.planned_cost(w), w.vehicle_cost(lz));
        app.key(KeyCode::Backspace)?;
        assert!(app.inputs.is_empty());
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_lc3_reveal_and_focus_follow_presented_tick() -> Result<()> {
        let wd = std::path::PathBuf::from(std::env::var("MOON_WD")?);
        let data = crate::Archive::open(&wd)?;
        let (mission, land) = data.mission("!ds_lcmission3")?;
        let (game, _) =
            crate::Session::lc3_with_roster(land, &mission, &data.parameters()?, &data, 12)?;
        let mut state = client().state.unwrap();
        state.player = HUMAN;
        state.game = game.with_fog()?;
        let mut app = App::new(state);
        assert!(app.known_guns().is_empty());
        assert!(app.key(KeyCode::Digit1).is_err());
        app.submit()?;
        app.show_frame(1);
        assert!(app.known_guns().is_empty());
        app.show_frame(2);
        let guns = app.known_guns();
        assert_eq!(guns.len(), 16);
        app.show_frame(TICKS_PER_TURN);
        app.key(KeyCode::Digit3)?;
        let support = app.single().unwrap();
        app.key(KeyCode::Digit2)?;
        assert!(!app.selected.contains(&support));
        let army = app.selected.clone();
        assert!(army.len() > 1);
        app.key(KeyCode::Digit1)?;
        let first = app.camera.focus;
        app.key(KeyCode::Digit1)?;
        assert_ne!(first, app.camera.focus);
        app.key(KeyCode::Digit4)?;
        assert_eq!(app.selected, army);
        let state = app.state.as_ref().unwrap();
        let guide = app.mission_guide(state).unwrap();
        let at = guide.target.unwrap();
        assert!(guns.contains(&at));
        let world = app.visible_world(state);
        assert!(!world.visible(HUMAN, at));
        assert!(world.unit(support).unwrap().weapon_damage().is_none());
        let target = world.visible_unit_at(HUMAN, at).unwrap().id();
        let mut canvas = Canvas::new(1200, 740);
        app.frame(&mut canvas, state);
        app.cursor = app.camera.view(&canvas, world).center(at);
        app.click(PhysicalSize::new(1200, 740), MouseButton::Right)?;
        assert_eq!(app.inputs.len(), army.len());
        assert!(
            app.inputs
                .iter()
                .all(|cmd| matches!(cmd, Command::Attack {target:id,..} if *id == target))
        );
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_lc_lab_shortcuts_production_and_army() -> Result<()> {
        let wd = std::path::PathBuf::from(std::env::var("MOON_WD")?);
        let data = crate::Archive::open(&wd)?;
        let (mission, land) = data.mission("!ds_lcmission1")?;
        let mut state = client().state.unwrap();
        state.game =
            crate::Session::lc(land, &mission, &data.parameters()?, &data, 12)?.with_fog()?;
        state.player = Player(0);
        assert!(super::super::factory_key(&data, &state).is_none());
        let mut invader = App::new(state);
        invader.key(KeyCode::Digit2)?;
        assert_eq!(invader.selected.len(), 28);
        invader.key(KeyCode::Digit4)?;
        let state = invader.state.as_ref().unwrap();
        let crate::Objective::Lc(goal) = state.game.objective() else {
            panic!()
        };
        let guide = invader.mission_guide(state).unwrap();
        assert_eq!(guide.target, Some(goal.target()));
        assert!(!guide.label.contains("RESEARCH CENTER"));
        assert!(
            state
                .game
                .world()
                .visible_units(Player(0))
                .all(|u| u.lc_kind() != Some(12))
        );
        invader.key(KeyCode::Home)?;
        let tank = invader.selected.first().copied().unwrap();
        let world = invader.state.as_ref().unwrap().game.world();
        assert_eq!(
            invader.camera.focus,
            super::super::symbol(world.unit(tank).unwrap()).0
        );
        invader.key(KeyCode::KeyS)?;
        let halt = invader.inputs;
        assert_eq!(halt.len(), 28);
        let mut state = invader.state.unwrap();
        state.player = HUMAN;
        state.remaining = 500;
        let key = super::super::factory_key(&data, &state).unwrap();
        use moon2510::parameters::{LC_DEFENDER, LC_DEFENDER_GUN};
        assert_eq!(key, format!("{LC_DEFENDER} + {LC_DEFENDER_GUN}"));
        let mut app = App::new(state);
        app.key(KeyCode::Digit1)?;
        let first = app.single().unwrap();
        let world = app.state.as_ref().unwrap().game.world();
        assert_eq!(world.unit(first).unwrap().lc_kind(), Some(12));
        assert_eq!(
            app.camera.focus,
            super::super::symbol(world.unit(first).unwrap()).0
        );
        app.key(KeyCode::Digit1)?;
        assert_ne!(app.single(), Some(first));
        assert!(app.key(KeyCode::Digit2).is_err());
        app.submit()?;
        app.show_frame(TICKS_PER_TURN);
        app.key(KeyCode::Digit3)?;
        let unit = app.single().unwrap();
        let w = app.state.as_ref().unwrap().game.world();
        assert_eq!(w.credits(HUMAN), 3000);
        let owner = crate::display::light::resources(w, HUMAN);
        let enemy = crate::display::light::resources(w, Player(0));
        assert!(owner.contains("SUN 100%") && owner.contains("BAT 100%"));
        assert!(!enemy.contains("SUN") && !enemy.contains("BAT"));
        let battery = w.units().find(|u| u.battery().is_some()).unwrap();
        assert!(super::super::selected_text(w, Some(battery.id()), None).contains("BATTERY"));
        let ticks = w.vehicle_ticks(unit);
        let factory = w.unit(unit).unwrap();
        assert!(factory.is_factory());
        assert_eq!(
            super::super::factory_line(w, HUMAN, unit, &key),
            Some(format!(
                "{key}   {} CR   {ticks} TICKS",
                w.vehicle_cost(unit)
            ))
        );
        assert!(super::super::factory_line(w, Player(0), unit, &key).is_none());
        let tile = factory.tiles().find(|&p| p != factory.pos()).unwrap();
        let canvas = Canvas::new(1200, 740);
        app.cursor = app.camera.view(&canvas, w).center(tile);
        app.selected.clear();
        app.click(PhysicalSize::new(1200, 740), MouseButton::Left)?;
        assert_eq!(app.single(), Some(unit));
        app.key(KeyCode::KeyB)?;
        assert_eq!(app.inputs, [Command::Produce { unit }]);
        app.submit()?;
        // The human invader counters the script's initial advance with
        // Stop. This control test is independent of either bot's tactics.
        let game = &mut app.state.as_mut().unwrap().game;
        let mut halt = Some(halt);
        for _ in (TICKS_PER_TURN..usize::from(ticks)).step_by(TICKS_PER_TURN) {
            let mut host = crate::Host::resume(game.next_turn(), game.next_sequences())?;
            if let crate::Objective::Lc(goal) = game.objective()
                && goal.enemy_ai()
                && let Some(orders) = halt.take()
            {
                let mut source =
                    crate::OrderSource::new(crate::MachineId(0), game.next_sequences()[0])?;
                for order in orders {
                    host.submit(source.issue(order)?)?;
                }
            }
            game.advance(host.seal()?)?;
        }
        app.show_frame(TICKS_PER_TURN);
        app.key(KeyCode::Digit2)?;
        let defender = app.single().unwrap();
        let w = app.state.as_ref().unwrap().game.world();
        assert!(w.unit(defender).unwrap().building().is_none());
        assert!(w.credits(HUMAN) > 2300);
        app.key(KeyCode::Digit4)?;
        assert_eq!(app.single(), Some(defender));
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_lc2_targets_use_sight_and_both_armies_exclude_support() -> Result<()> {
        let wd = std::path::PathBuf::from(std::env::var("MOON_WD")?);
        let data = crate::Archive::open(&wd)?;
        let (mission, land) = data.mission("!ds_lcmission2")?;
        let (game, _) =
            crate::Session::lc2_with_roster(land, &mission, &data.parameters()?, &data, 12)?;
        let saved = game.save();
        let size = PhysicalSize::new(1200, 740);
        for player in [Player(0), HUMAN] {
            let mut state = client().state.unwrap();
            state.player = player;
            state.game = crate::Session::restore(game.world().land().clone(), &saved)?;
            let mut app = App::new(state);
            app.cursor = [656., 44.];
            app.click(size, MouseButton::Left)?;
            let base = game.world().unit(app.single().unwrap()).unwrap();
            if player == HUMAN {
                assert!(base.is_power_plant());
            } else {
                assert!(base.is_outpost());
            }
            app.key(KeyCode::Digit3)?;
            let third = app.single().unwrap();
            let u = game.world().unit(third).unwrap();
            if player == HUMAN {
                assert!(u.is_factory());
            } else {
                assert!(u.building().is_none() && u.weapon_damage().is_none());
                app.cursor = app
                    .camera
                    .view(&Canvas::new(1200, 740), game.world())
                    .center(u.pos());
                app.click(size, MouseButton::Right)?;
                assert!(matches!(app.inputs.as_slice(),[Command::Move {unit,..}] if *unit==third));
                app.key(KeyCode::Backspace)?;
            }
            if player == Player(0) {
                let mut flak = 0;
                for _ in 0..13 {
                    app.key(KeyCode::Digit8)?;
                    let gun = game.world().unit(app.single().unwrap()).unwrap();
                    assert!(gun.anti_air_damage().is_some());
                    flak += usize::from(!gun.can_attack_ground());
                }
                assert_eq!(flak, 6);
                for _ in 0..15 {
                    app.key(KeyCode::Digit5)?;
                    assert!(crate::terminal::unarmed(
                        game.world().unit(app.single().unwrap()).unwrap()
                    ));
                }
            }
            app.key(KeyCode::Digit5)?;
            let support = app.single().unwrap();
            assert!(crate::terminal::unarmed(
                game.world().unit(support).unwrap()
            ));
            app.key(KeyCode::Digit2)?;
            let armed = app.selected.len();
            assert!(armed > 0);
            assert!(
                app.selected.iter().all(|&id| game
                    .world()
                    .unit(id)
                    .unwrap()
                    .weapon_damage()
                    .is_some())
            );
            app.selected.insert(support);
            app.key(KeyCode::Digit4)?;
            assert_eq!(crate::display::tests::markers(&app), (true, true));
            let state = app.state.as_ref().unwrap();
            let guide = app.mission_guide(state).unwrap();
            let at = guide.target.unwrap();
            let building = game.world().unit_at(at).unwrap();
            assert!(building.building().is_some() && building.player() != player);
            app.cursor = app
                .camera
                .view(&Canvas::new(1200, 740), game.world())
                .center(at);
            app.click(size, MouseButton::Right)?;
            assert_eq!(app.inputs.len(), armed);
            assert!(app.inputs.iter().all(|cmd| matches!(
                cmd, Command::Attack {unit,target} if *target == building.id() && *unit != support
            )));
            if player == HUMAN {
                app.key(KeyCode::Backspace)?;
                app.submit()?;
                app.show_frame(TICKS_PER_TURN);
                app.key(KeyCode::Digit3)?;
                app.key(KeyCode::KeyB)?;
                assert_eq!(app.inputs, [Command::Produce { unit: third }]);
            }
        }
        let game = game.with_fog()?;
        let crate::Objective::Lc2(goal) = game.objective() else {
            panic!()
        };
        for player in [Player(0), HUMAN] {
            let guide = Guide::lc2(game.world(), goal, player);
            assert_eq!(guide.target, None);
            assert!(guide.label.contains("IN SIGHT 0"));
        }
        Ok(())
    }
}
