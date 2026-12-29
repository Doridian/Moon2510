//! Local campaign orders. Only a victorious mission can write the new
//! history, using the same create-new path as a non-interactive launch.
use super::{
    ACTIVE, Action, Archive, CYAN, Canvas, GOLD, KeyCode, MUTED, Map, Menu, PANEL, PAPER, ROWS,
    Result, row,
};
use crate::journal::{Action as Order, Funding, Journal};
use moon2510::{archive::Labels, eco::Script, parameters::Parameters};

// The current bitmap font only covers printable ASCII. Keep the complete
// PAR identifier when the installed label cannot be rendered faithfully.
fn printable<'a>(text: Option<&'a str>, key: &'a str) -> &'a str {
    text.filter(|v| !v.trim().is_empty() && v.bytes().all(|b| b.is_ascii_graphic() || b == b' '))
        .unwrap_or(key)
}

pub(super) fn label<'a>(labels: &'a Labels, key: &'a str) -> &'a str {
    printable(labels.get(key), key)
}

// Canvas::text advances by exactly nine scaled pixels per character.
pub(super) fn fitted(
    c: &mut Canvas,
    x: f32,
    y: f32,
    text: &str,
    width: f32,
    size: f32,
    color: u32,
) {
    let scale = size.min(width / (text.chars().count().max(1) as f32 * 9.));
    c.text(x, y, text, scale, color);
}

pub(super) const OPEN: [f32; 4] = [912., 26., 248., 54.];
const PRIMARY: [f32; 4] = [516., 398., 296., 62.];
const CANCEL: [f32; 4] = [838., 398., 296., 62.];
const PAUSE: [f32; 4] = [838., 621., 322., 70.];
pub(super) const PREV: [f32; 4] = [40., 621., 208., 70.];
pub(super) const NEXT: [f32; 4] = [262., 621., 208., 70.];

pub(super) fn button(c: &mut Canvas, x: f32, y: f32, [u, v, w, h]: [f32; 4], label: &str) {
    c.rect(x + u, y + v, w, h, ACTIVE);
    c.text(x + u + 16., y + v + h / 2. - 6., label, 1.6, CYAN);
}

pub(super) fn open_button(c: &mut Canvas, x: f32, y: f32) {
    button(c, x, y, OPEN, "R  RESEARCH");
}

impl Menu {
    pub(super) fn can_research(&self) -> bool {
        self.home.is_some() && !self.options.builders && self.options.campaign_picker()
    }

    pub(super) fn toggle_research(&mut self) {
        if self.research.take().is_some() || !self.can_research() {
            return;
        }
        let (Some(data), Map::Campaign(_, name)) = (&self.library, &self.options.map) else {
            return;
        };
        self.error = None;
        match Panel::open(data, name, &self.options.history) {
            Ok(panel) => self.research = Some(panel),
            Err(error) => self.error = Some(format!("Research: {error}")),
        }
    }

    pub(super) fn order(&mut self, order: Order) {
        let (Some(panel), Some(data)) = (&mut self.research, &self.library) else {
            return;
        };
        match self.options.history.with_order(data, &panel.script, order) {
            Ok((history, funding)) => {
                let selected = panel.selected_id();
                self.options.history = history;
                self.home = Some(funding.cash());
                panel.funding = funding;
                panel.refresh(selected);
                // Selection advances the campaign clock. Check the launch
                // queue after an order, including any upgrades it changes.
                if (self.options.factory_design.is_some() || self.stock.is_some())
                    && let Map::Campaign(_, name) = &self.options.map
                    && let Some(entry) = &self.rows[self.selected].entry
                {
                    let launch =
                        self.options
                            .history
                            .factory_research(data, name, Some(entry.slot));
                    let mut cargo_changed = false;
                    if self.stock.is_some() {
                        self.stock = launch.as_ref().ok().map(super::cargo::Stock::from);
                        cargo_changed = super::cargo::limit(
                            &mut self.options,
                            self.rows[self.selected].surface,
                            self.stock,
                        );
                    }
                    let reset = self
                        .options
                        .factory_design
                        .as_ref()
                        .is_some_and(|[hull, gun]| {
                            !launch.is_ok_and(|f| {
                                panel.params.ground_design(&f.queue, hull, gun).is_ok()
                            })
                        });
                    if reset {
                        self.options.factory_design = None;
                        self.factory_targets = None;
                    }
                    let msg = match (reset, cargo_changed) {
                        (true, true) => Some("Order applied. Cargo cut and factory reset."),
                        (true, false) => Some("Order applied. Factory reset to default."),
                        (false, true) => Some("Order applied. Shipment reduced to fit funds."),
                        (false, false) => None,
                    };
                    if let Some(msg) = msg {
                        panel.feedback = Some((msg.into(), GOLD));
                        return;
                    }
                }
                panel.feedback = Some((
                    match order {
                        Order::Queue(_) => "Project queued",
                        Order::Cancel(_) => "Project cancelled",
                        Order::Hold(_) => "Project held",
                        Order::Release(_) => "Hold released",
                        Order::Pause(true) => "Research paused",
                        Order::Pause(false) => "Research resumed",
                    }
                    .to_owned(),
                    GOLD,
                ));
            }
            Err(e) => panel.feedback = Some((e.to_string(), 0xff9281)),
        }
    }
}

pub(super) struct Panel {
    script: Script,
    params: Parameters,
    labels: Labels,
    funding: Funding,
    ids: Vec<u32>,
    selected: usize,
    feedback: Option<(String, u32)>,
}

impl Panel {
    fn open(data: &Archive, name: &str, history: &Journal) -> Result<Self> {
        let script = data.script(name)?;
        let funding = history.research(data, &script)?;
        let mut panel = Self {
            script,
            params: data.parameters()?,
            labels: data.labels().unwrap_or_default(),
            funding,
            ids: Vec::new(),
            selected: 0,
            feedback: None,
        };
        panel.refresh(None);
        Ok(panel)
    }

    // Show existing orders first in actual dispatch order. New projects
    // appear once every prerequisite is granted, then completed projects.
    fn refresh(&mut self, selected: Option<u32>) {
        let queue = &self.funding.queue;
        let items = self.params.research_items();
        self.ids = queue.entries().iter().map(|e| e.id).collect();
        for item in items {
            if queue.ready(items, item.id) && !queue.entries().iter().any(|e| e.id == item.id) {
                self.ids.push(item.id);
            }
        }
        self.ids.extend(queue.granted());
        self.selected = selected
            .and_then(|id| self.ids.iter().position(|&n| n == id))
            .unwrap_or(0);
    }

    fn selected_id(&self) -> Option<u32> {
        self.ids.get(self.selected).copied()
    }

    pub(super) fn select(&mut self, index: usize) {
        if index < self.ids.len() {
            self.selected = index;
            self.feedback = None;
        }
    }

    fn first(&self) -> usize {
        self.selected / ROWS * ROWS
    }

    fn controls(&self) -> Vec<(KeyCode, [f32; 4], &'static str, Action)> {
        use KeyCode::*;
        let queue = &self.funding.queue;
        let mut actions = vec![
            (Escape, OPEN, "ESC  MISSIONS", Action::Research),
            (
                KeyP,
                PAUSE,
                if queue.paused() {
                    "P  RESUME"
                } else {
                    "P  PAUSE"
                },
                Action::Order(Order::Pause(!queue.paused())),
            ),
        ];
        let start = self.first();
        if start > 0 {
            actions.push((PageUp, PREV, "PGUP  PREV", Action::Project(start - ROWS)));
        }
        if start + ROWS < self.ids.len() {
            actions.push((PageDown, NEXT, "PGDN  NEXT", Action::Project(start + ROWS)));
        }
        if let Some(id) = self.selected_id() {
            if let Some(entry) = queue.entries().get(self.selected) {
                let (label, order) = if entry.held {
                    ("H  RELEASE", Order::Release(id))
                } else {
                    ("H  HOLD", Order::Hold(id))
                };
                actions.push((KeyH, PRIMARY, label, Action::Order(order)));
                actions.push((KeyC, CANCEL, "C  CANCEL", Action::Order(Order::Cancel(id))));
            } else if !queue.has(id) {
                actions.push((KeyQ, PRIMARY, "Q  QUEUE", Action::Order(Order::Queue(id))));
            }
        }
        actions
    }

    pub(super) fn key(&self, key: KeyCode) -> Option<Action> {
        match key {
            KeyCode::ArrowUp if self.selected > 0 => Some(Action::Project(self.selected - 1)),
            KeyCode::ArrowDown if self.selected + 1 < self.ids.len() => {
                Some(Action::Project(self.selected + 1))
            }
            KeyCode::KeyR => Some(Action::Research),
            _ => self
                .controls()
                .into_iter()
                .find(|c| c.0 == key)
                .map(|c| c.3),
        }
    }

    pub(super) fn click(&self, hit: impl Fn([f32; 4]) -> bool) -> Option<Action> {
        if let Some((_, _, _, action)) = self.controls().into_iter().find(|c| hit(c.1)) {
            return Some(action);
        }
        (0..ROWS.min(self.ids.len() - self.first()))
            .find(|&i| hit(row(i)))
            .map(|i| Action::Project(self.first() + i))
    }

    fn status(&self, index: usize) -> &'static str {
        let q = &self.funding.queue;
        if let Some(entry) = q.entries().get(index) {
            if entry.held {
                "Held"
            } else if q.current() == Some(entry) {
                "Active"
            } else {
                "Queued"
            }
        } else if q.has(self.ids[index]) {
            "Granted"
        } else {
            "Ready"
        }
    }

    pub(super) fn draw(&self, c: &mut Canvas, x: f32, y: f32, saving: bool) {
        let q = &self.funding.queue;
        c.text(x + 40., y + 38., "BASE RESEARCH", 3., CYAN);
        let status = if q.paused() {
            "PAUSED"
        } else if q.payment_short() {
            "SHORT OF CREDITS"
        } else if q.current().is_some() {
            "RUNNING"
        } else {
            "IDLE"
        };
        let labs = q.labs().into_iter().map(u32::from).sum::<u32>();
        c.text(
            x + 40.,
            y + 87.,
            &format!(
                "{} credits    {labs} labs    {} orders    {status}",
                self.funding.cash(),
                q.entries().len()
            ),
            1.65,
            GOLD,
        );
        for (index, &id) in self.ids.iter().enumerate().skip(self.first()).take(ROWS) {
            let [u, v, w, h] = row(index - self.first());
            let selected = index == self.selected;
            c.rect(x + u, y + v, w, h, if selected { ACTIVE } else { PANEL });
            if selected {
                c.rect(x + u, y + v, 5., h, GOLD);
            }
            if let Some(item) = self.params.research(id) {
                let name = label(&self.labels, &item.name);
                let color = if selected { PAPER } else { MUTED };
                if name != item.name {
                    fitted(c, x + u + 15., y + v + 9., name, w - 30., 1.55, color);
                    fitted(c, x + u + 15., y + v + 33., &item.name, 293., 1.26, MUTED);
                } else {
                    fitted(c, x + u + 15., y + v + 20., name, 293., 1.45, color);
                }
                c.text(
                    x + u + 322.,
                    y + v + if name != item.name { 33. } else { 20. },
                    self.status(index),
                    1.4,
                    if selected { GOLD } else { CYAN },
                );
            }
        }
        c.rect(x + 494., y + 126., 666., 474., PANEL);
        if let Some(id) = self.selected_id()
            && let Some(item) = self.params.research(id)
        {
            let name = label(&self.labels, &item.name);
            fitted(c, x + 516., y + 157., name, 616., 1.86, PAPER);
            let status = self.status(self.selected);
            let detail = if name != item.name {
                format!("{status}   {}", item.name)
            } else {
                status.to_owned()
            };
            fitted(c, x + 516., y + 200., &detail, 616., 1.55, CYAN);
            if let Some(entry) = q.entries().get(self.selected) {
                c.text(
                    x + 516.,
                    y + 244.,
                    &format!("Paid {} of {} credits", entry.paid(), entry.cost),
                    1.6,
                    PAPER,
                );
                c.text(
                    x + 516.,
                    y + 280.,
                    &format!("{} ticks remaining", entry.time_left),
                    1.6,
                    PAPER,
                );
                c.text(
                    x + 516.,
                    y + 329.,
                    "Cancel also removes dependent orders.",
                    1.5,
                    MUTED,
                );
            } else if !q.has(id) {
                // Use the actual queue's duration and laboratory modifiers.
                let mut trial = q.clone();
                if trial.enqueue(self.params.research_items(), id).is_ok()
                    && let Some(e) = trial.entries().last()
                {
                    c.text(
                        x + 516.,
                        y + 244.,
                        &format!("{} credits    {} ticks", e.cost, e.whole_time),
                        1.6,
                        PAPER,
                    );
                    if e.cost > self.funding.cash() {
                        c.text(
                            x + 516.,
                            y + 280.,
                            "Cost exceeds current balance.",
                            1.55,
                            GOLD,
                        );
                    }
                }
            }
        } else {
            c.text(x + 516., y + 160., "No projects available", 1.8, PAPER);
        }
        if let Some((msg, color)) = &self.feedback {
            c.text(x + 516., y + 369., &short(msg, 46), 1.45, *color);
        }
        c.text(
            x + 516.,
            y + 492.,
            "Research advances with the campaign clock.",
            1.48,
            MUTED,
        );
        if saving {
            c.text(
                x + 516.,
                y + 542.,
                "Orders save to a new journal on victory.",
                1.55,
                GOLD,
            );
        } else {
            c.text(x + 516., y + 532., "Temporary orders only.", 1.55, GOLD);
            c.text(
                x + 516.,
                y + 564.,
                "Use --save-journal FILE to keep them.",
                1.48,
                PAPER,
            );
        }
        c.text(
            x + 516.,
            y + 630.,
            &format!(
                "Project {} of {}",
                if self.ids.is_empty() {
                    0
                } else {
                    self.selected + 1
                },
                self.ids.len()
            ),
            1.5,
            PAPER,
        );
        c.text(x + 516., y + 667., "Click or use arrows", 1.5, MUTED);
        for (_, bounds, label, _) in self.controls() {
            button(c, x, y, bounds, label);
        }
    }
}

fn short(text: &str, max: usize) -> String {
    text.chars()
        .filter(|ch| ch.is_ascii_graphic() || *ch == ' ')
        .take(max)
        .collect()
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::campaigns::{self, Launch};
    use std::{fs, path::Path};

    #[test]
    fn missing_or_unsupported_translations_use_the_key() {
        let key = "RAW_PROJECT";
        for text in [None, Some(""), Some("  "), Some("café"), Some("two\nlines")] {
            assert_eq!(printable(text, key), key);
        }
        assert_eq!(printable(Some("one line"), key), "one line");
        assert_eq!(label(&Labels::default(), key), key);
    }

    #[test]
    #[ignore = "requires MOON_WD"]
    fn installed_chooser_orders_survive_handoff_and_victory() -> Result<()> {
        let dir = std::env::var("MOON_WD")?;
        let name = "campaignED_LS";
        let path =
            std::env::temp_dir().join(format!("moon-chooser-journal-{}", std::process::id()));
        let mut options = super::super::tests::campaign(&dir, name);
        options.seed = Some(12);
        options.save_journal = Some(path.clone());
        let Launch::Offered(entries, home) =
            campaigns::resolve(dir.clone(), name, None, false, &options.history)?
        else {
            panic!()
        };
        let mut menu = Menu::new(options, entries, home)?;
        let before = menu.prepare(false)?.state.game.save();
        menu.toggle_research();
        let panel = menu.research.as_mut().expect("ED research");
        let id = panel
            .params
            .research_named("RES_ED_MOBART")
            .expect("available project")
            .id;
        assert_ne!(label(&panel.labels, "RES_ED_MOBART"), "RES_ED_MOBART");
        panel.select(panel.ids.iter().position(|&i| i == id).expect("ready"));
        assert_eq!(menu.key(KeyCode::Enter), None);
        assert_eq!(menu.key(KeyCode::Escape), Some(Action::Research));
        for (width, height) in [(800, 500), (2560, 1080), (1024, 1344)] {
            let mut c = Canvas::new(width, height);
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
            assert_eq!(click(548., 430.), Some(Action::Order(Order::Queue(id))));
            assert_eq!(click(990., 666.), Some(Action::Order(Order::Pause(true))));
            assert_eq!(click(940., 49.), Some(Action::Research));
        }
        for (key, order) in [
            (KeyCode::KeyQ, Order::Queue(id)),
            (KeyCode::KeyH, Order::Hold(id)),
            (KeyCode::KeyH, Order::Release(id)),
            (KeyCode::KeyC, Order::Cancel(id)),
            (KeyCode::KeyQ, Order::Queue(id)),
            (KeyCode::KeyP, Order::Pause(true)),
            (KeyCode::KeyP, Order::Pause(false)),
            (KeyCode::KeyP, Order::Pause(true)),
        ] {
            assert_eq!(menu.key(key), Some(Action::Order(order)));
            menu.order(order);
            let panel = menu.research.as_ref().expect("panel open");
            assert_eq!(panel.feedback.as_ref().map(|(_, color)| *color), Some(GOLD));
        }
        menu.order(Order::Pause(true));
        let panel = menu.research.as_ref().expect("panel open");
        assert_eq!(
            panel.feedback.as_ref().map(|(_, color)| *color),
            Some(0xff9281)
        );
        let queue = panel.funding.queue.clone();
        assert!(queue.paused() && queue.current().is_some_and(|e| e.id == id));
        menu.toggle_research();
        menu.toggle_research();
        assert_eq!(
            menu.research.as_ref().expect("reopened").funding.queue,
            queue
        );
        menu.toggle_research();
        let mut state = menu.prepare(false)?.state;
        assert_eq!(state.game.save(), before);
        assert!(!path.exists());
        state.auto = true;
        while !state.finished() && state.game.world().tick() < 20_000 {
            state.advance(vec![])?;
        }
        state
            .history
            .save_victory(Path::new(&dir), name, &state.game, &path)?;
        let saved = Journal::open(&[], Some(&path))?;
        assert!(
            state
                .history
                .save_victory(Path::new(&dir), name, &state.game, &path)
                .is_err()
        );
        fs::remove_file(path)?;
        assert_eq!(saved.len(), 1);
        let data = menu.library.as_ref().expect("archive");
        let (_, funding) = saved.funded(data, &data.script(name)?)?;
        let restored = funding.expect("funded journal");
        assert!(restored.queue.paused());
        assert_eq!(restored.queue.entries(), queue.entries());
        Ok(())
    }
}
