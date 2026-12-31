//! Local skirmish selection. A planned order reserves its vehicle until undo
//! or confirmation, even if that order is Stop.
use super::{App, BTreeSet, Command, Result, UnitId};

fn issuer(command: &Command) -> Option<UnitId> {
    match *command {
        Command::Move { unit, .. }
        | Command::Waypoint { unit, .. }
        | Command::AttackMove { unit, .. }
        | Command::Patrol { unit, .. }
        | Command::Attack { unit, .. }
        | Command::Harvest { unit, .. }
        | Command::Construct { unit, .. }
        | Command::CancelConstruction { unit }
        | Command::Stop { unit }
        | Command::Shaft { unit, .. }
        | Command::Enter { unit, .. }
        | Command::Dispatch { unit }
        | Command::Power { unit, .. }
        | Command::Sell { unit, .. }
        | Command::Produce { unit }
        | Command::ProduceCourier { unit }
        | Command::RepeatProduction { unit, .. }
        | Command::FactoryDesign { unit, .. }
        | Command::CancelProduction { unit }
        | Command::Rally { unit, .. } => Some(unit),
        Command::Give { .. }
        | Command::Orbit { .. }
        | Command::PauseProduction { .. }
        | Command::GuardIdle { .. } => None,
    }
}

impl App {
    pub(super) fn pending_idle_guard(&self) -> Option<bool> {
        self.inputs.iter().rev().find_map(|cmd| match *cmd {
            Command::GuardIdle { enabled } => Some(enabled),
            _ => None,
        })
    }

    pub(super) fn toggle_idle_guard(&mut self) -> Result<()> {
        if let Some(state) = &self.state
            && !state.auto
            && state.playback.is_none()
            && !state.finished()
            && state.game.world().can_guard_idle(state.player)
        {
            let current = self
                .pending_idle_guard()
                .unwrap_or_else(|| state.game.world().guard_idle(state.player));
            self.queue(&[Command::GuardIdle { enabled: !current }])?;
        }
        Ok(())
    }

    pub(super) fn next_idle(&mut self) -> Result<()> {
        let Some(state) = &self.state else {
            return Ok(());
        };
        if state.auto
            || state.playback.is_some()
            || state.finished()
            || state.game.objective() != crate::Objective::None
        {
            return Ok(());
        }
        // A move can finish later in the captured turn. Read both the
        // assignment and the camera target from the displayed tick.
        let pending: BTreeSet<_> = self.inputs.iter().filter_map(issuer).collect();
        let world = self.visible_world(state);
        let idle = world.units().filter(|u| {
            u.player() == state.player
                && u.building().is_none()
                && u.command().is_none()
                && !pending.contains(&u.id())
        });
        let current = self.single();
        // Prefer IDs strictly in the requested direction, then wrap.
        let next = if self.shift {
            idle.max_by_key(|u| (current.is_some_and(|id| u.id() < id), u.id()))
        } else {
            idle.min_by_key(|u| (current.is_some_and(|id| u.id() <= id), u.id()))
        }
        .ok_or("No idle vehicles")?;
        self.selected = [next.id()].into();
        if self.camera.layer != next.layer() {
            self.camera.layer = next.layer();
            self.headings
                .observe(world, state.player, self.camera.layer);
        }
        let at = next.pos();
        self.camera.focus = [f32::from(at.x) + 0.5, f32::from(at.y) + 0.5];
        self.camera.following = None;
        self.drag_start = None;
        self.placing = None;
        self.advance = None;
        self.orbital = None;
        Ok(())
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::display::{Building, KeyCode, tests::client};
    use moon2510::{
        land::Land,
        skirmish,
        world::{Player, Pos, World},
    };

    #[test]
    fn cycle_wraps_in_each_direction_without_selecting_allies_or_changing_groups() -> Result<()> {
        let mut state = client().state.unwrap();
        state.game = crate::terminal::team_fixture()?;
        let before = state.game.save();
        let mut app = App::new(state);
        let [a, b] = [1, 2].map(|id| UnitId::new(id).unwrap());
        app.groups[2] = [a, b].into();
        app.selected.clear();
        app.shift = true;
        app.key(KeyCode::KeyI)?;
        assert_eq!(app.single(), Some(b));
        app.shift = false;
        app.key(KeyCode::KeyI)?;
        assert_eq!(app.single(), Some(a));
        app.shift = true;
        app.key(KeyCode::KeyI)?;
        assert_eq!(app.single(), Some(b));
        assert_eq!(app.camera.focus, [3.5, 4.5]);
        app.shift = false;
        app.key(KeyCode::KeyI)?;
        assert_eq!(app.single(), Some(a));
        app.key(KeyCode::Digit2)?;
        assert_eq!(app.selected, BTreeSet::from([a, b]));
        assert_eq!(app.groups[2], app.selected);
        assert!(app.inputs.is_empty() && app.undo.is_empty());
        assert_eq!(app.state.as_ref().unwrap().game.save(), before);
        Ok(())
    }

    #[test]
    fn selection_follows_the_idle_unit_across_layers_and_leaves_target_mode() -> Result<()> {
        let mut state = client().state.unwrap();
        state.game = crate::Session::new(crate::terminal::tunnel_fixture(), 2)?;
        let mut app = App::new(state);
        app.advance = Some(super::super::Advance::Patrol);
        app.drag_start = Some([70., 125.]);
        app.key(KeyCode::KeyI)?;
        assert_eq!(app.camera.layer, moon2510::mission::Layer::Tunnel);
        assert_eq!(app.camera.focus, [5.5, 6.5]);
        assert!(app.advance.is_none() && app.drag_start.is_none());
        app.key(KeyCode::KeyI)?;
        assert_eq!(app.camera.layer, moon2510::mission::Layer::Surface);
        Ok(())
    }

    #[test]
    fn guard_patrol_factories_and_pending_orders_do_not_count_as_idle() -> Result<()> {
        let mut state = client().state.unwrap();
        let mut world = World::new(Land::flat(32, 16)?, 12);
        let me = state.player;
        let to = Pos { x: 3, y: 4 };
        let guard = world.spawn(me, to)?;
        let patrol = world.spawn(me, Pos { x: 5, y: 4 })?;
        let idle = world.spawn(me, Pos { x: 8, y: 4 })?;
        world.spawn_factory(me, Pos { x: 8, y: 8 })?;
        world.spawn(Player(1), Pos { x: 29, y: 12 })?;
        world.issue(me, Command::AttackMove { unit: guard, to })?;
        world.issue(
            me,
            Command::Patrol {
                unit: patrol,
                to: Pos { x: 5, y: 8 },
            },
        )?;
        state.game = crate::Session::new(world, 2)?;
        let mut app = App::new(state);
        app.selected.clear();
        app.key(KeyCode::KeyI)?;
        assert_eq!(app.single(), Some(idle));
        for order in [
            Command::Waypoint {
                unit: idle,
                to: Pos { x: 10, y: 4 },
            },
            Command::Stop { unit: idle },
        ] {
            app.queue(&[order])?;
            app.selected = [guard].into();
            assert!(app.key(KeyCode::KeyI).is_err());
            assert_eq!(app.single(), Some(guard));
            assert_eq!(app.inputs, [order]);
            app.key(KeyCode::Backspace)?;
            app.key(KeyCode::KeyI)?;
            assert_eq!(app.single(), Some(idle));
        }
        Ok(())
    }

    #[test]
    fn idle_selection_waits_for_the_displayed_arrival_and_respects_pending_orders() -> Result<()> {
        let mut state = client().state.unwrap();
        let mut world = World::new(Land::flat(32, 16)?, 12);
        let unit = world.spawn(state.player, Pos { x: 3, y: 5 })?;
        world.spawn(Player(1), Pos { x: 27, y: 5 })?;
        state.game = crate::Session::new(world, 2)?;
        let mut app = App::new(state);
        let to = Pos { x: 7, y: 5 };
        let order = Command::Move { unit, to };
        app.queue(&[order])?;
        app.submit()?;
        app.selected.clear();
        let state = app.state.as_ref().unwrap();
        assert_eq!(state.game.world().unit(unit).unwrap().command(), None);
        assert_eq!(
            app.visible_world(state).unit(unit).unwrap().command(),
            Some(order)
        );
        let focus = app.camera.focus;
        assert!(app.key(KeyCode::KeyI).is_err());
        assert!(app.selected.is_empty());
        assert_eq!(app.camera.focus, focus);

        app.show_frame(3);
        app.queue(&[Command::Stop { unit }])?;
        assert!(app.key(KeyCode::KeyI).is_err());
        app.key(KeyCode::Backspace)?;
        app.key(KeyCode::KeyI)?;
        assert_eq!(app.single(), Some(unit));
        assert_eq!(app.camera.focus, [7.5, 5.5]);
        Ok(())
    }

    #[test]
    fn builder_is_idle_only_before_placement_and_under_manual_control() -> Result<()> {
        let mut state = client().state.unwrap();
        state.game = skirmish::builders(2, 12)?;
        state.auto = true;
        let mut app = App::new(state);
        let unit = app.single().unwrap();
        app.selected.clear();
        app.key(KeyCode::KeyI)?;
        assert!(app.selected.is_empty());
        app.state.as_mut().unwrap().auto = false;
        app.key(KeyCode::KeyI)?;
        assert_eq!(app.single(), Some(unit));
        app.queue(&[Command::Construct {
            unit,
            building: Building::PowerPlant,
            at: Pos { x: 10, y: 9 },
        }])?;
        assert!(app.key(KeyCode::KeyI).is_err());
        app.submit()?;
        assert!(app.inputs.is_empty());
        assert!(app.key(KeyCode::KeyI).is_err());
        Ok(())
    }
}
