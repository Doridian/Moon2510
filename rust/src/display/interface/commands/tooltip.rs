//! Hover help reads the displayed frame and the owner's unsubmitted orders.
//! Never issue a trial command against the confirmed (possibly later) tick.
use super::{
    App, Canvas, Choice, Grid, KeyCode, Match, SHORTCUTS, Unit, World, saved_group, scene,
};
use crate::display::interface::{GOLD, TEXT, frame, label};
use moon2510::world::{Building, GridKind, QUEUE_LIMIT};

type Lines = [String; 2];

fn lines(action: impl Into<String>, hint: impl Into<String>) -> Lines {
    [action.into(), hint.into()]
}

pub(super) fn draw(app: &App, c: &mut Canvas, state: &Match, area: [f32; 4], cursor: [f32; 2]) {
    let Some(slot) = Grid::slot(area, cursor) else {
        return;
    };
    let grid = app.dock_grid(state);
    let Some(choice) = &grid.0[slot] else { return };
    // The dock has a 12-pixel inset. Keep the entire popup above it and
    // inside the command column, away from the minimap on the left.
    let [x, top, width, _] = area;
    let w = width.min(c.w - x);
    let bottom = top - if c.group_strip { 60. } else { 18. };
    if choice.key == KeyCode::KeyD {
        // Both design cells compare the same pair. Always explain the
        // switch, even when hovering over the inert, currently active one.
        let world = app.visible_world(state);
        if let Some(active) = world.factory_choice(state.player)
            && let Some(target) = &grid.0[1 + usize::from(!active)]
        {
            app.compare_designs(c, world, active, [x, bottom, w], target.blocked.as_deref());
        }
        return;
    }
    let Some([action, hint]) = explain(app, state, choice) else {
        return;
    };
    let height = if choice.refund.is_some() { 114. } else { 90. };
    let y = bottom - height;
    if x < 0. || y < 0. || w < 40. {
        return;
    }
    frame(c, 35, 0, [x, y, w, height]);
    for (i, (line, ink)) in [
        (choice.label.as_ref(), GOLD),
        (action.as_str(), TEXT),
        (
            hint.as_str(),
            if choice.blocked.is_some() { GOLD } else { TEXT },
        ),
    ]
    .into_iter()
    .enumerate()
    {
        label(
            c,
            [x + 12., y + 9. + i as f32 * 24., w - 24., 23.],
            line,
            ink,
        );
    }
    if let Some(price) = choice.refund {
        label(
            c,
            [x + 12., y + 81., w - 24., 23.],
            &format!("Right-click to cancel one and refund {price} credits."),
            GOLD,
        );
    }
}

pub(super) fn explain(app: &App, state: &Match, choice: &Choice) -> Option<Lines> {
    let [action, hint] = describe(app, state, choice)?;
    let hint = choice.blocked.as_deref().map_or(hint, str::to_owned);
    Some([action, hint])
}

fn describe(app: &App, state: &Match, choice: &Choice) -> Option<Lines> {
    use KeyCode::*;
    let world = app.visible_world(state);
    let owned = || {
        world
            .unit(app.single()?)
            .filter(|unit| unit.player() == state.player && unit.layer() == app.camera.layer)
    };
    let key = choice.key;
    if key == KeyR
        && let Some(rally) = app.selected_rally()
    {
        let caption = match rally.target {
            Some(at) => {
                let kind = if rally.planned { "planned" } else { "current" };
                format!("Center on the {kind} rally point at {}, {}.", at.x, at.y)
            }
            None => "Show the selected site's rally point.".into(),
        };
        return Some(lines(
            caption,
            "Right-click the producer to clear its rally point.",
        ));
    }
    if key == KeyR
        && let Some(route) = app.selected_haul()
    {
        let action = route.target(app.shift).map_or_else(
            || "Show delivery site.".to_string(),
            |at| {
                format!(
                    "Center on {} at {}, {}.",
                    if app.shift { "delivery" } else { "pickup" },
                    at.x,
                    at.y
                )
            },
        );
        return Some(lines(
            action,
            "R shows pickup. Shift+R shows the delivery site.",
        ));
    }
    if let Some(kind) = scene::build_key(world, key) {
        let builder = owned()?;
        if !builder.is_builder() {
            return None;
        }
        let cost = world.construction_cost(kind)?;
        let ticks = world.construction_ticks(kind)?;
        let action = format!(
            "{}   {cost} credits   {ticks} ticks",
            scene::building_name(kind)
        );
        let hint = if kind == Building::PowerPlant {
            let grid = world.builder_power(state.player)?;
            format!(
                "Right-click to place. Output {}   Range {} tiles",
                grid.capacity, grid.reach
            )
        } else {
            format!(
                "Right-click to place. Power demand {}",
                world.construction_demand(kind)?
            )
        };
        return Some(lines(action, hint));
    }
    Some(match key {
        KeyA | KeyQ => {
            let action = if choice.pressed {
                "Right-click a destination or press Esc to cancel."
            } else {
                "Select this order, then right-click a destination."
            };
            lines(
                action,
                if key == KeyA {
                    "Stop to fire at enemies in range, then continue."
                } else {
                    "Patrol between here and a different endpoint."
                },
            )
        }
        KeyW => lines(
            "Hold position and fire at enemies in range.",
            "This applies to units that can attack-move.",
        ),
        KeyS => lines(
            "Stop the selected units and clear their routes.",
            "Backspace undoes the last pending order.",
        ),
        KeyI => lines(
            "Select an idle unit with no pending orders.",
            "Shift + I cycles in the opposite direction.",
        ),
        KeyJ => lines(
            if choice.pressed {
                "Turn off automatic guard for idle units."
            } else {
                "Idle combat vehicles and ships fire in range."
            },
            "Guard never pursues or replaces explicit orders.",
        ),
        KeyU => lines(
            if choice.pressed {
                "Resume production at all your powered sites."
            } else {
                "Pause all your queues and automatic purchases."
            },
            "Paid orders and progress stay in the queue.",
        ),
        KeyG => {
            let gift = app.gift(state)?;
            let amount = gift.amount();
            if app.shift {
                return Some(lines(
                    format!("Set the gift to {} credits.", gift.next_amount()),
                    format!("Current amount is {amount}. This sends no credits."),
                ));
            }
            let available = app.available(world, state.player);
            lines(
                format!("Send {amount} credits to teammate P{}.", gift.to.0),
                format!(
                    "{} credits left. Shift+G changes the amount.",
                    available.saturating_sub(amount)
                ),
            )
        }
        KeyT => {
            let gift = app.gift(state)?;
            lines(
                format!("Change recipient from P{} to P{}.", gift.to.0, gift.next.0),
                format!(
                    "G sends {} credits. Shift+G changes the amount.",
                    gift.amount()
                ),
            )
        }
        KeyO => {
            let site = owned()?;
            let status = app.power_switch(state)?.status;
            lines(
                status,
                if site.is_power_plant() {
                    "Turning off this plant can interrupt nearby work.".into()
                } else if site.building() == Some(Building::Tower) {
                    "This tower needs no grid power. Off stops firing.".into()
                } else {
                    let demand = world
                        .placed_factory_demand(site.id())
                        .or_else(|| site.is_supply_center().then(|| GridKind::EdSupply.demand()))
                        .or_else(|| world.construction_demand(site.building()?))?;
                    format!("Demand {demand} power while operating.")
                },
            )
        }
        KeyD => {
            let alternate = !world.factory_choice(state.player)?;
            let (_, ticks) = world.factory_choice_terms(alternate)?;
            lines(
                format!(
                    "{}   {ticks} ticks per vehicle",
                    app.product_label(alternate)
                ),
                "Change future production. Existing units keep their design.",
            )
        }
        KeyX if owned()?.is_builder() => {
            let id = owned()?.id();
            lines(
                "Cancel construction and remove the site.",
                format!("Refund {} credits.", world.construction_refund(id)?),
            )
        }
        KeyB | KeyC | KeyV | KeyX | KeyY => producer(app, state, world, owned()?, choice)?,
        _ => {
            let digit = SHORTCUTS.iter().position(|&(code, _)| code == key)?;
            if app.assign_group {
                lines(
                    if app.selected.is_empty() {
                        "Clear this saved control group."
                    } else {
                        "Save the selection as this control group."
                    },
                    "Release Ctrl or Command to recall a group.",
                )
            } else if saved_group(app, state, world, digit) {
                lines(
                    "Select this saved group.",
                    "Hold Shift to add its mobile units to the selection.",
                )
            } else {
                lines(
                    "Cycle through matching units you control.",
                    "Ctrl + digit saves a control group on that key.",
                )
            }
        }
    })
}

// A mixed factory can take several ground orders or one exclusive courier.
// When ground work blocks C, identify the queue that must be cleared.
fn queue_text(key: KeyCode, making_courier: bool, total: usize) -> String {
    if making_courier || key == KeyCode::KeyC && total == 0 {
        format!("Queue {total}/1")
    } else if key == KeyCode::KeyC {
        format!("Ground queue {total}/{QUEUE_LIMIT}")
    } else {
        format!("Queue {total}/{QUEUE_LIMIT}")
    }
}

fn producer(
    app: &App,
    state: &Match,
    world: &World,
    site: &Unit,
    choice: &Choice,
) -> Option<Lines> {
    use KeyCode::*;
    let id = site.id();
    let queued = site.production().map_or(0, |(n, _)| usize::from(n));
    let plan = app.queue_preview(id, queued);
    if choice.key == KeyY {
        return Some(lines(
            if choice.pressed {
                "Cancel the sale and keep this building."
            } else {
                "Sell this building for half its construction cost."
            },
            "Payment arrives only when the sale completes.",
        ));
    }
    let making_courier = App::courier_after(world, id, &app.inputs);
    let (cost, ticks) = if choice.key == KeyC || choice.key == KeyX && making_courier {
        world.courier_terms(id)?
    } else {
        (world.vehicle_cost(id), world.vehicle_ticks(id))
    };
    if choice.key == KeyX {
        if plan.total == 0 {
            return Some(lines("Cancel the last paid order for a full refund.", ""));
        }
        let action = format!("Cancel the last order. Refund {cost} credits.");
        return Some(lines(
            action,
            if plan.total == 1 {
                "This clears progress and turns off repeat."
            } else {
                "The active order keeps its progress."
            },
        ));
    }
    let paused = app.planned_production_pause(world, state.player);
    if choice.key == KeyV {
        return Some(lines(
            if choice.pressed {
                "Stop automatic purchases. Keep paid orders.".into()
            } else {
                format!("Buy for {cost} credits whenever this queue is empty.")
            },
            if paused {
                "Production is paused. U resumes all queues."
            } else {
                "Repeat waits for power and enough credits."
            },
        ));
    }
    let balance = app.available(world, state.player);
    let queue = queue_text(choice.key, making_courier, plan.total);
    let stats = format!("{ticks} ticks   {queue}   {balance} credits available");
    let advice = if paused {
        "Production paused. U resumes all queues."
    } else if choice.key == KeyC {
        "After launch, right-click your supply center to load."
    } else {
        "Add one paid order. Right-click the map to set a rally point."
    };
    Some(lines(stats, advice))
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::{
        Result,
        display::{TICKS_PER_TURN, tests::client},
    };
    use KeyCode::*;
    use moon2510::{
        skirmish,
        world::{Command, Player},
    };

    fn tip(app: &App, key: KeyCode) -> Option<Lines> {
        let state = app.state.as_ref().unwrap();
        let grid = app.dock_grid(state);
        let choice = grid.0.iter().flatten().find(|v| v.key == key)?;
        explain(app, state, choice)
    }

    #[test]
    fn mixed_factory_tooltip_distinguishes_the_exclusive_courier_from_ground_work() {
        assert_eq!(queue_text(KeyB, false, 0), "Queue 0/5");
        assert_eq!(queue_text(KeyC, false, 0), "Queue 0/1");
        assert_eq!(queue_text(KeyC, false, 3), "Ground queue 3/5");
        assert_eq!(queue_text(KeyC, true, 1), "Queue 1/1");
        assert_eq!(queue_text(KeyB, true, 1), "Queue 1/1");
    }

    #[test]
    fn hover_uses_only_live_command_cells_and_never_enters_the_dock() -> Result<()> {
        let mut app = client();
        let state = app.state.as_ref().unwrap();
        let before = state.game.save();
        let world = state.game.world();
        let id = world
            .units()
            .find(|u| u.player() == state.player && world.can_attack_move(u.id()))
            .unwrap()
            .id();
        app.selected = [id].into();
        for (width, height) in [(960, 540), (1200, 740), (2560, 1080)] {
            let mut c = Canvas::new(width, height);
            let area = [c.w - 476., c.h - 188., 464., 144.];
            let [x, y, w, _] = Grid::cell(area, 0);
            for cursor in [[f32::NAN; 2], [x + w + 1., y + 1.], [x, y + 40.]] {
                app.dock_tooltip(&mut c, state, area, cursor);
                assert!(c.vertices.is_empty());
            }
            app.dock_tooltip(&mut c, state, area, [x + 6., y + 6.]);
            assert!(!c.vertices.is_empty());
            assert!(c.vertices.iter().all(|v| {
                let left = (v.pos[0] + 1.) * c.w * 0.5;
                let top = (1. - v.pos[1]) * c.h * 0.5;
                left >= x - 0.01 && left <= c.w && top >= 0. && top < c.h - 200.
            }));
        }
        assert_eq!(before, state.game.save());
        assert!(app.inputs.is_empty());
        app.key(KeyA)?;
        assert!(tip(&app, KeyA).unwrap()[0].contains("Esc"));
        app.key(Backspace)?;
        let mut c = Canvas::new(1200, 740);
        let area = [724., 552., 464., 144.];
        app.dock.menu = true;
        app.dock_tooltip(&mut c, app.state.as_ref().unwrap(), area, [726., 554.]);
        assert!(c.vertices.is_empty());
        app.dock.menu = false;
        app.state.as_mut().unwrap().auto = true;
        app.dock_tooltip(&mut c, app.state.as_ref().unwrap(), area, [726., 554.]);
        assert!(c.vertices.is_empty());
        Ok(())
    }

    #[test]
    fn refund_hint_keeps_the_disabled_reason_and_clears_the_group_strip() -> Result<()> {
        let mut app = client();
        let state = app.state.as_ref().unwrap();
        let world = state.game.world();
        let site = world
            .units()
            .find(|u| u.player() == state.player && u.is_factory())
            .unwrap()
            .id();
        let price = world.vehicle_cost(site);
        app.selected = [site].into();
        for _ in 0..QUEUE_LIMIT {
            app.key(KeyB)?;
        }
        assert!(tip(&app, KeyB).unwrap()[1].contains("Queue full"));
        let mut c = Canvas::new(800, 500);
        c.group_strip = true;
        let area = [c.w - 476., c.h - 188., 464., 144.];
        let [x, top, width, _] = area;
        let cursor = [x + 10., top + 10.];
        app.dock_tooltip(&mut c, app.state.as_ref().unwrap(), area, cursor);
        let mut expected = Canvas::new(800, 500);
        label(
            &mut expected,
            [x + 12., top - 93., width - 24., 23.],
            &format!("Right-click to cancel one and refund {price} credits."),
            GOLD,
        );
        let tail = &c.vertices[c.vertices.len() - expected.vertices.len()..];
        assert!(
            tail.iter()
                .zip(expected.vertices)
                .all(|(a, b)| a.pos == b.pos && a.color == b.color)
        );
        assert!(
            c.vertices
                .iter()
                .all(|v| (1. - v.pos[1]) * c.h * 0.5 < c.h - 242.)
        );
        Ok(())
    }

    #[test]
    fn tooltips_follow_builder_power_paid_queue_and_undo_without_sharing_details() -> Result<()> {
        let mut state = client().state.unwrap();
        state.game = skirmish::builders(4, 12)?.with_teams(&[0, 0, 1, 1])?;
        let mut app = App::new(state);
        app.key(Digit1)?;
        let unit = app.single().unwrap();
        for (key, building) in [(KeyP, Building::PowerPlant), (KeyH, Building::Base)] {
            let state = app.state.as_ref().unwrap();
            let world = state.game.world();
            let cost = world.construction_cost(building).unwrap();
            let ticks = world.construction_ticks(building).unwrap();
            let [terms, hint] = tip(&app, key).unwrap();
            assert!(terms.contains(&format!("{cost} credits   {ticks} ticks")));
            assert!(hint.contains("Right-click"));
            app.key(key)?;
            let at = app.sites(app.state.as_ref().unwrap())[0];
            app.queue(&[Command::Construct { unit, at, building }])?;
            app.placing = None;
            for _ in (0..ticks).step_by(TICKS_PER_TURN) {
                app.submit()?;
            }
            app.show_frame(TICKS_PER_TURN);
        }
        app.key(Digit2)?;
        let site = app.single().unwrap();
        let state = app.state.as_ref().unwrap();
        let before = state.game.save();
        let price = state.game.world().vehicle_cost(site);
        assert_eq!(tip(&app, KeyO).unwrap()[0], "POWERED");
        app.key(KeyO)?;
        assert_eq!(tip(&app, KeyB).unwrap()[1], "POWER OFF QUEUED");
        app.key(Backspace)?;
        app.key(KeyB)?;
        assert!(tip(&app, KeyB).unwrap()[0].contains("Queue 1/"));
        assert!(tip(&app, KeyX).unwrap()[0].contains(&format!("Refund {price}")));
        assert!(tip(&app, KeyY).unwrap()[1].contains("Clear the queue"));
        app.key(KeyX)?;
        assert!(tip(&app, KeyX).unwrap()[1].contains("No paid orders"));
        assert_eq!(before, app.state.as_ref().unwrap().game.save());
        app.state.as_mut().unwrap().player = Player(1);
        for key in [KeyB, KeyX, KeyO, KeyY] {
            assert!(tip(&app, key).is_none());
        }
        Ok(())
    }
}
