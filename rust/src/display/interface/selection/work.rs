//! Draw the queue after local input, retaining only the work that survives
//! those orders. Never advance a timer or anticipate an automatic purchase.
use super::{App, Canvas, Command, GOLD, INK, MUTED, Match, TEXT, Unit, World, label, scene};
use moon2510::world::{Building, QUEUE_LIMIT};

pub(super) struct Details {
    pub(super) lines: [String; 4],
    queue: Option<Queue>,
    progress: Option<Progress>,
}

struct Queue {
    count: usize,
    limit: usize,
    pending: bool,
}

struct Progress {
    done: u16,
    ticks: u16,
    held: bool,
}

impl Details {
    pub(super) fn plain(lines: [String; 4]) -> Self {
        Self {
            lines,
            queue: None,
            progress: None,
        }
    }

    pub(super) fn production_summary(&self) -> [String; 2] {
        let (Some(q), Some(p)) = (&self.queue, &self.progress) else {
            return [String::from("-"), self.lines[0].clone()];
        };
        let planned = if q.pending { "*" } else { "" };
        let work = if q.count == 0 {
            "IDLE".into()
        } else if p.done == p.ticks {
            "BLOCKED".into()
        } else {
            format!("{}/{}", p.done, p.ticks)
        };
        [
            format!("{planned}{}/{}   {work}", q.count, q.limit),
            self.lines[2].clone(),
        ]
    }

    pub(super) fn draw(&self, c: &mut Canvas, [x, mut y, w, h]: [f32; 4]) {
        let strips = u8::from(self.queue.is_some()) + u8::from(self.progress.is_some());
        let dy = (h - f32::from(strips) * 9.) * 0.25;
        for (i, line) in self.lines.iter().enumerate() {
            label(c, [x, y, w, dy], line, [TEXT, TEXT, GOLD, MUTED][i]);
            y += dy;
            if i == 0
                && let Some(q) = &self.queue
            {
                let step = w / q.limit as f32;
                let ink = if q.pending { GOLD } else { 0x5bbaca };
                for slot in 0..q.limit {
                    let left = x + slot as f32 * step + 2.;
                    c.rect(left, y, step - 4., 7., INK);
                    if slot < q.count {
                        c.rect(left + 1., y + 1., step - 6., 5., ink);
                    }
                }
                y += 9.;
            }
            if i == 1
                && let Some(p) = &self.progress
            {
                let fraction = f32::from(p.done) / f32::from(p.ticks.max(1));
                c.rect(x + 2., y, w - 4., 7., INK);
                if p.done > 0 {
                    let ink = if p.held { GOLD } else { 0x67d694 };
                    c.rect(x + 3., y + 1., (w - 6.) * fraction, 5., ink);
                }
                y += 9.;
            }
        }
    }
}

impl App {
    pub(super) fn work_details(
        &self,
        state: &Match,
        u: &Unit,
        supply: Option<bool>,
    ) -> Option<Details> {
        let world = self.visible_world(state);
        let id = u.id();
        let owner = state.player;
        if u.player() != owner {
            return None;
        }
        if u.is_builder() {
            return self.builder_details(world, u);
        }
        let (queued, left) = u.production()?;
        let plan = self.queue_preview(id, usize::from(queued));
        let pending = plan.pending > 0 || plan.cancelled > 0;
        let courier = world.is_airfield(id) || Self::courier_after(world, id, &self.inputs);
        let switch = self.inputs.iter().rev().find_map(|cmd| match *cmd {
            Command::FactoryDesign { unit, alternate } if unit == id => Some(alternate),
            _ => None,
        });
        let (product, price, ticks) = if courier {
            let (cost, time) = world.courier_terms(id)?;
            ("COURIER", cost, time)
        } else if let Some(next) = switch {
            let (cost, time) = world.factory_choice_terms(next)?;
            (self.product_label(next), cost, time)
        } else {
            let product = if u.building() == Some(Building::Base) {
                "CARRIER"
            } else {
                self.factory_label(state).unwrap_or("VEHICLE")
            };
            (product, world.vehicle_cost(id), world.vehicle_ticks(id))
        };
        let paused = self.planned_production_pause(world, owner);
        let repeating = world.repeat_production(id);
        let repeat = plan.repeat.unwrap_or(repeating);
        let work_change = paused != world.production_paused(owner) || repeat != repeating;
        let (mut status, supplied) = self.dock_power(world, u, work_change, supply);
        if paused {
            status.push_str("  PAUSED");
        } else if world.production_paused(owner) {
            status.push_str("  RESUME");
        }
        if repeat {
            status.push_str("  REPEAT");
        } else if repeating {
            status.push_str("  AUTO OFF");
        }
        let retained = queued > 0 && !plan.lost_head && !plan.next_head;
        let done = if retained {
            ticks.saturating_sub(left)
        } else {
            0
        };
        let balance = self.available(world, owner);
        let progress = if switch.is_some() {
            format!("NEW DESIGN   {ticks} TICKS")
        } else if retained && left == 0 {
            "EXIT BLOCKED".into()
        } else if pending {
            if plan.total == 0 {
                "PLAN EMPTY".into()
            } else {
                let change = if retained {
                    "KEEP"
                } else if plan.lost_head {
                    "RESTART"
                } else {
                    "START"
                };
                format!("PLAN {change} {done}/{ticks} TICKS")
            }
        } else if queued != 0 {
            format!("PROGRESS {done}/{ticks} TICKS")
        } else if repeat && balance < price {
            format!("NEED {} MORE CR", price - balance)
        } else {
            format!("IDLE   {ticks} TICKS EACH")
        };
        let mut title = product.to_owned();
        if plan.pending > 0 {
            title.push_str(&format!("  +{}", plan.pending));
        }
        if plan.cancelled > 0 {
            title.push_str(&format!("  -{}", plan.cancelled));
        }
        let term = if plan.total > 0 { "REFUND" } else { "COST" };
        Some(Details {
            lines: [
                format!("{title}   QUEUE {}", plan.total),
                progress,
                status,
                format!("BALANCE {balance}   {term} {price}"),
            ],
            queue: Some(Queue {
                count: plan.total,
                limit: if courier { 1 } else { usize::from(QUEUE_LIMIT) },
                pending,
            }),
            progress: Some(Progress {
                done,
                ticks,
                held: paused || !supplied || (retained && left == 0),
            }),
        })
    }

    fn builder_details(&self, world: &World, u: &Unit) -> Option<Details> {
        let id = u.id();
        let pending = self.inputs.iter().rev().find_map(|cmd| match *cmd {
            Command::Construct { unit, building, at } if unit == id => Some((building, at)),
            _ => None,
        });
        let cancel = self
            .inputs
            .contains(&Command::CancelConstruction { unit: id });
        let (kind, at, remaining, verb) = if let Some((kind, at)) = pending {
            (kind, Some(at), None, "PLANNED")
        } else if let Some(kind) = self.placing.filter(|_| self.single() == Some(id)) {
            (kind, None, None, "PLACE")
        } else {
            let (kind, at, left) = u.construction()?;
            (
                kind,
                Some(at),
                Some(left),
                if cancel { "CANCEL" } else { "BUILD" },
            )
        };
        let ticks = world.construction_ticks(kind)?;
        let done = ticks.saturating_sub(remaining.unwrap_or(ticks));
        let cost = world.construction_cost(kind)?;
        let term = match (remaining, cancel) {
            (Some(_), true) => "PENDING REFUND",
            (Some(_), false) if world.construction_refund(id).is_some() => "REFUND",
            _ => "COST",
        };
        let balance = self.available(world, u.player());
        let mut site = at.map_or_else(
            || "CHOOSE A SITE".into(),
            |p| format!("SITE {},{}", p.x, p.y),
        );
        if let Some(demand @ 1..) = world.construction_demand(kind) {
            site.push_str(&format!("   POWER {demand}"));
        }
        Some(Details {
            lines: [
                format!("{verb} {}", scene::building_name(kind)),
                format!("PROGRESS {done}/{ticks} TICKS"),
                site,
                format!("BALANCE {balance}   {term} {cost}"),
            ],
            queue: None,
            progress: Some(Progress {
                done,
                ticks,
                held: cancel && remaining.is_some(),
            }),
        })
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::display::{KeyCode::*, TICKS_PER_TURN, tests::client};
    use moon2510::{skirmish, world::UnitId};

    fn read(app: &App, id: UnitId) -> Details {
        let state = app.state.as_ref().unwrap();
        app.dock_details(state, app.visible_world(state).unit(id).unwrap())
    }

    #[test]
    fn carrier_progress_and_purchase_follow_plant_switches_and_undo() -> crate::Result<()> {
        let mut state = client().state.unwrap();
        state.game = skirmish::builders(2, 12)?.with_fog()?;
        let mut app = App::new(state);
        app.key(Digit1)?;
        let unit = app.single().unwrap();
        for (key, building) in [(KeyP, Building::PowerPlant), (KeyH, Building::Base)] {
            app.key(key)?;
            let state = app.state.as_ref().unwrap();
            let at = app.sites(state)[0];
            let ticks = state.game.world().construction_ticks(building).unwrap();
            app.queue(&[Command::Construct { unit, at, building }])?;
            app.placing = None;
            for _ in (0..ticks).step_by(TICKS_PER_TURN) {
                app.submit()?;
            }
            app.show_frame(TICKS_PER_TURN);
        }
        app.key(Digit2)?;
        let base = app.single().unwrap();
        let state = app.state.as_ref().unwrap();
        let plant = state
            .game
            .world()
            .units()
            .find(|u| u.player() == state.player && u.is_power_plant())
            .unwrap()
            .id();
        let flip_plant = |app: &mut App| -> crate::Result<()> {
            app.selected = [plant].into();
            app.key(KeyO)?;
            app.selected = [base].into();
            Ok(())
        };
        let check = |app: &App, status: &str, held, done| {
            let details = read(app, base);
            assert_eq!(details.lines[2], status);
            let p = details.progress.unwrap();
            assert_eq!((p.held, p.done), (held, done));
            let world = app.visible_world(app.state.as_ref().unwrap());
            assert_eq!(
                app.purchase_power(world, world.unit(base).unwrap())
                    .is_some(),
                held
            );
        };
        // The world has reached tick five of the order, but frame one
        // is still displayed. A switch must not reveal later progress.
        app.key(KeyB)?;
        app.submit()?;
        assert_eq!(read(&app, plant).lines[0], "POWERED");
        check(&app, "POWERED", false, 1);
        flip_plant(&mut app)?;
        assert_eq!(read(&app, plant).lines[0], "PLAN  POWER OFF");
        check(&app, "PLAN  NO POWER", true, 1);
        assert!(app.key(KeyB).is_err());
        app.key(Backspace)?;
        assert_eq!(read(&app, plant).lines[0], "POWERED");
        check(&app, "POWERED", false, 1);
        app.show_frame(TICKS_PER_TURN);
        flip_plant(&mut app)?;
        app.submit()?;
        app.show_frame(TICKS_PER_TURN);
        let saved = app.state.as_ref().unwrap().game.save();
        assert_eq!(read(&app, plant).lines[0], "SWITCHED OFF");
        check(&app, "NO POWER", true, 5);
        app.key(KeyO)?;
        check(&app, "PLAN  POWER OFF", true, 5);
        app.key(KeyO)?;
        check(&app, "PLAN  ON / NO SUPPLY", true, 5);
        app.key(Backspace)?;
        app.key(Backspace)?;
        flip_plant(&mut app)?;
        assert_eq!(read(&app, plant).lines[0], "PLAN  POWER ON");
        check(&app, "PLAN  POWERED", false, 5);
        app.key(KeyB)?;
        app.key(Backspace)?;
        assert_eq!(read(&app, plant).lines[0], "PLAN  POWER ON");
        app.key(Backspace)?;
        assert_eq!(read(&app, plant).lines[0], "SWITCHED OFF");
        check(&app, "NO POWER", true, 5);
        assert!(app.inputs.is_empty());
        assert_eq!(saved, app.state.as_ref().unwrap().game.save());
        Ok(())
    }

    #[test]
    fn queue_strip_and_timer_follow_the_displayed_head_and_planned_pause() -> crate::Result<()> {
        let mut app = client();
        let state = app.state.as_ref().unwrap();
        let unit = state
            .game
            .world()
            .units()
            .find(|u| u.is_factory() && u.player() == state.player)
            .unwrap()
            .id();
        app.selected = [unit].into();
        app.key(KeyB)?;
        app.key(KeyV)?;
        app.submit()?;
        let first = read(&app, unit);
        let q = first.queue.unwrap();
        assert_eq!((q.count, q.limit, q.pending), (1, 5, false));
        assert_eq!(first.progress.unwrap().done, 1);
        app.show_frame(TICKS_PER_TURN);
        let saved = app.state.as_ref().unwrap().game.save();
        app.key(KeyU)?;
        app.key(KeyB)?;
        let next = read(&app, unit);
        assert!(next.lines[0].contains("+1"));
        let q = next.queue.unwrap();
        assert_eq!((q.count, q.pending), (2, true));
        assert!(next.lines[2].contains("PAUSED  REPEAT"));
        let p = next.progress.unwrap();
        assert!(p.held && p.done == 5);
        app.key(KeyX)?;
        assert_eq!(read(&app, unit).progress.unwrap().done, 5);
        app.key(KeyX)?;
        app.key(KeyB)?;
        let new = read(&app, unit);
        assert_eq!(new.lines[1], "PLAN RESTART 0/20 TICKS");
        assert!(new.lines[2].contains("AUTO OFF"));
        assert_eq!(new.progress.unwrap().done, 0);
        assert_eq!(saved, app.state.as_ref().unwrap().game.save());
        Ok(())
    }

    #[test]
    fn next_vehicle_never_inherits_the_launching_vehicles_progress() -> crate::Result<()> {
        let mut app = client();
        let state = app.state.as_ref().unwrap();
        let unit = state
            .game
            .world()
            .units()
            .find(|u| u.is_factory() && u.player() == state.player)
            .unwrap()
            .id();
        app.selected = [unit].into();
        app.key(KeyB)?;
        app.key(KeyB)?;
        for _ in 0..4 {
            app.submit()?;
        }
        let original = read(&app, unit);
        assert_eq!(original.progress.unwrap().done, 16);
        app.key(KeyB)?;
        let changed = read(&app, unit);
        assert_eq!(changed.queue.unwrap().count, 2);
        assert_eq!(changed.lines[1], "PLAN START 0/20 TICKS");
        assert_eq!(changed.progress.unwrap().done, 0);
        app.key(Backspace)?;
        assert_eq!(read(&app, unit).lines, original.lines);
        app.key(KeyX)?;
        let empty = read(&app, unit);
        assert_eq!(empty.lines[1], "PLAN EMPTY");
        assert!(empty.lines[3].contains("COST"));
        assert_eq!(empty.progress.unwrap().done, 0);
        Ok(())
    }

    #[test]
    fn builder_distinguishes_placement_payment_refund_and_replacement() -> crate::Result<()> {
        let mut state = client().state.unwrap();
        state.game = skirmish::builders(2, 12)?;
        let mut app = App::new(state);
        app.key(Digit1)?;
        let unit = app.single().unwrap();
        let building = Building::PowerPlant;
        app.key(KeyP)?;
        let state = app.state.as_ref().unwrap();
        let at = app.sites(state)[0];
        let cost = state.game.world().construction_cost(building).unwrap();
        let cash = state.game.world().credits(state.player);
        let placing = read(&app, unit);
        assert!(placing.lines[2].starts_with("CHOOSE A SITE"));
        assert_eq!(placing.lines[3], format!("BALANCE {cash}   COST {cost}"));
        let build = Command::Construct { unit, at, building };
        app.queue(&[build])?;
        app.placing = None;
        let planned = read(&app, unit);
        assert!(planned.lines[0].starts_with("PLANNED"));
        assert_eq!(
            planned.lines[3],
            format!("BALANCE {}   COST {cost}", cash - cost)
        );
        app.submit()?;
        let active = read(&app, unit);
        assert_eq!(active.progress.unwrap().done, 1);
        assert!(active.lines[3].ends_with(&format!("REFUND {cost}")));
        app.show_frame(TICKS_PER_TURN);
        app.key(KeyX)?;
        let cancel = read(&app, unit);
        assert_eq!(
            cancel.lines[3],
            format!("BALANCE {cash}   PENDING REFUND {cost}")
        );
        app.queue(&[build])?;
        let replacement = read(&app, unit);
        assert_eq!(replacement.progress.unwrap().done, 0);
        assert_eq!(replacement.lines, planned.lines);
        Ok(())
    }
}
