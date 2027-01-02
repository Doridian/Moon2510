//! Edit the endpoint locally. Only the parent picker can start a connection.
mod bots;
mod config;
mod invite;
mod roster;
mod swap;

use super::{
    ACTIVE, BACK, CYAN, Canvas, GOLD, INK, KeyCode, MUTED, Map, Options, PANEL, PAPER, Result,
    START, map_label, row,
};
use crate::display::interface;
use config::Config;

#[derive(Debug, Clone, Copy, PartialEq)]
pub(in crate::display::browser) enum Input {
    Back,
    Start,
    Fetch,
    SelectGuest(u8),
    SwapHost,
    Copy,
    Paste,
    Focus(usize),
    Change(usize, bool),
    Insert(char),
    Clear(usize),
    Backspace,
    Bots(bots::Edit),
}

const ROLE: usize = 0;
const ADDRESS: usize = 1;
const PORT: usize = 2;
const HOST: usize = 3;
const GUEST: usize = 4;
const CONTROL: usize = 5;
// Even the longest IPv6 spelling with dotted tail (45 bytes) has
// room for one invalid trailing character before reaching the cap.
const FIELD_LIMIT: usize = 46;
const PORT_LIMIT: usize = 19;
const LEFT: f32 = 257.;
const REFRESH: &str = "Press F to refresh seats, then check your slot before joining again.";

// The form uses keyboard focus. Painting a row must never give its
// embedded controls a different click target from Network::click.
fn panel(c: &mut Canvas, rect: [f32; 4], fallback: u32) {
    if c.interface.is_some() {
        interface::frame(c, 35, 0, rect);
    } else {
        let [x, y, w, h] = rect;
        c.rect(x, y, w, h, fallback);
    }
}

fn action(c: &mut Canvas, rect: [f32; 4], text: &str, bg: u32, fg: u32) {
    if c.interface.is_some() {
        if bg == GOLD {
            interface::frame(c, 3, 8, rect);
            interface::label(c, rect, text, GOLD);
        } else {
            interface::button(c, rect, [f32::NAN; 2], text, false);
        }
    } else {
        let [x, y, w, h] = rect;
        c.rect(x, y, w, h, bg);
        c.text(x + w * 0.5 - 9. * text.len() as f32, y + 24., text, 2., fg);
    }
}

fn heading(c: &mut Canvas, x: f32, y: f32, width: f32, title: &str, subtitle: &str) {
    interface::backdrop(c);
    if c.interface.is_some() {
        super::page_heading(c, [x, y], width, title, subtitle);
    } else {
        c.text(x + 40., y + 35., title, 3.4, PAPER);
        c.text(x + 40., y + 78., subtitle, 1.5, CYAN);
    }
}

fn notes(
    c: &mut Canvas,
    [x, y]: [f32; 2],
    advice: Option<&str>,
    info: &str,
    help: &str,
    error: Option<&str>,
) {
    let text = error.unwrap_or(help);
    let color = if error.is_some() { GOLD } else { MUTED };
    if c.interface.is_some() {
        interface::frame(c, 35, 0, [x + 40., y + 543., 1120., 84.]);
        let line = |dy| [x + 52., y + dy, 1096., 22.];
        if let Some(advice) = advice {
            interface::label(c, line(552.), advice, GOLD);
        }
        let start = if advice.is_some() { 574. } else { 561. };
        interface::label(c, line(start), info, PAPER);
        interface::label(c, line(start + 22.), text, color);
    } else {
        if let Some(advice) = advice {
            c.text(x + 40., y + 546., advice, 1.35, GOLD);
        }
        c.text(x + 40., y + 565., info, 1.4, PAPER);
        let scale = (1120. / (9. * text.chars().count().max(1) as f32)).min(1.4);
        c.text(x + 40., y + 596., text, scale, color);
    }
}

pub(super) struct Network {
    config: Config,
    draft: Option<bots::Draft>,
    swap_bots: Option<Vec<u8>>,
    focus: usize,
    // None selects the entire field so typing replaces the default.
    caret: Option<usize>,
}

// Keep long addresses legible at the normal window size. Draw the
// selection and caret with the same split as the two lines of text.
fn endpoint_text(c: &mut Canvas, [x, y]: [f32; 2], value: &str, focus: bool, caret: Option<usize>) {
    const SPLIT: usize = FIELD_LIMIT / 2;
    let wrap = value.len() > SPLIT;
    let step = if value.len() > PORT_LIMIT { 12.5 } else { 15. };
    let selected = focus && caret.is_none() && !value.is_empty();
    let (first, second) = value.split_at(value.len().min(SPLIT));
    for (row, line) in [first, second].into_iter().enumerate() {
        if row == 1 && line.is_empty() {
            break;
        }
        let top = y + if !wrap {
            24.
        } else if row == 0 {
            15.
        } else {
            32.
        };
        let left = x + LEFT;
        let height = if wrap { 16. } else { 22. };
        if selected {
            c.rect(
                left - 3.,
                top - 3.,
                line.len() as f32 * step + 4.,
                height,
                GOLD,
            );
        } else if focus {
            let at = caret.unwrap_or(0);
            let next_line = !second.is_empty() && at >= SPLIT;
            if row == usize::from(next_line) {
                c.rect(
                    left + (at - row * SPLIT) as f32 * step - 2.,
                    top - 3.,
                    2.,
                    height,
                    GOLD,
                );
            }
        }
        c.text(
            left,
            top,
            line,
            step / 9.,
            if selected { INK } else { PAPER },
        );
    }
}

fn character(key: KeyCode, address: bool) -> Option<char> {
    use KeyCode::*;
    Some(match key {
        Digit0 | Numpad0 => '0',
        Digit1 | Numpad1 => '1',
        Digit2 | Numpad2 => '2',
        Digit3 | Numpad3 => '3',
        Digit4 | Numpad4 => '4',
        Digit5 | Numpad5 => '5',
        Digit6 | Numpad6 => '6',
        Digit7 | Numpad7 => '7',
        Digit8 | Numpad8 => '8',
        Digit9 | Numpad9 => '9',
        Period | NumpadDecimal | NumpadComma if address => '.',
        Semicolon if address => ':',
        KeyA if address => 'a',
        KeyB if address => 'b',
        KeyC if address => 'c',
        KeyD if address => 'd',
        KeyE if address => 'e',
        KeyF if address => 'f',
        _ => return None,
    })
}

impl Network {
    pub(super) fn new(opts: &Options) -> Self {
        Self {
            config: Config::new(opts),
            draft: None,
            swap_bots: None,
            focus: ROLE,
            caret: None,
        }
    }

    // Keep the user's endpoint, controller and slots for review. A
    // recovery admission cannot reuse a fresh-game preview or fetch.
    pub(super) fn into_recovery(mut self, opts: &Options) -> Self {
        self.swap_bots = self.known_pair(opts);
        self.config.recovery = true;
        self.config.roster = None;
        self.focus = ROLE;
        self.caret = None;
        self.draft = None;
        self
    }

    pub(super) fn options(&self, opts: &Options) -> Result<Options> {
        self.config.options(opts)
    }

    pub(super) fn query_address(&self) -> Result<std::net::SocketAddr> {
        if !self.config.can_fetch() {
            return Err("Join without recovery or local bots to fetch host settings.".into());
        }
        self.config.endpoint()
    }

    pub(super) fn adopt(&mut self, settings: &moon2510::peer::HostSettings) {
        self.config.adopt(
            settings.count,
            settings.host,
            settings.bots,
            settings.open,
            settings.turns,
        );
        self.focus = GUEST;
        self.caret = None;
    }

    fn active(&self, i: usize) -> bool {
        i != GUEST || (!self.config.hosting && !self.config.needs_refresh())
    }

    pub(super) fn key(&self, key: KeyCode) -> Option<Input> {
        if let Some(draft) = &self.draft {
            return draft.key(key).map(Input::Bots);
        }
        let edit = matches!(self.focus, ADDRESS | PORT);
        // B and F are hexadecimal digits here. Tab returns them to
        // their shortcuts and the corresponding buttons remain live.
        if edit && let Some(ch) = character(key, self.focus == ADDRESS) {
            return Some(Input::Insert(ch));
        }
        Some(match key {
            KeyCode::KeyH if self.swap_bots.is_some() => Input::SwapHost,
            KeyCode::KeyF if self.config.can_fetch() => Input::Fetch,
            KeyCode::KeyB if self.config.hosting => Input::Bots(bots::Edit::Open),
            KeyCode::Escape => Input::Back,
            KeyCode::Enter | KeyCode::NumpadEnter if !self.config.needs_refresh() => Input::Start,
            KeyCode::ArrowUp | KeyCode::ArrowDown | KeyCode::Tab => {
                let step = if key == KeyCode::ArrowUp { CONTROL } else { 1 };
                let next = (self.focus + step) % (CONTROL + 1);
                Input::Focus(if self.active(next) {
                    next
                } else {
                    (next + step) % (CONTROL + 1)
                })
            }
            KeyCode::ArrowLeft => Input::Change(self.focus, false),
            KeyCode::ArrowRight => Input::Change(self.focus, true),
            KeyCode::Space if !edit => Input::Change(self.focus, true),
            KeyCode::Delete if edit => Input::Clear(self.focus),
            KeyCode::Backspace | KeyCode::NumpadBackspace if edit => Input::Backspace,
            _ => return None,
        })
    }

    pub(super) fn click(&self, c: &Canvas, [x, y]: [f32; 2]) -> Option<Input> {
        let x = x / c.scale - (c.w - 1200.) * 0.5;
        let y = y / c.scale - (c.h - 740.) * 0.5;
        let hit = |[l, t, w, h]: [f32; 4]| (l..l + w).contains(&x) && (t..t + h).contains(&y);
        if let Some(draft) = &self.draft {
            return draft.click([x, y]).map(Input::Bots);
        }
        for (rect, _, input) in self.invite_buttons() {
            if hit(rect) {
                return Some(input);
            }
        }
        if let Some(roster) = self.fetched()
            && let Some(&id) = roster.open.iter().find(|&&id| hit(roster.rect(id)))
        {
            return Some(Input::SelectGuest(id));
        }
        if self.swap_bots.is_some() && hit(self.swap_rect()) {
            return Some(Input::SwapHost);
        }
        if self.config.hosting && hit(super::NETWORK) {
            let [left, _, width, _] = self.swap_rect();
            if self.swap_bots.is_some() && x < left + width + 6. {
                return None;
            }
            return Some(Input::Bots(bots::Edit::Open));
        }
        if self.config.can_fetch() && hit(super::NETWORK) {
            return Some(Input::Fetch);
        }
        if hit(BACK) {
            return Some(Input::Back);
        }
        if hit(START) && !self.config.needs_refresh() {
            return Some(Input::Start);
        }
        let i = (ROLE..=CONTROL).find(|&i| self.active(i) && hit(row(i)))?;
        Some(if matches!(i, ADDRESS | PORT) {
            if hit([575., row(i)[1] + 7., 101., 48.]) {
                Input::Clear(i)
            } else {
                Input::Focus(i)
            }
        } else {
            Input::Change(i, !(235. ..289.).contains(&x))
        })
    }

    pub(super) fn edit_bots(&mut self, opts: &mut Options, edit: bots::Edit) -> Result<()> {
        match edit {
            bots::Edit::Open => self.draft = Some(bots::Draft::new(opts, self.config.host_slot)),
            bots::Edit::Cancel => self.draft = None,
            bots::Edit::Accept => {
                let Some(draft) = &self.draft else {
                    return Ok(());
                };
                self.config.assign_bots(opts, &draft.ids)?;
                self.swap_bots = None;
                self.draft = None;
            }
            _ => {
                if let Some(draft) = &mut self.draft {
                    draft.update(edit)?;
                }
            }
        }
        Ok(())
    }

    pub(super) fn apply(&mut self, input: Input) {
        if let Input::SelectGuest(id) = input {
            // Recheck the current reply in case a refresh or manual edit
            // invalidated a click on an earlier roster.
            if self
                .fetched()
                .is_some_and(|roster| roster.open.contains(&id))
            {
                self.config.slot = id;
                self.focus = GUEST;
                self.caret = None;
            }
            return;
        }
        if let Input::Focus(i) | Input::Clear(i) | Input::Change(i, _) = input {
            if i != self.focus || matches!(input, Input::Focus(_)) {
                self.caret = None;
            }
            self.focus = i;
        }
        let cfg = &mut self.config;
        let text = match self.focus {
            ADDRESS => &mut cfg.address,
            PORT => &mut cfg.port,
            _ => {
                if let Input::Change(i, next) = input {
                    if matches!(i, ROLE | HOST | GUEST) {
                        self.swap_bots = None;
                    }
                    match i {
                        ROLE => cfg.toggle_role(),
                        HOST | GUEST => cfg.rotate_slot(i == HOST, next),
                        CONTROL => cfg.auto = !cfg.auto,
                        _ => {}
                    }
                }
                return;
            }
        };
        let at = self.caret.unwrap_or(text.len());
        self.caret = Some(match input {
            Input::Clear(_) => {
                text.clear();
                0
            }
            Input::Backspace if at > 0 => {
                text.remove(at - 1);
                at - 1
            }
            Input::Change(_, false) => at.saturating_sub(1),
            Input::Change(_, true) => (at + 1).min(text.len()),
            Input::Insert(ch) => {
                if self.caret.is_none() {
                    text.clear();
                }
                // Allow overlong values to fail validation instead of silently
                // accepting the first five digits of an invalid port.
                let limit = if self.focus == ADDRESS {
                    FIELD_LIMIT
                } else {
                    PORT_LIMIT
                };
                if text.len() >= limit {
                    return;
                }
                let at = at.min(text.len());
                text.insert(at, ch);
                at + 1
            }
            _ => return,
        });
        if matches!(input, Input::Clear(_) | Input::Backspace | Input::Insert(_)) {
            cfg.roster = None;
        }
    }

    pub(super) fn draw(
        &self,
        c: &mut Canvas,
        opts: &Options,
        terrain_id: u64,
        tick: u64,
        placement_advice: Option<&str>,
        error: Option<&str>,
    ) {
        let x = (c.w - 1200.) * 0.5;
        let y = (c.h - 740.) * 0.5;
        if let Some(draft) = &self.draft {
            return draft.draw(c, opts, terrain_id, error);
        }
        self.invite_header(c, [x, y], opts, tick);
        let cfg = &self.config;
        let recovery = opts.recover.is_some();
        let host = format!("P{}", cfg.host_slot);
        let guest = if cfg.needs_refresh() {
            format!("P{} (previous)", cfg.slot)
        } else {
            format!("P{}", cfg.slot)
        };
        let fields = [
            ("Role", if cfg.hosting { "Host" } else { "Join" }),
            (
                if cfg.hosting { "Bind IP" } else { "Host IP" },
                cfg.address.as_str(),
            ),
            ("Port", cfg.port.as_str()),
            ("Host slot", host.as_str()),
            (
                "Your slot",
                if cfg.hosting {
                    host.as_str()
                } else {
                    guest.as_str()
                },
            ),
            ("Control", if cfg.auto { "Bot" } else { "Human" }),
        ];
        for (i, (label, value)) in fields.into_iter().enumerate() {
            let [l, t, w, h] = row(i);
            let focus = self.focus == i;
            let accent = if focus { GOLD } else { CYAN };
            let top = y + t;
            panel(c, [x + l, top, w, h], if focus { ACTIVE } else { PANEL });
            if c.interface.is_some() {
                if focus {
                    c.rect(x + l + 5., top + 8., 4., h - 16., GOLD);
                }
                interface::label(
                    c,
                    [x + l + 12., top, 175., h],
                    label,
                    if focus { GOLD } else { PAPER },
                );
            } else {
                if focus {
                    c.rect(x + l, top, 4., h, GOLD);
                }
                c.text(
                    x + l + 20.,
                    top + 23.,
                    label,
                    1.8,
                    if focus { PAPER } else { MUTED },
                );
            }
            if matches!(i, ADDRESS | PORT) {
                if c.interface.is_some() {
                    interface::frame(c, 3, 4, [x + 235., top + 7., 330., 48.]);
                    c.rect(x + 244., top + 14., 312., 34., INK);
                } else {
                    c.rect(x + 235., top + 7., 330., 48., INK);
                }
                endpoint_text(c, [x, top], value, focus, self.caret);
                if c.interface.is_some() {
                    interface::button(
                        c,
                        [x + 575., top + 7., 101., 48.],
                        [f32::NAN; 2],
                        "CLEAR",
                        false,
                    );
                } else {
                    c.rect(x + 575., top + 7., 101., 48., INK);
                    c.text(x + 593., top + 25., "CLEAR", 1.45, accent);
                }
            } else {
                if self.active(i) {
                    for (at, sign) in [(235., "<"), (630., ">")] {
                        if c.interface.is_some() {
                            interface::button(
                                c,
                                [x + at, top + 7., 54., 48.],
                                [f32::NAN; 2],
                                sign,
                                false,
                            );
                        } else {
                            c.rect(x + at, top + 7., 54., 48., INK);
                            c.text(x + at + 17., top + 22., sign, 2.2, accent);
                        }
                    }
                }
                if c.interface.is_some() {
                    let readout = [x + 295., top + 7., 329., 48.];
                    interface::frame(c, 35, 0, readout);
                    interface::label(
                        c,
                        readout,
                        value,
                        if focus {
                            GOLD
                        } else if self.active(i) {
                            PAPER
                        } else {
                            MUTED
                        },
                    );
                } else {
                    c.text(
                        x + 460. - 9. * value.len() as f32,
                        top + 23.,
                        value,
                        2.,
                        if self.active(i) { PAPER } else { MUTED },
                    );
                }
            }
        }
        summary_with_turns(
            c,
            opts,
            terrain_id,
            x + 730.,
            y + 112.,
            cfg.roster.as_ref().map(|r| r.turns),
        );
        let help = if !cfg.hosting && !opts.bots.is_empty() {
            "Choose Host and clear bots with B, R, Enter before joining."
        } else if self.focus == ADDRESS {
            "Type IPv4 or IPv6 without brackets. Use the semicolon key for a colon. Tab moves to Port."
        } else if self.swap_bots.is_some() {
            "To swap hosts, press H on both computers and enter the new host's address on each."
        } else if cfg.hosting
            && cfg
                .endpoint()
                .is_ok_and(|a| a.ip().to_canonical().is_loopback())
        {
            "Loopback is local only. To host on a LAN, enter this computer's LAN IP address."
        } else if recovery {
            "Check the host, slots and address on each computer. Press Enter on the host first."
        } else if cfg.hosting {
            "Give each guest a different slot. Share your reachable IP address and port."
        } else if cfg.needs_refresh() {
            REFRESH
        } else if cfg.roster.is_some() {
            "Click an open seat. Enter requests it. If taken, press F to refresh."
        } else if cfg.can_fetch() && opts.load.is_some() {
            "Press F to verify the loaded save against the host and show open guest slots."
        } else if cfg.can_fetch() {
            "Enter the host's IP address and port. Press F to load settings before joining."
        } else {
            "Enter the host's IP address and port. Choose a unique player slot."
        };
        let info = if cfg.roster.is_some() {
            "Play with trusted peers only. Seats can change after the last fetch."
        } else {
            "Play with trusted peers only. Match the terrain ID, settings and host slot."
        };
        notes(c, [x, y], placement_advice, info, help, error);
        let label = if cfg.hosting {
            "ENTER  HOST MATCH"
        } else {
            "ENTER  JOIN MATCH"
        };
        let back = if recovery { "ESC  EXIT" } else { "ESC  BACK" };
        let [l, t, w, h] = BACK;
        action(c, [x + l, y + t, w, h], back, ACTIVE, PAPER);
        let [l, t, w, h] = START;
        let rect = [x + l, y + t, w, h];
        if cfg.needs_refresh() {
            panel(c, rect, PANEL);
            interface::label(c, rect, "REFRESH BEFORE JOINING", MUTED);
        } else {
            action(c, rect, label, GOLD, INK);
        }
        if self.swap_bots.is_some() {
            self.draw_swap(c, [x, y]);
            return;
        }
        if cfg.hosting || cfg.can_fetch() {
            let [l, t, w, h] = super::NETWORK;
            let label = if self.focus == ADDRESS && cfg.hosting {
                "TAB THEN B  EDIT BOTS"
            } else if self.focus == ADDRESS {
                "TAB THEN F  FETCH"
            } else if cfg.hosting {
                "B  EDIT BOTS"
            } else if cfg.roster.is_some() {
                "F  REFRESH SEATS"
            } else {
                "F  Use host settings"
            };
            let (bg, fg) = if cfg.needs_refresh() {
                (GOLD, INK)
            } else {
                (ACTIVE, CYAN)
            };
            action(c, [x + l, y + t, w, h], label, bg, fg);
            return;
        }
        if c.interface.is_some() {
            let [l, t, w, h] = super::NETWORK;
            interface::frame(c, 35, 0, [x + l, y + t, w, h]);
            let line = |dy| [x + l, y + t + dy, w, 24.];
            interface::label(c, line(6.), "UP/DOWN SELECT   < > CHANGE", PAPER);
            interface::label(c, line(32.), "IPv4 OR IPv6   DEL CLEAR", MUTED);
            return;
        }
        c.text(
            x + 280.,
            y + 648.,
            "UP/DOWN SELECT   < > CHANGE",
            1.45,
            MUTED,
        );
        c.text(x + 280., y + 676., "IPv4 OR IPv6   DEL CLEAR", 1.45, MUTED);
    }
}

pub(super) fn summary(c: &mut Canvas, opts: &Options, terrain_id: u64, x: f32, y: f32) {
    summary_with_turns(c, opts, terrain_id, x, y, None);
}

fn summary_with_turns(
    c: &mut Canvas,
    opts: &Options,
    terrain_id: u64,
    x: f32,
    y: f32,
    guest_turns: Option<u32>,
) {
    panel(c, [x, y, 430., 427.], PANEL);
    if c.interface.is_some() {
        interface::heading(c, [x + 9., y + 8., 412., 34.], "MATCH SETTINGS", GOLD);
    } else {
        c.text(x + 18., y + 19., "MATCH SETTINGS", 1.65, CYAN);
    }
    let turns = guest_turns
        .or(opts.turns)
        .unwrap_or(crate::options::NO_LIMIT);
    let turns = if turns == crate::options::NO_LIMIT {
        "No limit".into()
    } else {
        turns.to_string()
    };
    let mut roster = opts.players.unwrap_or(2).to_string();
    if opts.builders && matches!(opts.map, Map::Mission(..)) && opts.load.is_none() {
        let credits = opts.credits.unwrap_or(moon2510::world::BUILDER_FUNDS[0]);
        roster.push_str(&format!(" with {credits} credits"));
    }
    let rows = [
        ("Map", map_label(opts)),
        ("Terrain ID", format!("{terrain_id:016x}")),
        ("Players", roster),
        ("Fog", if opts.fog { "On" } else { "Off" }.into()),
        if opts.recover.is_some() {
            ("Recovery", "From file".into())
        } else if opts.load.is_some() {
            ("Source", "From save".into())
        } else {
            ("Seed", opts.seed.unwrap_or(2510).to_string())
        },
        ("Turns", turns),
    ];
    for (i, (name, value)) in rows.into_iter().enumerate() {
        let top = y + 50. + 34. * i as f32;
        if c.interface.is_some() {
            interface::label(c, [x + 12., top - 7., 116., 26.], name, MUTED);
            interface::label(c, [x + 132., top - 7., 284., 26.], &value, PAPER);
            continue;
        }
        c.text(x + 18., top, name, 1.5, MUTED);
        let cells = value.chars().count().max(1) as f32;
        let width = 411. - 18. - 16. - 9. * 1.5 * name.len() as f32;
        let scale = (width / (9. * cells)).min(1.54);
        c.text(x + 411. - 9. * scale * cells, top, &value, scale, PAPER);
    }
    // Larger rosters use the four rows below the heading for assignments.
    let players = opts.players.unwrap_or(2);
    let wide = players > 4;
    let split = wide && opts.builders && opts.factory_slots != 0;
    if opts.builders
        && let Some([hull, weapon]) = &opts.factory_design
    {
        let label = if split {
            "Custom"
        } else if wide {
            "All factories"
        } else {
            "Factory"
        };
        let product = format!("{label}   {hull} + {weapon}");
        let scale = (394. / (9. * product.chars().count() as f32)).min(1.5);
        c.text(
            x + 18.,
            y + if wide { 242. } else { 346. },
            &product,
            scale,
            PAPER,
        );
        if !wide {
            let slots = if opts.factory_slots == 0 {
                "All players".to_owned()
            } else {
                (0..players)
                    .filter(|&slot| opts.factory_slots & (1u16 << slot) != 0)
                    .map(|slot| format!("P{slot}"))
                    .collect::<Vec<_>>()
                    .join(" ")
            };
            c.text(
                x + 18.,
                y + 378.,
                &format!("Custom slots   {slots}"),
                1.5,
                GOLD,
            );
        }
    }
    let heading = if opts.teams.is_some() {
        "TEAM ASSIGNMENTS"
    } else {
        "FREE FOR ALL"
    };
    if c.interface.is_some() {
        let width = if split { 248. } else { 398. };
        interface::heading(c, [x + 16., y + 258., width, 32.], heading, GOLD);
        if split {
            interface::label(c, [x + 265., y + 258., 149., 32.], "GOLD = CUSTOM", GOLD);
        }
    } else {
        c.text(x + 18., y + 265., heading, 1.6, CYAN);
        if split {
            c.text(x + 265., y + 267., "GOLD = CUSTOM", 1.25, GOLD);
        }
    }
    if !split && opts.teams.is_none() {
        return;
    }
    for i in 0..usize::from(players) {
        let custom = split && opts.factory_slots & (1u16 << i) != 0;
        let left = x + 18. + (i % 4) as f32 * 100.;
        let top = y + 297. + (i / 4) as f32 * 29.;
        if !custom && c.interface.is_some() {
            interface::frame(c, 23, 0, [left, top, 94., 24.]);
        } else {
            c.rect(left, top, 94., 24., if custom { GOLD } else { ACTIVE });
        }
        let color = crate::display::art::team(moon2510::world::Player(i as u8));
        c.text(
            left + 5.,
            top + 7.,
            &format!("P{i}"),
            1.32,
            if custom { INK } else { color },
        );
        if let Some(team) = opts.teams.as_ref().and_then(|ids| ids.get(i)) {
            c.text(
                left + 52.,
                top + 7.,
                &format!("T{team}"),
                1.32,
                if custom { INK } else { PAPER },
            );
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::options::{Map, Mode, parse};

    fn setup() -> Options {
        let args =
            "--teams 15,15,2,3,4,5,6,7,8,9,10,11,12,13,14,15 --seed 18446744073709551615 --fog";
        parse("skirmish".into(), args.split_whitespace().map(String::from)).unwrap()
    }

    fn press(form: &mut Network, keys: &[KeyCode]) {
        for &key in keys {
            form.apply(form.key(key).unwrap());
        }
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_network_controls_keep_their_physical_hitboxes() -> Result<()> {
        use crate::display::browser::{Picker, waiting::Waiting};
        let wd = std::env::var_os("MOON_WD").ok_or("missing MOON_WD")?;
        let archive = crate::Archive::open(std::path::Path::new(&wd))?;
        let ui = std::sync::Arc::new(interface::Interface::load(&archive, "EDsolid")?);
        let mut c = Canvas::new(2400, 1480);
        c.attach_interface(&ui);
        let framed = |c: &Canvas, rect, state| {
            let mut frame = Canvas::new(2400, 1480);
            frame.attach_interface(&ui);
            interface::frame(&mut frame, 3, state, rect);
            assert!(frame.vertices.iter().any(|v| v.uv[1] >= 2.));
            assert!(c.vertices.windows(frame.vertices.len()).any(|row| {
                row.iter()
                    .zip(&frame.vertices)
                    .all(|(a, b)| a.pos == b.pos && a.uv == b.uv)
            }));
        };
        let mut opts = setup();
        let mut form = Network::new(&opts);
        form.draw(&mut c, &opts, 7, 0, None, None);
        framed(&c, START, 8);
        framed(&c, [1010., 16., 150., 36.], 0);
        framed(&c, [1010., 60., 150., 36.], 0);
        assert_eq!(form.click(&c, [2170., 68.]), Some(Input::Copy));
        assert_eq!(form.click(&c, [2170., 156.]), Some(Input::Paste));
        assert_eq!(form.click(&c, [1600., 1340.]), Some(Input::Start));
        assert_eq!(form.click(&c, [1280., 432.]), Some(Input::Clear(ADDRESS)));
        c.vertices.clear();
        form.edit_bots(&mut opts, bots::Edit::Open)?;
        form.edit_bots(&mut opts, bots::Edit::Toggle(15))?;
        form.draw(&mut c, &opts, 7, 0, None, None);
        framed(&c, [535., 463., 155., 72.], 4);
        assert_eq!(
            form.click(&c, [1200., 1000.]),
            Some(Input::Bots(bots::Edit::Toggle(15)))
        );
        form.edit_bots(&mut opts, bots::Edit::Cancel)?;
        c.vertices.clear();
        // Drawing the waiting room must not start a network worker.
        let waiting = Waiting::new(form.options(&opts)?);
        waiting.draw(&mut c);
        framed(&c, [40., 637., 254., 64.], 0);
        assert_eq!(waiting.click(&c, [320., 1320.]), Some(()));
        assert_eq!(waiting.click(&c, [600., 1320.]), None);
        c.vertices.clear();
        form.paste("192.0.2.1:2510")?;
        form.config.adopt(16, 0, 1 << 2, (1 << 1) | (1 << 15), 100);
        form.draw(&mut c, &opts, 7, 0, None, None);
        let roster = form.fetched().unwrap();
        framed(&c, roster.rect(1), 4);
        framed(&c, roster.rect(15), 0);
        assert_eq!(form.click(&c, [1900., 156.]), Some(Input::SelectGuest(15)));
        assert_eq!(form.click(&c, [1900., 68.]), None);
        Ok(())
    }

    #[test]
    fn fresh_and_saved_guests_can_query_without_recovery_or_local_bots() -> Result<()> {
        let canvas = Canvas::new(1200, 740);
        let mut opts = setup();
        let mut form = Network::new(&opts);
        assert_eq!(form.key(KeyCode::KeyF), None);
        assert!(form.query_address().is_err());
        press(&mut form, &[KeyCode::Space]);
        assert_eq!(form.key(KeyCode::KeyF), Some(Input::Fetch));
        assert_eq!(form.click(&canvas, [450., 670.]), Some(Input::Fetch));
        assert_eq!(form.query_address()?.to_string(), "127.0.0.1:2510");
        form.config.address = "0.0.0.0".into();
        assert!(form.query_address().is_err());
        form.config.address = "192.0.2.8".into();
        form.config.port = "65536".into();
        assert!(form.query_address().is_err());
        for mode in 0..3 {
            let mut local = opts.clone();
            if mode == 0 {
                local.recover = Some("last.state".into());
            } else {
                local.bots = vec![3];
                local.load = (mode == 2).then(|| "match.sav".into());
            }
            let mut form = Network::new(&local);
            press(&mut form, &[KeyCode::Space]);
            assert_eq!(form.key(KeyCode::KeyF), None);
            assert_eq!(form.click(&canvas, [450., 670.]), None);
            assert!(form.query_address().is_err());
        }
        opts.load = Some("match.sav".into());
        let mut form = Network::new(&opts);
        form.config.assign_bots(&mut opts, &[3])?;
        press(&mut form, &[KeyCode::Space]);
        assert_eq!(form.key(KeyCode::KeyF), None);
        press(&mut form, &[KeyCode::Space]);
        form.config.assign_bots(&mut opts, &[])?;
        press(&mut form, &[KeyCode::Space]);
        assert_eq!(form.key(KeyCode::KeyF), Some(Input::Fetch));
        assert_eq!(form.click(&canvas, [450., 670.]), Some(Input::Fetch));
        assert_eq!(form.query_address()?.to_string(), "127.0.0.1:2510");
        Ok(())
    }

    #[test]
    fn fetched_seats_preserve_local_control_and_expire_on_manual_edits() -> Result<()> {
        use moon2510::peer::{HostSettings, SkirmishMap};
        let mut opts = setup();
        let mut form = Network::new(&opts);
        form.apply(Input::Change(ROLE, true));
        form.apply(Input::Change(CONTROL, true));
        form.config.port = "2501".into();
        form.config.address = "192.0.2.8".into();
        let mut settings = HostSettings {
            map: SkirmishMap::Arena,
            seed: 8,
            saved_tick: None,
            turns: 150,
            count: 6,
            host: 1,
            bots: 1 << 3,
            open: (1 << 2) | (1 << 5),
            teams: None,
            fog: true,
            design: None,
            factory_slots: 0,
            funds: 0,
            terrain: 42,
            checksum: 71,
        };
        form.adopt(&settings);
        opts.players = Some(settings.count);
        opts.teams = None;
        assert_eq!(form.config.slot, 2);
        assert_eq!(form.config.roster.as_ref().unwrap().bots, [3]);
        press(&mut form, &[KeyCode::ArrowLeft]);
        assert_eq!(form.config.slot, 5);
        settings.open |= 1;
        form.adopt(&settings);
        opts.turns = Some(29);
        let joined = form.options(&opts)?;
        assert_eq!(joined.turns, Some(150));
        assert!(matches!(
            joined.settings,
            crate::host_settings::Source::Preview { bots: 8 }
        ));
        assert!(matches!(joined.mode, Mode::Join(addr) if addr == "192.0.2.8:2501"));
        assert!(joined.auto && joined.bots.is_empty());
        assert_eq!((joined.host_slot, joined.slot), (Some(1), Some(5)));
        press(&mut form, &[KeyCode::ArrowRight]);
        assert_eq!(form.config.slot, 0);
        settings.open = 1 << 5;
        form.adopt(&settings);
        press(&mut form, &[KeyCode::ArrowRight]);
        assert_eq!(form.config.slot, 5);
        for field in [ADDRESS, PORT] {
            form.adopt(&settings);
            form.apply(Input::Focus(field));
            press(&mut form, &[KeyCode::ArrowLeft]);
            assert!(form.config.roster.is_some());
            press(&mut form, &[KeyCode::Backspace]);
            assert!(form.config.roster.is_none());
            form.config.address = "192.0.2.8".into();
            form.config.port = "2501".into();
            assert_eq!(form.options(&opts)?.turns, Some(29));
            assert!(form.options(&opts)?.settings == crate::host_settings::Source::Manual);
        }
        form.adopt(&settings);
        form.apply(Input::Change(ROLE, true));
        assert_eq!(form.options(&opts)?.turns, Some(29));
        form.apply(Input::Change(ROLE, true));
        form.adopt(&settings);
        form.apply(Input::Change(HOST, true));
        assert!(form.config.roster.is_none());
        assert_eq!(form.config.host_slot, 2);
        form.apply(Input::Change(GUEST, false));
        assert_eq!(form.config.slot, 4);
        form.adopt(&settings);
        form.apply(Input::Change(ROLE, true));
        assert!(form.config.roster.is_none());
        Ok(())
    }

    #[test]
    fn hexadecimal_address_input_cannot_open_bots_or_fetch_a_partial_address() -> Result<()> {
        use KeyCode::*;
        let opts = setup();
        for host in [true, false] {
            let mut form = Network::new(&opts);
            if !host {
                press(&mut form, &[ArrowRight]);
            }
            press(
                &mut form,
                &[
                    Tab, KeyF, KeyD, Digit0, Digit1, Semicolon, KeyA, KeyB, KeyC, KeyD, Semicolon,
                    Semicolon, KeyE, KeyF,
                ],
            );
            assert_eq!(form.config.address, "fd01:abcd::ef");
            assert!(form.draft.is_none());
            assert_eq!(form.config.endpoint()?.to_string(), "[fd01:abcd::ef]:2510");
            press(&mut form, &[Tab]);
            assert_eq!(form.key(Semicolon), None);
            if host {
                assert_eq!(form.key(KeyB), Some(Input::Bots(bots::Edit::Open)));
                assert_eq!(form.invite()?, "[fd01:abcd::ef]:2510");
            } else {
                assert_eq!(form.key(KeyF), Some(Input::Fetch));
                assert_eq!(form.query_address()?.to_string(), "[fd01:abcd::ef]:2510");
            }
        }
        Ok(())
    }

    #[test]
    fn long_address_selection_and_caret_stay_inside_the_field() {
        let full = "ffff:ffff:ffff:ffff:ffff:ffff:255.255.255.2550";
        assert_eq!(full.len(), FIELD_LIMIT);
        for len in [0, 15, 19, 20, 23, 24, 39, FIELD_LIMIT] {
            for caret in (0..=len).map(Some).chain([None]) {
                let mut c = Canvas::new(1200, 740);
                endpoint_text(&mut c, [0., 100.], &full[..len], true, caret);
                for v in c.vertices {
                    let x = (1. + v.pos[0]) * c.w * 0.5;
                    let y = (1. - v.pos[1]) * c.h * 0.5;
                    assert!(
                        (244. ..556.).contains(&x) && (110. ..152.).contains(&y),
                        "{len} {caret:?} {x} {y}"
                    );
                }
            }
        }
    }

    #[test]
    fn endpoint_edits_survive_validation_and_change_only_network_options() -> Result<()> {
        use KeyCode::*;
        let opts = setup();
        let mut form = Network::new(&opts);
        assert_eq!(form.key(Escape), Some(Input::Back));
        assert_eq!(form.key(NumpadEnter), Some(Input::Start));
        press(
            &mut form,
            &[
                ArrowRight,
                Tab,
                Digit1,
                Numpad0,
                Period,
                Digit0,
                NumpadDecimal,
                Digit0,
                NumpadComma,
                Digit4,
                Digit2,
            ],
        );
        assert_eq!(form.config.address, "10.0.0.42");
        press(
            &mut form,
            &[ArrowDown, Delete, Digit9, Digit9, Digit9, Digit9, Digit9],
        );
        assert_eq!(form.key(Period), None);
        assert!(form.options(&opts).is_err());
        assert_eq!(form.config.port, "99999");
        press(
            &mut form,
            &[
                Delete, Digit2, Numpad5, Numpad2, Numpad0, ArrowLeft, Backspace, Digit1, ArrowRight,
            ],
        );
        assert_eq!(form.config.port, "2510");
        press(&mut form, &[Tab, ArrowRight, Tab, ArrowLeft, Tab, Space]);
        let game = form.options(&opts)?;
        assert!(matches!(game.mode, Mode::Join(ref s) if s == "10.0.0.42:2510"));
        assert_eq!((game.host_slot, game.slot), (Some(1), Some(15)));
        assert!(game.auto && game.fog);
        assert_eq!((game.seed, game.teams), (opts.seed, opts.teams));
        Ok(())
    }

    #[test]
    fn bot_roster_fits_above_match_settings_and_host_skips_reserved_slots() -> Result<()> {
        let mut opts = setup();
        opts.bots = (2..16).collect();
        opts.autosave = Some("next.state".into());
        let mut form = Network::new(&opts);
        press(
            &mut form,
            &[KeyCode::ArrowUp, KeyCode::ArrowUp, KeyCode::ArrowLeft],
        );
        assert_eq!(form.options(&opts)?.host_slot, Some(1));
        for teams in [opts.teams.clone(), None] {
            opts.teams = teams;
            let mut c = Canvas::new(1200, 740);
            form.draw(&mut c, &opts, u64::MAX, 0, None, None);
            let mut expected = Canvas::new(1200, 740);
            let label = "HOST BOTS   P2 P3 P4 P5 P6 P7 P8 P9 P10 P11 P12 P13 P14 P15";
            expected.text(350., 42., label, 640. / (9. * label.len() as f32), GOLD);
            assert!(c.vertices.windows(expected.vertices.len()).any(|row| {
                row.iter()
                    .zip(&expected.vertices)
                    .all(|(a, b)| a.pos == b.pos && a.color == b.color)
            }));
            assert!(
                c.vertices
                    .iter()
                    .all(|v| v.pos.iter().all(|p| p.abs() <= 1.001))
            );
        }
        Ok(())
    }

    #[test]
    fn long_mission_and_land_names_fit_the_full_team_summary() {
        let mut opts = setup();
        opts.turns = Some(u32::MAX);
        let id = moon2510::session::terrain_id(&moon2510::land::Land::arena());
        for map in [
            Map::Mission(
                "Games/Maps.wd".into(),
                "Levels/Śnieżna przełęcz 123456789012345".into(),
            ),
            Map::Loose("Worlds/東京 valley with a very long file name.lnd".into()),
        ] {
            opts.map = map;
            let mut c = Canvas::new(1200, 740);
            summary(&mut c, &opts, id, 0., 0.);
            assert!(!c.vertices.is_empty());
            assert!(c.vertices.iter().all(|v| {
                let x = (v.pos[0] + 1.) * c.w * 0.5;
                let y = (1. - v.pos[1]) * c.h * 0.5;
                (-0.001..=430.001).contains(&x) && (-0.001..=427.001).contains(&y)
            }));
        }
    }

    #[test]
    fn shared_factory_fits_above_all_sixteen_team_slots() {
        let mut opts = setup();
        opts.builders = true;
        opts.map = Map::Mission("Maps.wd".into(), "Wide".into());
        opts.factory_design = Some(["EDUOH1".into(), "EDWCH1".into()]);
        let mut c = Canvas::new(1200, 740);
        summary(&mut c, &opts, 7, 0., 0.);
        let visible = |x, y, label: &str, size| {
            let mut expected = Canvas::new(1200, 740);
            expected.text(x, y, label, size, PAPER);
            c.vertices.windows(expected.vertices.len()).any(|row| {
                row.iter()
                    .zip(&expected.vertices)
                    .all(|(a, b)| a.pos == b.pos && a.color == b.color)
            })
        };
        let label = "All factories   EDUOH1 + EDWCH1";
        assert!(visible(18., 242., label, 394. / (9. * label.len() as f32)));
        assert!(visible(370., 391., "T15", 1.32));
        assert!(c.vertices.iter().all(|v| {
            let x = (v.pos[0] + 1.) * c.w * 0.5;
            let y = (1. - v.pos[1]) * c.h * 0.5;
            (-0.001..=430.001).contains(&x) && (-0.001..=427.001).contains(&y)
        }));
    }

    #[test]
    fn split_factory_identifies_high_custom_slots_with_or_without_teams() {
        let mut opts = setup();
        opts.builders = true;
        opts.map = Map::Mission("Maps.wd".into(), "Wide".into());
        opts.factory_design = Some(["EDUOH1".into(), "EDWCH1".into()]);
        opts.factory_slots = 0x8001;
        for teams in [opts.teams.clone(), None] {
            opts.teams = teams;
            let mut c = Canvas::new(1200, 740);
            summary(&mut c, &opts, 7, 0., 0.);
            for slot in 0..16 {
                let left = 18. + (slot % 4) as f32 * 100.;
                let top = 297. + (slot / 4) as f32 * 29.;
                let color = if matches!(slot, 0 | 15) { GOLD } else { ACTIVE };
                let mut tile = Canvas::new(1200, 740);
                tile.rect(left, top, 94., 24., color);
                assert!(
                    c.vertices.windows(tile.vertices.len()).any(|row| {
                        row.iter()
                            .zip(&tile.vertices)
                            .all(|(a, b)| a.pos == b.pos && a.color == b.color)
                    }),
                    "slot {slot}"
                );
            }
        }
    }

    #[test]
    fn recovery_preview_shows_file_source_turn_budget_and_autosave() {
        restored_preview(true);
    }

    #[test]
    fn load_preview_shows_saved_tick_instead_of_default_seed() {
        restored_preview(false);
    }

    fn restored_preview(recovery: bool) {
        let mut opts = setup();
        opts.map = Map::Mission("Maps.wd".into(), "Two Hills".into());
        opts.recover = recovery.then(|| "last.state".into());
        opts.load = (!recovery).then(|| "game.sav".into());
        opts.autosave = Some("next.state".into());
        opts.turns = Some(75);
        opts.seed = None;
        let form = Network::new(&opts);
        assert_eq!(form.key(KeyCode::Escape), Some(Input::Back));
        let mut c = Canvas::new(1200, 740);
        form.draw(&mut c, &opts, 0xabc123, 125, None, None);
        let label = |x, y, text: &str, size, color| {
            let mut expected = Canvas::new(1200, 740);
            expected.text(x, y, text, size, color);
            c.vertices.windows(expected.vertices.len()).any(|row| {
                row.iter()
                    .zip(&expected.vertices)
                    .all(|(a, b)| a.pos == b.pos && a.color == b.color)
            })
        };
        if recovery {
            assert!(label(40., 78., "NETWORK RECOVERY", 1.5, CYAN));
            assert!(label(300., 78., "LOCAL TICK 125", 1.4, PAPER));
        } else {
            assert!(label(40., 78., "NETWORK MATCH", 1.5, CYAN));
            assert!(label(300., 78., "SAVED TICK 125", 1.4, PAPER));
        }
        assert!(label(730., 78., "ROTATING AUTOSAVE ON", 1.5, GOLD));
        let map = map_label(&opts);
        assert!(label(
            1141. - 9. * 1.54 * map.chars().count() as f32,
            162.,
            &map,
            1.54,
            PAPER
        ));
        assert!(label(748., 196., "Terrain ID", 1.5, MUTED));
        assert!(label(
            1141. - 9. * 1.54 * 16.,
            196.,
            "0000000000abc123",
            1.54,
            PAPER
        ));
        assert!(!label(748., 298., "Seed", 1.5, MUTED));
        assert!(label(
            748.,
            298.,
            if recovery { "Recovery" } else { "Source" },
            1.5,
            MUTED
        ));
        assert!(label(
            1141. - 9. * 1.54 * 9.,
            298.,
            if recovery { "From file" } else { "From save" },
            1.54,
            PAPER
        ));
        assert!(label(1141. - 9. * 1.54 * 2., 332., "75", 1.54, PAPER));
        assert!(label(
            66.5,
            661.,
            if recovery { "ESC  EXIT" } else { "ESC  BACK" },
            2.,
            PAPER
        ));
        for (w, h) in [(800, 1200), (3100, 1350)] {
            let mut c = Canvas::new(w, h);
            form.draw(&mut c, &opts, u64::MAX, u64::MAX, None, None);
            assert!(
                c.vertices
                    .iter()
                    .all(|v| v.pos.iter().all(|p| p.abs() <= 1.001))
            );
        }
    }

    #[test]
    fn host_slot_is_mirrored_and_clicks_follow_the_centered_form() {
        let opts = setup();
        let mut form = Network::new(&opts);
        press(
            &mut form,
            &[KeyCode::ArrowUp, KeyCode::ArrowUp, KeyCode::ArrowLeft],
        );
        assert_eq!(form.config.host_slot, 15);
        assert_eq!(form.key(KeyCode::Tab), Some(Input::Focus(CONTROL)));
        for (w, h) in [(1200, 740), (800, 1200), (3100, 1350)] {
            let mut c = Canvas::new(w, h);
            form.draw(&mut c, &opts, u64::MAX, 0, None, Some(&"x".repeat(200)));
            assert!(
                c.vertices
                    .iter()
                    .all(|v| v.pos.iter().all(|p| p.abs() <= 1.001))
            );
            let click = |x, y| {
                form.click(
                    &c,
                    [
                        (x + (c.w - 1200.) / 2.) * c.scale,
                        (y + (c.h - 740.) / 2.) * c.scale,
                    ],
                )
            };
            assert_eq!(click(800., 670.), Some(Input::Start));
            assert_eq!(click(60., 670.), Some(Input::Back));
            assert_eq!(
                click(245., row(HOST)[1] + 15.),
                Some(Input::Change(HOST, false))
            );
            assert_eq!(click(245., row(GUEST)[1] + 15.), None);
            assert_eq!(
                click(640., row(ADDRESS)[1] + 15.),
                Some(Input::Clear(ADDRESS))
            );
            assert_eq!(click(315., row(PORT)[1] + 15.), Some(Input::Focus(PORT)));
        }
    }
}
