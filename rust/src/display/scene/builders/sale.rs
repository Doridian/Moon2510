//! A sale is a timed order. Its refund is never part of the planned wallet.
use super::{App, Canvas, Command, GOLD, MUTED, Match, PAPER, Result, UnitId};

pub(super) fn button(c: &Canvas) -> [f32; 4] {
    [912., c.h - 50., 264., 42.]
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
enum Stage {
    Ready,
    PaidQueue,
    Automatic,
    Starting,
    Selling(u8),
    Cancelling,
}

pub(in crate::display::scene) struct Sale {
    unit: UnitId,
    price: u32,
    stage: Stage,
}

impl Sale {
    pub(super) fn running(&self) -> bool {
        matches!(self.stage, Stage::Starting | Stage::Selling(_))
    }

    pub(in crate::display::scene) fn draw(&self, c: &mut Canvas) {
        let [x, y, w, h] = button(c);
        let action = if self.running() {
            "Y  CANCEL SALE".into()
        } else {
            format!("Y  SELL FOR {} CR", self.price)
        };
        let (note, color) = match self.stage {
            Stage::Ready => ("AFTER 100 TICKS / 5S".into(), GOLD),
            Stage::PaidQueue => ("X  CLEAR PAID QUEUE".into(), MUTED),
            Stage::Automatic => ("V  TURN AUTO OFF".into(), MUTED),
            Stage::Starting => (format!("QUEUED   +{} CR IN 5S", self.price), GOLD),
            Stage::Selling(left) => (format!("+{} CR IN {left} TICKS", self.price), 0xff9980),
            Stage::Cancelling => ("CANCEL QUEUED".into(), GOLD),
        };
        c.rect(x, y, w, h, 0x172833);
        c.rect(x, y, 3., h, color);
        for (line, dy, scale, ink) in [(action, 7., 1.35, color), (note, 24., 1.2, PAPER)] {
            c.text(
                x + 12.,
                y + dy,
                &line,
                ((w - 24.) / (9. * line.len() as f32)).min(scale),
                ink,
            );
        }
    }
}

impl App {
    pub(in crate::display::scene) fn sale_control(&self, state: &Match) -> Option<Sale> {
        if state.auto || state.playback.is_some() || self.displayed_finished(state) {
            return None;
        }
        let world = self.visible_world(state);
        let unit = self.single()?;
        let site = world.unit(unit).filter(|u| u.player() == state.player)?;
        let price = world.sale_price(unit)?;
        let pending = self.inputs.iter().rev().find_map(|cmd| match *cmd {
            Command::Sell { unit: id, enabled } if id == unit => Some(enabled),
            _ => None,
        });
        let queue = self.queue_preview(
            unit,
            site.production().map_or(0, |(count, _)| usize::from(count)),
        );
        let stage = match (pending, site.sale_ticks()) {
            (Some(true), _) => Stage::Starting,
            (None, Some(left)) => Stage::Selling(left),
            _ if queue.total > 0 => Stage::PaidQueue,
            _ if queue
                .repeat
                .unwrap_or_else(|| world.repeat_production(unit)) =>
            {
                Stage::Automatic
            }
            (Some(false), _) => Stage::Cancelling,
            (None, None) => Stage::Ready,
        };
        Some(Sale { unit, price, stage })
    }

    pub(in crate::display) fn toggle_sale(&mut self) -> Result<()> {
        let Some(state) = &self.state else {
            return Ok(());
        };
        if state.auto
            || state.playback.is_some()
            || state.finished()
            || !state.game.world().builder_skirmish()
        {
            return Ok(());
        }
        let sale = self
            .sale_control(state)
            .ok_or("Select one of your completed buildings")?;
        self.queue(&[Command::Sell {
            unit: sale.unit,
            enabled: !sale.running(),
        }])
    }
}

#[cfg(test)]
mod tests {
    use super::super::{
        KeyCode, Player, producer_box,
        tests::{app_with_base, click},
    };
    use super::*;
    use crate::display::TICKS_PER_TURN;

    fn offer(app: &App) -> Sale {
        app.sale_control(app.state.as_ref().unwrap()).unwrap()
    }

    #[test]
    fn sale_preview_tracks_queue_repeat_and_undo_without_spending_the_refund() -> Result<()> {
        let (mut app, _) = app_with_base()?;
        let unit = app.single().unwrap();
        let mut c = Canvas::new(800, 500);
        let bounds = button(&c);
        let [x, _, w, _] = producer_box(&c, 3);
        assert!(bounds[0] > x + w && bounds[0] + bounds[2] <= c.w - 24.);
        assert_eq!(offer(&app).price, 60);
        app.key(KeyCode::KeyB)?;
        assert_eq!(offer(&app).stage, Stage::PaidQueue);
        assert!(app.key(KeyCode::KeyY).is_err());
        app.key(KeyCode::KeyX)?;
        app.key(KeyCode::KeyV)?;
        assert_eq!(offer(&app).stage, Stage::Automatic);
        assert!(app.key(KeyCode::KeyY).is_err());
        app.key(KeyCode::KeyV)?;
        assert_eq!(offer(&app).stage, Stage::Ready);
        click(&mut app, bounds);
        assert_eq!(
            app.inputs.last(),
            Some(&Command::Sell {
                unit,
                enabled: true
            })
        );
        assert_eq!(offer(&app).stage, Stage::Starting);
        assert!(app.key(KeyCode::KeyB).is_err());
        assert!(app.key(KeyCode::KeyV).is_err());
        let state = app.state.as_ref().unwrap();
        let world = state.game.world();
        assert_eq!(
            app.available(world, state.player),
            world.credits(state.player)
        );
        app.frame(&mut c, state);
        app.key(KeyCode::KeyY)?;
        assert_eq!(offer(&app).stage, Stage::Cancelling);
        app.key(KeyCode::Backspace)?;
        assert_eq!(offer(&app).stage, Stage::Starting);
        app.key(KeyCode::Backspace)?;
        assert_eq!(offer(&app).stage, Stage::Ready);
        Ok(())
    }

    #[test]
    fn visible_sale_countdown_and_cancel_are_private_to_the_owner() -> Result<()> {
        let (mut app, _) = app_with_base()?;
        let unit = app.single().unwrap();
        app.key(KeyCode::KeyY)?;
        app.submit()?;
        assert_eq!(offer(&app).stage, Stage::Selling(99));
        app.show_frame(TICKS_PER_TURN);
        assert_eq!(offer(&app).stage, Stage::Selling(95));
        let c = Canvas::new(800, 500);
        click(&mut app, button(&c));
        assert_eq!(
            app.inputs,
            [Command::Sell {
                unit,
                enabled: false
            }]
        );
        assert_eq!(offer(&app).stage, Stage::Cancelling);
        app.key(KeyCode::Backspace)?;
        assert_eq!(offer(&app).stage, Stage::Selling(95));
        app.state.as_mut().unwrap().player = Player(1);
        let state = app.state.as_ref().unwrap();
        let [x, y, _, _] = button(&c);
        assert!(app.sale_control(state).is_none());
        assert_eq!(app.builder_hud_hit(&c, state, [x + 5., y + 5.]), None);
        assert!(app.key(KeyCode::KeyY).is_err());
        assert!(app.inputs.is_empty());
        app.state.as_mut().unwrap().player = Player(2);
        app.key(KeyCode::KeyY)?;
        app.submit()?;
        app.show_frame(TICKS_PER_TURN);
        assert_eq!(offer(&app).stage, Stage::Ready);
        Ok(())
    }
}
