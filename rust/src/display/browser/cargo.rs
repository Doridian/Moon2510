//! ED carriers draw from the same inventory across missions. Previewing cargo
//! never changes the journal or the balance available for research.
use super::{
    ACTIVE, Action, CYAN, Canvas, GOLD, KeyCode, MUTED, Map, Menu, Options, PAPER, Surface,
    research::fitted,
};

const MAX: u32 = 5000;
const STEP: u32 = 500;
const CARRIERS: u8 = 2;

#[derive(Clone, Copy)]
pub(super) struct Stock {
    pub cash: u32,
    pub carriers: u8,
}
impl From<&crate::journal::Funding> for Stock {
    fn from(f: &crate::journal::Funding) -> Self {
        Self {
            cash: f.cash(),
            carriers: f.home_carriers_left().min(CARRIERS),
        }
    }
}

fn ed_pad(surface: Option<Surface>) -> bool {
    use Surface::*;
    matches!(surface, Some(Ed2 | Ed5 | Ed6 | Ed8 | Ed9 | Ed10))
}

fn carrier_button(count: u8) -> [f32; 4] {
    [968. + 57. * f32::from(count), 351., 52., 41.]
}

const BUTTONS: [([f32; 4], KeyCode, &str); 3] = [
    ([788., 299., 108., 41.], KeyCode::Minus, "-500"),
    ([907., 299., 108., 41.], KeyCode::Equal, "+500"),
    ([1026., 299., 108., 41.], KeyCode::End, "MAX"),
];

fn clamp(amount: Option<u32>, balance: Option<u32>) -> Option<u32> {
    let value = amount?.min(balance?).min(MAX);
    (value > 0).then_some(value)
}

// Revalidate against the selected mission after research and at handoff.
// Home carriers are still available when the cash balance is zero.
pub(super) fn limit(options: &mut Options, surface: Option<Surface>, stock: Option<Stock>) -> bool {
    let mut changed = false;
    let ed4 = surface == Some(Surface::Ed4);
    for (cash, enabled) in [
        (&mut options.ed4_cargo, ed4),
        (&mut options.ucs7_cargo, surface == Some(Surface::Ucs7)),
        (
            &mut options.pad_cargo,
            surface.is_some_and(Surface::supports_pad),
        ),
    ] {
        let amount = clamp(*cash, stock.filter(|_| enabled).map(|s| s.cash));
        changed |= *cash != amount;
        *cash = amount;
    }
    for (count, enabled) in [
        (&mut options.ed4_carriers, ed4),
        (&mut options.pad_carriers, ed_pad(surface)),
    ] {
        let available = stock.filter(|_| enabled).map_or(0, |s| s.carriers);
        changed |= *count > available;
        *count = (*count).min(available);
    }
    changed
}

impl Menu {
    fn offers_cargo(&self) -> bool {
        let surface = self.rows[self.selected].surface;
        self.can_research()
            && self.options.recover.is_none()
            && (matches!(surface, Some(Surface::Ed4 | Surface::Ucs7))
                || surface.is_some_and(Surface::supports_pad))
    }

    fn offers_carriers(&self) -> bool {
        let surface = self.rows[self.selected].surface;
        surface == Some(Surface::Ed4) || ed_pad(surface)
    }

    fn carrier_count(&self) -> u8 {
        if ed_pad(self.rows[self.selected].surface) {
            self.options.pad_carriers
        } else {
            self.options.ed4_carriers
        }
    }

    pub(super) fn set_carriers(&mut self, count: u8) {
        let Some(stock) = self.stock else { return };
        if count > stock.carriers {
            return;
        }
        match self.rows[self.selected].surface {
            Some(Surface::Ed4) => self.options.ed4_carriers = count,
            map if ed_pad(map) => self.options.pad_carriers = count,
            _ => (),
        }
    }

    pub(super) fn refresh_cargo(&mut self) {
        self.stock = None;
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
                Ok(state) => self.stock = Some(Stock::from(&state)),
                Err(error) => self.error = Some(format!("Cannot load cargo: {error}")),
            }
        }
        limit(
            &mut self.options,
            self.rows[self.selected].surface,
            self.stock,
        );
    }

    pub(super) fn launch_options(&self, skirmish: bool) -> Options {
        let mut options = self.options.clone();
        let balance = self.stock.filter(|_| !skirmish && self.offers_cargo());
        limit(&mut options, self.rows[self.selected].surface, balance);
        options
    }

    pub(super) fn set_cargo(&mut self, amount: u32) {
        let cargo = clamp(Some(amount), self.stock.map(|s| s.cash));
        match self.rows[self.selected].surface {
            Some(Surface::Ed4) => self.options.ed4_cargo = cargo,
            Some(Surface::Ucs7) => self.options.ucs7_cargo = cargo,
            Some(map) if map.supports_pad() => self.options.pad_cargo = cargo,
            _ => (),
        }
    }

    fn cargo_amount(&self) -> u32 {
        match self.rows[self.selected].surface {
            Some(Surface::Ed4) => self.options.ed4_cargo,
            Some(Surface::Ucs7) => self.options.ucs7_cargo,
            Some(map) if map.supports_pad() => self.options.pad_cargo,
            _ => None,
        }
        .unwrap_or(0)
    }

    pub(super) fn cargo_key(&self, key: KeyCode) -> Option<Action> {
        let stock = self.stock?;
        let limit = stock.cash.min(MAX);
        let current = self.cargo_amount();
        let next = match key {
            KeyCode::Minus | KeyCode::NumpadSubtract => current.saturating_sub(STEP),
            KeyCode::Equal | KeyCode::NumpadAdd => current.saturating_add(STEP).min(limit),
            KeyCode::End => limit,
            KeyCode::Home => 0,
            KeyCode::KeyC if self.offers_carriers() && stock.carriers > 0 => {
                return Some(Action::Carriers(
                    (self.carrier_count() + 1) % (stock.carriers + 1),
                ));
            }
            _ => return None,
        };
        (next != current).then_some(Action::Cargo(next))
    }

    pub(super) fn cargo_click(&self, hit: impl Fn([f32; 4]) -> bool) -> Option<Action> {
        let stock = self.stock?;
        if self.offers_carriers()
            && stock.carriers > 0
            && let Some(count) = (0..=stock.carriers).find(|&i| hit(carrier_button(i)))
        {
            return Some(Action::Carriers(count));
        }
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
        stock: Stock,
        dimensions: &str,
        turns: u32,
    ) {
        let balance = stock.cash;
        let left = x + 788.;
        let fog = if self.options.fog { "Fog" } else { "Open" };
        let seed = self.options.seed.unwrap_or(2510);
        fitted(
            c,
            left,
            y + 146.,
            &format!("{dimensions}   {fog}"),
            348.,
            1.58,
            PAPER,
        );
        fitted(
            c,
            left,
            y + 170.,
            &format!("{turns} turns   Seed {seed}"),
            348.,
            1.4,
            MUTED,
        );
        c.rect(left, y + 194., 346., 1., ACTIVE);
        let amount = self.cargo_amount();
        if ed_pad(self.rows[self.selected].surface) {
            fitted(
                c,
                left,
                y + 207.,
                "Z   BUILD A PAD FOR DELIVERY",
                346.,
                1.5,
                CYAN,
            );
        } else {
            c.text(left, y + 207., "SHIP FROM HOME BASE", 1.64, CYAN);
        }
        c.text(
            left,
            y + 237.,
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
            y + 269.,
            &format!("{} CR left at home", balance.saturating_sub(amount)),
            348.,
            1.46,
            MUTED,
        );
        if !self.offers_carriers()
            && self.rows[self.selected]
                .surface
                .is_some_and(Surface::supports_pad)
        {
            fitted(
                c,
                left,
                y + 352.,
                "Z   Build a pad for delivery",
                346.,
                1.46,
                CYAN,
            );
            fitted(
                c,
                left,
                y + 375.,
                "Undelivered funds return home",
                346.,
                1.38,
                MUTED,
            );
            return;
        }
        if !self.offers_carriers() {
            fitted(
                c,
                left,
                y + 365.,
                "Credits only   Keep pad clear",
                346.,
                1.46,
                CYAN,
            );
            return;
        }
        c.text(
            left,
            y + 352.,
            "C  CARRIERS",
            1.5,
            if stock.carriers > 0 { CYAN } else { MUTED },
        );
        c.text(
            left,
            y + 375.,
            &format!("{} AVAILABLE", stock.carriers),
            1.36,
            MUTED,
        );
        fitted(
            c,
            left,
            y + 402.,
            "Unloaded carriers stay here",
            346.,
            1.32,
            MUTED,
        );
        for count in 0..=CARRIERS {
            let [u, v, w, h] = carrier_button(count);
            let chosen = count == self.carrier_count();
            c.rect(x + u, y + v, w, h, if chosen { GOLD } else { ACTIVE });
            c.text(
                x + u + 18.,
                y + v + 13.,
                &count.to_string(),
                1.72,
                if chosen {
                    super::INK
                } else if count > stock.carriers {
                    MUTED
                } else {
                    PAPER
                },
            );
        }
    }
}
