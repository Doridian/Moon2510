//! Large fallback factory. Only the owner sees the rolling shutter and
//! launch signals. Derive both from the presented frame, including on seek.
use super::{INK, Player, Sprite, Unit, World, shade};

const OPEN_SLATS: i32 = 8;

#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
struct Door {
    raised: i32,
    lamps: Option<u32>,
}

impl Door {
    fn at(world: &World, unit: &Unit, viewer: Player) -> Self {
        if unit.player() != viewer || !unit.is_factory() {
            return Self::default();
        }
        let Some((1.., left)) = unit.production() else {
            return Self::default();
        };
        let total = super::production_ticks(world, unit.id());
        let Some(elapsed) = total.checked_sub(left).filter(|_| total > 0) else {
            return Self::default();
        };
        // Only open in the second half of the build. Keep the last slat
        // down until launch so a blocked exit is unambiguous.
        let raised = (2 * OPEN_SLATS * i32::from(elapsed) / i32::from(total) - OPEN_SLATS).max(0);
        let lamps = if world.production_paused(unit.player()) || !world.powered(unit.id()) {
            0xffc35c
        } else if left == 0 {
            0xff6545
        } else {
            0x76e9ac
        };
        Self {
            raised,
            lamps: Some(lamps),
        }
    }
}

/// Mesh shutter travel and lamp RGB, in the same eight steps as the sprite.
pub(in crate::display) fn factory_signal(world: &World, unit: &Unit, viewer: Player) -> [f32; 4] {
    let door = Door::at(world, unit, viewer);
    let Some(lamps) = door.lamps else {
        return [0.; 4];
    };
    let [_, r, g, b] = lamps.to_be_bytes();
    let [r, g, b] = [r, g, b].map(|v| f32::from(v) / 255.);
    [door.raised as f32 / OPEN_SLATS as f32, r, g, b]
}

impl Sprite<'_> {
    pub(super) fn hangar(&mut self, color: u32, world: &World, unit: &Unit, viewer: Player) {
        let door = Door::at(world, unit, viewer);
        // Back wall and sloping, ribbed roof.
        self.box_at(2, 6, 28, 21, INK);
        self.box_at(3, 6, 26, 8, 0x475e6c);
        self.box_at(4, 6, 24, 6, 0x788f99);
        self.box_at(4, 6, 24, 1, 0xc6dcdd);
        for x in [11, 14, 17, 20] {
            self.box_at(x, 7, 1, 5, 0x516874);
        }
        self.box_at(8, 11, 16, 3, color);
        self.face([8, 11], [22, 11], [8, 13], shade(color, 42));
        // An inset guide track on each side of the loading bay.
        for x in [3, 24] {
            self.box_at(x, 13, 5, 12, shade(color, -68));
            self.box_at(x, 14, 4, 7, color);
            self.box_at(x, 14, 1, 7, shade(color, 44));
            self.box_at(x, 22, 5, 3, 0x455865);
            self.box_at(x, 22, 5, 1, 0x91a5a7);
            self.box_at(x, 4, 5, 9, 0x273c46);
            self.box_at(x, 4, 5, 6, 0x9db2b2);
            self.box_at(x + 1, 5, 3, 4, INK);
            self.box_at(x + 1, 7, 3, 2, 0x48616a);
            self.box_at(x + 1, 15, 3, 4, INK);
            self.box_at(x + 1, 16, 2, 2, door.lamps.unwrap_or(0x374652));
        }
        // A tracked chassis waiting behind the sliding door.
        if door.raised > 0 {
            self.box_at(11, 18, 10, 5, shade(color, -75));
            self.box_at(11, 20, 10, 1, color);
            for x in [10, 19] {
                self.box_at(x, 18, 3, 6, 0x344956);
                self.box_at(x, 21, 3, 1, 0x657c84);
                self.box_at(x, 23, 3, 1, 0x657c84);
            }
            for x in [13, 17] {
                self.box_at(x, 21, 2, 1, 0xffecaf);
            }
        }
        let height = 1 + OPEN_SLATS - door.raised;
        self.box_at(9, 15, 14, height, 0x546c78);
        for y in (15..15 + height).step_by(2) {
            self.box_at(9, y, 14, 1, 0x243743);
        }
        self.box_at(9, 14 + height, 14, 1, 0x92a9b0);
        for x in [10, 14, 18, 22] {
            self.stroke([x - 1, 27], [x + 1, 25], 0xffc35c);
        }
    }
}
