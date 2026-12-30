//! Sorting affects only the open comparison table. The factory cycle,
//! launch choices and network settings keep their original order.
use super::{Canvas, GOLD, maps::List, products::Product, products_view::STATS};

#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub(in crate::display::browser) enum Column {
    #[default]
    Number,
    Credits,
    Ticks,
    Hp,
    Armor,
    Range,
    Volley,
}

const COLUMNS: [Column; 6] = [
    Column::Credits,
    Column::Ticks,
    Column::Hp,
    Column::Armor,
    Column::Range,
    Column::Volley,
];

#[derive(Clone, Copy, Default)]
pub(super) struct Order {
    column: Column,
    descending: bool,
}

impl Column {
    fn value(self, p: &Product) -> u32 {
        match self {
            Self::Number => p.number as u32,
            Self::Credits => p.price,
            Self::Ticks => p.ticks.into(),
            Self::Hp => p.profile.hp.into(),
            Self::Armor => p.profile.armor.into(),
            Self::Range => p.profile.range_half_tiles.into(),
            Self::Volley => p.profile.damage.into(),
        }
    }
}

impl Order {
    pub(super) fn column(self) -> Column {
        self.column
    }

    pub(super) fn next(self) -> Column {
        match self.column {
            Column::Number => Column::Credits,
            Column::Credits => Column::Ticks,
            Column::Ticks => Column::Hp,
            Column::Hp => Column::Armor,
            Column::Armor => Column::Range,
            Column::Range => Column::Volley,
            Column::Volley => Column::Number,
        }
    }

    pub(super) fn click([x, y]: [f32; 2]) -> Option<Column> {
        if !(74.0..110.).contains(&y) {
            return None;
        }
        if (40.0..124.).contains(&x) {
            return Some(Column::Number);
        }
        if !(600.0..1160.).contains(&x) {
            return None;
        }
        COLUMNS
            .into_iter()
            .zip(STATS)
            .find_map(|(column, (end, _))| (x < end + 4.).then_some(column))
            .or(Some(Column::Volley))
    }

    pub(super) fn change(&mut self, list: &mut List<Product>, column: Column) {
        let Some(selected) = list.entries.get(list.cursor).map(|p| p.number) else {
            return;
        };
        self.descending = if column == Column::Number {
            false
        } else if self.column == column {
            !self.descending
        } else {
            !matches!(column, Column::Credits | Column::Ticks)
        };
        self.column = column;
        // Only reverse the primary key. Equal values retain their catalog
        // order even after a sequence of unrelated sorts.
        list.entries.sort_unstable_by_key(|p| {
            let value = column.value(p);
            (if self.descending { !value } else { value }, p.number)
        });
        if let Some(index) = list.entries.iter().position(|p| p.number == selected) {
            list.cursor = index;
        }
    }

    pub(super) fn draw(self, c: &mut Canvas, [x, y]: [f32; 2]) {
        let (left, right) = COLUMNS
            .into_iter()
            .zip(STATS)
            .find(|(col, _)| *col == self.column)
            .map_or((60., 98.), |(_, (end, title))| {
                (end - title.len() as f32 * 12.6, end)
            });
        let mid = x + (left + right) * 0.5;
        let (base, tip) = if self.descending {
            (101., 108.)
        } else {
            (108., 101.)
        };
        c.tri(
            [mid - 6., y + base],
            [mid + 6., y + base],
            [mid, y + tip],
            GOLD,
        );
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use moon2510::world::FactoryProfile;

    fn product(number: usize, price: u32, range: u16) -> Product {
        Product {
            number,
            name: [format!("HULL{number}"), "GUN".into()],
            default: number == 1,
            price,
            ticks: 20,
            profile: FactoryProfile {
                hp: 101,
                armor: 0,
                range_half_tiles: range,
                damage: 10,
                rounds: 2,
                delay: 5,
                effect: "DIRECT",
            },
        }
    }

    #[test]
    fn repeated_sorts_preserve_the_row_and_break_ties_by_catalog_number() {
        let mut order = Order::default();
        let mut list = List {
            entries: vec![product(1, 50, 11), product(2, 20, 12), product(3, 20, 11)],
            cursor: 2,
        };
        for (column, expected) in [
            (Column::Credits, [2, 3, 1]),
            (Column::Credits, [1, 2, 3]),
            (Column::Range, [2, 1, 3]),
            (Column::Range, [1, 3, 2]),
            (Column::Number, [1, 2, 3]),
        ] {
            order.change(&mut list, column);
            assert!(list.entries.iter().map(|p| p.number).eq(expected));
            assert_eq!(list.entries[list.cursor].number, 3);
        }
    }

    #[test]
    fn column_headers_match_the_keyboard_cycle_and_do_not_cover_rows() {
        let mut order = Order::default();
        for (column, (end, title)) in COLUMNS.into_iter().zip(STATS) {
            assert_eq!(order.next(), column);
            let left = end - title.len() as f32 * 12.6;
            assert_eq!(Order::click([left + 1., 89.]), Some(column));
            assert_eq!(Order::click([end - 5., 89.]), Some(column));
            assert_eq!(Order::click([end - 5., 112.]), None);
            order.column = column;
        }
        assert_eq!(order.next(), Column::Number);
        assert_eq!(Order::click([66., 90.]), Some(Column::Number));
        assert_eq!(Order::click([400., 90.]), None);
    }
}
