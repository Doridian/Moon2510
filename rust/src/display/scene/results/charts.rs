//! Compare final balances and surviving forces. No historical series are
//! implied by the end-of-match snapshot.
use super::{
    CORAL, Canvas, FIRST, GOLD, INK, MINT, MUTED, PAPER, Page, RULE, SkirmishResult, WIDTH, art,
    interface,
};

#[derive(Clone, Copy, PartialEq, Eq)]
enum Metric {
    Vehicles,
    Buildings,
    Queue,
    Ore,
    Gifts,
    Spent,
    Credits,
}

impl Metric {
    fn value(self, row: &SkirmishResult) -> i64 {
        match self {
            Self::Vehicles => i64::from(row.vehicles),
            Self::Buildings => i64::from(row.buildings),
            Self::Queue => i64::from(row.queued),
            Self::Ore => i64::from(row.income),
            Self::Gifts => i64::from(row.gifts),
            Self::Spent => i64::from(row.spent),
            Self::Credits => i64::from(row.credits),
        }
    }

    fn text(self, value: i64) -> String {
        if self == Self::Gifts && value != 0 {
            format!("{value:+}")
        } else {
            value.to_string()
        }
    }

    // Normalized horizontal interval. A gift column reserves equal space
    // for both signs even if one player made most of the transfers.
    fn span(self, value: i64, peak: u64) -> [f32; 2] {
        let fraction = value as f32 / peak.max(1) as f32;
        if self == Self::Gifts {
            let end = 0.5 + 0.5 * fraction;
            [end.min(0.5), end.max(0.5)]
        } else {
            [0., fraction]
        }
    }
}

pub(super) fn draw(
    c: &mut Canvas,
    rows: &[SkirmishResult],
    page: Page,
    [x, y]: [f32; 2],
    height: f32,
) {
    use Metric::*;
    let series: &[(Metric, &str)] = match page {
        Page::Table => return,
        Page::Forces => &[
            (Vehicles, "VEHICLES"),
            (Buildings, "BUILDINGS"),
            (Queue, "QUEUED"),
        ],
        Page::Economy => &[
            (Ore, "ORE"),
            (Gifts, "NET GIFTS"),
            (Spent, "NET SPENT"),
            (Credits, "CREDITS"),
        ],
    };
    let start = x + 248.;
    let width = (WIDTH - 248. - 16.) / series.len() as f32;
    for (i, &(metric, title)) in series.iter().enumerate() {
        let left = start + i as f32 * width;
        let header = [left, y + FIRST - 34., width, 32.];
        let ink = if c.interface.is_some() { GOLD } else { MUTED };
        interface::label(c, header, title, ink);
        let peak = rows
            .iter()
            .map(|row| metric.value(row).unsigned_abs())
            .max()
            .unwrap_or(0);
        let digits = peak.to_string().len() + usize::from(metric == Gifts);
        let number = (digits as f32 * 12. + 8.).max(50.);
        let track = width - number - 20.;
        for (slot, row) in rows.iter().enumerate() {
            let top = y + FIRST + slot as f32 * height;
            let mid = top + height * 0.5;
            let value = metric.value(row);
            let color = match metric {
                Gifts if value < 0 => CORAL,
                Gifts if value > 0 => MINT,
                _ => art::team(row.player),
            };
            c.rect(left + 10., mid - 6., track, 12., INK);
            let [from, to] = metric.span(value, peak);
            if to > from {
                c.rect(
                    left + 10. + track * from,
                    mid - 5.,
                    track * (to - from),
                    10.,
                    color,
                );
            }
            if metric == Gifts {
                c.rect(left + 10. + track * 0.5 - 0.5, mid - 9., 1., 18., MUTED);
            }
            c.rect(left, top + 5., 1., height - 10., RULE);
            let ink = match metric {
                Gifts if value != 0 => color,
                Credits => GOLD,
                _ => PAPER,
            };
            interface::label(
                c,
                [left + width - number - 4., top, number, height],
                &metric.text(value),
                ink,
            );
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn zero_counts_and_full_range_gifts_have_bounded_bars() {
        assert_eq!(Metric::Vehicles.span(0, 0), [0., 0.]);
        assert_eq!(Metric::Gifts.span(0, 0), [0.5; 2]);
        assert_eq!(Metric::Gifts.span(-4, 8), [0.25, 0.5]);
        assert_eq!(Metric::Gifts.span(8, 8), [0.5, 1.]);
        let sent = i64::from(i32::MIN);
        assert_eq!(Metric::Gifts.span(sent, sent.unsigned_abs()), [0., 0.5]);
        assert_eq!(Metric::Gifts.text(sent), "-2147483648");
        assert_eq!(Metric::Gifts.text(i64::from(i32::MAX)), "+2147483647");
        assert_eq!(
            Metric::Credits.span(u32::MAX.into(), u32::MAX.into()),
            [0., 1.]
        );
    }
}
