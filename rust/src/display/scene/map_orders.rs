//! A minimap gesture targets coordinates only. Check the selected actors
//! before drawing the reticle or dispatching the same gesture on right click.
use crate::display::App;
use moon2510::world::Command;

impl App {
    pub(in crate::display) fn map_order_available(&self, state: &crate::Match) -> bool {
        if self.selected.is_empty()
            || self.placing.is_some()
            || self.orbital.is_some()
            || state.auto
            || state.playback.is_some()
            || state.game.objective() != crate::Objective::None
            || self.displayed_finished(state)
        {
            return false;
        }
        let world = self.visible_world(state);
        // Match click precedence. Advance overrides Ctrl, and Shift prevents
        // a waypoint append. A rally point requires a single producer.
        if self.advance.is_some() {
            return self.can_attack_move(world, state.player);
        }
        let waypoint = self.assign_group && !self.shift;
        let direct = !waypoint && self.single().is_some();
        self.selected.iter().any(|&id| {
            let Some(unit) = world.unit(id) else {
                return false;
            };
            if unit.player() != state.player || unit.layer() != self.camera.layer {
                return false;
            }
            if unit.building().is_some() {
                return direct && world.can_rally(id);
            }
            if waypoint && !world.can_waypoint(id) {
                return false;
            }
            if !unit.is_builder() {
                return true;
            }
            // Group formation filters out busy builders before preview.
            // A direct move can follow cancellation in the same input batch.
            let free = unit.construction().is_none();
            if !free && !direct {
                return false;
            }
            self.inputs
                .iter()
                .rev()
                .find_map(|input| match *input {
                    Command::Construct { unit, .. } if unit == id => Some(false),
                    Command::CancelConstruction { unit } if unit == id => Some(true),
                    _ => None,
                })
                .unwrap_or(free)
        })
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::display::{
        Advance, Canvas, KeyCode, MouseButton, PhysicalSize, TICKS_PER_TURN,
        scene::Minimap,
        tests::{client, client_on},
    };
    use moon2510::{
        land::Land,
        mission::Layer,
        skirmish,
        world::{Building, Pos},
    };

    const SIZE: PhysicalSize<u32> = PhysicalSize::new(1200, 740);

    fn available(app: &App) -> bool {
        app.map_order_available(app.state.as_ref().unwrap())
    }

    fn aim(app: &mut App, to: Pos) {
        let state = app.state.as_ref().unwrap();
        let c = Canvas::new(SIZE.width, SIZE.height);
        let map = Minimap::new(&c, app.visible_world(state).land());
        app.cursor = map.center(to);
    }

    fn reticle_visible(app: &App) -> bool {
        let state = app.state.as_ref().unwrap();
        let land = app.visible_world(state).land();
        let mut mark = Canvas::new(SIZE.width, SIZE.height);
        Minimap::new(&mark, land).reticle(&mut mark, app.cursor, land);
        assert!(!mark.vertices.is_empty());
        let mut frame = Canvas::new(SIZE.width, SIZE.height);
        app.frame(&mut frame, state);
        frame.vertices.windows(mark.vertices.len()).any(|window| {
            window
                .iter()
                .zip(&mark.vertices)
                .all(|(a, b)| a.pos == b.pos && a.color == b.color)
        })
    }

    #[test]
    fn busy_builder_and_completed_plant_cannot_take_map_moves() -> crate::Result<()> {
        let mut state = client().state.unwrap();
        state.game = skirmish::builders(2, 12)?;
        let mut app = App::new(state);
        let unit = app.single().unwrap();
        let at = Pos { x: 10, y: 9 };
        let building = Building::PowerPlant;
        let to = Pos { x: 12, y: 9 };
        aim(&mut app, to);
        assert!(available(&app));
        assert!(reticle_visible(&app));
        app.queue(&[Command::Construct { unit, building, at }])?;
        assert!(!available(&app));
        app.click(SIZE, MouseButton::Right)?;
        assert_eq!(app.inputs.len(), 1);
        app.submit()?;
        app.show_frame(TICKS_PER_TURN);
        assert!(!available(&app));
        app.key(KeyCode::KeyX)?;
        assert!(available(&app));
        app.click(SIZE, MouseButton::Right)?;
        assert_eq!(
            app.inputs,
            [
                Command::CancelConstruction { unit },
                Command::Move { unit, to }
            ]
        );
        app.key(KeyCode::Backspace)?;
        app.key(KeyCode::Backspace)?;
        assert!(!available(&app));
        for _ in 1..4 {
            app.submit()?;
        }
        app.show_frame(TICKS_PER_TURN);
        let world = app.visible_world(app.state.as_ref().unwrap());
        let plant = world.unit_at(at).unwrap().id();
        app.selected = [plant].into();
        assert!(!available(&app));
        assert!(!reticle_visible(&app));
        app.click(SIZE, MouseButton::Right)?;
        assert!(app.inputs.is_empty());
        app.selected.insert(unit);
        assert!(available(&app));
        Ok(())
    }

    #[test]
    fn rally_and_mixed_selections_follow_the_current_gesture() -> crate::Result<()> {
        let mut app = client_on(Land::flat(96, 96)?);
        let state = app.state.as_ref().unwrap();
        let world = app.visible_world(state);
        let vehicle = app.single().unwrap();
        let factory = world
            .units()
            .find(|u| u.player() == state.player && u.is_factory())
            .unwrap()
            .id();
        let enemy = world
            .units()
            .find(|u| u.player() != state.player)
            .unwrap()
            .id();
        let to = Pos { x: 22, y: 50 };
        aim(&mut app, to);
        app.selected = [enemy].into();
        assert!(!available(&app));
        app.selected = [factory].into();
        assert!(available(&app));
        app.assign_group = true;
        assert!(!available(&app));
        app.click(SIZE, MouseButton::Right)?;
        assert!(app.inputs.is_empty());
        app.shift = true;
        app.click(SIZE, MouseButton::Right)?;
        assert_eq!(
            app.inputs,
            [Command::Rally {
                unit: factory,
                to: Some(to)
            }]
        );
        app.shift = false;
        app.selected.extend([enemy, vehicle]);
        assert!(available(&app));
        app.click(SIZE, MouseButton::Right)?;
        assert_eq!(app.inputs[1], Command::Waypoint { unit: vehicle, to });
        for kind in [Advance::AttackMove, Advance::Patrol] {
            app.advance = Some(kind);
            app.selected.remove(&vehicle);
            assert!(!available(&app));
            app.selected.insert(vehicle);
            assert!(available(&app));
            app.click(SIZE, MouseButton::Right)?;
            assert!(app.advance.is_none());
        }
        assert_eq!(app.inputs[2], Command::AttackMove { unit: vehicle, to });
        assert_eq!(app.inputs[3], Command::Patrol { unit: vehicle, to });
        Ok(())
    }

    #[test]
    fn tunnel_movement_requires_the_current_layer_and_disallows_waypoints() -> crate::Result<()> {
        let mut state = client().state.unwrap();
        let world = crate::terminal::tunnel_fixture();
        let unit = world
            .units()
            .find(|u| u.layer() == Layer::Tunnel)
            .unwrap()
            .id();
        state.game = crate::Session::new(world, 2)?;
        let mut app = App::new(state);
        app.selected = [unit].into();
        assert!(!available(&app));
        app.camera.layer = Layer::Tunnel;
        assert!(available(&app));
        app.assign_group = true;
        assert!(!available(&app));
        app.shift = true;
        assert!(available(&app));
        Ok(())
    }
}
