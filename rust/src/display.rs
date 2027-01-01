//! The window submits the same command batches as the terminal. A blocking
//! TCP exchange runs off the event thread. No GPU or wall time enters a tick.
mod art;
mod browser;
mod capture;
mod edge;
mod effects;
mod export;
mod wheel;
pub(super) use browser::{browse, check_menu, home_menu};
mod facing;
mod gpu;
mod groups;
mod haul;
mod held;
mod idle;
mod interface;
mod light;
mod models;
#[cfg(test)]
mod motion_tests;
#[cfg(test)]
mod placement_test;
mod quicksave;
mod rally;
mod rescue;
mod rescue_panel;
#[cfg(test)]
mod rescue_test;
mod review;
#[cfg(test)]
mod review_tests;
mod scene;
mod selection;
#[cfg(test)]
mod shield_test;
mod terrain;
#[cfg(test)]
mod watch_test;

use crate::{Match, Result};
use moon2510::session::TICKS_PER_TURN;
use moon2510::turns::ORDERS_PER_MACHINE;
use moon2510::world::{Building, Command, Orbital, TICKS_PER_SECOND, UnitId, World};
use selection::GroupOrder;
use std::collections::{BTreeMap, BTreeSet};
use std::sync::Arc;
use std::thread::JoinHandle;
use std::time::{Duration, Instant};
use winit::application::ApplicationHandler;
use winit::dpi::{LogicalSize, PhysicalSize};
use winit::event::{ElementState, MouseButton, MouseScrollDelta, WindowEvent};
use winit::event_loop::{ActiveEventLoop, ControlFlow, EventLoop};
use winit::keyboard::{KeyCode, PhysicalKey};
use winit::window::{Window, WindowId};

#[expect(
    clippy::disallowed_methods,
    reason = "Window redraw deadlines use a monotonic clock"
)]
fn presentation_time() -> Instant {
    Instant::now()
}

// Windows and X11 replay held keys as fresh, non-repeating presses on
// focus gain. They describe keyboard state, not orders for this window.
fn shortcut_key(
    key: PhysicalKey,
    state: ElementState,
    repeat: bool,
    synthetic: bool,
) -> Option<KeyCode> {
    match key {
        PhysicalKey::Code(code) if state.is_pressed() && !repeat && !synthetic => Some(code),
        _ => None,
    }
}

// The picker passes this same window into a match. Leave the desktop
// resolution and refresh rate alone and let Resized update the surface.
fn toggle_fullscreen(window: &Window) {
    let mode = window
        .fullscreen()
        .is_none()
        .then_some(winit::window::Fullscreen::Borderless(None));
    window.set_fullscreen(mode);
    window.request_redraw();
}

const NO_CURSOR: [f32; 2] = [-1.; 2];

// Mouse buttons have no coordinates. A position is usable only in the
// physical viewport where it was sampled. Keep it on duplicate startup
// resizes, but discard it on DPI changes even if the dimensions match.
// Return true when any drag anchored to the old position must be dropped.
fn update_cursor(
    event: &WindowEvent,
    size: PhysicalSize<u32>,
    cursor: &mut [f32; 2],
    sampled_at: &mut Option<PhysicalSize<u32>>,
) -> bool {
    let expired = sampled_at.is_some_and(|old| old != size)
        || match event {
            WindowEvent::Resized(new) => *sampled_at != Some(*new),
            WindowEvent::ScaleFactorChanged { .. }
            | WindowEvent::Focused(false)
            | WindowEvent::CursorLeft { .. } => true,
            _ => false,
        };
    if expired {
        *cursor = NO_CURSOR;
        *sampled_at = None;
    }
    if let WindowEvent::CursorMoved { position, .. } = event {
        if !(0. ..f64::from(size.width)).contains(&position.x)
            || !(0. ..f64::from(size.height)).contains(&position.y)
        {
            *cursor = NO_CURSOR;
            *sampled_at = None;
            return true;
        }
        *cursor = [position.x as f32, position.y as f32];
        *sampled_at = Some(size);
    }
    expired
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
enum Speed {
    Normal = 1,
    Fast = 8,
    Turbo = 64,
}

impl Speed {
    fn tab_hint(self) -> &'static str {
        match self {
            Self::Fast => "TAB 1X",
            _ => "TAB 8X",
        }
    }
}

const MAX_TURNS_PER_POLL: usize = 12;

struct Vertex {
    depth_ratio: f32,
    pos: [f32; 2],
    color: [f32; 4],
    uv: [f32; 2],
}
struct Canvas {
    cursor_kind: interface::Kind,
    from_home: bool,
    menu_cursor: Option<[f32; 2]>,
    dock: Option<interface::Dock>,
    group_strip: bool,
    interface: Option<Arc<interface::Interface>>,
    no_hud: bool,
    w: f32,
    h: f32,
    scale: f32,
    vertices: Vec<Vertex>,
    placements: models::Placements,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
enum Advance {
    AttackMove,
    Patrol,
}

type ExchangeResult = (Match, std::result::Result<(), String>);

// A hold and an explicit attack move can have identical wire commands.
// Keep the local intent with the undo batch until submission.
#[derive(Debug, PartialEq, Eq)]
struct Gesture {
    range: std::ops::Range<usize>,
    hold: bool,
}

#[derive(Clone, Copy)]
enum Grab {
    Pan(moon2510::mission::Layer, [f32; 2]),
    Turn { start_x: f32, yaw: f32 },
}

struct App {
    pointer_style: interface::Pointer,
    dock: interface::Dock,
    roster_wheel: wheel::Wheel,
    save_dialog: Option<interface::SaveDialog>,
    options: Option<usize>,
    interface: Option<Arc<interface::Interface>>,
    window: Option<Arc<Window>>,
    gpu: Option<gpu::Gpu>,
    terrain: Option<Arc<terrain::Terrain>>,
    model: Option<Arc<models::Models>>,
    symbols_only: bool,
    order_display: scene::OrderDisplay,
    health_bars: art::HealthBars,
    replay_hud_hidden: bool,
    factory_keys: BTreeMap<scene::FactoryLabel, String>,
    #[cfg(feature = "sound")]
    sound: Option<effects::Live>,
    #[cfg(feature = "sound")]
    sound_dir: Option<String>,
    #[cfg(feature = "sound")]
    sound_gate: effects::presentation::Gate,
    headings: facing::Headings,
    review_seed: review::Seed,
    phase: f32,
    camera: scene::Camera,
    // Two fixed views per layer. No unit or player tracking survives a recall.
    camera_views: [[Option<scene::Camera>; groups::DIGITS.len()]; 2],
    cursor: [f32; 2],
    cursor_size: Option<PhysicalSize<u32>>,
    focused: bool,
    edge: edge::Scroll,
    edge_wake: Option<Instant>,
    selected: BTreeSet<UnitId>,
    selection_page: Option<(BTreeSet<UnitId>, usize)>,
    groups: groups::Groups,
    assign_group: bool,
    shift: bool,
    show_range: bool,
    help_open: bool,
    help_more: bool,
    inspecting_tick: bool,
    review_back: usize,
    drag_start: Option<[f32; 2]>,
    clicks: selection::Clicks,
    panning_map: bool,
    grab: Option<Grab>,
    placing: Option<Building>,
    replacement_sites: std::cell::OnceCell<Vec<moon2510::world::Pos>>,
    advance: Option<Advance>,
    orbital: Option<Orbital>,
    gift_to: Option<crate::Player>,
    gift_preset: u32,
    inputs: Vec<Command>,
    undo: Vec<Gesture>,
    bookmarks: scene::bookmarks::Bookmarks,
    notice: Option<String>,
    save_after_exchange: bool,
    frame_export: Option<capture::Export>,
    results_hidden: bool,
    results_page: scene::results::Page,
    state: Option<Match>,
    exchange: Option<JoinHandle<ExchangeResult>>,
    held: held::Input,
    links: Vec<std::net::TcpStream>,
    leave_asked: Option<Instant>,
    exchange_recording: Option<crate::Recording>,
    rescue: Option<rescue::Rescue>,
    next: Instant,
    frame_index: usize,
    running: bool,
    speed: Speed,
    error: Option<Box<dyn std::error::Error>>,
}

impl App {
    fn new(mut state: Match) -> Self {
        if state.auto
            && state.peer.is_none()
            && state.game.objective() == crate::Objective::None
            && let Some(reader) = &mut state.playback
        {
            reader.retain_history();
        }
        Self::renderer(state)
    }

    fn renderer(mut state: Match) -> Self {
        state.game.capture_frames();
        let world = state.game.world();
        let camera = scene::Camera::home(&state, TICKS_PER_TURN);
        let mut headings = facing::Headings::default();
        headings.observe(world, state.player, camera.layer);
        let selected = camera.subject.or_else(|| {
            world
                .units()
                .find(|u| {
                    u.player() == state.player
                        && u.layer() == camera.layer
                        && if world.lc2() || world.lc_outposts() || world.ed3() {
                            u.building().is_none() && u.weapon_damage().is_some()
                        } else {
                            u.is_builder()
                                || u.range() > 0
                                || u.is_aircraft()
                                || u.anti_air_damage().is_some()
                        }
                })
                .map(|u| u.id())
        });
        Self {
            window: None,
            gpu: None,
            pointer_style: interface::Pointer::default(),
            dock: interface::Dock::default(),
            roster_wheel: wheel::Wheel::default(),
            save_dialog: None,
            options: None,
            interface: None,
            terrain: None,
            model: None,
            symbols_only: false,
            order_display: scene::OrderDisplay::default(),
            health_bars: art::HealthBars::default(),
            replay_hud_hidden: false,
            factory_keys: BTreeMap::new(),
            #[cfg(feature = "sound")]
            sound: None,
            #[cfg(feature = "sound")]
            sound_dir: None,
            #[cfg(feature = "sound")]
            sound_gate: effects::presentation::Gate::new(world.tick()),
            headings,
            review_seed: review::Seed::default(),
            phase: 1.,
            camera,
            camera_views: [[None; groups::DIGITS.len()]; 2],
            cursor: NO_CURSOR,
            cursor_size: None,
            focused: false,
            edge: edge::Scroll::default(),
            edge_wake: None,
            selected: selected.into_iter().collect(),
            selection_page: None,
            groups: Default::default(),
            assign_group: false,
            shift: false,
            show_range: false,
            help_open: false,
            help_more: false,
            inspecting_tick: false,
            review_back: 0,
            drag_start: None,
            clicks: selection::Clicks::default(),
            panning_map: false,
            grab: None,
            placing: None,
            replacement_sites: std::cell::OnceCell::new(),
            advance: None,
            orbital: None,
            gift_to: None,
            gift_preset: scene::gifts::DEFAULT_AMOUNT,
            inputs: Vec::new(),
            undo: Vec::new(),
            bookmarks: Default::default(),
            notice: None,
            save_after_exchange: false,
            frame_export: None,
            results_hidden: false,
            results_page: scene::results::Page::default(),
            running: state.auto,
            speed: Speed::Normal,
            state: Some(state),
            exchange: None,
            held: held::Input::default(),
            links: Vec::new(),
            leave_asked: None,
            exchange_recording: None,
            rescue: None,
            next: presentation_time() + Duration::from_millis(500),
            frame_index: TICKS_PER_TURN,
            error: None,
        }
    }

    fn visible_world<'a>(&self, state: &'a Match) -> &'a World {
        self.review_game(state).frame(self.frame_index)
    }

    // Rendering follows the displayed tick. Accepting input still depends
    // on Match::finished at the confirmed boundary.
    fn displayed_finished(&self, state: &Match) -> bool {
        self.review_game(state).frame_finished(self.frame_index)
            || state.remaining == 0 && self.visible_world(state).tick() == state.game.world().tick()
    }

    fn can_return_to_menu(&self, state: &Match) -> bool {
        self.dock.leave != interface::Leave::Disabled
            && state.recording.is_none()
            && state.save.is_none()
    }

    // The session may already know the outcome while the window is
    // presenting an earlier fogged frame. In a home replay wait for EOF
    // as well, and never show the final balances during review.
    fn results(&self) -> Option<Vec<moon2510::world::SkirmishResult>> {
        let state = self.state.as_ref()?;
        if self.frame_index != TICKS_PER_TURN
            || self.dock.menu
            || self.help_open
            || self.options.is_some()
            || self.bookmarks.open
            || self.review_back != 0
            || state
                .playback
                .as_ref()
                .is_some_and(|r| !r.at_verified_end() || !self.can_return_to_menu(state))
            || state.game.objective() != crate::Objective::None
        {
            return None;
        }
        state.game.world().skirmish_results()
    }

    fn viewing_results(&self) -> bool {
        !self.results_hidden && self.results().is_some()
    }

    fn queue(&mut self, commands: &[Command]) -> Result<()> {
        self.queue_gesture(commands, false)
    }

    fn queue_gesture(&mut self, commands: &[Command], hold: bool) -> Result<()> {
        let Some(state) = &self.state else {
            return Ok(());
        };
        if state.auto || state.finished() {
            return Ok(());
        }
        let paused = |objective| match objective {
            crate::Objective::Ucs5(g) => !g.controls(),
            crate::Objective::Ucs6(g) => !g.may_order(state.player),
            crate::Objective::Ucs7(g) => !g.may_order(state.player),
            crate::Objective::Ed10(g) => !g.may_order(state.player),
            crate::Objective::Ed9(g) => !g.may_order(state.player),
            crate::Objective::Ed8(g) => !g.may_order(state.player),
            crate::Objective::Ucs8(g) => !g.may_order(state.player),
            crate::Objective::Ucs9(g) => !g.may_order(state.player),
            crate::Objective::Ucs10(g) => !g.may_order(state.player),
            crate::Objective::Ed6(g) => !g.may_order(state.player),
            crate::Objective::Ed7(g) => !g.may_order(state.player),
            crate::Objective::Ed5(g) => !g.may_order(state.player),
            crate::Objective::Lc6(g) => !g.may_order(state.player),
            crate::Objective::TutorialLc(g) => !g.may_order(state.player),
            crate::Objective::Lc7(g) => !g.may_order(state.player),
            crate::Objective::Lc8(g) => !g.may_order(state.player),
            crate::Objective::Lc9(g) => !g.may_order(state.player),
            crate::Objective::Lc10(g) => !g.may_order(state.player),
            crate::Objective::Lc5(g) => !g.may_order(state.player),
            crate::Objective::Lc4(g) => !g.may_order(state.player),
            _ => false,
        };
        // Scripted scenes can pause or reopen input partway through a turn.
        // The next batch will be checked against the confirmed boundary.
        if paused(state.game.frame_objective(self.frame_index)) || paused(state.game.objective()) {
            return Err("Scripted sequence. Advance the turn to continue".into());
        }
        if commands.is_empty() {
            return Err("No eligible vehicles or reachable destinations".into());
        }
        // A single gesture is validated and undone as a whole.
        self.preview(state, commands)?;
        self.undo.push(Gesture {
            range: self.inputs.len()..self.inputs.len() + commands.len(),
            hold,
        });
        self.inputs.extend_from_slice(commands);
        Ok(())
    }

    fn preview(&self, state: &Match, commands: &[Command]) -> Result<()> {
        if self.inputs.len() + commands.len() > ORDERS_PER_MACHINE as usize {
            return Err("too many orders".into());
        }
        let w = state.game.world();
        let mut preview = w.preview_orders(state.player, self.visible_world(state));
        // The displayed wallet prices vehicle purchases and refunds at the
        // confirmed rate. Base production is independent of a design change.
        let mut switching = false;
        let mut priced = false;
        for &input in self.inputs.iter().chain(commands) {
            match input {
                Command::FactoryDesign { .. } => switching = true,
                Command::Produce { unit } | Command::CancelProduction { unit }
                    if w.unit(unit).is_some_and(|u| u.is_factory()) =>
                {
                    priced = true
                }
                _ => {}
            }
            if switching && priced {
                return Err("Confirm design and vehicle orders on separate turns".into());
            }
            preview.push(input)?;
        }
        Ok(())
    }

    // A courier occupies the entire line. Once cancelled, any remaining
    // jobs must be ordinary products. Ignore other factories' gestures.
    fn courier_after(world: &World, id: UnitId, inputs: &[Command]) -> bool {
        for &input in inputs.iter().rev() {
            match input {
                Command::ProduceCourier { unit } if unit == id => return true,
                Command::CancelProduction { unit } | Command::Produce { unit } if unit == id => {
                    return false;
                }
                _ => {}
            }
        }
        world.courier_queued(id)
    }

    // Apply refunds and charges in gesture order. A refund may pay for
    // the very next command without touching the live wallet.
    fn available(&self, world: &World, player: moon2510::world::Player) -> u32 {
        self.inputs
            .iter()
            .enumerate()
            .fold(world.credits(player), |balance, (index, input)| {
                let price = match *input {
                    Command::CancelProduction { unit } => {
                        let refund = if Self::courier_after(world, unit, &self.inputs[..index]) {
                            world.courier_terms(unit).map_or(0, |(cost, _)| cost)
                        } else {
                            world.vehicle_cost(unit)
                        };
                        return balance.saturating_add(refund);
                    }
                    Command::CancelConstruction { unit } => {
                        return balance
                            .saturating_add(world.construction_refund(unit).unwrap_or_default());
                    }
                    Command::Produce { .. } if world.tutorial_ed2() => 0,
                    Command::Dispatch { .. } => 5000,
                    Command::Give { amount, .. } => amount,
                    Command::Produce { unit } => world.vehicle_cost(unit),
                    Command::ProduceCourier { unit } => {
                        world.courier_terms(unit).map_or(0, |(cost, _)| cost)
                    }
                    Command::Shaft { .. } => World::SHAFT_PRICE,
                    Command::Orbit { building, .. } => {
                        world.orbital_cost(building).unwrap_or_default()
                    }
                    Command::Construct { building, .. } => {
                        world.construction_cost(building).unwrap_or_default()
                    }
                    _ => 0,
                };
                balance.saturating_sub(price)
            })
    }

    #[cfg(test)]
    fn planned_cost(&self, world: &World) -> u32 {
        let player = self
            .state
            .as_ref()
            .expect("planning requires a match")
            .player;
        world
            .credits(player)
            .saturating_sub(self.available(world, player))
    }

    fn cancel_order(&mut self) -> Result<()> {
        let Some(state) = &self.state else {
            return Ok(());
        };
        if state.auto || state.finished() || state.game.objective() != crate::Objective::None {
            return Ok(());
        }
        let world = self.visible_world(state);
        let Some(unit) = self.single().filter(|&id| {
            world.builder_skirmish()
                && world
                    .unit(id)
                    .is_some_and(|u| u.is_builder() && u.player() == state.player)
        }) else {
            return self.production_key(KeyCode::KeyX);
        };
        // Placement previews and unsubmitted orders are still unpaid.
        // Backspace already handles both without issuing a refund.
        if self.placing.is_some()
            || self
                .inputs
                .iter()
                .any(|cmd| matches!(cmd, Command::Construct { unit: id, .. } if *id == unit))
        {
            return Err("Use Backspace to undo planned construction".into());
        }
        if world.construction_refund(unit).is_none() {
            return Err("No active construction to cancel".into());
        }
        self.queue(&[Command::CancelConstruction { unit }])
    }

    fn choose_building(&mut self, building: Building) -> Result<()> {
        let Some(state) = &self.state else {
            return Ok(());
        };
        if state.auto || state.finished() {
            return Ok(());
        }
        self.placing = None;
        self.orbital = None;
        let world = state.game.world();
        let builder = self
            .single()
            .and_then(|id| world.unit(id))
            .filter(|u| u.is_builder() && u.player() == state.player)
            .ok_or("Select a builder first")?;
        let unit = builder.id();
        let cancelling = self.inputs.contains(&Command::CancelConstruction { unit });
        if (builder.construction().is_some() && !cancelling)
            || self
                .inputs
                .iter()
                .any(|cmd| matches!(cmd, Command::Construct { unit: id, .. } if *id == unit))
        {
            return Err("Builder busy".into());
        }
        let cost = world
            .construction_cost(building)
            .ok_or("Building unavailable")?;
        if scene::already_built(world, state.player, building) {
            return Err("Already built".into());
        }
        if cost > self.available(world, state.player) {
            return Err(format!("Need {cost} credits").into());
        }
        self.placing = Some(building);
        let _ = self.replacement_sites.take();
        self.advance = None;
        Ok(())
    }

    fn pointer(&self, size: PhysicalSize<u32>, world: &World) -> (Canvas, scene::View, [f32; 2]) {
        let mut c = Canvas::new(size.width, size.height);
        c.no_hud = self.replay_clean();
        self.configure_dock(&mut c);
        let cursor = self.cursor.map(|p| p / c.scale);
        let view = self.board_view(&c, world);
        (c, view, cursor)
    }

    fn click(&mut self, size: PhysicalSize<u32>, button: MouseButton) -> Result<()> {
        // Consume the prior press even if this click belongs to a panel.
        let mut clicks = std::mem::take(&mut self.clicks);
        if self.replay_clean() {
            return Ok(());
        }
        let mut c = Canvas::new(size.width, size.height);
        self.configure_dock(&mut c);
        let cursor = self.cursor.map(|p| p / c.scale);
        if self.help_open {
            if button == MouseButton::Left
                && !self.watching()
                && scene::help::page_hit(&c, self.help_more, cursor)
            {
                self.help_more = !self.help_more;
            } else {
                self.help_open = false;
            }
            return Ok(());
        }
        if !self.results_hidden
            && let Some(rows) = self.results()
        {
            self.drag_start = None;
            if button == MouseButton::Left {
                if let Some(page) = scene::results::hit(&c, cursor, rows.len()) {
                    self.results_page = page;
                } else {
                    self.results_hidden = true;
                }
            }
            return Ok(());
        }
        if self.bookmark_click(&c, cursor, button)? {
            return Ok(());
        }
        if c.dock.is_some() && self.dock_click(&mut c, cursor, button)? {
            return Ok(());
        }
        if c.dock.is_none()
            && button == MouseButton::Left
            && let Some(key) = scene::gifts::button(cursor)
            && self.gift_key(key)?
        {
            return Ok(());
        }
        let Some(state) = &self.state else {
            return Ok(());
        };
        let world = self.visible_world(state);
        let view = self.board_view(&c, world);
        if c.dock.is_none() {
            if button == MouseButton::Left
                && let Some(key) = self
                    .turn_bar_hit(&c, cursor)
                    .or_else(|| self.watch_hit(&c, cursor))
                    .or_else(|| self.command_bar_hit(&c, state, cursor))
            {
                return self.key(key);
            }
            if button == MouseButton::Left
                && !state.auto
                && state.playback.is_none()
                && !state.finished()
                && let Some(key) = scene::skirmish_switch_hit(world, state.player, cursor)
            {
                return self.key(key);
            }
            if button == MouseButton::Left
                && state.peer.is_none()
                && !state.finished()
                && let Some(speed) = scene::speed_button(&c, cursor)
            {
                self.set_speed(speed);
                return Ok(());
            }
            if button == MouseButton::Left
                && !state.finished()
                && self.orbital_menu(state)
                && let Some(key) = scene::orbit::button(&c, cursor)
            {
                return self.key(key);
            }
            if button == MouseButton::Left
                && world.tutorial_ed3()
                && state.player == crate::Player(1)
                && !state.auto
                && !state.finished()
                && scene::dispatch_hit(&c, cursor, world)
            {
                return self.key(KeyCode::KeyB);
            }
            if button == MouseButton::Left
                && (world.builder_skirmish()
                    || self.single().is_some_and(|id| {
                        world.skirmish_producer(id) || world.can_switch_power(id)
                    })
                    || world.tutorial_ucs() && state.player == crate::Player(1)
                    || self.mission_guide(state).is_some())
                && let Some(key) = self.builder_hud_hit(&c, state, cursor)
            {
                // HUD labels name the original shortcuts even when the
                // corresponding number key recalls a custom control group.
                return self.command_key(key);
            }
            if button == MouseButton::Left
                && self
                    .single()
                    .and_then(|id| world.unit(id))
                    .is_some_and(|u| u.is_builder())
                && let Some(building) = scene::build_button(world, &c, cursor)
                && world.construction_cost(building).is_some()
            {
                return self.choose_building(building);
            }
        }
        let minimap = view.minimap_focus(cursor);
        let pos = if let Some(focus) = minimap {
            if button == MouseButton::Left {
                self.camera.focus = focus;
                self.camera.following = None;
                return Ok(());
            }
            // The map is a terrain target only. Do not inspect units or
            // resources under a dot, or place a structure through the map.
            if button != MouseButton::Right || state.finished() || !self.map_order_available(state)
            {
                return Ok(());
            }
            moon2510::world::Pos {
                x: (focus[0] as u16).min(world.land().width() - 1),
                y: (focus[1] as u16).min(world.land().height() - 1),
            }
        } else if let Some(pos) = view.pick(&c, world, cursor) {
            pos
        } else {
            return Ok(());
        };
        // Both movement orders target the tile, regardless of who occupies it.
        // Resolve it before ordinary target, harvest and Shift-click rules.
        if let Some(kind) = self.advance
            && button == MouseButton::Right
        {
            self.group_order(GroupOrder::Advance(kind, pos))?;
            self.advance = None;
            return Ok(());
        }
        if button == MouseButton::Right
            && let Some(building) = self.orbital
        {
            self.queue(&[Command::Orbit { building, at: pos }])?;
            self.orbital = None;
            return Ok(());
        }
        // Ctrl (also Command on macOS) appends terrain points even over
        // deposits and targets. Shift retains its ordinary forced move.
        if button == MouseButton::Right
            && self.assign_group
            && !self.shift
            && self.placing.is_none()
            && !self.selected.is_empty()
            && state.game.objective() == crate::Objective::None
        {
            return self.group_order(GroupOrder::Waypoint(pos));
        }
        // A rally point targets terrain, even when a unit stands there.
        if button == MouseButton::Right
            && let Some(unit) = self.single()
            && world.can_rally(unit)
            && let Some(site) = world.unit(unit)
            && site.player() == state.player
            && site.layer() == self.camera.layer
        {
            let to = (!site.occupies(pos)).then_some(pos);
            return self.queue(&[Command::Rally { unit, to }]);
        }
        // Move over a unit without converting the click to an attack.
        // This also lets an unarmed scout hover over an enemy structure.
        if button == MouseButton::Right
            && (self.shift || minimap.is_some())
            && self.placing.is_none()
        {
            if let Some(unit) = self.single() {
                return self.queue(&[Command::Move { unit, to: pos }]);
            }
            if !self.selected.is_empty() {
                return self.group_order(GroupOrder::Move(pos));
            }
        }
        let hit = self.click_unit(
            world,
            state.player,
            pos,
            cursor[1] < view.center(pos)[1],
            button,
        );
        let hit = self.actor_hit(&view, world, state.player, cursor, hit);
        if button == MouseButton::Right
            && hit.is_some_and(|u| {
                u.player() != state.player && !world.hostile(state.player, u.player())
            })
        {
            return Err("Cannot attack an allied unit".into());
        }
        if button == MouseButton::Right
            && world.tutorial_ed2()
            && let Some(target) = hit
            && !self.selected.is_empty()
        {
            let actions: Vec<_> = self
                .selected
                .iter()
                .copied()
                .filter(|&id| {
                    world
                        .unit(id)
                        .is_some_and(|u| world.salvage_action(u, target))
                })
                .map(|unit| Command::Attack {
                    unit,
                    target: target.id(),
                })
                .collect();
            if !actions.is_empty() {
                return self.queue(&actions);
            }
            if target.player() != state.player {
                return Err("Use ion tank first, then repairer on disabled targets".into());
            }
        }
        if button == MouseButton::Right
            && let Some(unit) = world.lc4_hacker()
            && self.selected.contains(&unit)
            && let Some(hq) =
                hit.filter(|u| Some(u.id()) == world.lc4_hq() && u.player() != state.player)
        {
            // A mixed selection should capture the target without ordering
            // the escort to destroy it at the same time.
            return self.queue(&[Command::Attack {
                unit,
                target: hq.id(),
            }]);
        }
        if button == MouseButton::Right
            && world.ed3()
            && let Some(target) = hit.filter(|u| u.player() == state.player && u.is_outpost())
            && self
                .selected
                .iter()
                .any(|&id| world.unit(id).is_some_and(|u| world.repairer(u)))
        {
            let commands = self.repair_orders(world, target);
            return self.queue(&commands);
        }
        if button == MouseButton::Left {
            self.placing = None;
            self.advance = None;
            self.orbital = None;
            let friendly = hit.filter(|u| u.player() == state.player);
            if let Some(unit) = friendly
                && unit.building().is_none()
                && !state.auto
                && state.playback.is_none()
                && state.game.objective() == crate::Objective::None
                && !state.finished()
            {
                let repeated = clicks.release(unit.id(), cursor, self.shift, presentation_time());
                self.clicks = clicks;
                if repeated {
                    let stacks = view.stacks(world, state.player);
                    self.selected.retain(|&id| {
                        self.shift && world.unit(id).is_some_and(|u| u.building().is_none())
                    });
                    self.selected.insert(unit.id());
                    for other in world.units().filter(|u| {
                        u.player() == state.player
                            && u.layer() == unit.layer()
                            && unit.same_vehicle_type(u)
                    }) {
                        if view.on_board(&c, view.placement(other, &stacks).0) {
                            self.selected.insert(other.id());
                        }
                    }
                    return Ok(());
                }
            }
            selection::toggle(&mut self.selected, world, friendly, self.shift);
        } else if button == MouseButton::Right && self.selected.len() > 1 {
            let order = hit
                .filter(|u| u.player() != state.player)
                .map_or(GroupOrder::Move(pos), |u| GroupOrder::Attack(u.id()));
            self.group_order(order)?;
        } else if button == MouseButton::Right
            && let Some(unit) = self.single()
        {
            let selected = world.unit(unit).ok_or("Selected unit unavailable")?;
            // Dry vehicles can still maneuver or hold a target until a
            // courier arrives. Only an immobile defense needs this notice.
            if selected.building().is_some()
                && crate::terminal::empty_defense(selected, state.player)
            {
                return Err(scene::resupply_help(world, selected).into());
            }
            if crate::terminal::fixed_defense(selected) {
                return Err("This defense fires automatically while powered".into());
            }
            let command = if let Some(building) = self.placing {
                Command::Construct {
                    unit,
                    at: pos,
                    building,
                }
            } else if let Some(enemy) = hit.filter(|u| u.player() != state.player) {
                if !selection::can_fire(world, selected, enemy) {
                    return Err(if enemy.airborne() {
                        "Airborne target. Select an anti-air weapon"
                    } else {
                        "Select a unit with a ground weapon"
                    }
                    .into());
                }
                Command::Attack {
                    unit,
                    target: enemy.id(),
                }
            } else if selected.player() == state.player
                && let Some(stock) = world.courier_load(unit)
                && let Some(site) = hit.filter(|u| {
                    u.player() == state.player
                        && (u.is_supply_center() || u.placed_ammo().is_some())
                })
            {
                // Resolve against the visible tick. Peers receive an ordinary
                // move and never need to repeat a local landing search.
                let to = world
                    .supply_landing(state.player, unit, site.id())
                    .ok_or_else(|| {
                        if site.is_supply_center() && stock == World::COURIER_ROOM {
                            "Courier already full"
                        } else if site.is_supply_center() && !world.powered(site.id()) {
                            "Supply center needs power"
                        } else if !site.is_supply_center()
                            && !site.can_receive_ammo(World::COURIER_ROOM)
                        {
                            "Unit already fully supplied"
                        } else if !site.is_supply_center() && !site.can_receive_ammo(stock) {
                            "Load the courier at a supply center first"
                        } else if site.travel_progress() > 0 {
                            "Stop the recipient before choosing a landing"
                        } else {
                            "No suitable visible landing tile for this target"
                        }
                    })?;
                Command::Move { unit, to }
            } else {
                // A carrier targets a mine. UCS tanks collect at a deposit
                // and deliver to a friendly factory as in skirmishes.
                let harvest = if selected.is_carrier() && !world.tutorial_ucs() {
                    hit.is_some_and(|u| {
                        u.player() == state.player && u.building() == Some(Building::Mine)
                    })
                } else {
                    self.camera.layer == moon2510::mission::Layer::Surface
                        && !world.lc()
                        && !world.ed3()
                        && !world.ed5()
                        && !world.ed6()
                        && !world.ed7()
                        && !world.ed8()
                        && !world.ed9()
                        && !world.ed10()
                        && (world.tutorial_ucs() && selected.is_carrier()
                            || !world.tutorial_ucs()
                                && !scene::construction_grid(world, state.player)
                                && !world.ucs5()
                                && !world.ucs6()
                                && !world.ucs7()
                                && !world.ucs8()
                                && !world.ucs9()
                                && !world.ucs10()
                            || (world.siege()
                                || world.ucs5()
                                || world.ucs6()
                                || world.ucs7()
                                || world.ucs8()
                                || world.ucs9()
                                || world.ucs10())
                                && state.player == crate::Player(1)
                                && world.siege_escort(unit).is_none())
                        && !selected.is_builder()
                        && !selected.is_ship()
                        && !selected.is_aircraft()
                        && selected.building().is_none()
                        && world.visible(state.player, pos)
                        && (world.resources(pos) > 0
                            || (selected.cargo() > 0
                                && world
                                    .land()
                                    .point(pos.x, pos.y)
                                    .is_some_and(|p| p.resources > 0)))
                };
                if harvest {
                    Command::Harvest { unit, at: pos }
                } else {
                    Command::Move { unit, to: pos }
                }
            };
            self.queue(&[command])?;
            self.placing = None;
            self.orbital = None;
        }
        Ok(())
    }

    fn factory_label(&self, state: &Match) -> Option<&str> {
        let world = self.visible_world(state);
        let label = scene::FactoryLabel::current(world, state.player);
        match label {
            scene::FactoryLabel::Product(alternate) => Some(self.product_label(alternate)),
            scene::FactoryLabel::Owner(_) => self
                .factory_keys
                .get(&label)
                .map(String::as_str)
                .or_else(|| crate::terminal::placed_vehicle(world, state.player)),
        }
    }

    // Saved matches can run with symbols only, without the local PAR names.
    fn product_label(&self, alternate: bool) -> &str {
        self.factory_keys
            .get(&scene::FactoryLabel::Product(alternate))
            .map(String::as_str)
            .unwrap_or(if alternate { "ALTERNATE" } else { "DEFAULT" })
    }

    fn zoom(&mut self, factor: f32) {
        self.camera.zoom = self.camera.scaled(factor);
    }

    fn escape_leaves_match(&self) -> bool {
        !self.help_open
            && !self.dock.menu
            && !self.bookmarks.open
            && (self.advance.is_none() && self.placing.is_none() && self.orbital.is_none()
                || self.viewing_results())
    }

    fn key(&mut self, key: KeyCode) -> Result<()> {
        if matches!(
            key,
            KeyCode::ShiftLeft
                | KeyCode::ShiftRight
                | KeyCode::ControlLeft
                | KeyCode::ControlRight
                | KeyCode::SuperLeft
                | KeyCode::SuperRight
                | KeyCode::AltLeft
                | KeyCode::AltRight
        ) {
            return Ok(());
        }
        self.clicks = selection::Clicks::default();
        if key == KeyCode::F12 {
            return self.capture_window();
        }
        self.grab = None;
        if self.help_open {
            if matches!(key, KeyCode::Escape | KeyCode::F1) {
                self.help_open = false;
            } else if key == KeyCode::Tab && !self.watching() {
                self.help_more = !self.help_more;
            }
            return Ok(());
        }
        if self.dock.menu {
            if self.roster_key(key) {
                return Ok(());
            }
            if key == KeyCode::KeyN && self.selection_frame().is_some() {
                self.close_menu();
                return self.next_vehicle();
            }
            if key == KeyCode::KeyO {
                self.open_options();
                return Ok(());
            }
            if !self.menu_key(key) {
                return Ok(());
            }
            self.close_menu();
            if key == KeyCode::End {
                self.ask_leave();
                return Ok(());
            }
            if key == KeyCode::Escape {
                return Ok(());
            }
        }
        if key == KeyCode::Slash
            && self.interface.is_some()
            && !self.bookmarks.open
            && !self.viewing_results()
        {
            self.dock.diagnostic = !self.dock.diagnostic;
            self.drag_start = None;
            self.panning_map = false;
            return Ok(());
        }
        if key == KeyCode::F1
            && !self.bookmarks.open
            && !self.viewing_results()
            && let Some(state) = &self.state
            && state.game.objective() == crate::Objective::None
            && (self.watching() || (!state.auto && !state.finished() && state.playback.is_none()))
        {
            self.help_open = true;
            self.help_more = false;
            self.drag_start = None;
            self.panning_map = false;
            // A help panel must never block another player's turn.
            if state.peer.is_none() {
                self.running = false;
                self.inspecting_tick = self.watching();
            }
            return Ok(());
        }
        if self.bookmarks.open || matches!(key, KeyCode::F5 | KeyCode::F6 | KeyCode::F9) {
            return self.bookmark_key(key);
        }
        if key == KeyCode::F7 {
            return self.open_save_dialog();
        }
        if key == KeyCode::F8 {
            if self.exchange.is_some() {
                self.save_after_exchange = true;
                self.notice = Some("Saving after turn confirmation".into());
                return Ok(());
            }
            return self.quicksave();
        }
        if key == KeyCode::F4 {
            if self.results().is_some() {
                self.results_hidden = !self.results_hidden;
                self.drag_start = None;
            }
            return Ok(());
        }
        if self.viewing_results() {
            self.results_page = match key {
                KeyCode::Tab => self.results_page.next(self.shift),
                KeyCode::ArrowLeft => self.results_page.next(true),
                KeyCode::ArrowRight => self.results_page.next(false),
                _ => return Ok(()),
            };
            return Ok(());
        }
        if matches!(
            key,
            KeyCode::Semicolon | KeyCode::Quote | KeyCode::Backslash
        ) {
            if self.camera.layer == moon2510::mission::Layer::Tunnel {
                self.notice = Some("SURFACE CAMERA ONLY".into());
                return Ok(());
            }
            self.camera.perspective = true;
            let degrees = self.camera.yaw.to_degrees().round() as i32;
            let next = match key {
                KeyCode::Semicolon => degrees - 15,
                KeyCode::Quote => degrees + 15,
                _ => 0,
            }
            .rem_euclid(360);
            self.camera.yaw = (next as f32).to_radians();
            self.drag_start = None;
            self.grab = None;
            self.notice = Some(format!("CAMERA   {next} DEG"));
            return Ok(());
        }
        if key == KeyCode::Backquote {
            self.camera.perspective = !self.camera.perspective;
            self.drag_start = None;
            self.notice = Some(
                if self.camera.perspective {
                    "PERSPECTIVE"
                } else {
                    "OVERHEAD"
                }
                .into(),
            );
            return Ok(());
        }
        if key == KeyCode::F10 {
            self.notice = Some(
                if self.model.is_none() {
                    "TACTICAL SYMBOLS   NO MODELS LOADED"
                } else {
                    self.symbols_only = !self.symbols_only;
                    if self.symbols_only {
                        "TACTICAL SYMBOLS"
                    } else {
                        "MODELS AT CLOSE ZOOM"
                    }
                }
                .into(),
            );
            return Ok(());
        }
        if matches!(key, KeyCode::F2 | KeyCode::F3) {
            return self.camera_shortcut(key);
        }
        if self.at_home_replay_end() && matches!(key, KeyCode::Comma | KeyCode::PageUp) {
            self.replay_hud_hidden = false;
            if key == KeyCode::PageUp {
                self.inspect_turn(false);
            } else {
                self.inspect_tick(false);
            }
            return Ok(());
        }
        if self.watching() {
            match key {
                KeyCode::KeyH => {
                    self.replay_hud_hidden = !self.replay_hud_hidden;
                    self.drag_start = None;
                    self.panning_map = false;
                    return Ok(());
                }
                KeyCode::BracketLeft | KeyCode::BracketRight => {
                    self.switch_viewer(key == KeyCode::BracketRight);
                    return Ok(());
                }
                KeyCode::PageUp | KeyCode::PageDown => {
                    self.inspect_turn(key == KeyCode::PageDown);
                    return Ok(());
                }
                KeyCode::Comma | KeyCode::Period => {
                    self.inspect_tick(key == KeyCode::Period);
                    return Ok(());
                }
                KeyCode::Enter => {
                    self.running = !self.running;
                    self.inspecting_tick = !self.running;
                    self.next = presentation_time() + self.frame_time();
                    return Ok(());
                }
                _ => {}
            }
        }
        if matches!(key, KeyCode::BracketLeft | KeyCode::BracketRight) {
            self.camera_view(usize::from(key == KeyCode::BracketRight), self.assign_group);
            return Ok(());
        }
        if self.group_key(key) {
            return Ok(());
        }
        self.command_key(key)
    }

    fn command_key(&mut self, key: KeyCode) -> Result<()> {
        if let Some(active) = self.advance {
            let toggle = matches!(
                (active, key),
                (Advance::AttackMove, KeyCode::KeyA) | (Advance::Patrol, KeyCode::KeyQ)
            );
            match key {
                _ if toggle || matches!(key, KeyCode::Backspace | KeyCode::Escape) => {
                    self.advance = None;
                    return Ok(());
                }
                KeyCode::Home | KeyCode::KeyL | KeyCode::KeyE | KeyCode::KeyS => {
                    self.advance = None
                }
                _ => {}
            }
        }
        if matches!(
            key,
            KeyCode::KeyL | KeyCode::KeyE | KeyCode::Digit1 | KeyCode::KeyG
        ) && self.layer_key(key)?
        {
            return Ok(());
        }
        if self.orbital_key(key)? {
            return Ok(());
        }
        if matches!(key, KeyCode::KeyG | KeyCode::KeyT) && self.gift_key(key)? {
            return Ok(());
        }
        if self.focus_builder_unit(key)? {
            return Ok(());
        }
        if key == KeyCode::KeyR {
            if let Some(rally) = self.selected_rally() {
                self.show_rally(rally);
                return Ok(());
            }
            if let Some(route) = self.selected_haul() {
                self.show_haul(route);
                return Ok(());
            }
        }
        if let Some(state) = &self.state
            && let Some(building) = scene::build_key(self.visible_world(state), key)
        {
            return self.choose_building(building);
        }
        let pan = match key {
            KeyCode::ArrowLeft => Some([-4., 0.]),
            KeyCode::ArrowRight => Some([4., 0.]),
            KeyCode::ArrowUp => Some([0., -4.]),
            KeyCode::ArrowDown => Some([0., 4.]),
            _ => None,
        };
        if let Some(delta) = pan
            && let Some(state) = &self.state
        {
            let [x, y] = self.board_focus(self.visible_world(state));
            let [dx, dy] = self.camera.camera_delta(delta);
            self.camera.focus = [x + dx, y + dy];
            self.camera.following = None;
        }
        match key {
            KeyCode::Home => {
                if let Some(state) = &self.state {
                    let mut camera = if self.review_back > 0 {
                        scene::Camera::new(self.visible_world(state), state.player)
                    } else {
                        scene::Camera::home(state, self.frame_index)
                    };
                    camera.zoom = self.camera.zoom;
                    camera.perspective = self.camera.perspective;
                    camera.yaw = self.camera.yaw;
                    self.camera = camera;
                    if state.game.world().tunnels_enabled() {
                        self.selected = camera.subject.into_iter().collect();
                        self.drag_start = None;
                        self.headings.observe(
                            self.visible_world(state),
                            state.player,
                            camera.layer,
                        );
                    }
                }
            }
            KeyCode::Enter => {
                self.running = !self.running;
                if self.frame_index == TICKS_PER_TURN {
                    self.next = presentation_time();
                }
            }
            KeyCode::Tab => {
                let requested = if self.shift {
                    Speed::Turbo
                } else {
                    Speed::Fast
                };
                self.set_speed(if self.speed == requested {
                    Speed::Normal
                } else {
                    requested
                });
            }
            KeyCode::Backspace | KeyCode::Escape if self.orbital.is_some() => self.orbital = None,
            KeyCode::Backspace | KeyCode::Escape if self.placing.is_some() => self.placing = None,
            KeyCode::Backspace => {
                if let Some(gesture) = self.undo.pop() {
                    self.inputs.truncate(gesture.range.start);
                }
            }
            KeyCode::Equal => self.zoom(1.25),
            KeyCode::Minus => self.zoom(0.8),
            KeyCode::KeyX
                if self
                    .state
                    .as_ref()
                    .is_some_and(|s| s.game.world().tutorial_ed2() && !s.auto && !s.finished()) =>
            {
                let unit = self.single().ok_or("Select the recycler or power plant")?;
                self.queue(&[Command::Produce { unit }])?;
            }
            KeyCode::KeyC => self.order_courier()?,
            KeyCode::KeyA => self.begin_advance(Advance::AttackMove)?,
            KeyCode::KeyQ => self.begin_advance(Advance::Patrol)?,
            KeyCode::KeyI => self.next_idle()?,
            KeyCode::KeyN => self.next_vehicle()?,
            KeyCode::KeyJ => self.toggle_idle_guard()?,
            KeyCode::KeyO => self.toggle_power()?,
            KeyCode::KeyY => self.toggle_sale()?,
            KeyCode::KeyU => {
                if let Some(state) = &self.state
                    && !state.auto
                    && state.playback.is_none()
                    && !state.finished()
                    && state.game.world().can_pause_production(state.player)
                {
                    let paused = !self.planned_production_pause(state.game.world(), state.player);
                    self.queue(&[Command::PauseProduction { paused }])?;
                }
            }
            KeyCode::KeyW
                if self.state.as_ref().is_some_and(|s| {
                    s.game.objective() == crate::Objective::None && !s.auto && !s.finished()
                }) =>
            {
                self.group_order(GroupOrder::Hold)?;
                self.advance = None;
                self.drag_start = None;
                self.placing = None;
            }
            KeyCode::KeyX => self.cancel_order()?,
            KeyCode::KeyV | KeyCode::KeyD => self.production_key(key)?,
            KeyCode::KeyB => {
                if let Some(state) = &self.state
                    && !state.auto
                    && !state.finished()
                {
                    let world = state.game.world();
                    if world.tutorial_ed3() {
                        if !world.freight_offered() {
                            return Err("Finish the landing zone and await clearance".into());
                        }
                        let unit = world
                            .units()
                            .find(|u| u.player() == state.player && u.is_builder())
                            .ok_or("No builder to dispatch")?
                            .id();
                        return self.queue(&[Command::Dispatch { unit }]);
                    }
                    let unit = self
                        .single()
                        .filter(|&id| {
                            world.unit(id).is_some_and(|u| u.production().is_some())
                                || world.lc4_lz() == Some(id)
                        })
                        .ok_or(if world.lc4() {
                            "Select the landing zone with 3"
                        } else if world.ucs7() {
                            "Select 3 factory, 5 airfield or 7 harbor"
                        } else {
                            "Select a factory or base first"
                        })?;
                    if world.is_airfield(unit) {
                        return Err("Press C to order a courier at this airfield".into());
                    }
                    self.queue(&[Command::Produce { unit }])?;
                }
            }
            KeyCode::KeyS => {
                self.placing = None;
                self.orbital = None;
                if let Some(unit) = self.single() {
                    self.queue(&[Command::Stop { unit }])?;
                } else if !self.selected.is_empty() {
                    self.group_order(GroupOrder::Stop)?;
                }
            }
            _ => {}
        }
        if let Some(state) = &self.state {
            let land = state.game.world().land();
            self.camera.focus[0] = self.camera.focus[0].clamp(0., land.width() as f32);
            self.camera.focus[1] = self.camera.focus[1].clamp(0., land.height() as f32);
        }
        Ok(())
    }

    fn step_once(&mut self) -> Result<()> {
        if self.show_latest() {
            self.review_frame(0, TICKS_PER_TURN - 1);
            return Ok(());
        }
        self.running = false;
        self.inspecting_tick = false;
        self.next = presentation_time() + self.frame_time();
        self.drag_start = None;
        self.panning_map = false;
        self.submit()
    }

    fn submit(&mut self) -> Result<()> {
        // Playing forward through retained turns consumes no reader input,
        // emits no trace, and cannot change the session or its turn budget.
        if self.review_back > 0 {
            self.review_back -= 1;
            self.after_turn();
            return Ok(());
        }
        if self.bookmarks.open {
            return Ok(());
        }
        let Some(state) = &mut self.state else {
            return Ok(());
        };
        if state.finished() {
            return Ok(());
        }
        let commands = std::mem::take(&mut self.inputs);
        self.undo.clear();
        self.frame_index = TICKS_PER_TURN;
        if state.peer.is_some() {
            let mut state = self
                .state
                .take()
                .expect("the peer belongs to the current match");
            self.exchange_recording = state.recording.clone();
            self.links = state
                .peer
                .as_ref()
                .and_then(|peer| peer.handles().ok())
                .unwrap_or_default();
            self.exchange = Some(std::thread::spawn(move || {
                let result = state.advance(commands).map_err(|e| e.to_string());
                (state, result)
            }));
            if let Some(window) = &self.window {
                window.set_title("Moon2510 | Waiting for peers");
            }
        } else {
            if let Some(oldest) = state.playback.as_ref().and_then(|r| r.next_eviction()) {
                self.review_seed.absorb(oldest, self.model.as_deref());
            }
            let previous = state.game.world().tick();
            state.advance(commands)?;
            if state.game.world().tick() != previous {
                self.after_turn();
            }
        }
        Ok(())
    }

    fn after_turn(&mut self) {
        self.results_hidden = false;
        self.results_page = scene::results::Page::default();
        self.show_frame(0);
        self.next = presentation_time() + self.frame_time();
        if let Some(window) = &self.window {
            window.request_redraw();
        }
    }

    fn show_frame(&mut self, index: usize) {
        self.frame_index = index;
        let _ = self.replacement_sites.take();
        self.phase = 1.;
        if let Some(state) = &self.state {
            // A confirmed casualty can still be alive in earlier frames.
            let world = self.visible_world(state);
            if state.game.objective() == crate::Objective::None
                && self.camera.following.is_some()
                && let Some(id) = self.camera.subject
            {
                if let Some(unit) = world
                    .unit(id)
                    .filter(|u| u.player() == state.player && u.layer() == self.camera.layer)
                {
                    self.camera.focus =
                        [f32::from(unit.pos().x) + 0.5, f32::from(unit.pos().y) + 0.5];
                } else {
                    // Leave the camera where the subject was last seen.
                    self.camera.following = None;
                    self.camera.subject = None;
                }
            }
            let tracked = self
                .single()
                .or_else(|| self.camera.following.and(self.camera.subject));
            if let Some(u) = tracked
                .and_then(|id| world.unit(id))
                .filter(|u| u.player() == state.player && u.layer() != self.camera.layer)
            {
                self.camera.layer = u.layer();
                self.camera.focus = [f32::from(u.pos().x) + 0.5, f32::from(u.pos().y) + 0.5];
                self.drag_start = None;
            }
            self.headings.observe_placed(
                world,
                state.player,
                self.camera.layer,
                self.model.as_deref(),
            );
            self.selected.retain(|&id| {
                world
                    .unit(id)
                    .is_some_and(|u| u.layer() == self.camera.layer)
            });
            if self.selected.is_empty() {
                self.placing = None;
            }
            if self.advance.is_some()
                && (self.displayed_finished(state) || !self.can_attack_move(world, state.player))
            {
                self.advance = None;
            }
            if self.presentation_finished() {
                self.help_open = false;
                self.running = false;
            }
        }
        #[cfg(feature = "sound")]
        self.observe_sound_tick();
        self.finish_bookmark();
    }

    // A bounded replay remains interactive through the last frame.
    // A live game stops when the outcome or turn limit comes into view.
    fn presentation_finished(&self) -> bool {
        self.review_back == 0
            && self.state.as_ref().is_some_and(|state| {
                state.finished() && (state.playback.is_some() || self.displayed_finished(state))
            })
            && !self.watching()
    }

    fn set_speed(&mut self, speed: Speed) {
        if self.state.as_ref().is_some_and(|s| s.peer.is_none()) && self.speed != speed {
            self.speed = speed;
            self.phase = 1.;
            self.headings.settle();
            if self.running || self.frame_index < TICKS_PER_TURN {
                self.next = presentation_time() + self.frame_time();
            }
        }
    }

    fn frame_time(&self) -> Duration {
        Duration::from_secs(1) / (TICKS_PER_SECOND * self.speed as u32)
    }

    // At 20 ticks per second, present each observed step at three
    // positions. Finish before the turn boundary can block on a peer.
    // A late redraw skips missed samples without delaying the next tick.
    fn motion_sample(&self, now: Instant) -> (f32, Instant) {
        if self.speed != Speed::Normal
            || self.inspecting_tick
            || self.frame_index >= TICKS_PER_TURN
            || self.bookmarks.open
            || !self.headings.moving()
        {
            return (1., self.next);
        }
        let interval = self.frame_time() / 3;
        if now < self.next - 2 * interval {
            (1. / 3., self.next - 2 * interval)
        } else if now < self.next - interval {
            (2. / 3., self.next - interval)
        } else {
            (1., self.next)
        }
    }

    fn present(&mut self, now: Instant) -> Result<()> {
        if self.inspecting_tick {
            return Ok(());
        }
        // At 64x several whole turns fit between redraws. Submit each one
        // normally so inputs, bots, recordings and replay checks all run.
        // A slow turn is indivisible, but yield to input before the next.
        let turbo = self.speed == Speed::Turbo;
        let budget = (turbo && self.window.is_some())
            .then(|| presentation_time() + Duration::from_millis(8));
        let mut turns = 0;
        let mut redraw = false;
        while now >= self.next {
            if self.frame_index < TICKS_PER_TURN {
                self.show_frame(self.frame_index + 1);
                redraw = true;
                if self.frame_index < TICKS_PER_TURN {
                    self.next += self.frame_time();
                    if self.speed == Speed::Normal {
                        break;
                    }
                    continue;
                }
            }
            if !self.running || self.state.is_none() {
                break;
            }
            if turns >= MAX_TURNS_PER_POLL
                || turns > 0 && budget.is_some_and(|end| presentation_time() >= end)
            {
                // Rebase after a stall. Never seek ahead in the simulation.
                self.next = now + self.frame_time();
                break;
            }
            let due = self.next;
            self.submit()?;
            turns += 1;
            if self.frame_index == TICKS_PER_TURN || self.speed == Speed::Normal {
                // No new frames on replay EOF or while waiting for peers.
                break;
            }
            self.next = due + self.frame_time();
            if !turbo {
                if now.duration_since(due) >= self.frame_time() * TICKS_PER_TURN as u32 {
                    self.next = now + self.frame_time();
                }
                break;
            }
        }
        if self.presentation_finished() {
            // EOF can change the HUD without adding a new frame.
            redraw |= self.running
                && self
                    .state
                    .as_ref()
                    .is_some_and(|s| self.can_return_to_menu(s));
            self.running = false;
        }
        if redraw && let Some(window) = &self.window {
            window.request_redraw();
        }
        Ok(())
    }

    fn join_exchange(&mut self) -> Result<ExchangeResult> {
        let job = self.exchange.take().ok_or("no pending network turn")?;
        self.exchange_recording = None;
        self.links.clear();
        self.leave_asked = None;
        job.join().map_err(|_| "network worker stopped".into())
    }

    fn accept_turn(&mut self, state: Match) {
        self.state = Some(state);
        if std::mem::take(&mut self.save_after_exchange)
            && let Err(e) = self.quicksave()
        {
            self.notice = Some(e.to_string());
        }
    }

    fn finish_exchange(&mut self) -> Result<()> {
        let (state, result) = self.join_exchange()?;
        if let Err(message) = result {
            let rescue = rescue::Rescue::capture(&state, &message)
                .map_err(|e| format!("{message}. Could not capture recovery data: {e}"))?;
            let Some(rescue) = rescue else {
                return Err(message.into());
            };
            self.running = false;
            self.held.clear();
            self.save_after_exchange = false;
            self.error = Some(message.into());
            self.rescue = Some(rescue);
            if let Some(window) = &self.window {
                window.set_title("Moon2510 | Network turn stopped");
                window.request_redraw();
            }
            return Ok(());
        }
        self.accept_turn(state);
        if let Some(window) = &self.window {
            window.set_title("Moon2510");
        }
        self.after_turn();
        if self.dock.leave == interface::Leave::AfterExchange {
            self.dock.leave = interface::Leave::Playing;
            self.ask_leave();
        }
        Ok(())
    }

    fn finish_menu_return(self) -> Result<()> {
        if self.dock.leave != interface::Leave::Accepted || self.exchange.is_some() {
            return Err("Cannot leave before confirming the current turn".into());
        }
        if self.rescue.is_some() && self.state.is_none() {
            // Recovery already closed this link. Leave the diagnostic in
            // the log but do not try to finish or save an unconfirmed turn.
            if let Some(error) = self.error {
                eprintln!("Network session ended: {error}");
            }
            return Ok(());
        }
        drop(result(self)?);
        Ok(())
    }

    fn poll(&mut self, events: &ActiveEventLoop) -> Result<()> {
        self.poll_export();
        self.abandon_stalled_turn(presentation_time());
        if self.exchange.as_ref().is_some_and(|job| job.is_finished()) {
            self.finish_exchange()?;
        }
        if self.rescue.is_some() {
            events.set_control_flow(ControlFlow::Wait);
            return Ok(());
        }
        self.present(presentation_time())?;
        let now = presentation_time();
        let (phase, deadline) = self.motion_sample(now);
        let moving = self.poll_edge(now);
        if (moving || phase != self.phase)
            && let Some(window) = &self.window
        {
            window.request_redraw();
        }
        match self.next_poll(deadline) {
            Some(flow) => events.set_control_flow(self.with_edge_wake(flow)),
            None => events.exit(),
        }
        Ok(())
    }

    // Wake the window for camera motion even on a paused frame. A redraw
    // event alone must never trigger an unbounded redraw loop.
    fn poll_edge(&mut self, now: Instant) -> bool {
        if !self.edge.enabled {
            self.edge.reset();
            self.edge_wake = None;
            return false;
        }
        if self.edge_wake.is_some_and(|due| now < due) {
            return false;
        }
        self.edge_wake = None;
        if let Some(size) = self.cursor_size
            && self.edge_scroll(now, size)
        {
            self.edge_wake = Some(now + Duration::from_millis(16));
            return true;
        }
        false
    }

    fn with_edge_wake(&self, flow: ControlFlow) -> ControlFlow {
        match (flow, self.edge_wake) {
            (ControlFlow::Wait, Some(t)) => ControlFlow::WaitUntil(t),
            (ControlFlow::WaitUntil(due), Some(t)) => ControlFlow::WaitUntil(due.min(t)),
            _ => flow,
        }
    }

    // Games opened from the home menu keep the final frame. Standalone
    // sessions still exit on reaching the requested limit.
    fn next_poll(&self, deadline: Instant) -> Option<ControlFlow> {
        if self.frame_index == TICKS_PER_TURN
            && self.review_back == 0
            && !self.bookmarks.open
            && self
                .state
                .as_ref()
                .is_some_and(|s| s.remaining == 0 && !self.can_return_to_menu(s))
        {
            return None;
        }
        Some(if self.exchange.is_some() {
            ControlFlow::WaitUntil(presentation_time() + Duration::from_millis(10))
        } else if !self.inspecting_tick && (self.running || self.frame_index < TICKS_PER_TURN) {
            // Batch high-speed ticks instead of waking the renderer 1,280
            // times per second. Input events can still wake it immediately.
            ControlFlow::WaitUntil(if self.speed == Speed::Turbo && self.running {
                self.next + Duration::from_millis(15)
            } else {
                deadline
            })
        } else if self.frame_export.is_some() {
            ControlFlow::WaitUntil(presentation_time() + Duration::from_millis(40))
        } else {
            ControlFlow::Wait
        })
    }

    fn make_window(events: &ActiveEventLoop) -> Result<Arc<Window>> {
        let attributes = Window::default_attributes()
            .with_title("Moon2510")
            .with_inner_size(LogicalSize::new(1200, 740))
            .with_min_inner_size(LogicalSize::new(800, 500));
        Ok(Arc::new(events.create_window(attributes)?))
    }

    fn attach(&mut self, window: Arc<Window>) -> Result<()> {
        self.focused = window.has_focus();
        self.gpu = Some(gpu::Gpu::new(
            window.clone(),
            self.terrain.clone(),
            self.model.clone(),
        )?);
        window.request_redraw();
        self.window = Some(window);
        Ok(())
    }

    fn accept_pointer(&mut self, event: &WindowEvent, size: PhysicalSize<u32>) -> bool {
        if matches!(
            event,
            WindowEvent::MouseWheel { .. }
                | WindowEvent::PinchGesture { .. }
                | WindowEvent::RotationGesture { .. }
                | WindowEvent::MouseInput {
                    button: MouseButton::Middle | MouseButton::Right,
                    ..
                }
        ) {
            self.clicks = selection::Clicks::default();
        }
        if let WindowEvent::Focused(focused) = event {
            self.focused = *focused;
        }
        if update_cursor(event, size, &mut self.cursor, &mut self.cursor_size) {
            self.edge_wake = None;
            self.edge.reset();
            self.clicks = selection::Clicks::default();
            self.panning_map = false;
            self.grab = None;
            self.drag_start = None;
        }
        self.cursor_size.is_some()
            || !matches!(
                event,
                WindowEvent::MouseInput { .. }
                    | WindowEvent::MouseWheel { .. }
                    | WindowEvent::PinchGesture { .. }
                    | WindowEvent::RotationGesture { .. }
            )
    }

    fn redraw(&mut self, events: &ActiveEventLoop, size: PhysicalSize<u32>) -> Result<()> {
        // Input uses the last drawn sample, even between redraws.
        self.phase = self.motion_sample(presentation_time()).0;
        let mut c = Canvas::new(size.width, size.height);
        if let Some(rescue) = &mut self.rescue {
            c.from_home = self.dock.leave != interface::Leave::Disabled;
            if let Some(ui) = &self.interface {
                c.attach_interface(ui);
            }
            rescue.draw(&mut c);
        } else if let Some(state) = &self.state {
            self.frame(&mut c, state);
        } else {
            return Ok(());
        }
        if let Some(window) = self.window.as_ref() {
            self.pointer_style.update(events, window, &c);
        }
        if let Some(gpu) = &mut self.gpu {
            let presented = gpu.draw(&c)?;
            #[cfg(feature = "sound")]
            self.play_presented_sounds(&c, presented);
            #[cfg(not(feature = "sound"))]
            let _ = presented;
        }
        Ok(())
    }

    // A HUD click can set a notice through the same handlers as a shortcut.
    // Keep that feedback through the corresponding mouse release.
    fn finish_input(&mut self, result: Result<()>) {
        if let Err(error) = result {
            self.notice = Some(error.to_string());
        }
    }

    fn fail(&mut self, events: &ActiveEventLoop, error: Box<dyn std::error::Error>) {
        self.error = Some(error);
        events.exit();
    }
}

impl ApplicationHandler for App {
    fn resumed(&mut self, events: &ActiveEventLoop) {
        if self.window.is_none()
            && let Err(e) = Self::make_window(events).and_then(|window| self.attach(window))
        {
            self.fail(events, e);
        }
    }

    fn window_event(&mut self, events: &ActiveEventLoop, _id: WindowId, event: WindowEvent) {
        if events.exiting() {
            return;
        }
        let Some(window) = self.window.clone() else {
            return;
        };
        if let Some(rescue) = &mut self.rescue
            && rescue.pointer(&event, std::path::Path::new("."))
        {
            if rescue.reopening && self.dock.leave != interface::Leave::Disabled {
                self.dock.leave = interface::Leave::Accepted;
            }
            window.request_redraw();
            return;
        }
        // Fullscreen belongs to the window. Save As, Options and the
        // leave prompt must keep their state when the surface resizes.
        let shortcut = match &event {
            WindowEvent::KeyboardInput {
                event,
                is_synthetic,
                ..
            } => shortcut_key(event.physical_key, event.state, event.repeat, *is_synthetic),
            _ => None,
        };
        if shortcut == Some(KeyCode::F11) {
            toggle_fullscreen(&window);
            return;
        }
        if self.hold_input(&event, shortcut) {
            return;
        }
        let size = window.inner_size();
        if !self.accept_pointer(&event, size) {
            return;
        }
        if self.options_event(&event, size) || self.save_event(&event, size) {
            window.request_redraw();
            return;
        }
        if self.dock.leave == interface::Leave::Confirm {
            match &event {
                WindowEvent::KeyboardInput { .. } => {
                    if let Some(key) = shortcut {
                        self.leave_key(key);
                        window.request_redraw();
                    }
                    return;
                }
                WindowEvent::MouseInput {
                    button: MouseButton::Left,
                    state: ElementState::Pressed,
                    ..
                } => {
                    let mut c = Canvas::new(size.width, size.height);
                    let point = self.cursor.map(|v| v / c.scale);
                    if let Some(key) = self.leave_dialog(&mut c, point) {
                        self.leave_key(key);
                    }
                    window.request_redraw();
                    return;
                }
                WindowEvent::MouseInput { .. }
                | WindowEvent::MouseWheel { .. }
                | WindowEvent::PinchGesture { .. }
                | WindowEvent::RotationGesture { .. } => return,
                _ => {}
            }
        }
        if matches!(
            &event,
            WindowEvent::MouseInput {
                state: ElementState::Pressed,
                ..
            }
        ) {
            self.notice = None;
        }
        let result = match event {
            WindowEvent::CloseRequested => {
                events.exit();
                return;
            }
            WindowEvent::Resized(size) => {
                if let Some(gpu) = &mut self.gpu {
                    gpu.resize(size);
                }
                Ok(())
            }
            WindowEvent::Occluded(_hidden) => {
                #[cfg(feature = "sound")]
                self.sound_gate.occluded(_hidden);
                Ok(())
            }
            WindowEvent::RedrawRequested => {
                if let Err(e) = self.redraw(events, size) {
                    self.fail(events, e);
                }
                return;
            }
            WindowEvent::KeyboardInput { .. } => {
                let Some(key) = shortcut else {
                    return;
                };
                if let Some(rescue) = &mut self.rescue {
                    match key {
                        KeyCode::Escape if self.dock.leave != interface::Leave::Disabled => {
                            self.dock.leave = interface::Leave::Accepted;
                        }
                        KeyCode::Escape => events.exit(),
                        KeyCode::KeyR
                            if self.dock.leave != interface::Leave::Disabled
                                && rescue.request_setup() =>
                        {
                            self.dock.leave = interface::Leave::Accepted;
                        }
                        KeyCode::F7 => {
                            rescue.save_in(std::path::Path::new("."));
                            window.request_redraw();
                        }
                        _ => {}
                    }
                    return;
                }
                if key == KeyCode::Escape && self.escape_leaves_match() {
                    if matches!(
                        self.dock.leave,
                        interface::Leave::Playing | interface::Leave::AfterExchange
                    ) {
                        self.ask_leave();
                        window.request_redraw();
                        return;
                    }
                    events.exit();
                    return;
                }
                // Preserve the current HUD through the capture draw.
                if key != KeyCode::F12 {
                    self.notice = None;
                }
                // Invalid input can be corrected. A failed turn can include
                // a desync or a recording I/O error and must stop the match.
                if key == KeyCode::Space
                    && !self.bookmarks.open
                    && !self.help_open
                    && !self.dock.menu
                    && !self.viewing_results()
                {
                    if let Err(error) = self.step_once() {
                        self.fail(events, error);
                        return;
                    }
                    Ok(())
                } else {
                    self.keyboard_action(key, size)
                }
            }
            WindowEvent::ScaleFactorChanged { .. } => {
                window.request_redraw();
                return;
            }
            WindowEvent::CursorMoved { .. }
            | WindowEvent::CursorLeft { .. }
            | WindowEvent::Focused(_)
                if self.rescue.is_some() =>
            {
                window.request_redraw();
                return;
            }
            _ if self.rescue.is_some() => return,
            WindowEvent::CursorMoved { .. } => {
                if self.grab.is_some() {
                    self.pan_board(size);
                } else {
                    self.pan_minimap(size);
                }
                window.request_redraw();
                return;
            }
            WindowEvent::CursorLeft { .. } => {
                window.request_redraw();
                return;
            }
            WindowEvent::ModifiersChanged(modifiers) => {
                self.shift = modifiers.state().shift_key();
                self.show_range = modifiers.state().alt_key();
                window.request_redraw();
                self.assign_group = modifiers.state().control_key()
                    || cfg!(target_os = "macos") && modifiers.state().super_key();
                return;
            }
            WindowEvent::Focused(false) => {
                self.shift = false;
                self.show_range = false;
                self.assign_group = false;
                self.advance = None;
                Ok(())
            }
            WindowEvent::MouseInput {
                state: ElementState::Pressed,
                button,
                ..
            } if self.help_open => self.click(size, button),
            WindowEvent::MouseInput {
                button: MouseButton::Middle,
                state,
                ..
            } => {
                self.middle_button(size, state.is_pressed());
                Ok(())
            }
            WindowEvent::MouseInput { .. } if self.grab.is_some() => return,
            WindowEvent::MouseInput {
                button: MouseButton::Left,
                state,
                ..
            } => {
                if state.is_pressed() && self.step_pressed(size) {
                    self.clicks = selection::Clicks::default();
                    if let Err(error) = self.step_once() {
                        self.fail(events, error);
                        return;
                    }
                    Ok(())
                } else {
                    self.select_button(size, state)
                }
            }
            WindowEvent::MouseInput {
                state: ElementState::Pressed,
                button,
                ..
            } => {
                self.drag_start = None;
                self.panning_map = false;
                self.click(size, button)
            }
            WindowEvent::RotationGesture { delta, .. } => {
                self.rotate_gesture(size, delta);
                Ok(())
            }
            WindowEvent::PinchGesture { delta, .. } => {
                self.scroll(size, delta as f32 / 1.14f32.ln());
                Ok(())
            }
            WindowEvent::MouseWheel { delta, phase, .. } => {
                self.wheel_zoom(size, delta, phase, window.scale_factor());
                Ok(())
            }
            _ => return,
        };
        self.finish_input(result);
        window.request_redraw();
    }

    fn about_to_wait(&mut self, events: &ActiveEventLoop) {
        // Some backends still dispatch this callback after a close request.
        if events.exiting() {
            return;
        }
        if let Err(e) = self.poll(events) {
            self.fail(events, e);
            return;
        }
        // A replayed key can start the next exchange, which holds the rest.
        while let Some(event) = self.release_input() {
            let Some(id) = self.window.as_ref().map(|w| w.id()) else {
                return;
            };
            self.window_event(events, id, event);
        }
    }
}

#[derive(Default)]
pub(super) struct ReplayView {
    pub camera: Option<(u16, u16, f32)>,
    pub screenshot: Option<(u64, String)>,
    pub frames: Option<(u64, u64)>,
    pub effects: Option<(String, String)>,
    pub no_hud: bool,
}

pub(super) fn run(ready: crate::Prepared, view: ReplayView) -> Result<Match> {
    let mut app = if view.screenshot.is_some() || view.frames.is_some() {
        load_assets(ready, App::renderer)
    } else {
        with_assets(ready)
    };
    if let Some((x, y, zoom)) = view.camera {
        // A replay can begin following a unit. Release it like a manual
        // pan so its next move can't pull the requested tile off screen.
        app.camera.focus = [f32::from(x) + 0.5, f32::from(y) + 0.5];
        app.camera.zoom = zoom;
        app.camera.following = None;
        app.camera.subject = None;
        app.selected.clear();
    }
    if let Some((tick, path)) = view.screenshot {
        return export::screenshot(app, tick, std::path::Path::new(&path), view.no_hud);
    }
    if let Some((first, last)) = view.frames {
        return export::frames(app, first, last, view.no_hud, view.effects);
    }
    if view.no_hud {
        if !app.watching() {
            return Err("--window --no-hud requires an active skirmish replay".into());
        }
        app.replay_hud_hidden = true;
    }
    EventLoop::new()?.run_app(&mut app)?;
    result(app)
}

fn with_assets(mut ready: crate::Prepared) -> App {
    let dir = ready.sound.take();
    #[cfg(feature = "sound")]
    let effects_dir = dir
        .clone()
        .or_else(|| ready.wd_dir.as_ref()?.to_str().map(String::from));
    let rollback = ready.rolled_back_from.map(|from| {
        let tick = ready.state.game.world().tick();
        format!("Tick {from} rolled back to {tick}. Reissue orders.")
    });
    let mut app = load_assets(ready, App::new);
    if rollback.is_some() {
        app.notice = rollback;
    }
    #[cfg(feature = "sound")]
    let app = {
        app.sound_dir = effects_dir;
        if let Some(dir) = dir {
            match effects::Live::open(std::path::Path::new(&dir)) {
                Ok(sound) => app.sound = Some(sound),
                Err(e) => eprintln!("Continuing without sound effects: {e}"),
            }
        }
        app
    };
    #[cfg(not(feature = "sound"))]
    let _ = dir;
    app
}

fn load_assets(ready: crate::Prepared, create: fn(Match) -> App) -> App {
    let state = ready.state;
    let wd_dir = ready.wd_dir.as_deref();
    let mission = ready.mission.as_ref();
    let data = wd_dir.and_then(|dir| match crate::Archive::open(dir) {
        Ok(data) => Some(data),
        Err(error) => {
            eprintln!("Using procedural art: {error}");
            None
        }
    });
    let terrain = data.as_ref().and_then(|data| {
        match terrain::Terrain::load(data, state.game.world().land()) {
            Ok(tiles) => Some(Arc::new(tiles)),
            Err(error) => {
                eprintln!("Using procedural terrain: {error}");
                None
            }
        }
    });
    let model = data.as_ref().and_then(|data| {
        let loaded = if state.game.world().builder_skirmish() {
            models::Models::builders(data, &state.game)
        } else if let Some(roster) = mission {
            models::Models::load(data, &state.game, roster)
        } else if state.game.objective() == crate::Objective::None {
            // A restored match can have a frozen start and no deployment
            // roster. The map is a hint only. For a placement game the
            // model loader checks surviving units against the local roster.
            let map = ready
                .stock_member
                .as_deref()
                .and_then(|name| data.mission(name).ok())
                .filter(|(_, land)| land == state.game.world().land());
            if state.game.world().stock_skirmish_art() {
                let starts = map.as_ref().map_or(&[][..], |(m, _)| m.starts());
                models::Models::stock(data, &state.game, starts)
            } else {
                models::Models::load(data, &state.game, &map?.0)
            }
        } else {
            return None;
        };
        match loaded {
            Ok(model) => Some(Arc::new(model)),
            Err(error) => {
                eprintln!("Using procedural unit symbols: {error}");
                None
            }
        }
    });
    let model = if wd_dir.is_none() {
        models::Models::built_in(&state.game).map(Arc::new)
    } else {
        model
    };
    let factory_keys = data
        .as_ref()
        .and_then(|data| scene::factory_keys(data, &state))
        .unwrap_or_default();
    let interface = data.as_ref().and_then(|data| interface::load(data, &state));
    drop(data);
    let mut app = create(state);
    app.interface = interface;
    app.factory_keys = factory_keys;
    app.camera.perspective = ready.yaw.is_some() || terrain.is_some() && model.is_some();
    app.camera.yaw = f32::from(ready.yaw.unwrap_or(0)).to_radians();
    // A public roster may list dozens of fixed guns before the first
    // vehicle. Start with a controllable hull near the player's base.
    if app.camera.perspective
        && let Some(state) = &app.state
        && state.game.objective() == crate::Objective::None
        && let Some(selected) = app.single().and_then(|id| state.game.world().unit(id))
        && selected.building().is_some()
        && let Some((_, start)) = state
            .game
            .world()
            .units()
            .filter(|u| u.player() == state.player && u.layer() == app.camera.layer)
            .filter_map(|u| {
                if u.building().is_none() && (u.is_builder() || !crate::terminal::unarmed(u)) {
                    Some((0, u.id()))
                } else if u.is_factory() && !state.game.world().is_airfield(u.id()) {
                    Some((1, u.id()))
                } else {
                    None
                }
            })
            .min()
    {
        app.selected = [start].into();
    }
    if app.camera.perspective
        && app.camera.following.is_none()
        && let Some(state) = &app.state
        && let Some(unit) = app
            .selected
            .first()
            .and_then(|id| state.game.world().unit(*id))
        && !crate::terminal::fixed_defense(unit)
    {
        app.camera.focus = scene::symbol(unit).0;
    }
    app.terrain = terrain;
    if let Some(models) = model.as_deref().filter(|m| !m.opening.is_empty())
        && let Some(state) = &app.state
    {
        // The first observation predates local artwork. Replace it before
        // presenting the opening frame, including offline replay exports.
        app.headings = facing::Headings::default();
        app.headings.observe_placed(
            state.game.world(),
            state.player,
            app.camera.layer,
            Some(models),
        );
    }
    app.model = model;
    app
}

fn result(mut app: App) -> Result<Match> {
    let export = app.frame_export.take();
    // Resolve TCP confirmation first. A PNG error must never replace the
    // match result or promote a turn that was pending when we closed.
    let closed = closed_match(app);
    if let Some(job) = export {
        use std::io::Write;
        let _ = writeln!(std::io::stderr(), "{}", job.report());
    }
    closed
}

fn closed_match(mut app: App) -> Result<Match> {
    // The worker may have committed between the last poll and shutdown.
    // Collect that turn without presenting another frame or waiting on TCP.
    if app.error.is_none() && app.exchange.as_ref().is_some_and(JoinHandle::is_finished) {
        let (state, status) = app.join_exchange()?;
        status?;
        app.accept_turn(state);
    } else if let Some(writer) = app.exchange_recording.take() {
        // Seal the confirmed prefix before detaching a waiting worker.
        writer.finish()?;
    }
    if let Some(e) = app.error {
        return Err(e);
    }
    app.state
        .ok_or_else(|| "closed during unconfirmed network turn".into())
}

#[cfg(test)]
mod tests {
    use super::*;
    use moon2510::{
        land::Land,
        skirmish,
        world::{Player, Pos},
    };

    pub(super) fn client() -> App {
        client_on(Land::flat(32, 16).unwrap())
    }

    pub(super) fn client_on(land: Land) -> App {
        App::new(Match {
            save: None,
            history: Default::default(),
            game: skirmish::start(land, None, 12).unwrap(),
            player: Player(0),
            peer: None,
            recording: None,
            recovery: None,
            playback: None,
            remaining: 200,
            auto: false,
            detour: false,
            trace: crate::Trace::Off,
        })
    }

    #[test]
    fn dock_feedback_survives_mouse_release() -> Result<()> {
        let mut app = client();
        let size = PhysicalSize::new(1200, 740);
        let mut canvas = Canvas::new(size.width, size.height);
        app.assign_group = true;
        app.cursor = [780., 680.]; // First group button.
        assert!(app.dock_click(&mut canvas, app.cursor, MouseButton::Left)?);
        app.finish_input(Ok(()));
        let message = app.notice.clone().unwrap();
        assert!(message.starts_with("GROUP 0 SAVED"));
        let release = app.select_button(size, ElementState::Released);
        app.finish_input(release);
        assert_eq!(app.notice.as_ref(), Some(&message));

        app.finish_input(Err("Order rejected".into()));
        let release = app.select_button(size, ElementState::Released);
        app.finish_input(release);
        assert_eq!(app.notice.as_deref(), Some("Order rejected"));
        Ok(())
    }

    #[test]
    fn shortcuts_require_a_fresh_physical_press() {
        use ElementState::{Pressed, Released};
        for code in [
            KeyCode::Escape,
            KeyCode::F7,
            KeyCode::F11,
            KeyCode::F12,
            KeyCode::Enter,
            KeyCode::Space,
            KeyCode::KeyU,
            KeyCode::KeyJ,
        ] {
            let key = PhysicalKey::Code(code);
            assert_eq!(shortcut_key(key, Pressed, false, false), Some(code));
            assert_eq!(shortcut_key(key, Pressed, false, true), None);
            assert_eq!(shortcut_key(key, Pressed, true, false), None);
            assert_eq!(shortcut_key(key, Released, false, false), None);
        }
        let unknown = PhysicalKey::Unidentified(winit::keyboard::NativeKeyCode::Unidentified);
        assert_eq!(shortcut_key(unknown, Pressed, false, false), None);
    }

    #[test]
    fn refocusing_with_u_held_does_not_pause_production() -> Result<()> {
        let mut app = client();
        let key = PhysicalKey::Code(KeyCode::KeyU);
        for synthetic in [true, false] {
            assert!(app.inputs.is_empty());
            if let Some(code) = shortcut_key(key, ElementState::Pressed, false, synthetic) {
                app.key(code)?;
            }
        }
        assert_eq!(app.inputs, [Command::PauseProduction { paused: true }]);
        Ok(())
    }

    #[test]
    fn escape_cancels_placement_before_leaving_and_preserves_orders() -> Result<()> {
        for leave in [interface::Leave::Disabled, interface::Leave::Playing] {
            let mut state = client().state.unwrap();
            state.game = skirmish::builders(3, 12)?.with_teams(&[0, 0, 1])?;
            let mut app = App::new(state);
            app.dock.leave = leave;
            let gift = Command::Give {
                to: Player(1),
                amount: 10,
            };
            app.queue(&[gift])?;
            app.key(KeyCode::KeyP)?;
            assert_eq!(app.placing, Some(Building::PowerPlant));
            assert!(!app.escape_leaves_match());
            app.key(KeyCode::Escape)?;
            assert_eq!(app.placing, None);
            assert_eq!(app.dock.leave, leave);
            assert!(app.escape_leaves_match());
            assert_eq!(app.inputs, [gift]);
            app.key(KeyCode::Backspace)?;
            assert!(app.inputs.is_empty());
        }
        Ok(())
    }

    #[test]
    fn construction_refund_is_one_undoable_gesture_on_a_paid_site() -> Result<()> {
        let mut state = client().state.unwrap();
        state.game = skirmish::builders(2, 12)?;
        let owner = state.player;
        let initial = state.game.world().credits(owner);
        let mut app = App::new(state);
        let unit = app.single().unwrap();
        let building = Building::PowerPlant;
        let at = Pos { x: 10, y: 9 };
        assert!(app.key(KeyCode::KeyX).is_err());
        app.key(KeyCode::KeyP)?;
        assert!(app.key(KeyCode::KeyX).is_err());
        assert_eq!(app.placing, Some(building));
        assert!(app.inputs.is_empty());
        let size = PhysicalSize::new(1200, 740);
        let world = app.state.as_ref().unwrap().game.world();
        let price = world.construction_cost(building).unwrap();
        app.cursor = app.camera.view(&Canvas::new(1200, 740), world).center(at);
        app.click(size, MouseButton::Right)?;
        assert!(app.key(KeyCode::KeyX).is_err());
        assert_eq!(app.inputs, [Command::Construct { unit, building, at }]);
        app.submit()?;
        app.show_frame(TICKS_PER_TURN);
        let game = &app.state.as_ref().unwrap().game;
        assert_eq!(game.world().construction_refund(unit), Some(price));
        assert_eq!(game.world().credits(owner), initial - price);
        let snapshot = game.save();
        app.key(KeyCode::KeyX)?;
        assert!(app.key(KeyCode::KeyX).is_err());
        assert_eq!(app.inputs, [Command::CancelConstruction { unit }]);
        let game = &app.state.as_ref().unwrap().game;
        assert_eq!(app.available(game.world(), owner), initial);
        assert_eq!(game.save(), snapshot);
        app.key(KeyCode::Backspace)?;
        assert!(app.inputs.is_empty() && app.undo.is_empty());
        let game = &app.state.as_ref().unwrap().game;
        assert_eq!(app.available(game.world(), owner), initial - price);
        assert_eq!(game.save(), snapshot);
        app.key(KeyCode::KeyX)?;
        app.submit()?;
        app.show_frame(TICKS_PER_TURN);
        let world = app.state.as_ref().unwrap().game.world();
        assert_eq!(world.credits(owner), initial);
        assert_eq!(world.unit(unit).unwrap().command(), None);
        assert!(world.construction_refund(unit).is_none());
        assert!(app.key(KeyCode::KeyX).is_err());
        Ok(())
    }

    #[test]
    fn cancelled_site_can_be_rebuilt_with_its_refund_in_the_same_turn() -> Result<()> {
        let mut state = client().state.unwrap();
        state.game = skirmish::builders(3, 12)?
            .with_teams(&[0, 0, 1])?
            .with_fog()?;
        let owner = state.player;
        let mut app = App::new(state);
        let unit = app.single().unwrap();
        let building = Building::PowerPlant;
        let at = Pos { x: 10, y: 9 };
        let build = Command::Construct { unit, building, at };
        let cancel = Command::CancelConstruction { unit };
        let world = app.state.as_ref().unwrap().game.world();
        let price = world.construction_cost(building).unwrap();
        let gift = Command::Give {
            to: Player(1),
            amount: world.credits(owner) - price,
        };
        app.queue(&[build, gift])?;
        app.submit()?;
        app.show_frame(TICKS_PER_TURN);
        let game = &app.state.as_ref().unwrap().game;
        let before = game.save();
        let world = game.world();
        let first = world.unit(unit).unwrap().construction().unwrap();
        assert_eq!(world.credits(owner), 0);
        assert!(!world.can_place(unit, building, at));
        app.cursor = app.camera.view(&Canvas::new(1200, 740), world).center(at);
        let size = PhysicalSize::new(1200, 740);
        assert!(app.key(KeyCode::KeyP).is_err());
        app.key(KeyCode::KeyX)?;
        assert!(app.choose_building(Building::Base).is_err());
        app.key(KeyCode::KeyP)?;
        assert!(app.sites(app.state.as_ref().unwrap()).contains(&at));
        app.click(size, MouseButton::Right)?;
        assert_eq!(app.inputs, [cancel, build]);
        assert!(app.key(KeyCode::KeyP).is_err());
        assert!(app.key(KeyCode::KeyX).is_err());
        let world = app.state.as_ref().unwrap().game.world();
        assert_eq!(app.available(world, owner), 0);
        app.key(KeyCode::Backspace)?;
        assert_eq!(app.inputs, [cancel]);
        assert_eq!(
            app.available(app.state.as_ref().unwrap().game.world(), owner),
            price
        );
        app.key(KeyCode::Backspace)?;
        assert!(app.inputs.is_empty());
        assert!(app.key(KeyCode::KeyP).is_err());
        assert_eq!(app.state.as_ref().unwrap().game.save(), before);

        app.key(KeyCode::KeyX)?;
        app.key(KeyCode::KeyP)?;
        app.click(size, MouseButton::Right)?;
        app.submit()?;
        app.show_frame(TICKS_PER_TURN);
        let world = app.state.as_ref().unwrap().game.world();
        assert_eq!(world.credits(owner), 0);
        assert_eq!(world.unit(unit).unwrap().construction(), Some(first));
        Ok(())
    }

    #[test]
    fn construction_cancel_needs_one_local_builder_under_manual_control() -> Result<()> {
        let mut state = client().state.unwrap();
        let mut world = skirmish::builders(2, 12)?.world().clone();
        let builders = [Player(0), Player(1)].map(|owner| {
            world
                .units()
                .find(|u| u.player() == owner && u.is_builder())
                .unwrap()
                .id()
        });
        for (&unit, (x, y)) in builders.iter().zip([(10, 9), (53, 54)]) {
            let owner = world.unit(unit).unwrap().player();
            world.issue(
                owner,
                Command::Construct {
                    unit,
                    at: Pos { x, y },
                    building: Building::PowerPlant,
                },
            )?;
        }
        state.game = crate::Session::new(world, 2)?;
        let mut app = App::new(state);
        app.selected = builders.into();
        assert!(app.key(KeyCode::KeyX).is_err());
        app.selected = [builders[1]].into();
        assert!(app.key(KeyCode::KeyX).is_err());
        app.selected = [builders[0]].into();
        app.state.as_mut().unwrap().auto = true;
        app.key(KeyCode::KeyX)?;
        assert!(app.inputs.is_empty());
        Ok(())
    }

    #[test]
    fn fog_masks_hidden_combat_and_clicks_until_the_scout_reaches_sight_range() {
        let enemy = Pos { x: 19, y: 45 };
        let setup = |firing: bool| {
            let mut w = World::new(Land::flat(96, 96).unwrap(), 9);
            let scout = w.spawn(Player(0), Pos { x: 3, y: 45 }).unwrap();
            let gun = w
                .spawn(Player(1), if firing { enemy } else { Pos { x: 26, y: 45 } })
                .unwrap();
            let target = w.spawn(Player(2), Pos { x: 20, y: 45 }).unwrap();
            w.enable_fog().unwrap();
            w.issue(
                Player(0),
                Command::Move {
                    unit: scout,
                    to: Pos { x: 12, y: 45 },
                },
            )
            .unwrap();
            if firing {
                w.issue(Player(1), Command::Attack { unit: gun, target })
                    .unwrap();
            }
            let mut state = client().state.unwrap();
            state.game = crate::Session::new(w, 3).unwrap();
            let mut app = App::new(state);
            let game = &mut app.state.as_mut().unwrap().game;
            game.advance(crate::Host::new(3).unwrap().seal().unwrap())
                .unwrap();
            app.frame_index = 0;
            app
        };
        let mut app = setup(true);
        let hidden = setup(false);
        let canvas = |a: &App| {
            let mut c = Canvas::new(1200, 740);
            a.frame(&mut c, a.state.as_ref().unwrap());
            c.vertices.into_iter().map(|v| (v.pos, v.color, v.uv))
        };
        let state = app.state.as_ref().unwrap();
        let world = app.visible_world(state);
        assert!(!world.visible(state.player, enemy));
        assert!(!world.shots().is_empty());
        assert!(state.game.world().visible(state.player, enemy));
        // A changed enemy position, shot and damaged target behind fog must
        // leave all geometry identical, including team dots on the minimap.
        assert!(canvas(&app).eq(canvas(&hidden)));
        let size = PhysicalSize::new(1200, 740);
        let unit = app.single().unwrap();
        let target = world.units().find(|u| u.pos() == enemy).unwrap().id();
        app.cursor = app
            .camera
            .view(&Canvas::new(size.width, size.height), world)
            .center(enemy);
        app.click(size, MouseButton::Right).unwrap();
        assert_eq!(app.inputs, [Command::Move { unit, to: enemy }]);
        app.inputs.clear();
        app.frame_index = TICKS_PER_TURN - 1;
        app.click(size, MouseButton::Right).unwrap();
        assert_eq!(app.inputs, [Command::Attack { unit, target }]);
    }

    #[test]
    fn fast_presentation_keeps_all_committed_ticks() {
        let mut app = client();
        let normal = app.frame_time();
        app.key(KeyCode::Tab).unwrap();
        assert_eq!(app.frame_time() * 8, normal);
        app.key(KeyCode::Enter).unwrap();
        let start = app.next;
        let interval = app.frame_time() * TICKS_PER_TURN as u32;
        let mut expected = client();
        for turn in 0..4 {
            app.present(start + turn * interval).unwrap();
            expected.submit().unwrap();
            assert_eq!(
                app.state.as_ref().unwrap().game.save(),
                expected.state.as_ref().unwrap().game.save()
            );
        }
        assert_eq!(app.state.as_ref().unwrap().game.world().tick(), 20);
        app.key(KeyCode::Tab).unwrap();
        assert_eq!(app.frame_time(), normal);
    }

    #[test]
    fn turbo_processes_every_due_turn_and_preserves_inputs_across_polls() -> Result<()> {
        let mut app = client();
        let mut expected = client();
        let normal = app.frame_time();
        let unit = app
            .state
            .as_ref()
            .unwrap()
            .game
            .world()
            .units()
            .find(|u| u.player() == Player(0) && u.is_factory())
            .unwrap()
            .id();
        app.shift = true;
        app.key(KeyCode::Tab)?;
        assert_eq!(app.frame_time() * 64, normal);
        app.key(KeyCode::Enter)?;
        let start = app.next;
        for tick in [20, 40] {
            for client in [&mut app, &mut expected] {
                client.queue(&[Command::Produce { unit }])?;
            }
            app.present(start + app.frame_time() * tick)?;
            for _ in 0..if tick == 20 { 5 } else { 4 } {
                expected.submit()?;
            }
            assert!(app.inputs.is_empty() && app.undo.is_empty());
            let state = app.state.as_ref().unwrap();
            assert_eq!(app.visible_world(state).tick(), u64::from(tick) + 1);
            assert_eq!(
                state.game.save(),
                expected.state.as_ref().unwrap().game.save()
            );
        }
        app.key(KeyCode::Enter)?;
        let paused = app.state.as_ref().unwrap().game.save();
        app.present(start + Duration::from_secs(2))?;
        assert_eq!(app.state.as_ref().unwrap().game.save(), paused);
        app.key(KeyCode::Tab)?;
        assert_eq!(app.frame_time(), normal);
        Ok(())
    }

    #[test]
    fn speed_buttons_work_at_minimum_size_and_catch_up_is_bounded() -> Result<()> {
        let mut app = client();
        let size = PhysicalSize::new(800, 500);
        let canvas = Canvas::new(size.width, size.height);
        let selected = app.selected.clone();
        for (x, speed) in [
            (809., Speed::Normal),
            (859., Speed::Fast),
            (909., Speed::Turbo),
        ] {
            app.cursor = [x * canvas.scale, (canvas.h - 67.) * canvas.scale];
            app.select_button(size, ElementState::Pressed)?;
            app.select_button(size, ElementState::Released)?;
            assert_eq!(app.speed, speed);
            assert_eq!(app.selected, selected);
            assert!(app.inputs.is_empty());
        }
        app.key(KeyCode::Enter)?;
        let late = app.next + Duration::from_secs(30);
        app.present(late)?;
        assert_eq!(
            app.state.as_ref().unwrap().game.world().tick(),
            (MAX_TURNS_PER_POLL * TICKS_PER_TURN) as u64
        );
        assert!(app.next > late);
        Ok(())
    }

    #[test]
    fn turbo_replay_checks_each_turn_including_the_last_one() -> Result<()> {
        use moon2510::replay::{Recorder, Replay};
        use std::fs::{self, File};
        use std::io::{BufReader, Write};

        let mut initial = client().state.unwrap();
        let mut recording = Recorder::start(Vec::new(), &initial.game)?;
        let mut saves = Vec::new();
        for _ in 0..6 {
            let turn = crate::local_turn(&initial.game, initial.player, Vec::new())?;
            let ticks = initial.game.advance(turn.clone())?;
            recording.record(&turn, &ticks)?;
            saves.push(initial.game.save());
        }
        let mut bytes = recording.finish()?;
        let path = std::env::temp_dir().join(format!("moon-speed-{}.replay", std::process::id()));
        for damaged in [false, true] {
            if damaged {
                let end_of_hash = bytes.len() - 5; // Before the four-byte terminator.
                bytes[end_of_hash] ^= 1;
            }
            File::create_new(&path)?.write_all(&bytes)?;
            // Playback can start from a later confirmed turn. Fast mode
            // stops exactly at the requested checkpoint even if more frames
            // fit in this redraw. Corruption in the hidden tail still fails.
            let options = crate::parse(
                "replay".into(),
                [
                    path.to_str().unwrap(),
                    "--window",
                    "--from-tick",
                    "10",
                    "--to-tick",
                    "20",
                ]
                .into_iter()
                .map(str::to_owned),
            )?;
            let mut clip = App::new(crate::prepare(options)?.state);
            assert_eq!(clip.state.as_ref().unwrap().game.save(), saves[1]);
            clip.set_speed(Speed::Turbo);
            clip.present(clip.next + Duration::from_millis(30))?;
            let selected = clip.state.unwrap();
            assert!(selected.finished());
            assert_eq!(selected.game.save(), saves[3]);
            let verified = selected.playback.unwrap().verify_tail(&selected.game);
            assert_eq!(verified.is_err(), damaged);
            assert_eq!(selected.game.save(), saves[3]);
            let (game, replay) = Replay::open(
                initial.game.world().land().clone(),
                BufReader::new(File::open(&path)?),
            )?;
            let mut state = client().state.unwrap();
            state.game = game;
            state.playback = Some(replay);
            state.auto = true;
            let mut app = App::new(state);
            assert!(app.key(KeyCode::F5).is_err());
            assert!(app.key(KeyCode::F9).is_err());
            assert!(app.running && !app.bookmarks.open);
            app.set_speed(Speed::Turbo);
            let result = app.present(app.next + Duration::from_millis(30));
            let state = app.state.as_ref().unwrap();
            let actual = state.game.save();
            let ended = state.finished();
            drop(app);
            fs::remove_file(&path)?;
            if damaged {
                assert!(
                    result
                        .unwrap_err()
                        .to_string()
                        .contains("tick 30 orders diverged")
                );
                assert_eq!(actual, saves[4]);
            } else {
                result?;
                assert!(ended);
                assert_eq!(actual, saves[5]);
            }
        }
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_builder_constructs_and_produces_through_clicks() -> Result<()> {
        let wd = std::path::PathBuf::from(std::env::var("MOON_WD")?);
        let data = crate::Archive::open(&wd)?;
        let params = data.parameters()?;
        let (mission, land) = data.mission("!TutorialED")?;
        let mut state = client().state.unwrap();
        state.game =
            crate::Deployment::read(land, &mission, &params, 2510)?.start_ed_tutorial(&params)?;
        state.player = Player(1);
        state.remaining = 4000;
        let assets = Arc::new(models::Models::load(&data, &state.game, &mission)?);
        assert!(
            state
                .game
                .world()
                .units()
                .filter(|u| u.is_builder())
                .all(|u| assets.index(u).is_some())
        );
        let mut app = App::new(state);
        app.model = Some(assets.clone());
        let unit = app.single().unwrap();
        let size = PhysicalSize::new(1200, 740);
        let canvas = Canvas::new(size.width, size.height);
        let world = |a: &App| a.state.as_ref().unwrap().game.world().clone();
        let mut factory = None;
        app.key(KeyCode::KeyP)?;
        app.key(KeyCode::Backspace)?;
        assert_eq!(app.placing, None);
        for (key, building, button_x) in [
            (KeyCode::KeyP, Building::PowerPlant, 105.),
            (KeyCode::KeyH, Building::Base, 441.),
            (KeyCode::KeyM, Building::Mine, 609.),
            (KeyCode::KeyR, Building::Refinery, 777.),
            (KeyCode::KeyF, Building::Factory, 273.),
        ] {
            app.key(key)?;
            assert_eq!(app.placing, Some(building));
            app.key(KeyCode::Backspace)?;
            // The HUD must send the same order without initiating a drag.
            app.cursor = [button_x, 710.];
            app.select_button(size, ElementState::Pressed)?;
            app.select_button(size, ElementState::Released)?;
            assert!(app.drag_start.is_none());
            assert_eq!(app.single(), Some(unit));
            assert_eq!(app.placing, Some(building));
            let state = app.state.as_ref().unwrap();
            let old = state.game.world();
            let sites = app.sites(state);
            let at = if building == Building::Mine {
                let builder = old.unit(unit).unwrap().pos();
                // The mine extends two cells north from its anchor.
                let south = Pos {
                    x: builder.x,
                    y: builder.y + 3,
                };
                assert!(sites.contains(&south) && old.mine_deposit(south).is_some());
                south
            } else {
                sites[0]
            };
            let view = app.camera.view(&canvas, old);
            app.cursor = view.center(old.unit(unit).unwrap().pos());
            assert!(app.click(size, MouseButton::Right).is_err());
            assert_eq!(app.placing, Some(building));
            app.cursor = view.center(at);
            app.click(size, MouseButton::Right)?;
            assert_eq!(app.inputs, [Command::Construct { unit, at, building }]);
            assert_eq!(app.placing, None);
            let ticks = world(&app).construction_ticks(building).unwrap();
            for _ in (0..ticks).step_by(TICKS_PER_TURN) {
                app.submit()?;
            }
            app.frame_index = TICKS_PER_TURN;
            let w = world(&app);
            let built = w.units().find(|u| u.pos() == at).unwrap();
            assert_eq!(built.building(), Some(building));
            assert!(
                assets.index(built).is_some(),
                "missing {building:?} geometry"
            );
            assert!(app.key(key).is_err());
            assert_eq!(app.placing, None);
            if building == Building::PowerPlant {
                assert!(built.is_power_plant());
                assert!(w.spare_power(Player(1)).unwrap() > 0);
            } else {
                assert!(w.powered(built.id()));
                if built.is_factory() {
                    factory = Some(built.id());
                }
            }
        }
        // Exercise all five completed sprites, their distant symbols, and
        // the builder panel without a GPU or desktop window.
        for zoom in [0.5, 1.] {
            app.camera.zoom = zoom;
            let mut frame = Canvas::new(size.width, size.height);
            app.frame(&mut frame, app.state.as_ref().unwrap());
            assert!(
                frame
                    .vertices
                    .iter()
                    .all(|v| v.pos.iter().all(|p| p.is_finite()))
            );
        }
        app.click(size, MouseButton::Left)?;
        assert_eq!(app.single(), factory);
        app.key(KeyCode::KeyB)?;
        let ticks = world(&app).vehicle_ticks(factory.unwrap());
        for _ in (0..ticks).step_by(TICKS_PER_TURN) {
            app.submit()?;
        }
        let w = world(&app);
        let armed = w
            .units()
            .find(|u| u.player() == Player(1) && u.range() > 0)
            .unwrap();
        app.camera.following = Some(Player(1));
        assert_eq!(
            app.camera.position(&w),
            [
                f32::from(armed.pos().x) + 0.5,
                f32::from(armed.pos().y) + 0.5
            ]
        );
        app.camera.following = None;
        app.frame_index = TICKS_PER_TURN;
        let base = w
            .units()
            .find(|u| u.building() == Some(Building::Base))
            .unwrap();
        let mine = w
            .units()
            .find(|u| u.building() == Some(Building::Mine))
            .unwrap();
        let view = app.camera.view(&canvas, &w);
        // Armed ED units can move across a deposit without harvesting.
        app.cursor = view.center(armed.pos());
        app.click(size, MouseButton::Left)?;
        let ore = w.mine_deposit(mine.pos()).unwrap();
        app.cursor = view.center(ore);
        app.click(size, MouseButton::Right)?;
        assert_eq!(
            app.inputs,
            [Command::Move {
                unit: armed.id(),
                to: ore
            }]
        );
        app.key(KeyCode::Backspace)?;

        app.cursor = view.center(base.pos());
        app.click(size, MouseButton::Left)?;
        app.key(KeyCode::KeyB)?;
        assert_eq!(app.inputs, [Command::Produce { unit: base.id() }]);
        for _ in (0..w.vehicle_ticks(base.id())).step_by(TICKS_PER_TURN) {
            app.submit()?;
        }
        app.frame_index = TICKS_PER_TURN;
        let produced = world(&app);
        let credits = produced.credits(Player(1));
        assert_eq!(credits + w.vehicle_cost(base.id()), w.credits(Player(1)));
        let carrier = produced.units().find(|u| u.is_carrier()).unwrap();
        assert!(assets.index(carrier).is_some());
        assert!(assets.index(armed).is_some());
        let state = app.state.as_ref().unwrap();
        let saved = state.game.save();
        let resumed = crate::Session::restore(produced.land().clone(), &saved)?;
        let rebuilt = models::Models::load(&data, &resumed, &mission)?;
        for u in resumed.world().units() {
            assert_eq!(assets.index(u), rebuilt.index(u));
        }
        assert_eq!(saved, resumed.save());
        app.cursor = view.center(carrier.pos());
        app.click(size, MouseButton::Left)?;
        app.cursor = view.center(mine.pos());
        app.click(size, MouseButton::Right)?;
        let route = Command::Harvest {
            unit: carrier.id(),
            at: mine.pos(),
        };
        assert_eq!(app.inputs, [route]);
        // Leave time for the same route at the loaded chassis speed.
        let route_turns = 10 * usize::from(produced.diagonal_ticks(carrier));
        for turn in 0..route_turns {
            app.submit()?;
            if turn == 0 {
                let state = app.state.as_ref().unwrap();
                let moving = app.visible_world(state).unit(carrier.id()).unwrap();
                assert_eq!(moving.travel_progress(), 1);
                assert_eq!(moving.pos(), carrier.pos());
                let mut c = Canvas::new(size.width, size.height);
                app.frame(&mut c, state);
                let progress = c
                    .vertices
                    .iter()
                    .filter(|v| v.color == [97. / 255., 242. / 255., 213. / 255., 1.])
                    .count();
                // Both the selected vehicle and its timing strip.
                assert_eq!(progress, 12);
            }
            if world(&app).unit(carrier.id()).unwrap().cargo() > 0 {
                break;
            }
        }
        app.frame_index = TICKS_PER_TURN;
        let loaded = world(&app);
        let cargo = loaded.unit(carrier.id()).unwrap().cargo();
        assert!(cargo > 0);
        app.frame(
            &mut Canvas::new(size.width, size.height),
            app.state.as_ref().unwrap(),
        );
        app.key(KeyCode::KeyS)?;
        app.submit()?;
        app.frame_index = TICKS_PER_TURN;
        assert_eq!(world(&app).unit(carrier.id()).unwrap().cargo(), cargo);
        app.click(size, MouseButton::Right)?;
        assert_eq!(app.inputs, [route]);
        for _ in 0..route_turns {
            app.submit()?;
            if world(&app).credits(Player(1)) > loaded.credits(Player(1)) {
                break;
            }
        }
        assert!(world(&app).credits(Player(1)) >= loaded.credits(Player(1)) + u32::from(cargo));
        Ok(())
    }

    #[test]
    fn minimap_click_pans_without_selecting_or_commanding_the_board_underneath() {
        let mut app = client_on(Land::flat(96, 96).unwrap());
        let size = PhysicalSize::new(800, 500);
        let selected = app.selected.clone();
        let start = app.camera.focus;
        app.camera.following = Some(Player(0));
        let before = app.state.as_ref().unwrap().game.save();
        // On this window 1200 logical pixels span 800 physical pixels.
        // The frame is inert, even though the board extends under it.
        app.cursor = [1002. * 2. / 3., 166. * 2. / 3.];
        app.click(size, MouseButton::Left).unwrap();
        assert_eq!(app.camera.following, Some(Player(0)));
        app.click(size, MouseButton::Right).unwrap();
        assert!(app.inputs.is_empty());
        app.cursor = [1090. * 2. / 3., 166. * 2. / 3.];
        app.scroll(size, 1.);
        assert_eq!(app.camera.zoom, 1.);
        assert_eq!(app.camera.focus, start);
        app.click(size, MouseButton::Left).unwrap();
        assert_eq!(app.camera.following, None);
        for axis in app.camera.focus {
            assert!((axis - 48.).abs() < 0.001);
        }
        assert_eq!(app.selected, selected);
        assert!(app.inputs.is_empty());
        assert_eq!(app.state.as_ref().unwrap().game.save(), before);
        app.key(KeyCode::Home).unwrap();
        assert_eq!(app.camera.focus, start);
    }

    #[test]
    fn minimap_right_click_targets_terrain_without_changing_focus() -> Result<()> {
        let mut map = vec![0; 32 + 7 * 96 * 96 + 4];
        map[0] = 96;
        map[4] = 96;
        map[32 + 4 * 96 * 96 + 55 * 96 + 61] = 100;
        let mut app = client_on(Land::parse(&map, None)?);
        let size = PhysicalSize::new(800, 500);
        let point = |x: u16, y: u16| {
            [
                1006. + (f32::from(x) + 0.5) * 1.75,
                82. + (f32::from(y) + 0.5) * 1.75,
            ]
            .map(|p| p * 2. / 3.)
        };
        let state = app.state.as_ref().unwrap();
        let w = state.game.world();
        let unit = app.single().unwrap();
        let enemy = w
            .units()
            .find(|u| u.player() != state.player && u.building().is_none())
            .unwrap()
            .pos();
        let (factory, at) = w
            .units()
            .find(|u| u.player() == state.player && u.is_factory())
            .map(|u| (u.id(), u.pos()))
            .unwrap();
        let start = app.camera.focus;
        let before = state.game.save();
        let ore = Pos { x: 61, y: 55 };
        app.cursor = point(61, 55);
        app.click(size, MouseButton::Right)?;
        assert_eq!(app.inputs, [Command::Move { unit, to: ore }]);
        app.cursor = point(enemy.x, enemy.y);
        app.assign_group = true;
        app.click(size, MouseButton::Right)?;
        app.assign_group = false;
        assert_eq!(app.inputs[1], Command::Waypoint { unit, to: enemy });
        app.key(KeyCode::Backspace)?;
        app.click(size, MouseButton::Right)?;
        assert_eq!(app.inputs[1], Command::Move { unit, to: enemy });
        app.key(KeyCode::KeyA)?;
        app.click(size, MouseButton::Right)?;
        assert_eq!(app.inputs[2], Command::AttackMove { unit, to: enemy });
        assert!(app.advance.is_none());
        app.key(KeyCode::KeyQ)?;
        app.cursor = point(44, 23);
        app.click(size, MouseButton::Right)?;
        assert_eq!(
            app.inputs[3],
            Command::Patrol {
                unit,
                to: Pos { x: 44, y: 23 }
            }
        );
        app.selected = [factory].into();
        app.cursor = point(61, 55);
        app.click(size, MouseButton::Right)?;
        assert_eq!(
            app.inputs[4],
            Command::Rally {
                unit: factory,
                to: Some(ore)
            }
        );
        app.cursor = point(at.x, at.y);
        app.click(size, MouseButton::Right)?;
        assert_eq!(
            app.inputs[5],
            Command::Rally {
                unit: factory,
                to: None
            }
        );
        assert_eq!(app.camera.focus, start);
        assert_eq!(app.state.as_ref().unwrap().game.save(), before);
        Ok(())
    }

    #[test]
    fn minimap_orders_respect_preview_modes_and_undo_formations_together() -> Result<()> {
        let mut app = client_on(Land::flat(96, 96)?);
        let size = PhysicalSize::new(1200, 750);
        app.cursor = [1091., 167.];
        app.placing = Some(Building::PowerPlant);
        app.click(size, MouseButton::Right)?;
        assert!(app.inputs.is_empty());
        app.placing = None;
        app.state.as_mut().unwrap().auto = true;
        app.click(size, MouseButton::Right)?;
        assert!(app.inputs.is_empty());
        app.state.as_mut().unwrap().auto = false;
        app.selected.clear();
        app.click(size, MouseButton::Right)?;
        assert!(app.inputs.is_empty());
        let w = app.state.as_ref().unwrap().game.world();
        let unit = w
            .units()
            .find(|u| u.player() == Player(0) && u.is_factory())
            .unwrap()
            .id();
        app.queue(&[Command::Produce { unit }])?;
        for _ in 0..4 {
            app.submit()?;
        }
        app.show_frame(TICKS_PER_TURN);
        app.selected = app
            .state
            .as_ref()
            .unwrap()
            .game
            .world()
            .units()
            .filter(|u| u.player() == Player(0) && u.building().is_none())
            .map(|u| u.id())
            .collect();
        assert_eq!(app.selected.len(), 2);
        app.click(size, MouseButton::Right)?;
        assert!(
            matches!(app.inputs.as_slice(), [Command::Move{to:a,..},Command::Move{to:b,..}] if a!=b)
        );
        app.key(KeyCode::Backspace)?;
        assert!(app.inputs.is_empty());
        Ok(())
    }

    #[test]
    fn minimap_drag_never_becomes_a_box_selection_or_an_order() -> Result<()> {
        let mut app = client_on(Land::flat(96, 96)?);
        let size = PhysicalSize::new(1200, 740);
        let selected = app.selected.clone();
        let before = app.state.as_ref().unwrap().game.save();
        app.cursor = [1090., 166.];
        app.select_button(size, ElementState::Pressed)?;
        assert!(app.panning_map);
        assert_eq!(app.camera.focus, [48., 48.]);
        app.cursor = [1048., 208.];
        assert!(app.pan_minimap(size));
        assert_eq!(app.camera.focus, [24., 72.]);
        app.cursor = [150., 200.];
        assert!(!app.pan_minimap(size));
        app.select_button(size, ElementState::Released)?;
        assert!(!app.panning_map);
        app.cursor = [1090., 166.];
        assert!(!app.pan_minimap(size));
        assert_eq!(app.camera.focus, [24., 72.]);
        assert_eq!(app.selected, selected);
        assert!(app.inputs.is_empty());
        assert_eq!(app.state.as_ref().unwrap().game.save(), before);
        Ok(())
    }

    // Gold on this flat board comes only from the two goal markers.
    pub(super) fn markers(app: &App) -> (bool, bool) {
        let state = app.state.as_ref().unwrap();
        let mut c = Canvas::new(1200, 740);
        let view = app.camera.view(&c, app.visible_world(state));
        app.frame(&mut c, state);
        let mut board = false;
        let mut map = false;
        for v in c.vertices {
            if v.color != [1., 204. / 255., 89. / 255., 1.] {
                continue;
            }
            let x = (v.pos[0] + 1.) * c.w / 2.;
            let y = (1. - v.pos[1]) * c.h / 2.;
            if view.over_minimap([x, y]) {
                map = true;
            } else if (70. ..640.).contains(&y) {
                board = true;
            }
        }
        (board, map)
    }

    #[test]
    fn scout_objective_is_visible_even_before_the_enemy_is_seen() {
        let start = Pos { x: 23, y: 45 };
        let mut w = World::new(Land::flat(96, 96).unwrap(), 7);
        let target = w.spawn(Player(0), start).unwrap();
        let unit = w.spawn(Player(1), Pos { x: 4, y: 45 }).unwrap();
        for fog in [false, true] {
            let game = crate::Session::new(w.clone(), 2)
                .unwrap()
                .with_ed_scout(&[1, 2], start)
                .unwrap();
            let mut state = client().state.unwrap();
            state.game = if fog { game.with_fog().unwrap() } else { game };
            state.player = Player(1);
            let mut app = App::new(state);
            let world = app.state.as_ref().unwrap().game.world();
            assert!(!world.explored(Player(1), start));
            assert_eq!(markers(&app), (true, true));
            app.cursor = app
                .camera
                .view(&Canvas::new(1200, 740), world)
                .center(start);
            app.click(PhysicalSize::new(1200, 740), MouseButton::Right)
                .unwrap();
            let expected = if fog {
                Command::Move { unit, to: start }
            } else {
                Command::Attack { unit, target }
            };
            assert_eq!(app.inputs, [expected]);
        }
    }

    pub(super) fn installed_defense() -> Result<App> {
        let wd = std::path::PathBuf::from(std::env::var("MOON_WD")?);
        let data = crate::Archive::open(&wd)?;
        let (mission, land) = data.mission("!ds_ucsmission2")?;
        let mut state = client().state.unwrap();
        state.game = crate::Session::ucs_defense(
            land,
            &mission,
            &data.parameters()?,
            &data.script("ls_ucs_m02")?,
            2510,
        )?
        .with_fog()?;
        state.player = Player(1);
        let mut app = App::new(state);
        let state = app.state.as_ref().unwrap();
        let world = state.game.world();
        app.model = Some(Arc::new(models::Models::load(
            &data,
            &state.game,
            &mission,
        )?));
        app.terrain = Some(Arc::new(terrain::Terrain::load(&data, world.land())?));
        Ok(app)
    }

    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_defense_home_and_markers_track_the_command_vehicle() -> Result<()> {
        let mut app = installed_defense()?;
        let state = app.state.as_ref().unwrap();
        let moon2510::objective::Objective::Defense(d) = state.game.objective() else {
            panic!("expected defense mission");
        };
        let pos = state.game.world().unit(d.tracked()).unwrap().pos();
        let focus = [f32::from(pos.x) + 0.5, f32::from(pos.y) + 0.5];
        assert_eq!(app.camera.focus, focus);
        assert_eq!(app.single(), Some(d.tracked()));
        let state = app.state.as_ref().unwrap();
        let world = app.visible_world(state);
        let command = world.unit(d.tracked()).unwrap();
        assert_eq!(command.shield(), Some((1800, 1800)));
        let mut canvas = Canvas::new(1200, 740);
        let view = app.camera.view(&canvas, world);
        let [x, y] = view.center(command.pos());
        app.frame(&mut canvas, state);
        assert!(canvas.placements.instances.len() > 1);
        let stacks = view.stacks(world, state.player);
        let visible = world
            .visible_units(state.player)
            .map(|u| view.placement(u, &stacks))
            .filter(|&symbol| symbol.1 >= 16. && view.symbol_visible(&canvas, symbol))
            .count();
        assert_eq!(
            canvas.placements.instances.values().flatten().count(),
            visible
        );
        let index = app.model.as_ref().unwrap().index(command).unwrap();
        let rect = canvas.placements.instances[&index][0].rect;
        let strip = canvas.vertices[canvas.placements.split..]
            .iter()
            .filter(|v| {
                v.color == [85. / 255., 187. / 255., 1., 1.]
                    && ((v.pos[0] + 1.) * canvas.w * 0.5 - x).abs() < 11.
                    && ((1. - v.pos[1]) * canvas.h * 0.5 - y).abs() < 11.
            });
        assert_eq!(strip.count(), 6);
        for zoom in [0.4, 3.] {
            app.camera.zoom = zoom;
            let mut canvas = Canvas::new(1200, 740);
            app.frame(&mut canvas, state);
            if zoom < 1. {
                let view = app.camera.view(&canvas, world);
                let (_, size) = view.unit_symbol(command);
                assert!(size < 16.);
                assert!(!canvas.placements.instances.contains_key(&index));
                for item in canvas.placements.instances.values().flatten() {
                    assert!(item.rect[2] * canvas.w * 0.5 >= 16. - 0.001);
                }
            } else {
                assert!(
                    (canvas.placements.instances[&index][0].rect[2] - 3. * rect[2]).abs() < 1.0e-5
                );
            }
        }
        app.camera.zoom = 1.;
        app.selected.clear();
        assert_eq!(markers(&app), (true, true));
        app.key(KeyCode::ArrowDown)?;
        assert_ne!(app.camera.focus, focus);
        app.key(KeyCode::Home)?;
        assert_eq!(app.camera.subject, Some(d.tracked()));
        assert_eq!(app.camera.focus, focus);
        assert!(app.inputs.is_empty());

        let state = app.state.as_ref().unwrap();
        let mut expected =
            crate::Session::restore(state.game.world().land().clone(), &state.game.save())?;
        for _ in 0..5 {
            let turn = crate::local_turn(&expected, state.player, Vec::new())?;
            expected.advance(turn)?;
        }
        app.set_speed(Speed::Turbo);
        app.key(KeyCode::Enter)?;
        app.present(app.next + app.frame_time() * 20)?;
        let state = app.state.as_ref().unwrap();
        assert_eq!(state.game.save(), expected.save());
        assert_eq!(app.visible_world(state).tick(), 21);
        assert_eq!(markers(&app), (true, true));
        Ok(())
    }

    #[test]
    fn waypoint_markers_follow_the_visible_tick_through_mission_completion() {
        let mut world = World::new(Land::flat(96, 96).unwrap(), 9);
        world.spawn(Player(0), Pos { x: 0, y: 0 }).unwrap();
        world.spawn(Player(1), Pos { x: 10, y: 10 }).unwrap();
        let tracked = world.spawn(Player(1), Pos { x: 48, y: 48 }).unwrap();
        let first = Pos { x: 51, y: 48 };
        let exit = Pos { x: 66, y: 56 };
        let mut state = client().state.unwrap();
        state.player = Player(1);
        state.auto = true;
        state.game = crate::Session::new(world, 2)
            .unwrap()
            .with_ucs(tracked, first, exit)
            .unwrap();
        let mut app = App::new(state);
        assert_eq!(app.single(), Some(tracked));
        app.key(KeyCode::ArrowDown).unwrap();
        app.key(KeyCode::Home).unwrap();
        assert_eq!(app.camera.focus, [48.5, 48.5]);

        assert_eq!(markers(&app), (true, true));
        while !app.state.as_ref().unwrap().finished() {
            app.submit().unwrap();
        }
        let state = app.state.as_ref().unwrap();
        assert!(!state.game.world().finished());
        // Success is verified halfway through the final committed turn.
        let end = (1..TICKS_PER_TURN)
            .find(|&i| state.game.frame_complete(i))
            .unwrap();
        app.frame_index = end - 1;
        assert_eq!(
            state.game.frame_destination(app.frame_index),
            Some((tracked, exit))
        );
        assert_eq!(markers(&app), (true, true));
        app.frame_index = end;
        assert_eq!(markers(&app), (false, false));
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_tutorial_ucs_click_ore_with_harvester() -> Result<()> {
        let wd = std::path::PathBuf::from(std::env::var("MOON_WD")?);
        let data = crate::Archive::open(&wd)?;
        let (mission, land) = data.mission("!TutorialUCS")?;
        let mut state = client().state.unwrap();
        state.game = crate::Session::tutorial_ucs(land, &mission, &data.parameters()?, &data, 12)?
            .with_fog()?;
        state.player = Player(1);
        state.remaining = 4000;
        // Stop at the first order to collect ore. The model and command
        // must still resolve after reloading this in-progress lesson.
        let (unit, at) = loop {
            let orders = crate::automatic_orders(&state.game, state.player);
            if let Some(&Command::Harvest { unit, at }) = orders.first() {
                break (unit, at);
            }
            assert!(state.game.world().tick() < 4000);
            state
                .game
                .advance(crate::local_turn(&state.game, state.player, orders)?)?;
        };
        state.game =
            crate::Session::restore(state.game.world().land().clone(), &state.game.save())?;
        let assets = models::Models::load(&data, &state.game, &mission)?;
        for u in state
            .game
            .world()
            .units()
            .filter(|u| u.player() == state.player)
        {
            assert!(
                assets.index(u).is_some(),
                "missing UCS artwork for {:?}",
                u.id()
            );
        }
        let mut app = App::new(state);
        app.key(KeyCode::Digit4)?;
        assert_eq!(app.single(), Some(unit));
        let size = PhysicalSize::new(1200, 740);
        let c = Canvas::new(size.width, size.height);
        let view = app
            .camera
            .view(&c, app.state.as_ref().unwrap().game.world());
        app.cursor = view.center(at);
        app.click(size, MouseButton::Right)?;
        assert_eq!(app.inputs, [Command::Harvest { unit, at }]);
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_tutorial_ed3_order_shortcuts() -> Result<()> {
        let wd = std::path::PathBuf::from(std::env::var("MOON_WD")?);
        let data = crate::Archive::open(&wd)?;
        let (m, land) = data.mission("!TutorialEDBase1")?;
        let mut state = client().state.unwrap();
        state.game =
            crate::Session::tutorial_ed3(land, &m, &data.parameters()?, &data, 12)?.with_fog()?;
        state.player = Player(1);
        state.remaining = 1000;
        let models = models::Models::load(&data, &state.game, &m)?;
        let mut app = App::new(state);
        let unit = app.single().unwrap();
        let expected = crate::automatic_orders(&app.state.as_ref().unwrap().game, Player(1));
        let [Command::Construct { at, .. }] = expected[..] else {
            panic!()
        };
        let size = PhysicalSize::new(1200, 740);
        let c = Canvas::new(size.width, size.height);
        let view = app
            .camera
            .view(&c, app.state.as_ref().unwrap().game.world());
        app.key(KeyCode::KeyH)?;
        app.cursor = view.center(at);
        app.click(size, MouseButton::Right)?;
        assert_eq!(app.inputs, expected);
        for _ in 0..104 {
            app.submit()?;
        }
        app.frame_index = TICKS_PER_TURN;
        let w = app.state.as_ref().unwrap().game.world();
        assert!(w.units().all(|u| models.index(u).is_some()));
        app.cursor = [109., 710.];
        app.click(size, MouseButton::Left)?;
        assert_eq!(app.inputs, [Command::Dispatch { unit }]);
        app.key(KeyCode::Backspace)?;
        app.key(KeyCode::KeyB)?;
        assert_eq!(app.inputs, [Command::Dispatch { unit }]);
        app.submit()?;
        let w = app.state.as_ref().unwrap().game.world();
        assert_eq!(w.delivery().unwrap().0, unit);
        assert_eq!(w.credits(Player(1)), 4500);
        Ok(())
    }

    #[test]
    fn tutorial_camera_follows_visible_frames_until_manual_pan() {
        let mut world = World::new(Land::flat(96, 96).unwrap(), 9);
        world.spawn(Player(0), Pos { x: 21, y: 75 }).unwrap();
        let vehicle = world.spawn(Player(1), Pos { x: 48, y: 46 }).unwrap();
        let mut state = client().state.unwrap();
        state.player = Player(1);
        state.auto = true;
        state.game = moon2510::session::Session::new(world, 2)
            .unwrap()
            .with_ed_tutorial(&[1, 2])
            .unwrap();
        let mut app = App::new(state);
        app.zoom(1.25);
        app.submit().unwrap();

        let center = |world: &World| {
            let pos = world.unit(vehicle).unwrap().pos();
            [f32::from(pos.x) + 0.5, f32::from(pos.y) + 0.5]
        };
        let state = app.state.as_ref().unwrap();
        let visible = app.visible_world(state);
        let focus = center(visible);
        assert_ne!(focus, center(state.game.world()));
        assert_eq!(app.camera.position(visible), focus);

        app.key(KeyCode::ArrowRight).unwrap();
        app.frame_index = TICKS_PER_TURN;
        let visible = app.visible_world(app.state.as_ref().unwrap());
        assert_eq!(app.camera.position(visible), [focus[0] + 4., focus[1]]);
        app.key(KeyCode::Home).unwrap();
        let visible = app.visible_world(app.state.as_ref().unwrap());
        assert_eq!(app.camera.position(visible), center(visible));
        assert_eq!(app.camera.following, Some(Player(1)));
        assert_eq!(app.camera.zoom, 1.25);
    }

    #[test]
    fn right_click_deposit_shows_pickup_before_credit_delivery() {
        let mut app = client_on(Land::arena());
        let unit = app.single().unwrap();
        let at = Pos { x: 3, y: 5 };
        app.cursor = [161., 269.]; // Center of the western ore deposit.
        app.click(PhysicalSize::new(1200, 740), MouseButton::Right)
            .unwrap();
        assert_eq!(app.inputs, [Command::Harvest { unit, at }]);
        app.submit().unwrap();

        let state = app.state.as_ref().unwrap();
        assert_eq!(state.game.world().tick(), 5);
        assert_eq!(app.frame_index, 0);
        // The turn is already committed. Show the trip out, pickup on tick
        // three and return before the credits arrive on tick five.
        for (frame, expected) in [
            (160, 0, 500),
            (160, 0, 500),
            (60, 100, 500),
            (60, 100, 500),
            (60, 0, 600),
        ]
        .into_iter()
        .enumerate()
        {
            app.frame_index = frame;
            let world = app.visible_world(state);
            assert_eq!(world.tick(), frame as u64 + 1);
            let cargo = world.unit(unit).unwrap().cargo();
            assert_eq!(
                (world.resources(at), cargo, world.credits(state.player)),
                expected,
                "frame {frame}"
            );
        }
    }

    #[test]
    fn home_bot_limit_waits_for_escape_after_the_last_frame() -> Result<()> {
        use interface::Leave;
        let mut state = client().state.unwrap();
        state.auto = true;
        state.remaining = 1;
        let mut app = App::new(state);
        app.dock.leave = Leave::Playing;
        app.present(app.next)?;
        assert!(matches!(
            app.next_poll(app.next),
            Some(ControlFlow::WaitUntil(_))
        ));
        for _ in 0..TICKS_PER_TURN {
            app.present(app.next)?;
        }
        assert!(!app.running && app.presentation_finished());
        assert!(matches!(app.next_poll(app.next), Some(ControlFlow::Wait)));
        // A limit alone must never show the opposing side's finances.
        app.key(KeyCode::F4)?;
        assert!(!app.viewing_results());
        app.ask_leave();
        assert_eq!(app.dock.leave, Leave::Confirm);
        assert!(matches!(app.next_poll(app.next), Some(ControlFlow::Wait)));
        app.leave_key(KeyCode::Escape);
        assert!(!app.running);
        app.dock.leave = Leave::Disabled;
        assert!(app.next_poll(app.next).is_none());
        Ok(())
    }

    #[test]
    fn home_replay_waits_at_eof_without_revealing_unfinished_results() -> Result<()> {
        watch_test::replay("home-end", |mut app, saves| {
            app.dock.leave = interface::Leave::Playing;
            app.set_speed(Speed::Turbo);
            app.present(app.next + Duration::from_secs(1))?;
            assert!(app.presentation_finished() && !app.running);
            assert!(matches!(app.next_poll(app.next), Some(ControlFlow::Wait)));
            app.key(KeyCode::F4)?;
            assert!(!app.viewing_results());
            app.ask_leave();
            app.leave_key(KeyCode::Enter);
            assert_eq!(app.dock.leave, interface::Leave::Accepted);
            assert_eq!(&app.state.unwrap().game.save(), saves.last().unwrap());
            Ok(())
        })
    }

    #[test]
    fn home_replay_review_reuses_verified_frames_and_returns_to_the_final_dock() -> Result<()> {
        watch_test::replay("home-review", |mut app, saves| {
            app.dock.leave = interface::Leave::Playing;
            app.set_speed(Speed::Turbo);
            app.present(app.next + Duration::from_secs(1))?;
            assert!(app.at_home_replay_end());
            let tick = |app: &App| app.visible_world(app.state.as_ref().unwrap()).tick();
            let mut c = Canvas::new(1200, 740);
            c.dock = Some(app.dock);
            app.replay_hud_hidden = true;
            assert!(app.dock_click(&mut c, [900., 724.], MouseButton::Left)?);
            assert!(app.watching() && !app.replay_clean());
            assert_eq!(tick(&app), 14);
            assert!(app.dock_step(&c, [1150., 724.]));
            app.step_once()?;
            assert!(app.at_home_replay_end());
            assert_eq!(tick(&app), 15);
            assert!(!app.dock_step(&c, [1150., 724.]));
            app.key(KeyCode::PageUp)?;
            assert_eq!(tick(&app), 10);
            app.key(KeyCode::PageDown)?;
            assert!(app.at_home_replay_end());
            app.key(KeyCode::Comma)?;
            app.key(KeyCode::Period)?;
            assert!(app.at_home_replay_end());
            assert!(app.dock_click(&mut c, [1150., 724.], MouseButton::Left)?);
            assert_eq!(app.dock.leave, interface::Leave::Confirm);
            app.leave_key(KeyCode::Escape);
            assert!(app.at_home_replay_end());
            assert!(!app.running && !app.viewing_results());
            assert_eq!(
                &app.state.as_ref().unwrap().game.save(),
                saves.last().unwrap()
            );
            app.dock.leave = interface::Leave::Disabled;
            app.key(KeyCode::PageUp)?;
            assert_eq!(tick(&app), 15);
            assert!(app.next_poll(app.next).is_none());
            Ok(())
        })
    }

    #[test]
    fn home_replay_displays_final_standings_only_after_verifying_eof() -> Result<()> {
        use moon2510::replay::{Recorder, Replay};
        use std::fs::{self, File};
        use std::io::BufReader;

        let mut state = client().state.unwrap();
        state.game = skirmish::start(Land::arena(), None, 12)?.with_fog()?;
        state.auto = true;
        while !state.finished() {
            state.advance(Vec::new())?;
        }
        assert!(state.game.finished());
        // The final checkpoint is already decided before the terminator
        // is read. Reaching it must still take a playback step.
        let path = std::env::temp_dir().join(format!("moon-home-end-{}.rec", std::process::id()));
        drop(Recorder::start(File::create_new(&path)?, &state.game)?.finish()?);
        let (game, replay) = Replay::open(Land::arena(), BufReader::new(File::open(&path)?))?;
        state.game = game;
        state.playback = Some(replay);
        state.remaining = u32::MAX;
        let mut app = App::new(state);
        app.dock.leave = interface::Leave::Playing;
        assert!(!app.viewing_results());
        assert!(app.dock_step(&Canvas::new(1200, 740), [1150., 724.]));
        app.state.as_mut().unwrap().remaining = 0;
        assert!(!app.viewing_results() && !app.at_home_replay_end());
        app.state.as_mut().unwrap().remaining = u32::MAX;
        app.present(app.next)?;
        fs::remove_file(path)?;
        assert!(app.viewing_results());
        app.key(KeyCode::F4)?;
        assert!(!app.viewing_results());
        let mut dock = Canvas::new(1200, 740);
        dock.dock = Some(app.dock);
        app.dock_click(&mut dock, [1020., 724.], MouseButton::Left)?;
        assert!(app.viewing_results());
        app.dock.leave = interface::Leave::Disabled;
        assert!(!app.viewing_results());
        assert!(app.next_poll(app.next).is_none());
        Ok(())
    }

    #[test]
    fn final_report_waits_for_presentation_and_survives_toggling() -> Result<()> {
        let mut app = client();
        app.state.as_mut().unwrap().remaining = 0;
        app.key(KeyCode::F4)?;
        assert!(!app.viewing_results() && !app.results_hidden);
        let state = app.state.as_mut().unwrap();
        state.remaining = 200;
        state.game = skirmish::start(Land::arena(), None, 12)?.with_fog()?;
        state.game.capture_frames();
        state.auto = true;
        while !app.state.as_ref().unwrap().finished() {
            app.submit()?;
        }
        let before = app.state.as_ref().unwrap().game.save();
        for i in 0..TICKS_PER_TURN {
            app.show_frame(i);
            app.key(KeyCode::F4)?;
            assert!(!app.viewing_results() && !app.results_hidden);
        }
        app.show_frame(TICKS_PER_TURN);
        assert!(app.viewing_results());
        let draw = |app: &App| {
            let mut canvas = Canvas::new(1200, 740);
            app.frame(&mut canvas, app.state.as_ref().unwrap());
            canvas.vertices.len()
        };
        let shown = draw(&app);
        use scene::results::Page;
        assert_eq!(app.results_page, Page::Table);
        app.key(KeyCode::Tab)?;
        assert_eq!(app.results_page, Page::Forces);
        assert!(draw(&app) > 0);
        app.key(KeyCode::ArrowRight)?;
        assert_eq!(app.results_page, Page::Economy);
        assert!(draw(&app) > 0);
        app.shift = true;
        app.key(KeyCode::Tab)?;
        app.shift = false;
        assert_eq!(app.results_page, Page::Forces);
        app.key(KeyCode::ArrowLeft)?;
        assert_eq!(app.results_page, Page::Table);
        let selected = app.selected.clone();
        let size = PhysicalSize::new(1200, 740);
        app.cursor = [600., 370.];
        app.select_button(size, ElementState::Pressed)?;
        app.select_button(size, ElementState::Released)?;
        assert!(!app.viewing_results());
        assert_eq!(app.selected, selected);
        assert!(draw(&app) < shown);
        app.key(KeyCode::F4)?;
        assert!(app.viewing_results());
        assert_eq!(draw(&app), shown);
        assert!(before == app.state.as_ref().unwrap().game.save());
        Ok(())
    }

    #[test]
    fn drawing_and_planning_do_not_advance_or_change_a_match() {
        let mut app = client();
        let state = app.state.as_ref().unwrap();
        let before = state.game.save();
        let mut canvas = Canvas::new(1200, 740);
        app.frame(&mut canvas, state);
        assert!(!canvas.vertices.is_empty());
        assert!(
            canvas
                .vertices
                .iter()
                .all(|v| v.pos.iter().all(|c| c.is_finite()))
        );
        app.cursor = [38., 388.]; // P0 factory, (0,8)
        app.click(PhysicalSize::new(1200, 740), MouseButton::Left)
            .unwrap();
        assert_eq!(app.single().unwrap().get(), 1);
        app.key(KeyCode::KeyB).unwrap();
        assert_eq!(app.inputs.len(), 1);
        assert_eq!(app.state.as_ref().unwrap().game.save(), before);
        app.key(KeyCode::Backspace).unwrap();
        assert!(app.inputs.is_empty());
        app.key(KeyCode::KeyB).unwrap();
        app.submit().unwrap();
        assert_eq!(app.visible_world(app.state.as_ref().unwrap()).tick(), 1);
        let w = app.state.as_ref().unwrap().game.world();
        assert_eq!(w.tick(), 5);
        assert_eq!(w.credits(Player(0)), 400);
    }

    #[test]
    fn a_button_requires_a_position_in_the_current_viewport() -> Result<()> {
        let mut app = client();
        let small = PhysicalSize::new(1200, 740);
        let large = PhysicalSize::new(2400, 1480);
        let device_id = winit::event::DeviceId::dummy();
        let moved = |x: f64, y: f64| WindowEvent::CursorMoved {
            device_id,
            position: (x, y).into(),
        };
        let press = WindowEvent::MouseInput {
            device_id,
            button: MouseButton::Right,
            state: ElementState::Pressed,
        };
        assert!(!app.accept_pointer(&press, small));
        app.accept_pointer(&moved(620., 375.), small);
        app.accept_pointer(&WindowEvent::Resized(small), small);
        assert!(app.accept_pointer(&press, small));
        app.select_button(small, ElementState::Pressed)?;
        assert!(app.drag_start.is_some());

        // The old position would still be on the board, over another tile.
        app.accept_pointer(&WindowEvent::Resized(large), large);
        assert!(app.drag_start.is_none());
        assert_eq!(app.cursor, NO_CURSOR);
        assert!(!app.accept_pointer(&press, large));
        assert!(app.inputs.is_empty());
        app.accept_pointer(&moved(1240., 750.), large);
        assert!(app.accept_pointer(&press, large));
        app.click(large, MouseButton::Right)?;
        assert!(matches!(
            app.inputs.as_slice(),
            [Command::Move {
                to: Pos { x: 16, y: 8 },
                ..
            }]
        ));
        Ok(())
    }

    #[test]
    fn a_late_resize_or_lost_pointer_cancels_camera_drags() {
        let mut app = client();
        let size = PhysicalSize::new(1200, 740);
        let device_id = winit::event::DeviceId::dummy();
        let moved = WindowEvent::CursorMoved {
            device_id,
            position: (620., 375.).into(),
        };
        app.accept_pointer(&moved, size);
        app.middle_button(size, true);
        assert!(app.grab.is_some());
        // inner_size can change before the resize notification arrives.
        app.accept_pointer(&WindowEvent::RedrawRequested, PhysicalSize::new(800, 500));
        assert!(app.grab.is_none());
        assert_eq!(app.cursor, NO_CURSOR);
        for event in [
            WindowEvent::Focused(false),
            WindowEvent::CursorLeft { device_id },
            WindowEvent::CursorMoved {
                device_id,
                position: (-1., 375.).into(),
            },
        ] {
            app.accept_pointer(&moved, size);
            app.panning_map = true;
            app.accept_pointer(&event, size);
            assert!(!app.panning_map);
            assert!(app.cursor_size.is_none());
            assert_eq!(app.cursor, NO_CURSOR);
        }
    }

    #[test]
    fn click_coordinates_follow_zoom_and_exclude_the_hud() {
        let mut app = client();
        app.zoom(2.);
        let state = app.state.as_ref().unwrap();
        let canvas = Canvas::new(2400, 1480);
        let world = state.game.world();
        let view = app.camera.view(&canvas, world);
        assert_eq!(view.pick(&canvas, world, [80., 10.]), None);
        let point = view.pick(&canvas, world, [180., 390.]).unwrap();
        app.cursor = [360., 780.];
        app.click(PhysicalSize::new(2400, 1480), MouseButton::Right)
            .unwrap();
        assert!(
            matches!(app.inputs.as_slice(),[Command::Move{to:Pos{x,y},..}] if (*x,*y)==(point.x,point.y))
        );
    }

    #[test]
    fn client_and_headless_bot_finish_with_identical_state() {
        let mut app = client();
        app.state.as_mut().unwrap().auto = true;
        while !app.state.as_ref().unwrap().finished() {
            app.submit().unwrap();
        }
        let mut headless = client().state.unwrap();
        headless.auto = true;
        let expected = headless.terminal().unwrap().game.save();
        assert_eq!(app.state.unwrap().game.save(), expected);
    }
}
