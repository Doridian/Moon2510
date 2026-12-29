//! ED4 ships home credits on a new campaign launch. Previewing an amount
//! never changes the journal or the balance available for research.
use super::{
    ACTIVE, Action, CYAN, Canvas, GOLD, KeyCode, MUTED, Map, Menu, PAPER, Surface, research::fitted,
};

const MAX: u32 = 5000;
const STEP: u32 = 500;
const BUTTONS: [([f32; 4], KeyCode, &str); 3] = [
    ([788., 306., 108., 42.], KeyCode::Minus, "-500"),
    ([907., 306., 108., 42.], KeyCode::Equal, "+500"),
    ([1026., 306., 108., 42.], KeyCode::End, "MAX"),
];

pub(super) fn clamp(amount: Option<u32>, balance: Option<u32>) -> Option<u32> {
    let value = amount?.min(balance?).min(MAX);
    (value > 0).then_some(value)
}

impl Menu {
    fn offers_cargo(&self) -> bool {
        self.can_research()
            && self.options.recover.is_none()
            && self.rows[self.selected].surface == Some(Surface::Ed4)
    }

    pub(super) fn refresh_cargo(&mut self) {
        self.launch_balance = None;
        if self.offers_cargo()
            && let (Some(data), Map::Campaign(_, name), Some(entry)) = (
                &self.library,
                &self.options.map,
                &self.rows[self.selected].entry,
            )
        {
            // The selection event advances research, so the balance shown
            // on the offer screen may differ from the actual launch funds.
            match self
                .options
                .history
                .factory_research(data, name, Some(entry.slot))
            {
                Ok(state) => self.launch_balance = Some(state.cash()),
                Err(error) => self.error = Some(format!("Cannot load cargo: {error}")),
            }
        }
        self.options.ed4_cargo = clamp(self.options.ed4_cargo, self.launch_balance);
    }

    pub(super) fn cargo_for_launch(&self, skirmish: bool) -> Option<u32> {
        if skirmish || !self.offers_cargo() {
            return None;
        }
        clamp(self.options.ed4_cargo, self.launch_balance)
    }

    pub(super) fn set_cargo(&mut self, amount: u32) {
        self.options.ed4_cargo = clamp(Some(amount), self.launch_balance);
    }

    pub(super) fn cargo_key(&self, key: KeyCode) -> Option<Action> {
        let limit = self.launch_balance?.min(MAX);
        let current = self.options.ed4_cargo.unwrap_or(0);
        let next = match key {
            KeyCode::Minus | KeyCode::NumpadSubtract => current.saturating_sub(STEP),
            KeyCode::Equal | KeyCode::NumpadAdd => current.saturating_add(STEP).min(limit),
            KeyCode::End => limit,
            KeyCode::Home => 0,
            _ => return None,
        };
        (next != current).then_some(Action::Cargo(next))
    }

    pub(super) fn cargo_click(&self, hit: impl Fn([f32; 4]) -> bool) -> Option<Action> {
        BUTTONS
            .iter()
            .find(|b| hit(b.0))
            .and_then(|b| self.cargo_key(b.1))
    }

    pub(super) fn draw_cargo(
        &self,
        c: &mut Canvas,
        x: f32,
        y: f32,
        balance: u32,
        dimensions: &str,
        turns: u32,
    ) {
        let left = x + 788.;
        let fog = if self.options.fog { "Fog" } else { "Open" };
        let seed = self.options.seed.unwrap_or(2510);
        fitted(
            c,
            left,
            y + 156.,
            &format!("{dimensions}   {fog}"),
            348.,
            1.58,
            PAPER,
        );
        fitted(
            c,
            left,
            y + 187.,
            &format!("{turns} turns   Seed {seed}"),
            348.,
            1.4,
            MUTED,
        );
        c.rect(left, y + 220., 346., 1., ACTIVE);
        let amount = self.options.ed4_cargo.unwrap_or(0);
        c.text(left, y + 242., "SHIP FROM HOME BASE", 1.64, CYAN);
        c.text(
            left,
            y + 274.,
            &format!("{amount} / {} CR", balance.min(MAX)),
            1.9,
            GOLD,
        );
        for ([u, v, w, h], key, label) in BUTTONS {
            let enabled = self.cargo_key(key).is_some();
            c.rect(x + u, y + v, w, h, ACTIVE);
            c.text(
                x + u + 0.5 * (w - label.len() as f32 * 14.4),
                y + v + 14.,
                label,
                1.6,
                if enabled { PAPER } else { MUTED },
            );
        }
        fitted(
            c,
            left,
            y + 367.,
            &format!("{} CR left at home", balance.saturating_sub(amount)),
            348.,
            1.46,
            MUTED,
        );
    }
}
