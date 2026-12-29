//! A local launch choice. Resolve only the products available at the
//! selected mission boundary. The launch path checks the names again.
use super::{
    ACTIVE, Action, CYAN, Canvas, GOLD, KeyCode, MUTED, Map, Menu, PANEL, PAPER, ROWS, Result,
    START, Surface,
    research::{self, NEXT, PREV, button, fitted, label},
    row,
};
use moon2510::{archive::Labels, parameters::GroundDesign};

pub(super) const OPEN: [f32; 4] = [698., 26., 198., 54.];

fn warning(surface: Surface, dual: bool) -> Option<&'static str> {
    match surface {
        Surface::Lc if !dual => Some("Replacing the default gun removes anti-air fire."),
        Surface::Ed7 | Surface::Ed8 | Surface::Ed10 => {
            Some("No shield or secondary anti-air rockets.")
        }
        Surface::Ed9 => Some("No shield or secondary rocket mount."),
        _ => None,
    }
}

impl Menu {
    pub(super) fn can_design(&self) -> bool {
        self.can_research() && self.options.recover.is_none() && self.factory_race().is_some()
    }

    fn factory_race(&self) -> Option<u8> {
        self.rows[self.selected].surface?.factory_race()
    }

    // A command-line pair can preselect the first offered mission.
    // Resolve its targeting once, without reading the archive each frame.
    pub(super) fn initial_targets(&self) -> Option<&'static str> {
        self.options.factory_design.as_ref()?;
        Panel::open(self).ok()?.targets()
    }

    pub(super) fn toggle_factory(&mut self) {
        if self.factory.take().is_some() || !self.can_design() {
            return;
        }
        self.error = None;
        match Panel::open(self) {
            Ok(panel) => self.factory = Some(panel),
            Err(error) => self.error = Some(format!("Factory: {error}")),
        }
    }

    pub(super) fn use_design(&mut self) {
        if let Some(panel) = self.factory.take() {
            self.factory_targets = panel.targets();
            self.options.factory_design = panel.choices[panel.selected]
                .as_ref()
                .map(|d| d.keys.clone());
        }
    }
}

struct Design {
    dual: bool,
    keys: [String; 2],
    names: [String; 2],
    cost: String,
    armor: String,
    volley: String,
    ammo: String,
}
impl Design {
    fn new(design: GroundDesign<'_>, labels: &Labels) -> Self {
        let keys = [design.hull, design.weapon];
        Self {
            dual: design.can_attack_air(),
            names: keys.map(|key| label(labels, key).to_owned()),
            keys: keys.map(str::to_owned),
            cost: format!("{} credits    {} ticks", design.price(), design.ticks()),
            armor: format!(
                "{} HP    {} armor    Range {}",
                design.max_hp(),
                design.armor(),
                design.range()
            ),
            volley: format!(
                "{} damage    {} rounds    {} tick delay",
                design.damage(),
                design.rounds(),
                design.delay()
            ),
            ammo: format!("Ammo    {}", design.ammo),
        }
    }
}

pub(super) struct Panel {
    title: &'static str,
    surface: Surface,
    // A mission default remains distinct from an equivalent custom pair.
    choices: Vec<Option<Design>>,
    selected: usize,
    current: usize,
}

impl Panel {
    fn open(menu: &Menu) -> Result<Self> {
        let (Some(data), Map::Campaign(_, name), Some(entry)) = (
            &menu.library,
            &menu.options.map,
            &menu.rows[menu.selected].entry,
        ) else {
            return Err("campaign selection required".into());
        };
        let funding = menu
            .options
            .history
            .factory_research(data, name, Some(entry.slot))?;
        let race = funding.queue.race();
        if menu.factory_race() != Some(race) {
            return Err("campaign research does not match the selected factory".into());
        }
        let params = data.parameters()?;
        let labels = data.labels().unwrap_or_default();
        let mut choices = vec![None];
        for design in params.ground_designs(&funding.queue)? {
            if choices.len() > 4096 {
                return Err("too many vehicle designs".into());
            }
            choices.push(Some(Design::new(design, &labels)));
        }
        let current = menu
            .options
            .factory_design
            .as_ref()
            .and_then(|keys| {
                choices.iter().position(|d| {
                    d.as_ref().is_some_and(|d| {
                        d.keys[0].eq_ignore_ascii_case(&keys[0])
                            && d.keys[1].eq_ignore_ascii_case(&keys[1])
                    })
                })
            })
            .unwrap_or(0);
        Ok(Self {
            surface: menu.rows[menu.selected].surface.ok_or("missing mission")?,
            title: match race {
                1 => "UCS FACTORY",
                2 => "ED FACTORY",
                3 => "LC FACTORY",
                _ => return Err("unknown factory".into()),
            },
            choices,
            selected: current,
            current,
        })
    }

    fn targets(&self) -> Option<&'static str> {
        Some(
            self.surface
                .factory_targets(self.choices[self.selected].as_ref()?.dual),
        )
    }

    pub(super) fn select(&mut self, index: usize) {
        if index < self.choices.len() {
            self.selected = index;
        }
    }

    fn first(&self) -> usize {
        self.selected / ROWS * ROWS
    }

    pub(super) fn key(&self, key: KeyCode) -> Option<Action> {
        use KeyCode::*;
        let first = self.first();
        Some(match key {
            Escape | KeyF => Action::Factory,
            Enter | NumpadEnter => Action::UseDesign,
            ArrowUp if self.selected > 0 => Action::Vehicle(self.selected - 1),
            ArrowDown if self.selected + 1 < self.choices.len() => {
                Action::Vehicle(self.selected + 1)
            }
            PageUp if first > 0 => Action::Vehicle(first - ROWS),
            PageDown if first + ROWS < self.choices.len() => Action::Vehicle(first + ROWS),
            Home => Action::Vehicle(0),
            _ => return None,
        })
    }

    pub(super) fn click(&self, hit: impl Fn([f32; 4]) -> bool) -> Option<Action> {
        for (bounds, key) in [
            (research::OPEN, KeyCode::Escape),
            (START, KeyCode::Enter),
            (PREV, KeyCode::PageUp),
            (NEXT, KeyCode::PageDown),
        ] {
            if hit(bounds) {
                return self.key(key);
            }
        }
        (0..ROWS.min(self.choices.len() - self.first()))
            .find(|&i| hit(row(i)))
            .map(|i| Action::Vehicle(self.first() + i))
    }

    pub(super) fn draw(&self, c: &mut Canvas, x: f32, y: f32) {
        c.text(x + 40., y + 38., self.title, 3., CYAN);
        c.text(
            x + 40.,
            y + 87.,
            "Select a vehicle for this mission",
            1.7,
            PAPER,
        );
        button(c, x, y, research::OPEN, "ESC  BACK");
        for (index, choice) in self
            .choices
            .iter()
            .enumerate()
            .skip(self.first())
            .take(ROWS)
        {
            let [u, v, w, h] = row(index - self.first());
            let active = index == self.selected;
            c.rect(x + u, y + v, w, h, if active { ACTIVE } else { PANEL });
            if active {
                c.rect(x + u, y + v, 5., h, GOLD);
            }
            if index == self.current {
                c.rect(x + u + w - 5., y + v, 5., h, CYAN);
            }
            let color = if active { PAPER } else { MUTED };
            if let Some(d) = choice {
                fitted(
                    c,
                    x + u + 15.,
                    y + v + 9.,
                    &d.names[0],
                    w - 30.,
                    1.55,
                    color,
                );
                fitted(
                    c,
                    x + u + 15.,
                    y + v + 33.,
                    &d.names[1],
                    w - 177.,
                    1.35,
                    MUTED,
                );
                let air = d.dual && self.surface.supports_factory_aa();
                c.text(
                    x + u + w - 149.,
                    y + v + 33.,
                    if air { "GROUND + AIR" } else { "GROUND" },
                    1.22,
                    if air { CYAN } else { MUTED },
                );
            } else {
                c.text(x + u + 15., y + v + 20., "Mission default", 1.6, color);
            }
        }
        c.rect(x + 494., y + 126., 666., 474., PANEL);
        c.text(
            x + 516.,
            y + 155.,
            if self.current == self.selected {
                "CURRENT DESIGN"
            } else {
                "PREVIEW"
            },
            1.56,
            CYAN,
        );
        if let Some(d) = &self.choices[self.selected] {
            fitted(
                c,
                x + 753.,
                y + 155.,
                self.surface.factory_targets(d.dual),
                379.,
                1.38,
                PAPER,
            );
            for i in 0..2 {
                let top = y + 199. + i as f32 * 81.;
                fitted(c, x + 516., top, &d.names[i], 616., 1.8, PAPER);
                fitted(c, x + 516., top + 31., &d.keys[i], 616., 1.36, MUTED);
            }
            c.rect(x + 516., y + 355., 616., 1., ACTIVE);
            fitted(c, x + 516., y + 388., &d.cost, 616., 1.8, GOLD);
            fitted(c, x + 516., y + 436., &d.armor, 616., 1.58, PAPER);
            fitted(c, x + 516., y + 482., &d.volley, 616., 1.5, PAPER);
            fitted(c, x + 516., y + 528., &d.ammo, 616., 1.4, MUTED);
            if let Some(warning) = warning(self.surface, d.dual) {
                fitted(c, x + 516., y + 565., warning, 616., 1.55, 0xff9281);
            }
        } else {
            c.text(x + 516., y + 199., "Mission default", 1.9, PAPER);
            c.text(
                x + 516.,
                y + 259.,
                "Use the original factory settings",
                1.65,
                MUTED,
            );
            c.text(x + 516., y + 291., "for this mission.", 1.65, MUTED);
        }
        if self.first() > 0 {
            button(c, x, y, PREV, "PGUP  PREV");
        }
        if self.first() + ROWS < self.choices.len() {
            button(c, x, y, NEXT, "PGDN  NEXT");
        }
        c.text(
            x + 516.,
            y + 630.,
            &format!("Design {} of {}", self.selected + 1, self.choices.len()),
            1.5,
            PAPER,
        );
        c.text(x + 516., y + 667., "Click or use arrows", 1.5, MUTED);
        button(c, x, y, START, "ENTER  USE DESIGN");
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::{
        campaigns::{self, Launch},
        journal::Action as Order,
    };

    #[test]
    fn default_rockets_are_separate_from_primary_targeting() {
        use Surface::*;
        for map in Surface::ALL {
            let dual = matches!(
                map,
                Ed2 | Ed4
                    | Ed5
                    | Ed6
                    | Ed7
                    | Ed8
                    | Ed10
                    | Ucs2
                    | Ucs3
                    | Ucs4
                    | Ucs7
                    | Ucs8
                    | Ucs9
                    | Ucs10
                    | Lc
                    | Lc2
                    | Lc7
                    | Lc8
                    | Lc9
                    | Lc10
            );
            assert_eq!(map.supports_factory_aa(), dual);
            assert_eq!(map.factory_targets(false), "Ground only");
            assert_eq!(map.factory_targets(true).contains("ground + air"), dual);
            assert!(!dual || map.factory_race().is_some());
        }
        for map in [Ed7, Ed8, Ed10] {
            for dual in [false, true] {
                let text = warning(map, dual).unwrap();
                assert!(text.contains("shield") && text.contains("secondary anti-air"));
            }
        }
        assert!(warning(Ed9, true).unwrap().contains("secondary rocket"));
        assert!(warning(Lc, false).unwrap().contains("default gun"));
        assert!(warning(Lc, true).is_none());
    }

    #[test]
    fn paging_preserves_explicit_confirmation() {
        let mut panel = Panel {
            title: "UCS FACTORY",
            surface: Surface::Ucs2,
            choices: (0..11).map(|_| None).collect(),
            selected: 0,
            current: 0,
        };
        assert_eq!(panel.key(KeyCode::PageDown), Some(Action::Vehicle(ROWS)));
        assert_eq!(panel.click(|b| b == NEXT), Some(Action::Vehicle(ROWS)));
        panel.select(ROWS);
        assert_eq!(panel.click(|b| b == row(2)), Some(Action::Vehicle(10)));
        assert_eq!(panel.click(|b| b == row(3)), None);
        assert_eq!(panel.click(|b| b == NEXT), None);
        assert_eq!(panel.key(KeyCode::PageUp), Some(Action::Vehicle(0)));
        assert_eq!(panel.key(KeyCode::Escape), Some(Action::Factory));
        assert_eq!(panel.key(KeyCode::Enter), Some(Action::UseDesign));
    }

    #[test]
    #[ignore = "requires MOON_WD"]
    fn installed_product_follows_selected_slot_and_research() -> Result<()> {
        check_product("campaignED_LS", 1, "ED FACTORY")?;
        check_product("campaignlc_ds", 0, "LC FACTORY")
    }

    fn check_product(name: &str, slot: u32, title: &str) -> Result<()> {
        let dir = std::env::var("MOON_WD")?;
        let options = super::super::tests::campaign(&dir, name);
        let Launch::Offered(entries, home) =
            campaigns::resolve(dir.clone(), name, None, false, &options.history)?
        else {
            panic!()
        };
        let mut menu = Menu::new(options, entries, home)?;
        assert_eq!(menu.key(KeyCode::KeyF), Some(Action::Factory));
        let initial = menu.prepare(false)?.state.game.save();
        menu.toggle_factory();
        let panel = menu.factory.as_mut().expect("factory");
        assert_eq!(panel.title, title);
        let dual = panel
            .choices
            .iter()
            .position(|d| d.as_ref().is_some_and(|d| d.dual))
            .expect("dual-purpose option");
        panel.select(dual);
        let expected = if title == "ED FACTORY" {
            "Dual-purpose (ground only here)"
        } else {
            "Dual-purpose (ground + air)"
        };
        assert_eq!(panel.targets(), Some(expected));
        let design = panel.choices[1].as_ref().expect("researched design");
        let keys = design.keys.clone();
        let targets = panel.surface.factory_targets(design.dual);
        assert_ne!(keys, design.names);
        panel.select(1);
        for (w, h) in [(800, 500), (2560, 1080), (1024, 1344)] {
            let mut c = Canvas::new(w, h);
            menu.draw(&mut c);
            let click = |x: f32, y: f32| {
                menu.click(
                    &c,
                    [
                        (x + (c.w - 1200.) / 2.) * c.scale,
                        (y + (c.h - 740.) / 2.) * c.scale,
                    ],
                )
            };
            assert_eq!(click(1000., 655.), Some(Action::UseDesign));
            assert_eq!(click(940., 46.), Some(Action::Factory));
            assert_eq!(click(219., 150.), Some(Action::Vehicle(0)));
        }
        menu.toggle_factory();
        assert!(menu.options.factory_design.is_none());
        menu.toggle_factory();
        menu.factory.as_mut().expect("factory").select(1);
        menu.use_design();
        assert_eq!(menu.factory_targets, Some(targets));
        assert_eq!(menu.initial_targets(), Some(targets));
        assert_eq!(menu.options.factory_design.as_ref(), Some(&keys));
        menu.toggle_research();
        menu.order(Order::Pause(true));
        menu.toggle_research();
        assert_eq!(menu.options.factory_design.as_ref(), Some(&keys));
        let ready = menu.prepare(false)?.state;
        // Compare the picker path for a surface the campaign has already
        // opened with the normal path that selects the same slot at launch.
        let mut active = menu.options.clone();
        active.selected = Some(slot);
        let map = campaigns::choose(dir, name, active.selected, false, &active.history)?;
        let resumed = crate::prepare_with_active(active, Some(map))?.state;
        assert_eq!(ready.game.save(), resumed.game.save());
        let data = menu.library.as_ref().expect("campaign archive");
        let params = data.parameters()?;
        let funding = menu
            .options
            .history
            .factory_research(data, name, Some(slot))?;
        let resolved = params.ground_design(&funding.queue, &keys[0], &keys[1])?;
        assert_eq!(
            targets,
            menu.rows[0]
                .surface
                .unwrap()
                .factory_targets(resolved.can_attack_air())
        );
        assert!(ready.game.world().matches_factory_design(&resolved));
        assert_eq!(
            crate::display::scene::factory_key(data, &ready),
            Some(format!("{} + {}", keys[0], keys[1]))
        );
        let skirmish = menu.prepare(true)?.state;
        assert!(
            skirmish.game.world().builder_skirmish()
                && skirmish.game.world().factory_design().is_none()
        );
        menu.toggle_factory();
        let panel = menu.factory.as_mut().expect("factory");
        assert_eq!(panel.selected, 1);
        panel.select(0);
        menu.use_design();
        assert!(menu.options.factory_design.is_none());
        assert!(menu.factory_targets.is_none());
        assert_eq!(menu.prepare(false)?.state.game.save(), initial);
        menu.options.factory_design = Some(["absent".into(), "absent".into()]);
        menu.toggle_research();
        menu.order(Order::Pause(false));
        menu.toggle_research();
        assert!(menu.options.factory_design.is_none());
        menu.options.factory_design = Some(keys);
        menu.rows.push(super::super::Row::direct(Surface::Ed3));
        menu.select(1);
        assert_eq!(menu.key(KeyCode::KeyF), None);
        assert!(menu.options.factory_design.is_none());
        Ok(())
    }
}
