//! Team gifts belong to the player, independent of unit selection.
use super::{Canvas, GOLD, KeyCode, MUTED, PAPER, art};
use crate::{
    Match, Result,
    display::{App, light},
};
use moon2510::world::{Command, Player, World};

const RECIPIENT: [f32; 4] = [535., 3., 110., 29.];
const GIVE: [f32; 4] = [650., 3., 132., 29.];
pub(in crate::display) const DEFAULT_AMOUNT: u32 = 100;

// Keep the small skirmish gift as the first option, then cycle the four
// GiftDialog amounts from src/allies.cpp while the wallet can afford them.
fn next_preset(current: u32, available: u32) -> u32 {
    [500, 1000, 2000, 5000]
        .into_iter()
        .find(|&n| n > current && n <= available)
        .unwrap_or(DEFAULT_AMOUNT)
}

pub(in crate::display) fn button([x, y]: [f32; 2]) -> Option<KeyCode> {
    [(RECIPIENT, KeyCode::KeyT), (GIVE, KeyCode::KeyG)]
        .into_iter()
        .find_map(|([l, t, w, h], key)| {
            ((l..l + w).contains(&x) && (t..t + h).contains(&y)).then_some(key)
        })
}

pub(in crate::display) struct Gift {
    pub(in crate::display) to: Player,
    pub(in crate::display) next: Player,
    available: u32,
    queued: u32,
    preset: u32,
    cycling: bool,
}

impl Gift {
    pub(in crate::display) fn amount(&self) -> u32 {
        self.available.min(self.preset)
    }

    pub(in crate::display) fn next_amount(&self) -> u32 {
        self.available.min(next_preset(self.preset, self.available))
    }

    pub(super) fn draw(
        &self,
        c: &mut Canvas,
        world: &World,
        player: Player,
        grid: Option<&crate::terminal::PlacedGrid>,
    ) {
        let (main, detail) = light::resource_rows(world, player, grid);
        for (y, text, color) in [
            (5., main.as_str(), art::team(player)),
            (20., detail.trim(), PAPER),
        ] {
            c.text(
                275.,
                y,
                text,
                (250. / (9. * text.len() as f32)).min(1.35),
                color,
            );
        }
        let ally = if self.next == self.to {
            format!("TO P{}", self.to.0)
        } else {
            format!("T TO P{} >", self.to.0)
        };
        let (action, hint) = if self.available == 0 {
            ("NO CREDITS".into(), "0CR FREE".into())
        } else if self.cycling {
            (
                format!("G SET {}CR", self.next_amount()),
                format!("{}CR NOW", self.amount()),
            )
        } else {
            (
                format!("G GIVE {}CR", self.amount()),
                format!("{} FREE  SHIFT+G", self.available),
            )
        };
        for ([x, y, w, h], label, detail, color) in [
            (
                RECIPIENT,
                ally,
                format!("{}CR QUEUED", self.queued),
                art::team(self.to),
            ),
            (
                GIVE,
                action,
                hint,
                if self.available == 0 { MUTED } else { GOLD },
            ),
        ] {
            c.rect(x, y, w, h, 0x203342);
            for (top, text, ink) in [(y + 3., label, color), (y + 17., detail, PAPER)] {
                let scale = ((w - 10.) / (9. * text.len() as f32)).min(1.15);
                c.text(x + 5., top, &text, scale, ink);
            }
        }
    }
}

impl App {
    pub(in crate::display) fn gift(&self, state: &Match) -> Option<Gift> {
        let w = self.visible_world(state);
        w.team(state.player)?;
        if state.auto || self.displayed_finished(state) {
            return None;
        }
        let mut eligible = w.players().filter(|&p| w.can_give(state.player, p));
        let first = eligible.next()?;
        let to = self
            .gift_to
            .filter(|&p| w.can_give(state.player, p))
            .unwrap_or(first);
        let next = eligible.find(|p| p.0 > to.0).unwrap_or(first);
        let queued = self
            .inputs
            .iter()
            .filter_map(|cmd| match *cmd {
                Command::Give { to: p, amount } if p == to => Some(amount),
                _ => None,
            })
            .sum();
        Some(Gift {
            to,
            next,
            available: self.available(w, state.player),
            queued,
            preset: self.gift_preset,
            cycling: self.shift,
        })
    }

    pub(in crate::display) fn gift_key(&mut self, key: KeyCode) -> Result<bool> {
        let Some(gift) = self
            .state
            .as_ref()
            .filter(|s| !s.finished())
            .and_then(|s| self.gift(s))
        else {
            return Ok(false);
        };
        match key {
            KeyCode::KeyT => self.gift_to = Some(gift.next),
            KeyCode::KeyG if gift.available == 0 => return Err("No unallocated credits".into()),
            KeyCode::KeyG if gift.cycling => {
                self.gift_preset = next_preset(gift.preset, gift.available);
                self.notice = Some(format!(
                    "GIFT SET TO {} CR   RELEASE SHIFT AND PRESS G TO SEND",
                    gift.next_amount()
                ));
            }
            KeyCode::KeyG => self.queue(&[Command::Give {
                to: gift.to,
                amount: gift.amount(),
            }])?,
            _ => return Ok(false),
        }
        Ok(true)
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::display::{MouseButton, PhysicalSize, tests::client};
    use moon2510::{skirmish, world::Building};

    fn builders() -> Result<App> {
        let mut state = client().state.unwrap();
        state.game = skirmish::builders(4, 12)?
            .with_teams(&[15, 15, 0, 15])?
            .with_fog()?;
        Ok(App::new(state))
    }

    fn panel(app: &App) -> Gift {
        app.gift(app.state.as_ref().unwrap()).unwrap()
    }

    #[test]
    fn gift_presets_wrap_at_the_wallet_and_the_original_maximum() {
        let mut amount = DEFAULT_AMOUNT;
        for expected in [500, 1000, 2000, 5000, 100] {
            amount = next_preset(amount, u32::MAX);
            assert_eq!(amount, expected);
        }
        assert_eq!(next_preset(100, 500), 500);
        assert_eq!(next_preset(100, 499), 100);
        assert_eq!(next_preset(1000, 1380), 100);
    }

    #[test]
    fn shift_cycles_without_spending_and_gifts_clamp_after_a_purchase() -> Result<()> {
        let mut app = builders()?;
        let size = PhysicalSize::new(1200, 740);
        let before = app.state.as_ref().unwrap().game.save();
        let unit = app.single().unwrap();
        let building = Building::Base;
        app.choose_building(building)?;
        let at = app.sites(app.state.as_ref().unwrap())[0];
        let build = Command::Construct { unit, at, building };
        app.queue(&[build])?;
        app.placing = None;
        app.shift = true;
        app.keyboard_action(KeyCode::KeyG, size)?;
        assert_eq!(panel(&app).amount(), 500);
        let [x, y, w, h] = GIVE;
        app.cursor = [x + w / 2., y + h / 2.];
        app.click(size, MouseButton::Left)?;
        assert_eq!(panel(&app).amount(), 1000);
        assert_eq!(panel(&app).next_amount(), 100);
        assert_eq!(app.inputs, [build]);
        assert_eq!(app.undo.len(), 1);
        app.shift = false;
        app.key(KeyCode::KeyT)?;
        app.key(KeyCode::KeyG)?;
        assert_eq!(panel(&app).amount(), 380);
        app.key(KeyCode::KeyG)?;
        assert_eq!(
            app.inputs,
            [
                build,
                Command::Give {
                    to: Player(3),
                    amount: 1000
                },
                Command::Give {
                    to: Player(3),
                    amount: 380
                },
            ]
        );
        assert_eq!(panel(&app).available, 0);
        app.key(KeyCode::Backspace)?;
        assert_eq!(panel(&app).amount(), 380);
        app.key(KeyCode::Backspace)?;
        assert_eq!(panel(&app).amount(), 1000);
        assert_eq!(app.state.as_ref().unwrap().game.save(), before);
        Ok(())
    }

    #[test]
    fn gifts_cycle_only_teammates_and_undo_without_a_selection() -> Result<()> {
        let mut app = builders()?;
        app.selected.clear();
        let mut c = Canvas::new(800, 500);
        let state = app.state.as_ref().unwrap();
        let before = state.game.save();
        let gift = panel(&app);
        assert_eq!(gift.to, Player(1));
        gift.draw(&mut c, state.game.world(), state.player, None);
        assert!(
            c.vertices
                .iter()
                .all(|v| v.pos[0] < 2. * 793. / c.w - 1. && v.pos[1] > 1. - 2. * 35. / c.h)
        );
        assert_eq!(button([648., 8.]), None);
        for [x, y, w, h] in [RECIPIENT, GIVE] {
            app.cursor = [x + w / 2., y + h / 2.].map(|p| p * c.scale);
            app.click(PhysicalSize::new(800, 500), MouseButton::Left)?;
        }
        assert_eq!(
            app.inputs,
            [Command::Give {
                to: Player(3),
                amount: 100
            }]
        );
        assert_eq!(panel(&app).queued, 100);
        app.key(KeyCode::KeyT)?;
        assert_eq!((panel(&app).to, panel(&app).queued), (Player(1), 0));
        app.key(KeyCode::KeyG)?;
        assert_eq!(panel(&app).queued, 100);
        app.key(KeyCode::Backspace)?;
        assert_eq!(panel(&app).queued, 0);
        app.key(KeyCode::Backspace)?;
        assert!(app.inputs.is_empty() && app.selected.is_empty());
        assert_eq!(app.state.as_ref().unwrap().game.save(), before);
        Ok(())
    }

    #[test]
    fn gifts_and_builder_orders_share_the_remaining_balance() -> Result<()> {
        let mut app = builders()?;
        let unit = app.single().unwrap();
        let building = Building::Base;
        app.choose_building(building)?;
        let at = app.sites(app.state.as_ref().unwrap())[0];
        app.queue(&[Command::Construct { unit, at, building }])?;
        app.placing = None;
        assert_eq!(panel(&app).available, 1380);
        for _ in 0..13 {
            app.key(KeyCode::KeyG)?;
        }
        assert_eq!(panel(&app).amount(), 80);
        app.key(KeyCode::KeyG)?;
        assert_eq!(
            app.inputs.last(),
            Some(&Command::Give {
                to: Player(1),
                amount: 80
            })
        );
        assert_eq!(panel(&app).available, 0);
        assert!(app.key(KeyCode::KeyG).is_err());
        app.key(KeyCode::Backspace)?;
        assert_eq!(panel(&app).available, 80);
        Ok(())
    }

    #[test]
    fn gift_panel_does_not_reveal_the_recipients_balance() -> Result<()> {
        let app = builders()?;
        let mut world = app.state.as_ref().unwrap().game.world().clone();
        let panel = panel(&app);
        let render = |w: &World| {
            let mut c = Canvas::new(800, 500);
            panel.draw(&mut c, w, Player(0), None);
            c.vertices
                .into_iter()
                .map(|v| (v.pos, v.color))
                .collect::<Vec<_>>()
        };
        let before = render(&world);
        world.issue(
            Player(3),
            Command::Give {
                to: panel.to,
                amount: 75,
            },
        )?;
        assert_eq!(before, render(&world));
        Ok(())
    }

    #[test]
    fn gifts_require_a_human_and_an_eligible_teammate() -> Result<()> {
        let mut app = client();
        assert!(!app.gift_key(KeyCode::KeyG)?);
        let mut state = app.state.take().unwrap();
        state.game = crate::terminal::team_fixture()?;
        let mut app = App::new(state);
        assert_eq!(panel(&app).next, Player(1));
        app.assign_group = true;
        app.shift = true;
        app.keyboard_action(KeyCode::KeyG, PhysicalSize::new(1200, 740))?;
        assert_eq!(panel(&app).amount(), DEFAULT_AMOUNT);
        assert!(app.inputs.is_empty());
        app.assign_group = false;
        app.shift = false;
        app.key(KeyCode::KeyG)?;
        assert_eq!(panel(&app).available, 400);
        app.state.as_mut().unwrap().auto = true;
        assert!(!app.gift_key(KeyCode::KeyG)?);
        assert_eq!(app.inputs.len(), 1);
        Ok(())
    }
}
