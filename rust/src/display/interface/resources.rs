//! A read-only account for the local player. Keep confirmed income and
//! power at the visible tick and apply the same reservations as the dock.
use super::{App, Canvas, GOLD, Match, TEXT, frame, inside, label, strip_hints};

struct Balance {
    credits: u32,
    available: u32,
}

impl Balance {
    fn pending(&self) -> String {
        match self.available.cmp(&self.credits) {
            std::cmp::Ordering::Less => format!("RESERVED  {} CR", self.credits - self.available),
            std::cmp::Ordering::Greater => {
                format!("NET REFUND  +{} CR", self.available - self.credits)
            }
            std::cmp::Ordering::Equal => "NO NET CHANGE".into(),
        }
    }
}

impl App {
    fn balance(&self, state: &Match) -> Balance {
        let world = self.visible_world(state);
        Balance {
            credits: world.credits(state.player),
            available: self.available(world, state.player),
        }
    }

    pub(super) fn resource_detail(&self, state: &Match, power: &str) -> String {
        let count = self.inputs.len();
        if count == 0 {
            return power.trim().into();
        }
        let orders = if count == 1 {
            "1 ORDER".into()
        } else {
            format!("{count} ORDERS")
        };
        let balance = self.balance(state);
        if balance.credits == balance.available && power.trim().is_empty() {
            orders
        } else if balance.credits == balance.available {
            format!("{}   {orders}", power.trim())
        } else {
            format!("{} CR AVAILABLE   {orders}", balance.available)
        }
    }

    pub(super) fn resource_hover(&self, c: &Canvas, cursor: [f32; 2]) -> bool {
        self.notice.is_none()
            && inside([465., c.h - 31., c.w - 830., 30.], cursor)
            && !self.strip_tips_hidden(c, cursor)
            && self.selection_frame().is_some()
    }

    pub(super) fn draw_resources(
        &self,
        c: &mut Canvas,
        state: &Match,
        cursor: [f32; 2],
        power: &str,
    ) {
        let world = self.visible_world(state);
        let player = state.player;
        let account = self.balance(state);
        let [x, y, w, h] = strip_hints::area(c, cursor);
        let mut lines = vec![
            format!(
                "P{}   CREDITS {}   ORE EARNED {}",
                player.0,
                account.credits,
                world.income(player)
            ),
            format!(
                "{}    AVAILABLE  {} CR",
                account.pending(),
                account.available
            ),
        ];
        if !power.trim().is_empty() {
            lines.push(format!("CONFIRMED   {}", power.trim()));
        }
        if let Some(grid) = world.builder_power(player) {
            let sites: usize = grid.plants.iter().map(|plant| plant.consumers.len()).sum();
            lines.push(format!(
                "PLANTS ON {}   POWERED SITES {}   REACH {}",
                grid.plants.len(),
                sites,
                grid.reach
            ));
        }
        if !self.inputs.is_empty() {
            lines.push("Backspace   Undo the last unsent action".into());
        }
        let height = 18. + lines.len() as f32 * 24.;
        let top = y + h - height;
        frame(c, 35, 0, [x, top, w, height]);
        for (i, text) in lines.iter().enumerate() {
            let color = if i == 1 { GOLD } else { TEXT };
            label(
                c,
                [x + 8., top + 9. + 24. * i as f32, w - 16., 24.],
                text,
                color,
            );
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::display::{KeyCode, TICKS_PER_TURN, tests::client};

    #[test]
    fn resource_detail_uses_the_command_balance_through_refund_and_undo() -> crate::Result<()> {
        let mut app = client();
        let state = app.state.as_ref().unwrap();
        let world = state.game.world();
        let before = state.game.save();
        let id = world
            .units()
            .find(|u| u.player() == state.player && u.is_factory())
            .unwrap()
            .id();
        let price = world.vehicle_cost(id);
        let initial = world.credits(state.player);
        let snapshot = |app: &App| {
            let state = app.state.as_ref().unwrap();
            (
                app.balance(state).pending(),
                app.resource_detail(state, " FOG"),
            )
        };
        app.selected = [id].into();
        app.key(KeyCode::KeyB)?;
        assert_eq!(
            snapshot(&app),
            (
                format!("RESERVED  {price} CR"),
                format!("{} CR AVAILABLE   1 ORDER", initial - price)
            )
        );
        app.key(KeyCode::KeyX)?;
        assert_eq!(snapshot(&app).0, "NO NET CHANGE");
        assert_eq!(app.state.as_ref().unwrap().game.save(), before);
        app.key(KeyCode::Backspace)?;
        app.submit()?;
        app.show_frame(TICKS_PER_TURN);
        app.key(KeyCode::KeyX)?;
        assert_eq!(
            snapshot(&app),
            (
                format!("NET REFUND  +{price} CR"),
                format!("{initial} CR AVAILABLE   1 ORDER")
            )
        );
        app.key(KeyCode::Backspace)?;
        assert_eq!(snapshot(&app).1, "FOG");
        Ok(())
    }

    #[test]
    fn resource_tip_is_local_and_respects_the_dock() {
        let mut app = client();
        for (w, h) in [(600, 370), (1200, 740), (1920, 1080)] {
            let mut c = Canvas::new(w, h);
            c.dock = Some(app.dock);
            let at = [c.w * 0.5, c.h - 16.];
            assert!(app.resource_hover(&c, at));
            let state = app.state.as_ref().unwrap();
            app.draw_resources(&mut c, state, at, "FOG");
            assert!(!c.vertices.is_empty());
            assert!(
                c.vertices
                    .iter()
                    .all(|v| (1. - v.pos[1]) * 0.5 * c.h < c.board_bottom())
            );
            assert!(!app.resource_hover(&c, [464., at[1]]));
            assert!(!app.resource_hover(&c, [c.w - 360., at[1]]));
            app.dock.no_tips = true;
            assert!(!app.resource_hover(&c, at));
            app.dock.no_tips = false;
            app.state.as_mut().unwrap().auto = true;
            assert!(!app.resource_hover(&c, at));
            app.state.as_mut().unwrap().auto = false;
        }
    }
}
