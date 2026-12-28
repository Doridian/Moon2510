//! Daylight vision on the original 4 by 4 tile grid. A bit denotes one side,
//! independent of unit order. Only permanent exploration needs to be saved.
use super::{Error, Order, Player, Pos, Role, Unit, World};

#[derive(Clone, Debug, Default)]
pub(super) struct Vision {
    fog: bool,
    now: Vec<u16>,
    seen: Vec<u16>,
}

const CELL: u16 = 4;

fn reveal(cells: &mut [u16], width: u16, height: u16, unit: &Unit) {
    if unit.is_dormant() {
        return;
    }
    let x = unit.pos.x / CELL;
    let y = unit.pos.y / CELL;
    let r = u16::from(unit.sight());
    let mask = 1u16 << unit.player.0;
    // Radius one includes the diagonals. Larger radii use the closed disk.
    for row in y.saturating_sub(r)..=(y + r).min(height - 1) {
        let dy = row.abs_diff(y);
        for col in x.saturating_sub(r)..=(x + r).min(width - 1) {
            let dx = col.abs_diff(x);
            if r == 1 || dx * dx + dy * dy <= r * r {
                cells[usize::from(row * width + col)] |= mask;
            }
        }
    }
}

impl World {
    pub fn fog_enabled(&self) -> bool {
        self.vision.fog
    }

    pub fn tracks_exploration(&self) -> bool {
        !self.vision.seen.is_empty()
    }

    fn cell_count(&self) -> usize {
        usize::from(self.land.width().div_ceil(CELL))
            * usize::from(self.land.height().div_ceil(CELL))
    }

    fn sees(&self, player: Player, at: Pos, cells: &[u16]) -> bool {
        let Ok(bit) = player.bit() else { return false };
        if at.x >= self.land.width() || at.y >= self.land.height() || self.participants & bit == 0 {
            return false;
        }
        let index = (at.y / CELL) * self.land.width().div_ceil(CELL) + at.x / CELL;
        cells.is_empty() || cells[usize::from(index)] & bit != 0
    }

    pub fn visible(&self, player: Player, at: Pos) -> bool {
        self.sees(
            player,
            at,
            if self.vision.fog {
                &self.vision.now
            } else {
                &[]
            },
        )
    }

    pub fn explored(&self, player: Player, at: Pos) -> bool {
        self.sees(player, at, &self.vision.seen)
    }

    pub fn visible_units(&self, viewer: Player) -> impl Iterator<Item = &Unit> {
        self.units()
            .filter(move |unit| self.visible_unit(viewer, unit))
    }

    pub fn enable_fog(&mut self) -> Result<(), Error> {
        self.start_exploration(true)
    }

    pub(crate) fn start_exploration(&mut self, fog: bool) -> Result<(), Error> {
        if self.tick != 0 {
            return Err(Error::InvalidVisionSetup);
        }
        self.vision.fog |= fog;
        let count = self.cell_count();
        self.vision.seen.resize(count, 0);
        self.refresh_vision();
        Ok(())
    }

    // ShowArea records explored cells, independent of live unit sight.
    pub(crate) fn show_ed_area(&mut self, at: Pos, radius: u16) {
        self.show_player_area(at, radius);
    }

    pub(crate) fn show_lc_area(&mut self, at: Pos, radius: u16) {
        self.show_player_area(at, radius);
    }

    fn show_player_area(&mut self, at: Pos, radius: u16) {
        let width = self.land.width().div_ceil(CELL);
        let x = at.x / CELL;
        let y = at.y / CELL;
        let reach = radius.div_ceil(CELL);
        for row in y.saturating_sub(reach)..=(y + reach).min(self.land.height().div_ceil(CELL) - 1)
        {
            for col in x.saturating_sub(reach)..=(x + reach).min(width - 1) {
                let dx = x.abs_diff(col);
                let dy = y.abs_diff(row);
                if dx.max(dy) + dx.min(dy) / 2 <= reach {
                    self.vision.seen[usize::from(row * width + col)] |= 1 << 1;
                }
            }
        }
    }

    fn current_vision(&mut self) {
        let width = self.land.width().div_ceil(CELL);
        let height = self.land.height().div_ceil(CELL);
        self.vision.now.resize(self.cell_count(), 0);
        self.vision.now.fill(0);
        for unit in self.units.values() {
            reveal(&mut self.vision.now, width, height, unit);
        }
    }

    pub(super) fn refresh_vision(&mut self) {
        if !self.tracks_exploration() {
            return;
        }
        self.current_vision();
        // Setup may replace a provisional profile with a shorter sight range.
        if self.tick == 0 {
            self.vision.seen.fill(0);
        }
        for (known, visible) in self.vision.seen.iter_mut().zip(&self.vision.now) {
            *known |= visible;
        }
        if !self.vision.fog {
            return;
        }
        // An old attack order must not keep tracking a target behind the fog.
        let mut lost = Vec::new();
        for unit in self.units() {
            let target = match unit.order() {
                Order::Attack(id) => Some(id),
                _ => unit.check.map(|c| c.target),
            };
            if let Some(id) = target
                && !self
                    .unit(id)
                    .is_some_and(|target| self.visible_unit(unit.player, target))
            {
                lost.push(unit.id);
            }
        }
        for id in lost {
            if let Some(unit) = self.units.get_mut(&id) {
                unit.check = None;
                if let Role::Vehicle { order, .. } = &mut unit.role {
                    *order = Order::Idle;
                    unit.travel_progress = 0;
                }
            }
        }
    }

    pub(super) fn write_vision(&self, bytes: &mut Vec<u8>) {
        bytes.push(if self.vision.fog {
            2
        } else {
            u8::from(self.tracks_exploration())
        });
        for mask in &self.vision.seen {
            bytes.extend(mask.to_le_bytes());
        }
    }

    pub(super) fn read_vision(&mut self, input: &mut &[u8]) -> Result<(), Error> {
        let (&mode, rest) = input.split_first().ok_or(Error::InvalidSnapshot)?;
        *input = rest;
        self.vision.fog = match mode {
            0 if !self.lc3() => return Ok(()),
            1 if self.tutorial_credits() || self.conquest() || self.ed_campaign() || self.lc3() => {
                false
            }
            2 => true,
            _ => return Err(Error::InvalidSnapshot),
        };
        let (masks, rest) = input
            .split_at_checked(self.cell_count() * 2)
            .ok_or(Error::InvalidSnapshot)?;
        *input = rest;
        self.current_vision();
        for (&bytes, &visible) in masks.as_chunks::<2>().0.iter().zip(&self.vision.now) {
            let mask = u16::from_le_bytes(bytes);
            if mask & !self.participants != 0
                || mask & visible != visible
                || self.tick == 0 && mask != visible
            {
                return Err(Error::InvalidSnapshot);
            }
            self.vision.seen.push(mask);
        }
        Ok(())
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::land::Land;
    use crate::world::Command;

    const A: Player = Player(0);
    const B: Player = Player(15);

    fn setup() -> World {
        let mut world = World::new(Land::flat(32, 32).unwrap(), 12);
        world.spawn(A, Pos { x: 12, y: 12 }).unwrap();
        world.spawn(B, Pos { x: 31, y: 31 }).unwrap();
        world.enable_fog().unwrap();
        world
    }

    #[test]
    fn daylight_cells_use_a_disk_and_include_radius_one_diagonals() {
        let mut w = setup();
        assert!(w.visible(A, Pos { x: 23, y: 12 }));
        assert!(!w.visible(A, Pos { x: 20, y: 16 }));
        assert!(!w.visible(A, Pos { x: 24, y: 12 }));
        assert!(w.visible(B, Pos { x: 31, y: 31 }));
        assert!(!w.visible(Player(16), Pos { x: 0, y: 0 }));
        assert!(!w.visible(A, Pos { x: 32, y: 0 }));
        let actor = w.units().next().unwrap();
        let mut combat = actor.combat;
        combat.sight = 1;
        w.set_initial_profile(actor.id(), combat, 100).unwrap();
        assert!(w.visible(A, Pos { x: 19, y: 19 }));
        assert!(!w.explored(A, Pos { x: 20, y: 12 }));
        assert_eq!(
            World::restore(w.land().clone(), &w.snapshot())
                .unwrap()
                .snapshot(),
            w.snapshot()
        );
    }

    #[test]
    fn forged_discovery_bits_and_missing_current_sight_are_rejected() {
        let w = setup();
        let bytes = w.snapshot();
        let first = bytes.len() - w.cell_count() * 2;
        for (index, bit) in [(first, 1), (first, 8), (bytes.len() - 1, 128)] {
            let mut forged = bytes.clone();
            forged[index] ^= bit;
            assert!(World::restore(w.land().clone(), &forged).is_err());
        }
        assert!(World::restore(w.land().clone(), &bytes[..bytes.len() - 1]).is_err());
    }

    #[test]
    fn moving_out_of_sight_stops_pursuit_and_prevents_retargeting() {
        let mut w = World::new(Land::flat(32, 32).unwrap(), 19);
        let unit = w.spawn(A, Pos { x: 8, y: 8 }).unwrap();
        let previous = Pos { x: 19, y: 8 };
        let target = w.spawn(B, previous).unwrap();
        w.enable_fog().unwrap();
        let attack = Command::Attack { unit, target };
        w.issue(A, attack).unwrap();
        w.issue(
            B,
            Command::Move {
                unit: target,
                to: Pos { x: 28, y: 8 },
            },
        )
        .unwrap();
        w.step().unwrap();
        assert_eq!(w.unit(unit).unwrap().command(), None);
        assert_eq!(w.issue(A, attack), Err(Error::UnknownUnit));
        assert_eq!(w.visible_units(A).count(), 1);
        assert!(w.explored(A, previous));
        assert!(!w.explored(A, w.unit(target).unwrap().pos()));
        assert_eq!(w.enable_fog(), Err(Error::InvalidVisionSetup));
        let bytes = w.snapshot();
        assert_eq!(
            World::restore(w.land().clone(), &bytes).unwrap().snapshot(),
            bytes
        );
    }
}
