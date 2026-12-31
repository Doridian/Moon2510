//! Procedural map symbols in screen space. Nothing here advances the world.
mod ammo;
mod beams;
mod electronics;
mod factory;
pub(super) use factory::factory_signal;
mod mine;
mod naval;
#[cfg(test)]
mod naval_test;
pub(super) use naval::ship_muzzle;
mod radar;
mod tanks;
mod tracer;

use super::{
    Canvas,
    facing::{Facing, SIN},
};
use moon2510::world::{Building, FlightPhase, GridKind, Player, Unit, World};

const INK: u32 = 0x09171e;
pub(super) const SHIELD: u32 = 0x55bbff;
pub(super) const TRAVEL: u32 = 0x61f2d5;
pub(super) const ALLY: u32 = 0x74ff92;
const SHIELD_TRACK: u32 = 0x1b4567;
const SWITCH_OFF: u32 = 0xff7867;
const SALE: u32 = 0xffb05a;
const FOAM: u32 = 0xb9edf1;

pub(super) fn team(player: Player) -> u32 {
    const COLORS: [u32; 16] = [
        0x48e6f4, 0xff7964, 0xffcc59, 0xb39aff, 0x8de870, 0xff8acb, 0x719bff, 0xf4f4dc, 0xff9e44,
        0x42ca93, 0xbeef43, 0xdeb899, 0xec4d84, 0x58b1da, 0xea91fe, 0x90b3ac,
    ];
    COLORS[usize::from(player.0) % COLORS.len()]
}

pub(super) fn unit_color(unit: &Unit) -> u32 {
    if unit.is_dormant() {
        0x93aebd
    } else {
        team(unit.player())
    }
}

pub(super) fn ally_mark(c: &mut Canvas, [x, y]: [f32; 2], r: f32) {
    if c.no_hud {
        return;
    }
    c.rect(x - r - 1., y - r - 1., 2. * r + 2., 2. * r + 2., INK);
    let arm = r * 0.3;
    c.rect(x - r, y - arm, 2. * r, 2. * arm, ALLY);
    c.rect(x - arm, y - r, 2. * arm, 2. * r, ALLY);
}

fn shade(rgb: u32, delta: i32) -> u32 {
    let channel = |shift: u32| (((rgb >> shift) & 255) as i32 + delta).clamp(0, 255) as u32;
    channel(16) << 16 | channel(8) << 8 | channel(0)
}

pub(super) fn border(canvas: &mut Canvas, origin: [f32; 2], size: f32) {
    let [x, y] = origin;
    canvas.rect(x, y, size, size, 0x15232a);
    if size >= 8. {
        let mut tile = Sprite {
            canvas,
            origin,
            scale: size / 32.,
        };
        tile.stroke([10, 22], [22, 10], 0x213139);
    }
}

// One design grid of 32 × 32 for all zoom levels. The light comes from above.
struct Sprite<'a> {
    canvas: &'a mut Canvas,
    origin: [f32; 2],
    scale: f32,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
enum VehicleArmament {
    Gun,
    AntiAir,
    Unarmed,
}

impl VehicleArmament {
    fn of(unit: &Unit) -> Self {
        // The arena gun has no installed weapon profile.
        if unit.can_attack_ground() {
            Self::Gun
        } else if unit.anti_air_damage().is_some() {
            Self::AntiAir
        } else {
            Self::Unarmed
        }
    }
}

// Project map bearings back onto the tactical grid, undoing the correction
// for the mesh camera pitch in facing::bearing.
pub(super) fn projected_step(scale: f32, bearing: f32) -> [f32; 2] {
    let (east, north) = bearing.sin_cos();
    let down = -north * SIN;
    let step = scale / east.hypot(down);
    [east * step, down * step]
}

const BARREL_LENGTH: i32 = 15;

pub(super) fn vehicle_muzzle(center: [f32; 2], size: f32, facing: Facing) -> [f32; 2] {
    let [x, y] = projected_step(size / 32., facing.turret);
    [
        center[0] + BARREL_LENGTH as f32 * x,
        center[1] + BARREL_LENGTH as f32 * y,
    ]
}

fn site_guns(unit: &Unit) -> u8 {
    unit.grid_kind()
        .map_or_else(|| unit.lc_guns(), GridKind::guns)
}

// Sockets are fixed to the foundation. Drawing and firing use the same
// socket order, while all barrels follow the current turret bearing.
fn tower_socket(
    center: [f32; 2],
    size: f32,
    hull: f32,
    guns: u8,
    ordinal: usize,
) -> ([f32; 2], f32) {
    if guns < 2 {
        return (center, size);
    }
    if guns >= 3 {
        // ED and UCS heavy towers have a raised center gun and two wings.
        // The fort's four slots run in diagonal pairs across the roof.
        let ([ahead, side], scale) = if guns == 3 {
            ([[3.5, 0.], [-2.5, 7.], [-2.5, -7.]][ordinal % 3], 0.46)
        } else {
            (
                [[-5., -5.], [5., 5.], [5., -5.], [-5., 5.]][ordinal % 4],
                0.48,
            )
        };
        let [x, y] = projected_step(size / 32., hull);
        return (
            [
                center[0] + ahead * x - side * y,
                center[1] + ahead * y + side * x,
            ],
            size * scale,
        );
    }
    let side = if ordinal.is_multiple_of(2) { -1. } else { 1. };
    let d = projected_step(size * 6. / 32., hull + std::f32::consts::FRAC_PI_2);
    (std::array::from_fn(|i| center[i] + side * d[i]), size * 0.6)
}

pub(super) fn lc_muzzle(
    unit: &Unit,
    center: [f32; 2],
    size: f32,
    facing: Facing,
    ordinal: usize,
) -> Option<[f32; 2]> {
    let guns = site_guns(unit);
    let (socket, size) = tower_socket(center, size, facing.hull, guns, ordinal);
    (guns > 0).then(|| vehicle_muzzle(socket, size, facing))
}

// An oriented 32 × 32 grid for hulls and independently rotating turrets.
// Only these parts turn. The parent sprite still paints upright status bars.
struct OrientedPart<'a> {
    canvas: &'a mut Canvas,
    center: [f32; 2],
    forward: [f32; 2],
}

impl<'a> OrientedPart<'a> {
    fn new(canvas: &'a mut Canvas, center: [f32; 2], scale: f32, bearing: f32) -> Self {
        Self {
            canvas,
            center,
            forward: projected_step(scale, bearing),
        }
    }

    fn at(&self, [x, y]: [i32; 2]) -> [f32; 2] {
        let (x, y) = ((x - 16) as f32, (y - 16) as f32);
        let [u, v] = self.forward;
        [
            self.center[0] + x * u - y * v,
            self.center[1] + x * v + y * u,
        ]
    }

    fn face(&mut self, a: [i32; 2], b: [i32; 2], c: [i32; 2], rgb: u32) {
        self.canvas.tri(self.at(a), self.at(b), self.at(c), rgb);
    }

    fn box_at(&mut self, x: i32, y: i32, w: i32, h: i32, rgb: u32) {
        self.face([x, y], [x + w, y], [x + w, y + h], rgb);
        self.face([x, y], [x + w, y + h], [x, y + h], rgb);
    }

    // Both the tank and the small tower point at the same muzzle offset.
    fn gun(&mut self, color: u32, detailed: bool) {
        self.box_at(16, 14, BARREL_LENGTH, 4, INK);
        self.box_at(16, 15, BARREL_LENGTH - 1, 2, 0xd2e6e8);
        self.box_at(11, 11, 10, 10, INK);
        if detailed {
            self.box_at(16 + BARREL_LENGTH - 3, 14, 2, 4, 0x849da5);
            self.box_at(12, 12, 8, 8, 0x526974);
            self.face([12, 12], [20, 12], [12, 19], 0x8da5ab);
        }
        self.box_at(14, 14, 4, 4, color);
    }
}

impl Sprite<'_> {
    fn at(&self, [x, y]: [i32; 2]) -> [f32; 2] {
        [
            self.origin[0] + x as f32 * self.scale,
            self.origin[1] + y as f32 * self.scale,
        ]
    }

    fn box_at(&mut self, x: i32, y: i32, w: i32, h: i32, rgb: u32) {
        let [x, y] = self.at([x, y]);
        self.canvas
            .rect(x, y, w as f32 * self.scale, h as f32 * self.scale, rgb);
    }

    fn face(&mut self, a: [i32; 2], b: [i32; 2], c: [i32; 2], rgb: u32) {
        self.canvas.tri(self.at(a), self.at(b), self.at(c), rgb);
    }

    fn stroke(&mut self, a: [i32; 2], b: [i32; 2], rgb: u32) {
        self.canvas
            .line(self.at(a), self.at(b), self.scale.max(1.0), rgb);
    }

    fn body(&mut self, unit: &Unit, size: f32, loaded: bool, facing: Option<Facing>) {
        let color = unit_color(unit);
        let facing = facing.unwrap_or_default();
        if unit.is_aircraft() {
            self.aircraft(color, facing.hull);
        } else if unit.is_ship() {
            self.ship(color, !crate::terminal::unarmed(unit), facing);
        } else if unit.is_builder() {
            self.builder(color, facing.hull);
        } else if unit.is_carrier() {
            self.carrier(color, facing.hull, loaded);
        } else if let Some(building) = unit.building() {
            if size < 16.0 {
                self.small_building(color, building);
                return;
            }
            match building {
                Building::PowerPlant => self.power_plant(color),
                Building::LandingZone => {
                    self.box_at(2, 3, 28, 27, INK);
                    self.box_at(4, 5, 24, 22, 0x394f61);
                    for x in [4, 22] {
                        for y in [5, 24] {
                            self.box_at(x, y, 6, 3, color);
                            self.box_at(x + 2, y, 2, 2, 0xffd551);
                        }
                    }
                    self.symbol(building);
                }
                Building::Harbor => {
                    self.box_at(2, 3, 28, 26, INK);
                    self.box_at(4, 5, 24, 22, 0x234258);
                    self.box_at(4, 5, 24, 3, color);
                    for x in [4, 24] {
                        self.box_at(x, 8, 4, 18, color);
                    }
                    self.symbol(building);
                }
                Building::Factory => self.factory(color),
                Building::Base => self.base(color),
                Building::Mine => self.mine(color),
                Building::Refinery => self.refinery(color),
                Building::Tower => self.tower(color, facing, 1),
            }
        } else {
            self.vehicle(color, VehicleArmament::of(unit), facing, loaded);
        }
    }

    fn aircraft(&mut self, color: u32, bearing: f32) {
        let center = self.at([16, 16]);
        let mut plane = OrientedPart::new(self.canvas, center, self.scale, bearing);
        // The nose, swept wingtips and twin fins stay within a 12-unit
        // radius so the altitude strip stays clear as the plane banks.
        plane.box_at(6, 12, 15, 8, INK);
        plane.face([21, 12], [28, 16], [21, 20], INK);
        for side in [-1, 1] {
            plane.face([10, 16 + 10 * side], [24, 16], [13, 16], INK);
            plane.face([6, 16 + 6 * side], [13, 16], [6, 16], INK);
            plane.face([12, 16 + 7 * side], [22, 16], [14, 16], color);
            plane.face([7, 16 + 4 * side], [12, 16], [7, 16], color);
        }
        plane.box_at(8, 13, 13, 6, color);
        plane.face([21, 13], [26, 16], [21, 19], color);
        if self.scale < 20. / 32. {
            return;
        }
        // Faceted wings, dark canopy with a glint and twin exhaust ports.
        plane.face([12, 9], [21, 15], [16, 14], shade(color, 52));
        plane.face([12, 23], [21, 17], [15, 18], shade(color, -76));
        plane.face([16, 13], [24, 16], [16, 19], INK);
        plane.face([17, 14], [22, 16], [17, 17], 0xb9eaff);
        plane.box_at(6, 13, 4, 6, INK);
        for y in [13, 17] {
            plane.box_at(6, y, 2, 2, 0xffae56);
        }
    }

    fn ship(&mut self, color: u32, armed: bool, facing: Facing) {
        let center = self.at([16, 16]);
        if self.scale * 32. >= naval::DETAIL {
            naval::draw(self.canvas, center, self.scale, color, armed, facing);
            return;
        }
        let mut hull = OrientedPart::new(self.canvas, center, self.scale, facing.hull);
        // The forked wake is part of the silhouette, independent of orders.
        // Keep the square stern and pointed bow even on distant symbols.
        hull.face([3, 7], [4, 11], [18, 12], FOAM);
        hull.face([3, 25], [4, 21], [18, 20], FOAM);
        hull.box_at(5, 9, 15, 14, INK);
        hull.face([20, 9], [32, 16], [20, 23], INK);
        hull.box_at(7, 11, 13, 10, color);
        hull.face([20, 11], [28, 16], [20, 21], color);
        if self.scale < 0.5 {
            hull.box_at(10, 13, 6, 6, INK);
            return;
        }
        // Raised bridge with dark windows and a shaded starboard hull.
        hull.box_at(7, 19, 13, 2, shade(color, -72));
        hull.face([20, 19], [28, 16], [20, 21], shade(color, -72));
        hull.box_at(9, 11, 8, 10, INK);
        hull.box_at(10, 12, 6, 7, 0x8aa1a9);
        hull.box_at(10, 12, 6, 2, 0xe0f1f4);
        hull.box_at(14, 14, 2, 4, 0x234251);
        if armed {
            let pivot = hull.at([20, 16]);
            let mut gun = OrientedPart::new(self.canvas, pivot, self.scale, facing.turret);
            gun.box_at(14, 13, 5, 6, INK);
            gun.box_at(15, 14, 3, 4, 0x86989e);
            gun.box_at(17, 15, 6, 2, 0xe0f1f4);
        }
    }

    fn vehicle(&mut self, color: u32, armament: VehicleArmament, facing: Facing, loaded: bool) {
        let center = self.at([16, 16]);
        let detailed = self.scale >= 0.625;
        let mut hull = OrientedPart::new(self.canvas, center, self.scale, facing.hull);
        // A wedge at the front and two dark tracks show the direction of
        // travel even when the turret is aiming back over the engine.
        hull.box_at(6, 10, 18, 12, INK);
        hull.face([24, 10], [28, 16], [24, 22], INK);
        for y in [7, 20] {
            hull.box_at(7, y, 18, 5, INK);
            if detailed {
                hull.box_at(8, y + 1, 16, 2, 0x758d93);
                if self.scale >= 1. {
                    for x in (10..24).step_by(3) {
                        hull.box_at(x, y + 1, 1, 3, 0x263941);
                    }
                }
            }
        }
        hull.box_at(7, 11, 16, 10, color);
        hull.face([23, 11], [26, 16], [23, 21], shade(color, -38));
        if detailed {
            hull.box_at(7, 11, 16, 1, shade(color, 58));
            hull.box_at(7, 20, 16, 1, shade(color, -78));
            hull.box_at(8, 13, 2, 6, 0x23363f);
        }
        if loaded {
            // The caller already filtered cargo by viewer, including at low zoom.
            hull.box_at(4, 12, 7, 8, INK);
            hull.box_at(5, 13, 5, 6, 0xffc33d);
            hull.box_at(5, 13, 5, 2, 0xffed9a);
        }
        if armament == VehicleArmament::Unarmed {
            hull.box_at(17, 13, 5, 6, 0x16303f);
            if detailed {
                hull.box_at(19, 13, 2, 6, 0x8edaff);
            }
            return;
        }
        let mut turret = OrientedPart::new(self.canvas, center, self.scale, facing.turret);
        if armament == VehicleArmament::AntiAir {
            // Paired launch tubes with contrasting caps and an open center.
            for y in [9, 17] {
                turret.box_at(11, y, 15, 6, INK);
                turret.box_at(12, y + 1, 10, 4, 0x627d89);
                turret.box_at(22, y + 1, 3, 4, 0xffc76b);
                if detailed {
                    turret.box_at(12, y + 1, 10, 1, 0xd2e6e8);
                    turret.box_at(14, y + 1, 2, 4, 0x273e49);
                }
            }
        } else {
            turret.gun(color, detailed);
        }
    }

    fn tower(&mut self, color: u32, facing: Facing, guns: u8) {
        // A square emplacement with four painted corner braces. Only the
        // gun turns, leaving the owner visible from every bearing.
        self.box_at(4, 4, 24, 25, INK);
        self.box_at(6, 6, 20, 20, 0x425969);
        self.box_at(8, 8, 16, 16, INK);
        for x in [5, 21] {
            for y in [5, 21] {
                self.box_at(x, y, 6, 6, color);
                if self.scale >= 1. {
                    self.box_at(x, y, 6, 1, shade(color, 56));
                    self.box_at(x, y + 5, 6, 1, shade(color, -68));
                }
            }
        }
        let center = self.at([16, 16]);
        for i in 0..usize::from(guns) {
            let (socket, size) = tower_socket(center, self.scale * 32., facing.hull, guns, i);
            let mut turret = OrientedPart::new(self.canvas, socket, size / 32., facing.turret);
            turret.gun(color, size >= 20.);
        }
    }

    fn solar_panel(&mut self, color: u32) {
        self.box_at(11, 21, 10, 8, INK);
        self.box_at(13, 23, 6, 4, color);
        self.box_at(2, 5, 28, 19, INK);
        self.box_at(4, 7, 24, 15, color);
        for x in [5, 13, 21] {
            for y in [8, 15] {
                self.box_at(x, y, 6, 6, 0x235483);
                self.box_at(x, y, 6, 2, 0x6dafe1);
            }
        }
    }

    fn relay(&mut self, color: u32) {
        // A narrow pylon with a split crossarm, distinct from generators.
        self.box_at(5, 22, 22, 7, INK);
        self.box_at(7, 24, 18, 3, color);
        self.face([8, 23], [16, 3], [24, 23], INK);
        self.box_at(3, 8, 26, 7, INK);
        for x in [5, 21] {
            self.box_at(x, 10, 6, 3, color);
            self.box_at(x + 1, 15, 4, 3, 0x92dbff);
        }
        self.bolt();
    }

    fn battery(&mut self, color: u32) {
        self.box_at(11, 3, 10, 5, INK);
        self.box_at(5, 6, 22, 23, INK);
        self.box_at(7, 8, 18, 19, color);
        for y in [10, 16, 22] {
            self.box_at(9, y, 14, 3, 0x16303f);
            self.box_at(10, y, 12, 2, 0xffcd71);
        }
    }

    fn supply_center(&mut self, color: u32) {
        // A banded ammunition crate. The stenciled shells identify the
        // building, independent of stock, power or the viewer's team.
        self.box_at(2, 5, 28, 23, INK);
        self.box_at(4, 7, 24, 19, color);
        self.box_at(8, 7, 16, 19, 0x243743);
        self.box_at(4, 9, 24, 2, INK);
        for x in [11, 17] {
            self.face([x, 16], [x + 2, 12], [x + 4, 16], 0xffcd71);
            self.box_at(x, 16, 4, 7, 0xffcd71);
            if self.scale >= 1. {
                self.box_at(x, 20, 4, 1, 0x855b2c);
            }
        }
    }

    fn builder(&mut self, color: u32, bearing: f32) {
        // Keep the raised boom and bucket clear of the cab at every zoom.
        let center = self.at([16, 16]);
        let mut crane = OrientedPart::new(self.canvas, center, self.scale, bearing);
        crane.box_at(6, 18, 16, 6, INK);
        crane.box_at(5, 9, 12, 12, INK);
        crane.box_at(6, 10, 10, 10, color);
        if self.scale >= 0.625 {
            crane.box_at(7, 11, 7, 4, 0x234654);
            crane.box_at(11, 11, 3, 3, 0x8edaff);
            crane.box_at(7, 21, 14, 2, 0x83949a);
            for x in [10, 14, 18] {
                crane.box_at(x, 21, 2, 2, 0x263943);
            }
        }
        crane.face([10, 19], [19, 6], [25, 6], INK);
        crane.face([10, 19], [25, 6], [18, 20], INK);
        crane.face([12, 18], [20, 7], [24, 7], 0xffd551);
        crane.face([12, 18], [24, 7], [17, 19], 0xd89022);
        crane.box_at(23, 7, 2, 8, INK);
        crane.box_at(21, 13, 7, 7, INK);
        crane.box_at(22, 14, 5, 5, 0xffce46);
        if self.scale >= 0.625 {
            crane.box_at(22, 17, 5, 2, 0xd89022);
        }
    }

    fn carrier(&mut self, color: u32, bearing: f32, loaded: bool) {
        let center = self.at([16, 16]);
        let mut truck = OrientedPart::new(self.canvas, center, self.scale, bearing);
        truck.box_at(4, 10, 24, 12, INK);
        if self.scale >= 0.5 {
            for x in [6, 12, 21] {
                for y in [8, 20] {
                    truck.box_at(x, y, 5, 4, INK);
                    truck.box_at(x + 1, y + 1, 3, 2, 0x74858c);
                }
            }
        }
        // Only the bed contents vary with the viewer's knowledge of the load.
        truck.box_at(5, 10, 13, 12, color);
        truck.box_at(7, 12, 9, 8, INK);
        if self.scale >= 0.625 {
            truck.box_at(8, 13, 7, 6, 0x46515b);
        }
        if loaded {
            truck.face([7, 19], [11, 10], [16, 19], 0xe58529);
            truck.face([7, 19], [11, 10], [12, 19], 0xffdc66);
        }
        truck.box_at(19, 11, 8, 10, color);
        truck.box_at(22, 13, 4, 6, 0x16303f);
        if self.scale >= 0.625 {
            truck.box_at(24, 13, 2, 6, 0x8edaff);
            for y in [12, 18] {
                truck.box_at(26, y, 2, 2, 0xffea68);
            }
        }
    }

    fn bolt(&mut self) {
        self.face([17, 7], [10, 18], [18, 18], 0xffea68);
        self.face([15, 14], [22, 14], [14, 26], 0xffc73a);
    }

    // Keep the roof and the lower progress bars clear at close zoom.
    fn status_badge(&mut self) -> Sprite<'_> {
        let scale = (self.scale * 0.58).clamp(0.36, 1.05);
        let center = self.at(if self.scale >= 1. { [8, 11] } else { [16, 16] });
        Sprite {
            canvas: self.canvas,
            origin: center.map(|v| v - 16. * scale),
            scale,
        }
    }

    fn power_badge(&mut self, switched_off: bool) {
        let mut badge = self.status_badge();
        let scale = badge.scale;
        if switched_off {
            badge.power_switch_off();
        } else {
            badge.box_at(6, 6, 20, 21, INK);
            badge.bolt();
            badge.canvas.line(
                badge.at([8, 8]),
                badge.at([24, 24]),
                (2. * scale).max(1.),
                0xff6545,
            );
        }
    }

    fn power_switch_off(&mut self) {
        let [x, y] = self.at([16, 16]);
        let r = 6.6 * self.scale;
        let edge = r * 1.5;
        let width = (r * 0.36).max(1.);
        self.canvas
            .rect(x - edge, y - edge, 2. * edge, 2. * edge, INK);
        let mut prev = [x + 0.6 * r, y - 0.8 * r];
        for [dx, dy] in [
            [1., -0.25],
            [0.93, 0.4],
            [0.55, 0.85],
            [0., 1.],
            [-0.55, 0.85],
            [-0.93, 0.4],
            [-1., -0.25],
            [-0.6, -0.8],
        ] {
            let next = [x + dx * r, y + dy * r];
            self.canvas.line(prev, next, width, SWITCH_OFF);
            prev = next;
        }
        self.canvas
            .line([x, y - 1.2 * r], [x, y + 0.12 * r], width, SWITCH_OFF);
    }

    fn generator(&mut self, color: u32) {
        // Twin cooling banks flank a recessed high-voltage plate.
        self.box_at(2, 9, 28, 19, INK);
        self.box_at(3, 10, 26, 16, 0x43586a);
        self.box_at(9, 6, 14, 20, INK);
        self.box_at(10, 7, 12, 17, 0x253c49);
        self.face([10, 7], [22, 7], [10, 21], 0x344f5f);
        self.box_at(11, 5, 10, 2, 0x8196a0);
        self.box_at(11, 5, 10, 1, 0xb8cbcf);
        for x in [3, 22] {
            self.box_at(x - 1, 5, 9, 20, INK);
            self.box_at(x, 4, 7, 20, 0x53697a);
            self.box_at(x + 1, 4, 4, 18, 0x92a8ae);
            for y in [9, 14, 19] {
                self.box_at(x, y, 7, 4, INK);
                self.box_at(x, y, 7, 3, shade(color, -53));
                self.box_at(x, y, 5, 3, color);
                self.box_at(x + 1, y, 2, 3, shade(color, 44));
            }
            self.box_at(x, 4, 7, 5, 0x9eb5bb);
            self.box_at(x + 1, 5, 5, 3, INK);
            self.box_at(x + 1, 6, 5, 1, 0x566b7a);
            self.box_at(x, 24, 7, 2, 0x657d88);
            self.box_at(x, 24, 7, 1, 0xaec1c7);
        }
        self.bolt();
    }

    fn power_plant(&mut self, color: u32) {
        self.box_at(3, 8, 26, 20, INK);
        for x in [5, 21] {
            self.box_at(x - 1, 4, 8, 22, INK);
            self.box_at(x, 5, 6, 20, 0x53697a);
            self.box_at(x, 5, 6, 3, 0xbcd0cc);
            for y in [10, 15, 20] {
                self.box_at(x, y, 6, 3, color);
            }
        }
        self.bolt();
    }

    fn factory(&mut self, color: u32) {
        // Raised roof over a recessed loading bay, flanked by two stacks.
        self.box_at(3, 7, 27, 22, INK);
        self.box_at(2, 5, 27, 22, 0x1a2934);
        self.box_at(3, 6, 25, 18, 0x6f8387);
        self.box_at(4, 7, 23, 6, color);
        self.face([4, 7], [27, 7], [4, 10], shade(color, 48));
        self.box_at(7, 14, 17, 12, INK);
        self.box_at(9, 15, 13, 7, 0x394e59);
        for y in [16, 18, 20] {
            self.box_at(9, y, 13, 1, 0x152832);
        }
        for x in [3, 21] {
            self.box_at(x, 4, 7, 9, 0x263947);
            self.box_at(x, 4, 7, 6, 0x9db2b2);
            self.box_at(x + 1, 5, 5, 4, INK);
            self.box_at(x + 2, 7, 3, 2, 0x48616a);
        }
        for x in [3, 24] {
            self.box_at(x, 14, 4, 11, shade(color, -55));
            self.box_at(x, 14, 4, 6, color);
        }
        for x in [9, 13, 17, 21] {
            self.stroke([x - 1, 26], [x + 1, 23], 0xffc35c);
        }
    }

    fn base(&mut self, color: u32) {
        // Bunker with a strip of windows and a rooftop radar dish.
        self.box_at(2, 16, 28, 12, INK);
        self.box_at(4, 17, 24, 8, shade(color, -48));
        self.box_at(6, 12, 20, 12, INK);
        self.box_at(7, 13, 18, 4, color);
        self.box_at(8, 18, 16, 3, 0x92e3f6);
        for x in [12, 18] {
            self.box_at(x, 18, 2, 3, INK);
        }
        self.box_at(8, 22, 16, 3, color);
        self.box_at(14, 8, 4, 5, 0x607787);
        self.face([7, 4], [22, 11], [11, 13], INK);
        self.face([7, 4], [23, 10], [12, 12], 0xd1e3df);
        self.stroke([15, 9], [20, 4], 0xd1e3df);
        self.box_at(19, 4, 4, 3, color);
    }

    fn mine(&mut self, color: u32) {
        // Triangular headframe, suspended drill and a heap of ore.
        self.box_at(2, 22, 28, 6, INK);
        self.face([2, 24], [16, 2], [30, 24], INK);
        self.face([4, 24], [16, 5], [28, 24], color);
        self.face([10, 24], [16, 11], [22, 24], INK);
        self.box_at(15, 10, 2, 10, 0xd0e0e1);
        self.box_at(10, 5, 12, 6, INK);
        self.box_at(11, 6, 10, 3, color);
        self.face([9, 25], [16, 18], [23, 25], 0xe58529);
        self.face([9, 25], [16, 18], [15, 25], 0xffdc66);
    }

    fn refinery(&mut self, color: u32) {
        // Two stepped storage tanks connected by an overhead pipe.
        self.box_at(2, 23, 28, 5, INK);
        self.box_at(11, 7, 15, 5, INK);
        self.box_at(11, 8, 14, 2, 0xa8bfca);
        self.box_at(22, 9, 3, 5, 0x869fad);
        for (x, y) in [(3, 4), (17, 12)] {
            self.box_at(x, y, 12, 27 - y, INK);
            self.box_at(x + 1, y + 2, 10, 23 - y, 0x566a79);
            self.box_at(x + 2, y + 2, 3, 23 - y, 0xa8bfca);
            self.box_at(x + 1, y + 4, 10, 5, color);
            self.box_at(x + 2, y + 4, 3, 5, shade(color, 48));
            self.box_at(x + 1, 22, 10, 2, 0xffc35c);
        }
    }

    fn small_building(&mut self, color: u32, building: Building) {
        self.box_at(2, 3, 28, 26, INK);
        self.box_at(5, 6, 22, 20, color);
        self.box_at(9, 6, 14, 20, INK);
        self.symbol(building);
    }

    // Shared blueprint marks on construction sites and at distant zoom.
    fn symbol(&mut self, building: Building) {
        let blue = 0x8edaff;
        match building {
            Building::PowerPlant => self.bolt(),
            Building::Harbor => {
                self.box_at(15, 9, 2, 13, blue);
                self.box_at(11, 12, 10, 2, blue);
                self.stroke([10, 17], [16, 22], blue);
                self.stroke([16, 22], [22, 17], blue);
            }
            Building::LandingZone => {
                self.box_at(10, 9, 12, 3, blue);
                self.box_at(10, 20, 12, 3, blue);
                for i in 0..9 {
                    self.box_at(18 - i, 12 + i, 4, 1, blue);
                }
            }
            Building::Factory => {
                for y in [12, 16, 20] {
                    self.box_at(10, y, 12, 2, blue);
                }
            }
            Building::Base => {
                self.box_at(10, 9, 3, 14, blue);
                self.box_at(19, 9, 3, 14, blue);
                self.box_at(10, 15, 12, 3, blue);
            }
            Building::Mine => self.face([9, 22], [16, 9], [23, 22], 0xffc35c),
            Building::Refinery => {
                self.box_at(10, 9, 5, 14, blue);
                self.box_at(17, 15, 5, 8, blue);
            }
            Building::Tower => {
                self.box_at(10, 20, 12, 3, blue);
                self.box_at(12, 13, 8, 6, blue);
                self.box_at(14, 8, 4, 6, blue);
            }
        }
    }

    fn bar_height(&self, modeled_hull: bool) -> f32 {
        (2.4 * self.scale).clamp(if modeled_hull { 2. } else { 1.5 }, 5.)
    }

    fn bar(&mut self, y: i32, fill: f32, color: u32) {
        self.strip(y, fill, color, None);
    }

    fn chip_width(&self) -> f32 {
        (6. * self.scale).clamp(4., 12.).min(22. * self.scale * 0.4)
    }

    // Keep the swatch in the same place when the health bar appears.
    fn owner_chip(&mut self, tint: u32) {
        let [x, y] = self.at([5, 1]);
        let w = self.chip_width();
        let h = self.bar_height(true);
        self.canvas.rect(x - 1., y - 1., w + 2., h + 2., INK);
        self.canvas.rect(x, y, w, h, tint);
    }

    // Mesh textures and shadows can hide colors painted on the ground.
    // Reserve the left end of the hull strip for a fixed owner swatch,
    // separated from the variable health fill by a dark gutter.
    fn strip(&mut self, y: i32, fill: f32, color: u32, owner: Option<u32>) {
        let [x, y] = self.at([5, y]);
        let w = 22. * self.scale;
        let h = self.bar_height(owner.is_some());
        self.canvas.rect(x - 1., y - 1., w + 2., h + 2., INK);
        let mut start = 0.;
        if let Some(tint) = owner {
            let chip = self.chip_width();
            self.canvas.rect(x, y, chip, h, tint);
            start = chip + self.scale.clamp(1.25, 2.);
        }
        // At low zoom keep even a critically damaged unit's last pip visible.
        if fill > 0. {
            self.canvas
                .rect(x + start, y, ((w - start) * fill).max(1.), h, color);
        }
    }

    fn sale(&mut self, left: u8, modeled: bool) {
        // Five seconds drain from right to left. Keep a final pip until payment.
        let [x, y] = self.at([5, if modeled { 24 } else { 29 }]);
        let w = 22. * self.scale;
        let h = self.bar_height(false);
        self.canvas.rect(x - 1., y - 1., w + 2., h + 2., INK);
        self.canvas.rect(x, y, w, h, 0x643631);
        self.canvas
            .rect(x, y, (w * f32::from(left) / 100.).max(1.), h, SALE);
        if w >= 20. {
            for second in 1..5 {
                self.canvas.rect(x + second as f32 * w / 5., y, 1., h, INK);
            }
        }
    }

    fn shield(&mut self, charge: u16, max: u16, modeled: bool) {
        let [x, top] = self.at([5, 1]);
        let h = self.bar_height(modeled);
        // Leave a one-pixel separator even at minimum zoom. The blue
        // track remains when depleted so an empty shield is recognizable.
        let y = top + h + 1.;
        let w = 22. * self.scale;
        self.canvas.rect(x - 1., y - 1., w + 2., h + 2., INK);
        self.canvas.rect(x, y, w, h, SHIELD_TRACK);
        if charge > 0 {
            let fill = f32::from(charge) / f32::from(max);
            self.canvas.rect(x, y, (w * fill).max(1.), h, SHIELD);
        }
    }
}

pub(super) fn site(
    canvas: &mut Canvas,
    center: [f32; 2],
    size: f32,
    building: Building,
    player: Player,
    progress: f32,
) {
    let mut site = Sprite {
        canvas,
        origin: center.map(|v| v - size / 2.0),
        scale: size / 32.0,
    };
    site.box_at(2, 3, 28, 25, INK);
    site.box_at(3, 2, 26, 3, team(player));
    for x in [3, 24] {
        site.box_at(x, 4, 5, 22, 0x936423);
        for y in [5, 12, 19] {
            site.stroke([x, y + 4], [x + 4, y], 0xffce46);
        }
    }
    site.symbol(building);
    if !site.canvas.no_hud {
        site.bar(28, progress, team(player));
    }
}

#[derive(Clone, Copy, Default, PartialEq, Eq, Debug)]
pub(super) enum HealthBars {
    #[default]
    Context,
    Damaged,
    Owned,
    Hidden,
}

impl HealthBars {
    pub(super) fn label(self) -> &'static str {
        match self {
            Self::Context => "Automatic",
            Self::Damaged => "Also damaged units",
            Self::Owned => "All owned units",
            Self::Hidden => "Off",
        }
    }

    pub(super) fn cycle(&mut self, forward: bool) {
        use HealthBars::*;
        *self = match (*self, forward) {
            (Context, true) | (Owned, false) => Damaged,
            (Damaged, true) | (Hidden, false) => Owned,
            (Owned, true) | (Context, false) => Hidden,
            (Hidden, true) | (Damaged, false) => Context,
        };
    }
}

#[derive(Clone, Copy, Default)]
pub(super) struct UnitStyle {
    pub health_bars: HealthBars,
    pub selected: bool,
    pub hovered: bool,
    pub recently_hit: bool,
    pub modeled: bool,
    pub facing: Option<Facing>,
    // Resolve the owner's fixed network once per displayed board.
    pub grid_power: Option<bool>,
}

fn production_ticks(world: &World, id: moon2510::world::UnitId) -> u16 {
    if world.courier_queued(id) {
        world.courier_terms(id).map_or(0, |(_, ticks)| ticks)
    } else {
        world.vehicle_ticks(id)
    }
}

pub(super) fn unit(
    canvas: &mut Canvas,
    world: &World,
    unit: &Unit,
    viewer: Player,
    (center, size): ([f32; 2], f32),
    style: UnitStyle,
) {
    let UnitStyle {
        selected,
        modeled,
        facing,
        ..
    } = style;
    let origin = center.map(|v| v - size / 2.0);
    let mut icon = Sprite {
        canvas,
        origin,
        scale: size / 32.0,
    };
    // The load is also painted directly on the fallback sprite. Apply
    // the same visibility rules as its bar, even at distant zoom.
    let own = unit.player() == viewer;
    let details = own
        || !(world.fog_enabled()
            || unit.is_outpost() && world.supply_depots().contains(&unit.id()));
    if !modeled {
        let color = unit_color(unit);
        let guns = site_guns(unit);
        match unit.building().filter(|_| size >= 48.) {
            _ if guns > 0 => {
                if size < 16. {
                    icon.small_building(color, Building::Tower);
                } else {
                    icon.tower(color, facing.unwrap_or_default(), guns);
                }
            }
            _ if unit.is_supply_center() => icon.supply_center(color),
            _ if unit.grid_kind() == Some(GridKind::UcsRelay) => icon.relay(color),
            _ if unit.grid_kind() == Some(GridKind::UcsReactor) => icon.generator(color),
            _ if unit.grid_kind().is_some() => icon.power_plant(color),
            _ if unit.lc_kind() == Some(23) => icon.solar_panel(color),
            _ if unit.lc_kind() == Some(4) => icon.battery(color),
            Some(Building::Base) => icon.command_base(color, world.tick()),
            Some(Building::Mine) => icon.headframe(color),
            Some(Building::PowerPlant) => icon.generator(color),
            Some(Building::Refinery) => icon.storage(color),
            Some(Building::Factory) => icon.hangar(color, world, unit, viewer),
            _ => icon.body(unit, size, details && unit.cargo() > 0, facing),
        }
    }
    if icon.canvas.no_hud {
        return;
    }
    if unit.airborne() {
        // Use the same altitude marker on sprites and local 3D meshes.
        let y = 26 - 2 * i32::from(unit.altitude());
        icon.box_at(0, 6, 4, 23, INK);
        icon.box_at(1, y, 2, 28 - y, 0x70deff);
        icon.stroke([1, y], [5, y + 4], 0x70deff);
        // The top four rows stay clear even at full altitude.
        if size >= 16. {
            match unit.flight_phase() {
                Some(FlightPhase::Rising) => icon.face([0, 10], [2, 6], [4, 10], 0xbff7ff),
                Some(FlightPhase::Landing) => icon.face([0, 6], [4, 6], [2, 10], 0xffcd71),
                _ => {}
            }
        }
    } else if unit.is_aircraft() {
        icon.box_at(6, 28, 20, 2, 0xffcd71);
    }
    // Permanent bars are an owner aid. Changing the setting cannot
    // reveal damage on any additional ally or enemy.
    let pinned = own
        && match style.health_bars {
            HealthBars::Owned => true,
            HealthBars::Damaged => {
                unit.hp() < unit.max_hp() || unit.shield().is_some_and(|(charge, max)| charge < max)
            }
            _ => false,
        };
    if style.health_bars != HealthBars::Hidden
        && (pinned || selected || style.hovered || style.recently_hit)
    {
        let hp = f32::from(unit.hp()) / f32::from(unit.max_hp());
        let health = if hp < 0.33 {
            0xff6545
        } else if hp < 0.66 {
            0xffc65b
        } else {
            0x76e9ac
        };
        icon.strip(1, hp, health, modeled.then(|| unit_color(unit)));
        if let Some((charge, max)) = unit.shield() {
            icon.shield(charge, max, modeled);
        }
    } else if modeled {
        icon.owner_chip(unit_color(unit));
    }
    if style.show_ammo(viewer, unit.player(), size) {
        if let Some(belt) = unit.placed_ammo() {
            // Linked guns fire together, so a single bar represents
            // their common volley count. ED heavy flanks are separate.
            let primary = ammo::volleys(belt, unit.placed_ammo_cost().unwrap_or(1));
            icon.magazines(Some(primary), unit.flank_ammo(), false);
        } else {
            icon.magazines(unit.ammo(), unit.anti_air_ammo(), unit.shared_anti_air());
        }
    }
    if crate::terminal::teammate(world, viewer, unit.player()) {
        let offset = size * 0.28;
        ally_mark(
            icon.canvas,
            [center[0] + offset, center[1] - size * 0.13],
            (size * 0.15).clamp(2., 6.),
        );
    }
    // Placed grid and factory power stay private even in clear vision.
    let solar = unit.lc_kind().is_some() && !world.lc();
    if !details
        || !own
            && (solar
                || unit.is_supply_center()
                || unit.grid_kind().is_some()
                || unit.is_factory() && world.placed_factory_demand(unit.id()).is_some())
    {
        return;
    }
    let no_power = unit
        .building()
        .is_some_and(|kind| kind != Building::PowerPlant)
        && (!solar || unit.lc_guns() > 0 || unit.is_supply_center())
        && !style.grid_power.unwrap_or_else(|| world.powered(unit.id()));
    // Clear sight can expose an outage, but only the owner sees the
    // switch setting, including whether a plant was turned off.
    if own && world.can_switch_power(unit.id()) && !world.power_enabled(unit.id()) {
        icon.power_badge(true);
    } else if no_power {
        icon.power_badge(false);
    } else if own
        && unit.electronics_offline()
        && let Some(damage) = unit.electronics()
    {
        icon.electronics_badge(damage, unit.electronics_permanent());
    }
    if own && let Some(left) = unit.sale_ticks() {
        icon.sale(left, modeled);
    } else if unit.cargo() > 0 {
        icon.bar(
            29,
            f32::from(unit.cargo()) / f32::from(world.cargo_capacity()),
            0xffc33d,
        );
    } else if selected && own && unit.travel_progress() > 0 {
        icon.bar(
            29,
            f32::from(unit.travel_progress()) / f32::from(world.diagonal_ticks(unit)),
            TRAVEL,
        );
    } else if let Some((queued, ticks)) = unit.production()
        && queued > 0
        && let total @ 1.. = production_ticks(world, unit.id())
    {
        icon.bar(
            29,
            1.0 - f32::from(ticks) / f32::from(total),
            if ticks == 0 { 0xff7964 } else { 0x8edaff },
        );
    }
    if selected {
        for x in [0, 31] {
            for y in [0, 31] {
                icon.stroke([x, y], [if x == 0 { 6 } else { 25 }, y], 0xf5ffff);
                icon.stroke([x, y], [x, if y == 0 { 6 } else { 25 }], 0xf5ffff);
            }
        }
    }
}

/// One tick of muzzle flash, tracer and impact. Positions come from the
/// shot event so a destroyed unit can still fire its final volley.
pub(super) fn shot(
    canvas: &mut Canvas,
    from: [f32; 2],
    to: [f32; 2],
    size: f32,
    muzzle: Option<[f32; 2]>,
    pulse: Option<(moon2510::world::Beam, u64)>,
) {
    let [dx, dy] = [to[0] - from[0], to[1] - from[1]];
    let len = dx.hypot(dy);
    // A vertical air/ground shot has no horizontal direction. Show an
    // impact at the tile center without inventing a tracer or a muzzle.
    let width = (size * 0.055).clamp(1.4, 4.0);
    let inset = size * 0.24 / len.max(0.001);
    let muzzle = muzzle.unwrap_or([from[0] + dx * inset, from[1] + dy * inset]);
    let hit = [to[0] - dx * inset, to[1] - dy * inset];
    let kinetic = pulse.is_none() && len >= 0.001 && size >= 32.;
    let (rim, core) = if let Some((beam, tick)) = pulse {
        if len >= 0.001 {
            beams::draw(canvas, muzzle, hit, width, beam, tick);
        }
        match beam {
            moon2510::world::Beam::Electric => (0x60ceff, 0xe0ffff),
            moon2510::world::Beam::Thermal => (0xff502b, 0xfff4ab),
        }
    } else {
        if kinetic {
            tracer::draw(canvas, muzzle, hit, width);
        } else if len >= 0.001 {
            canvas.line(muzzle, hit, width * 2.1, 0xef7128);
            canvas.line(muzzle, hit, width, 0xfff9cc);
        }
        (0xffb02e, 0xffffde)
    };
    // Keep the two flashes compact enough for the directional sparks to show.
    let r = if kinetic {
        width * 1.8
    } else {
        (size * 0.27).clamp(3., 18.)
    };
    let flash = (len >= 0.001).then_some((muzzle, r * 0.5));
    for ([x, y], radius) in flash.into_iter().chain([(hit, r)]) {
        for [u, v] in [[1., 0.], [-1., 0.], [0., 1.], [0., -1.]] {
            canvas.tri(
                [x + u * radius, y + v * radius],
                [x + v * radius * 0.4, y - u * radius * 0.4],
                [x - v * radius * 0.4, y + u * radius * 0.4],
                rim,
            );
        }
        let d = radius * 0.36;
        canvas.rect(x - d, y - d, d * 2., d * 2., core);
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use moon2510::world::{Command, Pos, UnitId};
    use std::f32::consts::{FRAC_PI_2, SQRT_2};

    const OWNER: Player = Player(0);
    const MINE: Pos = Pos { x: 9, y: 10 };

    fn buildings(fog: bool) -> crate::Result<(World, UnitId, UnitId)> {
        let game = moon2510::skirmish::builders(3, 12)?.with_teams(&[0, 0, 1])?;
        let mut w = game.world().clone();
        if fog {
            w.enable_fog()?;
        }
        let unit = w.units().find(|u| u.player() == OWNER).unwrap().id();
        let plant = Pos { x: 9, y: 8 };
        let base = Pos { x: 10, y: 9 };
        for (building, at) in [
            (Building::PowerPlant, plant),
            (Building::Base, base),
            (Building::Mine, MINE),
            (Building::Refinery, Pos { x: 8, y: 9 }),
        ] {
            w.issue(OWNER, Command::Construct { unit, at, building })?;
            for _ in 0..w.construction_ticks(building).unwrap() {
                w.step()?;
            }
        }
        let [plant, base] = [plant, base].map(|at| w.unit_at(at).unwrap().id());
        Ok((w, plant, base))
    }

    fn picture(
        w: &World,
        id: UnitId,
        viewer: Player,
        size: f32,
        modeled: bool,
    ) -> Vec<([f32; 2], [f32; 4])> {
        let mut c = Canvas::new(1200, 740);
        unit(
            &mut c,
            w,
            w.unit(id).unwrap(),
            viewer,
            ([120., 120.], size),
            UnitStyle {
                modeled,
                ..UnitStyle::default()
            },
        );
        c.vertices.into_iter().map(|v| (v.pos, v.color)).collect()
    }

    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_supply_center_badges_stay_private_when_power_is_cut() -> crate::Result<()> {
        let game = crate::terminal::placed_solar_fixture()?;
        let world = game.world();
        let mut off = world.clone();
        let mut count = 0;
        for center in world.units().filter(|u| u.is_supply_center()) {
            let unit = center.id();
            let owner = center.player();
            assert!(world.powered(unit));
            off.issue(
                owner,
                Command::Power {
                    unit,
                    enabled: false,
                },
            )?;
            assert!(!off.powered(unit));
            for viewer in world.players() {
                for modeled in [true, false] {
                    let before = picture(world, unit, viewer, 48., modeled);
                    let after = picture(&off, unit, viewer, 48., modeled);
                    assert_eq!(before != after, viewer == owner);
                }
            }
            count += 1;
        }
        assert_eq!(count, 8);
        let solar = Player(2);
        assert_eq!(
            off.spare_power(solar),
            Some(world.spare_power(solar).unwrap() + 100)
        );
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_placed_factory_outages_are_private_even_without_fog() -> crate::Result<()> {
        let game = crate::terminal::placed_solar_fixture()?;
        let world = game.world();
        let mut off = world.clone();
        let solar = Player(2);
        assert!(!world.fog_enabled() && crate::terminal::teammate(world, solar, OWNER));
        let mut count = 0;
        for factory in world.units().filter(|u| u.is_factory()) {
            let owner = factory.player();
            let unit = factory.id();
            assert!(world.powered(unit));
            off.issue(
                owner,
                Command::Power {
                    unit,
                    enabled: false,
                },
            )?;
            assert!(!off.powered(unit));
            assert_eq!(
                off.placed_factory_demand(unit),
                Some(if owner == solar { 100 } else { 50 })
            );
            for viewer in world.players() {
                for modeled in [true, false] {
                    assert_eq!(
                        picture(world, unit, viewer, 48., modeled)
                            != picture(&off, unit, viewer, 48., modeled),
                        viewer == owner
                    );
                }
            }
            count += 1;
        }
        assert_eq!(count, 19);
        assert_eq!(
            off.spare_power(solar),
            Some(world.spare_power(solar).unwrap() + 400)
        );
        Ok(())
    }

    #[test]
    fn factory_opens_for_its_owner_without_disclosing_a_fogged_queue() -> crate::Result<()> {
        let mut w = World::new(moon2510::land::Land::flat(16, 16)?, 12);
        let site = w.spawn_factory(OWNER, Pos { x: 0, y: 0 })?;
        for (x, y) in [(0, 1), (1, 0), (1, 1)] {
            w.spawn(OWNER, Pos { x, y })?;
        }
        w.spawn_factory(Player(1), Pos { x: 5, y: 5 })?;
        w.spawn_factory(Player(2), Pos { x: 7, y: 5 })?;
        let mut w = moon2510::session::Session::new(w, 3)?
            .with_teams(&[0, 0, 1])?
            .with_fog()?
            .world()
            .clone();
        let draw = |w: &World, p| picture(w, site, p, 96., false);
        let signal = |w: &World, p| factory_signal(w, w.unit(site).unwrap(), p);
        let private = |w: &World| {
            [Player(1), Player(2)].map(|p| {
                assert_eq!(signal(w, p), [0.; 4]);
                draw(w, p)
            })
        };
        let check = |w: &World, raised: f32, rgb: [u8; 3]| {
            let [r, g, b] = rgb.map(|v| f32::from(v) / 255.);
            assert_eq!(signal(w, OWNER), [raised, r, g, b]);
            assert!(
                draw(w, OWNER)
                    .iter()
                    .any(|&(_, color)| color == [r, g, b, 1.])
            );
        };
        let green = [0x76, 0xe9, 0xac];
        let closed = private(&w);
        let idle = draw(&w, OWNER);
        assert_eq!(signal(&w, OWNER), [0.; 4]);
        w.issue(OWNER, Command::Produce { unit: site })?;
        check(&w, 0., green);
        let building = draw(&w, OWNER);
        assert_ne!(idle, building);
        let time = w.vehicle_ticks(site);
        for _ in 0..time - 1 {
            w.step()?;
            assert_eq!(private(&w), closed);
        }
        let opening = draw(&w, OWNER);
        check(&w, 7. / 8., green);
        assert_ne!(building, opening);
        w.issue(OWNER, Command::PauseProduction { paused: true })?;
        let paused = draw(&w, OWNER);
        check(&w, 7. / 8., [0xff, 0xc3, 0x5c]);
        assert_ne!(paused, opening);
        w.step()?;
        assert_eq!(paused, draw(&w, OWNER));
        assert_eq!(private(&w), closed);
        w.issue(OWNER, Command::PauseProduction { paused: false })?;
        check(&w, 7. / 8., green);
        w.step()?;
        assert_eq!(w.unit(site).unwrap().production(), Some((1, 0)));
        assert_eq!(private(&w), closed);
        let blocked = draw(&w, OWNER);
        check(&w, 1., [0xff, 0x65, 0x45]);
        assert_ne!(blocked, opening);
        assert!(blocked.len() < 650);
        let mut resumed = World::restore(w.land().clone(), &w.snapshot())?;
        assert_eq!(blocked, draw(&resumed, OWNER));
        assert_eq!(signal(&w, OWNER), signal(&resumed, OWNER));
        // Clear an exit with a second paid vehicle in the queue. The
        // shutter must reset on the exact tick the first vehicle launches.
        let blocker = resumed.unit_at(Pos { x: 1, y: 1 }).unwrap().id();
        resumed.issue(OWNER, Command::Produce { unit: site })?;
        resumed.issue(
            OWNER,
            Command::Move {
                unit: blocker,
                to: Pos { x: 2, y: 1 },
            },
        )?;
        resumed.step()?;
        assert_eq!(resumed.unit(site).unwrap().production(), Some((1, time)));
        check(&resumed, 0., green);
        assert_eq!(private(&resumed), closed);
        resumed.issue(OWNER, Command::CancelProduction { unit: site })?;
        assert_eq!(signal(&resumed, OWNER), [0.; 4]);
        Ok(())
    }

    #[test]
    fn triple_and_quad_guns_have_distinct_sockets_inside_the_footing() {
        for guns in [3, 4] {
            for turn in 0..4 {
                let hull = turn as f32 * FRAC_PI_2;
                let socket = |i| tower_socket([0.; 2], 32., hull, guns, i);
                let n = usize::from(guns);
                for i in 0..n {
                    let (at, size) = socket(i);
                    assert_eq!(socket(i + n), (at, size));
                    for j in 0..i {
                        assert_ne!(socket(j).0, at);
                    }
                    for step in 0..8 {
                        let turret = step as f32 * FRAC_PI_2 / 2.;
                        let tip = vehicle_muzzle(at, size, Facing { hull, turret });
                        assert!(tip.iter().all(|v| v.abs() < 16.));
                    }
                }
            }
        }
    }

    #[test]
    fn tower_keeps_its_square_footing_as_the_gun_turns() {
        for size in [16., 32., 64.] {
            let draw = |bearing| {
                let mut c = Canvas::new(1200, 740);
                Sprite {
                    canvas: &mut c,
                    origin: [600. - size / 2., 370. - size / 2.],
                    scale: size / 32.,
                }
                .tower(
                    team(OWNER),
                    Facing {
                        hull: 0.,
                        turret: bearing,
                    },
                    1,
                );
                c.vertices
                    .into_iter()
                    .map(|v| [v.pos[0] * 600. * 32. / size, -v.pos[1] * 370. * 32. / size])
                    .collect::<Vec<_>>()
            };
            for (bearing, tip) in [(0., [2., -15.]), (FRAC_PI_2, [15., 2.])] {
                let points = draw(bearing);
                for [x, y] in [[-12., -12.], [12., 13.], tip] {
                    assert!(
                        points
                            .iter()
                            .any(|p| { (p[0] - x).abs() < 0.001 && (p[1] - y).abs() < 0.001 })
                    );
                }
            }
        }
    }

    #[test]
    fn tracked_hull_bearing_and_weapon_silhouettes_survive_zoom() {
        let center = [600., 370.];
        for size in [9., 16., 22., 32., 64.] {
            let render = |armament, facing| {
                let mut c = Canvas::new(1200, 740);
                Sprite {
                    canvas: &mut c,
                    origin: center.map(|x| x - size / 2.),
                    scale: size / 32.,
                }
                .vehicle(team(OWNER), armament, facing, false);
                c.vertices
                    .into_iter()
                    .map(|v| [v.pos[0] * 600. * 32. / size, -v.pos[1] * 370. * 32. / size])
                    .collect::<Vec<_>>()
            };
            let facing = Facing {
                hull: 0.,
                turret: FRAC_PI_2,
            };
            let near = |points: &[[f32; 2]], x: f32, y: f32| {
                points
                    .iter()
                    .any(|p| (p[0] - x).abs() < 0.001 && (p[1] - y).abs() < 0.001)
            };
            for armament in [
                VehicleArmament::Gun,
                VehicleArmament::AntiAir,
                VehicleArmament::Unarmed,
            ] {
                let points = render(armament, facing);
                assert!(points.iter().all(|p| p[0].hypot(p[1]) < 16.));
                assert!(near(&points, 0., -12.)); // hull faces north
                for sign in [-1., 1.] {
                    assert_eq!(
                        near(&points, 10., sign * 7.),
                        armament == VehicleArmament::AntiAir
                    );
                    assert_eq!(
                        near(&points, 15., sign * 2.),
                        armament == VehicleArmament::Gun
                    );
                }
                let diagonal = Facing {
                    turret: SIN.atan2(-1.),
                    ..facing
                };
                let turned = render(armament, diagonal);
                assert_eq!(points == turned, armament == VehicleArmament::Unarmed);
                if armament == VehicleArmament::Gun {
                    let [x, y] = vehicle_muzzle(center, size, diagonal);
                    let x = (x - center[0]) * 32. / size;
                    let y = (y - center[1]) * 32. / size;
                    assert!((x - 15. / SQRT_2).abs() < 0.001 && (y - x).abs() < 0.001);
                    for side in [-SQRT_2, SQRT_2] {
                        assert!(near(&turned, x + side, y - side));
                    }
                }
            }
        }
    }

    #[test]
    fn arena_hull_has_a_gun_and_keeps_cargo_private_under_fog() -> crate::Result<()> {
        let mut w = World::new(moon2510::land::Land::arena(), 3);
        w.spawn_factory(OWNER, Pos { x: 0, y: 5 })?;
        let unit = w.spawn(OWNER, Pos { x: 1, y: 5 })?;
        let viewer = Player(1);
        w.spawn(viewer, Pos { x: 5, y: 5 })?;
        w.enable_fog()?;
        let empty = w.clone();
        assert_eq!(
            VehicleArmament::of(w.unit(unit).unwrap()),
            VehicleArmament::Gun
        );
        w.issue(
            OWNER,
            Command::Harvest {
                unit,
                at: Pos { x: 4, y: 5 },
            },
        )?;
        for _ in 0..5 {
            w.step()?;
        }
        let tank = w.unit(unit).unwrap();
        assert!(tank.cargo() > 0 && w.visible_unit(viewer, tank));
        let mut models = crate::display::models::Models::default();
        models.add_skirmish_models(&w);
        for player in [OWNER, viewer] {
            let index = |world: &World| {
                models
                    .visible_index(world.unit(unit).unwrap(), world, player)
                    .unwrap()
            };
            assert_eq!(index(&empty) != index(&w), player == OWNER);
        }
        for size in [9., 16., 32., 64.] {
            for player in [OWNER, viewer] {
                let draw = |world| picture(world, unit, player, size, false);
                assert_eq!(draw(&empty) != draw(&w), player == OWNER);
            }
        }
        Ok(())
    }

    fn aircraft_picture(size: f32, bearing: f32) -> Canvas {
        let mut canvas = Canvas::new(1200, 740);
        Sprite {
            canvas: &mut canvas,
            origin: [600. - size / 2., 370. - size / 2.],
            scale: size / 32.,
        }
        .aircraft(team(OWNER), bearing);
        canvas
    }

    #[test]
    fn aircraft_nose_and_wing_tips_follow_the_map_at_every_zoom() {
        let [paint, canopy, exhaust] = [team(OWNER), 0xb9eaff, 0xffae56].map(|rgb| {
            let mut swatch = Canvas::new(1200, 740);
            swatch.rect(0., 0., 1., 1., rgb);
            swatch.vertices[0].color
        });
        let diagonal = 1. / SQRT_2;
        for (bearing, [dx, dy]) in [
            (0., [0., -1.]),
            (-FRAC_PI_2, [-1., 0.]),
            (FRAC_PI_2, [1., 0.]),
            (SIN.atan2(-1.), [diagonal, diagonal]),
        ] {
            for size in [8., 16., 20., 32., 64.] {
                let vertices = aircraft_picture(size, bearing).vertices;
                let mut tips = [false; 3];
                for v in &vertices {
                    let x = v.pos[0] * 600. * 32. / size;
                    let y = -v.pos[1] * 370. * 32. / size;
                    assert!(x.hypot(y) < 12.001);
                    let along = x * dx + y * dy;
                    let across = y * dx - x * dy;
                    for (tip, (a, b)) in tips.iter_mut().zip([(12., 0.), (-6., -10.), (-6., 10.)]) {
                        *tip |= (along - a).abs() < 0.001 && (across - b).abs() < 0.001;
                    }
                }
                assert_eq!(tips, [true; 3]);
                assert!(vertices.iter().any(|v| v.color == paint));
                assert_eq!(vertices.iter().any(|v| v.color == canopy), size >= 20.);
                assert_eq!(
                    vertices.iter().filter(|v| v.color == exhaust).count(),
                    if size >= 20. { 12 } else { 0 }
                );
            }
        }
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_aircraft_turns_leave_health_and_altitude_upright() -> crate::Result<()> {
        let path = std::path::PathBuf::from(std::env::var_os("MOON_WD").unwrap());
        let data = crate::Archive::open(&path)?;
        let (game, id, _) = crate::terminal::aircraft_stack(&data, false)?;
        let w = game.world();
        let aircraft = w.unit(id).unwrap();
        let render = |hull| {
            let mut c = Canvas::new(1200, 740);
            unit(
                &mut c,
                w,
                aircraft,
                aircraft.player(),
                ([600., 370.], 32.),
                UnitStyle {
                    hovered: true,
                    facing: Some(Facing { hull, turret: 0. }),
                    ..UnitStyle::default()
                },
            );
            c.vertices
                .into_iter()
                .map(|v| (v.pos, v.color))
                .collect::<Vec<_>>()
        };
        let north = render(0.);
        let east = render(FRAC_PI_2);
        let body = aircraft_picture(32., 0.).vertices.len();
        assert_ne!(north[..body], east[..body]);
        assert!(!north[body..].is_empty());
        assert_eq!(north[body..], east[body..]);
        Ok(())
    }

    #[test]
    fn ship_wake_stays_at_the_stern_at_every_zoom() {
        let mut swatch = Canvas::new(1200, 740);
        swatch.rect(0., 0., 1., 1., FOAM);
        let foam = swatch.vertices[0].color;
        for size in [9., 16., 22., 32., 64.] {
            for heading in [-FRAC_PI_2, FRAC_PI_2] {
                let sprite = |armed| {
                    let mut canvas = Canvas::new(1200, 740);
                    Sprite {
                        canvas: &mut canvas,
                        origin: [600., 370.],
                        scale: size / 32.,
                    }
                    .ship(
                        team(OWNER),
                        armed,
                        Facing {
                            hull: heading,
                            turret: heading,
                        },
                    );
                    canvas.vertices
                };
                let hull = sprite(false);
                let armed = sprite(true);
                assert_eq!(armed.len() > hull.len(), size >= 16.);
                let mut bow = 0;
                let mut spray = [false; 2];
                for v in &armed {
                    let x = v.pos[0] * 600. / size;
                    let from_stern = if heading < 0. { 1. - x } else { x };
                    let y = -v.pos[1] * 370. / size;
                    assert!((-0.001..=1.001).contains(&x));
                    assert!((0.14..0.86).contains(&y));
                    if from_stern >= 0.999 {
                        assert!((y - 0.5).abs() < 0.001);
                        bow += 1;
                    }
                    if v.color == foam && from_stern < 0.1 {
                        spray[usize::from(y > 0.5)] = true;
                    }
                }
                assert_eq!(bow, 1);
                assert_eq!(spray, [true; 2]);
            }
        }
    }

    #[test]
    fn ship_uses_projected_hull_and_independent_gun_bearings() -> crate::Result<()> {
        let game = crate::terminal::ship_fixture()?;
        let w = game.world();
        let mut marks = Canvas::new(1200, 740);
        marks.rect(0., 0., 1., 1., 0x76e9ac);
        marks.rect(0., 0., 1., 1., 0xf5ffff);
        for ship in w.units() {
            let render = |hull, turret| {
                let mut c = Canvas::new(1200, 740);
                unit(
                    &mut c,
                    w,
                    ship,
                    ship.player(),
                    ([600., 370.], 32.),
                    UnitStyle {
                        selected: true,
                        facing: Some(Facing { hull, turret }),
                        ..UnitStyle::default()
                    },
                );
                c
            };
            let contains = |c: &Canvas, x: f32, y: f32| {
                c.vertices.iter().any(|v| {
                    (v.pos[0] * 600. - x).abs() < 0.001 && (v.pos[1] * 370. + y).abs() < 0.001
                })
            };
            let overlay = |c: &Canvas| {
                c.vertices
                    .iter()
                    .filter(|v| marks.vertices.iter().any(|m| m.color == v.color))
                    .map(|v| v.pos)
                    .collect::<Vec<_>>()
            };
            // Northbound with the gun pointed due east from the forward deck.
            let north = render(0., FRAC_PI_2);
            assert!(contains(&north, 0., -16.));
            assert_eq!(
                contains(&north, 7., -5.) && contains(&north, 7., -3.),
                !crate::terminal::unarmed(ship)
            );
            // A one-tile southeast step has equal screen offsets.
            let diagonal = render(SIN.atan2(-1.), 0.);
            assert!(contains(&diagonal, 16. / SQRT_2, 16. / SQRT_2));
            assert!(!overlay(&north).is_empty());
            assert_eq!(overlay(&north), overlay(&diagonal));
        }
        Ok(())
    }

    #[test]
    fn deployed_ships_use_the_wake_only_for_fallback_art() -> crate::Result<()> {
        let game = crate::terminal::ship_fixture()?;
        let w = game.world();
        let mut swatch = Canvas::new(1200, 740);
        swatch.rect(0., 0., 1., 1., FOAM);
        for ship in w.units() {
            let wake = |size, modeled| {
                picture(w, ship.id(), OWNER, size, modeled)
                    .iter()
                    .any(|v| v.1 == swatch.vertices[0].color)
            };
            assert!(wake(12., false) && wake(32., false));
            assert!(!wake(32., true));
        }
        Ok(())
    }

    fn load_carrier(w: &mut World, base: UnitId) -> crate::Result<(UnitId, World)> {
        w.issue(OWNER, Command::Produce { unit: base })?;
        for _ in 0..w.vehicle_ticks(base) {
            w.step()?;
        }
        let unit = w.units().find(|u| u.is_carrier()).unwrap().id();
        let empty = w.clone();
        w.issue(OWNER, Command::Harvest { unit, at: MINE })?;
        for _ in 0..20 {
            w.step()?;
            if w.unit(unit).unwrap().cargo() > 0 {
                break;
            }
        }
        assert!(w.unit(unit).unwrap().cargo() > 0);
        Ok((unit, empty))
    }

    #[test]
    fn hidden_hud_preserves_the_painted_sprite_and_leaves_meshes_unmarked() -> crate::Result<()> {
        let (mut w, _, base) = buildings(false)?;
        let (carrier, _) = load_carrier(&mut w, base)?;
        w.issue(OWNER, Command::Produce { unit: base })?;
        w.issue(
            OWNER,
            Command::Power {
                unit: base,
                enabled: false,
            },
        )?;
        let facing = Some(Facing {
            hull: FRAC_PI_2,
            turret: 0.,
        });
        let vertices = |c: Canvas| {
            c.vertices
                .into_iter()
                .map(|v| (v.pos, v.color))
                .collect::<Vec<_>>()
        };
        for id in [carrier, base] {
            let u = w.unit(id).unwrap();
            let mut raw = Canvas::new(1200, 740);
            Sprite {
                canvas: &mut raw,
                origin: [104., 104.],
                scale: 1.,
            }
            .body(u, 32., id == carrier, facing);
            let paint = vertices(raw);
            assert!(!paint.is_empty());
            for viewer in [OWNER, Player(1)] {
                for modeled in [false, true] {
                    let mut c = Canvas::new(1200, 740);
                    c.no_hud = true;
                    unit(
                        &mut c,
                        &w,
                        u,
                        viewer,
                        ([120., 120.], 32.),
                        UnitStyle {
                            selected: viewer == OWNER,
                            hovered: true,
                            modeled,
                            facing,
                            ..UnitStyle::default()
                        },
                    );
                    if modeled {
                        assert!(c.vertices.is_empty());
                    } else {
                        assert_eq!(vertices(c), paint);
                    }
                }
            }
        }
        Ok(())
    }

    #[test]
    fn hidden_hud_keeps_scaffolding_without_the_progress_bar() {
        let draw = |progress| {
            let mut c = Canvas::new(1200, 740);
            c.no_hud = true;
            site(&mut c, [120., 120.], 32., Building::Mine, OWNER, progress);
            c.vertices
                .into_iter()
                .map(|v| (v.pos, v.color))
                .collect::<Vec<_>>()
        };
        let scaffold = draw(0.);
        assert!(!scaffold.is_empty());
        assert_eq!(scaffold, draw(1.));
    }

    #[test]
    fn pinned_health_respects_ownership_damage_and_clean_frames() -> crate::Result<()> {
        let mut w = World::new(moon2510::land::Land::flat(16, 16)?, 12);
        let id = w.spawn(OWNER, Pos { x: 3, y: 3 })?;
        let gun = w.spawn(Player(1), Pos { x: 4, y: 3 })?;
        let intact = w.clone();
        w.issue(
            Player(1),
            Command::Attack {
                unit: gun,
                target: id,
            },
        )?;
        w.step()?;
        for (modeled, size) in [(false, 12.), (false, 48.), (true, 96.)] {
            let draw = |world: &World, viewer, health_bars, hovered, clean| {
                let mut c = Canvas::new(1200, 740);
                c.no_hud = clean;
                unit(
                    &mut c,
                    world,
                    world.unit(id).unwrap(),
                    viewer,
                    ([120., 120.], size),
                    UnitStyle {
                        health_bars,
                        modeled,
                        hovered,
                        ..Default::default()
                    },
                );
                c.vertices
                    .into_iter()
                    .map(|v| (v.pos, v.color))
                    .collect::<Vec<_>>()
            };
            use HealthBars::*;
            let idle = draw(&intact, OWNER, Context, false, false);
            assert_eq!(idle, draw(&intact, OWNER, Damaged, false, false));
            assert_ne!(idle, draw(&intact, OWNER, Owned, false, false));
            assert_ne!(idle, draw(&w, OWNER, Damaged, false, false));
            assert_eq!(
                draw(&w, OWNER, Owned, false, false),
                draw(&w, OWNER, Damaged, false, false)
            );
            assert_eq!(
                draw(&w, Player(1), Owned, false, false),
                draw(&w, Player(1), Context, false, false)
            );
            assert_eq!(
                draw(&w, Player(1), Hidden, true, false),
                draw(&w, Player(1), Context, false, false)
            );
            assert_eq!(
                draw(&w, OWNER, Owned, true, true),
                draw(&w, OWNER, Context, false, true)
            );
        }
        Ok(())
    }

    #[test]
    fn idle_units_keep_their_team_color_without_permanent_health_bars() -> crate::Result<()> {
        let mut w = World::new(moon2510::land::Land::flat(16, 16)?, 12);
        let target = w.spawn(OWNER, Pos { x: 3, y: 3 })?;
        w.spawn(Player(1), Pos { x: 3, y: 4 })?;
        let gun = w.spawn(Player(2), Pos { x: 4, y: 3 })?;
        let mut w = crate::Session::new(w, 3)?
            .with_teams(&[0, 0, 1])?
            .world()
            .clone();
        let undamaged = w.clone();
        w.issue(Player(2), Command::Attack { unit: gun, target })?;
        w.step()?;
        let tank = w.unit(target).unwrap();
        assert!(tank.hp() < tank.max_hp());
        let [ink, paint, health, ally] = [INK, team(OWNER), 0x76e9ac, ALLY].map(|rgb| {
            let mut c = Canvas::new(1200, 740);
            c.rect(0., 0., 1., 1., rgb);
            c.vertices[0].color
        });
        for (size, modeled) in [(9., false), (32., false), (16., true), (96., true)] {
            let idle = picture(&w, target, OWNER, size, modeled);
            assert_eq!(idle, picture(&undamaged, target, OWNER, size, modeled));
            assert!(idle.iter().any(|v| v.1 == paint));
            assert!(!idle.iter().any(|v| v.1 == health));
            let friendly = picture(&w, target, Player(1), size, modeled);
            assert!(friendly.iter().any(|v| v.1 == ally));
            if modeled {
                // The backing wraps just the chip, not an empty hull bar.
                assert_eq!(idle.len(), 12);
                assert!(idle[..6].iter().all(|v| v.1 == ink));
                assert!(idle[6..].iter().all(|v| v.1 == paint));
                let gutter = (idle[1].0[0] - idle[7].0[0]) * 600.;
                assert!((gutter - 1.).abs() < 0.001);
            }
            for (selected, hovered, recently_hit) in [
                (false, true, false),
                (true, false, false),
                (false, false, true),
            ] {
                let mut c = Canvas::new(1200, 740);
                unit(
                    &mut c,
                    &w,
                    tank,
                    OWNER,
                    ([120., 120.], size),
                    UnitStyle {
                        selected,
                        hovered,
                        recently_hit,
                        modeled,
                        facing: None,
                        grid_power: None,
                        health_bars: HealthBars::Context,
                    },
                );
                assert!(c.vertices.iter().any(|v| v.color == health));
                if modeled {
                    for (before, after) in idle[6..].iter().zip(&c.vertices[6..12]) {
                        assert_eq!(*before, (after.pos, after.color));
                    }
                }
            }
        }
        Ok(())
    }

    #[test]
    fn modeled_owner_mark_stays_clear_of_badges_selection_and_production() -> crate::Result<()> {
        let (mut w, _, base) = buildings(false)?;
        w.issue(OWNER, Command::Produce { unit: base })?;
        w.step()?;
        w.issue(
            OWNER,
            Command::Power {
                unit: base,
                enabled: false,
            },
        )?;
        let mut colors = Canvas::new(1200, 740);
        colors.rect(0., 0., 1., 1., INK);
        colors.rect(0., 0., 1., 1., team(OWNER));
        for size in [16., 22., 32., 64.] {
            for viewer in [OWNER, Player(1), Player(2)] {
                let mut c = Canvas::new(1200, 740);
                unit(
                    &mut c,
                    &w,
                    w.unit(base).unwrap(),
                    viewer,
                    ([120., 120.], size),
                    UnitStyle {
                        selected: viewer == OWNER,
                        hovered: true,
                        modeled: true,
                        ..UnitStyle::default()
                    },
                );
                let v = &c.vertices;
                assert!(v[..6].iter().all(|p| p.color == colors.vertices[0].color));
                assert!(v[6..12].iter().all(|p| p.color == colors.vertices[6].color));
                let [left, top] = v[6].pos;
                let [right, bottom] = v[8].pos;
                assert!((right - left) * c.w * 0.5 >= 3.99);
                assert!((top - bottom) * c.h * 0.5 >= 1.99);
                assert!((v[12].pos[0] - right) * c.w * 0.5 >= 1.);
                for tri in v[12..].as_chunks::<3>().0 {
                    assert!(
                        tri.iter().all(|p| p.pos[0] >= right)
                            || tri.iter().all(|p| p.pos[0] <= left)
                            || tri.iter().all(|p| p.pos[1] >= top)
                            || tri.iter().all(|p| p.pos[1] <= bottom),
                        "covered owner mark at {size}px for {viewer:?}"
                    );
                }
            }
        }
        Ok(())
    }

    #[test]
    fn low_health_and_shields_leave_the_mesh_owner_visible() {
        for size in [8., 16., 22., 32.] {
            let mut c = Canvas::new(1200, 740);
            let mut sprite = Sprite {
                canvas: &mut c,
                origin: [120., 120.],
                scale: size / 32.,
            };
            sprite.strip(1, 0.001, 0xff6545, Some(team(Player(1))));
            sprite.shield(50, 100, true);
            sprite.bar(29, 1., TRAVEL);
            let v = &c.vertices;
            assert!(v[12].pos[0] > v[8].pos[0]);
            assert!((v[13].pos[0] - v[12].pos[0]) * c.w * 0.5 >= 0.99);
            assert!(v[18..].iter().all(|p| p.pos[1] <= v[8].pos[1]));
        }
    }

    #[test]
    fn only_owner_sees_switches_and_sales_even_with_clear_vision() -> crate::Result<()> {
        let (online, plant, base) = buildings(false)?;
        let mut producing = online.clone();
        producing.issue(OWNER, Command::Produce { unit: base })?;
        producing.step()?;
        assert_eq!(
            factory_signal(&producing, producing.unit(base).unwrap(), OWNER),
            [0.; 4]
        );
        let mut outage = online.clone();
        outage.issue(
            OWNER,
            Command::Power {
                unit: plant,
                enabled: false,
            },
        )?;
        let mut disabled = outage.clone();
        disabled.issue(
            OWNER,
            Command::Power {
                unit: base,
                enabled: false,
            },
        )?;
        let mut selling = disabled.clone();
        selling.issue(
            OWNER,
            Command::Sell {
                unit: base,
                enabled: true,
            },
        )?;
        for viewer in [OWNER, Player(1), Player(2)] {
            for modeled in [false, true] {
                let view = |w: &World, id| picture(w, id, viewer, 64., modeled);
                assert_ne!(view(&online, base), view(&producing, base));
                assert_ne!(view(&online, base), view(&outage, base));
                assert_eq!(
                    view(&online, plant) != view(&outage, plant),
                    viewer == OWNER
                );
                assert_eq!(
                    view(&outage, base) != view(&disabled, base),
                    viewer == OWNER
                );
                assert_eq!(
                    view(&disabled, base) != view(&selling, base),
                    viewer == OWNER
                );
            }
        }
        Ok(())
    }

    #[test]
    fn sale_bar_drains_until_the_payment_tick() -> crate::Result<()> {
        let (mut w, _, base) = buildings(false)?;
        w.issue(
            OWNER,
            Command::Sell {
                unit: base,
                enabled: true,
            },
        )?;
        let mut swatch = Canvas::new(1200, 740);
        swatch.rect(0., 0., 1., 1., SALE);
        for left in (1..=100u8).rev() {
            if matches!(left, 100 | 50 | 1) {
                for (size, modeled) in [(12., false), (64., true)] {
                    let image = picture(&w, base, OWNER, size, modeled);
                    let mut fill = image.iter().filter(|v| v.1 == swatch.vertices[0].color);
                    let x = fill.next().unwrap().0[0];
                    let width = (fill.next().unwrap().0[0] - x) * swatch.w * 0.5;
                    let expected = (size * 22. / 32. * f32::from(left) / 100.).max(1.);
                    assert!((width - expected).abs() < 0.001);
                }
            }
            w.step()?;
        }
        assert!(w.unit(base).is_none());
        Ok(())
    }

    #[test]
    fn builder_bucket_and_carrier_bed_turn_but_selection_stays_upright() -> crate::Result<()> {
        let (mut w, _, base) = buildings(false)?;
        w.issue(OWNER, Command::Produce { unit: base })?;
        for _ in 0..w.vehicle_ticks(base) {
            w.step()?;
        }
        let builder = w
            .units()
            .find(|u| u.player() == OWNER && u.is_builder())
            .unwrap();
        let carrier = w.units().find(|u| u.is_carrier()).unwrap();
        let [paint, bucket, bed, selection, health] =
            [team(OWNER), 0xffce46, INK, 0xf5ffff, 0x76e9ac].map(|rgb| {
                let mut c = Canvas::new(1200, 740);
                c.rect(0., 0., 1., 1., rgb);
                c.vertices[0].color
            });
        for (u, color, x, y) in [(builder, bucket, 11., -2.), (carrier, bed, -9., -4.)] {
            for size in [9., 16., 22., 32., 64.] {
                let render = |hull, [dx, dy]: [f32; 2]| {
                    let mut c = Canvas::new(1200, 740);
                    unit(
                        &mut c,
                        &w,
                        u,
                        OWNER,
                        ([600., 370.], size),
                        UnitStyle {
                            selected: true,
                            facing: Some(Facing { hull, turret: 0. }),
                            ..UnitStyle::default()
                        },
                    );
                    assert!(c.vertices.iter().any(|v| v.color == paint));
                    assert!(c.vertices.iter().any(|v| {
                        v.color == color
                            && (v.pos[0] * 600. * 32. / size - (x * dx - y * dy)).abs() < 0.001
                            && (-v.pos[1] * 370. * 32. / size - (x * dy + y * dx)).abs() < 0.001
                    }));
                    c.vertices
                        .into_iter()
                        .filter(|v| v.color == selection || v.color == health)
                        .map(|v| v.pos)
                        .collect::<Vec<_>>()
                };
                let east = render(FRAC_PI_2, [1., 0.]);
                assert!(!east.is_empty());
                assert_eq!(east, render(-FRAC_PI_2, [-1., 0.]));
                assert_eq!(east, render(SIN.atan2(-1.), [1. / SQRT_2; 2]));
            }
        }
        Ok(())
    }

    #[test]
    fn cargo_in_sprites_and_bars_has_the_same_fog_privacy() -> crate::Result<()> {
        let mut ore = Canvas::new(1200, 740);
        ore.rect(0., 0., 1., 1., 0xffdc66);
        for fog in [false, true] {
            let (mut w, _, base) = buildings(fog)?;
            let (unit, empty) = load_carrier(&mut w, base)?;
            let mut models = crate::display::models::Models::default();
            models.add_skirmish_models(&w);
            for viewer in [OWNER, Player(1), Player(2)] {
                let index = |world: &World| {
                    models
                        .visible_index(world.unit(unit).unwrap(), world, viewer)
                        .unwrap()
                };
                assert_eq!(index(&w) != index(&empty), !fog || viewer == OWNER);
                for (size, modeled) in [(9., false), (16., false), (32., false), (64., true)] {
                    let view = |w: &World| picture(w, unit, viewer, size, modeled);
                    let loaded = view(&w);
                    let can_see = !fog || viewer == OWNER;
                    assert_eq!(view(&empty) != loaded, can_see);
                    assert_eq!(
                        loaded.iter().any(|v| v.1 == ore.vertices[0].color),
                        can_see && !modeled
                    );
                }
            }
        }
        Ok(())
    }

    #[test]
    fn shield_strip_scales_with_charge_and_stays_below_the_hull() {
        for scale in [0.275, 1., 2.] {
            for charge in [0, 50, 100] {
                let mut canvas = Canvas::new(1200, 740);
                let mut sprite = Sprite {
                    canvas: &mut canvas,
                    origin: [120., 120.],
                    scale,
                };
                sprite.bar(1, 1., 0x76e9ac);
                sprite.shield(charge, 100, false);
                // Each rectangle is six vertices, starting with the
                // hull backing and fill, then shield backing and track.
                let v = &canvas.vertices;
                assert!(v[8].pos[1] > v[18].pos[1]);
                if charge == 0 {
                    assert_eq!(v.len(), 24);
                } else {
                    assert_eq!(v.len(), 30);
                    assert_eq!(v[24].color, [85. / 255., 187. / 255., 1., 1.]);
                    let width = (v[25].pos[0] - v[24].pos[0]) * canvas.w * 0.5;
                    assert!((width - 22. * scale * f32::from(charge) / 100.).abs() < 0.001);
                }
            }
        }
    }
}
