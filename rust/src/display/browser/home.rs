//! Navigation belongs to this window. Reuse the existing setup and mission
//! pickers so starting here cannot create a different simulation.
mod desktop;
mod files;
pub(crate) use desktop::check_menu;
mod page;
mod player;
mod profiles;
mod resume;
mod settings;
#[cfg(test)]
mod tests;

use super::{
    Action, ActiveEventLoop, App, Arc, Archive, Canvas, ControlFlow, KeyCode, Match, Menu, Picker,
    Result, Window, interface, models, open_picker, setup,
};
use crate::{Prepared, options};
use interface::{Interface, button, frame, label};
use page::{Choice, Page};

#[derive(PartialEq)]
enum Input {
    Home(page::Input),
    Files(files::Input),
    Player(player::Input),
    Setup(setup::Action),
    Mission(Action),
    Focus(bool),
    Set(usize, bool),
    Back,
    Quit,
}

enum Screen {
    Home,
    Files(files::Files),
    Player(player::Player),
    Setup(Box<setup::Setup>),
    Mission(Box<Menu>),
    Settings(usize),
}

#[derive(Clone, Debug, PartialEq, Eq)]
struct Preferences {
    builders: bool,
    style: usize,
    yaw: u16,
    sound: bool,
    overhead: bool,
    symbols: bool,
    hide_map: bool,
    hide_panel: bool,
    hide_compass: bool,
    order_display: crate::display::scene::OrderDisplay,
    health_bars: crate::display::art::HealthBars,
    no_tips: bool,
    system_cursor: bool,
    edge_scroll: bool,
}

const STYLES: [&str; 4] = ["Automatic", "EDsolid", "UCSsolid", "LC"];
impl Default for Preferences {
    fn default() -> Self {
        Self {
            // Most installed maps place one unarmed builder a side. Without
            // construction they are a draw before the first tick.
            builders: true,
            style: 0,
            yaw: 0,
            sound: false,
            overhead: false,
            symbols: false,
            hide_map: false,
            hide_panel: false,
            hide_compass: false,
            order_display: Default::default(),
            health_bars: Default::default(),
            no_tips: false,
            system_cursor: false,
            edge_scroll: false,
        }
    }
}

impl Preferences {
    fn scheme(&self) -> &'static str {
        STYLES[self.style.max(1)]
    }
}

struct Home {
    quit: bool,
    dir: String,
    library: Archive,
    profiles: Result<profiles::Profiles>,
    name: String,
    page: Page,
    screen: Screen,
    prefs: Preferences,
    ui: Option<Arc<Interface>>,
    error: Option<String>,
}

impl Home {
    fn new(dir: String) -> Result<Self> {
        let library = crate::archive(&dir)?;
        let profiles = profiles::Profiles::open(std::path::Path::new("."));
        let (name, prefs) = profiles
            .as_ref()
            .ok()
            .and_then(|p| p.entries().first())
            .cloned()
            .unwrap_or_default();
        let mut home = Self {
            name,
            profiles,
            quit: false,
            dir,
            library,
            page: Page::default(),
            screen: Screen::Home,
            prefs,
            ui: None,
            error: None,
        };
        home.theme(0);
        Ok(home)
    }
    fn entries(&self) -> &[(String, Preferences)] {
        self.profiles.as_ref().map_or(&[], |p| p.entries())
    }
    fn theme(&mut self, background: u8) {
        self.ui = Interface::page(&self.library, background, self.prefs.scheme())
            .ok()
            .map(Arc::new);
    }

    fn open(&mut self, choice: Choice) -> Result<()> {
        let dir = self.dir.as_str();
        match choice {
            Choice::Skirmish | Choice::Multiplayer => {
                let mut flags = vec!["--browse", dir];
                if self.prefs.builders {
                    flags.push("--builders");
                } else {
                    flags.extend(["--placements", dir]);
                }
                let options =
                    options::parse("skirmish".into(), flags.into_iter().map(String::from))?;
                let mut setup = setup::Setup::new(options)?;
                if choice == Choice::Multiplayer {
                    setup.apply(setup::Action::Network);
                }
                self.screen = Screen::Setup(Box::new(setup));
                self.theme(if choice == Choice::Multiplayer {
                    0x84
                } else {
                    0xa3
                });
            }
            Choice::Resume => {
                self.screen = Screen::Files(files::Files::open(std::path::Path::new("."))?);
            }
            Choice::Missions => {
                let options = options::parse(
                    "play".into(),
                    ["--window", "--browse", dir].into_iter().map(String::from),
                )?;
                self.screen = Screen::Mission(Box::new(Menu::new(options, Vec::new(), None)?));
            }
            Choice::Settings => self.screen = Screen::Settings(0),
            Choice::Quit => {}
        }
        Ok(())
    }
    fn back(&mut self) {
        self.error = None;
        self.screen = Screen::Home;
        self.theme(0);
    }

    fn prepared(&self, mut ready: Prepared) -> Prepared {
        if self.prefs.yaw != 0 {
            ready.yaw = Some(self.prefs.yaw);
        }
        if cfg!(feature = "sound") && self.prefs.sound {
            ready.sound = Some(self.dir.clone());
        }
        ready
    }
}

impl Picker for Home {
    type Input = Input;
    const QUIT: Input = Input::Quit;
    fn hover(&mut self, c: &Canvas, cursor: [f32; 2]) {
        if let Screen::Setup(setup) = &mut self.screen {
            setup.hover(c, cursor);
        }
    }
    fn scroll(&self, rows: isize) -> Option<Input> {
        match &self.screen {
            Screen::Files(files) => files.scroll(rows).map(Input::Files),
            Screen::Setup(setup) => setup.scroll(rows).map(Input::Setup),
            Screen::Mission(menu) => menu.scroll(rows).map(Input::Mission),
            _ => None,
        }
    }
    fn clipboard(&self, key: KeyCode) -> Option<Input> {
        let Screen::Setup(setup) = &self.screen else {
            return None;
        };
        setup.clipboard(key).map(Input::Setup)
    }
    fn typed(&self, text: &str) -> Option<Input> {
        if !matches!(self.screen, Screen::Player(_)) || text.len() != 1 {
            return None;
        }
        Some(Input::Player(player::Input::Character(
            text.chars().next()?,
        )))
    }

    fn configure(&self, app: &mut App) {
        self.prefs.apply_display(app);
        #[cfg(feature = "sound")]
        if app.sound_dir.is_none() {
            app.sound_dir = Some(self.dir.clone());
        }
        if let Some(state) = app.state.as_ref()
            && state.game.objective() == crate::Objective::None
            && (state.auto || state.playback.is_some())
        {
            app.interface = interface::skirmish(&self.library, state);
        }
        if app.state.as_ref().is_some_and(|s| {
            s.recording.is_none() && s.save.is_none() && (s.recovery.is_none() || s.peer.is_some())
        }) {
            app.dock.leave = interface::Leave::Playing;
        }
        if self.prefs.style != 0
            && app.interface.is_some()
            && let Ok(ui) = Interface::load(&self.library, self.prefs.scheme())
        {
            app.interface = Some(Arc::new(ui));
        }
    }
    fn reopen_recovery(&mut self, export: crate::display::rescue::Export) {
        if let Screen::Setup(setup) = &mut self.screen {
            setup.reopen_recovery(export);
        } else {
            self.back();
        }
    }

    fn returned(&mut self) {
        // Keep the accepted map, controllers and seed available for a rematch.
        // The picker still owns the frozen opening, never the played world.
        if let Screen::Setup(setup) = &mut self.screen {
            setup.returned();
        } else {
            self.back();
        }
    }

    fn model(&self) -> Option<&Arc<models::Models>> {
        if let Screen::Setup(setup) = &self.screen {
            setup.model()
        } else {
            None
        }
    }

    fn draw(&self, c: &mut Canvas) {
        c.from_home = true;
        if let Screen::Mission(menu) = &self.screen {
            return menu.draw(c);
        }
        if let Some(ui) = &self.ui {
            c.attach_interface(ui);
        }
        if let Screen::Setup(setup) = &self.screen {
            return setup.draw(c);
        }
        interface::backdrop(c);
        if let Screen::Files(files) = &self.screen {
            return files.draw(c, self.error.as_deref());
        }
        if let Screen::Player(player) = &self.screen {
            player.draw(c, self.entries(), &self.prefs);
        } else if let Screen::Settings(index) = self.screen {
            self.draw_settings(c, index);
        } else {
            self.page.draw(c);
        }
        if let Some(error) = &self.error {
            let area = [30., c.h - 74., c.w - 60., 54.];
            frame(c, 35, 0, area);
            label(c, area, error, 0xffdf9f);
        }
    }

    fn key(&self, key: KeyCode) -> Option<Input> {
        match &self.screen {
            Screen::Home => self.page.key(key).map(Input::Home),
            Screen::Player(player) => player.key(key).map(Input::Player),
            Screen::Files(files) => files.key(key).map(Input::Files),
            Screen::Setup(setup) => setup.key(key).map(Input::Setup),
            Screen::Mission(menu) => menu.key(key).map(Input::Mission),
            Screen::Settings(index) => match key {
                KeyCode::Escape => Some(Input::Back),
                KeyCode::ArrowDown | KeyCode::Tab => Some(Input::Focus(true)),
                KeyCode::ArrowUp => Some(Input::Focus(false)),
                KeyCode::Enter | KeyCode::Space => Some(Input::Set(*index, true)),
                KeyCode::ArrowLeft | KeyCode::ArrowRight if self.is_setting_action(*index) => None,
                KeyCode::ArrowRight => Some(Input::Set(*index, true)),
                KeyCode::ArrowLeft => Some(Input::Set(*index, false)),
                KeyCode::F5 if !self.name.is_empty() => {
                    Some(Input::Set(self.settings_count() - 2, true))
                }
                _ => None,
            },
        }
    }

    fn press(&mut self, c: &Canvas, point: [f32; 2]) -> Option<Input> {
        if let Screen::Files(files) = &mut self.screen {
            return files
                .press(c, point.map(|x| x / c.scale), super::presentation_time())
                .map(Input::Files);
        }
        self.click(c, point)
    }
    fn cancel_press(&mut self) {
        if let Screen::Files(files) = &mut self.screen {
            files.cancel_press();
        }
    }

    fn click(&self, c: &Canvas, point: [f32; 2]) -> Option<Input> {
        let logical = point.map(|v| v / c.scale);
        match &self.screen {
            Screen::Home => self.page.click(c, logical).map(Input::Home),
            Screen::Player(player) => player
                .click(c, logical, self.entries().len())
                .map(Input::Player),
            Screen::Files(files) => files.click(c, logical).map(Input::Files),
            Screen::Setup(setup) => setup.click(c, point).map(Input::Setup),
            Screen::Mission(menu) => menu.click(c, point).map(Input::Mission),
            Screen::Settings(_) => (0..self.settings_count())
                .find(|&i| {
                    let [x, y, w, h] = Preferences::rect(c, i);
                    (x..x + w).contains(&logical[0]) && (y..y + h).contains(&logical[1])
                })
                .map(|i| Input::Set(i, true)),
        }
    }

    fn apply(&mut self, input: Input) -> Option<Prepared> {
        self.error = None;
        match input {
            Input::Home(action) => {
                if let Some(choice) = self.page.apply(action) {
                    if choice == Choice::Quit {
                        self.quit = true;
                    } else if matches!(choice, Choice::Skirmish | Choice::Multiplayer) {
                        self.screen = Screen::Player(player::Player {
                            next: choice,
                            name: self.name.clone(),
                            select_text: true,
                        });
                    } else if let Err(e) = self.open(choice) {
                        self.error = Some(e.to_string());
                    }
                }
            }
            Input::Files(files::Input::Back)
            | Input::Setup(setup::Action::Quit)
            | Input::Mission(Action::Quit)
            | Input::Back => self.back(),
            Input::Player(player::Input::Back) => self.back(),
            Input::Player(action) => {
                if let Screen::Player(player) = &mut self.screen {
                    if matches!(action, player::Input::Continue | player::Input::Save) {
                        let name = player.name.trim().to_owned();
                        if action == player::Input::Save {
                            let save = match &mut self.profiles {
                                Ok(profiles) => {
                                    profiles.save(&name, &self.prefs).map_err(|e| e.to_string())
                                }
                                Err(e) => Err(e.to_string()),
                            };
                            if let Err(e) = save {
                                self.error = Some(e);
                                return None;
                            }
                        }
                        self.name = name;
                        let next = player.next;
                        if let Err(e) = self.open(next) {
                            self.error = Some(e.to_string());
                        }
                    } else {
                        let entries = self.profiles.as_ref().map_or(&[][..], |p| p.entries());
                        if let Some(prefs) = player.edit(action, entries) {
                            self.prefs = prefs;
                            self.theme(0);
                        }
                    }
                }
            }
            Input::Files(action) => {
                if let Screen::Files(files) = &mut self.screen {
                    let (path, file) = files.apply(action)?;
                    match resume::from_file(&self.dir, &path, file) {
                        Ok(resume::Launch::Setup(setup)) => {
                            self.screen = Screen::Setup(setup);
                            self.theme(0xa3);
                        }
                        Ok(resume::Launch::Replay(ready)) => return Some(self.prepared(*ready)),
                        Err(e) => self.error = Some(e.to_string()),
                    }
                }
            }
            Input::Setup(action) => {
                if let Screen::Setup(setup) = &mut self.screen {
                    let prepared = setup.apply(action)?;
                    return Some(self.prepared(prepared));
                }
            }
            Input::Mission(action) => {
                if let Screen::Mission(menu) = &mut self.screen {
                    let prepared = menu.apply(action)?;
                    return Some(self.prepared(prepared));
                }
            }
            Input::Focus(next) => {
                let count = self.settings_count();
                if let Screen::Settings(i) = &mut self.screen {
                    *i = (*i + if next { 1 } else { count - 1 }) % count;
                }
            }
            Input::Set(i, forward) => self.settings(i, forward),
            Input::Quit => {}
        }
        None
    }

    fn poll(&mut self, window: &Window, events: &ActiveEventLoop) -> Option<Prepared> {
        if self.quit {
            events.exit();
            return None;
        }
        if let Screen::Setup(setup) = &mut self.screen {
            let ready = setup.poll(window, events)?;
            return Some(self.prepared(ready));
        }
        events.set_control_flow(ControlFlow::Wait);
        None
    }
}

pub(crate) fn home_menu(dir: String) -> Result<Option<Match>> {
    open_picker(Home::new(dir)?, None)
}
