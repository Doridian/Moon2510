//! Local, direct launches only. No match exists until a mission is confirmed.
use super::scene::{GOLD, INK, MUTED, PAPER, minimap};
use super::*;
use crate::{Archive, Land, Map, Mode, Surface, options::Options};

struct Briefing {
    name: &'static str,
    goal: [&'static str; 2],
    controls: &'static str,
}

fn briefing(surface: Surface) -> Briefing {
    let (name, goal, controls) = match surface {
        Surface::Tutorial => (
            "ED    Field training",
            [
                "Follow the lessons to build a base,",
                "scout the area and fight.",
            ],
            "P power plant   F factory   B produce",
        ),
        Surface::Ed1 => (
            "ED 1  Assault and mining",
            [
                "Destroy the LC structures, then",
                "send carriers to haul ore.",
            ],
            "2 army   5 target   1 builder   4 carrier",
        ),
        Surface::Ed2 => (
            "ED 2  Strike the UCS",
            [
                "Reduce the UCS force to fewer than",
                "10 vehicles and 5 buildings.",
            ],
            "2 army   5 target   6 factory   B produce",
        ),
        Surface::Lc => (
            "LC 1  Research defense",
            [
                "Protect all three research centers",
                "through six waves of ED attacks.",
            ],
            "1 labs   3 factory   B produce   4 threat",
        ),
        Surface::Lc2 => (
            "LC 2  Strike the ED",
            [
                "Destroy every ED building while",
                "keeping your own base alive.",
            ],
            "2 army   3 factory   B produce   4 target",
        ),
        Surface::Ucs1 => (
            "UCS 1  Surface route",
            [
                "Guide your command unit through the",
                "marked waypoint and on to the exit.",
            ],
            "Home command unit   Right click to move",
        ),
        Surface::Ucs2 => (
            "UCS 2  Hold the line",
            [
                "Keep the command unit alive until",
                "the defense timer expires.",
            ],
            "Home command unit   Drag to select",
        ),
        Surface::Ucs3 => (
            "UCS 3  Capture and build",
            [
                "Scout the base, build a power plant",
                "and four factories, then attack.",
            ],
            "1 builder   2 army   3 factory   4 target",
        ),
    };
    Briefing {
        name,
        goal,
        controls,
    }
}

const ROWS: usize = 8;
const CYAN: u32 = 0x79d6f1;
const PANEL: u32 = 0x14242e;
const ACTIVE: u32 = 0x213948;
const START: [f32; 4] = [832., 621., 328., 70.];

fn row(index: usize) -> [f32; 4] {
    [40., 126. + 60. * index as f32, 430., 54.]
}

#[derive(Debug, PartialEq)]
enum Action {
    Select(usize),
    Launch,
    Quit,
}

struct Menu {
    options: Options,
    maps: Vec<std::result::Result<Land, String>>,
    selected: usize,
    error: Option<String>,
}

impl Menu {
    fn new(options: Options) -> Result<Self> {
        let Map::Browse(dir) = &options.map else {
            return Err("missing mission directory".into());
        };
        let data = Archive::open(dir)?;
        let maps = Surface::ALL
            .iter()
            .map(|s| {
                data.mission(s.name())
                    .map(|(_, l)| l)
                    .map_err(|e| e.to_string())
            })
            .collect();
        Ok(Self {
            options,
            maps,
            selected: 0,
            error: None,
        })
    }

    fn prepare(&self) -> Result<crate::Prepared> {
        let Map::Browse(dir) = &self.options.map else {
            return Err("missing mission directory".into());
        };
        let mut options = self.options.clone();
        options.map = Map::Surface(dir.clone(), Surface::ALL[self.selected]);
        crate::prepare(options)
    }

    fn first(&self) -> usize {
        self.selected
            .saturating_sub(ROWS / 2)
            .min(self.maps.len().saturating_sub(ROWS))
    }

    fn offset(&self, delta: isize) -> Action {
        Action::Select(
            (self.selected as isize + delta).rem_euclid(self.maps.len() as isize) as usize,
        )
    }

    fn key(&self, key: KeyCode) -> Option<Action> {
        use KeyCode::*;
        Some(match key {
            Escape => Action::Quit,
            Enter | NumpadEnter => Action::Launch,
            ArrowUp => self.offset(-1),
            ArrowDown => self.offset(1),
            _ => {
                let keys = [
                    Digit1, Digit2, Digit3, Digit4, Digit5, Digit6, Digit7, Digit8, Digit9,
                ];
                let index = keys.iter().position(|&k| k == key)?;
                return (index < self.maps.len()).then_some(Action::Select(index));
            }
        })
    }

    fn click(&self, c: &Canvas, [x, y]: [f32; 2]) -> Option<Action> {
        let x = x / c.scale - (c.w - 1200.) / 2.;
        let y = y / c.scale - (c.h - 740.) / 2.;
        let hit = |[u, v, w, h]: [f32; 4]| (u..u + w).contains(&x) && (v..v + h).contains(&y);
        if hit(START) {
            return Some(Action::Launch);
        }
        (0..ROWS.min(self.maps.len()))
            .find(|&i| hit(row(i)))
            .map(|i| Action::Select(self.first() + i))
    }

    fn draw(&self, c: &mut Canvas) {
        let x = (c.w - 1200.) / 2.;
        let y = (c.h - 740.) / 2.;
        let demo = matches!(self.options.mode, Mode::Demo);
        c.rect(0., 0., c.w, c.h, INK);
        c.text(x + 40., y + 38., "MOON2510", 3., CYAN);
        c.text(x + 40., y + 86., "STANDALONE MISSIONS", 1.8, PAPER);
        c.text(
            x + 498.,
            y + 45.,
            if demo { "LOCAL DEMO" } else { "LOCAL PLAY" },
            2.,
            GOLD,
        );
        c.text(
            x + 498.,
            y + 85.,
            "No campaign progress is changed.",
            1.65,
            MUTED,
        );
        for (i, surface) in Surface::ALL
            .iter()
            .enumerate()
            .skip(self.first())
            .take(ROWS)
        {
            let [u, v, w, h] = row(i - self.first());
            let selected = i == self.selected;
            let color = if self.maps[i].is_err() {
                0xff9281
            } else if selected {
                GOLD
            } else {
                MUTED
            };
            c.rect(x + u, y + v, w, h, if selected { ACTIVE } else { PANEL });
            if selected {
                c.rect(x + u, y + v, 5., h, color);
            }
            c.text(
                x + u + 18.,
                y + v + 20.,
                &format!("{:02}", i + 1),
                1.8,
                color,
            );
            c.text(
                x + u + 65.,
                y + v + 20.,
                briefing(*surface).name,
                1.62,
                if selected { PAPER } else { color },
            );
        }
        let surface = Surface::ALL[self.selected];
        let info = briefing(surface);
        c.rect(x + 494., y + 126., 666., 474., PANEL);
        c.rect(x + 514., y + 146., 246., 246., INK);
        let map = &self.maps[self.selected];
        let dimensions = match map {
            Ok(land) => {
                if self.options.fog {
                    c.text(x + 546., y + 262., "FOG OF WAR", 2., MUTED);
                } else {
                    minimap::preview(c, land, [x + 637., y + 269.], 238.);
                }
                format!("{} x {} tiles", land.width(), land.height())
            }
            Err(_) => "Map unavailable".into(),
        };
        c.text(x + 788., y + 165., "BATTLEFIELD", 1.65, CYAN);
        c.text(x + 788., y + 202., &dimensions, 2., PAPER);
        let turns = self.options.turns.unwrap_or_else(|| surface.turns());
        c.text(x + 788., y + 253., &format!("{turns} turns"), 1.7, MUTED);
        c.text(
            x + 788.,
            y + 289.,
            &format!("Seed {}", self.options.seed.unwrap_or(2510)),
            1.46,
            MUTED,
        );
        c.text(
            x + 788.,
            y + 345.,
            if self.options.fog {
                "Fog enabled"
            } else {
                "Open visibility"
            },
            1.65,
            PAPER,
        );
        c.text(x + 520., y + 415., "OBJECTIVE", 1.6, CYAN);
        for (i, line) in info.goal.iter().enumerate() {
            c.text(x + 520., y + 446. + 28. * i as f32, line, 1.85, PAPER);
        }
        c.rect(x + 516., y + 516., 620., 1., ACTIVE);
        c.text(
            x + 520.,
            y + 535.,
            if demo {
                "ENTER pause   TAB 8x   SHIFT+TAB 64x"
            } else {
                info.controls
            },
            1.56,
            GOLD,
        );
        c.text(
            x + 520.,
            y + 566.,
            if demo {
                "Arrows pan   Mouse wheel zooms"
            } else {
                "Right click orders   ENTER run / pause"
            },
            1.56,
            MUTED,
        );
        if let Some(error) = self.error.as_ref().or_else(|| map.as_ref().err()) {
            c.text(x + 40., y + 631., "Unable to start mission", 1.8, 0xff9281);
            let msg: String = error
                .chars()
                .filter(|ch| ch.is_ascii_graphic() || *ch == ' ')
                .take(58)
                .collect();
            c.text(x + 40., y + 668., &msg, 1.42, MUTED);
        } else {
            c.text(
                x + 40.,
                y + 630.,
                &format!("Mission {} of {}", self.selected + 1, self.maps.len()),
                1.75,
                PAPER,
            );
            c.text(
                x + 40.,
                y + 668.,
                "Click, use arrows or press a number     ESC exit",
                1.55,
                MUTED,
            );
        }
        let [u, v, w, h] = START;
        c.rect(x + u, y + v, w, h, if map.is_err() { ACTIVE } else { GOLD });
        c.text(
            x + u + 26.,
            y + v + 28.,
            if map.is_err() {
                "UNAVAILABLE"
            } else if demo {
                "ENTER   WATCH DEMO"
            } else {
                "ENTER   START"
            },
            1.68,
            if map.is_err() { MUTED } else { INK },
        );
    }
}

// Keep one native window and one event loop through the hand-off. The tactical
// renderer needs a fresh texture atlas, so release the menu surface first.
struct Browser {
    menu: Menu,
    cursor: [f32; 2],
    view: Option<(Arc<Window>, gpu::Gpu)>,
    app: Option<App>,
    error: Option<Box<dyn std::error::Error>>,
}

impl Browser {
    fn open(&mut self, events: &ActiveEventLoop) -> Result<()> {
        let window = App::make_window(events)?;
        let gpu = gpu::Gpu::new(window.clone(), None, None)?;
        window.request_redraw();
        self.view = Some((window, gpu));
        Ok(())
    }

    fn input(&mut self, events: &ActiveEventLoop, event: WindowEvent) -> Result<()> {
        let Some((window, gpu)) = &mut self.view else {
            return Ok(());
        };
        let size = window.inner_size();
        let canvas = || Canvas::new(size.width, size.height);
        let action = match event {
            WindowEvent::CloseRequested => Some(Action::Quit),
            WindowEvent::Resized(size) => {
                gpu.resize(size);
                None
            }
            WindowEvent::RedrawRequested => {
                let mut c = canvas();
                self.menu.draw(&mut c);
                return gpu.draw(&c);
            }
            WindowEvent::CursorMoved { position, .. } => {
                self.cursor = [position.x as f32, position.y as f32];
                return Ok(());
            }
            WindowEvent::MouseInput {
                button: MouseButton::Left,
                state: ElementState::Pressed,
                ..
            } => self.menu.click(&canvas(), self.cursor),
            WindowEvent::KeyboardInput { event, .. }
                if event.state.is_pressed() && !event.repeat =>
            {
                let PhysicalKey::Code(key) = event.physical_key else {
                    return Ok(());
                };
                self.menu.key(key)
            }
            _ => return Ok(()),
        };
        window.request_redraw();
        match action {
            Some(Action::Quit) => events.exit(),
            Some(Action::Select(i)) => {
                self.menu.selected = i;
                self.menu.error = None;
            }
            Some(Action::Launch) if self.menu.maps[self.menu.selected].is_ok() => {
                match self.menu.prepare() {
                    Err(e) => self.menu.error = Some(e.to_string()),
                    Ok(ready) => {
                        let window = window.clone();
                        self.view = None;
                        self.menu.maps.clear();
                        let mut app = with_assets(ready);
                        app.cursor = self.cursor;
                        app.attach(window)?;
                        self.app = Some(app);
                    }
                }
            }
            _ => {}
        }
        Ok(())
    }
}

impl ApplicationHandler for Browser {
    fn resumed(&mut self, events: &ActiveEventLoop) {
        if let Some(app) = &mut self.app {
            app.resumed(events);
        } else if self.view.is_none()
            && let Err(e) = self.open(events)
        {
            self.error = Some(e);
            events.exit();
        }
    }

    fn window_event(&mut self, events: &ActiveEventLoop, id: WindowId, event: WindowEvent) {
        if let Some(app) = &mut self.app {
            app.window_event(events, id, event);
        } else if let Err(e) = self.input(events, event) {
            self.error = Some(e);
            events.exit();
        }
    }

    fn about_to_wait(&mut self, events: &ActiveEventLoop) {
        if let Some(app) = &mut self.app {
            app.about_to_wait(events);
        } else {
            events.set_control_flow(ControlFlow::Wait);
        }
    }
}

pub(crate) fn browse(options: Options) -> Result<Option<Match>> {
    let mut browser = Browser {
        menu: Menu::new(options)?,
        cursor: [0.; 2],
        view: None,
        app: None,
        error: None,
    };
    EventLoop::new()?.run_app(&mut browser)?;
    if let Some(e) = browser.error {
        return Err(e);
    }
    browser.app.map(result).transpose()
}

#[cfg(test)]
mod tests {
    use super::*;

    fn options(dir: &str) -> Options {
        crate::parse(
            "play".into(),
            ["--window", "--browse", dir].into_iter().map(String::from),
        )
        .unwrap()
    }

    fn menu() -> Menu {
        Menu {
            options: options("missing"),
            selected: 0,
            maps: Surface::ALL.iter().map(|_| Ok(Land::arena())).collect(),
            error: None,
        }
    }

    #[test]
    fn navigation_needs_explicit_confirmation() {
        let mut menu = menu();
        assert_eq!(menu.key(KeyCode::Escape), Some(Action::Quit));
        assert_eq!(
            menu.key(KeyCode::ArrowUp),
            Some(Action::Select(menu.maps.len() - 1))
        );
        assert_eq!(menu.key(KeyCode::Digit3), Some(Action::Select(2)));
        menu.selected = menu.maps.len() - 1;
        assert_eq!(menu.key(KeyCode::ArrowDown), Some(Action::Select(0)));
        assert_eq!(menu.key(KeyCode::Enter), Some(Action::Launch));
        assert_eq!(menu.key(KeyCode::Space), None);
    }

    #[test]
    fn layout_and_pointer_agree_at_minimum_size_and_wide_aspect() {
        let mut menu = menu();
        for (w, h) in [(800, 500), (2560, 1080), (1024, 1344)] {
            let mut canvas = Canvas::new(w, h);
            menu.draw(&mut canvas);
            let at = |x: f32, y: f32| {
                menu.click(
                    &canvas,
                    [
                        (x + (canvas.w - 1200.) / 2.) * canvas.scale,
                        (y + (canvas.h - 740.) / 2.) * canvas.scale,
                    ],
                )
            };
            assert_eq!(at(45., 150.), Some(Action::Select(0)));
            assert_eq!(at(110., 182.), None);
            assert_eq!(at(210., 385.), Some(Action::Select(4)));
            assert_eq!(at(900., 660.), Some(Action::Launch));
            assert_eq!(at(810., 660.), None);
            assert!(
                canvas
                    .vertices
                    .iter()
                    .all(|v| v.pos.iter().all(|x| x.abs() <= 1.))
            );
        }
        menu.maps[0] = Err("unavailable".repeat(100));
        menu.draw(&mut Canvas::new(800, 500));
    }

    #[test]
    fn fog_hides_all_terrain_before_launch() {
        let mut menu = menu();
        menu.options.fog = true;
        let draw = |m: &Menu| {
            let mut canvas = Canvas::new(1200, 740);
            m.draw(&mut canvas);
            canvas
                .vertices
                .into_iter()
                .map(|v| (v.pos, v.color))
                .collect::<Vec<_>>()
        };
        let masked = draw(&menu);
        let old = menu.maps[0].as_ref().unwrap();
        menu.maps[0] = Ok(Land::flat(old.width(), old.height()).unwrap());
        assert_eq!(masked, draw(&menu));
        menu.options.fog = false;
        assert_ne!(masked, draw(&menu));
    }

    #[test]
    #[ignore = "requires MOON_WD"]
    fn direct_missions_share_the_window_launch_path() -> Result<()> {
        let mut menu = Menu::new(options(&std::env::var("MOON_WD")?))?;
        for (index, surface) in Surface::ALL.iter().enumerate() {
            menu.selected = index;
            let mut canvas = Canvas::new(800, 500);
            menu.draw(&mut canvas);
            let preview = menu.maps[index].as_ref().unwrap();
            let prepared = menu.prepare()?;
            let state = prepared.state;
            assert_eq!(
                crate::terrain_id(preview),
                crate::terrain_id(state.game.world().land())
            );
            assert!(surface.accepts(state.game.objective()));
            assert_eq!(state.remaining, surface.turns());
            assert_eq!(state.player, crate::Player(1));
            assert!(!state.auto && state.peer.is_none() && prepared.mission.is_some());
        }
        menu.options.mode = Mode::Demo;
        menu.options.turns = Some(7);
        menu.options.fog = true;
        let state = menu.prepare()?.state;
        assert!(state.auto && state.game.world().fog_enabled());
        assert_eq!(state.remaining, 7);
        Ok(())
    }
}
