//! The window submits the same command batches as the terminal. A blocking
//! TCP exchange runs off the event thread. No GPU or wall time enters a tick.
mod art;
mod gpu;
mod scene;
mod terrain;

use crate::{Match, Result};
use moon2510::session::TICKS_PER_TURN;
use moon2510::turns::ORDERS_PER_MACHINE;
use moon2510::world::{Command, TICKS_PER_SECOND, UnitId, World};
use std::sync::Arc;
use std::thread::JoinHandle;
use std::time::{Duration, Instant};
use winit::application::ApplicationHandler;
use winit::dpi::{LogicalSize, PhysicalSize};
use winit::event::{ElementState, MouseButton, MouseScrollDelta, WindowEvent};
use winit::event_loop::{ActiveEventLoop, ControlFlow, EventLoop};
use winit::keyboard::{KeyCode, PhysicalKey};
use winit::window::{Window, WindowId};

struct Vertex {
    pos: [f32; 2],
    color: [f32; 4],
    uv: [f32; 2],
}
struct Canvas {
    w: f32,
    h: f32,
    vertices: Vec<Vertex>,
}

struct App {
    window: Option<Arc<Window>>,
    gpu: Option<gpu::Gpu>,
    terrain: Option<Arc<terrain::Terrain>>,
    camera: scene::Camera,
    cursor: [f32; 2],
    selected: Option<UnitId>,
    inputs: Vec<Command>,
    notice: Option<String>,
    state: Option<Match>,
    exchange: Option<JoinHandle<std::result::Result<Match, String>>>,
    next: Instant,
    frame_index: usize,
    running: bool,
    error: Option<Box<dyn std::error::Error>>,
}

impl App {
    fn new(mut state: Match) -> Self {
        state.game.capture_frames();
        let world = state.game.world();
        let selected = world
            .units()
            .find(|u| u.player() == state.player && !u.is_factory())
            .map(|u| u.id());
        let mut camera = scene::Camera::new(world, state.player);
        if state.auto && state.game.objective_text().is_some() {
            camera.following = Some(state.player);
        }
        Self {
            window: None,
            gpu: None,
            terrain: None,
            camera,
            cursor: [0.; 2],
            selected,
            inputs: Vec::new(),
            notice: None,
            running: state.auto,
            state: Some(state),
            exchange: None,
            next: Instant::now() + Duration::from_millis(500),
            frame_index: TICKS_PER_TURN,
            error: None,
        }
    }

    fn visible_world<'a>(&self, state: &'a Match) -> &'a World {
        state.game.frame(self.frame_index)
    }

    fn queue(&mut self, command: Command) -> Result<()> {
        let Some(state) = &self.state else {
            return Ok(());
        };
        if state.auto || state.finished() {
            return Ok(());
        }
        if self.inputs.len() >= ORDERS_PER_MACHINE as usize {
            return Err("too many orders".into());
        }
        let w = state.game.world();
        let mut preview = w.clone();
        for &input in self.inputs.iter().chain([&command]) {
            preview.issue(state.player, input)?;
        }
        self.inputs.push(command);
        Ok(())
    }

    fn click(&mut self, size: PhysicalSize<u32>, button: MouseButton) -> Result<()> {
        let Some(state) = &self.state else {
            return Ok(());
        };
        let world = self.visible_world(state);
        let c = Canvas::new(size.width, size.height);
        let cursor = [
            self.cursor[0] * c.w / size.width.max(1) as f32,
            self.cursor[1] * c.h / size.height.max(1) as f32,
        ];
        let Some(pos) = self.camera.view(&c, world).pick(&c, world, cursor) else {
            return Ok(());
        };
        let hit = world.units().find(|u| u.pos() == pos);
        if button == MouseButton::Left {
            self.selected = hit.filter(|u| u.player() == state.player).map(|u| u.id());
        } else if button == MouseButton::Right
            && let Some(unit) = self.selected
        {
            let command = if let Some(enemy) = hit.filter(|u| u.player() != state.player) {
                Command::Attack {
                    unit,
                    target: enemy.id(),
                }
            } else if world.resources(pos) > 0
                || (world.unit(unit).is_some_and(|u| u.cargo() > 0)
                    && world
                        .land()
                        .point(pos.x, pos.y)
                        .is_some_and(|p| p.resources > 0))
            {
                Command::Harvest { unit, at: pos }
            } else {
                Command::Move { unit, to: pos }
            };
            self.queue(command)?;
        }
        Ok(())
    }

    fn zoom(&mut self, factor: f32) {
        self.camera.zoom = (self.camera.zoom * factor).clamp(0.4, 3.);
    }

    fn key(&mut self, key: KeyCode) -> Result<()> {
        if matches!(
            key,
            KeyCode::ArrowLeft | KeyCode::ArrowRight | KeyCode::ArrowUp | KeyCode::ArrowDown
        ) && let Some(state) = &self.state
        {
            // Start a manual pan from the currently visible vehicle.
            self.camera.focus = self.camera.position(self.visible_world(state));
            self.camera.following = None;
        }
        match key {
            KeyCode::Home => {
                if let Some(state) = &self.state {
                    let mut camera = scene::Camera::new(self.visible_world(state), state.player);
                    camera.zoom = self.camera.zoom;
                    if state.auto && state.game.objective_text().is_some() {
                        camera.following = Some(state.player);
                    }
                    self.camera = camera;
                }
            }
            KeyCode::Enter => {
                self.running = !self.running;
                if self.frame_index == TICKS_PER_TURN {
                    self.next = Instant::now();
                }
            }
            KeyCode::Backspace => {
                self.inputs.pop();
            }
            KeyCode::Equal => self.zoom(1.25),
            KeyCode::Minus => self.zoom(0.8),
            KeyCode::KeyB => {
                if let Some(unit) = self.selected {
                    self.queue(Command::Produce { unit })?;
                }
            }
            KeyCode::KeyS => {
                if let Some(unit) = self.selected {
                    self.queue(Command::Stop { unit })?;
                }
            }
            KeyCode::ArrowLeft => self.camera.focus[0] -= 4.,
            KeyCode::ArrowRight => self.camera.focus[0] += 4.,
            KeyCode::ArrowUp => self.camera.focus[1] -= 4.,
            KeyCode::ArrowDown => self.camera.focus[1] += 4.,
            _ => {}
        }
        if let Some(state) = &self.state {
            let land = state.game.world().land();
            self.camera.focus[0] = self.camera.focus[0].clamp(0., land.width() as f32);
            self.camera.focus[1] = self.camera.focus[1].clamp(0., land.height() as f32);
        }
        Ok(())
    }

    fn submit(&mut self) -> Result<()> {
        let Some(state) = &mut self.state else {
            return Ok(());
        };
        if state.finished() {
            return Ok(());
        }
        let commands = std::mem::take(&mut self.inputs);
        self.frame_index = TICKS_PER_TURN;
        if state.peer.is_some() {
            let mut state = self.state.take().unwrap();
            self.exchange = Some(std::thread::spawn(move || {
                state.advance(commands).map_err(|e| e.to_string())?;
                Ok(state)
            }));
            if let Some(window) = &self.window {
                window.set_title("Moon2510 | Waiting for peers");
            }
        } else {
            let previous = state.game.world().tick();
            state.advance(commands)?;
            if state.game.world().tick() != previous {
                self.after_turn();
            }
        }
        Ok(())
    }

    fn after_turn(&mut self) {
        self.frame_index = 0;
        self.next = Instant::now() + Self::FRAME_TIME;
        if let Some(state) = &self.state {
            self.selected = self
                .selected
                .filter(|id| state.game.world().unit(*id).is_some());
            if state.finished() {
                self.running = false;
            }
        }
        if let Some(window) = &self.window {
            window.set_title("Moon2510");
            window.request_redraw();
        }
    }

    const FRAME_TIME: Duration = Duration::from_millis(1000 / TICKS_PER_SECOND as u64);

    fn poll(&mut self, events: &ActiveEventLoop) -> Result<()> {
        if self.exchange.as_ref().is_some_and(|job| job.is_finished()) {
            let job = self.exchange.take().unwrap();
            self.state = Some(job.join().map_err(|_| "network worker stopped")??);
            self.after_turn();
        }
        let now = Instant::now();
        if self.frame_index < TICKS_PER_TURN && now >= self.next {
            self.frame_index += 1;
            if self.frame_index < TICKS_PER_TURN {
                self.next += Self::FRAME_TIME;
                if let Some(window) = &self.window {
                    window.request_redraw();
                }
            }
        }
        if self.state.as_ref().is_some_and(Match::finished) {
            self.running = false;
        }
        if self.running && self.frame_index == TICKS_PER_TURN && now >= self.next {
            self.submit()?;
        }
        if self.frame_index == TICKS_PER_TURN
            && self.state.as_ref().is_some_and(|s| s.remaining == 0)
        {
            events.exit();
            return Ok(());
        }
        events.set_control_flow(if self.exchange.is_some() {
            ControlFlow::WaitUntil(Instant::now() + Duration::from_millis(10))
        } else if self.running || self.frame_index < TICKS_PER_TURN {
            ControlFlow::WaitUntil(self.next)
        } else {
            ControlFlow::Wait
        });
        Ok(())
    }

    fn open(&mut self, events: &ActiveEventLoop) -> Result<()> {
        let attributes = Window::default_attributes()
            .with_title("Moon2510")
            .with_inner_size(LogicalSize::new(1200, 740))
            .with_min_inner_size(LogicalSize::new(800, 500));
        let window = Arc::new(events.create_window(attributes)?);
        self.gpu = Some(gpu::Gpu::new(window.clone(), self.terrain.clone())?);
        window.request_redraw();
        self.window = Some(window);
        Ok(())
    }

    fn redraw(&mut self, size: PhysicalSize<u32>) -> Result<()> {
        if let Some(state) = &self.state {
            let mut c = Canvas::new(size.width, size.height);
            self.frame(&mut c, state);
            if let Some(gpu) = &mut self.gpu {
                gpu.draw(&c.vertices)?;
            }
        }
        Ok(())
    }

    fn fail(&mut self, events: &ActiveEventLoop, error: Box<dyn std::error::Error>) {
        self.error = Some(error);
        events.exit();
    }
}

impl ApplicationHandler for App {
    fn resumed(&mut self, events: &ActiveEventLoop) {
        if self.window.is_none()
            && let Err(e) = self.open(events)
        {
            self.fail(events, e);
        }
    }

    fn window_event(&mut self, events: &ActiveEventLoop, _id: WindowId, event: WindowEvent) {
        let Some(window) = self.window.clone() else {
            return;
        };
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
            WindowEvent::RedrawRequested => {
                if let Err(e) = self.redraw(window.inner_size()) {
                    self.fail(events, e);
                }
                return;
            }
            WindowEvent::CursorMoved { position, .. } => {
                self.cursor = [position.x as f32, position.y as f32];
                return;
            }
            WindowEvent::MouseInput {
                state: ElementState::Pressed,
                button,
                ..
            } => self.click(window.inner_size(), button),
            WindowEvent::MouseWheel { delta, .. } => {
                let dy = match delta {
                    MouseScrollDelta::LineDelta(_, y) => y,
                    MouseScrollDelta::PixelDelta(p) => p.y as f32 / 40.,
                };
                self.zoom(1.14f32.powf(dy));
                Ok(())
            }
            WindowEvent::KeyboardInput { event, .. }
                if event.state.is_pressed() && !event.repeat =>
            {
                let PhysicalKey::Code(key) = event.physical_key else {
                    return;
                };
                if key == KeyCode::Escape {
                    events.exit();
                    return;
                }
                // Invalid input can be corrected. A failed turn can include
                // a desync or a recording I/O error and must stop the match.
                if key == KeyCode::Space {
                    self.running = false;
                    if let Err(error) = self.submit() {
                        self.fail(events, error);
                        return;
                    }
                    Ok(())
                } else {
                    self.key(key)
                }
            }
            _ => return,
        };
        self.notice = result.err().map(|e| e.to_string());
        window.request_redraw();
    }

    fn about_to_wait(&mut self, events: &ActiveEventLoop) {
        if let Err(e) = self.poll(events) {
            self.fail(events, e);
        }
    }
}

pub(super) fn run(state: Match, wd_dir: Option<&std::path::Path>) -> Result<Match> {
    let terrain =
        wd_dir.and_then(
            |dir| match terrain::Terrain::load(dir, state.game.world().land()) {
                Ok(tiles) => Some(Arc::new(tiles)),
                Err(error) => {
                    eprintln!("Using procedural terrain: {error}");
                    None
                }
            },
        );
    let mut app = App::new(state);
    app.terrain = terrain;
    EventLoop::new()?.run_app(&mut app)?;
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

    fn client() -> App {
        client_on(Land::flat(32, 16).unwrap())
    }

    fn client_on(land: Land) -> App {
        App::new(Match {
            game: skirmish::start(land, None, 12).unwrap(),
            player: Player(0),
            peer: None,
            recording: None,
            playback: None,
            remaining: 200,
            auto: false,
            trace: false,
        })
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
        let unit = app.selected.unwrap();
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
        assert_eq!(app.selected.unwrap().get(), 1);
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
