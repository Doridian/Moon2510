//! Local launch screens share a window with the resulting game.
mod cargo;
mod factory;
mod home;
pub(crate) use home::{check_menu, home_menu};
mod research;
mod setup;
mod waiting;
use super::scene::{GOLD, INK, MUTED, PAPER, minimap};
use super::wheel;
use super::*;
use crate::{
    Archive, Land, Map, Mode, Surface,
    campaigns::{self, Launch},
    options::Options,
};
use moon2510::eco::campaign::Entry;

// The form and active listener must agree on which endpoints travel in
// an invite. A local interface index cannot be reused on another host.
fn shareable(endpoint: std::net::SocketAddr) -> bool {
    if endpoint.port() == 0
        || matches!(endpoint, std::net::SocketAddr::V6(v6) if v6.scope_id() != 0)
    {
        return false;
    }
    let ip = endpoint.ip().to_canonical();
    !ip.is_unspecified()
        && !ip.is_multicast()
        && !matches!(ip, std::net::IpAddr::V4(v4) if v4.is_broadcast())
}

struct Briefing {
    name: &'static str,
    goal: [&'static str; 2],
    controls: &'static str,
}

fn briefing(surface: Surface) -> Briefing {
    let (name, goal, controls) = match surface {
        Surface::TutorialUcs => (
            "UCS   Field training",
            [
                "Build a base and harvest ore.",
                "Scout northeast and defeat ED.",
            ],
            "1 builder   2 base   3 factory   4 harvester",
        ),
        Surface::TutorialLc => (
            "LC    Orbital training",
            ["Build a solar base, train tanks", "and sink the UCS ships."],
            "P controller   V panel   A battery",
        ),
        Surface::TutorialEd3 => (
            "ED    Transport training",
            [
                "Build a landing zone, then send",
                "a builder and 5000 credits.",
            ],
            "H landing zone   B dispatch",
        ),
        Surface::Tutorial => (
            "ED    Field training",
            [
                "Follow the lessons to build a base,",
                "scout the area and fight.",
            ],
            "P power plant   F factory   B produce",
        ),
        Surface::Salvage => (
            "ED    Salvage and capture",
            [
                "Recycle the vehicles, sell buildings",
                "and capture enemy forces.",
            ],
            "RMB recycle or capture   X sell",
        ),
        Surface::Passage => (
            "ED    Bridge and tunnels",
            [
                "Build a crossing, dig a tunnel",
                "and airlift your constructor.",
            ],
            "1 Gruz   G build   E gate   L layer",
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
        Surface::Ed3 => (
            "ED 3  Repair and escort",
            [
                "Restore three allied buildings,",
                "then escort at least four trucks.",
            ],
            "1 repair   2 army   3 trucks   4 allies",
        ),
        Surface::Ed4 => (
            "ED 4  Expand and attack",
            [
                "Reach eight buildings. Defend the",
                "base and destroy every UCS building.",
            ],
            "1 builder   2 army   5 UCS   6 factory",
        ),
        Surface::Ed5 => (
            "ED 5  Defend the alliance",
            [
                "Protect the allied base and destroy",
                "the rebel ED buildings.",
            ],
            "1 builder   2 army   5 target   6 factory",
        ),
        Surface::Ed10 => (
            "ED 10  Final assault",
            [
                "Eliminate every LC unit and structure.",
                "Build factories to replenish the army.",
            ],
            "1 builder   2 army   5 target   6 factory",
        ),
        Surface::Ed9 => (
            "ED 9  Radar escort",
            [
                "Keep both radar units near the marker.",
                "Capture the neutral LC headquarters.",
            ],
            "7 radar   5 target   1 builder   2 army",
        ),
        Surface::Ed8 => (
            "ED 8  Command centers",
            [
                "Destroy enemy structures before time runs out.",
                "Park carriers beside all four neutral centers.",
            ],
            "1 builder   2 army   5 target   6 factory",
        ),
        Surface::Ed6 => (
            "ED 6  Destroy the dam",
            [
                "Clear the main enemy base.",
                "Escort two trucks to the dam.",
            ],
            "2 army   5 target   6 factory   7 truck",
        ),
        Surface::Ed7 => (
            "ED 7  Defend the dam",
            [
                "Keep a building standing.",
                "Survive the raids and clear stragglers.",
            ],
            "2 army   4 carrier   5 target   6 factory",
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
        Surface::Lc3 => (
            "LC 3  Silence the artillery",
            [
                "Clear the ED artillery positions,",
                "then destroy the remaining buildings.",
            ],
            "1 guns   2 army   3 support   4 target",
        ),
        Surface::Lc4 => (
            "LC 4  Capture the UCS headquarters",
            [
                "Escort the hacker to the enemy HQ.",
                "Right-click the HQ to capture it.",
            ],
            "1 hacker   2 army   3 landing   4 target",
        ),
        Surface::Lc5 => (
            "LC 5  Protect the colony",
            [
                "Save at least ten colony buildings.",
                "Destroy the hostile UCS base.",
            ],
            "1 scout   2 army   3 colony   4 target",
        ),
        Surface::Lc6 => (
            "LC 6  Rescue the radar vehicle",
            [
                "Escort the radar vehicle home.",
                "Protect your headquarters.",
            ],
            "1 radar   2 army   3 HQ   4 drop-off",
        ),
        Surface::Lc7 => (
            "LC 7  Recover the artifact",
            [
                "Land a base before tick 6000.",
                "Protect the labs and defeat ED.",
            ],
            "F factory   P controller   V panel",
        ),
        Surface::Lc8 => (
            "LC 8  Defend the colony",
            [
                "Stop quake tanks underground.",
                "Hold out, then defeat UCS.",
            ],
            "B build   E enter gate   L layer",
        ),
        Surface::Lc10 => (
            "LC 10  Hold the line",
            [
                "Hold one base until ED arrives.",
                "Protect the ED missile tanks.",
            ],
            "B build   E enter gate   L layer",
        ),
        Surface::Lc9 => (
            "LC 9  Disable Golan",
            [
                "Escort the technician to the HQ.",
                "Use ion tanks to disable it.",
            ],
            "1 technician   3 ions   4 objective",
        ),
        Surface::Ucs1 => (
            "UCS 1  Command route",
            [
                "Reach the waypoint. Scout below or",
                "stay on the surface for the exit.",
            ],
            "E enter gate   L view   Home find unit",
        ),
        Surface::Ucs2 => (
            "UCS 2  Hold the line",
            [
                "Protect the commander. Build a shaft",
                "and stop the guns below your base.",
            ],
            "1 builder   G place shaft   E enter",
        ),
        Surface::Ucs5 => (
            "UCS 5  Rebel lines",
            [
                "Follow the automatic tunnel crossing.",
                "Build a base. Defeat rebels and LC.",
            ],
            "L layer   1 builder   2 army   4 target",
        ),
        Surface::Ucs10 => (
            "UCS 10  Final alliance",
            [
                "Protect your commander and both allied bases.",
                "Destroy Golan before time expires.",
            ],
            "2 army   3 factory   4 target   5 commander",
        ),
        Surface::Ucs9 => (
            "UCS 9  ED alliance",
            [
                "Protect your commander and ED base.",
                "Destroy all Golan forces.",
            ],
            "1 builder   2 army   4 target   5 commander",
        ),
        Surface::Ucs8 => (
            "UCS 8  Golan",
            [
                "Protect your commander and Fang.",
                "Leave under 10 units and sites total.",
            ],
            "2 army   4 target   5 commander   6 Fang",
        ),
        Surface::Ucs7 => (
            "UCS 7  Repel the fleet",
            [
                "Build outside the quake zone.",
                "Clear both bases and sink the fleet.",
            ],
            "1 builder   5 airfield   B bomber",
        ),
        Surface::Ucs6 => (
            "UCS 6  Capture the convoy",
            [
                "Stay clear until the convoy arrives.",
                "Defeat ED and LC. Save three trucks.",
            ],
            "1 builder   2 army   3 factory   4 target",
        ),
        Surface::Ucs4 => (
            "UCS 4  Tunnel convoy",
            [
                "Build five structures, destroy the ED",
                "base and secure the tunnel entrance.",
            ],
            "1 builder   2 army   3 factory   4 target",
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
const BUILD: [f32; 4] = [494., 621., 320., 70.];

fn row(index: usize) -> [f32; 4] {
    [40., 126. + 60. * index as f32, 430., 54.]
}

#[derive(Debug, PartialEq)]
enum Action {
    Cargo(u32),
    Carriers(u8),
    Factory,
    Vehicle(usize),
    UseDesign,
    Research,
    Project(usize),
    Order(crate::journal::Action),
    Select(usize),
    Launch,
    Skirmish,
    Quit,
}

struct Row {
    surface: Option<Surface>,
    entry: Option<Entry>,
}

impl Row {
    fn direct(surface: Surface) -> Self {
        Self {
            surface: Some(surface),
            entry: None,
        }
    }

    fn name(&self) -> &str {
        if let Some(e) = &self.entry {
            &e.mission_name
        } else {
            self.surface.expect("direct rows have a surface").name()
        }
    }

    fn title(&self) -> String {
        if let Some(s) = self.surface {
            briefing(s).name.to_owned()
        } else {
            self.name()
                .chars()
                .filter(char::is_ascii_graphic)
                .take(24)
                .collect()
        }
    }
}

fn load_preview(data: &Archive, row: &Row) -> Result<Land> {
    let name = if let Some(e) = &row.entry {
        let script = data.script(&format!("Scripts/Campaigns/{}", e.script_name))?;
        if script.events().len() != 22 {
            return Err("expected mission script for campaign surface".into());
        }
        format!("Levels/{}", e.mission_name)
    } else {
        row.name().to_owned()
    };
    Ok(data.mission(&name)?.1)
}

struct Menu {
    stock: Option<cargo::Stock>,
    factory: Option<factory::Panel>,
    factory_targets: Option<&'static str>,
    research: Option<research::Panel>,
    options: Options,
    rows: Vec<Row>,
    home: Option<u32>,
    library: Option<Archive>,
    preview: std::result::Result<Land, String>,
    selected: usize,
    error: Option<String>,
}

impl Menu {
    fn new(options: Options, entries: Vec<Entry>, home: Option<u32>) -> Result<Self> {
        let dir = match &options.map {
            Map::Browse(path) => path.as_path(),
            Map::Campaign(path, _) if !entries.is_empty() => std::path::Path::new(path),
            _ => return Err("no selectable missions".into()),
        };
        let data = Archive::open(dir)?;
        let rows = if matches!(options.map, Map::Browse(_)) {
            Surface::ALL.into_iter().map(Row::direct).collect()
        } else {
            entries
                .into_iter()
                .map(|entry| {
                    // An installed script with a familiar map name can still
                    // have different logic. Verify the same pair as --select.
                    let surface = Surface::lookup(&data, &entry).ok();
                    Row {
                        surface,
                        entry: Some(entry),
                    }
                })
                .collect()
        };
        let mut menu = Self {
            stock: None,
            factory: None,
            factory_targets: None,
            research: None,
            library: Some(data),
            options,
            rows,
            home,
            selected: 0,
            preview: Err(String::new()),
            error: None,
        };
        menu.select(0);
        menu.factory_targets = menu.initial_targets();
        Ok(menu)
    }

    // The ECO table can hold up to 1000 slots. Retain one terrain preview.
    fn select(&mut self, index: usize) {
        let changed = self.selected != index;
        self.selected = index;
        if changed || !self.can_design() {
            self.options.factory_design = None;
            self.options.factory_slots = 0;
            self.factory_targets = None;
        }
        self.error = None;
        let row = &self.rows[index];
        let data = self
            .library
            .as_ref()
            .expect("menu owns archive until handoff");
        self.preview = load_preview(data, row).map_err(|e| e.to_string());
        if changed {
            self.options.ed4_cargo = None;
            self.options.ucs7_cargo = None;
            self.options.pad_cargo = None;
            self.options.ed4_carriers = 0;
            self.options.pad_carriers = 0;
        }
        self.refresh_cargo();
    }

    fn alternative(&self) -> bool {
        self.rows[self.selected].entry.is_some()
            && !self.options.builders
            && self.options.save_journal.is_none()
    }

    fn can_start(&self) -> bool {
        self.preview.is_ok()
            && (self.options.builders || self.rows[self.selected].surface.is_some())
    }

    fn prepare(&self, skirmish: bool) -> Result<crate::Prepared> {
        let mut options = self.launch_options(skirmish);
        if skirmish || !self.can_design() {
            options.factory_design = None;
            options.factory_slots = 0;
        }
        let row = &self.rows[self.selected];
        if skirmish && !self.alternative()
            || !skirmish && !self.can_start()
            || self.preview.is_err()
        {
            return Err("mission unavailable".into());
        }
        if let Some(entry) = &row.entry {
            // Revalidate the victory chain and dispatch the campaign's real
            // selection event on exactly the same path as --select SLOT.
            options.selected = Some(entry.slot);
            options.builders |= skirmish;
        } else if let Map::Browse(dir) = &options.map {
            options.map = Map::Surface(dir.clone(), row.surface.ok_or("missing mission")?);
        }
        crate::prepare(options)
    }

    fn first(&self) -> usize {
        self.selected
            .saturating_sub(ROWS / 2)
            .min(self.rows.len().saturating_sub(ROWS))
    }

    fn offset(&self, delta: isize) -> Action {
        Action::Select(
            (self.selected as isize + delta).rem_euclid(self.rows.len() as isize) as usize,
        )
    }

    fn key(&self, key: KeyCode) -> Option<Action> {
        use KeyCode::*;
        if let Some(panel) = &self.factory {
            return panel.key(key);
        }
        if let Some(panel) = &self.research {
            return panel.key(key);
        }
        if let Some(action) = self.cargo_key(key) {
            return Some(action);
        }
        Some(match key {
            KeyF if self.can_design() => Action::Factory,
            KeyR if self.can_research() => Action::Research,
            Escape => Action::Quit,
            Enter | NumpadEnter if self.can_start() => Action::Launch,
            KeyB if self.alternative() && self.preview.is_ok() => Action::Skirmish,
            ArrowUp => self.offset(-1),
            ArrowDown => self.offset(1),
            _ => {
                let keys = [
                    Digit1, Digit2, Digit3, Digit4, Digit5, Digit6, Digit7, Digit8, Digit9,
                ];
                let index = keys.iter().position(|&k| k == key)?;
                return (index < self.rows.len()).then_some(Action::Select(index));
            }
        })
    }

    fn click(&self, c: &Canvas, [x, y]: [f32; 2]) -> Option<Action> {
        let x = x / c.scale - (c.w - 1200.) / 2.;
        let y = y / c.scale - (c.h - 740.) / 2.;
        let hit = |[u, v, w, h]: [f32; 4]| (u..u + w).contains(&x) && (v..v + h).contains(&y);
        if let Some(panel) = &self.factory {
            return panel.click(hit);
        }
        if let Some(panel) = &self.research {
            return panel.click(hit);
        }
        if let Some(action) = self.cargo_click(hit) {
            return Some(action);
        }
        if self.can_design() && hit(factory::OPEN) {
            return Some(Action::Factory);
        }
        if self.can_research() && hit(research::OPEN) {
            return Some(Action::Research);
        }
        if hit(BUILD) && self.alternative() && self.preview.is_ok() {
            return Some(Action::Skirmish);
        }
        if hit(START) && self.can_start() {
            return Some(Action::Launch);
        }
        (0..ROWS.min(self.rows.len()))
            .find(|&i| hit(row(i)))
            .map(|i| Action::Select(self.first() + i))
    }

    fn campaign_info(&self, c: &mut Canvas, x: f32, y: f32) {
        let Map::Campaign(_, name) = &self.options.map else {
            return;
        };
        if self.rows.len() > 5 {
            return;
        }
        let script: String = name
            .rsplit(['/', '\\'])
            .next()
            .unwrap_or(name)
            .chars()
            .filter(char::is_ascii_graphic)
            .take(28)
            .collect();
        c.rect(x + 40., y + 438., 430., 162., PANEL);
        c.text(x + 60., y + 458., &script, 1.53, CYAN);
        let wins = self.options.history.len();
        let status = match self.home {
            Some(cash) => format!("Wins {wins}   Base credits {cash}"),
            None => format!("Prior victories   {wins}"),
        };
        c.text(x + 60., y + 494., &status, 1.5, PAPER);
        let help = if self.options.builders {
            ["This skirmish uses the map", "with new starting forces."]
        } else if self.rows[self.selected].surface.is_none() {
            ["Mission script unavailable.", "Press B to use its terrain."]
        } else {
            ["Enter starts the mission.", "B uses the terrain only."]
        };
        c.text(x + 60., y + 537., help[0], 1.48, MUTED);
        c.text(x + 60., y + 566., help[1], 1.48, MUTED);
    }

    fn draw(&self, c: &mut Canvas) {
        let x = (c.w - 1200.) / 2.;
        let y = (c.h - 740.) / 2.;
        let demo = matches!(self.options.mode, Mode::Demo);
        c.rect(0., 0., c.w, c.h, INK);
        if let Some(panel) = &self.factory {
            panel.draw(c, x, y);
            return;
        }
        if let Some(panel) = &self.research {
            panel.draw(c, x, y, self.options.save_journal.is_some());
            return;
        }
        if self.can_design() {
            research::button(c, x, y, factory::OPEN, "F  FACTORY");
        }
        if self.can_research() {
            research::open_button(c, x, y);
        }
        c.text(x + 40., y + 38., "MOON2510", 3., CYAN);
        let row_info = &self.rows[self.selected];
        let campaign = row_info.entry.is_some();
        c.text(
            x + 40.,
            y + 86.,
            if campaign {
                "CAMPAIGN MISSIONS"
            } else {
                "STANDALONE MISSIONS"
            },
            1.8,
            PAPER,
        );
        c.text(
            x + 498.,
            y + 45.,
            if demo { "LOCAL DEMO" } else { "LOCAL PLAY" },
            2.,
            GOLD,
        );
        if self.can_design()
            && let Some([hull, gun]) = &self.options.factory_design
        {
            let mut summary = format!("Factory   {hull} + {gun}");
            summary.push_str("   ");
            summary.push_str(self.factory_targets.unwrap_or("Check design"));
            if matches!(
                row_info.surface,
                Some(Surface::Ed7 | Surface::Ed8 | Surface::Ed9 | Surface::Ed10)
            ) {
                summary.push_str("   1 GUN  NO SHIELD");
            }
            research::fitted(c, x + 498., y + 89., &summary, 656., 1.55, CYAN);
        } else {
            c.text(
                x + 498.,
                y + 89.,
                if campaign {
                    "Builder skirmishes unlock no missions."
                } else {
                    "No campaign progress is changed."
                },
                1.65,
                MUTED,
            );
        }
        for (i, choice) in self.rows.iter().enumerate().skip(self.first()).take(ROWS) {
            let [u, v, w, h] = row(i - self.first());
            let selected = i == self.selected;
            let color = if selected && self.preview.is_err() {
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
                y + v + if campaign { 9. } else { 20. },
                &choice.title(),
                1.62,
                if selected { PAPER } else { color },
            );
            if let Some(e) = &choice.entry {
                let kind = if self.options.builders {
                    "SKIRMISH"
                } else if choice.surface.is_none() {
                    "BUILDERS ONLY"
                } else {
                    "SCRIPTED"
                };
                c.text(
                    x + u + 65.,
                    y + v + 33.,
                    &format!("SLOT {}   {kind}", e.slot),
                    1.35,
                    if choice.surface.is_some() {
                        CYAN
                    } else {
                        MUTED
                    },
                );
            }
        }
        self.campaign_info(c, x, y);
        let scripted = row_info.surface.filter(|_| !self.options.builders);
        let info = scripted.map(briefing).unwrap_or(Briefing {
            name: "Builder skirmish",
            goal: [
                "Build a base on this terrain and",
                "defeat the opposing forces.",
            ],
            controls: "P power plant   F factory   B produce",
        });
        c.rect(x + 494., y + 126., 666., 474., PANEL);
        c.rect(x + 514., y + 146., 246., 246., INK);
        let map = &self.preview;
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
        let turns = self
            .options
            .turns
            .unwrap_or_else(|| scripted.map_or(4000, Surface::turns));
        if let Some(stock) = self.stock {
            self.draw_cargo(c, x, y, stock, &dimensions, turns);
        } else {
            c.text(x + 788., y + 165., "BATTLEFIELD", 1.65, CYAN);
            c.text(x + 788., y + 202., &dimensions, 2., PAPER);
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
        }
        c.text(
            x + 520.,
            y + 415.,
            if scripted.is_none() {
                "BUILDER SKIRMISH"
            } else {
                "OBJECTIVE"
            },
            1.6,
            CYAN,
        );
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
            c.text(x + 40., y + 631., "Action unavailable", 1.8, 0xff9281);
            let msg: String = error
                .chars()
                .filter(|ch| ch.is_ascii_graphic() || *ch == ' ')
                .take(if campaign { 33 } else { 58 })
                .collect();
            c.text(x + 40., y + 668., &msg, 1.42, MUTED);
        } else {
            c.text(
                x + 40.,
                y + 630.,
                &format!("Mission {} of {}", self.selected + 1, self.rows.len()),
                1.75,
                PAPER,
            );
            c.text(
                x + 40.,
                y + 668.,
                if campaign {
                    "Click or use arrows   ESC exit"
                } else {
                    "Click, use arrows or press a number     ESC exit"
                },
                1.55,
                MUTED,
            );
        }
        if self.alternative() {
            let [u, v, w, h] = BUILD;
            c.rect(x + u, y + v, w, h, ACTIVE);
            c.text(
                x + u + 16.,
                y + v + 28.,
                "B  Builder skirmish",
                1.61,
                if map.is_ok() { CYAN } else { MUTED },
            );
        }
        let [u, v, w, h] = START;
        c.rect(
            x + u,
            y + v,
            w,
            h,
            if !self.can_start() { ACTIVE } else { GOLD },
        );
        c.text(
            x + u + 26.,
            y + v + 28.,
            if map.is_err() {
                "UNAVAILABLE"
            } else if !self.can_start() {
                "NO SCRIPTED MODE"
            } else if self.options.builders {
                "ENTER  SKIRMISH"
            } else if campaign {
                "ENTER   MISSION"
            } else if demo {
                "ENTER   WATCH DEMO"
            } else {
                "ENTER   START"
            },
            1.68,
            if !self.can_start() { MUTED } else { INK },
        );
    }
}

// Keep one native window and one event loop through the hand-off. The tactical
// renderer needs a fresh texture atlas, so release the menu surface first.
trait Picker {
    type Input: PartialEq;
    const QUIT: Self::Input;
    fn configure(&self, _app: &mut App) {}
    fn press(&mut self, c: &Canvas, cursor: [f32; 2]) -> Option<Self::Input> {
        self.click(c, cursor)
    }
    fn cancel_press(&mut self) {}
    fn hover(&mut self, _c: &Canvas, _cursor: [f32; 2]) {}
    fn scroll(&self, _rows: isize) -> Option<Self::Input> {
        None
    }
    fn clipboard(&self, _key: KeyCode) -> Option<Self::Input> {
        None
    }
    fn typed(&self, _text: &str) -> Option<Self::Input> {
        None
    }
    fn returned(&mut self) {}
    fn reopen_recovery(&mut self, _export: super::rescue::Export) {
        self.returned();
    }
    fn model(&self) -> Option<&Arc<models::Models>> {
        None
    }
    fn draw(&self, c: &mut Canvas);
    fn key(&self, key: KeyCode) -> Option<Self::Input>;
    fn click(&self, c: &Canvas, cursor: [f32; 2]) -> Option<Self::Input>;
    fn apply(&mut self, input: Self::Input) -> Option<crate::Prepared>;
    fn poll(&mut self, _window: &Window, events: &ActiveEventLoop) -> Option<crate::Prepared> {
        events.set_control_flow(ControlFlow::Wait);
        None
    }
    fn failure(&self) -> Option<&str> {
        None
    }
}

impl Picker for Menu {
    type Input = Action;
    const QUIT: Action = Action::Quit;

    fn draw(&self, c: &mut Canvas) {
        self.draw(c);
    }
    fn scroll(&self, rows: isize) -> Option<Action> {
        if self.research.is_some() || self.factory.is_some() {
            return None;
        }
        let last = self.rows.len().checked_sub(1)?;
        Some(Action::Select(
            self.selected.saturating_add_signed(rows).min(last),
        ))
    }
    fn key(&self, key: KeyCode) -> Option<Action> {
        self.key(key)
    }
    fn click(&self, c: &Canvas, cursor: [f32; 2]) -> Option<Action> {
        self.click(c, cursor)
    }

    fn apply(&mut self, action: Action) -> Option<crate::Prepared> {
        match action {
            Action::Factory => self.toggle_factory(),
            Action::Vehicle(index) => {
                if let Some(panel) = &mut self.factory {
                    panel.select(index);
                }
            }
            Action::UseDesign => self.use_design(),
            Action::Research => self.toggle_research(),
            Action::Project(index) => {
                if let Some(panel) = &mut self.research {
                    panel.select(index);
                }
            }
            Action::Order(order) => self.order(order),
            Action::Cargo(amount) => self.set_cargo(amount),
            Action::Carriers(count) => self.set_carriers(count),
            Action::Select(i) => self.select(i),
            Action::Launch | Action::Skirmish => match self.prepare(action == Action::Skirmish) {
                Err(e) => self.error = Some(e.to_string()),
                Ok(ready) => {
                    self.preview = Err(String::new());
                    self.library = None;
                    return Some(ready);
                }
            },
            Action::Quit => {}
        }
        None
    }
}

struct Browser<P> {
    wheel: wheel::Wheel,
    modifier: bool,
    skin: Option<Arc<interface::Interface>>,
    menu: P,
    cursor: [f32; 2],
    cursor_size: Option<PhysicalSize<u32>>,
    view: Option<(Arc<Window>, gpu::Gpu)>,
    app: Option<App>,
    error: Option<Box<dyn std::error::Error>>,
}

impl<P: Picker> Browser<P> {
    fn open(&mut self, events: &ActiveEventLoop) -> Result<()> {
        let window = App::make_window(events)?;
        let gpu = gpu::Gpu::new(window.clone(), None, None)?;
        window.request_redraw();
        self.view = Some((window, gpu));
        Ok(())
    }

    fn launch(&mut self, ready: crate::Prepared) -> Result<()> {
        let (window, gpu) = self.view.take().ok_or("missing lobby window")?;
        drop(gpu);
        let mut app = with_assets(ready);
        self.menu.configure(&mut app);
        app.cursor = self.cursor;
        app.cursor_size = self.cursor_size;
        app.attach(window)?;
        self.app = Some(app);
        Ok(())
    }

    fn return_to_menu(&mut self) -> Result<()> {
        let mut app = self.app.take().ok_or("missing game")?;
        let window = app.window.take().ok_or("missing game window")?;
        self.cursor = app.cursor;
        self.cursor_size = app.cursor_size;
        // Release the finished peer and surface before reopening setup.
        // A reported disconnect has already closed both sockets.
        let exported = app
            .rescue
            .as_mut()
            .and_then(super::rescue::Rescue::take_export);
        app.finish_menu_return()?;
        window.set_title("Moon2510");
        window.set_cursor(winit::window::CursorIcon::Default);
        self.modifier = false;
        if let Some(export) = exported {
            self.menu.reopen_recovery(export);
        } else {
            self.menu.returned();
        }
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
        update_cursor(&event, size, &mut self.cursor, &mut self.cursor_size);
        let canvas = || Canvas::new(size.width, size.height);
        if matches!(
            event,
            WindowEvent::MouseInput { .. }
                | WindowEvent::KeyboardInput { .. }
                | WindowEvent::Focused(false)
                | WindowEvent::CursorLeft { .. }
                | WindowEvent::Resized(_)
                | WindowEvent::ScaleFactorChanged { .. }
        ) {
            self.wheel = Default::default();
        }
        if !matches!(
            event,
            WindowEvent::MouseInput {
                button: MouseButton::Left,
                ..
            } | WindowEvent::CursorMoved { .. }
                | WindowEvent::RedrawRequested
        ) {
            self.menu.cancel_press();
        }
        let action = match event {
            WindowEvent::MouseWheel { delta, phase, .. } if self.cursor_size.is_some() => {
                let Some(rows) = self.wheel.rows(delta, phase, canvas().scale) else {
                    return Ok(());
                };
                self.menu.scroll(rows)
            }
            WindowEvent::CloseRequested => Some(P::QUIT),
            WindowEvent::Resized(size) => {
                gpu.resize(size);
                None
            }
            WindowEvent::RedrawRequested => {
                let mut c = canvas();
                c.menu_cursor = self.cursor_size.map(|_| self.cursor.map(|v| v / c.scale));
                gpu.set_menu_model(self.menu.model())?;
                if let Some(ui) = &self.skin {
                    c.attach_interface(ui);
                }
                self.menu.draw(&mut c);
                return gpu.draw(&c).map(|_| ());
            }
            WindowEvent::CursorMoved { .. } => {
                if self.cursor_size.is_some() {
                    self.menu.hover(&canvas(), self.cursor);
                }
                None
            }
            WindowEvent::ModifiersChanged(m) => {
                self.modifier =
                    m.state().control_key() || cfg!(target_os = "macos") && m.state().super_key();
                return Ok(());
            }
            WindowEvent::Focused(false) => {
                self.modifier = false;
                return Ok(());
            }
            // Frames are skipped while the window is covered, so draw what
            // changed meanwhile, such as another player's arrival.
            WindowEvent::ScaleFactorChanged { .. }
            | WindowEvent::CursorLeft { .. }
            | WindowEvent::Occluded(false) => None,
            WindowEvent::MouseInput {
                button: MouseButton::Left,
                state: ElementState::Pressed,
                ..
            } if self.cursor_size.is_some() => self.menu.press(&canvas(), self.cursor),
            WindowEvent::KeyboardInput {
                event,
                is_synthetic,
                ..
            } => {
                let Some(key) =
                    shortcut_key(event.physical_key, event.state, event.repeat, is_synthetic)
                else {
                    return Ok(());
                };
                if key == KeyCode::F11 {
                    toggle_fullscreen(window);
                    return Ok(());
                }
                if self.modifier && matches!(key, KeyCode::KeyC | KeyCode::KeyV) {
                    self.menu.clipboard(key)
                } else {
                    self.menu
                        .key(key)
                        .or_else(|| self.menu.typed(event.text.as_deref()?))
                }
            }
            _ => return Ok(()),
        };
        window.request_redraw();
        if let Some(action) = action {
            if action == P::QUIT {
                events.exit();
            } else if let Some(ready) = self.menu.apply(action) {
                self.launch(ready)?;
            }
        }
        Ok(())
    }
}

impl<P: Picker> ApplicationHandler for Browser<P> {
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
            if app.dock.leave == interface::Leave::Accepted
                && let Err(error) = self.return_to_menu()
            {
                self.error = Some(error);
                events.exit();
            }
        } else if let Err(e) = self.input(events, event) {
            self.error = Some(e);
            events.exit();
        }
    }

    fn about_to_wait(&mut self, events: &ActiveEventLoop) {
        if let Some(app) = &mut self.app {
            app.about_to_wait(events);
        } else if let Some((window, _)) = &self.view
            && !events.exiting()
            && let Some(ready) = self.menu.poll(window, events)
            && let Err(e) = self.launch(ready)
        {
            self.error = Some(e);
            events.exit();
        }
    }
}

pub(crate) fn browse(options: Options) -> Result<Option<Match>> {
    let skin = if options.setup || matches!(options.mode, Mode::Host(_) | Mode::Join(_)) {
        let path = match &options.map {
            Map::Browse(dir) => Some(dir.as_path()),
            Map::Mission(dir, _) => Some(std::path::Path::new(dir)),
            _ => None,
        };
        let page = if options.setup { 0xa3 } else { 0x85 };
        path.and_then(|dir| Archive::open(dir).ok())
            .and_then(|archive| interface::Interface::page(&archive, page, "EDsolid").ok())
            .map(Arc::new)
    } else {
        None
    };
    if matches!(options.mode, Mode::Host(_) | Mode::Join(_)) {
        return open_picker(waiting::Waiting::new(options), skin);
    }
    if options.setup {
        return open_picker(setup::Setup::new(options)?, skin);
    }
    let (entries, home) = if let Map::Campaign(dir, name) = &options.map {
        match campaigns::resolve(
            dir.clone(),
            name,
            options.selected,
            options.builders,
            &options.history,
        )? {
            Launch::Active(map) => {
                return run(
                    crate::prepare_with_active(options, Some(map))?,
                    ReplayView::default(),
                )
                .map(Some);
            }
            Launch::Offered(entries, home) => (entries, home),
        }
    } else {
        (Vec::new(), None)
    };
    open_picker(Menu::new(options, entries, home)?, None)
}

fn open_picker(
    menu: impl Picker,
    skin: Option<Arc<interface::Interface>>,
) -> Result<Option<Match>> {
    let mut browser = Browser {
        wheel: Default::default(),
        skin,
        menu,
        cursor: NO_CURSOR,
        cursor_size: None,
        modifier: false,
        view: None,
        app: None,
        error: None,
    };
    EventLoop::new()?.run_app(&mut browser)?;
    if let Some(e) = browser.error {
        return Err(e);
    }
    if let Some(message) = browser.menu.failure() {
        return Err(message.to_owned().into());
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
            stock: None,
            factory: None,
            factory_targets: None,
            research: None,
            library: None,
            selected: 0,
            home: None,
            rows: Surface::ALL.into_iter().map(Row::direct).collect(),
            preview: Ok(Land::arena()),
            error: None,
        }
    }

    #[test]
    fn refocusing_setup_with_enter_or_escape_held_does_nothing() -> Result<()> {
        let opts = crate::parse("skirmish".into(), ["--arena"].into_iter().map(String::from))?;
        let menu = setup::Setup::new(opts)?;
        for (code, action) in [
            (KeyCode::Enter, setup::Action::Start),
            (KeyCode::NumpadEnter, setup::Action::Start),
            (KeyCode::Escape, setup::Action::Quit),
        ] {
            let press = |synthetic| {
                shortcut_key(
                    PhysicalKey::Code(code),
                    ElementState::Pressed,
                    false,
                    synthetic,
                )
                .and_then(|key| menu.key(key))
            };
            assert_eq!(press(true), None);
            assert_eq!(press(false), Some(action));
        }
        Ok(())
    }

    #[test]
    fn research_controls_are_local_to_offered_campaign_missions() {
        let mut menu = menu();
        let c = Canvas::new(1200, 740);
        menu.home = Some(100);
        assert_eq!(menu.key(KeyCode::KeyR), None);
        menu.options = campaign("missing", "script");
        assert_eq!(menu.key(KeyCode::KeyR), Some(Action::Research));
        assert_eq!(menu.click(&c, [940., 49.]), Some(Action::Research));
        menu.options.builders = true;
        assert_eq!(menu.key(KeyCode::KeyR), None);
        menu.options.builders = false;
        menu.options.mode = Mode::Host("local".into());
        assert_eq!(menu.key(KeyCode::KeyR), None);
        assert_eq!(menu.click(&c, [940., 49.]), None);
    }

    #[test]
    fn factory_is_specific_to_fresh_local_production_missions() {
        let mut menu = menu();
        menu.options = campaign("missing", "script");
        menu.home = Some(1);
        for (i, row) in menu.rows.iter().enumerate() {
            menu.selected = i;
            let enabled = matches!(
                row.surface,
                Some(
                    Surface::Ed1
                        | Surface::Ed2
                        | Surface::Ed4
                        | Surface::Ed5
                        | Surface::Ed6
                        | Surface::Ed7
                        | Surface::Ed8
                        | Surface::Ed9
                        | Surface::Ed10
                        | Surface::Ucs2
                        | Surface::Ucs3
                        | Surface::Ucs4
                        | Surface::Ucs5
                        | Surface::Ucs6
                        | Surface::Ucs7
                        | Surface::Ucs8
                        | Surface::Ucs9
                        | Surface::Ucs10
                        | Surface::Lc
                        | Surface::Lc2
                        | Surface::Lc7
                        | Surface::Lc8
                        | Surface::Lc9
                        | Surface::Lc10
                )
            );
            assert_eq!(menu.key(KeyCode::KeyF), enabled.then_some(Action::Factory));
        }
        menu.selected = menu
            .rows
            .iter()
            .position(|r| r.surface == Some(Surface::Ucs7))
            .unwrap();
        menu.options.recover = Some("recovery".into());
        assert_eq!(menu.key(KeyCode::KeyF), None);
        menu.options.recover = None;
        menu.options.load = Some("checkpoint".into());
        assert_eq!(menu.key(KeyCode::KeyF), None);
        menu.options.load = None;
        menu.options.builders = true;
        assert_eq!(menu.key(KeyCode::KeyF), None);
        menu.options.builders = false;
        menu.options.mode = Mode::Join("server".into());
        assert_eq!(menu.key(KeyCode::KeyF), None);
    }

    #[test]
    fn deferred_shipments_are_only_for_fresh_buildable_campaign_maps() {
        use Surface::*;
        let mut m = menu();
        m.options = campaign("missing", "script");
        m.home = Some(8300);
        m.stock = Some(cargo::Stock {
            cash: 8300,
            carriers: 0,
        });
        for map in Surface::ALL {
            m.rows[0].surface = Some(map);
            m.set_cargo(5000);
            let opts = m.launch_options(false);
            let offered = matches!(map, Ed2 | Ed5 | Ed6 | Ed8 | Ed9 | Ed10 | Ucs3 | Ucs4 | Ucs6);
            assert_eq!(opts.pad_cargo, offered.then_some(5000), "{map:?}");
            if !offered {
                continue;
            }
            assert_eq!(
                (opts.ucs7_cargo, opts.ed4_cargo, opts.ed4_carriers),
                (None, None, 0)
            );
            assert_eq!(m.launch_options(true).pad_cargo, None);
        }
        m.rows[0].surface = Some(Ed2);
        m.set_cargo(0);
        let mut canvas = Canvas::new(1200, 740);
        m.draw(&mut canvas);
        assert_eq!(m.click(&canvas, [955., 320.]), Some(Action::Cargo(500)));
        assert_eq!(m.key(KeyCode::KeyC), None);
        assert_eq!(m.click(&canvas, [990., 370.]), None);
        m.set_cargo(2000);
        m.stock = Some(cargo::Stock {
            cash: 678,
            carriers: 2,
        });
        assert!(cargo::limit(&mut m.options, Some(Ed2), m.stock));
        assert_eq!(m.options.pad_cargo, Some(678));
        assert_eq!(m.key(KeyCode::Equal), None);
        m.options.recover = Some("resume".into());
        assert_eq!(m.launch_options(false).pad_cargo, None);
        m.options.recover = None;
        m.options.load = Some("save".into());
        assert_eq!(m.launch_options(false).pad_cargo, None);
        m.options.load = None;
        m.options.map = Map::Browse("maps".into());
        assert_eq!(m.launch_options(false).pad_cargo, None);
        m.refresh_cargo();
        assert_eq!(m.options.pad_cargo, None);
    }

    #[test]
    fn carrier_choices_follow_home_inventory_even_with_zero_cash() {
        use Surface::*;
        let mut m = menu();
        m.options = campaign("missing", "script");
        m.home = Some(0);
        let mut canvas = Canvas::new(1200, 740);
        for map in Surface::ALL {
            let enabled = matches!(map, Ed2 | Ed4 | Ed5 | Ed6 | Ed8 | Ed9 | Ed10);
            m.rows[0].surface = Some(map);
            m.stock = Some(cargo::Stock {
                cash: 0,
                carriers: 1,
            });
            m.options.ed4_carriers = 0;
            m.options.pad_carriers = 0;
            assert_eq!(
                m.key(KeyCode::KeyC),
                enabled.then_some(Action::Carriers(1)),
                "{map:?}"
            );
            if !enabled {
                continue;
            }
            m.draw(&mut canvas);
            assert_eq!(m.click(&canvas, [1045., 370.]), Some(Action::Carriers(1)));
            assert_eq!(m.click(&canvas, [1100., 370.]), None);
            m.set_carriers(2);
            assert_eq!(m.key(KeyCode::KeyC), Some(Action::Carriers(1)));
            m.set_carriers(1);
            assert_eq!(m.key(KeyCode::KeyC), Some(Action::Carriers(0)));
            let manifest = |m: &Menu, skirmish| {
                let o = m.launch_options(skirmish);
                assert_eq!((o.pad_cargo, o.ed4_cargo), (None, None));
                (o.ed4_carriers, o.pad_carriers)
            };
            assert_eq!(
                manifest(&m, false),
                if map == Ed4 { (1, 0) } else { (0, 1) }
            );
            assert_eq!(manifest(&m, true), (0, 0));
            m.stock = Some(cargo::Stock {
                cash: 0,
                carriers: 0,
            });
            assert_eq!(manifest(&m, false), (0, 0));
            assert_eq!(m.key(KeyCode::KeyC), None);
            assert_eq!(m.click(&canvas, [1045., 370.]), None);
        }
    }

    #[test]
    fn ucs7_ships_only_cash_within_the_launch_balance() {
        let mut menu = menu();
        menu.options = campaign("missing", "script");
        menu.home = Some(9500);
        menu.rows = vec![Row::direct(Surface::Ucs7)];
        menu.stock = Some(cargo::Stock {
            cash: 6400,
            carriers: 2,
        });
        let mut c = Canvas::new(1200, 740);
        menu.draw(&mut c);
        assert_eq!(menu.key(KeyCode::KeyC), None);
        assert_eq!(menu.click(&c, [990., 370.]), None);
        assert_eq!(menu.click(&c, [955., 320.]), Some(Action::Cargo(500)));
        assert_eq!(menu.key(KeyCode::End), Some(Action::Cargo(5000)));
        menu.set_cargo(5000);
        assert_eq!(menu.key(KeyCode::Minus), Some(Action::Cargo(4500)));
        menu.options.ed4_cargo = Some(250);
        menu.options.ed4_carriers = 1;
        menu.stock = Some(cargo::Stock {
            cash: 1642,
            carriers: 2,
        });
        assert!(cargo::limit(
            &mut menu.options,
            menu.rows[0].surface,
            menu.stock
        ));
        let options = menu.launch_options(false);
        assert_eq!(options.ucs7_cargo, Some(1642));
        assert_eq!((options.ed4_cargo, options.ed4_carriers), (None, 0));
        assert_eq!(menu.launch_options(true).ucs7_cargo, None);
        menu.options.recover = Some("resume".into());
        assert_eq!(menu.launch_options(false).ucs7_cargo, None);
        menu.options.recover = None;
        menu.rows[0].surface = Some(Surface::Ed4);
        menu.refresh_cargo();
        assert_eq!(menu.options.ucs7_cargo, None);
    }

    #[test]
    fn cargo_uses_launch_funds_and_stays_with_fresh_ed4() {
        let mut menu = menu();
        menu.options = campaign("missing", "script");
        menu.home = Some(9000);
        menu.rows = vec![Row {
            entry: Some(Entry {
                slot: 4,
                mission_name: "Map".into(),
                script_name: "script".into(),
            }),
            surface: Some(Surface::Ed4),
        }];
        let cargo = |menu: &Menu, skirmish| {
            let options = menu.launch_options(skirmish);
            assert_eq!(options.ucs7_cargo, None);
            (options.ed4_cargo, options.ed4_carriers)
        };
        menu.stock = Some(cargo::Stock {
            cash: 1249,
            carriers: 2,
        });
        assert_eq!(cargo(&menu, false), (None, 0));
        let mut c = Canvas::new(800, 500);
        menu.draw(&mut c);
        let at = |x: f32, y: f32| {
            [
                (x + (c.w - 1200.) / 2.) * c.scale,
                (y + (c.h - 740.) / 2.) * c.scale,
            ]
        };
        assert_eq!(menu.click(&c, at(956., 320.)), Some(Action::Cargo(500)));
        assert_eq!(menu.key(KeyCode::End), Some(Action::Cargo(1249)));
        for count in 0..=2 {
            assert_eq!(
                menu.click(&c, at(990. + 57. * f32::from(count), 370.)),
                Some(Action::Carriers(count))
            );
            menu.options.ed4_carriers = count;
            assert_eq!(
                menu.key(KeyCode::KeyC),
                Some(Action::Carriers((count + 1) % 3))
            );
        }
        menu.set_cargo(1000);
        assert_eq!(menu.click(&c, at(845., 320.)), Some(Action::Cargo(500)));
        assert_eq!(menu.key(KeyCode::Equal), Some(Action::Cargo(1249)));
        assert_eq!(menu.key(KeyCode::Home), Some(Action::Cargo(0)));
        menu.set_cargo(1249);
        assert_eq!(menu.key(KeyCode::Equal), None);
        assert_eq!(cargo(&menu, true), (None, 0));
        assert_eq!(cargo(&menu, false), (Some(1249), 2));
        menu.stock = Some(cargo::Stock {
            cash: 180,
            carriers: 2,
        });
        assert_eq!(cargo(&menu, false), (Some(180), 2));
        menu.stock = Some(cargo::Stock {
            cash: 0,
            carriers: 2,
        });
        assert_eq!(cargo(&menu, false), (None, 2));
        menu.stock = Some(cargo::Stock {
            cash: 9000,
            carriers: 2,
        });
        assert_eq!(menu.click(&c, at(1070., 320.)), Some(Action::Cargo(5000)));
        menu.options.recover = Some("resume".into());
        assert_eq!(cargo(&menu, false), (None, 0));
        menu.options.recover = None;
        menu.rows[0].surface = Some(Surface::Ed3);
        menu.refresh_cargo();
        assert_eq!(menu.options.ed4_cargo, None);
        assert_eq!(menu.options.ed4_carriers, 0);
        assert_eq!(menu.key(KeyCode::KeyC), None);
        assert_eq!(menu.key(KeyCode::Equal), None);
    }

    #[test]
    fn navigation_needs_explicit_confirmation() {
        let mut menu = menu();
        assert_eq!(menu.key(KeyCode::Escape), Some(Action::Quit));
        assert_eq!(
            menu.key(KeyCode::ArrowUp),
            Some(Action::Select(menu.rows.len() - 1))
        );
        assert_eq!(menu.key(KeyCode::Digit3), Some(Action::Select(2)));
        menu.selected = menu.rows.len() - 1;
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
        menu.preview = Err("unavailable".repeat(100));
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
        let old = menu.preview.as_ref().unwrap();
        menu.preview = Ok(Land::flat(old.width(), old.height()).unwrap());
        assert_eq!(masked, draw(&menu));
        menu.options.fog = false;
        assert_ne!(masked, draw(&menu));
    }

    #[test]
    #[ignore = "requires MOON_WD"]
    fn direct_missions_share_the_window_launch_path() -> Result<()> {
        let mut menu = Menu::new(options(&std::env::var("MOON_WD")?), Vec::new(), None)?;
        for (index, surface) in Surface::ALL.iter().enumerate() {
            menu.select(index);
            let mut canvas = Canvas::new(800, 500);
            menu.draw(&mut canvas);
            let preview = menu.preview.as_ref().unwrap();
            let prepared = menu.prepare(false)?;
            let state = prepared.state;
            assert_eq!(
                crate::terrain_id(preview),
                crate::terrain_id(state.game.world().land())
            );
            assert!(surface.accepts(&state.game));
            assert_eq!(state.remaining, crate::options::NO_LIMIT);
            assert_eq!(state.player, crate::Player(1));
            assert!(!state.auto && state.peer.is_none() && prepared.mission.is_some());
        }
        menu.options.mode = Mode::Demo;
        menu.options.turns = Some(7);
        menu.options.fog = true;
        let state = menu.prepare(false)?.state;
        assert!(state.auto && state.game.world().fog_enabled());
        assert_eq!(state.remaining, 7);
        Ok(())
    }

    pub(super) fn campaign(dir: &str, script: &str) -> Options {
        crate::parse(
            "play".into(),
            ["--campaign", dir, script, "--window", "--fog"]
                .into_iter()
                .map(String::from),
        )
        .unwrap()
    }

    #[test]
    fn campaign_actions_are_distinct_from_row_numbers() {
        let mut menu = menu();
        menu.options = campaign("missing", "script");
        menu.rows = vec![Row {
            entry: Some(Entry {
                slot: 31,
                mission_name: "Map".into(),
                script_name: "script".into(),
            }),
            surface: None,
        }];
        let c = Canvas::new(1200, 740);
        assert_eq!(menu.key(KeyCode::Digit1), Some(Action::Select(0)));
        assert_eq!(menu.key(KeyCode::Digit2), None);
        assert_eq!(menu.key(KeyCode::Enter), None);
        assert_eq!(menu.click(&c, [1000., 666.]), None);
        assert_eq!(menu.key(KeyCode::KeyB), Some(Action::Skirmish));
        assert_eq!(menu.click(&c, [640., 666.]), Some(Action::Skirmish));
        assert!(menu.prepare(false).is_err());
        assert!(!menu.options.builders && menu.options.selected.is_none());
        menu.options.builders = true;
        assert_eq!(menu.key(KeyCode::Enter), Some(Action::Launch));
        assert_eq!(menu.key(KeyCode::KeyB), None);
        menu.preview = Err("missing map".into());
        assert_eq!(menu.key(KeyCode::Enter), None);
        assert!(menu.prepare(true).is_err());
    }

    #[test]
    #[ignore = "requires MOON_WD"]
    fn installed_campaign_offer_matches_explicit_selection_and_preserves_fog() -> Result<()> {
        let dir = std::env::var("MOON_WD")?;
        for (name, slot, kind) in [
            ("campaignED_LS", 1, Surface::Ed1),
            ("campaignlc_ds", 0, Surface::Lc),
        ] {
            let options = campaign(&dir, name);
            let Launch::Offered(entries, home) =
                campaigns::resolve(dir.clone(), name, None, false, &Default::default())?
            else {
                panic!()
            };
            assert_eq!(entries.len(), 1);
            assert_eq!(entries[0].slot, slot);
            let mut menu = Menu::new(options.clone(), entries, home)?;
            assert_eq!(
                menu.home,
                Some(if kind == Surface::Lc { 5000 } else { 30000 })
            );
            assert_eq!(menu.rows[0].surface, Some(kind));
            let mut explicit = options;
            explicit.selected = Some(slot);
            let ready = menu.prepare(false)?;
            assert!(ready.state.game.world().fog_enabled());
            assert_eq!(
                ready.state.game.save(),
                crate::prepare(explicit)?.state.game.save()
            );
            let free = menu.prepare(true)?;
            assert!(
                free.state.game.world().builder_skirmish() && free.state.game.world().fog_enabled()
            );
            assert_eq!(
                crate::terrain_id(free.state.game.world().land()),
                crate::terrain_id(ready.state.game.world().land())
            );
            assert!(!menu.options.builders && menu.options.selected.is_none());
            menu.options.save_journal = Some("next.journal".into());
            assert!(!menu.alternative() && menu.prepare(true).is_err());
            assert_eq!(
                menu.prepare(false)?.state.game.save(),
                ready.state.game.save()
            );
        }
        assert!(matches!(
            campaigns::resolve(dir, "campaignUCS_LS", None, false, &Default::default())?,
            Launch::Active(Map::Surface(_, Surface::Ucs1))
        ));
        Ok(())
    }
}
