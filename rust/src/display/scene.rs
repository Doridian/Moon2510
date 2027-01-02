//! Pixel-space geometry, converted to clip space only at the draw boundary.
mod actor_hit;
#[cfg(test)]
mod advance_test;
mod air_shadow;
#[cfg(test)]
mod air_test;
mod air_wash;
#[cfg(test)]
mod blind_test;
pub(super) mod bookmarks;
mod bridge;
mod builders;
mod commands;
mod conquest;
mod contact;
mod damage;
mod defense;
mod delivery;
pub(super) use delivery::resupply_help;
mod ed1;
mod ed2;
mod ed3;
mod ed4;
mod ed5;
mod ed6;
mod ed7;
mod fire;
mod flash;
mod fog;
mod foliage;
mod foundations;
pub(super) mod gifts;
mod grid;
mod ground;
mod ground_shadow;
mod heightfield;
pub(super) mod help;
mod hover;
mod lc;
mod map_orders;
pub(super) mod minimap;
mod navigation;
pub(super) mod orbit;
mod order_display;
pub(super) use order_display::OrderDisplay;
mod ore;
mod projection;
mod reach;
mod relief;
pub(super) mod results;
mod route_preview;
mod salvo;
mod shield;
mod sites;
#[cfg(test)]
mod tower_test;
mod treads;
mod tunnels;
mod turn_bar;
mod ucs10;
mod ucs5;
mod ucs6;
mod ucs7;
mod ucs8;
mod ucs9;
mod volley;
mod wake;
mod watch;
mod water;
mod waypoint;

use super::{Advance, Canvas, KeyCode, Speed, Vertex, art, terrain};
pub(super) use crate::terminal::structure_visible;
use font8x8::{BASIC_FONTS, UnicodeFonts};
use minimap::Minimap;
use moon2510::mesh::Footprint;
use moon2510::mission::Layer;
use moon2510::objective::Objective;
use moon2510::world::{
    Building, Command, GridKind, MAX_WAYPOINTS, Player, Pos, ProjectileKind, ProjectilePoint,
    ProjectileSegment, Unit, UnitId, World,
};
use std::collections::{BTreeMap, BTreeSet};

pub(super) const INK: u32 = 0x0a111b;
pub(super) const PAPER: u32 = 0xe0efed;
pub(super) const MUTED: u32 = 0x93aebd;
pub(super) const GOLD: u32 = 0xffcc59;
const ORE_IN_RANGE: u32 = 0x76e9ac;
const MOVE: u32 = 0x75efff;
const BLOCKED_ORDER: u32 = 0xff7964;
const ATTACK_MOVE: u32 = 0xff985e;
const PATROL: u32 = 0xceacff;
const TOP: f32 = 64.;
const BOTTOM: f32 = 90.;
const UNSEEN: u32 = 0x0f1b27;

// Keyboard input, pointer hit tests and drawing share the same slots.
type BuildButton = (KeyCode, &'static str, Building);
const PAD: BuildButton = (KeyCode::KeyZ, "Z", Building::LandingZone);
const BUILD_MENU: [BuildButton; 6] = [
    (KeyCode::KeyP, "P", Building::PowerPlant),
    (KeyCode::KeyF, "F", Building::Factory),
    (KeyCode::KeyH, "H", Building::Base),
    (KeyCode::KeyM, "M", Building::Mine),
    (KeyCode::KeyR, "R", Building::Refinery),
    PAD,
];

const UCS_PAD_MENU: [BuildButton; 3] = [BUILD_MENU[0], BUILD_MENU[1], PAD];

const TOWER_MENU: [BuildButton; 6] = [
    BUILD_MENU[0],
    BUILD_MENU[1],
    BUILD_MENU[2],
    BUILD_MENU[3],
    BUILD_MENU[4],
    (KeyCode::KeyK, "K", Building::Tower),
];

const UCS7_MENU: [BuildButton; 3] = [
    BUILD_MENU[0],
    BUILD_MENU[1],
    (KeyCode::KeyH, "H", Building::Harbor),
];

fn build_menu(w: &World) -> &'static [BuildButton] {
    if w.construction_cost(Building::Tower).is_some() {
        &TOWER_MENU
    } else if w.construction_cost(Building::Harbor).is_some() {
        &UCS7_MENU
    } else if w.construction_cost(Building::LandingZone).is_none() {
        &BUILD_MENU[..5]
    } else if w.conquest() {
        &UCS_PAD_MENU
    } else {
        &BUILD_MENU
    }
}

pub(super) fn already_built(world: &World, player: Player, building: Building) -> bool {
    !world.can_repeat(building)
        && world
            .units()
            .any(|u| u.player() == player && !u.is_outpost() && u.building() == Some(building))
}

// Solar sites on skirmish maps do not change how vehicles collect ore.
pub(super) fn construction_grid(world: &World, player: Player) -> bool {
    world.spare_power(player).is_some() && crate::terminal::placed_solar(world, player).is_none()
}

const BUTTON_HEIGHT: f32 = 42.;

fn speed_buttons(height: f32) -> impl Iterator<Item = (Speed, f32, f32)> {
    let y = height - BOTTOM + 9.;
    [Speed::Normal, Speed::Fast, Speed::Turbo]
        .into_iter()
        .enumerate()
        .map(move |(i, speed)| (speed, 786. + i as f32 * 50., y))
}

pub(super) fn speed_button(c: &Canvas, [u, v]: [f32; 2]) -> Option<Speed> {
    speed_buttons(c.h).find_map(|(speed, x, y)| {
        ((x..x + 46.).contains(&u) && (y..y + 28.).contains(&v)).then_some(speed)
    })
}

fn production_pause_box(world: &World, player: Player) -> Option<[f32; 4]> {
    if !world.can_pause_production(player) {
        return None;
    }
    // Gifts end at x=782. Rosters and builder shortcuts start at y=35.
    let compact = world.builder_skirmish() || world.team(player).is_some();
    Some([
        793.,
        if compact { 17. } else { 33. },
        if world.can_guard_idle(player) {
            208.
        } else {
            383.
        },
        if compact { 16. } else { 21. },
    ])
}

fn idle_guard_box(world: &World, player: Player) -> Option<[f32; 4]> {
    let [x, y, w, h] = production_pause_box(world, player)?;
    world
        .can_guard_idle(player)
        .then_some([x + w + 6., y, 169., h])
}

pub(super) fn skirmish_switch_hit(
    world: &World,
    player: Player,
    [u, v]: [f32; 2],
) -> Option<KeyCode> {
    [
        (KeyCode::KeyU, production_pause_box(world, player)),
        (KeyCode::KeyJ, idle_guard_box(world, player)),
    ]
    .into_iter()
    .find_map(|(key, bounds)| {
        let [x, y, w, h] = bounds?;
        ((x..x + w).contains(&u) && (y..y + h).contains(&v)).then_some(key)
    })
}

// Below the queued order count, before the speed buttons and above the
// builder and producer panels.
fn power_box(c: &Canvas) -> [f32; 4] {
    [636., c.h - BOTTOM + 19., 140., 18.]
}

pub(super) struct PowerSwitch {
    unit: UnitId,
    enabled: bool,
    pub(super) status: &'static str,
}

impl PowerSwitch {
    fn draw(&self, c: &mut Canvas) {
        let [x, y, w, h] = power_box(c);
        let action = if self.enabled {
            "O TURN OFF"
        } else {
            "O TURN ON"
        };
        c.rect(x, y, w, h, 0x203342);
        c.text(x + 10., y + 4., action, 1.32, GOLD);
    }
}

pub(super) fn dispatch_hit(c: &Canvas, [px, py]: [f32; 2], w: &World) -> bool {
    w.landing_zone().is_some()
        && w.freight_sent().is_none()
        && (24.0..234.0).contains(&px)
        && (c.h - 50.0..c.h - 8.0).contains(&py)
}

fn button_bounds(c: &Canvas, menu: &[BuildButton], index: usize) -> [f32; 3] {
    // Fit all six buttons before the order hints at x=880.
    let width = if menu.len() == 6 { 134. } else { 162. };
    [24. + index as f32 * (width + 6.), c.h - 50., width]
}

pub(super) fn build_button(world: &World, c: &Canvas, [x, y]: [f32; 2]) -> Option<Building> {
    let menu = build_menu(world);
    menu.iter().enumerate().find_map(|(i, &(_, _, building))| {
        let [l, t, width] = button_bounds(c, menu, i);
        ((l..l + width).contains(&x) && (t..t + BUTTON_HEIGHT).contains(&y)).then_some(building)
    })
}

pub(super) fn build_key(world: &World, key: KeyCode) -> Option<Building> {
    build_menu(world)
        .iter()
        .find_map(|&(k, _, building)| (key == k).then_some(building))
}

#[derive(PartialEq, Eq)]
enum Visibility {
    Unseen,
    Explored,
    Visible,
}

impl Visibility {
    fn at(world: &World, player: Player, at: Pos) -> Self {
        // Missions can track exploration even while fog is disabled.
        Self::on(world, player, Layer::Surface, at)
    }
    fn on(world: &World, player: Player, layer: Layer, at: Pos) -> Self {
        if world.visible_on(player, layer, at) {
            Self::Visible
        } else if world.explored_on(player, layer, at) {
            Self::Explored
        } else {
            Self::Unseen
        }
    }
}

// 455 logical pixels before the movement bar, at 9 pixels per glyph.
const TRAVEL_COLUMNS: usize = 50;

fn travel_label(unit: &Unit, player: Player, ticks: [u16; 3]) -> String {
    let [elapsed, straight, diagonal] = ticks;
    if let Some(info) = volley::Magazine::inspect(unit, player) {
        return info.travel(unit.reload_ticks(), unit.fire_check_ticks(), ticks);
    }
    let Some(aa) = crate::terminal::aa_status(unit, player) else {
        return format!("STEP {elapsed}T   STRAIGHT {straight}T   DIAGONAL {diagonal}T");
    };
    let line = format!("{aa} STEP {elapsed}T STR {straight}T DIAG {diagonal}T");
    if line.len() <= TRAVEL_COLUMNS {
        return line;
    }
    if unit.placed_ammo().is_some() {
        // The owner's only round count is here. Keep it and the cooldowns
        // when the full travel label would run into the progress gauge.
        let step = format!("{aa} STEP{elapsed}T");
        let thresholds = format!(" S{straight} D{diagonal}");
        return if step.len() + thresholds.len() <= TRAVEL_COLUMNS {
            step + &thresholds
        } else {
            step
        };
    }
    // Only the owner reaches this path. A shared magazine already appears
    // on the hull line, and its single reload clock applies to both targets.
    let shared = unit.shared_anti_air();
    compact_travel(
        unit.lc_kind().is_some(),
        unit.anti_air_ammo()
            .filter(|_| !shared)
            .map(|(n, max)| (n, max, unit.anti_air_ammo_timer())),
        unit.anti_air_reload().unwrap_or_default(),
        if shared { 0 } else { unit.reload_ticks() },
        unit.fire_check_ticks(),
        ticks,
    )
}

fn compact_travel(
    automatic: bool,
    ammo: Option<(u16, u16, u16)>,
    reload: u8,
    ground: u8,
    aim: u8,
    [elapsed, straight, diagonal]: [u16; 3],
) -> String {
    // Even at the type limits the mandatory fields fit exactly 50 columns.
    // Keep both thresholds ahead of the refill timer. The bar always shows
    // the straight marker and the full diagonal distance.
    let mut line = if automatic { "AUTO AA" } else { "AA" }.to_owned();
    if let Some((rounds, capacity, _)) = ammo {
        line.push_str(&format!(" {rounds}/{capacity}"));
    }
    let after_ammo = line.len();
    for (label, ticks) in [("R", reload), ("G", ground), ("AIM", aim)] {
        if ticks > 0 {
            line.push_str(&format!(" {label}{ticks}T"));
        }
    }
    let mut step = format!(" STEP{elapsed}T");
    let thresholds = format!(" S{straight} D{diagonal}");
    if line.len() + step.len() + thresholds.len() <= TRAVEL_COLUMNS {
        step.push_str(&thresholds);
    }
    if let Some((_, _, timer @ 1..)) = ammo {
        let refill = format!(" +1 IN {timer}T");
        if line.len() + step.len() + refill.len() <= TRAVEL_COLUMNS {
            line.insert_str(after_ammo, &refill);
        }
    }
    line.push_str(&step);
    line
}

impl Canvas {
    // Long kill counts can extend left of the queue counter, keeping
    // the glyphs at full pixels between the movement bar and speed buttons.
    fn rank_label(&mut self, y: f32, label: &str) {
        let width = 9. * label.len() as f32;
        let scale = (120. / width).clamp(1., 1.25);
        let x = (780. - width * scale).min(660.);
        self.text(x, y + 25., label, scale, GOLD);
    }

    fn turn_prompt(&mut self, y: f32, heat: Option<&str>) {
        // Keep the same right margin as the turn shortcut, including for
        // hulls with five-digit heat, maximum and ambient values.
        let x = self.w - 256.;
        let turn_y = if heat.is_some() { y + 8. } else { y + 19. };
        self.text(x, turn_y, "SPACE  NEXT TURN", 1.6, GOLD);
        if let Some(status) = heat {
            let scale = (232. / (9. * status.len() as f32)).min(1.5);
            self.text(x, y + 25., status, scale, 0xff9061);
        }
    }

    /// A straight step spends fewer ticks than a diagonal. Mark both
    /// thresholds without predicting the pathfinder's next free cell.
    fn travel(&mut self, y: f32, world: &World, unit: &Unit, player: Player) {
        let straight = world.step_ticks(unit);
        let diagonal = world.diagonal_ticks(unit);
        let elapsed = unit.travel_progress();
        let info = travel_label(unit, player, [elapsed, straight, diagonal]);
        debug_assert!(info.len() <= TRAVEL_COLUMNS);
        self.text(
            24.,
            y,
            &info,
            (455. / (9. * info.len() as f32)).clamp(1., 1.18),
            if crate::terminal::empty_defense(unit, player) {
                BLOCKED_ORDER
            } else {
                MUTED
            },
        );
        let width = 132.;
        let offset = |ticks: u16| width * f32::from(ticks.min(diagonal)) / f32::from(diagonal);
        self.rect(490., y + 2., width, 5., 0x304653);
        if elapsed > 0 {
            self.rect(490., y + 2., offset(elapsed), 5., art::TRAVEL);
        }
        self.rect(489. + offset(straight), y, 2., 9., PAPER);
    }

    pub(super) fn new(width: u32, height: u32) -> Self {
        // A responsive logical viewport keeps type legible on high DPI screens.
        let w = width.max(1) as f32;
        let h = height.max(1) as f32;
        let scale = (w / 1200.).min(h / 740.);
        Self {
            w: w / scale,
            h: h / scale,
            scale,
            no_hud: false,
            from_home: false,
            menu_cursor: None,
            cursor_kind: super::interface::Kind::Pointer,
            dock: None,
            group_strip: false,
            interface: None,
            vertices: Vec::new(),
            placements: Default::default(),
        }
    }

    // The offline battlefield view renders into the whole target. Terrain,
    // unit culling and effect clipping must agree on the same extents.
    pub(super) fn board_top(&self) -> f32 {
        if self.no_hud || self.dock.is_some() {
            0.
        } else {
            TOP
        }
    }

    pub(super) fn board_bottom(&self) -> f32 {
        if self.no_hud {
            self.h
        } else if let Some(dock) = self.dock {
            self.h - dock.height()
        } else {
            self.h - BOTTOM
        }
    }

    pub(super) fn model_rect(&self, [x, y]: [f32; 2], size: f32) -> [f32; 4] {
        [
            2. * x / self.w - 1.,
            1. - 2. * y / self.h,
            2. * size / self.w,
            -2. * size / self.h,
        ]
    }

    pub(super) fn tri(&mut self, a: [f32; 2], b: [f32; 2], c: [f32; 2], rgb: u32) {
        let color = [
            ((rgb >> 16) & 255) as f32 / 255.,
            ((rgb >> 8) & 255) as f32 / 255.,
            (rgb & 255) as f32 / 255.,
            1.,
        ];
        for [x, y] in [a, b, c] {
            self.vertices.push(Vertex {
                depth_ratio: 1.,
                pos: [2. * x / self.w - 1., 1. - 2. * y / self.h],
                color,
                uv: [-1.; 2],
            });
        }
    }

    fn textured_cell(
        &mut self,
        x: f32,
        y: f32,
        size: f32,
        uv: terrain::Corners,
        colors: [[f32; 4]; 4],
    ) {
        let corners = [[x, y], [x + size, y], [x + size, y + size], [x, y + size]];
        for i in [0, 1, 2, 0, 2, 3] {
            let [u, v] = corners[i];
            self.vertices.push(Vertex {
                depth_ratio: 1.,
                pos: [2. * u / self.w - 1., 1. - 2. * v / self.h],
                color: colors[i],
                uv: uv[i],
            });
        }
    }

    pub(super) fn rect(&mut self, x: f32, y: f32, w: f32, h: f32, rgb: u32) {
        self.tri([x, y], [x + w, y], [x + w, y + h], rgb);
        self.tri([x, y], [x + w, y + h], [x, y + h], rgb);
    }

    pub(super) fn line(&mut self, [x, y]: [f32; 2], [u, v]: [f32; 2], width: f32, rgb: u32) {
        let (dx, dy) = (u - x, v - y);
        let len = dx.hypot(dy);
        if len < 0.001 {
            return;
        }
        let (a, b) = (dy * width / (2. * len), -dx * width / (2. * len));
        self.tri([x + a, y + b], [u + a, v + b], [u - a, v - b], rgb);
        self.tri([x + a, y + b], [x - a, y - b], [u - a, v - b], rgb);
    }

    pub(super) fn text(&mut self, x: f32, y: f32, msg: &str, s: f32, color: u32) {
        for (i, c) in msg.chars().enumerate() {
            let Some(rows) = BASIC_FONTS.get(c) else {
                continue;
            };
            let left = x + i as f32 * 9. * s;
            for (j, bits) in rows.into_iter().enumerate() {
                for k in 0..8 {
                    if bits & (1 << k) != 0 {
                        self.rect(left + k as f32 * s, y + j as f32 * s, s, s, color);
                    }
                }
            }
        }
    }
}

#[derive(Clone, Copy)]
pub(super) struct Camera {
    pub perspective: bool,
    pub yaw: f32,
    pub viewer: Player,
    pub layer: Layer,
    pub focus: [f32; 2],
    pub zoom: f32,
    pub following: Option<Player>,
    pub subject: Option<UnitId>,
}

impl Camera {
    pub fn new(w: &World, player: Player) -> Self {
        let first = w.units().find(|u| u.player() == player);
        let focus = first
            .map(|u| {
                // A placed factory can be the player's only starting unit.
                // Its anchor is a corner, not the center of the working bay.
                if u.is_factory() {
                    symbol(u).0
                } else {
                    [f32::from(u.pos().x) + 0.5, f32::from(u.pos().y) + 0.5]
                }
            })
            .unwrap_or([
                w.land().width() as f32 * 0.5,
                w.land().height() as f32 * 0.5,
            ]);
        Self {
            viewer: player,
            perspective: false,
            yaw: 0.,
            layer: first.map_or(Layer::Surface, Unit::layer),
            focus,
            zoom: 1.,
            following: None,
            subject: None,
        }
    }

    pub fn home(state: &crate::Match, index: usize) -> Self {
        let world = state.game.frame(index);
        let mut camera = Self::new(world, state.player);
        if ((world.conquest() || world.ed_campaign()) && state.player == Player(1)
            || world.lc() && (world.lc2() || world.lc_outposts() || state.player == Player(0)))
            && let Some(tank) = conquest::army(world, state.player).next()
        {
            camera.focus = [f32::from(tank.pos().x) + 0.5, f32::from(tank.pos().y) + 0.5];
            camera.layer = tank.layer();
        }
        let tracked = match state.game.frame_objective(index) {
            Objective::Ucs5(g) if !g.controls() && state.player == Player(1) => {
                conquest::army(world, state.player).next().map(Unit::id)
            }
            Objective::Ucs(u) => Some(u.tracked()),
            Objective::Defense(d) => Some(d.tracked()),
            _ => state.game.frame_destination(index).map(|(id, _)| id),
        };
        if let Some(id) = tracked
            && let Some(unit) = world.unit(id).filter(|u| u.player() == state.player)
        {
            camera.layer = unit.layer();
            camera.subject = Some(id);
            camera.focus = [f32::from(unit.pos().x) + 0.5, f32::from(unit.pos().y) + 0.5];
        }
        if world.has_orbit()
            && state.player == Player(1)
            && let Some(p) = world.lc7_point(11).or_else(|| world.tutorial_lc_home())
        {
            camera.focus = [f32::from(p.x) + 0.5, f32::from(p.y) + 0.5];
        } else if lc::research_defense(world) && state.player == Player(1) {
            if let Some(lab) = lc::labs(world).next() {
                camera.focus = symbol(lab).0;
            }
        } else if state.auto && state.game.frame_objective_text(index).is_some()
            || world.ucs5() && camera.subject.is_some()
        {
            camera.following = Some(state.player);
        }
        camera
    }

    fn tracked<'a>(&self, world: &'a World) -> Option<&'a Unit> {
        self.following.and_then(|p| {
            self.subject
                .and_then(|id| world.unit(id))
                .or_else(|| {
                    if world.lc2() || world.lc_outposts() || world.ed3() {
                        conquest::army(world, p).next()
                    } else {
                        world
                            .units()
                            .find(|u| u.player() == p && u.layer() == self.layer && u.range() > 0)
                    }
                })
                .or_else(|| world.units().find(|u| u.player() == p && u.is_builder()))
        })
    }

    pub fn position(&self, world: &World) -> [f32; 2] {
        self.tracked(world)
            .map(|u| [f32::from(u.pos().x) + 0.5, f32::from(u.pos().y) + 0.5])
            .unwrap_or(self.focus)
    }

    pub fn view(&self, c: &Canvas, w: &World) -> View {
        self.focused(c, w, self.position(w))
    }

    fn focused(&self, c: &Canvas, w: &World, focus: [f32; 2]) -> View {
        let [cols, rows] = [w.land().width() as f32, w.land().height() as f32];
        let [pad_x, pad_y] = if c.no_hud { [0., 0.] } else { [20., 12.] };
        let width = c.w - 2. * pad_x;
        let height = c.board_bottom() - c.board_top() - 2. * pad_y;
        let perspective = self.perspective && self.layer == Layer::Surface;
        let size = if perspective {
            c.h * 0.104 * self.zoom
        } else {
            (width / cols).min(height / rows).clamp(22., 64.) * self.zoom
        };
        let minimap = (!c.no_hud
            && c.dock.map_or(
                size * cols > width + 0.01 || size * rows > height + 0.01,
                |dock| dock.map,
            ))
        .then(|| Minimap::new(c, w.land()));
        // Allow scrolling far enough to uncover even the north-east tile.
        let offset = |space: f32, extent: f32, focus: f32, reserve: f32| {
            let extra = space - extent * size;
            if extra >= reserve {
                (extra / 2.).min(extra - reserve)
            } else {
                (space / 2. - focus * size).clamp(extra - reserve, 0.)
            }
        };
        let reserve = minimap.as_ref().map_or(0., Minimap::frame_width);
        View {
            projection: perspective
                .then(|| projection::Projection::new(c, w, self.viewer, focus, size, self.yaw)),
            layer: self.layer,
            x: pad_x + offset(width, cols, focus[0], reserve),
            y: c.board_top() + pad_y + offset(height, rows, focus[1], 0.),
            size,
            minimap,
            offsets: BTreeMap::new(),
            survivors: BTreeMap::new(),
        }
    }
}

pub(super) struct View {
    projection: Option<projection::Projection>,
    layer: Layer,
    x: f32,
    y: f32,
    size: f32,
    minimap: Option<Minimap>,
    // Only currently visible one-tile steps. Board picking and drawing
    // share these offsets. Terrain commands always use the original grid.
    offsets: BTreeMap<UnitId, [f32; 2]>,
    // Reserve the opposite half for a visible explosion on the board.
    // Logical occupancy, the minimap and input hints use live units only.
    survivors: BTreeMap<UnitId, Pos>,
}

pub(super) fn symbol(unit: &Unit) -> ([f32; 2], f32) {
    foundation_symbol(unit.pos(), unit.footprint())
}

/// Center a model on the largest solid part of a building. An irregular
/// foundation can contain a full 2x2 or 3x3 pad next to a walkable cutout.
fn foundation_symbol(p: Pos, shape: Footprint) -> ([f32; 2], f32) {
    if shape == Footprint::SINGLE {
        return ([f32::from(p.x) + 0.5, f32::from(p.y) + 0.5], 1.);
    }
    let (mut sx, mut sy, mut n) = (0i32, 0i32, 0i32);
    for (x, y) in shape.offsets() {
        sx += 2 * i32::from(x) + 1;
        sy += 2 * i32::from(y) + 1;
        n += 1;
    }
    // Offsets are row-major in a 4x4 mask. Intersect successive rows
    // from each occupied corner to find all maximal solid rectangles.
    let mut best = None;
    let mut result = ([0., 0.], 0.);
    for (x, y) in shape.offsets() {
        let mut width = 4i16;
        for h in 1..=4i16 {
            let row = (0..width)
                .take_while(|&dx| {
                    let (Some(x), Some(y)) = (
                        p.x.checked_add_signed(x + dx),
                        p.y.checked_add_signed(y + h - 1),
                    ) else {
                        return false;
                    };
                    shape.contains(p, Pos { x, y })
                })
                .count() as i16;
            if row == 0 {
                break;
            }
            width = row;
            let cx = 2 * x + width;
            let cy = 2 * y + h;
            let distance = (i32::from(cx) * n - sx).pow(2) + (i32::from(cy) * n - sy).pow(2);
            let size = width.min(h);
            let rank = (size, width * h, -distance);
            if best.is_none_or(|old| rank > old) {
                best = Some(rank);
                result = (
                    [
                        f32::from(p.x) + f32::from(cx) * 0.5,
                        f32::from(p.y) + f32::from(cy) * 0.5,
                    ],
                    f32::from(size),
                );
            }
        }
    }
    result
}

#[test]
fn irregular_models_use_the_solid_pad_without_covering_an_exit() {
    let p = Pos { x: 4, y: 4 };
    // The top-right cell is a gap. The lower square fits the model.
    for (mask, center, scale) in [
        (0x8cc0, [5., 6.], 2.),
        (0xccc0, [5., 5.5], 2.),
        (0xc800, [5., 4.5], 1.),
        (0xeee8, [5.5, 5.5], 3.),
        (0xf000_0033, [4., 4.], 2.),
        // Rotated UCS factories have a fifth cell beyond the 2x2 bay.
        (0x3000_04cc, [5., 4.], 2.),
        (0xce00, [5., 5.], 2.),
        (0xc000_3320, [4., 5.], 2.),
        (0xf000_0073, [4., 4.], 2.),
        // Aegean Sea's ED and LC factories face north and west.
        (0x3000_00cc, [5., 4.], 2.),
        (0xf000_0777, [3.5, 3.5], 3.),
    ] {
        assert_eq!(
            foundation_symbol(p, Footprint::decode(mask).unwrap()),
            (center, scale)
        );
    }
}

#[test]
fn large_meshes_stay_visible_at_the_edge_and_under_minimap_corners() {
    let c = Canvas::new(1200, 740);
    let land = moon2510::land::Land::flat(96, 96).unwrap();
    let map = Minimap::new(&c, &land);
    let center = map.center(Pos { x: 48, y: 48 });
    let view = View {
        projection: None,
        x: 0.,
        y: 0.,
        size: 32.,
        minimap: Some(map),
        offsets: BTreeMap::new(),
        survivors: BTreeMap::new(),
        layer: Layer::Surface,
    };
    for at in [
        [-45., 300.],
        [c.w + 45., 300.],
        [300., TOP - 45.],
        [300., c.h - BOTTOM + 45.],
    ] {
        assert!(view.symbol_visible(&c, (at, 96.)));
        assert!(!view.symbol_visible(&c, (at, 32.)));
    }
    assert!(!view.symbol_visible(&c, (center, 96.)));
    let half_under = [center[0] - 60., center[1]];
    assert!(view.over_minimap(half_under));
    assert!(view.symbol_visible(&c, (half_under, 96.)));
    assert!(!view.symbol_visible(&c, ([-48., 300.], 96.)));
}

// A building can have several aircraft over different cells. Draw its
// symbol only once, paired with the first overlap in footprint order.
fn stack_tile(unit: &Unit, stacks: &BTreeSet<Pos>) -> Option<Pos> {
    if stacks.is_empty() {
        return None;
    }
    unit.tiles().find(|at| stacks.contains(at))
}

// Called only for visible units. A partial structure gets a one-tile
// contact on a known cell until the entire model and shadow fit in sight.
pub(super) fn partial_contact(world: &World, player: Player, unit: &Unit) -> Option<Pos> {
    if !world.fog_enabled() || unit.player() == player || unit.footprint() == Footprint::SINGLE {
        return None;
    }
    let known = |at| structure_visible(world, player, unit.player(), unit.layer(), at);
    if unit.tiles().all(known) {
        return None;
    }
    unit.tiles().find(|&at| known(at))
}

// EDBHT slot 0 is the raised cannon. The chain guns in slots 1 and 2
// always fire together, including against ground targets once the cannon
// runs dry. Only a two-shot volley skips slot 0.
fn muzzle_slots(heavy_shots: impl Iterator<Item = UnitId>) -> impl FnMut(UnitId) -> usize {
    let mut slots = BTreeMap::new();
    for source in heavy_shots {
        *slots.entry(source).or_default() += 1;
    }
    for count in slots.values_mut() {
        *count = usize::from(*count == 2);
    }
    move |source| {
        let next = slots.entry(source).or_default();
        let slot = *next;
        *next += 1;
        slot
    }
}

impl View {
    // Both the drag rectangle and the renderer must use the *visible*
    // occupants. A unit hidden by fog cannot shrink a friendly symbol.
    pub(super) fn stacks(&self, world: &World, player: Player) -> BTreeSet<Pos> {
        super::facing::stacks(world, player, self.layer)
    }

    pub(super) fn hit<'a>(
        &self,
        world: &'a World,
        cursor: [f32; 2],
        tile: Option<&'a Unit>,
    ) -> Option<&'a Unit> {
        if self.offsets.is_empty() {
            return tile;
        }
        // A visually occupied tile can belong to another moving unit by
        // now. Prefer the closest drawn center, preserving stationary
        // stacks and multi-cell buildings.
        let still = tile.filter(|u| !self.offsets.contains_key(&u.id()));
        if still.is_some() {
            return still;
        }
        self.offsets
            .keys()
            .filter_map(|&id| {
                let u = world.unit(id)?;
                let ([x, y], size) = self.unit_symbol(u);
                let dx = (x - cursor[0]).abs();
                let dy = (y - cursor[1]).abs();
                (dx.max(dy) <= size * 0.5).then_some((u, dx * dx + dy * dy))
            })
            .min_by(|a, b| a.1.total_cmp(&b.1))
            .map(|(u, _)| u)
    }

    pub(super) fn placement(&self, unit: &Unit, stacks: &BTreeSet<Pos>) -> ([f32; 2], f32) {
        if let Some(at) =
            stack_tile(unit, stacks).or_else(|| self.survivors.get(&unit.id()).copied())
        {
            let offset = if unit.airborne() { -0.25 } else { 0.25 };
            return self.tile_symbol(at, offset, 0.5);
        }
        self.unit_symbol(unit)
    }

    fn shot_endpoints(
        &self,
        world: &World,
        viewer: Player,
        stacks: &BTreeSet<Pos>,
        (source, from): (UnitId, Pos),
        (target, to): (Option<UnitId>, Pos),
    ) -> Option<([f32; 2], [f32; 2], f32)> {
        if !super::facing::seen(world, viewer, self.layer, from)
            || !super::facing::seen(world, viewer, self.layer, to)
        {
            return None;
        }
        // A vertical shot has no horizontal bearing, even in a split stack.
        if from == to {
            return Some((self.center(from), self.center(to), self.size));
        }
        let endpoint = |id: Option<UnitId>, tile| {
            if let Some(u) = id.and_then(|id| world.unit(id))
                && u.layer() == self.layer
                && u.footprint() == Footprint::SINGLE
                && u.occupies(tile)
                && world.visible_unit(viewer, u)
            {
                return self.placement(u, stacks);
            }
            // Keep the exact contact tile for structures, area damage and
            // casualties. A replacement on this tile did not take the hit.
            (self.center(tile), self.size)
        };
        let (start, a) = endpoint(Some(source), from);
        let (end, b) = endpoint(target, to);
        Some((start, end, a.min(b)))
    }

    fn model_anchor(&self, unit: &Unit) -> ([f32; 2], f32) {
        let ([x, y], scale) = symbol(unit);
        let [dx, dy] = self.offsets.get(&unit.id()).copied().unwrap_or_default();
        ([x + dx, y + dy], scale)
    }

    pub(super) fn unit_symbol(&self, unit: &Unit) -> ([f32; 2], f32) {
        let (anchor, scale) = self.model_anchor(unit);
        let lift = f32::from(unit.altitude()) / 64.;
        let ([px, py], size) = self.project_at(anchor);
        ([px, py - lift * size], (scale - 2. * lift) * size)
    }

    fn foundations(&self, c: &mut Canvas, world: &World, player: Player) {
        let s = self.size;
        let radius = s * 0.5;
        let stroke = (s * 0.06).clamp(1., 3.);
        for unit in world
            .visible_units_on(player, self.layer)
            .filter(|u| u.footprint() != Footprint::SINGLE)
        {
            let known = |at| structure_visible(world, player, unit.player(), self.layer, at);
            for tile in unit.tiles().filter(|&at| known(at)) {
                let [x, y] = self.center(tile);
                if !self.intersects(c, [x, y]) {
                    continue;
                }
                c.rect(x - radius, y - radius, s, s, INK);
                c.rect(x - radius + 1., y - radius + 1., s - 2., s - 2., 0x263642);
                for (dx, dy) in [(-1, 0), (1, 0), (0, -1), (0, 1)] {
                    if let (Some(x), Some(y)) =
                        (tile.x.checked_add_signed(dx), tile.y.checked_add_signed(dy))
                        && known(Pos { x, y })
                        && unit.occupies(Pos { x, y })
                    {
                        continue;
                    }
                    let dx = f32::from(dx);
                    let dy = f32::from(dy);
                    let offset = radius - stroke;
                    let start = [x + dx * offset - dy * radius, y + dy * offset - dx * radius];
                    let end = [x + dx * offset + dy * radius, y + dy * offset + dx * radius];
                    c.line(start, end, stroke, art::unit_color(unit));
                }
            }
        }
    }

    pub(super) fn over_minimap(&self, cursor: [f32; 2]) -> bool {
        self.minimap
            .as_ref()
            .is_some_and(|map| map.contains(cursor))
    }

    pub(super) fn minimap_focus(&self, cursor: [f32; 2]) -> Option<[f32; 2]> {
        self.minimap.as_ref()?.focus(cursor)
    }

    pub(super) fn center(&self, p: Pos) -> [f32; 2] {
        self.project_at([p.x as f32 + 0.5, p.y as f32 + 0.5]).0
    }

    pub(super) fn on_board(&self, c: &Canvas, [x, y]: [f32; 2]) -> bool {
        (0. ..c.w).contains(&x)
            && (c.board_top()..c.board_bottom()).contains(&y)
            && !self.over_minimap([x, y])
            && !c.over_compass([x, y])
            && !c.over_group_strip([x, y])
    }

    // Use the actual projected footprint for both the mesh and its
    // overlays. A building can extend several tiles past its center.
    pub(super) fn symbol_visible(&self, c: &Canvas, ([x, y], size): ([f32; 2], f32)) -> bool {
        let r = size * 0.5;
        let left = (x - r).max(0.);
        let right = (x + r).min(c.w);
        let top = (y - r).max(c.board_top());
        let bottom = (y + r).min(c.board_bottom());
        left < right
            && top < bottom
            && !(self.over_minimap([left, top]) && self.over_minimap([right, bottom]))
    }

    // Keep partially visible status bars and construction frames at the edge.
    fn intersects(&self, c: &Canvas, [x, y]: [f32; 2]) -> bool {
        let r = self.size * if self.projection.is_some() { 1. } else { 0.5 } + 2.;
        x + r >= 0. && x - r < c.w && y + r >= c.board_top() && y - r < c.board_bottom()
    }

    pub(super) fn impact_symbol<K>(&self, hit: &super::facing::Flash<K>) -> ([f32; 2], f32) {
        self.tile_symbol(hit.tile, hit.offset, hit.scale)
    }

    fn projectile_trail(
        &self,
        c: &mut Canvas,
        world: &World,
        player: Player,
        shot: ProjectileSegment,
        phase: f32,
    ) {
        let ProjectileSegment {
            layer,
            previous,
            current,
            kind,
            ..
        } = shot;
        if self.layer != layer || !world.visible_on(player, layer, current.tile) {
            return;
        }
        // Fractions run east and south from a map corner. Interpolate
        // before projection so a turn of the camera rotates the entire
        // path, including the part of each step inside a single tile.
        let position = |point: ProjectilePoint| {
            let [u, v] = point.fraction.map(|n| f32::from(n) / 65536.);
            [f32::from(point.tile.x) + u, f32::from(point.tile.y) + v]
        };
        let tail =
            super::facing::moving_shot(world, player, layer, shot).then(|| position(previous));
        let head = if let Some(start) = tail {
            let end = position(current);
            std::array::from_fn(|i| start[i] + (end[i] - start[i]) * phase.clamp(0., 1.))
        } else {
            // At launch and on entry from fog the marker gives no bearing.
            [
                f32::from(current.tile.x) + 0.5,
                f32::from(current.tile.y) + 0.5,
            ]
        };
        let (tip @ [x, y], size) = self.project_at(head);
        if !self.intersects(c, tip) {
            return;
        }
        let r = (size * 0.16).clamp(3., 8.);
        let (streak, glow, core) = match kind {
            ProjectileKind::Ion => (0x6846de, 0x8250ff, 0xdfffff),
            ProjectileKind::Plasma => (0xcf1954, 0xff4566, 0xfff49a),
            ProjectileKind::Rocket => (0x9e6548, 0xff931f, 0xfff4d8),
        };
        if let Some(start) = tail
            && salvo::draw(c, self, shot, start, head, size)
        {
            return;
        }
        let tail = tail
            .map(|at| self.project_at(at).0)
            .filter(|&pos| pos != tip);
        if let Some(tail) = tail {
            c.line(tail, tip, r, streak);
            c.line(tail, tip, r * 0.45, core);
        }
        for (radius, color) in [(r, glow), (r * 0.6, core)] {
            match kind {
                ProjectileKind::Plasma => {
                    let half = radius * 0.8;
                    c.rect(x - half, y - half, 2. * half, 2. * half, color);
                }
                ProjectileKind::Ion => {
                    let left = [x - radius, y];
                    let right = [x + radius, y];
                    c.tri(left, [x, y - radius], right, color);
                    c.tri(left, right, [x, y + radius], color);
                }
                ProjectileKind::Rocket => {
                    if let Some([a, b]) = tail {
                        let (dx, dy) = (x - a, y - b);
                        let scale = radius / dx.hypot(dy);
                        let (u, v) = (dx * scale, dy * scale);
                        c.tri(
                            [x + 1.6 * u, y + 1.6 * v],
                            [x - u - v, y - v + u],
                            [x - u + v, y - v - u],
                            color,
                        );
                    } else {
                        let half = radius * 0.45;
                        c.rect(x - radius, y - half, radius * 2., half * 2., color);
                        c.rect(x - half, y - radius, half * 2., radius * 2., color);
                    }
                }
            }
        }
    }

    pub fn pick(&self, c: &Canvas, world: &World, at: [f32; 2]) -> Option<Pos> {
        if !self.on_board(c, at) {
            return None;
        }
        let [x, y] = self.map_at(at);
        if x < 0. || y < 0. {
            return None;
        }
        let p = Pos {
            x: x as u16,
            y: y as u16,
        };
        world.land().point(p.x, p.y).map(|_| p)
    }

    fn terrain(
        &self,
        c: &mut Canvas,
        w: &World,
        player: Player,
        terrain: Option<&terrain::Terrain>,
    ) {
        let s = self.size;
        let light = if self.layer == Layer::Tunnel {
            super::light::Light::tunnel()
        } else {
            super::light::Light::phase(w.day_phase())
        };
        c.placements.light = light;
        let haze = (terrain.is_some() && self.layer == Layer::Surface && w.fog_enabled())
            .then(|| fog::haze(light.ground));
        let mut relief = relief::Relief::new(w, player, light);
        let [first_x, first_y, last_x, last_y] = self.bounds(c, w);
        // Paint each tile and its shoreline together from far to near.
        // When north is up this is the ordinary row-major order.
        let mut tiles: Vec<_> = (first_y..last_y)
            .flat_map(|y| (first_x..last_x).map(move |x| (x, y)))
            .collect();
        if self.yaw() != 0. {
            let (sin, cos) = self.yaw().sin_cos();
            let south = |(x, y): (u16, u16)| sin * f32::from(x) + cos * f32::from(y);
            tiles.sort_by(|&a, &b| south(a).total_cmp(&south(b)));
        }
        for (x, y) in tiles {
            let top = self.y + s * y as f32;
            let left = self.x + s * x as f32;
            let at = Pos { x, y };
            let visibility = Visibility::on(w, player, self.layer, at);
            if visibility == Visibility::Unseen {
                c.rect(left, top, s, s, haze.unwrap_or(UNSEEN));
                continue;
            }
            let start = c.vertices.len();
            let fog_edge = |c: &mut Canvas| {
                if let Some(haze) = haze {
                    fog::drift(c, w, player, self.layer, at, ([left, top], s), haze);
                    return;
                }
                if visibility == Visibility::Explored {
                    fog::remembered(c, [left, top], s);
                }
                if w.fog_enabled() {
                    fog::edge(c, w, player, self.layer, at, [left, top], s);
                }
            };
            if self.layer == Layer::Tunnel {
                tunnels::tile(c, w, player, at, [left, top], s);
                fog_edge(c);
                continue;
            }
            let mut point = w
                .land()
                .point(x, y)
                .expect("coordinates within the land dimensions");
            point.resources = if visibility == Visibility::Visible {
                w.resources(at)
            } else {
                0
            };
            let b = w.land().border();
            let border = x < b || y < b || x >= w.land().width() - b || y >= w.land().height() - b;
            if let Some(haze) = haze.filter(|_| border) {
                // The edge of the map looks like more unknown ground.
                c.rect(left, top, s, s, haze);
                continue;
            }
            if border {
                art::border(c, [left, top], s);
            } else if let Some(deck) = w.land().bridge(x, y) {
                bridge::draw(c, w, player, deck, [left, top], s);
            } else if point.water > point.height {
                let bed = terrain.and_then(|t| t.known_cell(w, player, at));
                water::draw(c, w, player, at, [left, top], s, bed);
            } else {
                let shade = relief.corners(at);
                if let Some(uv) = terrain.and_then(|t| t.known_cell(w, player, at)) {
                    // Keep the ground darker than selection, ore and unit colors.
                    let colors = shade.map(|v| [0.70 * v, 0.74 * v, 0.78 * v, 1.]);
                    c.textured_cell(left, top, s, uv, colors);
                } else {
                    ground::draw(c, w, player, at, [left, top], s, shade);
                }
                water::beach(c, w, player, at, [left, top], s);
                ground::cliff(c, w, player, at, [left, top], s);
                if point.resources != 0 {
                    ore::draw(c, at, [left, top], s, point.resources);
                }
            }
            if w.passage_bridge(at) {
                c.rect(left + 0.1 * s, top, 0.8 * s, s, 0x877e60);
                c.rect(left + 0.2 * s, top, 0.6 * s, s, 0x485053);
                c.rect(left + 0.2 * s, top, 0.6 * s, 1., 0x978957);
            }
            // Light the terrain before compositing the fog.
            for vertex in &mut c.vertices[start..] {
                for (channel, tint) in vertex.color[..3].iter_mut().zip(light.ground) {
                    *channel *= tint;
                }
            }
            fog_edge(c);
        }
    }

    fn warning_cross(&self, c: &mut Canvas, pos: Pos, color: u32) {
        let [x, y] = self.center(pos);
        let radius = (self.size * 0.27).clamp(3.5, 12.);
        for (width, paint) in [(4., INK), (2., color)] {
            for dy in [-radius, radius] {
                c.line([x - radius, y - dy], [x + radius, y + dy], width, paint);
            }
        }
    }

    fn advance_marker(&self, c: &mut Canvas, pos: Pos, mode: Advance) {
        let [x, y] = self.center(pos);
        let r = (self.size * 0.43).max(6.);
        // Opposing arrows distinguish a round trip even without color.
        if mode == Advance::Patrol {
            for (width, color) in [(4., INK), (2., PATROL)] {
                for d in [r, -r] {
                    let row = y - d * 0.4;
                    let tip = [x + d, row];
                    c.line([x - d, row], tip, width, color);
                    for side in [-0.38, 0.38] {
                        c.line([x + d * 0.56, row + r * side], tip, width, color);
                    }
                }
            }
            return;
        }
        for (width, color) in [(4., INK), (2., ATTACK_MOVE)] {
            for [u, v] in [[1., 0.], [0., 1.], [-1., 0.], [0., -1.]] {
                let tip = [x + u * r * 0.56, y + v * r * 0.56];
                for side in [-0.35, 0.35] {
                    c.line(
                        [x + (u + v * side) * r, y + (v - u * side) * r],
                        tip,
                        width,
                        color,
                    );
                }
            }
        }
    }

    fn route(&self, c: &mut Canvas, mut from: [f32; 2], marker: &OrderMarker) {
        let color = |i| if i < marker.confirmed { MOVE } else { GOLD };
        for (i, &stop) in marker.route.iter().enumerate() {
            let to = self.center(stop);
            c.line(from, to, 3., INK);
            c.line(from, to, 1.5, color(i));
            from = to;
        }
        // Draw the active stop last so a return trip doesn't obscure it.
        let scale = (self.size / 14.).clamp(1., 1.75);
        for (i, &stop) in marker.route.iter().enumerate().rev() {
            let [x, y] = self.center(stop);
            if x < -12. || y < -12. || x > c.w + 12. || y > c.h + 12. {
                continue;
            }
            let r = 6. * scale;
            c.rect(x - r, y - r, 2. * r, 2. * r, INK);
            c.text(
                x - 4. * scale,
                y - 4. * scale,
                &(i + 1).to_string(),
                scale,
                color(i),
            );
        }
    }

    fn orders(
        &self,
        c: &mut Canvas,
        world: &World,
        orders: &BTreeMap<UnitId, OrderMarker>,
        stacks: &BTreeSet<Pos>,
    ) -> fire::Warnings {
        let mut blocked = fire::Warnings::default();
        for (&id, marker) in orders {
            let Some(unit) = world.unit(id) else { continue };
            if unit.layer() != self.layer {
                continue;
            }
            if !marker.route.is_empty() {
                self.route(c, self.placement(unit, stacks).0, marker);
                continue;
            }
            let order = marker.order;
            let returning = matches!(order, Command::Harvest { .. }) && unit.cargo() > 0;
            let (to, color) = match order {
                Command::Shaft { at, .. } => {
                    self.reservation(c, unit.player(), std::iter::once(at));
                    continue;
                }
                Command::Move { to, .. } | Command::Waypoint { to, .. } => (to, MOVE),
                Command::AttackMove { to, .. } => (to, ATTACK_MOVE),
                Command::Patrol { to, .. } => (to, PATROL),
                Command::Rally { to: Some(to), .. } => (to, GOLD),
                Command::Rally { to: None, .. } => continue,
                Command::Enter { to, .. } => (to, tunnels::ACCESS),
                Command::Harvest { at, .. } => (marker.delivery.unwrap_or(at), GOLD),
                Command::Construct { at, building, .. } => {
                    if unit.construction().is_none()
                        && let Some(cells) = world.site_tiles(building, at)
                    {
                        self.reservation(c, unit.player(), cells);
                        art::site(c, self.center(at), self.size, building, unit.player(), 0.);
                    }
                    continue;
                }
                Command::Attack { target, .. } => {
                    let Some(t) = world.unit(target) else {
                        continue;
                    };
                    // visible_orders has already restricted shooters to the
                    // viewer. Keep the order and its reticle on the enemy.
                    if let Some(obstruction) = world.fire_obstruction(unit.player(), id, target) {
                        blocked.add(id, obstruction);
                    }
                    let contact = partial_contact(world, unit.player(), t);
                    (
                        contact.unwrap_or_else(|| t.closest_tile(unit.pos())),
                        0xff806b,
                    )
                }
                Command::Dispatch { .. }
                | Command::Stop { .. }
                | Command::CancelConstruction { .. }
                | Command::Produce { .. }
                | Command::CancelProduction { .. }
                | Command::FactoryDesign { .. }
                | Command::PauseProduction { .. }
                | Command::GuardIdle { .. }
                | Command::Power { .. }
                | Command::Sell { .. }
                | Command::RepeatProduction { .. }
                | Command::ProduceCourier { .. }
                | Command::Orbit { .. }
                | Command::Give { .. } => continue,
            };
            let [a, b] = self.placement(unit, stacks).0;
            let ([x, y], size) = match order {
                Command::Attack { target, .. }
                    if let Some(unit) = world.unit(target)
                        && (unit.footprint() == Footprint::SINGLE
                            || stack_tile(unit, stacks).is_some()) =>
                {
                    self.placement(unit, stacks)
                }
                _ => (self.center(to), self.size),
            };
            // When several unloaders are eligible, keep the source
            // highlighted without drawing a false return path.
            if !returning || marker.delivery.is_some() {
                order_display::dashed_order(c, [a, b], [x, y], self.size * 0.5, color);
            }
            let margin = size.max(self.size).max(12.) + 2.;
            if x < -margin
                || x > c.w + margin
                || y < c.board_top() - margin
                || y > c.board_bottom() + margin
            {
                continue;
            }
            match order {
                Command::AttackMove { .. } => {
                    self.advance_marker(c, to, Advance::AttackMove);
                    continue;
                }
                Command::Patrol { .. } => {
                    self.advance_marker(c, to, Advance::Patrol);
                    continue;
                }
                _ => {}
            }
            let r = size * 0.43;
            if matches!(order, Command::Rally { .. }) {
                let r = r.max(5.);
                let pole = [x, y - r];
                c.line(pole, [x, y + r], 4., INK);
                c.line(pole, [x, y + r], 2., PAPER);
                c.tri(pole, [x + r, y - r * 0.5], [x, y], color);
                continue;
            }
            for (thickness, paint) in [(4., INK), (2., color)] {
                for [u, v] in [[1., 0.], [0., 1.], [-1., 0.], [0., -1.]] {
                    let edge = [x + u * r, y + v * r];
                    match order {
                        Command::Attack { .. } => {
                            // Four inward ticks leave the target itself visible.
                            c.line(edge, [x + u * r * 1.4, y + v * r * 1.4], thickness, paint);
                        }
                        Command::Harvest { .. } => {
                            c.line(edge, [x - v * r, y + u * r], thickness, paint);
                        }
                        _ => {
                            c.line(
                                [x + u * r * 0.55, y + v * r * 0.55],
                                [x, y],
                                thickness,
                                paint,
                            );
                        }
                    }
                }
            }
        }
        blocked.draw(self, c);
        blocked
    }
}

struct OrderMarker {
    order: Command,
    // Only a loaded harvester with a known return site has this override.
    delivery: Option<Pos>,
    // Include the active destination whenever a route is numbered.
    route: Vec<Pos>,
    confirmed: usize,
}

impl OrderMarker {
    fn pending(order: Command) -> Self {
        Self {
            order,
            delivery: None,
            route: Vec::new(),
            confirmed: 0,
        }
    }

    fn append(&mut self, unit: &Unit, to: Pos) {
        match self.order {
            Command::Move { to, .. } if self.route.is_empty() && to != unit.pos() => {
                self.route.push(to)
            }
            Command::Stop { .. } | Command::Move { .. } if self.route.is_empty() => {
                self.order = Command::Move {
                    unit: unit.id(),
                    to,
                };
                self.confirmed = 0;
            }
            Command::Move { .. } => {}
            _ => return,
        }
        if self.route.len() < MAX_WAYPOINTS {
            self.route.push(to);
        }
    }

    fn describe(&self, details: &mut String) {
        if !self.route.is_empty() {
            let n = self.route.len();
            details.push_str(&format!("  ROUTE {n}/{MAX_WAYPOINTS}"));
            if n > self.confirmed {
                details.push_str(&format!("  {} PENDING", n - self.confirmed));
            }
        }
    }
}

// Show the active order of the selection, plus each unit's final planned
// order. A pending stop suppresses the old marker immediately.
fn visible_orders(
    world: &World,
    player: Player,
    selected: impl IntoIterator<Item = UnitId>,
    inputs: &[Command],
) -> BTreeMap<UnitId, OrderMarker> {
    let mut orders = BTreeMap::new();
    // Pending waypoints still extend the original route after deselection.
    let appended = inputs.iter().filter_map(|input| match *input {
        Command::Waypoint { unit, .. } => Some(unit),
        _ => None,
    });
    for id in selected.into_iter().chain(appended) {
        let Some(u) = world.unit(id).filter(|u| u.player() == player) else {
            continue;
        };
        let order = world
            .rally_point(id)
            .map(|to| Command::Rally {
                unit: id,
                to: Some(to),
            })
            .or_else(|| u.command());
        if let Some(order) = order {
            orders.entry(id).or_insert_with(|| OrderMarker {
                order,
                delivery: None,
                route: u.waypoints().to_vec(),
                confirmed: u.waypoints().len().max(1),
            });
        }
    }
    for &input in inputs {
        match input {
            Command::Waypoint { unit, to } => {
                if let Some(u) = world
                    .unit(unit)
                    .filter(|u| u.player() == player && world.can_waypoint(unit))
                {
                    orders
                        .entry(unit)
                        .or_insert_with(|| OrderMarker::pending(Command::Stop { unit }))
                        .append(u, to);
                }
            }
            Command::Attack { unit, .. }
            | Command::Rally { unit, .. }
            | Command::Shaft { unit, .. }
            | Command::Enter { unit, .. }
            | Command::Move { unit, .. }
            | Command::AttackMove { unit, .. }
            | Command::Patrol { unit, .. }
            | Command::Construct { unit, .. }
            | Command::CancelConstruction { unit }
            | Command::Harvest { unit, .. }
            | Command::Stop { unit } => {
                orders.insert(unit, OrderMarker::pending(input));
            }
            Command::Dispatch { .. }
            | Command::Produce { .. }
            | Command::CancelProduction { .. }
            | Command::FactoryDesign { .. }
            | Command::PauseProduction { .. }
            | Command::GuardIdle { .. }
            | Command::Power { .. }
            | Command::Sell { .. }
            | Command::RepeatProduction { .. }
            | Command::ProduceCourier { .. }
            | Command::Orbit { .. }
            | Command::Give { .. } => {}
        }
    }
    // Filter after merging so a hidden target never revives the prior order.
    orders.retain(|&id, marker| {
        let Some(owner) = world.unit(id).filter(|u| u.player() == player) else {
            return false;
        };
        match marker.order {
            Command::Attack { target, .. } => world
                .unit(target)
                .is_some_and(|u| u.layer() == owner.layer() && world.visible_unit(player, u)),
            _ => true,
        }
    });
    orders
}

pub(super) fn dock_order(
    world: &World,
    player: Player,
    id: UnitId,
    inputs: &[Command],
) -> Option<Command> {
    visible_orders(world, player, [id], inputs)
        .get(&id)
        .map(|m| m.order)
}

impl super::App {
    pub(super) fn pending_power(&self, unit: UnitId) -> Option<bool> {
        self.inputs.iter().rev().find_map(|cmd| match *cmd {
            Command::Power {
                unit: site,
                enabled,
            } if site == unit => Some(enabled),
            _ => None,
        })
    }

    pub(super) fn power_switch(&self, state: &crate::Match) -> Option<PowerSwitch> {
        let world = self.visible_world(state);
        let unit = self.single()?;
        if world.unit(unit)?.player() != state.player || !world.can_switch_power(unit) {
            return None;
        }
        let pending = self.pending_power(unit);
        let enabled = pending.unwrap_or_else(|| world.power_enabled(unit));
        let status = match pending {
            Some(true) => "POWER ON QUEUED",
            Some(false) => "POWER OFF QUEUED",
            None if !enabled => "MANUAL OFF",
            None if !world.powered(unit) => "ON / NO SUPPLY",
            None => "POWERED",
        };
        Some(PowerSwitch {
            unit,
            enabled,
            status,
        })
    }

    pub(super) fn toggle_power(&mut self) -> crate::Result<()> {
        let Some(state) = &self.state else {
            return Ok(());
        };
        let world = self.visible_world(state);
        if state.auto
            || state.playback.is_some()
            || state.finished()
            || (!world.builder_skirmish()
                && !self.single().is_some_and(|id| world.can_switch_power(id)))
        {
            return Ok(());
        }
        let site = self
            .power_switch(state)
            .ok_or("Select one of your completed buildings")?;
        self.queue(&[Command::Power {
            unit: site.unit,
            enabled: !site.enabled,
        }])
    }

    fn pending_production_pause(&self) -> Option<bool> {
        self.inputs.iter().rev().find_map(|cmd| match *cmd {
            Command::PauseProduction { paused } => Some(paused),
            _ => None,
        })
    }

    pub(super) fn planned_production_pause(&self, world: &World, player: Player) -> bool {
        self.pending_production_pause()
            .unwrap_or_else(|| world.production_paused(player))
    }

    fn production_pause_label(&self, world: &World, player: Player) -> (&'static str, u32) {
        match self.pending_production_pause() {
            Some(true) => ("U  PAUSE QUEUED", GOLD),
            Some(false) => ("U  RESUME QUEUED", GOLD),
            None if world.production_paused(player) => ("U  RESUME PRODUCTION", GOLD),
            None => ("U  PAUSE PRODUCTION", PAPER),
        }
    }

    fn idle_guard_label(&self, world: &World, player: Player) -> (&'static str, u32) {
        match self.pending_idle_guard() {
            Some(true) => ("J GUARD ON QUEUED", GOLD),
            Some(false) => ("J GUARD OFF QUEUED", GOLD),
            None if world.guard_idle(player) => ("J IDLE GUARD ON", MOVE),
            None => ("J IDLE GUARD OFF", MUTED),
        }
    }

    fn draw_skirmish_switch(c: &mut Canvas, (label, color): (&str, u32), [x, y, w, h]: [f32; 4]) {
        let scale = ((w - 14.) / (9. * label.len() as f32)).min(1.35);
        c.rect(x, y, w, h, 0x203342);
        c.rect(x, y, 3., h, color);
        c.text(x + 8., y + h * 0.5 - 4. * scale, label, scale, color);
    }

    fn build_panel(
        &self,
        c: &mut Canvas,
        world: &World,
        state: &crate::Match,
        action: Option<Command>,
        site_power: Option<(String, u32)>,
    ) {
        let player = state.player;
        let current = match action {
            Some(Command::Construct { building, .. }) => Some(building),
            _ => None,
        };
        let menu = build_menu(world);
        for (i, &(_, shortcut, building)) in menu.iter().enumerate() {
            let [x, y, width] = button_bounds(c, menu, i);
            let selected = self.placing == Some(building);
            let owned = already_built(world, player, building);
            let (cost, color) = match world.construction_cost(building) {
                _ if owned => ("BUILT".into(), 0x76e9ac),
                _ if current == Some(building) => ("ASSIGNED".into(), GOLD),
                Some(n) if n > self.available(world, player) => (format!("{n} CR"), 0xff7964),
                Some(n) => (format!("{n} CR"), MUTED),
                None if world.tutorial_ed3() || world.conquest() => continue,
                None => ("UNAVAILABLE".into(), MUTED),
            };
            c.rect(
                x,
                y,
                width,
                BUTTON_HEIGHT,
                if selected { 0x443720 } else { 0x172833 },
            );
            c.rect(
                x,
                y,
                3.,
                BUTTON_HEIGHT,
                if selected { GOLD } else { 0x365162 },
            );
            c.text(x + 11., y + 14., shortcut, 1.9, GOLD);
            let name = if world.tutorial_ed3() {
                "LANDING ZONE"
            } else {
                building_name(building)
            };
            c.text(
                x + 36.,
                y + 8.,
                name,
                ((width - 40.) / (9. * name.len() as f32)).min(1.22),
                PAPER,
            );
            c.text(
                x + 36.,
                y + 25.,
                &cost,
                ((width - 40.) / (9. * cost.len() as f32)).min(1.16),
                color,
            );
        }
        if self.draw_construction_cancel(c, state) {
            return;
        }
        if world.construction_cost(Building::Harbor).is_some() {
            c.text(538., c.h - 42., "HARBOR   POWER NEAR COAST", 1.27, PAPER);
            c.text(538., c.h - 24., "7 HARBOR   B QUEUE SHIP", 1.21, MUTED);
        } else if world.conquest() && world.construction_cost(Building::LandingZone).is_some() {
            c.text(538., c.h - 42., "PAD   KEEP EXIT CLEAR", 1.27, PAPER);
            c.text(538., c.h - 24., "KEEP FACTORY EXITS OPEN", 1.21, MUTED);
        } else if world.conquest() {
            c.text(
                370.,
                c.h - 42.,
                "POWER NEAR FACTORIES   3 CYCLE FACTORIES",
                1.27,
                PAPER,
            );
            c.text(
                370.,
                c.h - 24.,
                "KEEP AN ADJACENT EXIT OPEN   B QUEUE TANK",
                1.21,
                MUTED,
            );
        }
        let primary = if self.placing == Some(Building::Harbor) {
            "GOLD ANCHORS AT COAST"
        } else if self.placing == Some(Building::Mine) && world.timed_ed_economy() {
            "GREEN WITHIN 3 OF ORE"
        } else if self.placing == Some(Building::Mine) {
            "GREEN WITHIN 4 OF ORE"
        } else if self.placing == Some(Building::LandingZone) && world.ed_campaign() {
            "PAD   KEEP EXIT CLEAR"
        } else if self.placing == Some(Building::Tower) {
            "GROUND + AIR   NO GRID NEEDED"
        } else if self.placing.is_some() {
            "HOVER GOLD ANCHORS"
        } else if current.is_some() {
            "BUILDER BUSY"
        } else if world.builder_skirmish() {
            "HOLD ALT FOR POWER GRID"
        } else if world.ed4() {
            ed4::build_hint(world)
        } else if world.ed_campaign() {
            ed1::next_build_step(world)
        } else {
            "CLICK BUILD   RMB MOVE"
        };
        let secondary = if self.placing.is_some() {
            "RMB PLACE   BACKSPACE CANCEL"
        } else if state.peer.is_some() {
            "ENTER RUN/PAUSE"
        } else if self.speed == Speed::Fast {
            "ENTER RUN/PAUSE   TAB 1X"
        } else {
            "ENTER RUN/PAUSE   TAB 8X"
        };
        let (text, color) = if let Some(notice) = &self.notice {
            (notice.as_str(), GOLD)
        } else if let Some((hint, color)) = &site_power {
            (hint.as_str(), *color)
        } else {
            (primary, GOLD)
        };
        c.text(
            880.,
            c.h - 42.,
            text,
            (295. / (9. * text.len() as f32)).min(1.32),
            color,
        );
        c.text(
            880.,
            c.h - 24.,
            secondary,
            (295. / (9. * secondary.len() as f32)).min(1.25),
            MUTED,
        );
    }

    pub(super) fn frame(&self, c: &mut Canvas, state: &crate::Match) {
        c.no_hud |= self.replay_clean();
        self.configure_dock(c);
        self.match_frame(c, state);
        let yaw = c.placements.yaw;
        if yaw != 0. {
            for instance in c.placements.instances.values_mut().flatten() {
                *instance = instance.rotate(yaw);
            }
        }
        if c.no_hud {
            if self.dock.leave == super::interface::Leave::Confirm {
                self.leave_dialog(c, self.cursor.map(|p| p / c.scale));
            }
            return;
        }
        if c.dock.is_none() || self.bookmarks.open {
            self.draw_bookmarks(c, state);
        }
        if self.help_open {
            if self.watching() {
                help::draw_replay(c);
            } else {
                let world = self.visible_world(state);
                c.from_home = self.dock.leave != super::interface::Leave::Disabled;
                help::draw(
                    c,
                    world.construction_cost(Building::Tower).is_some(),
                    state.peer.is_some(),
                    self.help_more,
                    self.cursor.map(|p| p / c.scale),
                );
            }
            return;
        }
        if self.options.is_some() {
            self.draw_options(c, self.cursor.map(|v| v / c.scale));
            return;
        }
        if let Some(dialog) = &self.save_dialog {
            dialog.draw(c, self.cursor.map(|v| v / c.scale));
            return;
        }
        if !self.results_hidden
            && let Some(rows) = self.results()
        {
            results::draw(
                c,
                state.game.world(),
                state.player,
                &rows,
                self.results_page,
                self.cursor.map(|v| v / c.scale),
            );
        }
        if self.dock.leave == super::interface::Leave::Confirm {
            self.leave_dialog(c, self.cursor.map(|p| p / c.scale));
        }
    }

    pub(super) fn board_focus(&self, world: &World) -> [f32; 2] {
        let [x, y] = self.camera.position(world);
        let Some(unit) = self.camera.tracked(world) else {
            return [x, y];
        };
        let [dx, dy] = self.headings.offset(unit.id(), self.phase);
        [x + dx, y + dy]
    }

    pub(super) fn board_view(&self, c: &Canvas, world: &World) -> View {
        let animating = self.phase < 1. && self.headings.moving();
        let mut view = if animating {
            self.camera.focused(c, world, self.board_focus(world))
        } else {
            self.camera.view(c, world)
        };
        for burst in self.headings.bursts() {
            if let Some(id) = burst.kind.survivor {
                view.survivors.insert(id, burst.tile);
            }
        }
        if !animating {
            return view;
        }
        if let Some(state) = &self.state {
            for u in world.visible_units_on(state.player, view.layer) {
                let delta = self.headings.offset(u.id(), self.phase);
                if delta != [0., 0.] {
                    view.offsets.insert(u.id(), delta);
                }
            }
        }
        view
    }

    // Draw on the terrain before range markers, orders and foundations.
    // A marker is generated only from motion seen by this viewer.
    fn ground_marks(&self, c: &mut Canvas, view: &View, world: &World, player: Player) {
        if view.layer != Layer::Surface || view.size < 16. {
            return;
        }
        // Form the footprints in map space first. Screen-space widths
        // would make the two tracks slide apart as the camera turns and
        // make a straight ship wake look like a diagonal crossing.
        let first = c.vertices.len();
        let center = |p: Pos| {
            [
                view.x + (f32::from(p.x) + 0.5) * view.size,
                view.y + (f32::from(p.y) + 0.5) * view.size,
            ]
        };
        for (tile, age) in self.headings.scorches(player, world.tick(), view.layer) {
            if view.intersects(c, view.center(tile)) && world.visible_on(player, view.layer, tile) {
                damage::scorch(
                    c,
                    tile,
                    center(tile),
                    view.size,
                    f32::from(age) + self.phase,
                );
            }
        }
        for trail in self.headings.trails(player, world.tick(), view.layer) {
            if !view.intersects(c, view.center(trail.from))
                && !view.intersects(c, view.center(trail.to))
            {
                continue;
            }
            let from = center(trail.from);
            let to = center(trail.to);
            let age = f32::from(trail.age) + self.phase;
            if trail.ship {
                wake::draw(c, from, to, view.size, age);
            } else {
                treads::draw(c, from, to, view.size, trail.carrier, age);
            }
        }
        view.project_map_vertices(c, first);
    }

    // The ground catches light before units and their shadows are drawn.
    // Use the viewer's existing effects history, even on replay seeks.
    fn combat_light(&self, c: &mut Canvas, view: &View, world: &World, player: Player) {
        use moon2510::world::Beam;
        if view.size < 16. {
            return;
        }
        let contrast = 1. - c.placements.light.sun[0];
        let mut count = 0;
        let mut light = |tile, age: u8, ticks: f32, radius: f32, [r, g, b]: [f32; 3]| {
            let life = 1. - (f32::from(age) + self.phase) / ticks;
            if life <= 0. || count >= 64 {
                return;
            }
            let alpha = (0.14 + contrast * 0.54) * life * life;
            let before = c.vertices.len();
            flash::draw(c, view, world, player, tile, [r, g, b, alpha], radius);
            // A projected tile can cross the viewport by more than one
            // nominal tile width. Count only lights that reached the board.
            count += usize::from(c.vertices.len() != before);
        };
        for burst in self.headings.bursts() {
            light(burst.tile, burst.age, 7., 1.5, [1., 0.54, 0.14]);
        }
        for hit in self.headings.impacts() {
            let tint = match hit.kind {
                ProjectileKind::Ion => [0.60, 0.48, 1.],
                ProjectileKind::Plasma => [1., 0.21, 0.41],
                ProjectileKind::Rocket => [1., 0.50, 0.09],
            };
            light(hit.tile, hit.age, 5., 1.12, tint);
        }
        let tint = |beam| match beam {
            Some(Beam::Electric) => [0.14, 0.77, 1.],
            Some(Beam::Thermal) => [1., 0.29, 0.06],
            None => [1., 0.62, 0.18],
        };
        for (tile, age, beam) in self.headings.direct_lights() {
            light(tile, age, 4., 0.95, tint(beam));
        }
        // A salvo can share a mount. Illuminate its origin only once,
        // on the firing frame, and only for a fully observed shot.
        let mut lit = BTreeSet::new();
        for (from, to, beam) in world.visual_shots(view.layer) {
            if from != to
                && world.visible_on(player, view.layer, from)
                && world.visible_on(player, view.layer, to)
                && lit.insert(from)
            {
                light(from, 0, 2.5, 0.86, tint(beam));
            }
        }
    }

    // Only an individual vehicle receives the exact tile. A formation
    // can spread onto valid terrain even when the center is impassable.
    fn blocked_advance(&self, state: &crate::Match, to: Pos) -> Option<&'static str> {
        let mode = self.advance?;
        let world = self.visible_world(state);
        let id = self.single()?;
        if !self.can_attack_move(world, state.player) {
            return None;
        }
        // A patrol starts at the confirmed boundary. Until it comes into
        // view, neither the old tile nor a future arrival is a safe warning.
        if mode == Advance::Patrol
            && world.tick() == state.game.world().tick()
            && world.unit(id).is_some_and(|u| u.pos() == to)
        {
            return Some("PATROL NEEDS A DIFFERENT ENDPOINT");
        }
        let info = world.known_travel(state.player, id, to)?;
        info.ticks
            .is_none()
            .then_some("TERRAIN BLOCKED FOR THIS VEHICLE")
    }

    fn match_frame(&self, c: &mut Canvas, state: &crate::Match) {
        let world = self.visible_world(state);
        let player = state.player;
        let selected = self
            .single()
            .filter(|&id| !c.no_hud && world.unit(id).is_some_and(|u| u.player() == player));
        let team = art::team(state.player);
        let view = self.board_view(c, world);
        let beyond =
            if self.terrain.is_some() && view.layer == Layer::Surface && world.fog_enabled() {
                fog::haze(super::light::Light::phase(world.day_phase()).ground)
            } else {
                INK
            };
        c.rect(0., 0., c.w, c.h, beyond);
        let ground_start = c.vertices.len();
        view.terrain(c, world, player, self.terrain.as_deref());
        view.project_ground(c, ground_start);
        self.ground_marks(c, &view, world, player);
        self.combat_light(c, &view, world, player);
        if !c.no_hud
            && self.show_range
            && let Some(unit) = selected.and_then(|id| world.unit(id))
        {
            view.weapon_reach(c, world, player, unit);
        }
        let orders = self.order_markers(world, player);
        for at in world.gates() {
            let pos = view.center(at);
            if view.intersects(c, pos)
                && Visibility::on(world, player, view.layer, at) != Visibility::Unseen
            {
                tunnels::gate(c, pos, view.size, view.layer);
            }
        }
        if world.gruz().map_or(Layer::Surface, |u| u.layer()) == view.layer {
            if let Some((at, left)) = world.shaft_progress()
                && (player == Player(1) || world.visible(player, at))
            {
                view.reservation(c, Player(1), std::iter::once(at));
                let [x, y] = view.center(at);
                let span = view.size * 0.85;
                c.rect(x - span * 0.5, y + span * 0.4, span, 3., INK);
                c.rect(
                    x - span * 0.5,
                    y + span * 0.4,
                    span * (1. - f32::from(left) / f32::from(World::SHAFT_TICKS)),
                    3.,
                    GOLD,
                );
            } else if let Some(unit) = selected
                && world.shaft_builder() == Some(unit)
                && !orders
                    .get(&unit)
                    .is_some_and(|o| matches!(o.order, Command::Shaft { .. }))
            {
                for at in world.shaft_tiles(unit) {
                    view.site_cell(c, at, tunnels::ACCESS);
                }
            }
        }
        if view.layer == Layer::Surface {
            view.concrete_foundations(c, world, player);
        } else {
            view.foundations(c, world, player);
        }
        if self.show_range
            && let Some(unit) = selected.and_then(|id| world.unit(id))
        {
            grid::draw(c, &view, world, player, unit);
        }
        let stacks = view.stacks(world, player);
        let placement = |unit: &Unit| {
            if let Some(tile) = partial_contact(world, player, unit)
                && stack_tile(unit, &stacks).is_none()
            {
                return (view.center(tile), view.size * 0.85);
            }
            view.placement(unit, &stacks)
        };
        // Use the final on-screen size. A stack can halve a vehicle's
        // width while a large building can span several map tiles.
        let models = self.model.as_deref().filter(|_| !self.symbols_only);
        if let Some(models) = models {
            view.foliage(c, world, player, models);
        }
        let mut meshes = BTreeMap::new();
        // Sprite barrels and flashes use screen bearings. Meshes and their
        // sockets both apply camera yaw later, while projecting the model.
        let sprite_facing = |id| {
            let mut facing = view.facing(self.headings.sample(id, self.phase));
            facing.hull += view.yaw();
            facing.turret += view.yaw();
            facing
        };
        // Draw the silhouette at ground level before the model pass. A
        // second occupant already provides a reference for a stacked plane.
        let shared =
            |unit: &Unit| stacks.contains(&unit.pos()) || view.survivors.contains_key(&unit.id());
        for unit in world.visible_units_on(player, view.layer) {
            let solo_mobile = view.layer == Layer::Surface
                && unit.building().is_none()
                && !unit.is_ship()
                && !shared(unit);
            if models.is_none() && !solo_mobile {
                continue;
            }
            let (at, size) = placement(unit);
            let hull_visible = view.symbol_visible(c, (at, size));
            let tile_size =
                if stack_tile(unit, &stacks).is_some() || view.survivors.contains_key(&unit.id()) {
                    size * 2.
                } else {
                    view.project_at(view.model_anchor(unit).0).1
                };
            let ground = if solo_mobile && unit.is_aircraft() && world.visible(player, unit.pos()) {
                view.air_ground(c, at, unit.altitude(), tile_size)
            } else {
                None
            };
            if !hull_visible && ground.is_none() {
                continue;
            }
            if let (Some(pad), Some(phase)) = (ground, unit.flight_phase()) {
                air_wash::draw(c, pad, tile_size, phase, unit.altitude(), world.tick());
            }
            if size >= 16.
                && let Some(models) = models
                && partial_contact(world, player, unit).is_none()
                && let Some(index) = models.visible_index(unit, world, player)
            {
                let mesh = &models.meshes[index];
                let facing = view.facing(self.headings.sample(unit.id(), self.phase));
                let mut instance =
                    models.board_instance(index, unit.id(), c.model_rect(at, size), facing);
                instance.depth_ratio = view.size / tile_size;
                instance.heat_glow =
                    super::light::heat_glow(unit.player(), player, unit.temperature());
                if !mesh.damage.is_empty() {
                    instance = instance.with_health(unit.hp(), unit.max_hp());
                }
                if unit.is_factory() {
                    instance.signal = art::factory_signal(world, unit, player);
                }
                if unit.airborne() || view.layer == Layer::Tunnel {
                    let shadow = ground.map_or([0.; 4], |p| {
                        air_shadow::model_rect(c, p, tile_size, unit.altitude())
                    });
                    instance = instance.with_shadow(shadow);
                }
                c.placements
                    .instances
                    .entry(index)
                    .or_default()
                    .push(instance);
                meshes.insert(unit.id(), index);
            } else if let Some(p) = ground {
                air_shadow::draw(
                    c,
                    p,
                    tile_size,
                    unit.altitude(),
                    sprite_facing(unit.id()).hull,
                );
            } else if solo_mobile && !unit.is_aircraft() {
                ground_shadow::draw(
                    c,
                    at,
                    size,
                    sprite_facing(unit.id()).hull,
                    unit.is_carrier(),
                );
            }
        }
        // Paint selection beneath the mesh but above all tactical shadows.
        if !c.no_hud && !meshes.is_empty() {
            for &id in &self.selected {
                if meshes.contains_key(&id)
                    && let Some(unit) = world.unit(id)
                    && unit.player() == player
                    && unit.building().is_none()
                    && let (at, size) = placement(unit)
                    && view.symbol_visible(c, (at, size))
                {
                    if view.projection.is_some() && !shared(unit) && !unit.airborne() {
                        let ([x, y], _) = view.model_anchor(unit);
                        hover::surface(c, &view, [x, y], size, team);
                    } else {
                        hover::underlay(c, at, size, team);
                    }
                }
            }
        }
        let cursor = self.cursor.map(|v| v / c.scale);
        let hovering = !c.no_hud
            && !self.dock.menu
            && self.grab.is_none()
            && self.drag_start.is_none()
            && !self.panning_map
            && !self.bookmarks.open
            && self.placing.is_none()
            && self.orbital.is_none();
        let hover_tile = if hovering {
            view.pick(c, world, cursor)
        } else {
            None
        };
        let hovered = hover_tile
            .filter(|_| self.advance.is_none())
            .and_then(|pos| {
                let tile = self.hover_unit(world, player, pos, cursor[1] < view.center(pos)[1]);
                self.actor_hit(&view, world, player, cursor, tile)
                    .filter(|unit| !self.selected.contains(&unit.id()))
            });
        if c.dock.is_some()
            && (hover_tile.is_some() || hovering && view.minimap_focus(cursor).is_some())
        {
            c.cursor_kind = self.order_cursor(state, hovered);
        }
        c.placements.split = c.vertices.len();
        // Share one power calculation across symbols, resources and selection.
        let grid = if c.no_hud {
            None
        } else {
            crate::terminal::placed_grid(world, player)
        };
        for unit in world.units().filter(|u| u.layer() == view.layer) {
            let modeled_site =
                unit.construction().is_some() && self.construction_model(c, &view, state, unit);
            if unit.construction().is_some() && !modeled_site {
                view.reservation(
                    c,
                    unit.player(),
                    world.visible_construction_tiles(player, unit),
                );
            }
            // A visible patch of scaffolding does not identify its builder.
            if !world.visible_unit(player, unit) {
                continue;
            }
            if !modeled_site
                && let Some((building, at, left)) = unit.construction()
                && (unit.player() == player || world.visible(player, at))
                && view.intersects(c, view.center(at))
                && let Some(total) = world.construction_ticks(building)
            {
                art::site(
                    c,
                    view.center(at),
                    view.size,
                    building,
                    unit.player(),
                    1. - f32::from(left) / f32::from(total),
                );
            }
            let (at, size) = placement(unit);
            if !view.symbol_visible(c, (at, size)) {
                continue;
            }
            let modeled = meshes.contains_key(&unit.id());
            art::unit(
                c,
                world,
                unit,
                player,
                (at, size),
                art::UnitStyle {
                    grid_power: grid
                        .as_ref()
                        .and_then(|g| g.power_for(unit).or_else(|| g.factory_power(unit))),
                    selected: !c.no_hud && self.selected.contains(&unit.id()),
                    hovered: hovered.is_some_and(|target| target.id() == unit.id()),
                    recently_hit: self.headings.recently_hit(unit.id()),
                    health_bars: self.health_bars,
                    modeled,
                    facing: (matches!(unit.building(), None | Some(Building::Tower))
                        || crate::terminal::fixed_defense(unit)
                            && partial_contact(world, player, unit).is_none())
                    .then(|| sprite_facing(unit.id())),
                },
            );
            if size >= 16.
                && let Some((age, broken)) = self.headings.shield_flash(unit.id())
            {
                shield::flare(c, at, size, f32::from(age) + self.phase, broken);
            }
            damage::smoke(c, unit, at, size, world.tick());
            if !c.no_hud && world.tutorial_ed2() && world.disabled(unit) {
                c.waypoint_ring(at, (size * 0.47).clamp(5., 22.));
            }
            if !c.no_hud && world.ed3() && unit.player() == player {
                ed3::symbol(c, world, unit, at, size);
            }
        }
        let supply = ed7::marks(world, player, selected);
        let courier = delivery::Guide::new(world, player, selected);
        let mut site_power = None;
        let mut blocked_shots = fire::Warnings::default();
        let board_hint =
            self.board_hint(state, hover_tile.filter(|_| view.layer == Layer::Surface));
        if !c.no_hud {
            if let Some(guide) = &courier {
                guide.board(c, &view);
            }
            for mark in &supply {
                let [x, y] = view.center(mark.at);
                if view.on_board(c, [x, y]) {
                    let offset = view.size * 0.28;
                    mark.draw(
                        c,
                        [x + offset, y - offset],
                        (view.size * 0.05).clamp(0.85, 1.4),
                    );
                }
            }
            if self.order_display != OrderDisplay::Off {
                blocked_shots = view.orders(c, world, &orders, &stacks);
            }
            if let Some(mode) = self.advance
                && let Some(to) = hover_tile
            {
                if board_hint.blocked.is_some() {
                    view.warning_cross(c, to, BLOCKED_ORDER);
                } else {
                    if let Some((from, route)) = &board_hint.route {
                        view.draw_route_preview(c, *from, &route.steps, mode);
                    }
                    view.advance_marker(c, to, mode);
                }
            }
            site_power = self.placement(c, &view, state);
            self.orbital_sites(c, &view, state);
            if lc::research_defense(world) && player == Player(1) {
                view.mark_labs(c, world);
            }
        }
        if let Some(unit) = hovered {
            let (at, size) = placement(unit);
            hover::mark(c, world, player, unit, at, size);
        }
        for (tile, age, beam) in self.headings.afterglows() {
            let center = view.center(tile);
            if view.intersects(c, center) && world.visible_on(player, view.layer, tile) {
                damage::afterglow(c, center, view.size, f32::from(age) + self.phase, beam);
            }
        }
        // Derive the mount from witnessed shots, never the enemy's ammo
        // or the target's current altitude. Both model and icon use it.
        let heavy = world
            .visual_shots_with_source(view.layer)
            .filter_map(|(id, from, to, _)| {
                (super::facing::seen(world, player, view.layer, from)
                    && super::facing::seen(world, player, view.layer, to)
                    && world.unit(id)?.grid_kind() == Some(GridKind::EdHeavy))
                .then_some(id)
            });
        let mut next_muzzle = muzzle_slots(heavy);
        for (source, target, from, to, beam) in world.visual_shots_with_targets(view.layer) {
            if let Some((start, end, scale)) =
                view.shot_endpoints(world, player, &stacks, (source, from), (target, to))
            {
                let mut muzzle = None;
                if !stacks.contains(&from)
                    && let Some(unit) = world.unit(source)
                    && unit.layer() == view.layer
                    && unit.occupies(from)
                    && world.visible_unit(player, unit)
                    && let (center, size) = view.placement(unit, &stacks)
                    && view.symbol_visible(c, (center, size))
                {
                    if let Some(&index) = meshes.get(&unit.id())
                        && let Some(models) = models
                    {
                        muzzle = models.projected_muzzle(
                            c,
                            (center, size),
                            index,
                            unit.id(),
                            view.facing(self.headings.sample(unit.id(), self.phase)),
                            next_muzzle(unit.id()),
                        );
                    } else if crate::terminal::fixed_defense(unit)
                        && size >= 16.
                        && partial_contact(world, player, unit).is_none()
                    {
                        muzzle = art::lc_muzzle(
                            unit,
                            center,
                            size,
                            sprite_facing(unit.id()),
                            next_muzzle(unit.id()),
                        );
                    } else if unit.is_ship() && !crate::terminal::unarmed(unit) {
                        muzzle = art::ship_muzzle(center, size, sprite_facing(unit.id()));
                    } else if unit.can_attack_ground()
                        && (unit.building().is_none()
                            || unit.building() == Some(Building::Tower) && size >= 16.)
                        && !unit.is_aircraft()
                        && !unit.is_ship()
                        && !unit.is_carrier()
                        && !unit.is_builder()
                    {
                        muzzle = Some(art::vehicle_muzzle(center, size, sprite_facing(unit.id())));
                    }
                }
                art::shot(
                    c,
                    start,
                    end,
                    scale,
                    muzzle,
                    beam.map(|kind| (kind, world.tick())),
                );
            }
        }
        for &trail in self.headings.projectiles(player, world.tick(), view.layer) {
            view.projectile_trail(c, world, player, trail, self.phase);
        }
        for hit in self.headings.impacts() {
            let (center, size) = view.impact_symbol(hit);
            if view.intersects(c, center) && world.visible_on(player, view.layer, hit.tile) {
                damage::impact(c, center, size, hit.kind, f32::from(hit.age) + self.phase);
            }
        }
        for burst in self.headings.bursts() {
            let (center, size) = view.impact_symbol(burst);
            if view.intersects(c, center) && world.visible_on(player, view.layer, burst.tile) {
                damage::burst(c, center, size, burst.age);
            }
        }
        if c.no_hud {
            return;
        }
        let done = self.review_game(state).frame_finished(self.frame_index);
        // Mission guidance stays visible without disclosing units at the goal.
        let guide = self.mission_guide(state);
        let guns = self.known_guns();
        for &at in &guns {
            let center = view.center(at);
            if view.on_board(c, center) {
                c.waypoint_ring(center, (view.size * 0.42).clamp(6., 24.));
            }
        }
        let route = match state.game.frame_objective(self.frame_index) {
            Objective::Ucs(g) if g.tunnel().is_some() && player == Player(1) => Some(g),
            _ => None,
        };
        let destination = if let Some([_, _, _, exit, flag]) = world.passage_points() {
            if world.passage_aboard() {
                Some(flag)
            } else if world.transporter().is_some() {
                world.gruz().map(|u| u.pos())
            } else {
                Some(world.passage_site().map_or(exit, |(_, at)| at))
            }
        } else if let Some(g) = route {
            world
                .unit(g.tracked())
                .map(|u| tunnels::landmark(g, view.layer, u.pos()))
        } else {
            state
                .game
                .frame_destination(self.frame_index)
                .map(|(_, at)| at)
                .or_else(|| state.game.frame_scout_target(self.frame_index))
                .or_else(|| guide.as_ref()?.target)
        }
        .filter(|_| !done);
        if let Some(at) = destination {
            view.waypoint(c, at);
        }
        let defense = match state.game.frame_objective(self.frame_index) {
            Objective::Defense(d) if !done => Some(d),
            _ => None,
        };
        let command = defense
            .and_then(|d| world.unit(d.tracked()))
            .filter(|u| u.player() == player);
        if let Some(unit) = command.filter(|u| u.layer() == view.layer) {
            view.command_marker(c, unit.pos());
        }
        if let Some([l, t, r, b]) = self.selection_box(c) {
            let start = c.vertices.len();
            c.rect(l, t, r - l, b - t, team);
            for v in &mut c.vertices[start..] {
                v.color[3] = 0.12;
            }
            for x in [l, r] {
                c.line([x, t], [x, b], 1.6, PAPER);
            }
            for y in [t, b] {
                c.line([l, y], [r, y], 1.6, PAPER);
            }
        }
        if let Some(map) = &view.minimap {
            if c.dock.is_some() {
                super::interface::frame(c, 35, 0, [0., c.h - 200., 168., 168.]);
            }
            map.draw(c, world, player, &view, &stacks, &self.selected);
            if state.game.objective() == crate::Objective::None {
                if self.order_display != OrderDisplay::Off {
                    map.orders(c, world, player, view.layer, &orders);
                }
                if let Some((at, age)) = self.headings.combat(world, player, view.layer) {
                    map.combat(c, at, age);
                }
                if hovering && self.map_order_available(state) {
                    map.reticle(c, cursor, world.land());
                }
            }
            for mark in &supply {
                mark.draw(c, map.center(mark.at), 0.85);
            }
            if view.layer == Layer::Surface
                && let Some(guide) = &courier
            {
                guide.minimap(c, map);
            }
            for &at in &guns {
                c.waypoint_ring(map.center(at), 3.5);
            }
            if let Some(at) = destination {
                c.waypoint_ring(map.center(at), 5.);
            }
            if let Some(unit) = command.filter(|u| u.layer() == view.layer) {
                c.waypoint_ring(map.center(unit.pos()), 7.);
            }
        }
        if c.dock.is_some() {
            self.draw_dock(c, state, cursor, grid.as_ref());
            return;
        }
        c.rect(0., 0., c.w, TOP, INK);
        c.rect(0., TOP - 2., c.w, 2., 0x304653);
        let objective = state.game.frame_objective_text(self.frame_index);
        let title = if world.tutorial_ucs() && player == Player(1) {
            if let Some(label) = &objective {
                c.text(
                    24.,
                    41.,
                    &label.to_ascii_uppercase(),
                    (590. / (9. * label.len() as f32)).min(1.4),
                    GOLD,
                );
            }
            self.shortcuts(c, world, player, None);
            12.
        } else if world.builder_skirmish() {
            self.builder_header(c, world, player);
            12.
        } else if world.team(player).is_some() {
            builders::team_roster(c, world, player);
            12.
        } else if let Some(guide) = &guide {
            self.mission_header(c, world, guide, player);
            12.
        } else if defense.is_some() && player == Player(1) {
            c.defense_header(world.tick(), command, view.layer);
            12.
        } else if let Some(objective) = &objective {
            let mut line = objective.to_ascii_uppercase();
            if let (Some(g), Some(at)) = (route, destination) {
                line = tunnels::hint(g, view.layer, at);
            } else if world.gates().next().is_some() {
                line = format!("{:?}   |   {line}", view.layer).to_ascii_uppercase();
            }
            if !done {
                if destination.is_some() && view.minimap.is_some() {
                    line.push_str("   |   MAP PAN   HOME CENTER");
                } else if destination.is_none() {
                    let targets = world
                        .visible_units_on(player, view.layer)
                        .filter(|u| world.hostile(state.player, u.player()) && u.range() > 0)
                        .count();
                    let label = if world.fog_enabled() {
                        "HOSTILE IN SIGHT"
                    } else {
                        "HOSTILE"
                    };
                    line.push_str(&format!("   |   {targets} {label}   HOME CENTER"));
                }
            }
            c.text(
                45.,
                41.,
                &line,
                (1100. / (line.len() as f32 * 9.)).min(1.45),
                GOLD,
            );
            12.
        } else {
            25.
        };
        c.rect(25., title - 6., 5., 26., team);
        c.text(45., title - 3., "MOON2510", 2.6, PAPER);
        c.light_icon(world, title);
        if let Some(gift) = self.gift(state) {
            gift.draw(c, world, player, grid.as_ref());
        } else {
            let (mut resources, detail) = super::light::resource_rows(world, player, grid.as_ref());
            resources.push_str(&detail);
            let scale = 500. / (9. * resources.len() as f32);
            if let Some(cargo) = shipment(world, player, done) {
                c.text(275., title - 6., &resources, scale.min(1.38), team);
                c.text(
                    275.,
                    title + 9.,
                    &cargo,
                    (500. / (9. * cargo.len() as f32)).min(1.25),
                    GOLD,
                );
            } else {
                c.text(275., title, &resources, scale.min(2.), team);
            }
        }
        let at_limit = state.finished() && world.tick() == state.game.world().tick();
        let (time_y, max_scale) = if !state.auto
            && state.playback.is_none()
            && !at_limit
            && !done
            && let Some(bounds) = production_pause_box(world, player)
        {
            Self::draw_skirmish_switch(c, self.production_pause_label(world, player), bounds);
            if let Some(guard) = idle_guard_box(world, player) {
                Self::draw_skirmish_switch(c, self.idle_guard_label(world, player), guard);
            }
            (bounds[1] - 14., 1.6)
        } else {
            (title, 2.)
        };
        let (clock_width, status_left) = if bookmarks::enabled(state) {
            (128., 1038.)
        } else {
            (146., 942.)
        };
        let tick = format!("TICK {:05}", world.tick());
        c.text(
            793.,
            time_y,
            &tick,
            (clock_width / (9. * tick.len() as f32)).min(1.6),
            MUTED,
        );
        let status = if at_limit && !done {
            "TURN LIMIT".into()
        } else if done
            && (world.ucs5()
                || world.ucs6()
                || world.ucs7()
                || world.ucs8()
                || world.ucs9()
                || world.ucs10())
        {
            if state.game.frame_complete(self.frame_index) {
                "UCS VICTORY".into()
            } else {
                "UCS DEFEAT".into()
            }
        } else if done && (world.ed6() || world.ed7() || world.ed8() || world.ed9() || world.ed10())
        {
            if state.game.frame_complete(self.frame_index) == (player == Player(1)) {
                "VICTORY".into()
            } else {
                "DEFEAT".into()
            }
        } else if done && world.ed5() {
            if state.game.frame_complete(self.frame_index) {
                "ALLIANCE VICTORY".into()
            } else {
                "ALLIANCE DEFEAT".into()
            }
        } else if done && objective.is_some() {
            if state.game.frame_complete(self.frame_index) != (world.lc() && player == Player(0)) {
                "GOAL COMPLETE".into()
            } else {
                "GOAL FAILED".into()
            }
        } else if world.finished() && !done {
            "AWAITING GOAL".into()
        } else if done && let Some(result) = team_result(world, player) {
            result
        } else if let Some(p) = world.winner() {
            if p == state.player {
                "VICTORY".into()
            } else {
                format!("DEFEAT   P{} WON", p.0)
            }
        } else if world.finished() {
            "DRAW".into()
        } else {
            let mode = if self.watching() {
                if self.running { "REPLAY" } else { "PAUSED" }
            } else if self.running {
                "RUNNING"
            } else {
                "PLANNING"
            };
            if self.speed == Speed::Normal {
                mode.into()
            } else {
                format!("{mode} {}X", self.speed as u32)
            }
        };
        let scale = ((c.w - 26. - status_left) / (9. * status.len() as f32)).min(max_scale);
        c.text(
            c.w - 26. - status.len() as f32 * 9. * scale,
            time_y,
            &status,
            scale,
            GOLD,
        );
        let y = c.h - BOTTOM;
        c.rect(0., y, c.w, BOTTOM, INK);
        c.rect(0., y, c.w, 2., 0x304653);
        let marker = selected.and_then(|id| orders.get(&id));
        let action = marker.map(|m| m.order);
        let group = self.selected.len() > 1;
        let mut armed = 0;
        let mut aa = 0;
        let mut frozen = 0;
        let mut dry = 0;
        for unit in self
            .selected
            .iter()
            .filter_map(|&id| world.unit(id))
            .filter(|u| u.player() == player)
        {
            if unit.anti_air_damage().is_some() || super::selection::ground_weapon(world, unit) {
                armed += 1;
            }
            let empty = crate::terminal::empty_defense(unit, player);
            if empty {
                dry += 1;
            }
            if unit.electronics_offline() {
                frozen += 1;
            } else if !empty && builders::air_defense(world, unit) {
                aa += 1;
            }
        }
        let switch = self.power_switch(state);
        let mut details = if group {
            let mut group = format!("{} SELECTED    {armed} ARMED", self.selected.len());
            if aa > 0 {
                group.push_str(&format!("    {aa} CAN TARGET AIR"));
            }
            if frozen > 0 {
                group.push_str(&format!("    {frozen} FROZEN"));
            }
            if dry > 0 {
                group.push_str(&format!("    {dry} OUT OF AMMO"));
            }
            group
        } else {
            let mut details = selected_text(world, selected, action);
            if let Some(unit) = selected.and_then(|id| world.unit(id)) {
                if switch.is_none()
                    && let Some(powered) = grid.as_ref().and_then(|g| g.power_for(unit))
                {
                    details.push_str(if powered { "  POWERED" } else { "  OFFLINE" });
                }
                for status in [
                    crate::terminal::repair_status(unit, player),
                    volley::Magazine::inspect(unit, player)
                        .map(|info| info.mounts())
                        .or_else(|| crate::terminal::linked_gun_status(unit, player)),
                ]
                .into_iter()
                .flatten()
                {
                    details.push_str("  ");
                    details.push_str(&status);
                }
            }
            if let Some(m) = marker {
                m.describe(&mut details);
            }
            if let Some(site) = &switch {
                if let Some(demand) = world.placed_factory_demand(site.unit).or_else(|| {
                    world
                        .unit(site.unit)?
                        .is_supply_center()
                        .then(|| GridKind::EdSupply.demand())
                }) {
                    details.push_str(&format!("  {demand} PWR"));
                }
                details.push_str("  ");
                details.push_str(site.status);
            }
            details
        };
        let warning = blocked_shots.status(&self.selected);
        // The replay strip covers the normal cargo line. Use the travel
        // row there and whenever the stationary service timer is running.
        let service = courier.as_ref().filter(|g| g.active() || self.watching());
        if !group && let Some(text) = &warning {
            details.push_str("  ");
            details.push_str(text);
        }
        // Leave a gutter between the command vehicle's status and queue.
        let scale = (600. / (9. * details.len() as f32)).min(1.65);
        if let Some(line) = selected
            .and_then(|id| {
                let key = self.factory_label(state);
                let mut line = self.planned_queue_line(world, player, id, key)
                    .or_else(|| factory_line(world, player, id, key.unwrap_or_default()))?;
                if world.can_rally(id) {
                    match action {
                        Some(Command::Rally { to: Some(p), .. }) => {
                            line.push_str(&format!("   RALLY {},{}", p.x, p.y));
                        }
                        Some(Command::Rally { to: None, .. }) => line.push_str("   RALLY CLEAR QUEUED"),
                        _ => line.push_str("   RMB SET RALLY"),
                    }
                }
                Some(line)
            })
            .or_else(|| {
                let site = selected.filter(|&id| world.skirmish_producer(id))?;
                let point = match action {
                    Some(Command::Rally { to: Some(p), .. }) => format!("{},{}", p.x, p.y),
                    Some(Command::Rally { to: None, .. }) => "CLEAR QUEUED".into(),
                    _ => "NONE".into(),
                };
                let name = if world.is_airfield(site) {
                    "AIRFIELD"
                } else {
                    building_name(world.unit(site)?.building()?)
                };
                Some(if done || at_limit || state.auto {
                    format!("RALLY {point}")
                } else if matches!(self.inputs.last(), Some(Command::Rally { unit, .. }) if *unit == site) {
                    format!("RALLY {point}   BACKSPACE UNDO   RMB {name} TO CLEAR")
                } else {
                    format!("RALLY {point}   RMB SET   RMB ON {name} TO CLEAR")
                })
            })
            .or(warning.filter(|_| group))
        {
            c.text(24., y + 8., &details, scale, PAPER);
            c.text(
                24.,
                y + 25.,
                &line,
                (600. / (9. * line.len() as f32)).min(1.37),
                GOLD,
            );
        } else if let Some(guide) = service {
            c.text(24., y + 8., &details, scale, PAPER);
            guide.progress(c, y + 26.);
        } else if let Some(unit) = selected.and_then(|id| world.unit(id))
            && unit.building().is_none()
            && (world.step_ticks(unit) > 1 || volley::Magazine::inspect(unit, player).is_some())
        {
            c.text(24., y + 8., &details, scale, PAPER);
            c.travel(y + 26., world, unit, player);
        } else if let Some(unit) = selected.and_then(|id| world.unit(id))
            && let Some(status) = crate::terminal::aa_status(unit, player)
        {
            c.text(24., y + 8., &details, scale, PAPER);
            let color = if crate::terminal::empty_defense(unit, player) {
                0xff7964
            } else {
                MUTED
            };
            let scale = (600. / (9. * status.len() as f32)).min(1.18);
            c.text(24., y + 26., &status, scale, color);
        } else {
            c.text(24., y + 19., &details, scale, PAPER);
        }
        let rank = selected.and_then(|id| crate::terminal::rank_status(world.unit(id)?, player));
        if let Some(label) = &rank {
            c.rank_label(y, label);
        }
        if (at_limit || done) && !self.watching() {
            c.text(c.w - 160., y + 19., "ESC EXIT", 1.65, GOLD);
            c.text(
                24.,
                y + 55.,
                "MATCH ENDED   ARROWS PAN   +/- ZOOM",
                1.32,
                MUTED,
            );
            return;
        }
        let queue_y = if !state.auto
            && state.playback.is_none()
            && let Some(site) = switch
        {
            site.draw(c);
            y + 5.
        } else if rank.is_some() {
            y + 8.
        } else {
            y + 19.
        };
        let queue = if self.watching() {
            let ticks = moon2510::session::TICKS_PER_TURN;
            let game = self.review_game(state);
            if game.frame(0).tick() == game.world().tick() {
                "REPLAY".into()
            } else {
                format!("TICK {}/{}", (self.frame_index + 1).min(ticks), ticks)
            }
        } else {
            format!("{} QUEUED", self.inputs.len())
        };
        c.text(660., queue_y, &queue, 1.25, team);
        if state.peer.is_none() {
            for (speed, x, y) in speed_buttons(c.h) {
                let active = self.speed == speed;
                let label = format!("{}X", speed as u32);
                c.rect(x, y, 46., 28., if active { GOLD } else { 0x203342 });
                c.text(
                    x + 23. - 6.3 * label.len() as f32,
                    y + 9.,
                    &label,
                    1.4,
                    if active { INK } else { PAPER },
                );
            }
        }
        // This column stays clear of electronics, supply and build panels.
        let heat =
            selected.and_then(|id| crate::terminal::thermal_status(world, world.unit(id)?, player));
        if !self.draw_turn_bar(c, state) {
            c.turn_prompt(y, heat.as_deref());
        }
        if self.orbital_menu(state) {
            self.orbital_panel(c, world);
            return;
        }
        if world.tutorial_ed3() && world.landing_zone().is_some() {
            let y = c.h - 50.;
            let queued = self
                .inputs
                .iter()
                .any(|cmd| matches!(cmd, Command::Dispatch { .. }));
            if state.auto || player != Player(1) {
                c.text(
                    24.,
                    y + 13.,
                    "ED TRANSPORT TRAINING   ENTER RUN / PAUSE",
                    1.5,
                    PAPER,
                );
            } else if !world.freight_offered() {
                c.text(
                    24.,
                    y + 13.,
                    "AWAITING LANDING CLEARANCE   ENTER RUN / PAUSE",
                    1.45,
                    PAPER,
                );
            } else if let Some((id, drop, cash)) = world.delivery() {
                c.text(
                    24.,
                    y + 13.,
                    &format!(
                        "DELIVERED BUILDER #{} AT {},{}   {} CR ON MISSION   ENTER RUN / PAUSE",
                        id.get(),
                        drop.x,
                        drop.y,
                        cash
                    ),
                    1.4,
                    PAPER,
                );
            } else if world.freight_sent().is_some() {
                c.text(24., y + 13., "FLIGHT IN PROGRESS", 1.4, PAPER);
            } else {
                c.rect(24., y, 210., 42., 0x172833);
                c.text(
                    36.,
                    y + 13.,
                    if queued { "B   QUEUED" } else { "B   DISPATCH" },
                    1.6,
                    GOLD,
                );
                let help = if queued {
                    "BACKSPACE UNDO   SPACE CONFIRM"
                } else {
                    "SEND ADJACENT BUILDER AND 5000 CR   ENTER RUN / PAUSE"
                };
                c.text(
                    260.,
                    y + 13.,
                    self.notice.as_deref().unwrap_or(help),
                    1.3,
                    PAPER,
                );
            }
            return;
        }
        let selected = selected.and_then(|id| world.unit(id));
        let sale = self.sale_control(state);
        if let Some(control) = &sale {
            control.draw(c);
        }
        if !state.auto
            && selected.is_some_and(|u| u.is_builder() && world.shaft_builder() != Some(u.id()))
        {
            self.build_panel(c, world, state, action, site_power);
            return;
        }
        if (world.builder_skirmish()
            || selected.is_some_and(|u| world.skirmish_producer(u.id()))
            || world.tutorial_ucs()
            || world.conquest()
            || world.ed_campaign()
            || world.lc())
            && !state.auto
            && let Some(producer) =
                selected.filter(|u| u.production().is_some() || world.lc4_lz() == Some(u.id()))
        {
            self.producer_panel(c, world, producer, state.peer.is_none(), sale.as_ref());
            return;
        }
        if self.draw_watch(c, state, &view) || self.draw_command_bar(c, state, &board_hint) {
            return;
        }
        if self.selected.is_empty() && state.game.objective() == Objective::None && !state.auto {
            c.text(
                24.,
                y + 42.,
                "LMB SELECT   DRAG BOX SELECT   SHIFT ADD   I NEXT IDLE   HOME CENTER   F1 HELP",
                1.55,
                PAPER,
            );
            let hint = if self.headings.combat(world, player, view.layer).is_some() {
                "F3 JUMP TO COMBAT   F2 FOLLOW SELECTED VEHICLE   MIDDLE DRAG PAN   WHEEL ZOOM"
            } else {
                "F2 FOLLOW SELECTED VEHICLE   MIDDLE DRAG PAN   WHEEL ZOOM   ENTER RUN / PAUSE"
            };
            let line = self.notice.as_deref().unwrap_or(hint);
            let scale = (1152. / (9. * line.chars().count().max(1) as f32)).min(1.48);
            c.text(
                24.,
                y + 66.,
                line,
                scale,
                if self.notice.is_some() { GOLD } else { MUTED },
            );
            return;
        }
        if service.is_none()
            && let Some(status) = supply_or_sales(world, player, selected)
        {
            let scale = (600. / (9. * status.len() as f32)).min(1.25);
            c.text(24., y + 40., &status, scale, GOLD);
        }
        // ED1 already displays its mine in the goal bar.
        if !world.ed1()
            && let Some(status) = ed1::site_panel(world, player, selected, Building::Mine)
        {
            let scale = (510. / (9. * status.len() as f32)).min(1.25);
            c.text(660., y + 40., &status, scale, GOLD);
        } else if !state.auto && self.advance.is_none() && self.can_attack_move(world, player) {
            c.text(
                660.,
                y + 40.,
                "A ATTACK MOVE   Q PATROL   W HOLD POSITION",
                1.25,
                GOLD,
            );
        }
        // Keep the damage countdown separate from ammunition, mine status
        // and the selected unit's travel progress, which can all coexist.
        if let Some(status) = selected.and_then(|u| crate::terminal::electronics_status(u, player))
        {
            let color = if frozen > 0 { 0xff7964 } else { GOLD };
            c.text(24., y + 71., &status, 1.35, color);
        }
        // A distant stack should not replace the current mission controls.
        let stack_help = selected
            .and_then(|u| world.supply_payload(u.id()))
            .is_none()
            && !stacks.is_empty()
            && view
                .pick(c, world, self.cursor.map(|v| v / c.scale))
                .is_some_and(|p| stacks.contains(&p));
        let mut help = if let Some(mode) = self.advance {
            match mode {
                Advance::AttackMove => {
                    "ATTACK MOVE   RMB DESTINATION   HOLD AND FIRE IN RANGE   A OR ESC CANCEL"
                }
                Advance::Patrol => "PATROL   RMB ENDPOINT   MOVE BACK AND FORTH   Q OR ESC CANCEL",
            }
            .into()
        } else if let Some(guide) = &courier {
            guide.hint(action)
        } else if stack_help
            && armed == 0
            && (group || selected.is_some_and(|u| u.building().is_none()))
            && !state.auto
        {
            "STACK   TOP AIR   BOTTOM GROUND   LMB SELECT   RMB MOVE   S STOP".into()
        } else if stack_help {
            "STACK   TOP AIR   BOTTOM GROUND   LMB SELECT   RMB ATTACK WITH COMPATIBLE WEAPONS"
                .into()
        } else if state.auto {
            "LMB INSPECT   ARROWS PAN   HOME CENTER   +/- ZOOM".into()
        } else if let Objective::Ucs5(goal) = state.game.frame_objective(self.frame_index) {
            ucs5::help(goal, player).into()
        } else if let Objective::Ucs10(goal) = state.game.frame_objective(self.frame_index) {
            ucs10::help(goal, player).into()
        } else if let Objective::Ucs9(goal) = state.game.frame_objective(self.frame_index) {
            ucs9::help(goal, player).into()
        } else if let Objective::Ucs8(goal) = state.game.frame_objective(self.frame_index) {
            ucs8::help(goal, player).into()
        } else if let Objective::Ucs7(goal) = state.game.frame_objective(self.frame_index) {
            ucs7::help(goal, player).into()
        } else if let Objective::Ucs6(goal) = state.game.frame_objective(self.frame_index) {
            ucs6::help(goal, player).into()
        } else if let Objective::Ed10(goal) = state.game.frame_objective(self.frame_index) {
            if !goal.may_order(player) {
                "BRIEFING   ORDERS PAUSED"
            } else if let Some(hint) = ed7::supply_help(world, player, selected) {
                hint
            } else if let Some(hint) = ed1::economy_help(selected) {
                hint
            } else if selected.is_some_and(Unit::is_carrier) && player == Player(1) {
                "RMB MINE TO HAUL   4 NEXT CARRIER   S STOP"
            } else if player == Player(1) {
                "2 ARMY   5 TARGET   CLEAR ALL LC UNITS AND BUILDINGS"
            } else {
                "DEFEND YOUR BASE"
            }
            .into()
        } else if let Objective::Ed9(goal) = state.game.frame_objective(self.frame_index) {
            if !goal.may_order(player) {
                "BRIEFING   ORDERS PAUSED"
            } else if player != Player(1) {
                "LC   DEFEND THE SECTOR"
            } else if let Some(hint) = ed1::economy_help(selected) {
                hint
            } else if goal.enabled()[2] && selected.is_some_and(Unit::is_carrier) {
                "RMB MINE TO HAUL   S STOP   PARK IDLE BESIDE HQ TO CAPTURE"
            } else if goal.enabled()[2] {
                "1 BUILDER   4 CARRIER   PARK IDLE BESIDE HQ TO CAPTURE"
            } else {
                "7 CYCLE RADARS   GUIDE BOTH TO THE MARKER"
            }
            .into()
        } else if let Objective::Ed8(goal) = state.game.frame_objective(self.frame_index) {
            if !goal.may_order(player) {
                "BRIEFING   ORDERS PAUSED"
            } else if player != Player(1) {
                "DEFEND YOUR BASE"
            } else if let Some(hint) = ed1::economy_help(selected) {
                hint
            } else if goal.enabled()[2] {
                "RIGHT CLICK BESIDE EACH CENTER WITH A BUILDER OR CARRIER"
            } else if selected.is_some_and(Unit::is_carrier) {
                "RMB MINE TO HAUL   4 NEXT CARRIER   S STOP"
            } else {
                "6 FACTORY   B PRODUCE   2 ARMY   PROTECT ALL FOUR CENTERS"
            }
            .into()
        } else if let Objective::Ed6(goal) = state.game.frame_objective(self.frame_index) {
            ed6::help(goal, player, selected).into()
        } else if let Objective::Ed7(goal) = state.game.frame_objective(self.frame_index) {
            ed7::help(world, goal, player, selected).into()
        } else if let Objective::Ed5(goal) = state.game.frame_objective(self.frame_index) {
            ed5::help(goal, player, selected).into()
        } else if world.tutorial_ed2() {
            match world.salvage_stage() {
                0 => "SELECT VEHICLES   RIGHT-CLICK RECYCLER (57,28) TO RECYCLE",
                1 => "SELECT EACH BUILDING   X SELL",
                2 => "ION TANK 10   RIGHT-CLICK SOUTH TARGETS   REPAIRER 9 CAPTURES DISABLED",
                _ => "TAIGA 8   RIGHT-CLICK BOTH BUILDINGS NEAR 28,38 TO CAPTURE",
            }
            .into()
        } else if world.tutorial_ed1() {
            if let Some((_, left)) = world.shaft_progress() {
                format!("CONSTRUCTION   {left} TICKS")
            } else if world.passage_aboard() {
                "ABOARD   SELECT TRANSPORT AND RIGHT-CLICK THE FLAG TO DROP".into()
            } else if world.transporter().is_some() {
                "SELECT TRANSPORT   RIGHT-CLICK GRUZ TO PICK UP".into()
            } else if world
                .passage_site()
                .is_none_or(|(l, _)| world.gruz().is_some_and(|u| u.layer() != l))
            {
                "1 FIND GRUZ   E USE GATE   L SWITCH LAYER".into()
            } else {
                "1 FIND GRUZ   RMB MOVE TO MARKER   G BUILD   L SWITCH LAYER".into()
            }
        } else if defense.is_some() && world.tunnels_enabled() {
            tunnels::defense_hint(world, player, selected)
        } else if world.gates().next().is_some() {
            "RMB MOVE   E ENTER NEAREST KNOWN GATE   L SWITCH VIEW   HOME FIND UNIT".into()
        } else if world.ed3() {
            ed3::help(world, player, &self.selected).into()
        } else if world.has_orbit() {
            "2 ARMY   4 TARGET   RMB MOVE OR ATTACK   S STOP".into()
        } else if world.lc9() {
            if player == Player(1) {
                "1 TECHNICIAN   3 ION TANKS   4 GOLAN   RMB ION ATTACK ON HQ ONLY".into()
            } else {
                "1 HQ   2 ARMY   3 SUPPORT   4 GOLAN".into()
            }
        } else if world.lc6() {
            if player == Player(1) {
                "1 RADAR   2 ARMY   3 HQ   4 DROP-OFF   RMB MOVE OR ATTACK".into()
            } else {
                "1 GUARD   2 ARMY   3 SUPPORT   4 TARGET   RMB MOVE OR ATTACK".into()
            }
        } else if world.lc5() {
            if player == Player(1) {
                "1 SCOUT   2 ARMY   3 COLONY   4 TARGET   RMB MOVE OR ATTACK".into()
            } else {
                "1 SUPPORT   2 ARMY   3 COLONY   4 TARGET   RMB MOVE OR ATTACK".into()
            }
        } else if world.lc4() {
            if player == Player(1) {
                "1 HACKER   2 ARMY   3 LANDING ZONE   4 TARGET   RMB ON HQ TO CAPTURE".into()
            } else {
                "1 HQ   2 ARMY   3 SUPPORT   4 TARGET   RMB MOVE OR ATTACK".into()
            }
        } else if world.lc3() {
            if selected.is_some_and(|u| u.building().is_none() && crate::terminal::unarmed(u)) {
                "UNARMED   RMB MOVE   S STOP   3 NEXT SUPPORT   2 ARMY".into()
            } else {
                "1 CYCLE GUNS   2 ARMY   3 SUPPORT   4 TARGET   RMB MOVE OR ATTACK".into()
            }
        } else if world.lc2() {
            if selected.is_some_and(|u| u.building().is_none() && crate::terminal::unarmed(u)) {
                "UNARMED   RMB MOVE   S STOP   5 NEXT SUPPORT   2 ARMY".into()
            } else if player == Player(0) {
                "DESTROY LC BUILDINGS   2 ARMY   3 SUPPORT   4 TARGET   RMB ATTACK".into()
            } else {
                "DESTROY ED BUILDINGS   2 ARMY   3 FACTORY   4 TARGET   5 SUPPORT".into()
            }
        } else if world.lc() && player == Player(0) {
            "2 ARMY   4 ATTACK POINT   RMB MOVE OR ATTACK   S STOP".into()
        } else if world.lc() {
            "3 CYCLE FACTORIES   B ADD DEFENDER   2 ARMY   RMB MOVE OR ATTACK".into()
        } else if world.timed_ed_economy()
            && guide.is_some()
            && let Some(hint) = ed1::economy_help(selected)
        {
            hint.into()
        } else if world.ed4() && guide.is_some() {
            ed4::help(selected).into()
        } else if world.ed2() && guide.is_some() {
            ed2::help(selected).into()
        } else if let Objective::Ed1(goal) = state.game.frame_objective(self.frame_index)
            && guide.is_some()
        {
            ed1::help(world, selected, goal).into()
        } else if guide.is_some() {
            "2 ARMY   4 TARGET   RMB MOVE/ATTACK   S STOP   HOME CENTER".into()
        } else if group && armed == 0 {
            "SHIFT CLICK TOGGLE   RMB MOVE   S STOP   BACKSPACE UNDO".into()
        } else if group {
            "SHIFT CLICK TOGGLE   RMB MOVE/ATTACK   S STOP   BACKSPACE UNDO".into()
        } else if let Some(u) =
            selected.filter(|u| u.player() == player && world.is_airfield(u.id()))
        {
            format!(
                "C COURIER {} CR / {} TICKS   RMB SUPPLY CENTER TO LOAD",
                world.vehicle_cost(u.id()),
                world.vehicle_ticks(u.id())
            )
        } else if let Some(u) =
            selected.filter(|u| u.player() == player && u.production().is_some())
        {
            let product = if u.is_harbor() {
                "SHIP"
            } else if world.ucs7_airfield() == Some(u.id()) {
                "BOMBER"
            } else if u.building() == Some(Building::Base) {
                "CARRIER"
            } else {
                "VEHICLE"
            };
            format!(
                "B {product} {} CR / {} TICKS   LMB SELECT",
                world.vehicle_cost(u.id()),
                world.vehicle_ticks(u.id())
            )
        } else if selected.is_some_and(|u| u.is_aircraft() && crate::terminal::unarmed(u)) {
            "RMB MOVE   S STOP   BLUE ALTITUDE   GOLD LANDED".into()
        } else if selected.is_some_and(Unit::is_aircraft) {
            "RMB MOVE OR ATTACK   S STOP   BLUE ALTITUDE   GOLD LANDED".into()
        } else if world.tutorial_ucs()
            && selected.is_some_and(|u| u.is_carrier() || u.building() == Some(Building::Refinery))
        {
            "4 SELECT HARVESTER   RMB ORE TO COLLECT AND RETURN TO REFINERY".into()
        } else if selected.is_some_and(|u| u.is_carrier()) {
            "RMB MINE TO HAUL TO REFINERY   S STOP   RMB GROUND MOVE".into()
        } else if selected
            .is_some_and(|u| matches!(u.building(), Some(Building::Mine | Building::Refinery)))
        {
            "SELECT CARRIER   RMB MINE   POWER MINE AND REFINERY TO TRANSFER".into()
        } else if let Some(site) =
            selected.filter(|u| u.player() == player && delivery::needs_ammo(u))
        {
            resupply_help(world, site)
        } else if let Some(kind) = selected.and_then(Unit::grid_kind) {
            match kind {
                GridKind::EdPlant => "FIXED GRID   ED PLANTS POWER NEARBY BUILDINGS",
                GridKind::EdSupply | GridKind::UcsSupply => delivery::CENTER_HELP,
                GridKind::UcsPlant => "FIXED GRID   REACTORS BOOST SUPPLY   RELAYS EXTEND REACH",
                GridKind::UcsReactor => "FIXED GRID   REACTOR REQUIRES ITS ORIGINAL PLANT",
                GridKind::UcsRelay => "FIXED GRID   RELAY EXTENDS REACH WHILE CONNECTED",
                GridKind::EdTower => "AUTO FIRE WHEN POWERED   GROUND ONLY   ALT RANGE",
                GridKind::EdHeavy => {
                    "AUTO WHEN POWERED   CENTER GROUND ONLY   FLANKS GROUND + AIR   ALT RANGE"
                }
                GridKind::UcsTower | GridKind::UcsTriple | GridKind::UcsQuad => {
                    "AUTO FIRE WHEN POWERED   GROUND + AIR   ALT RANGE"
                }
            }
            .into()
        } else if selected.is_some_and(|u| u.lc_kind() == Some(0)) {
            "AUTO FIRE WHEN POWERED   GROUND + AIR   ALT RANGE".into()
        } else if selected.is_some_and(Unit::is_supply_center) {
            delivery::CENTER_HELP.into()
        } else if selected.is_some_and(|u| u.lc_kind().is_some()) {
            "FIXED SOLAR GRID   CONTROLLERS LINK PANELS AND BATTERIES".into()
        } else if selected.is_some_and(|u| u.building() == Some(Building::Tower)) {
            "AUTO FIRE   SHARED GROUND + AIR GUN   ALT RANGE".into()
        } else if selected.is_some_and(|u| u.building().is_some()) {
            "LMB SELECT   DRAG VEHICLES   ARROWS PAN   +/- ZOOM".into()
        } else if selected.is_some_and(crate::terminal::unarmed) {
            if selected.is_some_and(Unit::is_ship) || construction_grid(world, player) {
                "RMB MOVE   S STOP".into()
            } else {
                "RMB MOVE/HARVEST   S STOP".into()
            }
        } else if selected.is_some_and(Unit::is_ship) {
            "RMB MOVE ON WATER OR ATTACK   S STOP   ARROWS PAN   +/- ZOOM".into()
        } else if construction_grid(world, player) {
            "LMB CLICK/DRAG   SHIFT TOGGLE   RMB MOVE/ATTACK   S STOP   ARROWS PAN   +/- ZOOM"
                .into()
        } else {
            "LMB CLICK/DRAG   SHIFT TOGGLE   RMB MOVE/ATTACK/HARVEST   S STOP   ARROWS PAN   +/- ZOOM".into()
        };
        if courier.is_none()
            && view.layer == Layer::Surface
            && self.placing.is_none()
            && world
                .units()
                .any(|u| u.player() == player && builders::air_defense(world, u))
        {
            help.push_str("   8 NEXT AA");
        }
        if courier.is_some() && !state.auto {
            help.push_str("   SHIFT+RMB EXACT TILE   S STOP   9 NEXT AIRCRAFT");
        } else if !state.auto && self.placing.is_none() && self.orbital.is_none() {
            if self.advance.is_none() && state.game.objective() == crate::Objective::None {
                help.push_str("   I NEXT IDLE");
            }
            if self.advance.is_none()
                && self.selected.iter().any(|&id| {
                    world.unit(id).is_some_and(|u| u.player() == player) && world.can_waypoint(id)
                })
            {
                help.push_str("   CTRL+RMB APPEND WAYPOINT");
            }
            if (world.ed7() || world.ed10()) && player == Player(1) {
                if world
                    .units()
                    .any(|u| world.supply_payload(u.id()).is_some())
                {
                    help.push_str("   9 NEXT COURIER");
                } else {
                    help.push_str("   3 BASE   C NEW COURIER");
                }
            } else if selected.is_some_and(|u| builders::pilotable(world, u)) {
                help.push_str("   SHIFT+RMB MOVE   9 NEXT AIRCRAFT");
            } else if world
                .units()
                .any(|u| u.player() == player && builders::pilotable(world, u))
            {
                help.push_str("   9 NEXT AIRCRAFT");
            }
        }
        help.push_str("   ENTER RUN/PAUSE");
        if state.peer.is_none() {
            help.push_str("   ");
            help.push_str(self.speed.tab_hint());
            if defense.is_some() || guide.is_some() || state.auto {
                help.push_str(if self.speed == Speed::Turbo {
                    "   SHIFT+TAB 1X"
                } else {
                    "   SHIFT+TAB 64X"
                });
            }
        }
        let line = self.notice.as_deref().unwrap_or(&help);
        let help_width = if sale.is_some() { 874. } else { 1150. };
        c.text(
            24.,
            y + 55.,
            line,
            (help_width / (9. * line.len() as f32)).min(1.32),
            if self.notice.is_some() || self.placing.is_some() || self.advance.is_some() {
                GOLD
            } else {
                MUTED
            },
        );
    }
}

pub(super) fn building_name(building: Building) -> &'static str {
    match building {
        Building::PowerPlant => "POWER PLANT",
        Building::Factory => "FACTORY",
        Building::LandingZone => "LANDING PAD",
        Building::Harbor => "HARBOR",
        Building::Tower => "SMALL TOWER",
        Building::Base => "BASE",
        Building::Mine => "MINE",
        Building::Refinery => "REFINERY",
    }
}

// Switching the replay viewer or reviewing an earlier turn must use the
// product from the displayed tick, even if every owner now uses one design.
#[derive(Clone, Copy, PartialEq, Eq, PartialOrd, Ord)]
pub(super) enum FactoryLabel {
    Owner(u8),
    Product(bool),
}

impl FactoryLabel {
    pub(super) fn current(world: &World, player: Player) -> Self {
        world
            .factory_choice(player)
            .map_or(Self::Owner(player.0), Self::Product)
    }
}

pub(super) fn factory_keys(
    data: &crate::Archive,
    state: &crate::Match,
) -> Option<BTreeMap<FactoryLabel, String>> {
    use super::models::Models;
    use FactoryLabel::{Owner, Product};
    let world = state.game.world();
    let Some(race) = world.factory_race() else {
        let mut placements = world
            .players()
            .filter_map(|p| Some((p, world.placed_design(p)?)))
            .peekable();
        placements.peek()?;
        let params = data.parameters().ok()?;
        // PAR group numbers are local to each release. Check the catalog
        // against the saved product before displaying its component names.
        return Some(
            placements
                .filter_map(|(owner, ids)| {
                    let factory = world
                        .units()
                        .find(|u| {
                            u.player() == owner && u.is_factory() && !world.is_airfield(u.id())
                        })?
                        .id();
                    let profile = world.factory_profile(owner, factory)?;
                    let faction = world.placed_faction(owner)?;
                    let dual = world.placed_aa(owner)?;
                    let design = params.installed_ground_designs(ids).ok()?.find(|d| {
                        d.race == faction
                            && d.can_attack_air() == dual
                            && d.factory_profile() == profile
                            && d.price() == world.vehicle_cost(factory)
                            && d.ticks() == world.vehicle_ticks(factory)
                    })?;
                    Some((
                        Owner(owner.0),
                        format!("{} + {}", design.hull, design.weapon),
                    ))
                })
                .collect(),
        );
    };
    let params = data.parameters().ok()?;
    let label = |key| {
        let (hull, gun) = match race {
            1 => super::models::ucs_product(&params, world),
            2 => {
                let design = match key {
                    Product(alternate) => Models::builder_product(&params, world, alternate),
                    Owner(slot) if world.builder_skirmish() => {
                        Models::builder_vehicle(&params, world, Player(slot))
                    }
                    Owner(_) => super::models::ed_product(&params, world),
                }
                .ok()?;
                let mut key = design.hull;
                for part in design.parts.into_iter().flatten() {
                    key.push_str(" + ");
                    key.push_str(&part);
                }
                return Some(key);
            }
            3 => super::models::lc_product(&params, world),
            _ => return None,
        }
        .ok()?;
        Some(format!("{hull} + {gun}"))
    };
    let entry = |key| Some((key, label(key)?));
    Some(if world.factory_slots() != 0 {
        [Product(false), Product(true)]
            .into_iter()
            .filter_map(entry)
            .collect()
    } else if world.builder_skirmish() {
        world.players().filter_map(|p| entry(Owner(p.0))).collect()
    } else {
        BTreeMap::from([entry(Owner(1))?])
    })
}

#[cfg(test)]
pub(super) fn factory_key(data: &crate::Archive, state: &crate::Match) -> Option<String> {
    factory_keys(data, state)?.remove(&FactoryLabel::current(state.game.world(), state.player))
}

fn ground_magazine(world: &World, owner: Player, line: &mut String) {
    if let Some(rounds) = world.placed_capacity(owner) {
        let kind = if world.placed_aa(owner) == Some(true) {
            "SHARED"
        } else {
            "GROUND"
        };
        line.push_str(&format!("   {kind} AMMO {rounds}"));
    }
}

fn factory_line(world: &World, viewer: Player, id: UnitId, key: &str) -> Option<String> {
    let unit = world.unit(id)?;
    if unit.player() != viewer || !unit.is_factory() {
        return None;
    }
    let courier = world.is_airfield(id) || world.courier_queued(id);
    if !courier
        && (key.is_empty()
            || world.placed_design(viewer).is_none()
                && (world.factory_race().is_none()
                    || !world.builder_skirmish() && viewer != Player(1)))
    {
        return None;
    }
    let (queued, left) = unit.production()?;
    let key = if courier { "COURIER" } else { key };
    let (cost, ticks) = if courier {
        world.courier_terms(id)?
    } else if world.builder_skirmish() {
        world.factory_terms_for(viewer)?
    } else {
        (world.vehicle_cost(id), world.vehicle_ticks(id))
    };
    let mut line = if queued == 0 {
        format!("{key}   {cost} CR   {ticks} TICKS")
    } else {
        format!(
            "{key}   {cost} CR   {}/{ticks} TICKS",
            ticks.saturating_sub(left)
        )
    };
    if !courier {
        ground_magazine(world, viewer, &mut line);
    }
    Some(line)
}

fn shipment(world: &World, player: Player, done: bool) -> Option<String> {
    if world.ed4() {
        return ed4::shipment(
            player,
            world.ed4_cargo(),
            world.ed4_in_transit(),
            world.ed4_carriers(),
            world.ed4_carriers_in_transit(),
            done,
        );
    }
    if !world.ucs7() {
        return crate::terminal::pad_status(world, player, done);
    }
    let pending = world.ucs7_in_transit();
    let mut status = ed4::shipment(player, world.ucs7_cargo(), pending, 0, 0, done)?;
    if pending != 0 && !done {
        if let Some(pad) = world.ucs7_pad().and_then(|id| world.unit(id)) {
            let at = pad.pos();
            status.push_str(&format!("   PAD {},{}", at.x, at.y));
        } else {
            status.push_str("   PAD LOST");
        }
    }
    Some(status)
}

// ED7 and ED10 use this space for both ammunition and refinery activity.
fn supply_or_sales(world: &World, viewer: Player, selected: Option<&Unit>) -> Option<String> {
    selected
        .and_then(|u| crate::terminal::supply_status(world, u, viewer))
        .or_else(|| ed1::site_panel(world, viewer, selected, Building::Refinery))
}

fn team_result(world: &World, viewer: Player) -> Option<String> {
    let winner = world.winning_team()?;
    Some(if world.team(viewer) == Some(winner) {
        format!("TEAM {winner} VICTORY")
    } else {
        format!("DEFEAT  TEAM {winner} WON")
    })
}

fn selected_text(w: &World, selected: Option<UnitId>, order: Option<Command>) -> String {
    let Some(u) = selected.and_then(|id| w.unit(id)) else {
        return "NO SELECTION".into();
    };
    let kind = if w.lc9_hq() == Some(u.id()) {
        "GOLAN HQ".into()
    } else if w.lc4_hq() == Some(u.id()) || w.lc6_hq() == Some(u.id()) {
        "HEADQUARTERS".into()
    } else if w.lc4_lz() == Some(u.id()) {
        match w.lc4_requisition() {
            Some(0) => "LANDING ZONE   EXIT BLOCKED".into(),
            Some(left) => format!("LANDING ZONE   HACKER IN {left} TICKS"),
            None => "LANDING ZONE".into(),
        }
    } else if u.building() == Some(Building::LandingZone) {
        "LANDING PAD".into()
    } else if w.landing_zone() == Some(u.id()) || w.ucs7_pad() == Some(u.id()) {
        "LANDING ZONE".into()
    } else if let Some((_, _, left)) = u.construction()
        && w.tutorial_ed3()
    {
        format!("BUILDING LANDING ZONE  {left} TICKS")
    } else if let Some((building, _, left)) = u.construction() {
        format!("BUILDING {}  {left} TICKS LEFT", building_name(building))
    } else if let Some((queue, left)) = u.production() {
        let name = if w.is_airfield(u.id()) {
            if w.courier_queued(u.id()) {
                "AIRFIELD  COURIER"
            } else {
                "AIRFIELD"
            }
        } else if w.courier_queued(u.id()) && u.is_factory() {
            "FACTORY  COURIER"
        } else if w.courier_queued(u.id()) {
            "BASE  COURIER"
        } else if u.is_harbor() {
            "HARBOR"
        } else if w.ucs7_airfield() == Some(u.id()) {
            "AIRFIELD"
        } else if u.building() == Some(Building::Base) {
            "BASE"
        } else {
            "FACTORY"
        };
        if !w.can_switch_power(u.id()) && !w.powered(u.id()) {
            format!("{name}  NO POWER  {queue} QUEUED")
        } else if queue == 0 {
            format!("{name}  IDLE")
        } else if left == 0 {
            format!("{name}  EXIT BLOCKED  {queue} QUEUED")
        } else {
            format!("{name}  {queue} QUEUED  {left} TICKS")
        }
    } else if w.tutorial_ed2() {
        let role = match u.id().get() {
            1 => "POWER PLANT",
            2 => "RECYCLER",
            8 => "TAIGA",
            9 => "REPAIRER",
            10 => "ION TANK",
            3..=5 => "RECYCLE VEHICLE",
            _ => "CAPTURED",
        };
        let elapsed = w.salvage_work(u.id());
        if elapsed == 0 {
            role.into()
        } else {
            format!("{role}   ACTIVE {elapsed} TICKS")
        }
    } else if let Some((stored, capacity)) = u.battery() {
        let usage = if u.discharging() { "  DISCHARGING" } else { "" };
        format!("BATTERY  {stored}/{capacity}{usage}")
    } else if let Some(kind) = u.grid_kind() {
        crate::terminal::grid_site_name(kind).into()
    } else if let Some(kind) = u.lc_kind() {
        let name = crate::terminal::lc_site_name(kind);
        if w.can_switch_power(u.id()) {
            name.into()
        } else if w.powered(u.id()) {
            format!("{name}  POWERED")
        } else {
            format!("{name}  OFFLINE")
        }
    } else if u.is_outpost() {
        if w.ed4() && u.player() == Player(1) {
            "LANDING ZONE"
        } else if w.ed5_hq().is_some_and(|hq| hq.contains(&u.id())) {
            "HEADQUARTERS"
        } else if w.ed3_allied(u) {
            if w.disabled(u) {
                "ALLY DISABLED"
            } else {
                "ALLY ONLINE"
            }
        } else if w.disabled(u) {
            "OUTPOST DISABLED"
        } else if u.is_dormant() {
            "DORMANT OUTPOST"
        } else {
            "OUTPOST"
        }
        .into()
    } else if let Some(building) = u.building() {
        let name = building_name(building);
        if building == Building::PowerPlant {
            name.into()
        } else if building == Building::Tower && !w.can_switch_power(u.id()) {
            format!("{name}  AUTO FIRE")
        } else if building == Building::Mine
            && let Some((_, ore @ 1..)) = w.ed_mining_at(u.id())
        {
            // The last load is already out of the ground during the lift.
            // A finished load remains available after the grid goes down.
            format!("MINE  {ore} ORE IN STORAGE")
        } else if !w.can_switch_power(u.id()) && !w.powered(u.id()) {
            format!("{name}  NO POWER")
        } else if building == Building::Mine {
            if let Some(at) = w.preview_mine_deposit(u.player(), u.pos()) {
                format!("MINE  ORE AT {},{}", at.x, at.y)
            } else {
                "MINE  NO ORE IN SIGHT".into()
            }
        } else if w.can_switch_power(u.id()) {
            name.into()
        } else {
            format!("{name}  POWERED")
        }
    } else {
        let task = match order {
            Some(Command::Attack { .. }) if w.lc4_hacker() == Some(u.id()) => {
                format!("CAPTURING HQ  {}/200", w.lc4_work())
            }
            Some(Command::Attack { target, .. }) => format!("ATTACK #{}", target.get()),
            Some(Command::Move { to, .. }) => format!("MOVE {},{}", to.x, to.y),
            Some(Command::AttackMove { to, .. }) if u.pos() == to => "HOLD AND ATTACK".into(),
            Some(Command::AttackMove { to, .. }) => format!("ATTACK MOVE {},{}", to.x, to.y),
            Some(Command::Patrol { to, .. }) => format!("PATROL TO {},{}", to.x, to.y),
            Some(Command::Enter { to, .. }) => format!("ENTER {},{}", to.x, to.y),
            Some(Command::Shaft { at, .. }) => format!("SHAFT {},{} QUEUED", at.x, at.y),
            Some(Command::Construct { building, .. }) => {
                format!("{} QUEUED", building_name(building))
            }
            Some(Command::Harvest { .. }) if u.is_carrier() => {
                if u.cargo() > 0 {
                    "TO REFINERY".into()
                } else {
                    if w.tutorial_ucs() {
                        "TO ORE".into()
                    } else {
                        "TO MINE".into()
                    }
                }
            }
            Some(Command::Harvest { .. }) if u.cargo() > 0 => "RETURNING".into(),
            Some(Command::Harvest { at, .. }) if !w.visible(u.player(), at) => "HARVEST".into(),
            Some(Command::Harvest { at, .. }) => format!("HARVEST {} ORE", w.resources(at)),
            Some(Command::Stop { .. }) => "STOP".into(),
            _ => "IDLE".into(),
        };
        if w.shaft_builder() == Some(u.id())
            && let Some((at, left)) = w.shaft_progress()
        {
            format!("SHAFT {},{}   {left} TICKS LEFT", at.x, at.y)
        } else if w.repairer(u) {
            format!("REPAIRER  {task}")
        } else if w.ucs8_heroes()[0] == Some(u.id()) || w.ucs9_commander() == Some(u.id()) {
            format!("COMMANDER  {task}")
        } else if w.ucs8() && w.ucs8_heroes()[1] == Some(u.id()) {
            format!("FANG  {task}")
        } else if w.lc10_scripted(u.id()) {
            "ALLIED ED   SCRIPTED".into()
        } else if w.lc9_tech() == Some(u.id()) {
            format!("TECHNICIAN  {task}")
        } else if w.lc6_target() == Some(u.id()) {
            format!("UNARMED RADAR VEHICLE  {task}")
        } else if w.lc4_hacker() == Some(u.id()) {
            format!("HACKER  {task}")
        } else if w.lc4_arrival(u) == Some(0) {
            "SCRIPTED BOMBER".into()
        } else if w.ucs6_arrival(u) == Some(0) {
            format!("CONVOY TRUCK  {task}")
        } else if w.ed9() && w.ed9_radars().contains(&Some(u.id())) {
            format!("RADAR  {task}")
        } else if w.truck(u) || w.ed6_arrival(u) == Some(3) {
            format!("TRUCK  {task}")
        } else if w.ed3_arrival(u) == Some(1) || u.is_builder() {
            format!("BUILDER  {task}")
        } else if u.is_carrier() {
            format!(
                "{} {}/{}  {task}",
                if w.tutorial_ucs() {
                    "HARVESTER"
                } else {
                    "CARRIER"
                },
                u.cargo(),
                w.cargo_capacity()
            )
        } else if u.is_ship() {
            format!("SHIP  {task}")
        } else if w.placed_courier(u.id()) {
            let phase = crate::terminal::flight_status(u).unwrap_or_default();
            if order.is_none() && w.courier_service(u.id()).is_some() {
                format!("COURIER  {phase}")
            } else {
                format!("COURIER  {phase}  {task}")
            }
        } else if let Some(phase) = crate::terminal::flight_status(u) {
            format!("{phase}  {task}")
        } else if (u.ion_weapon() || u.anti_air_damage().is_some()) && u.cargo() == 0 {
            task
        } else if crate::terminal::unarmed(u) {
            if u.cargo() > 0 {
                format!(
                    "UNARMED  CARGO {}/{}  {task}",
                    u.cargo(),
                    w.cargo_capacity()
                )
            } else {
                format!("UNARMED  {task}")
            }
        } else if u.shield().is_some() && u.cargo() == 0 {
            task
        } else if w.lc2() || w.lc_outposts() || w.ed3() || construction_grid(w, u.player()) {
            format!("VEHICLE  {task}")
        } else {
            format!("CARGO {}/{}  {task}", u.cargo(), w.cargo_capacity())
        }
    };
    let mut details = format!("#{}  HULL {}/{}", u.id().get(), u.hp(), u.max_hp());
    if let Some((charge, max)) = u.shield() {
        details.push_str(&format!("  SHIELD {charge}/{max}"));
        if let ticks @ 1.. = u.shield_timer() {
            details.push_str(&format!(" +1 IN {ticks}T"));
        }
    }
    if let Some((rounds, capacity)) = u.ammo().filter(|_| u.placed_ammo().is_none()) {
        details.push_str(&format!("  AMMO {rounds}/{capacity}"));
        if let ticks @ 1.. = u.ammo_timer() {
            details.push_str(&format!(" +1 IN {ticks}T"));
        }
    }
    if u.ion_weapon() {
        details.push_str("  ");
        details.push_str(crate::terminal::ION_GUN);
    }
    if let Some(weapons) = crate::terminal::weapon_label(u) {
        details.push_str(&format!("  {weapons}"));
    }
    format!("{details}  {kind}")
}

#[cfg(test)]
mod tests {
    use super::*;
    use moon2510::land::Land;

    #[test]
    fn compact_travel_keeps_weapon_timers_and_step_within_fifty_columns() {
        assert_eq!(
            compact_travel(false, Some((3, 6, 13)), 7, 4, 5, [0, 8, 11]),
            "AA 3/6 +1 IN 13T R7T G4T AIM5T STEP0T S8 D11"
        );
        let max = compact_travel(true, Some((65534, 65535, 65535)), 255, 255, 255, [65535; 3]);
        assert_eq!(max, "AUTO AA 65534/65535 R255T G255T AIM255T STEP65535T");
        assert_eq!(max.len(), TRAVEL_COLUMNS);
        assert!(max.len() * 9 <= 455);
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_mobile_ammo_stays_private_and_fits_the_travel_row() -> crate::Result<()> {
        let (world, products) = crate::terminal::armed_products()?;
        for (id, expected) in products.into_iter().zip([
            "SHARED AMMO 100/100",
            "GROUND AMMO 60/60",
            "SHARED AMMO 100/100",
        ]) {
            let unit = world.unit(id).unwrap();
            assert!(!delivery::needs_ammo(unit));
            for viewer in world.players() {
                for ticks in [
                    [0, world.step_ticks(unit), world.diagonal_ticks(unit)],
                    [u16::MAX; 3],
                ] {
                    let line = travel_label(unit, viewer, ticks);
                    assert!(line.len() <= TRAVEL_COLUMNS, "{line}");
                    assert!(line.contains("STEP"), "{line}");
                    if viewer == unit.player() {
                        assert!(line.starts_with(expected), "{line}");
                        assert_eq!(line.matches("AMMO").count(), 1);
                    } else {
                        assert!(!line.contains("AMMO"), "{line}");
                    }
                }
            }
        }
        Ok(())
    }

    #[test]
    fn rank_label_fits_between_movement_and_speed_controls() {
        for label in ["R1 KILLS 1", "R8 KILLS 65535"] {
            let mut c = Canvas::new(1200, 740);
            let y = c.h - BOTTOM;
            c.rank_label(y, label);
            assert!(!c.vertices.is_empty());
            assert!(c.vertices.iter().all(|v| {
                let x = (v.pos[0] + 1.) * c.w / 2.;
                let row = (1. - v.pos[1]) * c.h / 2. - y;
                (624.0..786.).contains(&x) && (24.0..39.).contains(&row)
            }));
        }
    }

    #[test]
    fn selected_rank_follows_the_visible_tick_and_viewer() -> crate::Result<()> {
        let mut state = crate::display::tests::client().state.unwrap();
        let (game, id) = crate::terminal::promoted_tank()?;
        state.game = game;
        let mut app = crate::display::App::new(state);
        let mut expected = Canvas::new(1200, 740);
        expected.text(660., expected.h - BOTTOM + 25., "R1 KILLS 1", 1.25, GOLD);
        let mut seen = false;
        for viewer in [Player(0), Player(1), Player(2)] {
            app.state.as_mut().unwrap().player = viewer;
            for index in 0..moon2510::session::TICKS_PER_TURN {
                app.show_frame(index);
                app.selected = [id].into();
                let state = app.state.as_ref().unwrap();
                let unit = app.visible_world(state).unit(id).unwrap();
                let mut frame = Canvas::new(1200, 740);
                app.frame(&mut frame, state);
                let present = frame.vertices.windows(expected.vertices.len()).any(|row| {
                    row.iter()
                        .zip(&expected.vertices)
                        .all(|(a, b)| a.pos == b.pos && a.color == b.color)
                });
                assert_eq!(
                    present,
                    viewer == unit.player() && unit.rank() > 0,
                    "{viewer:?} {index}"
                );
                seen |= present;
            }
        }
        assert!(seen);
        Ok(())
    }

    #[test]
    fn only_the_owner_sees_self_repair_and_linked_guns_in_selected_hull_stats() -> crate::Result<()>
    {
        let mut state = crate::display::tests::client().state.unwrap();
        state.game = crate::terminal::repair_fleet()?;
        state.player = Player(0);
        let id = state
            .game
            .world()
            .unit_at(Pos { x: 12, y: 7 })
            .unwrap()
            .id();
        let mut app = crate::display::App::new(state);
        app.selected = [id].into();
        // Keep the same selection while changing between owner, ally and enemy.
        for viewer in [Player(0), Player(1), Player(2)] {
            app.state.as_mut().unwrap().player = viewer;
            let state = app.state.as_ref().unwrap();
            let world = app.visible_world(state);
            let mut frame = Canvas::new(1200, 740);
            app.frame(&mut frame, state);
            let (text, offset) = if viewer == Player(0) {
                let stats = selected_text(world, Some(id), None);
                (format!("{stats}  REPAIR +3/16T  3 LINKED GUNS"), 8.)
            } else {
                ("NO SELECTION".into(), 19.)
            };
            let mut expected = Canvas::new(1200, 740);
            let scale = (600. / (9. * text.len() as f32)).min(1.65);
            expected.text(24., frame.h - BOTTOM + offset, &text, scale, PAPER);
            assert!(
                frame.vertices.windows(expected.vertices.len()).any(|row| {
                    row.iter()
                        .zip(&expected.vertices)
                        .all(|(a, b)| a.pos == b.pos && a.color == b.color)
                }),
                "{viewer:?} expected {text}"
            );
        }
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_placed_towers_have_automatic_fire_without_builder_controls() -> crate::Result<()> {
        let mut state = crate::display::tests::client().state.unwrap();
        state.game = crate::terminal::placed_towers()?;
        let tower = state
            .game
            .world()
            .units()
            .find(|u| u.building() == Some(Building::Tower))
            .unwrap();
        state.player = tower.player();
        let id = tower.id();
        let mut app = crate::display::App::new(state);
        app.selected = [id].into();
        let state = app.state.as_ref().unwrap();
        let world = app.visible_world(state);
        assert_eq!(world.units().count(), 443);
        assert_eq!(build_key(world, KeyCode::KeyK), None);
        assert!(app.power_switch(state).is_none());
        assert!(app.sale_control(state).is_none());
        let details = selected_text(world, Some(id), None);
        assert!(
            details.contains("SMALL TOWER  AUTO FIRE") && !details.contains("POWER"),
            "{details}"
        );
        assert!(details.contains("DUAL  AIR"), "{details}");
        Ok(())
    }

    #[test]
    fn firing_ship_travel_has_full_pixels_and_keeps_reload_private() -> crate::Result<()> {
        let mut world = crate::terminal::ship_fixture()?.world().clone();
        let [unit, target] = [12, 19].map(|x| world.unit_at(Pos { x, y: 7 }).unwrap().id());
        world.issue(Player(0), Command::Attack { unit, target })?;
        for _ in 0..100 {
            world.step()?;
            let ship = world.unit(unit).unwrap();
            if ship.anti_air_reload().unwrap_or(0) == 0 || ship.fire_check_ticks() == 0 {
                continue;
            }
            let ticks = [
                ship.travel_progress(),
                world.step_ticks(ship),
                world.diagonal_ticks(ship),
            ];
            let info = travel_label(ship, Player(0), ticks);
            assert!(info.len() <= TRAVEL_COLUMNS);
            for label in ["AA", "AIM", "STEP"] {
                assert!(info.contains(label), "{info}");
            }
            assert_eq!(
                travel_label(ship, Player(1), ticks),
                "STEP 0T   STRAIGHT 8T   DIAGONAL 11T"
            );
            let mut c = Canvas::new(1200, 740);
            c.travel(10., &world, ship, Player(0));
            let px = |x: f32| (x + 1.) * c.w * 0.5;
            let mut glyphs = 0;
            for rect in c.vertices.as_chunks::<6>().0 {
                let left = px(rect[0].pos[0]);
                let right = px(rect[1].pos[0]);
                if left < 489. {
                    assert!(right <= 479. && right - left >= 0.999);
                    glyphs += 1;
                }
            }
            assert!(glyphs > 0);
            return Ok(());
        }
        panic!("ship never reloaded while aiming");
    }

    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_builder_meshes_and_factory_labels_follow_each_slot_on_restore() -> crate::Result<()>
    {
        use crate::display::models::Models;
        use moon2510::research::{Mode, Queue};
        use moon2510::session::TICKS_PER_TURN;
        use moon2510::turns::{Host, MachineId, OrderNo, OrderSource};

        let wd = std::path::PathBuf::from(std::env::var("MOON_WD")?);
        let data = crate::Archive::open(&wd)?;
        let params = data.parameters()?;
        let (mission, land) = data.mission("Every Army")?;
        let opening = moon2510::skirmish::installed_builders(land, &mission, &params, 2, 12)?;
        let default = params.ed_vehicle_design(false)?;
        let terms = opening.world().factory_terms_for(Player(1)).unwrap();
        let queue = Queue::new(2, Mode::Skirmish)?;
        let chosen = params
            .ground_designs(&queue)?
            .filter(|d| !params.is_builder_default(d).unwrap())
            .min_by_key(|d| {
                (
                    (d.price(), d.ticks()) == terms,
                    d.hull.eq_ignore_ascii_case(default.0),
                    d.price(),
                )
            })
            .expect("alternative ED design");
        let expected = [
            (
                (chosen.hull, chosen.weapon),
                (chosen.price(), chosen.ticks()),
            ),
            (default, terms),
        ];

        // Load the catalog before any vehicle exists. Only P0 gets the override.
        let mut state = crate::display::tests::client().state.unwrap();
        state.game = opening.with_builder_design_slots(&params, chosen.ids, 0b01)?;
        let initial = Models::builders(&data, &state.game)?;
        let mut host = Host::new(2)?;
        let mut sources = [0, 1].map(|slot| OrderSource::new(MachineId(slot), OrderNo(0)).unwrap());
        for building in [Building::PowerPlant, Building::Factory] {
            let w = state.game.world();
            for (slot, source) in sources.iter_mut().enumerate() {
                let unit = w
                    .units()
                    .find(|u| u.player() == Player(slot as u8) && u.is_builder())
                    .unwrap()
                    .id();
                let at = crate::terminal::build_sites(w, unit, building)[0];
                host.submit(source.issue(Command::Construct { unit, at, building })?)?;
            }
            let ticks = w.construction_ticks(building).unwrap();
            for _ in (0..ticks).step_by(TICKS_PER_TURN) {
                state.game.advance(host.seal()?)?;
            }
        }
        let factories = [Player(0), Player(1)].map(|player| {
            state
                .game
                .world()
                .units()
                .find(|u| u.player() == player && u.is_factory())
                .unwrap()
                .id()
        });
        let labels = |state: &mut crate::Match| {
            let keys = factory_keys(&data, state).unwrap();
            let mut planner = crate::display::tests::client();
            for (slot, &((hull, gun), (cost, ticks))) in expected.iter().enumerate() {
                state.player = Player(slot as u8);
                let key = keys[&FactoryLabel::current(state.game.world(), state.player)].clone();
                assert_eq!(key, format!("{hull} + {gun}"));
                let world = state.game.world();
                assert_eq!(
                    factory_line(world, state.player, factories[slot], &key),
                    Some(format!("{key}   {cost} CR   {ticks} TICKS"))
                );
                assert!(factory_line(world, state.player, factories[1 - slot], &key).is_none());
                let unit = factories[slot];
                planner.inputs = vec![Command::Produce { unit }];
                assert_eq!(
                    planner.planned_queue_line(world, state.player, unit, Some(&key)),
                    Some(format!("{key}   PLAN START 0/{ticks} TICKS"))
                );
            }
        };
        labels(&mut state);
        for (source, unit) in sources.iter_mut().zip(factories) {
            host.submit(source.issue(Command::Produce { unit })?)?;
        }
        for _ in (0..chosen.ticks().max(terms.1)).step_by(TICKS_PER_TURN) {
            state.game.advance(host.seal()?)?;
        }

        // Rebuild from the checkpoint, including the product already on the map.
        let world = state.game.world();
        state.game = crate::Session::restore(world.land().clone(), &state.game.save())?;
        labels(&mut state);
        let mut app = crate::display::App::new(state);
        let state = app.state.as_ref().unwrap();
        app.model = Some(std::sync::Arc::new(Models::builders(&data, &state.game)?));
        let restored = app.model.as_ref().unwrap();
        let world = state.game.world();
        for (slot, &((hull, gun), _)) in expected.iter().enumerate() {
            let player = Player(slot as u8);
            let vehicle = world
                .units()
                .find(|u| u.player() == player && u.weapon_damage().is_some())
                .unwrap();
            let look = Models::builder_vehicle(&params, world, player)?;
            assert_eq!(
                (look.hull.as_str(), look.parts[0].as_deref()),
                (hull, Some(gun))
            );
            let before = initial.resolve(vehicle, world).unwrap();
            let after = restored.resolve(vehicle, world).unwrap();
            assert!(!restored.meshes[after].vertices.is_empty());
            assert!(initial.meshes[before].vertices == restored.meshes[after].vertices);
            let p = vehicle.pos();
            app.camera.focus = [f32::from(p.x) + 0.5, f32::from(p.y) + 0.5];
            let mut canvas = Canvas::new(1280, 768);
            app.frame(&mut canvas, state);
            assert!(canvas.placements.instances.contains_key(&after));
            app.symbols_only = true;
            let mut symbols = Canvas::new(1280, 768);
            app.frame(&mut symbols, state);
            assert!(symbols.placements.instances.is_empty());
            app.symbols_only = false;
            let mut again = Canvas::new(1280, 768);
            app.frame(&mut again, state);
            assert_eq!(canvas.placements.instances, again.placements.instances);
        }
        Ok(())
    }

    #[test]
    fn team_victory_includes_players_other_than_the_representative() -> crate::Result<()> {
        let mut world = World::new(Land::flat(16, 16)?, 12);
        world.spawn(Player(0), Pos { x: 1, y: 3 })?;
        let unit = world.spawn(Player(1), Pos { x: 8, y: 3 })?;
        let target = world.spawn(Player(2), Pos { x: 9, y: 3 })?;
        let game = crate::Session::new(world, 3)?.with_teams(&[15, 15, 0])?;
        let mut w = game.world().clone();
        assert!(team_result(&w, Player(0)).is_none());
        w.issue(Player(1), Command::Attack { unit, target })?;
        for _ in 0..32 {
            w.step()?;
        }
        for viewer in [Player(0), Player(1)] {
            assert_eq!(team_result(&w, viewer).as_deref(), Some("TEAM 15 VICTORY"));
        }
        assert_eq!(
            team_result(&w, Player(2)).as_deref(),
            Some("DEFEAT  TEAM 15 WON")
        );
        Ok(())
    }

    #[test]
    fn team_status_and_markers_follow_the_viewer() -> crate::Result<()> {
        let game = crate::terminal::team_fixture()?;
        let w = game.world();
        let p = Player(0);
        assert!(crate::display::light::resources(w, p).contains("TEAM 15  + ALLY"));
        let mut c = Canvas::new(800, 500);
        let view = Camera::new(w, p).view(&c, w);
        c.rect(0., 0., 1., 1., art::ALLY);
        let ally = c.vertices[0].color;
        for u in w.visible_units(p) {
            c.vertices.clear();
            art::unit(
                &mut c,
                w,
                u,
                p,
                view.unit_symbol(u),
                art::UnitStyle::default(),
            );
            assert_eq!(
                c.vertices.iter().any(|v| v.color == ally),
                u.player() == Player(1)
            );
        }
        c.vertices.clear();
        let minimap = Minimap::new(&c, w.land());
        minimap.draw(&mut c, w, p, &view, &view.stacks(w, p), &BTreeSet::new());
        assert_eq!(c.vertices.iter().filter(|v| v.color == ally).count(), 6);
        Ok(())
    }

    #[test]
    fn tunnel_models_keep_ambient_light_without_surface_shadows() -> crate::Result<()> {
        use crate::display::{App, light::Light, models::Models, tests::client};
        let mut state = client().state.unwrap();
        state.game = crate::Session::new(crate::terminal::tunnel_fixture(), 2)?;
        let mut models = Models::default();
        models.add_skirmish_models(state.game.world());
        let mut app = App::new(state);
        app.model = Some(std::sync::Arc::new(models));
        for layer in [Layer::Surface, Layer::Tunnel, Layer::Surface] {
            app.camera.layer = layer;
            let state = app.state.as_ref().unwrap();
            let mut c = Canvas::new(1200, 740);
            c.no_hud = true;
            app.frame(&mut c, state);
            // The scouts share a tile on different layers. A distant
            // enemy on the surface must contribute neither mesh nor shadow.
            let mut draws = c.placements.instances.values().flatten();
            let scout = draws.next().unwrap();
            assert!(draws.next().is_none());
            if layer == Layer::Tunnel {
                assert_eq!(c.placements.light, Light::tunnel());
                assert_eq!(c.placements.light.sun, [0.; 3]);
                assert_eq!(scout.shadow, [0.; 4]);
            } else {
                assert_eq!(
                    c.placements.light,
                    Light::phase(state.game.world().day_phase())
                );
                assert_eq!(scout.shadow, scout.rect);
            }
        }
        Ok(())
    }

    #[test]
    fn slow_rockets_move_within_one_tile_and_hide_their_bearing_at_first_sight() {
        let w = crate::terminal::tunnel_fixture();
        let player = Player(0);
        let mut camera = Camera::new(&w, player);
        camera.layer = Layer::Tunnel;
        let c = Canvas::new(1200, 740);
        let view = camera.view(&c, &w);
        let visible = Pos { x: 11, y: 6 };
        let hidden = Pos { x: 12, y: 6 };
        let draw = |from, fraction, phase| {
            let mut c = Canvas::new(1200, 740);
            let projectile = ProjectileSegment {
                layer: Layer::Tunnel,
                previous: ProjectilePoint {
                    tile: from,
                    fraction: [32768; 2],
                },
                current: ProjectilePoint {
                    tile: visible,
                    fraction: [fraction, 32768],
                },
                kind: ProjectileKind::Rocket,
                rockets: 1,
            };
            view.projectile_trail(&mut c, &w, player, projectile, phase);
            c.vertices
                .into_iter()
                .map(|v| {
                    assert!(v.pos.iter().all(|n| n.is_finite()));
                    (v.pos, v.color)
                })
                .collect::<Vec<_>>()
        };
        let launch = draw(visible, 32768, 1.);
        assert_eq!(draw(hidden, 35000, 0.5), launch);
        assert_eq!(draw(hidden, 61000, 1.), launch);
        assert_eq!(draw(visible, 49152, 0.), launch);
        let halfway = draw(visible, 49152, 0.5);
        assert_ne!(halfway, launch);
        assert_eq!(halfway, draw(visible, 40960, 1.));
        assert_ne!(halfway, draw(visible, 49152, 1.));
    }

    #[test]
    fn projectile_trails_only_connect_visible_cells_on_the_current_layer() {
        let w = crate::terminal::tunnel_fixture();
        let player = Player(0);
        let mut camera = Camera::new(&w, player);
        camera.layer = Layer::Tunnel;
        let canvas = Canvas::new(1200, 740);
        let view = camera.view(&canvas, &w);
        let tail_x = 2. * view.center(Pos { x: 10, y: 6 })[0] / canvas.w - 1.;
        let draw = |layer, from, to, kind| {
            let mut c = Canvas::new(1200, 740);
            let at = |x| ProjectilePoint {
                tile: Pos { x, y: 6 },
                fraction: [32768; 2],
            };
            view.projectile_trail(
                &mut c,
                &w,
                player,
                ProjectileSegment {
                    layer,
                    previous: at(from),
                    current: at(to),
                    kind,
                    rockets: u8::from(kind == ProjectileKind::Rocket),
                },
                1.,
            );
            c.vertices
                .into_iter()
                .map(|v| (v.pos, v.color))
                .collect::<Vec<_>>()
        };
        // Both scouts see x=11. Only the surface scout sees x=12.
        assert!(w.visible(player, Pos { x: 12, y: 6 }));
        let kinds = [
            ProjectileKind::Ion,
            ProjectileKind::Plasma,
            ProjectileKind::Rocket,
        ];
        for kind in kinds {
            assert!(draw(Layer::Surface, 10, 11, kind).is_empty());
            assert!(draw(Layer::Tunnel, 11, 12, kind).is_empty());
            let launch = draw(Layer::Tunnel, 11, 11, kind);
            assert!(!launch.is_empty());
            assert_eq!(draw(Layer::Tunnel, 12, 11, kind), launch);
            // A visible streak reaches the previous cell, regardless of the
            // number of triangles used to draw the head at launch.
            let moving = draw(Layer::Tunnel, 10, 11, kind);
            assert!(
                moving
                    .iter()
                    .any(|(pos, _)| (pos[0] - tail_x).abs() < 0.0001)
            );
            assert!(launch.iter().all(|(pos, _)| pos[0] > tail_x));
        }
        for from in [10, 11] {
            let trails = kinds.map(|kind| draw(Layer::Tunnel, from, 11, kind));
            for (i, a) in trails.iter().enumerate() {
                for b in &trails[..i] {
                    assert_ne!(a[0].1, b[0].1);
                    assert!(a.iter().map(|v| v.0).ne(b.iter().map(|v| v.0)));
                }
            }
        }
    }

    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_ion_details_keep_the_attack_order() -> crate::Result<()> {
        let data = crate::Archive::open(std::path::Path::new(&std::env::var("MOON_WD")?))?;
        let (mission, land) = data.mission("!ds_lcmission9")?;
        let game = crate::Session::lc9(land, &mission, &data.parameters()?, &data, 12)?;
        let w = game.world();
        let unit = w.lc9_ions()[0].ok_or("missing ion tank")?;
        let target = w.lc9_hq().ok_or("missing HQ")?;
        let text = selected_text(w, Some(unit), Some(Command::Attack { unit, target }));
        assert!(text.contains("ION GUN  ELECTRONICS ONLY"));
        assert!(text.ends_with(&format!("ATTACK #{}", target.get())));
        assert!(!selected_text(w, w.lc9_tech(), None).contains("ION GUN"));
        Ok(())
    }

    #[test]
    fn idle_guard_is_private_undoable_and_keeps_vehicles_idle() -> crate::Result<()> {
        use crate::display::{App, MouseButton, PhysicalSize, TICKS_PER_TURN, tests::client};
        let mut state = client().state.unwrap();
        state.game = crate::terminal::team_fixture()?;
        let before = state.game.save();
        let owner = state.player;
        let [x, y, w, h] = idle_guard_box(state.game.world(), owner).unwrap();
        let mut app = App::new(state);
        let label = |app: &App| {
            let state = app.state.as_ref().unwrap();
            app.idle_guard_label(app.visible_world(state), state.player)
                .0
        };
        app.selected.clear();
        assert_eq!(label(&app), "J IDLE GUARD OFF");
        app.key(KeyCode::KeyJ)?;
        assert_eq!(app.inputs, [Command::GuardIdle { enabled: true }]);
        assert_eq!(label(&app), "J GUARD ON QUEUED");
        let scale = Canvas::new(800, 500).scale;
        app.cursor = [(x + w / 2.) * scale, (y + h / 2.) * scale];
        app.click(PhysicalSize::new(800, 500), MouseButton::Left)?;
        assert_eq!(label(&app), "J GUARD OFF QUEUED");
        app.key(KeyCode::Backspace)?;
        assert_eq!(label(&app), "J GUARD ON QUEUED");
        app.key(KeyCode::KeyI)?;
        let first = app.single().unwrap();
        let world = app.state.as_ref().unwrap().game.world();
        assert!(visible_orders(world, owner, [first], &app.inputs).is_empty());
        assert_eq!(app.state.as_ref().unwrap().game.save(), before);
        app.submit()?;
        app.show_frame(TICKS_PER_TURN);
        assert_eq!(label(&app), "J IDLE GUARD ON");
        app.key(KeyCode::KeyI)?;
        assert_ne!(app.single(), Some(first));
        app.key(KeyCode::KeyI)?;
        assert_eq!(app.single(), Some(first));
        app.key(KeyCode::KeyJ)?;
        assert_eq!(app.inputs, [Command::GuardIdle { enabled: false }]);
        app.key(KeyCode::Backspace)?;
        assert_eq!(label(&app), "J IDLE GUARD ON");
        for viewer in [Player(1), Player(2)] {
            app.state.as_mut().unwrap().player = viewer;
            assert_eq!(label(&app), "J IDLE GUARD OFF");
        }
        app.state.as_mut().unwrap().auto = true;
        app.key(KeyCode::KeyJ)?;
        assert!(app.inputs.is_empty());
        Ok(())
    }

    #[test]
    fn production_pause_tracks_my_last_toggle_and_undo_without_selection() -> crate::Result<()> {
        use crate::display::{App, MouseButton, PhysicalSize, TICKS_PER_TURN, tests::client};
        let mut app = client();
        let label = |app: &App| {
            let state = app.state.as_ref().unwrap();
            app.production_pause_label(app.visible_world(state), state.player)
                .0
        };
        app.selected.clear();
        let state = app.state.as_ref().unwrap();
        let [x, y, w, h] = production_pause_box(app.visible_world(state), state.player).unwrap();
        let canvas = Canvas::new(800, 500);
        app.cursor = [(x + w / 2.) * canvas.scale, (y + h / 2.) * canvas.scale];
        assert_eq!(label(&app), "U  PAUSE PRODUCTION");
        app.click(PhysicalSize::new(800, 500), MouseButton::Left)?;
        assert_eq!(app.inputs, [Command::PauseProduction { paused: true }]);
        assert!(label(&app).contains("PAUSE QUEUED"));
        app.key(KeyCode::KeyU)?;
        assert!(label(&app).contains("RESUME QUEUED"));
        app.key(KeyCode::Backspace)?;
        assert!(label(&app).contains("PAUSE QUEUED"));
        app.submit()?;
        app.show_frame(TICKS_PER_TURN);
        assert_eq!(label(&app), "U  RESUME PRODUCTION");
        app.key(KeyCode::KeyU)?;
        assert_eq!(app.inputs, [Command::PauseProduction { paused: false }]);
        app.key(KeyCode::Backspace)?;
        assert_eq!(label(&app), "U  RESUME PRODUCTION");
        app.state.as_mut().unwrap().player = Player(1);
        assert_eq!(label(&app), "U  PAUSE PRODUCTION");
        Ok(())
    }

    #[test]
    fn production_button_fits_above_team_and_builder_shortcuts() -> crate::Result<()> {
        use crate::display::{App, MouseButton, PhysicalSize, tests::client};
        for game in [
            crate::terminal::team_fixture()?,
            moon2510::skirmish::builders(4, 12)?.with_teams(&[0, 0, 1, 1])?,
        ] {
            let mut state = client().state.unwrap();
            state.game = game;
            let mut app = App::new(state);
            let state = app.state.as_ref().unwrap();
            let world = app.visible_world(state);
            let p = state.player;
            let bounds @ [x, y, w, h] = production_pause_box(world, p).unwrap();
            assert!(x > 782. && y + h < 35.);
            assert_eq!(skirmish_switch_hit(world, p, [781., y]), None);
            assert_eq!(skirmish_switch_hit(world, p, [x, 35.]), None);
            assert_eq!(skirmish_switch_hit(world, Player(12), [x, y]), None);
            let guard = idle_guard_box(world, p).unwrap();
            assert!(guard[0] > x + w && guard[0] + guard[2] <= 1176.);
            assert_eq!(
                skirmish_switch_hit(world, p, [guard[0], y]),
                Some(KeyCode::KeyJ)
            );
            let mut c = Canvas::new(2400, 1480);
            app.cursor = [(x + w / 2.) * c.scale, (y + h / 2.) * c.scale];
            app.click(PhysicalSize::new(2400, 1480), MouseButton::Left)?;
            assert_eq!(app.inputs, [Command::PauseProduction { paused: true }]);
            let state = app.state.as_ref().unwrap();
            let world = app.visible_world(state);
            App::draw_skirmish_switch(&mut c, app.production_pause_label(world, p), bounds);
            App::draw_skirmish_switch(&mut c, app.idle_guard_label(world, p), guard);
            assert!(!c.vertices.is_empty());
            assert!(c.vertices.iter().all(|v| {
                let px = (v.pos[0] + 1.) * c.w / 2.;
                let py = (1. - v.pos[1]) * c.h / 2.;
                (782.0..1177.).contains(&px) && (16.0..35.).contains(&py)
            }));
            app.frame(&mut c, state);
        }
        Ok(())
    }

    #[test]
    fn full_heat_readout_fits_between_speed_buttons_and_right_margin() {
        for (width, height) in [(800, 500), (1200, 740), (1920, 1080)] {
            let mut c = Canvas::new(width, height);
            let top = c.h - BOTTOM;
            c.turn_prompt(top, Some("HEAT 65535/65535  FLOOR 27543"));
            let right = 2. * (c.w - 24.) / c.w - 1.;
            let left = 2. * (c.w - 256.) / c.w - 1.;
            let bottom = 1. - 2. * (top + 40.) / c.h;
            assert!(
                c.vertices
                    .iter()
                    .any(|v| v.pos[1] < 1. - 2. * (top + 25.) / c.h)
            );
            assert!(
                c.vertices
                    .iter()
                    .all(|v| (left..=right).contains(&v.pos[0]) && v.pos[1] >= bottom)
            );
        }
    }

    #[test]
    fn build_buttons_share_shortcuts_and_exclude_gaps_at_all_scales() {
        let w = World::new(Land::arena(), 12);
        assert_eq!(build_key(&w, KeyCode::KeyZ), None);
        for (width, height) in [(800, 500), (2400, 1480), (1800, 740)] {
            let c = Canvas::new(width, height);
            let menu = build_menu(&w);
            assert_eq!(menu.len(), 5);
            for (i, &(key, _, building)) in menu.iter().enumerate() {
                let [x, y, _] = button_bounds(&c, menu, i);
                assert_eq!(build_key(&w, key), Some(building));
                assert_eq!(build_button(&w, &c, [x + 1., y + 1.]), Some(building));
                assert_eq!(build_button(&w, &c, [x - 1., y + 1.]), None);
                assert_eq!(build_button(&w, &c, [x, y + BUTTON_HEIGHT]), None);
            }
        }
        assert_eq!(build_key(&w, KeyCode::KeyB), None);
    }

    #[test]
    fn night_drops_a_distant_contact_without_revealing_new_terrain() {
        let mut w = World::new(Land::flat(32, 16).unwrap(), 12);
        let player = Player(0);
        let edge = Pos { x: 12, y: 4 };
        w.spawn(player, Pos { x: 4, y: 4 }).unwrap();
        w.spawn(Player(1), edge).unwrap();
        w.enable_fog().unwrap();
        for _ in 0..6335 {
            w.step().unwrap();
        }
        let draw = |world: &World| {
            let mut c = Canvas::new(1200, 740);
            let view = Camera::new(world, player).view(&c, world);
            view.terrain(&mut c, world, player, None);
            let unknown = view.center(Pos { x: 28, y: 4 });
            let xy = [2. * unknown[0] / c.w - 1., 1. - 2. * unknown[1] / c.h];
            let hidden = c
                .vertices
                .iter()
                .filter(|v| {
                    (v.pos[0] - xy[0]).abs() <= 1.01 * view.size / c.w
                        && (v.pos[1] - xy[1]).abs() <= 1.01 * view.size / c.h
                })
                .map(|v| v.color)
                .collect::<Vec<_>>();
            (c.placements.light, hidden)
        };
        let day = draw(&w);
        assert!(!day.1.is_empty());
        assert!(w.visible_unit_at(player, edge).is_some());
        w.step().unwrap();
        let before = w.snapshot();
        let night = draw(&w);
        assert_ne!(night.0, day.0);
        assert_eq!(night.1, day.1);
        assert_eq!(draw(&w), night);
        assert_eq!(w.snapshot(), before);
        assert!(w.visible_unit_at(player, edge).is_none());
        assert!(Visibility::at(&w, player, edge) == Visibility::Explored);
        assert!(crate::display::light::resources(&w, player).starts_with("NIGHT"));
    }

    #[test]
    fn lost_sight_keeps_dim_terrain_and_hides_pending_attack_details() {
        let mut world = World::new(Land::flat(64, 16).unwrap(), 9);
        let player = Player(0);
        let at = Pos { x: 0, y: 4 };
        let unit = world.spawn(player, Pos { x: 0, y: 0 }).unwrap();
        let target = world.spawn(Player(1), at).unwrap();
        world.enable_fog().unwrap();
        let mut c = Canvas::new(1200, 740);
        let view = Camera::new(&world, player).view(&c, &world);
        let sample = |c: &mut Canvas, w: &World| {
            c.vertices.clear();
            view.terrain(c, w, player, None);
            c.vertices[0].color
        };
        let lit = sample(&mut c, &world);
        let attack = Command::Attack { unit, target };
        assert_eq!(
            visible_orders(&world, player, Some(unit), &[attack])[&unit].order,
            attack
        );
        world
            .issue(
                player,
                Command::Move {
                    unit,
                    to: Pos { x: 24, y: 0 },
                },
            )
            .unwrap();
        for _ in 0..16 {
            world.step().unwrap();
        }
        assert_eq!(world.unit(unit).unwrap().pos().x, 16);
        assert!(Visibility::at(&world, player, at) == Visibility::Explored);
        assert!(Visibility::at(&world, player, Pos { x: 63, y: 15 }) == Visibility::Unseen);
        // Ground lighting stays unchanged. A translucent layer at the
        // same corner must halve the contribution of the lit terrain.
        assert_eq!(sample(&mut c, &world), lit);
        let veil = c
            .vertices
            .iter()
            .find(|v| v.pos == c.vertices[0].pos && v.uv == [-1.; 2])
            .expect("remembered ground needs a fog layer");
        assert_eq!(veil.color[3], 0.5);
        for (&ground, &tint) in lit[..3].iter().zip(&veil.color[..3]) {
            let dim = ground * (1. - veil.color[3]) + tint * veil.color[3];
            assert!(dim < ground && dim >= ground * 0.5);
        }
        assert!(visible_orders(&world, player, Some(unit), &[attack]).is_empty());
        assert_eq!(visible_orders(&world, player, Some(unit), &[]).len(), 1);
    }

    #[test]
    fn construction_cancel_replaces_the_pending_site_marker() -> crate::Result<()> {
        let game = moon2510::skirmish::builders(2, 12)?;
        let w = game.world();
        let owner = Player(0);
        let unit = w
            .units()
            .find(|u| u.player() == owner && u.is_builder())
            .unwrap()
            .id();
        let building = Building::PowerPlant;
        let at = crate::terminal::build_sites(w, unit, building)[0];
        let build = Command::Construct { unit, at, building };
        let cancel = Command::CancelConstruction { unit };
        let marker = |viewer, inputs: &[Command]| {
            let mut c = Canvas::new(1200, 740);
            let view = Camera::new(w, owner).view(&c, w);
            let orders = visible_orders(w, viewer, Some(unit), inputs);
            view.orders(&mut c, w, &orders, &BTreeSet::new());
            !c.vertices.is_empty()
        };
        assert!(marker(owner, &[build]));
        assert!(!marker(owner, &[build, cancel]));
        assert!(!marker(Player(1), &[build]));
        Ok(())
    }

    #[test]
    fn factory_rally_flag_previews_clear_and_undo_for_the_owner_only() -> crate::Result<()> {
        use crate::display::{App, MouseButton, PhysicalSize, TICKS_PER_TURN, tests::client};

        let mut app = client();
        let w = app.state.as_ref().unwrap().game.world();
        let site = w
            .units()
            .find(|u| u.player() == Player(0) && u.is_factory())
            .unwrap();
        let unit = site.id();
        let canvas = Canvas::new(1200, 740);
        let view = app.camera.view(&canvas, w);
        let size = PhysicalSize::new(1200, 740);
        let cursor = |p| view.center(p).map(|x| x * canvas.scale);
        let home = cursor(site.pos());
        let marker = |app: &App, viewer| {
            let w = app.state.as_ref().unwrap().game.world();
            let orders = visible_orders(w, viewer, Some(unit), &app.inputs);
            let mut c = Canvas::new(1200, 740);
            view.orders(&mut c, w, &orders, &BTreeSet::new());
            !c.vertices.is_empty()
        };
        app.cursor = home;
        app.click(size, MouseButton::Left)?;
        assert_eq!(app.single(), Some(unit));
        assert!(!marker(&app, Player(0)));
        let to = Pos { x: 10, y: 7 };
        app.cursor = cursor(to);
        app.click(size, MouseButton::Right)?;
        assert_eq!(app.inputs, [Command::Rally { unit, to: Some(to) }]);
        assert!(marker(&app, Player(0)));
        assert!(!marker(&app, Player(1)));
        assert_eq!(
            app.state.as_ref().unwrap().game.world().rally_point(unit),
            None
        );
        app.submit()?;
        app.show_frame(TICKS_PER_TURN);
        assert!(marker(&app, Player(0)));
        assert!(!marker(&app, Player(1)));
        app.cursor = home;
        app.click(size, MouseButton::Right)?;
        assert_eq!(app.inputs, [Command::Rally { unit, to: None }]);
        assert!(!marker(&app, Player(0)));
        app.key(KeyCode::Backspace)?;
        assert!(app.inputs.is_empty());
        assert!(marker(&app, Player(0)));
        Ok(())
    }

    #[test]
    #[ignore = "generate traced_fire_interchange in MOON_TEST_OUTPUT first"]
    fn friendly_cover_marks_the_ally_without_redirecting_the_order() -> crate::Result<()> {
        let dir = std::path::PathBuf::from(
            std::env::var_os("MOON_TEST_OUTPUT").ok_or("missing interchange directory")?,
        );
        let save = std::fs::read(dir.join("screen-mid.save"))?;
        let game = crate::Session::restore(Land::flat(16, 16)?, &save)?;
        let mut w = game.world().clone();
        let owner = Player(0);
        let unit = w.unit_at(Pos { x: 2, y: 6 }).unwrap().id();
        let target = w.unit_at(Pos { x: 10, y: 6 }).unwrap().id();
        let tile = Pos { x: 5, y: 6 };
        let guard = w.unit_at(tile).unwrap().id();
        let attack = Command::Attack { unit, target };
        let view = Camera::new(&w, owner).view(&Canvas::new(1200, 740), &w);
        let draw = |world: &World, viewer, selected, inputs: &[Command]| {
            let orders = visible_orders(world, viewer, selected, inputs);
            let mut c = Canvas::new(1200, 740);
            let blocked = view.orders(&mut c, world, &orders, &BTreeSet::new());
            let warning = blocked.status(&[unit].into());
            (warning, c.vertices)
        };
        let (warning, marked) = draw(&w, owner, Some(unit), &[]);
        assert_eq!(warning.as_deref(), Some("ALLY BLOCKS FIRE"));
        assert_eq!(draw(&w, owner, None, &[attack]).0, warning);
        assert!(
            draw(&w, owner, Some(unit), &[Command::Stop { unit }])
                .0
                .is_none()
        );
        for viewer in [Player(1), Player(2)] {
            let (warning, vertices) = draw(&w, viewer, Some(unit), &[attack]);
            assert!(warning.is_none() && vertices.is_empty());
        }
        // Place a ridge before the ally on the same firing line. A loose
        // v4 grid has its height samples after the 32-byte header.
        let mut bytes = vec![0; 32 + 7 * 16 * 16 + 4];
        bytes[0] = 16;
        bytes[4] = 16;
        let peak = Pos { x: 4, y: 6 };
        let offset = 32 + 2 * usize::from(peak.y * 16 + peak.x);
        bytes[offset..offset + 2].copy_from_slice(&180u16.to_le_bytes());
        let ridge = World::restore(Land::parse(&bytes, None)?, &w.snapshot())?;
        let (warning, terrain) = draw(&ridge, owner, Some(unit), &[]);
        assert_eq!(warning.as_deref(), Some("TERRAIN BLOCKS FIRE"));
        assert_eq!(draw(&ridge, owner, None, &[attack]).0, warning);
        assert!(
            draw(&ridge, owner, Some(unit), &[Command::Stop { unit }])
                .0
                .is_none()
        );
        assert!(draw(&ridge, Player(2), Some(unit), &[attack]).1.is_empty());
        assert_eq!(terrain.len(), marked.len() - 24 + 36);
        let [x, y] = view.center(peak);
        for vertex in &terrain[terrain.len() - 18..] {
            assert_eq!(vertex.color, [1., 121. / 255., 100. / 255., 1.]);
            assert!(((vertex.pos[0] + 1.) * 600. - x).abs() < 14.);
            assert!(((1. - vertex.pos[1]) * 370. - y).abs() < 14.);
        }
        w.issue(
            Player(2),
            Command::Move {
                unit: guard,
                to: Pos { x: 5, y: 7 },
            },
        )?;
        w.step()?;
        assert_eq!(w.unit(unit).unwrap().command(), Some(attack));
        let (warning, clear) = draw(&w, owner, Some(unit), &[]);
        assert!(warning.is_none() && !clear.is_empty());
        // The target ticks and dashed line stay put. Only the two outlined
        // strokes at the intercepted tile disappear when the ally moves.
        assert_eq!(marked.len(), clear.len() + 24);
        for overlay in [&marked, &terrain] {
            assert!(
                overlay
                    .iter()
                    .zip(&clear)
                    .all(|(a, b)| a.pos == b.pos && a.color == b.color)
            );
        }
        let [x, y] = view.center(tile);
        for vertex in &marked[marked.len() - 12..] {
            assert_eq!(vertex.color, [1., 204. / 255., 89. / 255., 1.]);
            assert!(((vertex.pos[0] + 1.) * 600. - x).abs() < 14.);
            assert!(((1. - vertex.pos[1]) * 370. - y).abs() < 14.);
        }
        Ok(())
    }

    #[test]
    fn attack_move_marker_is_private_and_persists_on_arrival() -> crate::Result<()> {
        let mut world = World::new(Land::flat(16, 16)?, 12);
        let owner = Player(0);
        let to = Pos { x: 4, y: 4 };
        let unit = world.spawn(owner, to)?;
        world.spawn(Player(1), Pos { x: 6, y: 4 })?;
        let order = Command::AttackMove { unit, to };
        let selected = Some(unit);
        assert!(visible_orders(&world, Player(1), selected, &[order]).is_empty());
        assert_eq!(
            visible_orders(&world, owner, selected, &[order])[&unit].order,
            order
        );
        world.issue(owner, order)?;
        world.step()?;
        assert!(visible_orders(&world, Player(1), selected, &[]).is_empty());
        let active = visible_orders(&world, owner, selected, &[]);
        assert_eq!(active[&unit].order, order);
        assert!(selected_text(&world, selected, Some(order)).contains("HOLD AND ATTACK"));
        let mut c = Canvas::new(1200, 740);
        let view = Camera::new(&world, owner).view(&c, &world);
        view.orders(&mut c, &world, &active, &BTreeSet::new());
        assert!(!c.vertices.is_empty());
        c.vertices.clear();
        let stopped = visible_orders(&world, owner, selected, &[Command::Stop { unit }]);
        view.orders(&mut c, &world, &stopped, &BTreeSet::new());
        assert!(c.vertices.is_empty());
        Ok(())
    }

    #[test]
    fn patrol_marker_and_hud_follow_the_owners_current_leg() -> crate::Result<()> {
        let mut world = World::new(Land::flat(32, 32)?, 12);
        let owner = Player(0);
        let start = Pos { x: 4, y: 4 };
        let to = Pos { x: 7, y: 4 };
        let unit = world.spawn(owner, start)?;
        world.spawn(Player(1), Pos { x: 28, y: 28 })?;
        let order = Command::Patrol { unit, to };
        let selected = Some(unit);
        assert!(visible_orders(&world, Player(1), selected, &[order]).is_empty());
        let queued = visible_orders(&world, owner, selected, &[order]);
        assert_eq!(queued[&unit].order, order);
        assert!(selected_text(&world, selected, Some(order)).contains("PATROL TO 7,4"));
        world.issue(owner, order)?;
        for _ in 0..16 {
            world.step()?;
            if world.unit(unit).unwrap().command() != Some(order) {
                break;
            }
        }
        assert!(visible_orders(&world, Player(1), selected, &[]).is_empty());
        let active = visible_orders(&world, owner, selected, &[]);
        assert_eq!(active[&unit].order, Command::Patrol { unit, to: start });
        assert!(
            selected_text(&world, selected, Some(active[&unit].order)).contains("PATROL TO 4,4")
        );
        let mut c = Canvas::new(1200, 740);
        let view = Camera::new(&world, owner).view(&c, &world);
        view.orders(&mut c, &world, &active, &BTreeSet::new());
        let mut expected = Canvas::new(1200, 740);
        view.advance_marker(&mut expected, start, Advance::Patrol);
        assert!(!expected.vertices.is_empty());
        assert!(c.vertices.windows(expected.vertices.len()).any(|row| {
            row.iter()
                .zip(&expected.vertices)
                .all(|(a, b)| a.pos == b.pos && a.color == b.color)
        }));
        c.vertices.clear();
        let stopped = visible_orders(&world, owner, selected, &[Command::Stop { unit }]);
        view.orders(&mut c, &world, &stopped, &BTreeSet::new());
        assert!(c.vertices.is_empty());
        Ok(())
    }

    #[test]
    fn waypoints_preview_only_for_the_owner_and_follow_the_remaining_legs() -> crate::Result<()> {
        let mut world = World::new(Land::flat(16, 16)?, 9);
        let owner = Player(0);
        let unit = world.spawn(owner, Pos { x: 3, y: 4 })?;
        world.spawn(Player(1), Pos { x: 14, y: 14 })?;
        let [a, b, d] = [Pos { x: 4, y: 4 }, Pos { x: 4, y: 8 }, Pos { x: 9, y: 8 }];
        let waypoint = |to| Command::Waypoint { unit, to };
        let first = Command::Move { unit, to: a };
        let selected = Some(unit);
        let pending = visible_orders(&world, owner, selected, &[waypoint(a), waypoint(b)]);
        assert_eq!(pending[&unit].order, first);
        assert_eq!(pending[&unit].route, [a, b]);
        assert_eq!(pending[&unit].confirmed, 0);
        world.issue(owner, first)?;
        let queued = visible_orders(&world, owner, None, &[waypoint(b)]);
        assert_eq!(queued[&unit].route, [a, b]);
        assert_eq!(queued[&unit].confirmed, 1);
        world.issue(owner, waypoint(b))?;
        let next = waypoint(d);
        assert!(visible_orders(&world, Player(1), selected, &[next]).is_empty());
        assert!(visible_orders(&world, Player(1), selected, &[]).is_empty());
        let active = visible_orders(&world, owner, selected, &[next]);
        let marker = &active[&unit];
        assert_eq!(marker.route, [a, b, d]);
        let mut details = selected_text(&world, selected, Some(marker.order));
        marker.describe(&mut details);
        assert!(details.contains("MOVE 4,4"));
        assert!(details.contains("ROUTE 3/8  1 PENDING"));
        let mut c = Canvas::new(1200, 740);
        let view = Camera::new(&world, owner).view(&c, &world);
        view.orders(&mut c, &world, &active, &BTreeSet::new());
        assert!(!c.vertices.is_empty());
        let replaced = visible_orders(&world, owner, selected, &[first, next]);
        assert_eq!(replaced[&unit].route, [a, d]);
        assert_eq!(replaced[&unit].confirmed, 0);
        let cleared = visible_orders(&world, owner, selected, &[Command::Stop { unit }, next]);
        assert_eq!(cleared[&unit].route, [d]);
        world.issue(owner, next)?;
        for _ in 0..16 {
            world.step()?;
            if world.unit(unit).unwrap().pos() == a {
                break;
            }
        }
        let advanced = visible_orders(&world, owner, selected, &[]);
        assert_eq!(advanced[&unit].order, Command::Move { unit, to: b });
        assert_eq!(advanced[&unit].route, [b, d]);
        assert_eq!(advanced[&unit].confirmed, 2);
        Ok(())
    }

    #[test]
    fn pending_orders_replace_the_active_marker_and_stop_clears_it() {
        let mut world = World::new(Land::flat(16, 16).unwrap(), 9);
        let unit = world.spawn(Player(0), Pos { x: 3, y: 4 }).unwrap();
        let target = world.spawn(Player(1), Pos { x: 6, y: 4 }).unwrap();
        let attack = Command::Attack { unit, target };
        world.issue(Player(0), attack).unwrap();
        let selected = Some(unit);
        assert_eq!(
            visible_orders(&world, Player(0), selected, &[])[&unit].order,
            attack
        );
        let next = Command::Move {
            unit,
            to: Pos { x: 2, y: 5 },
        };
        let queued = visible_orders(&world, Player(0), selected, &[attack, next]);
        assert_eq!(queued.len(), 1);
        assert_eq!(queued[&unit].order, next);
        let stopped = visible_orders(&world, Player(0), selected, &[next, Command::Stop { unit }]);
        let mut canvas = Canvas::new(1200, 740);
        Camera::new(&world, Player(0)).view(&canvas, &world).orders(
            &mut canvas,
            &world,
            &stopped,
            &BTreeSet::new(),
        );
        assert!(canvas.vertices.is_empty());
        assert_eq!(world.unit(unit).unwrap().command(), Some(attack));
    }

    #[test]
    fn blocked_exit_is_distinct_from_an_idle_queue() {
        let mut w = World::new(Land::flat(16, 16).unwrap(), 1);
        let player = Player(0);
        let unit = w.spawn_factory(player, Pos { x: 0, y: 0 }).unwrap();
        for (x, y) in [(0, 1), (1, 0), (1, 1)] {
            w.spawn(player, Pos { x, y }).unwrap();
        }
        assert!(selected_text(&w, Some(unit), None).contains("IDLE"));
        w.issue(player, Command::Produce { unit }).unwrap();
        for _ in 0..w.vehicle_ticks(unit) {
            w.step().unwrap();
        }
        assert!(selected_text(&w, Some(unit), None).contains("EXIT BLOCKED  1 QUEUED"));
    }

    #[test]
    fn loaded_vehicle_shows_cargo_and_return_leg() {
        let mut world = World::new(Land::arena(), 9);
        let at = Pos { x: 3, y: 5 };
        world.spawn_factory(Player(0), Pos { x: 1, y: 4 }).unwrap();
        let unit = world.spawn(Player(0), at).unwrap();
        let order = Command::Harvest { unit, at };
        world.issue(Player(0), order).unwrap();
        assert!(selected_text(&world, Some(unit), Some(order)).contains("HARVEST 160 ORE"));
        world.step().unwrap();
        let text = selected_text(&world, Some(unit), Some(order));
        assert!(text.contains("CARGO 100/100"));
        assert!(text.contains("RETURNING"));
    }
}
