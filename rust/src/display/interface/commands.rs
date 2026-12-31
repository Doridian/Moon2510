//! The dock selects a shortcut. Only App::key may actually change an order.
mod tooltip;
use super::{GOLD, button, frame, inside, label};
use crate::{
    Match, Objective,
    display::{Advance, App, Canvas, KeyCode, scene},
};
use moon2510::{
    turns::ORDERS_PER_MACHINE,
    world::{Building, Command, QUEUE_LIMIT, Unit, World},
};
use std::borrow::Cow;

const SIDE: usize = 4;
const GAP: f32 = 4.;
pub(super) const SHORTCUTS: [(KeyCode, &str); 10] = [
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

pub(super) fn present_shortcuts(state: &Match, world: &World) -> [bool; 10] {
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
    present
}

fn saved_group(app: &App, state: &Match, world: &World, digit: usize) -> bool {
    app.groups[digit]
        .iter()
        .any(|&id| world.unit(id).is_some_and(|u| u.player() == state.player))
}

struct Choice {
    key: KeyCode,
    label: Cow<'static, str>,
    pressed: bool,
    blocked: Option<Cow<'static, str>>,
    // A blocked purchase can still have a valid right-click refund.
    refund: Option<u32>,
}

impl Choice {
    fn block_if(&mut self, blocked: bool, reason: &'static str) -> &mut Self {
        if blocked && self.blocked.is_none() {
            self.blocked = Some(reason.into());
        }
        self
    }

    fn price(&mut self, balance: u32, cost: u32) {
        if self.blocked.is_none() && balance < cost {
            self.blocked = Some(format!("Need {} more credits.", cost - balance).into());
        }
    }

    fn draw(&self, c: &mut Canvas, rect: [f32; 4], cursor: [f32; 2]) -> bool {
        if self.blocked.is_none() {
            return button(c, rect, cursor, &self.label, self.pressed);
        }
        // A recessed button never dispatches its primary action.
        frame(c, 35, 0, rect);
        let color = if inside(rect, cursor) || (self.key == KeyCode::KeyD && self.pressed) {
            GOLD
        } else {
            scene::MUTED
        };
        // The recessed frame has wider side rails than an active button.
        // Keep the entire cell available for hover and right-click refunds.
        let [x, y, w, h] = rect;
        label(c, [x + 9., y, w - 18., h], &self.label, color);
        false
    }
}

impl App {
    // A switch on another site can release capacity or disconnect this producer.
    // Only copy the displayed world when we have a grid change to resolve.
    // None means a pending switch could not be applied to this frame.
    pub(super) fn planned_supply(&self, world: &World, site: &Unit) -> Option<bool> {
        self.grid_supply(world, site.player())(site.id())
    }

    // A roster with several plants needs just one copy of the displayed
    // world, even when every row previews a pending power change.
    pub(super) fn grid_supply<'a>(
        &self,
        world: &'a World,
        player: moon2510::world::Player,
    ) -> impl Fn(moon2510::world::UnitId) -> Option<bool> + use<'a> {
        let mut switches = self
            .inputs
            .iter()
            .filter(|cmd| matches!(cmd, Command::Power { .. }))
            .peekable();
        let preview = switches.peek().is_some().then(|| {
            let mut plan = world.preview_orders(player, world);
            for &switch in switches {
                plan.push(switch).ok()?;
            }
            Some(plan)
        });
        move |id| match &preview {
            Some(plan) => plan.as_ref().map(|p| p.powered(id)),
            None => Some(world.powered(id)),
        }
    }

    pub(in crate::display) fn purchase_power(
        &self,
        world: &World,
        site: &Unit,
    ) -> Option<&'static str> {
        let id = site.id();
        let pending = self.pending_power(id);
        if pending == Some(false) {
            return Some("POWER OFF QUEUED");
        }
        if world.can_switch_power(id) && !pending.unwrap_or_else(|| world.power_enabled(id)) {
            return Some("Power is off. Press O to turn it on.");
        }
        match self.planned_supply(world, site) {
            Some(true) => None,
            Some(false) => Some("No power supply. Check your grid and other loads."),
            None => Some("Power order unavailable. Undo or advance the turn."),
        }
    }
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
    ) -> &mut Choice {
        self.0[slot].insert(Choice {
            key,
            label: label.into(),
            pressed,
            blocked: None,
            refund: None,
        })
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

    fn slot(area: [f32; 4], cursor: [f32; 2]) -> Option<usize> {
        (0..SIDE * SIDE).find(|&i| inside(Self::cell(area, i), cursor))
    }

    fn builder(&mut self, app: &App, world: &World, builder: &Unit) {
        use KeyCode::*;
        let unit = builder.id();
        let pending = app
            .inputs
            .iter()
            .any(|cmd| matches!(cmd, Command::Construct { unit: id, .. } if *id == unit));
        let active = builder.construction().is_some()
            && !app.inputs.contains(&Command::CancelConstruction { unit });
        let balance = app.available(world, builder.player());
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
            if let Some(price) = world.construction_cost(kind) {
                self.set(
                    slot,
                    key,
                    format!("{name} {price}"),
                    app.placing == Some(kind),
                )
                .block_if(pending, "Site queued. Backspace undoes the last order.")
                .block_if(active, "Builder busy. Wait or press X to abort.")
                .block_if(
                    scene::already_built(world, builder.player(), kind),
                    "You already have this building.",
                )
                .price(balance, price);
            }
        }
        if active
            && !pending
            && let Some(refund) = world.construction_refund(unit)
        {
            self.set(0, KeyX, format!("X ABORT +{refund}"), false)
                .block_if(
                    app.placing.is_some(),
                    "Backspace cancels the placement preview.",
                );
        } else if !pending {
            self.set(9, KeyS, "S STOP", false);
        }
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
        let queued = site.production().map_or(0, |(n, _)| usize::from(n));
        let plan = app.queue_preview(id, queued);
        let repeat = plan.repeat.unwrap_or_else(|| world.repeat_production(id));
        if let Some(refund) = world.sale_price(id) {
            if selling {
                self.set(5, KeyY, "Y KEEP", true);
            } else {
                self.set(5, KeyY, format!("Y SELL +{refund}"), false)
                    .block_if(
                        plan.total != 0,
                        "X cancels one paid order. Clear the queue first.",
                    )
                    .block_if(repeat, "Turn off repeat production with V first.");
            }
        }
        if !world.skirmish_producer(id) || site.production().is_none() {
            return;
        }
        if let Some(rally) = app.selected_rally() {
            self.set(9, KeyR, "R SHOW RALLY", false).blocked = rally.blocked().map(Into::into);
        }
        let courier = App::courier_after(world, id, &app.inputs);
        let airfield = world.is_airfield(id);
        let balance = app.available(world, site.player());
        let switching = site.is_factory()
            && app
                .inputs
                .iter()
                .any(|cmd| matches!(cmd, Command::FactoryDesign { .. }));
        let purchase = if switching {
            Some("Confirm the design change before ordering.")
        } else if selling {
            Some("Cancel the sale with Y first.")
        } else if courier {
            Some("Courier in production. X cancels the order.")
        } else if plan.total >= usize::from(QUEUE_LIMIT) {
            Some("Queue full. X cancels the last order.")
        } else {
            app.purchase_power(world, site)
        };
        if !airfield {
            let product = if site.is_factory() {
                "VEHICLE"
            } else {
                "CARRIER"
            };
            let price = world.vehicle_cost(id);
            let buy = self.set(0, KeyB, format!("B {product} {price}"), false);
            buy.blocked = purchase.map(Into::into);
            buy.price(balance, price);
            self.set(3, KeyV, "V REPEAT", repeat)
                .block_if(courier, "Couriers cannot repeat. X cancels the order.")
                .block_if(selling && !repeat, "Cancel the sale with Y first.");
        }
        if let Some((price, _)) = world.courier_terms(id) {
            let buy = self.set(
                usize::from(!airfield),
                KeyC,
                format!("C COURIER {price}"),
                courier,
            );
            buy.blocked = purchase.map(Into::into);
            buy.block_if(repeat, "Turn off repeat with V before ordering a courier.")
                .block_if(plan.total != 0, "A courier requires an empty queue.")
                .price(balance, price);
        }
        if let Some(switch) = app.factory_switch(world, site)
            && let Some(alternate) = world.factory_choice(site.player())
            && let Some((cost, _)) = world.factory_choice_terms(!alternate)
        {
            // Keep both designs in fixed positions, even when a switch is
            // confirmed while the pointer is still over the selected line.
            // D toggles, so only the other product may dispatch that key.
            let current = if alternate { "NOW ALT" } else { "NOW DEFAULT" };
            self.set(1 + usize::from(alternate), KeyD, current, true)
                .blocked = Some("Current factory design.".into());
            let target = if alternate { "DEFAULT" } else { "ALT" };
            let caption = if switching {
                format!("NEXT {target}")
            } else {
                format!("D {target} {cost}")
            };
            let design = self.set(1 + usize::from(!alternate), KeyD, caption, switching);
            design.blocked = switch.blocked.map(Into::into);
        } else {
            let cancel = self
                .set(2, KeyX, "X CANCEL ONE", false)
                .block_if(plan.total == 0, "No paid orders in this queue.")
                .block_if(switching, "Confirm the design change before cancelling.");
            // X removes the tail, regardless of which product the pointer
            // is over. Only offer it on the matching line after pending
            // orders. At an LC factory B and C share an exclusive queue.
            let active = if courier { KeyC } else { KeyB };
            if cancel.blocked.is_none()
                && let Some(product) = self.0.iter_mut().flatten().find(|v| v.key == active)
            {
                product.refund = if courier {
                    world.courier_terms(id).map(|(price, _)| price)
                } else {
                    Some(world.vehicle_cost(id))
                };
            }
        }
    }

    fn shortcuts(&mut self, app: &App, state: &Match, world: &World) {
        let present = present_shortcuts(state, world);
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
            if let Some(route) = self.selected_haul() {
                grid.set(9, KeyR, route.label(self.shift), false).blocked =
                    route.blocked(self.shift).map(Into::into);
            }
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
            let label = if self.shift {
                format!("G SET {}", gift.next_amount())
            } else {
                format!("G TO P{} +{}", gift.to.0, gift.amount())
            };
            grid.set(6, KeyG, label, false)
                .block_if(gift.amount() == 0, "No credits available to send.");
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
        if self.inputs.len() >= ORDERS_PER_MACHINE as usize {
            for choice in grid.0.iter_mut().flatten() {
                choice.refund = None;
                let sends_order = matches!(
                    choice.key,
                    KeyB | KeyC | KeyD | KeyJ | KeyO | KeyS | KeyU | KeyV | KeyW | KeyX | KeyY
                ) || (choice.key == KeyG && !self.shift)
                    || (scene::build_key(world, choice.key).is_some()
                        && !(choice.key == KeyR
                            && (self.selected_rally().is_some()
                                || self.selected_haul().is_some())));
                choice.block_if(
                    sends_order,
                    "Order limit reached. Undo or advance the turn.",
                );
            }
        }
        grid
    }

    fn manual_dock_commands(&self, state: &Match) -> bool {
        !state.auto
            && state.playback.is_none()
            && state.game.objective() == Objective::None
            && !self.help_open
            && !self.bookmarks.open
            && !self.displayed_finished(state)
    }

    pub(super) fn shows_dock_commands(&self, c: &Canvas, state: &Match) -> bool {
        !c.no_hud && self.manual_dock_commands(state)
    }

    fn command_pointer_active(&self, state: &Match) -> bool {
        self.dock.panel
            && !self.dock.menu
            && self.save_dialog.is_none()
            && self.options.is_none()
            && self.dock.leave != super::Leave::Confirm
            && self.grab.is_none()
            && !self.panning_map
            && self.drag_start.is_none()
            && !state.finished()
            && self.manual_dock_commands(state)
    }

    pub(super) fn dock_refund(&self, state: &Match, area: [f32; 4], cursor: [f32; 2]) -> bool {
        let Some(slot) = Grid::slot(area, cursor) else {
            return false;
        };
        self.command_pointer_active(state)
            && self.dock_grid(state).0[slot]
                .as_ref()
                .is_some_and(|choice| choice.refund.is_some())
    }

    pub(super) fn dock_tooltip(
        &self,
        c: &mut Canvas,
        state: &Match,
        area: [f32; 4],
        cursor: [f32; 2],
    ) {
        if !c.no_hud && inside(area, cursor) && self.command_pointer_active(state) {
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
                && choice.draw(c, Grid::cell(area, slot), cursor)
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
    use crate::{
        Result,
        display::{TICKS_PER_TURN, tests::client},
    };
    use KeyCode::*;
    use moon2510::{skirmish, world::Player};

    const AREA: [f32; 4] = [10., 40., 464., 144.];

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_blocked_commands_clear_the_recessed_border() -> Result<()> {
        let data = crate::archive(std::env::var("MOON_WD")?)?;
        let rect = Grid::cell(AREA, 2);
        let [left, top, width, _] = rect;
        for scheme in ["EDsolid", "UCSsolid", "LC"] {
            let skin = crate::display::interface::Interface::load(&data, scheme)?.into();
            for (w, h) in [(600, 370), (1280, 800), (2400, 1480)] {
                let mut c = Canvas::new(w, h);
                c.attach_interface(&skin);
                frame(&mut c, 35, 0, rect);
                let start = c.vertices.len();
                for (key, text) in [(KeyX, "X CANCEL ONE"), (KeyR, "R SHOW RALLY")] {
                    c.vertices.clear();
                    let choice = Choice {
                        key,
                        label: text.into(),
                        pressed: false,
                        blocked: Some("Unavailable".into()),
                        refund: None,
                    };
                    assert!(!choice.draw(&mut c, rect, [left + 1., top + 1.]));
                    assert!(c.vertices.len() > start);
                    for v in &c.vertices[start..] {
                        let x = (v.pos[0] + 1.) * 0.5 * c.w;
                        assert!(
                            (left + 8. ..=left + width - 8.).contains(&x),
                            "{scheme} {text} at {x}"
                        );
                    }
                }
            }
        }
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_active_commands_keep_their_text_inside_the_frame() -> Result<()> {
        let data = crate::archive(std::env::var("MOON_WD")?)?;
        let rect = Grid::cell(AREA, 2);
        let [left, _, width, _] = rect;
        for scheme in ["EDsolid", "UCSsolid", "LC"] {
            let skin = crate::display::interface::Interface::load(&data, scheme)?.into();
            for (w, h) in [(600, 370), (1280, 800), (2400, 1480)] {
                let mut c = Canvas::new(w, h);
                c.attach_interface(&skin);
                frame(&mut c, 3, 0, rect);
                let start = c.vertices.len();
                for text in ["B VEHICLE 400", "J IDLE GUARD", "U PAUSE PROD"] {
                    c.vertices.clear();
                    button(&mut c, rect, [f32::NAN; 2], text, false);
                    assert!(c.vertices.len() > start);
                    for v in &c.vertices[start..] {
                        let x = (v.pos[0] + 1.) * 0.5 * c.w;
                        assert!(
                            (left + 5. ..=left + width - 5.).contains(&x),
                            "{scheme} {text} at {x}"
                        );
                    }
                }
            }
        }
        Ok(())
    }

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

    fn refund(app: &App, slot: usize) -> Option<u32> {
        let state = app.state.as_ref().unwrap();
        let [x, y, w, h] = Grid::cell(AREA, slot);
        let hit = app.dock_refund(state, AREA, [x + w / 2., y + h / 2.]);
        hit.then(|| {
            app.dock_grid(state).0[slot]
                .as_ref()
                .unwrap()
                .refund
                .unwrap()
        })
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

    fn blocked(app: &App, slot: usize, expected: KeyCode, reason: &str) {
        let state = app.state.as_ref().unwrap();
        let grid = app.dock_grid(state);
        let choice = grid.0[slot].as_ref().unwrap();
        assert_eq!(choice.key, expected);
        let [_, hint] = tooltip::explain(app, state, choice).unwrap();
        assert!(hint.contains(reason), "{hint}");
        assert_eq!(key(app, slot), None);
    }

    #[test]
    fn harvest_camera_follows_the_local_order_and_does_not_guess_among_factories() -> Result<()> {
        use moon2510::{
            land::Land,
            session::Session,
            world::{Pos, World},
        };
        let owner = Player(0);
        let at = Pos { x: 3, y: 5 };
        for multiple in [false, true] {
            let mut w = World::new(Land::arena(), 12);
            let factory = Pos { x: 1, y: 4 };
            w.spawn_factory(owner, factory)?;
            if multiple {
                w.spawn_factory(owner, Pos { x: 3, y: 3 })?;
            }
            let unit = w.spawn(owner, Pos { x: 2, y: 5 })?;
            let enemy = w.spawn(Player(1), Pos { x: 6, y: 4 })?;
            let mut state = client().state.unwrap();
            state.game = Session::new(w, 2)?.with_fog()?;
            let mut app = App::new(state);
            app.selected = [unit].into();
            assert!(app.selected_haul().is_none());
            let harvest = Command::Harvest { unit, at };
            app.queue(&[harvest])?;
            let save = app.state.as_ref().unwrap().game.save();
            click(&mut app, 9, KeyR)?;
            assert_eq!(app.camera.focus, [3.5, 5.5]);
            app.shift = true;
            if multiple {
                blocked(&app, 9, KeyR, "No single delivery");
                app.key(KeyR)?;
                assert_eq!(app.camera.focus, [3.5, 5.5]);
            } else {
                click(&mut app, 9, KeyR)?;
                assert_eq!(app.camera.focus, [1.5, 4.5]);
            }
            app.shift = false;
            assert_eq!(app.inputs, [harvest]);
            assert_eq!(app.single(), Some(unit));
            assert_eq!(save, app.state.as_ref().unwrap().game.save());
            app.key(KeyS)?;
            assert!(app.selected_haul().is_none());
            app.key(Backspace)?;
            assert_eq!(app.selected_haul().unwrap().source, at);
            app.selected = [enemy].into();
            assert!(app.selected_haul().is_none());
            app.selected = [unit].into();
            app.submit()?;
            assert_eq!(app.selected_haul().unwrap().source, at);
        }
        Ok(())
    }

    #[test]
    fn rally_button_centers_on_planned_and_confirmed_points_and_respects_clear() -> Result<()> {
        use moon2510::world::Pos;
        let mut app = client();
        let state = app.state.as_ref().unwrap();
        let w = state.game.world();
        let site = |owner| {
            w.units()
                .find(|u| u.is_factory() && u.player() == owner)
                .unwrap()
                .id()
        };
        let (unit, enemy) = (site(Player(0)), site(Player(1)));
        let before = state.game.save();
        app.selected = [unit].into();
        blocked(&app, 9, KeyR, "Right-click terrain");
        let first = Pos { x: 10, y: 5 };
        let second = Pos { x: 14, y: 7 };
        app.queue(&[Command::Rally {
            unit,
            to: Some(first),
        }])?;
        let jump = key(&app, 9).expect("rally action");
        assert_eq!(jump, KeyR);
        app.camera.perspective = true;
        app.camera.yaw = 1.25;
        let orders = app.inputs.clone();
        app.key(jump)?;
        assert_eq!(app.camera.focus, [10.5, 5.5]);
        assert_eq!(app.camera.yaw, 1.25);
        assert_eq!(app.single(), Some(unit));
        assert_eq!(app.inputs, orders);
        assert_eq!(app.state.as_ref().unwrap().game.save(), before);
        app.submit()?;
        app.show_frame(TICKS_PER_TURN);
        assert!(!app.selected_rally().unwrap().planned);
        app.queue(&[Command::Rally {
            unit,
            to: Some(second),
        }])?;
        app.key(KeyR)?;
        assert_eq!(app.camera.focus, [14.5, 7.5]);
        app.queue(&[Command::Rally { unit, to: None }])?;
        blocked(&app, 9, KeyR, "clear queued");
        app.key(KeyR)?;
        assert_eq!(app.camera.focus, [14.5, 7.5]);
        app.key(Backspace)?;
        assert_eq!(key(&app, 9), Some(KeyR));
        app.key(Backspace)?;
        app.key(KeyR)?;
        assert_eq!(app.camera.focus, [10.5, 5.5]);
        app.selected = [enemy].into();
        assert!(app.selected_rally().is_none());
        assert_eq!(key(&app, 9), None);
        app.selected = [unit].into();
        app.camera.layer = moon2510::mission::Layer::Tunnel;
        assert!(app.selected_rally().is_none());
        assert_eq!(key(&app, 9), None);
        assert!(app.inputs.is_empty());
        Ok(())
    }

    #[test]
    fn refund_requires_a_visible_owned_product_and_an_enabled_cancel() -> Result<()> {
        let mut app = client();
        let state = app.state.as_ref().unwrap();
        let world = state.game.world();
        let unit = world
            .units()
            .find(|u| u.player() == state.player && u.is_factory())
            .unwrap()
            .id();
        let price = world.vehicle_cost(unit);
        let owner = state.player;
        app.selected = [unit].into();
        assert_eq!(refund(&app, 0), None);
        app.key(KeyB)?;
        assert_eq!(refund(&app, 0), Some(price));
        for slot in 1..SIDE * SIDE {
            assert_eq!(refund(&app, slot), None);
        }
        let [x, y, w, _] = Grid::cell(AREA, 0);
        let state = app.state.as_ref().unwrap();
        assert!(!app.dock_refund(state, AREA, [x + w + GAP * 0.5, y + 1.]));
        app.state.as_mut().unwrap().player = Player(1);
        assert_eq!(refund(&app, 0), None);
        app.state.as_mut().unwrap().player = owner;
        app.dock.menu = true;
        assert_eq!(refund(&app, 0), None);
        app.dock.menu = false;
        app.dock.panel = false;
        assert_eq!(refund(&app, 0), None);
        app.dock.panel = true;
        app.state.as_mut().unwrap().auto = true;
        assert_eq!(refund(&app, 0), None);
        app.state.as_mut().unwrap().auto = false;
        app.key(KeyX)?;
        assert_eq!(refund(&app, 0), None);
        app.key(Backspace)?;
        assert_eq!(refund(&app, 0), Some(price));
        assert_eq!(app.inputs, [Command::Produce { unit }]);
        app.inputs.resize(
            ORDERS_PER_MACHINE as usize,
            Command::PauseProduction { paused: true },
        );
        blocked(&app, 2, KeyX, "Order limit");
        assert_eq!(refund(&app, 0), None);
        Ok(())
    }

    #[test]
    fn refund_hint_follows_displayed_launch_but_cancel_rechecks_the_confirmed_queue() -> Result<()>
    {
        let mut app = client();
        let state = app.state.as_ref().unwrap();
        let world = state.game.world();
        let unit = world
            .units()
            .find(|u| u.player() == state.player && u.is_factory())
            .unwrap()
            .id();
        let price = world.vehicle_cost(unit);
        let ticks = world.vehicle_ticks(unit);
        app.selected = [unit].into();
        app.key(KeyB)?;
        for _ in (0..ticks).step_by(TICKS_PER_TURN) {
            app.submit()?;
        }
        // A launch on the turn boundary remains on screen for a few frames.
        assert_eq!(refund(&app, 0), Some(price));
        assert!(app.key(KeyX).is_err());
        assert!(app.inputs.is_empty());
        app.show_frame(TICKS_PER_TURN);
        assert_eq!(refund(&app, 0), None);
        Ok(())
    }

    #[test]
    fn cancelling_the_last_order_during_a_launch_clears_repeat_and_refund() -> Result<()> {
        let mut app = client();
        let state = app.state.as_ref().unwrap();
        let unit = state
            .game
            .world()
            .units()
            .find(|u| u.player() == state.player && u.is_factory())
            .unwrap()
            .id();
        app.selected = [unit].into();
        for key in [KeyB, KeyB, KeyV] {
            app.key(key)?;
        }
        for _ in 0..4 {
            app.submit()?;
        }
        let state = app.state.as_ref().unwrap();
        let displayed = app.visible_world(state);
        let confirmed = state.game.world();
        assert_eq!(displayed.unit(unit).unwrap().production(), Some((2, 4)));
        assert_eq!(confirmed.unit(unit).unwrap().production(), Some((1, 20)));
        let saved = state.game.save();
        assert_eq!(app.queue_preview(unit, 2).total, 2);
        click(&mut app, 2, KeyX)?;
        assert_eq!(refund(&app, 0), None);
        assert!(!pressed(&app, 3));
        let state = app.state.as_ref().unwrap();
        assert_eq!(
            app.planned_queue_line(app.visible_world(state), state.player, unit, None)
                .as_deref(),
            Some("PLAN EMPTY")
        );
        click(&mut app, 3, KeyV)?;
        assert_eq!(
            app.inputs.last(),
            Some(&Command::RepeatProduction {
                unit,
                enabled: true
            })
        );
        app.key(Backspace)?;
        app.key(Backspace)?;
        assert!(pressed(&app, 3));
        assert_eq!(app.queue_preview(unit, 2).total, 2);
        app.key(KeyX)?;
        app.show_frame(TICKS_PER_TURN);
        assert_eq!(refund(&app, 0), None);
        assert!(!pressed(&app, 3));
        assert_eq!(saved, app.state.as_ref().unwrap().game.save());
        Ok(())
    }

    #[test]
    fn paused_purchases_and_refunds_use_the_last_free_queue_slot() -> Result<()> {
        let mut app = client();
        let state = app.state.as_ref().unwrap();
        let world = state.game.world();
        let id = world
            .units()
            .find(|u| u.player() == state.player && u.is_factory())
            .unwrap()
            .id();
        app.selected = [id].into();
        blocked(&app, 2, KeyX, "No paid orders");
        click(&mut app, 11, KeyU)?;
        for _ in 0..QUEUE_LIMIT {
            click(&mut app, 0, KeyB)?;
        }
        blocked(&app, 0, KeyB, "Queue full");
        assert_eq!(refund(&app, 0), Some(100));
        assert!(app.key(KeyB).is_err());
        click(&mut app, 3, KeyV)?;
        app.submit()?;
        app.show_frame(TICKS_PER_TURN);
        blocked(&app, 0, KeyB, "Queue full");
        assert_eq!(refund(&app, 0), Some(100));
        click(&mut app, 2, KeyX)?;
        assert!(pressed(&app, 3));
        click(&mut app, 0, KeyB)?;
        blocked(&app, 0, KeyB, "Queue full");
        app.key(Backspace)?;
        assert_eq!(key(&app, 0), Some(KeyB));
        app.key(Backspace)?;
        blocked(&app, 0, KeyB, "Queue full");
        Ok(())
    }

    fn construct(app: &mut App, building: Building) -> Result<()> {
        let state = app.state.as_ref().unwrap();
        let ticks = state.game.world().construction_ticks(building).unwrap();
        let unit = app.single().unwrap();
        let at = app.sites(state)[0];
        app.queue(&[Command::Construct { unit, building, at }])?;
        app.placing = None;
        blocked(app, 1, KeyF, "Site queued");
        for _ in (0..ticks).step_by(TICKS_PER_TURN) {
            app.submit()?;
        }
        app.show_frame(TICKS_PER_TURN);
        Ok(())
    }

    #[test]
    fn base_checks_plant_switch_sale_and_refund_before_rebuying() -> Result<()> {
        let mut state = client().state.unwrap();
        state.game = skirmish::builders(4, 12)?.with_teams(&[0, 0, 1, 1])?;
        let mut app = App::new(state);
        app.key(Digit1)?;
        click(&mut app, 0, KeyP)?;
        construct(&mut app, Building::PowerPlant)?;
        blocked(&app, 0, KeyP, "already have");
        click(&mut app, 2, KeyH)?;
        construct(&mut app, Building::Base)?;
        let state = app.state.as_ref().unwrap();
        let world = state.game.world();
        let plant = world
            .units()
            .find(|u| u.player() == state.player && u.is_power_plant())
            .unwrap()
            .id();
        app.selected = [plant].into();
        click(&mut app, 4, KeyO)?;
        app.key(Digit2)?;
        let saved = app.inputs.clone();
        let base = app.single().unwrap();
        app.inputs.resize(
            ORDERS_PER_MACHINE as usize,
            Command::Rally {
                unit: base,
                to: Some(moon2510::world::Pos { x: 12, y: 4 }),
            },
        );
        click(&mut app, 9, KeyR)?;
        assert_eq!(app.camera.focus, [12.5, 4.5]);
        assert!(app.placing.is_none());
        assert_eq!(app.inputs.len(), ORDERS_PER_MACHINE as usize);
        app.inputs = saved;
        blocked(&app, 0, KeyB, "No power");
        assert!(app.key(KeyB).is_err());
        click(&mut app, 3, KeyV)?;
        blocked(&app, 5, KeyY, "repeat");
        click(&mut app, 3, KeyV)?;
        click(&mut app, 5, KeyY)?;
        blocked(&app, 3, KeyV, "sale");
        blocked(&app, 0, KeyB, "sale");
        click(&mut app, 5, KeyY)?;
        app.selected = [plant].into();
        click(&mut app, 4, KeyO)?;
        app.key(Digit2)?;
        click(&mut app, 0, KeyB)?;
        let gift = app.gift(app.state.as_ref().unwrap()).unwrap();
        let state = app.state.as_ref().unwrap();
        let balance = app.available(state.game.world(), state.player);
        app.queue(&[Command::Give {
            to: gift.to,
            amount: balance,
        }])?;
        blocked(&app, 0, KeyB, "Need 75 more");
        blocked(&app, 6, KeyG, "No credits");
        assert_eq!(refund(&app, 0), Some(75));
        click(&mut app, 4, KeyO)?;
        assert_eq!(refund(&app, 0), Some(75));
        click(&mut app, 2, KeyX)?;
        assert_eq!(refund(&app, 0), None);
        blocked(&app, 0, KeyB, "POWER OFF");
        click(&mut app, 4, KeyO)?;
        click(&mut app, 0, KeyB)?;
        blocked(&app, 0, KeyB, "Need 75 more");
        Ok(())
    }

    #[test]
    fn no_advance_notice_of_completed_construction_and_refund_funds_replacement() -> Result<()> {
        let mut state = client().state.unwrap();
        state.game = skirmish::builders(4, 12)?.with_teams(&[0, 0, 1, 1])?;
        state.game.capture_frames();
        let mut app = App::new(state);
        app.key(Digit1)?;
        let unit = app.single().unwrap();
        let building = Building::Factory;
        click(&mut app, 1, KeyF)?;
        let state = app.state.as_ref().unwrap();
        let ticks = state.game.world().construction_ticks(building).unwrap();
        let at = app.sites(state)[0];
        app.queue(&[Command::Construct { unit, building, at }])?;
        app.placing = None;
        app.submit()?;
        app.show_frame(TICKS_PER_TURN);
        blocked(&app, 1, KeyF, "Builder busy");
        app.queue(&[Command::Give {
            to: Player(1),
            amount: 1300,
        }])?;
        click(&mut app, 0, KeyX)?;
        click(&mut app, 1, KeyF)?;
        app.key(Backspace)?;
        click(&mut app, 6, KeyG)?;
        blocked(&app, 1, KeyF, "Need 100 more");
        for _ in 0..3 {
            app.key(Backspace)?;
        }
        for _ in (TICKS_PER_TURN..usize::from(ticks)).step_by(TICKS_PER_TURN) {
            app.submit()?;
        }
        blocked(&app, 1, KeyF, "Builder busy");
        app.show_frame(TICKS_PER_TURN);
        blocked(&app, 1, KeyF, "already have");
        Ok(())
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
        let tip = |app: &App| {
            let state = app.state.as_ref().unwrap();
            let grid = app.dock_grid(state);
            tooltip::explain(app, state, grid.0[6].as_ref().unwrap()).unwrap()
        };
        assert!(tip(&app)[1].contains("Shift+G"));
        app.shift = true;
        assert!(tip(&app)[0].contains("Set the gift to 500"));
        click(&mut app, 6, KeyG)?;
        assert!(app.inputs.is_empty() && app.undo.is_empty());
        app.shift = false;
        assert!(tip(&app)[0].contains("Send 500 credits to teammate P3"));
        click(&mut app, 6, KeyG)?;
        assert_eq!(
            app.inputs,
            [Command::Give {
                to: Player(3),
                amount: 500
            }]
        );
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn placed_airfields_and_mixed_factories_offer_different_jobs() -> Result<()> {
        let game = crate::terminal::placed_solar_fixture()?;
        for airfield in [true, false] {
            let mut state = client().state.unwrap();
            let mut world = game.world().clone();
            let owner = if airfield { Player(0) } else { Player(2) };
            let id = world
                .units()
                .find(|u| {
                    u.player() == owner
                        && world.powered(u.id())
                        && world.is_airfield(u.id()) == airfield
                        && world.courier_terms(u.id()).is_some()
                })
                .unwrap()
                .id();
            let (price, _) = world.courier_terms(id).unwrap();
            let ground = world.vehicle_cost(id);
            let short = price.saturating_sub(world.credits(owner));
            state.player = owner;
            state.game = crate::Session::new(world.clone(), 4)?;
            let mut app = App::new(state);
            app.selected = [id].into();
            let slot = usize::from(!airfield);
            let courier_tip = |app: &App| {
                let state = app.state.as_ref().unwrap();
                let grid = app.dock_grid(state);
                let choice = grid.0[slot].as_ref().unwrap();
                assert_eq!(choice.key, KeyC);
                let [action, _] = tooltip::explain(app, state, choice).unwrap();
                action
            };
            assert!(courier_tip(&app).contains("Queue 0/1"));
            if short > 0 {
                blocked(&app, slot, KeyC, &format!("Need {short} more"));
                assert!(app.key(KeyC).is_err());
                let donor = if airfield { Player(2) } else { Player(0) };
                world.issue(
                    donor,
                    Command::Give {
                        to: owner,
                        amount: short,
                    },
                )?;
                app.state.as_mut().unwrap().game = crate::Session::new(world, 4)?;
            }
            assert_eq!(key(&app, 0), Some(if airfield { KeyC } else { KeyB }));
            assert_eq!(key(&app, 1), (!airfield).then_some(KeyC));
            assert_eq!(key(&app, 3), (!airfield).then_some(KeyV));
            assert_eq!(key(&app, 4), Some(KeyO));
            assert_eq!(key(&app, 5), None);
            if !airfield {
                click(&mut app, 3, KeyV)?;
                blocked(&app, slot, KeyC, "repeat");
                click(&mut app, 3, KeyV)?;
                click(&mut app, 0, KeyB)?;
                blocked(&app, slot, KeyC, "empty queue");
                assert!(courier_tip(&app).contains("Ground queue 1/5"));
                assert_eq!(refund(&app, 0), Some(ground));
                assert_eq!(refund(&app, slot), None);
                click(&mut app, 2, KeyX)?;
                assert_eq!(refund(&app, 0), None);
                assert!(courier_tip(&app).contains("Queue 0/1"));
            }
            click(&mut app, slot, KeyC)?;
            blocked(&app, slot, KeyC, "Courier in production");
            assert!(courier_tip(&app).contains("Queue 1/1"));
            assert_eq!(refund(&app, slot), Some(price));
            if !airfield {
                blocked(&app, 0, KeyB, "Courier in production");
                blocked(&app, 3, KeyV, "cannot repeat");
                assert_eq!(refund(&app, 0), None);
            }
            click(&mut app, 2, KeyX)?;
            assert_eq!(refund(&app, slot), None);
            assert!(courier_tip(&app).contains("Queue 0/1"));
            click(&mut app, slot, KeyC)?;
            assert_eq!(refund(&app, slot), Some(price));
        }
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_design_switch_waits_for_confirmed_vehicle_refunds() -> Result<()> {
        use moon2510::research::{Mode, Queue};
        let data = crate::archive(std::env::var("MOON_WD")?)?;
        let params = data.parameters()?;
        let queue = Queue::new(2, Mode::Skirmish)?;
        let alternate = params
            .ground_designs(&queue)?
            .find(|d| !params.is_builder_default(d).unwrap())
            .unwrap();
        let (map, land) = data.mission("Every Army")?;
        let mut state = client().state.unwrap();
        state.remaining = 4000;
        state.game = skirmish::installed_builders(land, &map, &params, 2, 12)?
            .with_builder_design_slots(&params, alternate.ids, 0b10)?;
        let mut app = App::new(state);
        app.key(Digit1)?;
        click(&mut app, 0, KeyP)?;
        construct(&mut app, Building::PowerPlant)?;
        click(&mut app, 1, KeyF)?;
        construct(&mut app, Building::Factory)?;
        app.key(Digit3)?;
        let unit = app.single().unwrap();
        let comparison = |app: &App, slot| {
            let mut c = Canvas::new(800, 500);
            c.group_strip = true;
            let area = [c.w - 476., c.h - 188., 464., 144.];
            let [x, y, ..] = Grid::cell(area, slot);
            app.dock_tooltip(&mut c, app.state.as_ref().unwrap(), area, [x + 2., y + 2.]);
            assert!(c.vertices.iter().all(|v| {
                let px = (v.pos[0] + 1.) * c.w * 0.5;
                let py = (1. - v.pos[1]) * c.h * 0.5;
                px >= area[0] - 0.01 && px <= c.w && py >= 0. && py < c.h - 242.
            }));
            c.vertices
                .into_iter()
                .map(|v| (v.pos, v.color))
                .collect::<Vec<_>>()
        };
        let both = comparison(&app, 1);
        assert!(!both.is_empty());
        assert_eq!(both, comparison(&app, 2));
        blocked(&app, 1, KeyD, "Current");
        assert_eq!(key(&app, 2), Some(KeyD));
        assert!(app.inputs.is_empty());
        app.state.as_mut().unwrap().player = Player(1);
        for slot in [1, 2] {
            assert!(comparison(&app, slot).is_empty());
            assert_eq!(key(&app, slot), None);
        }
        app.state.as_mut().unwrap().player = Player(0);
        click(&mut app, 3, KeyV)?;
        blocked(&app, 2, KeyD, "AUTO OFF");
        assert_ne!(comparison(&app, 1), both);
        app.key(Backspace)?;
        click(&mut app, 5, KeyY)?;
        blocked(&app, 2, KeyD, "CANCEL SALE");
        app.key(Backspace)?;
        click(&mut app, 0, KeyB)?;
        assert_eq!(key(&app, 1), None);
        click(&mut app, 2, KeyX)?;
        blocked(&app, 2, KeyD, "REFUND FIRST");
        app.key(Backspace)?;
        app.key(Backspace)?;
        click(&mut app, 2, KeyD)?;
        assert_eq!(
            app.inputs,
            [Command::FactoryDesign {
                unit,
                alternate: true
            }]
        );
        assert_eq!(key(&app, 1), None);
        blocked(&app, 2, KeyD, "DESIGN QUEUED");
        blocked(&app, 0, KeyB, "design change");
        assert!(app.key(KeyB).is_err());
        app.submit()?;
        app.show_frame(TICKS_PER_TURN);
        blocked(&app, 2, KeyD, "Current");
        assert_ne!(comparison(&app, 2), both);
        click(&mut app, 1, KeyD)?;
        assert_eq!(
            app.inputs,
            [Command::FactoryDesign {
                unit,
                alternate: false
            }]
        );
        assert_eq!(key(&app, 1), None);
        assert_eq!(key(&app, 2), None);
        Ok(())
    }
}
