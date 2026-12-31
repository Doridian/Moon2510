//! The dock selects a shortcut. Only App::key may actually change an order.
mod tooltip;
use super::button;
use crate::{
    Match, Objective,
    display::{Advance, App, Canvas, KeyCode, scene},
};
use moon2510::world::{Building, Command, Unit, World};
use std::borrow::Cow;

const SIDE: usize = 4;
const GAP: f32 = 4.;
const SHORTCUTS: [(KeyCode, &str); 10] = [
    (KeyCode::Digit0, "0 SHIP"),
    (KeyCode::Digit1, "1 BUILDER"),
    (KeyCode::Digit2, "2 BASE"),
    (KeyCode::Digit3, "3 FACTORY"),
    (KeyCode::Digit4, "4 CARRIER"),
    (KeyCode::Digit5, ""),
    (KeyCode::Digit6, ""),
    (KeyCode::Digit7, ""),
    (KeyCode::Digit8, "8 AA"),
    (KeyCode::Digit9, "9 AIRCRAFT"),
];

fn saved_group(app: &App, state: &Match, world: &World, digit: usize) -> bool {
    app.groups[digit]
        .iter()
        .any(|&id| world.unit(id).is_some_and(|u| u.player() == state.player))
}

struct Choice {
    key: KeyCode,
    label: Cow<'static, str>,
    pressed: bool,
}

#[derive(Default)]
struct Grid([Option<Choice>; SIDE * SIDE]);

impl Grid {
    fn set(
        &mut self,
        slot: usize,
        key: KeyCode,
        label: impl Into<Cow<'static, str>>,
        pressed: bool,
    ) {
        self.0[slot] = Some(Choice {
            key,
            label: label.into(),
            pressed,
        });
    }

    fn cell([x, y, width, height]: [f32; 4], slot: usize) -> [f32; 4] {
        let dx = (width + GAP) / SIDE as f32;
        let dy = (height + GAP) / SIDE as f32;
        [
            x + dx * (slot % SIDE) as f32,
            y + dy * (slot / SIDE) as f32,
            dx - GAP,
            dy - GAP,
        ]
    }

    fn builder(&mut self, app: &App, world: &World, builder: &Unit) {
        use KeyCode::*;
        let unit = builder.id();
        if app
            .inputs
            .iter()
            .any(|cmd| matches!(cmd, Command::Construct { unit: id, .. } if *id == unit))
        {
            return;
        }
        if builder.construction().is_some()
            && !app.inputs.contains(&Command::CancelConstruction { unit })
        {
            if app.placing.is_none()
                && let Some(refund) = world.construction_refund(unit)
            {
                self.set(0, KeyX, format!("X ABORT +{refund}"), false);
            }
            return;
        }
        for (slot, (key, name)) in [
            (KeyP, "P PLANT"),
            (KeyF, "F FACTORY"),
            (KeyH, "H BASE"),
            (KeyM, "M MINE"),
            (KeyR, "R REFINERY"),
            (KeyK, "K TOWER"),
        ]
        .into_iter()
        .enumerate()
        {
            let Some(kind) = scene::build_key(world, key) else {
                continue;
            };
            if let Some(price) = world.construction_cost(kind)
                && !scene::already_built(world, builder.player(), kind)
            {
                self.set(
                    slot,
                    key,
                    format!("{name} {price}"),
                    app.placing == Some(kind),
                );
            }
        }
        self.set(9, KeyS, "S STOP", false);
    }

    fn building(&mut self, app: &App, world: &World, site: &Unit) {
        use KeyCode::*;
        let id = site.id();
        let mut power = world.power_enabled(id);
        let mut selling = site.sale_ticks().is_some();
        for &order in &app.inputs {
            match order {
                Command::Power { unit, enabled } if unit == id => power = enabled,
                Command::Sell { unit, enabled } if unit == id => selling = enabled,
                _ => {}
            }
        }
        if world.can_switch_power(id) {
            self.set(
                4,
                KeyO,
                if power { "O POWER OFF" } else { "O POWER ON" },
                !power,
            );
        }
        if let Some(refund) = world.sale_price(id) {
            if selling {
                self.set(5, KeyY, "Y KEEP", true);
            } else {
                self.set(5, KeyY, format!("Y SELL +{refund}"), false);
            }
        }
        if !world.skirmish_producer(id) {
            return;
        }
        let Some((queued, _)) = site.production() else {
            return;
        };
        let plan = app.queue_preview(id, usize::from(queued));
        let repeat = plan.repeat.unwrap_or_else(|| world.repeat_production(id));
        let courier = App::courier_after(world, id, &app.inputs);
        let airfield = world.is_airfield(id);
        if !airfield {
            let product = if site.is_factory() {
                "VEHICLE"
            } else {
                "CARRIER"
            };
            self.set(
                0,
                KeyB,
                format!("B {product} {}", world.vehicle_cost(id)),
                false,
            );
            if !courier {
                self.set(3, KeyV, "V REPEAT", repeat);
            }
        }
        if let Some((price, _)) = world.courier_terms(id) {
            self.set(
                usize::from(!airfield),
                KeyC,
                format!("C COURIER {price}"),
                courier,
            );
        }
        if plan.total != 0 {
            self.set(2, KeyX, "X CANCEL ONE", false);
        } else if site.is_factory()
            && let Some(alternate) = world.factory_choice(site.player())
            && let Some((cost, _)) = world.factory_choice_terms(!alternate)
        {
            let pending = app
                .inputs
                .iter()
                .any(|cmd| matches!(cmd, Command::FactoryDesign { .. }));
            let line = if alternate { "DEFAULT" } else { "ALT" };
            self.set(2, KeyD, format!("D {line} {cost}"), pending);
        }
    }

    fn shortcuts(&mut self, app: &App, state: &Match, world: &World) {
        let mut present = [false; 10];
        for u in world.units().filter(|u| u.player() == state.player) {
            if world.builder_skirmish() {
                present[1] |= u.is_builder();
                present[2] |= !u.is_outpost() && u.building() == Some(Building::Base);
                present[3] |= u.is_factory();
                present[4] |= u.is_carrier();
            }
            present[0] |= u.is_ship();
            present[8] |= u.anti_air_damage().is_some();
            present[9] |= u.is_aircraft();
        }
        let mut slot = 12;
        let order = if world.builder_skirmish() {
            [1, 2, 3, 4, 8, 9, 0, 5, 6, 7]
        } else {
            [0, 8, 9, 1, 2, 3, 4, 5, 6, 7]
        };
        for digit in order {
            let (key, label) = SHORTCUTS[digit];
            // Assigned control groups take priority over the selection shortcuts.
            let saved = saved_group(app, state, world, digit);
            if app.assign_group {
                if app.selected.is_empty() && !saved {
                    continue;
                }
                let verb = if app.selected.is_empty() {
                    "CLEAR"
                } else {
                    "SET"
                };
                self.set(slot, key, format!("{digit} {verb} GROUP"), false);
            } else if saved {
                self.set(slot, key, format!("{digit} GROUP"), false);
            } else if present[digit] {
                self.set(slot, key, label, false);
            } else {
                continue;
            }
            slot += 1;
            if slot == self.0.len() {
                break;
            }
        }
    }
}

impl App {
    fn dock_grid(&self, state: &Match) -> Grid {
        use KeyCode::*;
        let mut grid = Grid::default();
        let world = self.visible_world(state);
        let owned = |id| {
            world
                .unit(id)
                .filter(|u| u.player() == state.player && u.layer() == self.camera.layer)
        };
        if let Some(unit) = self.single().and_then(owned).filter(|u| u.is_builder()) {
            grid.builder(self, world, unit);
        } else if let Some(unit) = self
            .single()
            .and_then(owned)
            .filter(|u| u.building().is_some())
        {
            grid.building(self, world, unit);
        } else if self
            .selected
            .iter()
            .any(|&id| owned(id).is_some_and(|u| u.building().is_none()))
        {
            if self.can_attack_move(world, state.player) {
                grid.set(
                    0,
                    KeyA,
                    "A ATTACK MOVE",
                    self.advance == Some(Advance::AttackMove),
                );
                grid.set(1, KeyQ, "Q PATROL", self.advance == Some(Advance::Patrol));
                grid.set(2, KeyW, "W HOLD", false);
            }
            grid.set(3, KeyS, "S STOP", false);
        }
        grid.set(
            8,
            KeyI,
            if self.shift {
                "I PREV IDLE"
            } else {
                "I NEXT IDLE"
            },
            false,
        );
        grid.shortcuts(self, state, world);
        if let Some(gift) = self.gift(state) {
            // Keep the recipient next to the actual transfer amount even
            // when there is just one ally and cycling is unnecessary.
            grid.set(
                6,
                KeyG,
                format!("G TO P{} +{}", gift.to.0, gift.amount()),
                false,
            );
            if gift.next != gift.to {
                grid.set(7, KeyT, format!("T TO P{} >", gift.to.0), false);
            }
        }
        if world.can_guard_idle(state.player) {
            let enabled = self
                .pending_idle_guard()
                .unwrap_or_else(|| world.guard_idle(state.player));
            grid.set(10, KeyJ, "J IDLE GUARD", enabled);
        }
        if world.can_pause_production(state.player) {
            let paused = self.planned_production_pause(world, state.player);
            grid.set(
                11,
                KeyU,
                if paused {
                    "U RESUME PROD"
                } else {
                    "U PAUSE PROD"
                },
                paused,
            );
        }
        grid
    }

    fn shows_dock_commands(&self, c: &Canvas, state: &Match) -> bool {
        !c.no_hud
            && !state.auto
            && state.playback.is_none()
            && state.game.objective() == Objective::None
            && !self.help_open
            && !self.bookmarks.open
            && !self.displayed_finished(state)
    }

    pub(super) fn dock_tooltip(
        &self,
        c: &mut Canvas,
        state: &Match,
        area: [f32; 4],
        cursor: [f32; 2],
    ) {
        if self.dock.panel
            && !self.dock.menu
            && self.dock.leave != super::Leave::Confirm
            && self.grab.is_none()
            && !self.panning_map
            && self.drag_start.is_none()
            && super::inside(area, cursor)
            && !state.finished()
            && self.shows_dock_commands(c, state)
        {
            tooltip::draw(self, c, state, area, cursor);
        }
    }

    pub(super) fn dock_commands(
        &self,
        c: &mut Canvas,
        state: &Match,
        area: [f32; 4],
        cursor: [f32; 2],
    ) -> Option<KeyCode> {
        if !self.shows_dock_commands(c, state) {
            return None;
        }
        let mut hit = None;
        for (slot, choice) in self.dock_grid(state).0.into_iter().enumerate() {
            if let Some(choice) = choice
                && button(
                    c,
                    Grid::cell(area, slot),
                    cursor,
                    &choice.label,
                    choice.pressed,
                )
            {
                hit = Some(choice.key);
            }
        }
        hit.filter(|_| !state.finished())
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::{Result, display::tests::client};
    use KeyCode::*;
    use moon2510::{skirmish, world::Player};

    const AREA: [f32; 4] = [10., 40., 464., 144.];

    fn hit(app: &App, at: [f32; 2]) -> Option<KeyCode> {
        app.dock_commands(
            &mut Canvas::new(1200, 740),
            app.state.as_ref().unwrap(),
            AREA,
            at,
        )
    }

    fn key(app: &App, slot: usize) -> Option<KeyCode> {
        let [x, y, w, h] = Grid::cell(AREA, slot);
        hit(app, [x + w / 2., y + h / 2.])
    }

    fn click(app: &mut App, slot: usize, expected: KeyCode) -> Result<()> {
        let action = key(app, slot);
        assert_eq!(action, Some(expected));
        app.key(action.unwrap())
    }

    fn pressed(app: &App, slot: usize) -> bool {
        app.dock_grid(app.state.as_ref().unwrap()).0[slot]
            .as_ref()
            .unwrap()
            .pressed
    }

    #[test]
    fn production_tracks_the_unsubmitted_queue_and_toggles() -> Result<()> {
        let mut app = client();
        let state = app.state.as_ref().unwrap();
        let before = state.game.save();
        let unit = state
            .game
            .world()
            .units()
            .find(|u| u.player() == state.player && u.is_factory())
            .unwrap()
            .id();
        app.selected = [unit].into();
        assert_eq!(key(&app, 2), None);
        let [x, y, w, _] = Grid::cell(AREA, 0);
        assert_eq!(hit(&app, [x + w + GAP / 2., y + 1.]), None);
        click(&mut app, 0, KeyB)?;
        assert_eq!(app.inputs, [Command::Produce { unit }]);
        click(&mut app, 3, KeyV)?;
        assert!(pressed(&app, 3));
        click(&mut app, 2, KeyX)?;
        assert!(!pressed(&app, 3));
        assert_eq!(key(&app, 2), None);
        app.key(Backspace)?;
        assert!(pressed(&app, 3));
        assert_eq!(key(&app, 2), Some(KeyX));
        click(&mut app, 10, KeyJ)?;
        click(&mut app, 11, KeyU)?;
        assert!(pressed(&app, 10) && pressed(&app, 11));
        assert_eq!(before, app.state.as_ref().unwrap().game.save());
        Ok(())
    }

    #[test]
    fn selecting_a_group_allows_attack_orders_but_never_foreign_controls() -> Result<()> {
        let mut app = client();
        let state = app.state.as_ref().unwrap();
        let world = state.game.world();
        let vehicle = world
            .units()
            .find(|u| u.player() == state.player && world.can_attack_move(u.id()))
            .unwrap()
            .id();
        let enemy = world
            .units()
            .find(|u| u.player() != state.player && u.is_factory())
            .unwrap()
            .id();
        app.selected = [vehicle].into();
        app.assign_group = true;
        click(&mut app, 12, Digit0)?;
        app.assign_group = false;
        app.selected.clear();
        click(&mut app, 12, Digit0)?;
        assert_eq!(app.single(), Some(vehicle));
        click(&mut app, 0, KeyA)?;
        assert!(pressed(&app, 0));
        app.key(Backspace)?;
        assert!(app.advance.is_none() && app.inputs.is_empty());
        app.selected = [enemy].into();
        for slot in 0..6 {
            assert_eq!(key(&app, slot), None);
        }
        app.state.as_mut().unwrap().auto = true;
        assert_eq!(key(&app, 8), None);
        let state = app.state.as_mut().unwrap();
        state.auto = false;
        state.remaining = 0;
        assert_eq!(key(&app, 8), None);
        Ok(())
    }

    #[test]
    fn builder_placement_and_teammate_gifts_share_the_dock() -> Result<()> {
        let mut state = client().state.unwrap();
        state.game = skirmish::builders(4, 12)?.with_teams(&[15, 15, 0, 15])?;
        let mut app = App::new(state);
        click(&mut app, 12, Digit1)?;
        assert_eq!(key(&app, 5), None);
        click(&mut app, 0, KeyP)?;
        assert_eq!(app.placing, Some(Building::PowerPlant));
        assert!(pressed(&app, 0));
        app.key(Backspace)?;
        assert!(app.placing.is_none());
        click(&mut app, 7, KeyT)?;
        click(&mut app, 6, KeyG)?;
        assert_eq!(
            app.inputs,
            [Command::Give {
                to: Player(3),
                amount: 100
            }]
        );
        app.key(Backspace)?;
        assert!(app.inputs.is_empty());
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn placed_airfields_and_mixed_factories_offer_different_jobs() -> Result<()> {
        let mut state = client().state.unwrap();
        state.game = crate::terminal::placed_solar_fixture()?;
        let mut app = App::new(state);
        for airfield in [true, false] {
            let state = app.state.as_mut().unwrap();
            let world = state.game.world();
            let site = world
                .units()
                .find(|u| {
                    world.is_airfield(u.id()) == airfield && world.courier_terms(u.id()).is_some()
                })
                .unwrap();
            state.player = site.player();
            app.selected = [site.id()].into();
            assert_eq!(key(&app, 0), Some(if airfield { KeyC } else { KeyB }));
            assert_eq!(key(&app, 1), (!airfield).then_some(KeyC));
            assert_eq!(key(&app, 3), (!airfield).then_some(KeyV));
            assert_eq!(key(&app, 4), Some(KeyO));
            assert_eq!(key(&app, 5), None);
        }
        Ok(())
    }
}
