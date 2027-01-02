//! Configure a skirmish before creating its recording or opening the match.
#[cfg(test)]
mod bot_tests;
#[cfg(test)]
mod builder_tests;
mod catalog;
mod design;
mod fetch;
#[cfg(test)]
mod fetch_installed;
#[cfg(test)]
mod fetch_tests;
#[cfg(test)]
#[path = "../../../tests/support/skirmish_maps.rs"]
mod map_archives;
#[cfg(test)]
mod map_tests;
mod maps;
mod network;
use crate::{Progress, Start};
use catalog::{Catalog, map_label};
use moon2510::session::terrain_id;
mod preview;
mod products;
mod products_view;
mod rules;
mod saved;
mod seats;
mod showroom;
mod sort;
#[cfg(test)]
mod team_tests;
mod teams;
use super::{ActiveEventLoop, ControlFlow, Window, waiting::Waiting};
use crate::{Land, Objective, Player, Recovery, checkpoint};
use network::Network;
use std::sync::Arc;

use super::{
    ACTIVE, CYAN, Canvas, GOLD, INK, KeyCode, MUTED, Map, Mode, Options, PANEL, PAPER, Picker,
};
use crate::display::interface;
use crate::{Prepared, Result};
use moon2510::session::Session;

#[derive(Clone, Copy, Debug, PartialEq)]
pub(super) enum Action {
    Maps(maps::Input),
    Alternative,
    Funds,
    Seats(seats::Input),
    Rules,
    Products(maps::Input),
    SortProducts(sort::Column),
    Focus(bool),
    Change(usize, bool),
    Design,
    FactorySlot(u8),
    Start,
    Network,
    Team(teams::Edit),
    Edit(network::Input),
    Cancel,
    Quit,
}

const ISOLATED: &str = "Draw at start. Change map, teams or player count.";
const NO_LAND_ROUTE: &str = "No land route. Try changing player count or teams.";
const LABELS: [&str; 6] = ["Map", "Players", "Teams", "Fog of war", "Control", "Seed"];
const FIND_MAP: [f32; 4] = [472., 552., 218., 36.];
const RULES_BUTTON: [f32; 4] = [50., 56., 166., 33.];
const FUNDS_BUTTON: [f32; 4] = [476., 56., 206., 33.];
const SEATS_BUTTON: [f32; 4] = [53., 411., 174., 48.];
const START: [f32; 4] = [742., 637., 418., 64.];
const NETWORK: [f32; 4] = [280., 637., 410., 64.];
const BACK: [f32; 4] = [40., 637., 215., 64.];

fn row(i: usize) -> [f32; 4] {
    [40., 112. + 73. * i as f32, 650., 62.]
}

fn page_heading(c: &mut Canvas, [x, y]: [f32; 2], width: f32, title: &str, keys: &str) {
    interface::frame(c, 35, 0, [x + 40., y + 16., width, 80.]);
    interface::heading(c, [x + 49., y + 23., width - 18., 36.], title, GOLD);
    interface::label(c, [x + 49., y + 60., width - 18., 26.], keys, PAPER);
}

pub(super) struct Setup {
    opts: Options,
    seats: Option<seats::List>,
    clipboard: Option<arboard::Clipboard>,
    game: Session,
    placement_advice: Option<&'static str>,
    catalog: Catalog,
    designs: Vec<[String; 2]>,
    terrain: u64,
    focus: usize,
    error: Option<String>,
    network: Option<Network>,
    draft: Option<teams::Draft>,
    maps: Option<maps::MapPicker>,
    products: Option<maps::List<products::Product>>,
    product_order: sort::Order,
    product_models: Option<Arc<crate::display::models::Models>>,
    waiting: Option<Waiting>,
    fetch: Option<fetch::Query>,
    // A rolling checkpoint may change while editing the address or retrying.
    // Every launch from this screen uses exactly the data we inspected.
    recovery: Option<Arc<[u8]>>,
}

impl Setup {
    // The desktop check uses the normal form, preview and admission code.
    // Select an ephemeral loopback listener without reserving a port or
    // permitting port zero on user-entered invitations.
    pub(super) fn check_host(&mut self) -> Result<()> {
        let mut opts = self
            .network
            .as_ref()
            .ok_or("missing host form")?
            .options(&self.opts)?;
        if !matches!(opts.mode, Mode::Host(_)) || opts.players.unwrap_or(2) != 2 {
            return Err("expected a two-player host".into());
        }
        opts.mode = Mode::Host("127.0.0.1:0".into());
        self.waiting = Some(Waiting::from_setup(opts, self.launch_data()?));
        Ok(())
    }

    pub(super) fn check_guest(&mut self, address: &str) -> Result<()> {
        let endpoint = address.parse::<std::net::SocketAddrV4>()?;
        if !endpoint.ip().is_loopback() || endpoint.port() == 0 {
            return Err("expected a bound loopback listener".into());
        }
        self.network
            .as_mut()
            .ok_or("missing guest form")?
            .paste(address)
    }

    pub(super) fn check_progress(&self) -> Result<(Option<&str>, bool)> {
        if let Some(error) = self
            .error
            .as_deref()
            .or_else(|| self.waiting.as_ref()?.failure())
        {
            return Err(error.to_owned().into());
        }
        Ok((
            self.waiting.as_ref().and_then(Waiting::invite),
            self.fetch.is_some(),
        ))
    }

    fn refresh_failed_guest(&self) -> bool {
        self.waiting.as_ref().is_some_and(|w| w.failure().is_some())
            && self
                .network
                .as_ref()
                .is_some_and(|form| form.query_address().is_ok())
    }

    pub(super) fn returned(&mut self) {
        // Keep the picker's frozen opening and form. A completed Waiting
        // has already handed off its game and cannot admit another one.
        self.waiting = None;
        self.fetch = None;
        self.error = self
            .network
            .as_mut()
            .and_then(Network::returned)
            .map(str::to_owned);
    }

    pub(super) fn reopen_recovery(&mut self, export: crate::display::rescue::Export) {
        match self.recovery_preview(export) {
            Ok(mut next) => {
                next.network = self
                    .network
                    .take()
                    .map(|network| network.into_recovery(&next.opts));
                *self = next;
            }
            Err(error) => {
                self.returned();
                self.error = Some(format!("Cannot open recovery setup: {error}"));
            }
        }
    }

    fn recovery_preview(&self, export: crate::display::rescue::Export) -> Result<Self> {
        let previous = self
            .network
            .as_ref()
            .ok_or("Missing network form")?
            .options(&self.opts)?;
        // Keep the map and controller preferences. Do not inherit an old
        // load file, output filenames, bot preview or pending commands.
        let mut opts = crate::options::parse("skirmish".into(), std::iter::empty())?;
        opts.map = self.opts.map.clone();
        opts.builders = self.opts.builders;
        opts.bots = previous.bots;
        opts.turns = previous.turns;
        opts.yaw = previous.yaw;
        opts.recover = Some(export.name.into());
        let game = Recovery::decode(self.game.world().land().clone(), &export.bytes)?.into_latest();
        Self::from_checkpoint(opts, game, Some(export.bytes.into()))
    }

    pub(super) fn new(mut opts: Options) -> Result<Self> {
        let input = checkpoint::Input::for_match(&mut opts, &crate::Progress::default())?;
        if let Some(input) = input {
            let land = if opts.builders && matches!(opts.map, Map::Flat) {
                Land::basin()
            } else {
                crate::terrain(opts.map.clone())?.0
            };
            let (game, recovery) = match input {
                checkpoint::Input::Recovery(bytes) => (
                    Recovery::decode(land, &bytes)?.into_latest(),
                    Some(bytes.into()),
                ),
                checkpoint::Input::Save(bytes) => (Session::restore(land, &bytes)?, None),
                checkpoint::Input::Recording(_) => {
                    return Err("A replay cannot enter network setup".into());
                }
            };
            return Self::from_checkpoint(opts, game, recovery);
        }
        let mut catalog = Catalog::open(&mut opts)?;
        opts.players.get_or_insert(2);
        opts.seed.get_or_insert(2510);
        let game = catalog.preview(&mut opts, None)?;
        if game.world().factory_design().is_none() {
            opts.factory_design = None;
        }
        opts.factory_slots = game.world().factory_slots();
        Ok(Self {
            designs: design::choices(&opts)?,
            terrain: terrain_id(game.world().land()),
            placement_advice: Self::placement_advice(&opts, &game),
            game,
            catalog,
            opts,
            focus: 0,
            error: None,
            seats: None,
            clipboard: None,
            draft: None,
            maps: None,
            products: None,
            product_order: sort::Order::default(),
            product_models: None,
            network: None,
            recovery: None,
            waiting: None,
            fetch: None,
        })
    }

    pub(super) fn from_checkpoint(
        mut opts: Options,
        game: Session,
        recovery: Option<Arc<[u8]>>,
    ) -> Result<Self> {
        let count = game.next_sequences().len() as u8;
        if count < 2
            || game.objective() != Objective::None
            || opts.builders != game.world().builder_skirmish()
        {
            return Err("Expected a matching skirmish checkpoint".into());
        }
        crate::validate_builder_checkpoint(&opts.map, &game)?;
        opts.players = Some(count);
        opts.teams = (0..count)
            .map(|slot| game.world().team(Player(slot)))
            .collect();
        opts.fog = game.world().fog_enabled();
        Ok(Self {
            seats: None,
            clipboard: None,
            draft: None,
            maps: None,
            products: None,
            product_order: sort::Order::default(),
            product_models: None,
            network: recovery.as_ref().map(|_| Network::new(&opts)),
            catalog: Catalog::default(),
            designs: Vec::new(),
            terrain: terrain_id(game.world().land()),
            placement_advice: None,
            opts,
            game,
            focus: 0,
            error: None,
            waiting: None,
            fetch: None,
            recovery,
        })
    }

    #[cfg(test)]
    pub(super) fn into_waiting(self) -> Option<Waiting> {
        self.waiting
    }

    pub(super) fn preview_save(&self) -> Vec<u8> {
        self.game.save()
    }

    fn external(&self) -> bool {
        matches!(self.opts.map, Map::Mission(..) | Map::Loose(_))
    }

    fn launch_data(&self) -> Result<Option<Start>> {
        if self.recovery.is_some() || self.opts.load.is_some() {
            let land = if self.external() {
                crate::terrain(self.opts.map.clone())?.0
            } else {
                self.game.world().land().clone()
            };
            if terrain_id(&land) != self.terrain {
                return Err("Terrain changed since checkpoint preview".into());
            }
            crate::validate_builder_checkpoint(&self.opts.map, &self.game)?;
            return Ok(Some(if let Some(bytes) = &self.recovery {
                Start::Recover(Box::new(Recovery::decode(land, bytes)?))
            } else {
                Start::new(Session::restore(land, &self.game.save())?)
            }));
        }
        if !self.external() {
            return Ok(None);
        }
        // Check placement and installed builder recipes as well as terrain.
        let current = Self::preview(&self.opts)?;
        if current.save() != self.game.save() {
            return Err("Map changed since preview. Check the selected terrain.".into());
        }
        Ok(Some(Start::new(current)))
    }

    fn preview(opts: &Options) -> Result<Session> {
        // Use the exact match initializer, including placement, teams and fog.
        // Opening the preview must never create files or start a connection.
        let mut local = opts.clone();
        local.record = None;
        local.autosave = None;
        Ok(crate::prepare(local)?.state.game)
    }

    // Cache the terrain flood with the accepted opening. Aircraft can still
    // enter hostile fire, so this must never prevent a launch.
    fn placement_advice(opts: &Options, game: &Session) -> Option<&'static str> {
        (opts.placements.is_some() && !game.finished() && game.world().separated_placement_bases())
            .then_some(NO_LAND_ROUTE)
    }

    fn can_find_map(&self) -> bool {
        (self.game.finished() || self.placement_advice.is_some())
            && !self.opts.builders
            && self.opts.load.is_none()
            && self.recovery.is_none()
            && self.catalog.browsing
            && self.catalog.can_cycle(self.opts.players.unwrap_or(2))
    }

    fn find_map(&mut self) -> Result<()> {
        if self.can_find_map() {
            let game = self.catalog.alternative(&mut self.opts)?;
            self.terrain = terrain_id(game.world().land());
            self.replace_preview(game);
            self.focus = 0;
        }
        Ok(())
    }

    fn replace_preview(&mut self, game: Session) {
        self.placement_advice = Self::placement_advice(&self.opts, &game);
        self.game = game;
    }

    fn edit_teams(&mut self, action: teams::Edit) -> Result<()> {
        use teams::Edit;
        match action {
            Edit::Cancel => self.draft = None,
            Edit::Accept => {
                let Some(draft) = &self.draft else {
                    return Ok(());
                };
                if draft.ids.iter().all(|&id| id == draft.ids[0]) {
                    return Err("Assign players to at least two teams.".into());
                }
                let mut opts = self.opts.clone();
                opts.teams = Some(draft.ids.clone());
                let current = Self::preview(&opts)?;
                if terrain_id(current.world().land()) != self.terrain {
                    return Err("Terrain changed. Reopen setup.".into());
                }
                self.opts = opts;
                self.replace_preview(current);
                self.draft = None;
                self.focus = 2;
            }
            _ => {
                let draft = self.draft.get_or_insert_with(|| teams::Draft {
                    ids: self
                        .opts
                        .teams
                        .clone()
                        .unwrap_or_else(|| sides(self.opts.players.unwrap_or(2))),
                    slot: 0,
                });
                draft.update(action);
            }
        }
        Ok(())
    }

    fn network_action(&self, input: network::Input) -> Action {
        if self.recovery.is_some() && input == network::Input::Back {
            Action::Quit
        } else {
            Action::Edit(input)
        }
    }

    fn local_seats(&self) -> bool {
        self.opts.load.is_none() && self.recovery.is_none() && self.start_action() == Action::Start
    }

    fn set_seat(&mut self, slot: Option<u8>) -> Result<()> {
        if !self.local_seats() {
            return Err("Choose a seat in network setup".into());
        }
        if slot.is_some_and(|id| !self.game.world().players().any(|p| p == Player(id))) {
            return Err("Player unavailable".into());
        }
        self.opts.mode = if slot.is_some() {
            Mode::Play
        } else {
            Mode::Demo
        };
        self.opts.host_slot = slot.filter(|&id| id != 0);
        Ok(())
    }

    fn network_clipboard(&mut self, copy: bool) -> Result<()> {
        if self.fetch.is_some() || !copy && self.waiting.is_some() {
            return Err("Address unavailable during connection".into());
        }
        let form = self.network.as_mut().ok_or("Open network setup first")?;
        if self.clipboard.is_none() {
            self.clipboard = Some(arboard::Clipboard::new()?);
        }
        let clipboard = self.clipboard.as_mut().ok_or("Clipboard unavailable")?;
        if copy {
            let address = match &self.waiting {
                Some(waiting) => waiting.invite().ok_or("No open guest slots")?.to_owned(),
                None => form.invite()?,
            };
            clipboard.set_text(address)?;
        } else {
            let text = clipboard
                .get_text()
                .map_err(|_| "Paste an address and port")?;
            form.paste(&text)?;
        }
        Ok(())
    }

    fn start_action(&self) -> Action {
        if self.opts.autosave.is_some() || !self.opts.bots.is_empty() {
            Action::Network
        } else {
            Action::Start
        }
    }

    fn value(&self, index: usize) -> String {
        let opts = &self.opts;
        match index {
            0 => map_label(opts),
            1 => self.game.next_sequences().len().to_string(),
            2 => match &opts.teams {
                None => "Free for all".into(),
                Some(ids) if alternating(ids) => "Two sides".into(),
                Some(_) => "Custom".into(),
            },
            3 if opts.fog => "On".into(),
            3 => "Off".into(),
            4 if matches!(opts.mode, Mode::Demo) => "Watch bots".into(),
            4 => format!("Play as P{}", opts.host_slot.unwrap_or(0)),
            _ => opts.seed.unwrap_or(2510).to_string(),
        }
    }

    fn change(&mut self, index: usize, next: bool) -> Result<()> {
        let mut opts = self.opts.clone();
        let count = opts.players.unwrap_or(2);
        let mut selection = None;
        match index {
            0 if self.external() => {
                if !self.catalog.can_cycle(count) {
                    return Ok(());
                }
                selection = Some(next);
            }
            0 => {
                opts.builders = !opts.builders;
                opts.factory_design = None;
                opts.factory_slots = 0;
                opts.map = if opts.builders { Map::Flat } else { Map::Arena };
                if opts.builders && count > 4 {
                    resize(&mut opts, 4);
                }
            }
            1 => {
                // Only the built-in Basin has four fixed construction sites.
                // Installed maps test the requested roster in the preview.
                let max = if opts.builders && !self.external() {
                    4
                } else {
                    self.catalog.capacity()
                };
                let n = if next {
                    if count == max { 2 } else { count + 1 }
                } else if count == 2 {
                    max
                } else {
                    count - 1
                };
                resize(&mut opts, n);
            }
            2 => {
                opts.teams = if opts.teams.is_some() {
                    None
                } else {
                    Some(sides(count))
                };
            }
            3 => opts.fog = !opts.fog,
            4 => {
                opts.mode = if matches!(opts.mode, Mode::Demo) {
                    Mode::Play
                } else {
                    Mode::Demo
                }
            }
            _ => {
                let seed = opts.seed.unwrap_or(2510);
                opts.seed = Some(if next {
                    seed.wrapping_add(1)
                } else {
                    seed.wrapping_sub(1)
                });
            }
        }
        let game = if selection.is_some() {
            self.catalog.preview(&mut opts, selection)?
        } else {
            match Self::preview(&opts) {
                Err(error)
                    if index == 1
                        && opts.builders
                        && self.external()
                        && error
                            .downcast_ref::<std::io::Error>()
                            .is_some_and(|e| e.kind() == std::io::ErrorKind::Unsupported) =>
                {
                    let n = opts.players.unwrap_or(2);
                    return Err(
                        format!("No room for {n} builders. Try fewer or another map.").into(),
                    );
                }
                result => result?,
            }
        };
        self.terrain = terrain_id(game.world().land());
        self.opts = opts;
        self.replace_preview(game);
        Ok(())
    }
}

fn sides(n: u8) -> Vec<u8> {
    (0..n).map(|slot| slot % 2).collect()
}

fn alternating(ids: &[u8]) -> bool {
    ids.iter()
        .enumerate()
        .all(|(i, &id)| usize::from(id) == i % 2)
}

fn resize(opts: &mut Options, count: u8) {
    opts.players = Some(count);
    if opts.host_slot.is_some_and(|slot| slot >= count) {
        opts.host_slot = None;
    }
    // A seat may disappear, or a partial assignment may now cover everyone.
    if opts.factory_slots >= design::roster_mask(count) {
        opts.factory_slots = 0;
    }
    if opts.teams.is_some() {
        opts.teams = Some(sides(count));
    }
}

impl Picker for Setup {
    fn model(&self) -> Option<&Arc<crate::display::models::Models>> {
        self.product_models.as_ref()
    }

    type Input = Action;
    const QUIT: Action = Action::Quit;

    fn scroll(&self, rows: isize) -> Option<Action> {
        if self.network.is_some()
            || self.fetch.is_some()
            || self.waiting.is_some()
            || self.seats.is_some()
            || self.draft.is_some()
        {
            return None;
        }
        let input = maps::Input::Scroll(rows);
        if self.maps.is_some() {
            Some(Action::Maps(input))
        } else if self.products.is_some() {
            Some(Action::Products(input))
        } else {
            None
        }
    }

    fn clipboard(&self, key: KeyCode) -> Option<Action> {
        if let Some(waiting) = &self.waiting {
            return (key == KeyCode::KeyC && waiting.invite().is_some())
                .then_some(Action::Edit(network::Input::Copy));
        }
        if self.fetch.is_some() {
            return None;
        }
        self.network.as_ref()?.clipboard(key).map(Action::Edit)
    }
    fn key(&self, key: KeyCode) -> Option<Action> {
        if self.seats.is_some() {
            return self.seats_key(key).map(Action::Seats);
        }
        if self.fetch.is_some() {
            return (key == KeyCode::Escape).then_some(Action::Cancel);
        }
        if let Some(waiting) = &self.waiting {
            if key == KeyCode::KeyF && self.refresh_failed_guest() {
                return Some(Action::Edit(network::Input::Fetch));
            }
            return waiting.key(key).map(|()| Action::Cancel);
        }
        if let Some(network) = &self.network {
            return network.key(key).map(|input| self.network_action(input));
        }
        if self.opts.load.is_some() {
            return self.saved_key(key);
        }
        if self.draft.is_some() {
            return teams::key(key).map(Action::Team);
        }
        if self.maps.is_some() {
            return maps::key(key).map(Action::Maps);
        }
        if self.products.is_some() {
            return match key {
                KeyCode::KeyS => Some(Action::SortProducts(self.product_order.next())),
                KeyCode::KeyR => Some(Action::SortProducts(self.product_order.column())),
                KeyCode::Digit0 | KeyCode::Numpad0 => {
                    Some(Action::SortProducts(sort::Column::Number))
                }
                KeyCode::KeyL => Some(Action::Products(maps::Input::Cancel)),
                KeyCode::KeyM => None,
                _ => maps::key(key).map(Action::Products),
            };
        }
        if let Some(slot) = self.design_key(key) {
            return Some(Action::FactorySlot(slot));
        }
        Some(match key {
            KeyCode::KeyR if self.can_find_map() => Action::Alternative,
            KeyCode::KeyP if self.local_seats() => Action::Seats(seats::Input::Open),
            KeyCode::KeyB if self.rules_label().is_some() => Action::Rules,
            KeyCode::KeyC if self.funds().is_some() => Action::Funds,
            KeyCode::KeyM if self.catalog.can_cycle(self.opts.players.unwrap_or(2)) => {
                Action::Maps(maps::Input::Open)
            }
            KeyCode::KeyL if !self.designs.is_empty() => Action::Products(maps::Input::Open),
            KeyCode::KeyD if !self.designs.is_empty() => Action::Design,
            KeyCode::KeyT => Action::Team(teams::Edit::Player(0)),
            KeyCode::KeyN => Action::Network,
            KeyCode::Escape => Action::Quit,
            KeyCode::Enter | KeyCode::NumpadEnter => self.start_action(),
            KeyCode::ArrowUp => Action::Focus(false),
            KeyCode::ArrowDown | KeyCode::Tab => Action::Focus(true),
            KeyCode::ArrowLeft => Action::Change(self.focus, false),
            KeyCode::ArrowRight | KeyCode::Space => Action::Change(self.focus, true),
            _ => return None,
        })
    }

    fn hover(&mut self, c: &Canvas, cursor: [f32; 2]) {
        if self.maps.is_some()
            && let Some(Action::Maps(maps::Input::Select(index))) = self.click(c, cursor)
            && let Some(picker) = &mut self.maps
            && picker.highlight(index, &self.catalog)
        {
            self.error = None;
        }
    }

    fn click(&self, c: &Canvas, [x, y]: [f32; 2]) -> Option<Action> {
        if self.seats.is_some() {
            return self.seats_click(c, [x, y]).map(Action::Seats);
        }
        if self.fetch.is_some() {
            return (self.network.as_ref()?.click(c, [x, y]) == Some(network::Input::Back))
                .then_some(Action::Cancel);
        }
        if let Some(waiting) = &self.waiting {
            if waiting.copy_hit(c, [x, y]) {
                return Some(Action::Edit(network::Input::Copy));
            }
            if self.refresh_failed_guest() && waiting.refresh_hit(c, [x, y]) {
                return Some(Action::Edit(network::Input::Fetch));
            }
            return waiting.click(c, [x, y]).map(|()| Action::Cancel);
        }
        if let Some(network) = &self.network {
            return network
                .click(c, [x, y])
                .map(|input| self.network_action(input));
        }
        let x = x / c.scale - (c.w - 1200.) * 0.5;
        let y = y / c.scale - (c.h - 740.) * 0.5;
        if let Some(list) = &self.maps {
            return list.click([x, y]).map(Action::Maps);
        }
        if let Some(list) = &self.products {
            if self.product_models.is_some()
                && let Some(index) = showroom::click(list, [x, y])
            {
                return Some(Action::Products(maps::Input::Select(index)));
            }
            return sort::Order::click([x, y])
                .map(Action::SortProducts)
                .or_else(|| list.click([x, y]).map(Action::Products));
        }
        let hit = |[l, t, w, h]: [f32; 4]| (l..l + w).contains(&x) && (t..t + h).contains(&y);
        if self.opts.load.is_none()
            && let Some(slot) = preview::hit(self.game.next_sequences().len(), [x, y])
        {
            return Some(Action::Team(teams::Edit::Player(slot)));
        }
        if self.draft.is_some() {
            return teams::click([x, y]).map(Action::Team);
        }
        if self.can_find_map() && hit(FIND_MAP) {
            return Some(Action::Alternative);
        }
        if self.rules_label().is_some() && hit(RULES_BUTTON) {
            return Some(Action::Rules);
        }
        if self.funds().is_some() && hit(FUNDS_BUTTON) {
            return Some(Action::Funds);
        }
        if self.local_seats() && hit(SEATS_BUTTON) {
            return Some(Action::Seats(seats::Input::Open));
        }
        let count = self.design_slots();
        if let Some(slot) = (0..count).find(|&s| hit(design::slot_button(count, s))) {
            return Some(Action::FactorySlot(slot));
        }
        if !self.designs.is_empty() && hit(design::OPEN) {
            return Some(Action::Products(maps::Input::Open));
        }
        if !self.designs.is_empty() && hit(self.design_button()) {
            return Some(Action::Design);
        }
        if hit(START) {
            return Some(self.start_action());
        }
        if hit(NETWORK) && self.opts.autosave.is_none() && self.opts.bots.is_empty() {
            return Some(Action::Network);
        }
        if hit(BACK) {
            return Some(Action::Quit);
        }
        if self.opts.load.is_some() {
            return (self.start_action() == Action::Start && hit(row(4)))
                .then_some(Action::Change(4, x >= 289.));
        }
        if self.catalog.can_cycle(self.opts.players.unwrap_or(2)) && hit(maps::OPEN) {
            return Some(Action::Maps(maps::Input::Open));
        }
        (0..LABELS.len())
            .find(|&i| hit(row(i)))
            .map(|i| Action::Change(i, !(235. ..289.).contains(&x)))
    }

    fn apply(&mut self, action: Action) -> Option<Prepared> {
        let result = match action {
            Action::Rules => {
                self.error = None;
                if let Err(error) = self.cycle_rules() {
                    self.error = Some(error.to_string());
                }
                return None;
            }
            Action::Funds => self.cycle_funds().map(|()| None),
            Action::Seats(input) => self.edit_seats(input).map(|()| None),
            Action::Edit(network::Input::Copy | network::Input::Paste) => {
                let copy = action == Action::Edit(network::Input::Copy);
                self.error = Some(match self.network_clipboard(copy) {
                    Ok(()) if copy => "Address copied".into(),
                    Ok(()) => "Address pasted. Check the guest settings before connecting.".into(),
                    Err(_) if self.waiting.is_some() => "Unable to copy the address".into(),
                    Err(e) => e.to_string(),
                });
                return None;
            }
            Action::Products(input) => {
                if input == maps::Input::Open {
                    self.product_order = sort::Order::default();
                }
                self.edit_products(input).map(|()| None)
            }
            Action::SortProducts(column) => {
                if let Some(list) = &mut self.products {
                    self.product_order.change(list, column);
                }
                return None;
            }
            Action::Maps(input) => self.edit_maps(input).map(|()| None),
            Action::Alternative => self.find_map().map(|()| None),
            Action::Focus(next) => {
                let n = LABELS.len();
                self.focus = (self.focus + if next { 1 } else { n - 1 }) % n;
                return None;
            }
            Action::Change(4, next) if self.opts.load.is_some() => {
                self.change_controller(next);
                Ok(None)
            }
            Action::Change(index, next) => {
                self.focus = index;
                self.change(index, next).map(|()| None)
            }
            Action::Design => self.cycle_design().map(|()| None),
            Action::FactorySlot(slot) => self.toggle_design(slot).map(|()| None),
            Action::Team(edit) => self.edit_teams(edit).map(|()| None),
            Action::Start | Action::Network if self.game.finished() && self.opts.load.is_some() => {
                Err("This saved match has ended.".into())
            }
            // A guest can replace an isolated preview with the host's opening.
            // Recovery agrees on a common checkpoint during admission.
            Action::Start | Action::Edit(network::Input::Start)
                if self.recovery.is_none() && self.game.finished() =>
            {
                Err(ISOLATED.into())
            }
            Action::Network => {
                self.network = Some(Network::new(&self.opts));
                Ok(None)
            }
            Action::Edit(network::Input::SwapHost) => self
                .network
                .as_mut()?
                .swap_host(&mut self.opts)
                .map(|()| None),
            Action::Edit(network::Input::Bots(edit)) => self
                .network
                .as_mut()?
                .edit_bots(&mut self.opts, edit)
                .map(|()| None),
            Action::Edit(network::Input::Back) => {
                self.network = None;
                Ok(None)
            }
            Action::Edit(network::Input::Fetch) => {
                if self.refresh_failed_guest() {
                    // Invalidate the stale seat list even if the new query
                    // fails or the player cancels it before a reply arrives.
                    self.returned();
                }
                self.fetch_settings().map(|()| None)
            }
            Action::Edit(network::Input::Start) => {
                let opts = self.network.as_ref()?.options(&self.opts);
                opts.and_then(|options| {
                    self.waiting = Some(Waiting::from_setup(options, self.launch_data()?));
                    Ok(None)
                })
            }
            Action::Edit(input) => {
                self.network.as_mut()?.apply(input);
                Ok(None)
            }
            Action::Cancel if self.refresh_failed_guest() => {
                self.returned();
                return None;
            }
            Action::Cancel => {
                // Dropping the monitor closes pending admissions. Retain the
                // form so a guest can retry with a different address or slot.
                self.waiting = None;
                self.fetch = None;
                Ok(None)
            }
            Action::Start => self.launch_data().and_then(|data| {
                crate::prepare_observed(self.opts.clone(), None, &Progress::default(), data)
                    .map(Some)
            }),
            Action::Quit => return None,
        };
        match result {
            Ok(game) => {
                self.error = None;
                game
            }
            Err(e) => {
                self.error = Some(e.to_string());
                None
            }
        }
    }

    fn poll(&mut self, window: &Window, events: &ActiveEventLoop) -> Option<Prepared> {
        if let Some(waiting) = &mut self.waiting {
            return waiting.poll(window, events);
        }
        if self.fetch.is_some() {
            let pending = self.poll_fetch();
            if pending {
                events.set_control_flow(ControlFlow::WaitUntil(
                    super::presentation_time() + std::time::Duration::from_millis(30),
                ));
                return None;
            }
            window.request_redraw();
        }
        events.set_control_flow(ControlFlow::Wait);
        None
    }

    fn draw(&self, c: &mut Canvas) {
        if let Some(waiting) = &self.waiting {
            return waiting.draw_in_setup(c, self.refresh_failed_guest(), self.error.as_deref());
        }
        if let Some(network) = &self.network {
            return network.draw(
                c,
                &self.opts,
                self.terrain,
                self.game.world().tick(),
                self.placement_advice,
                if self.fetch.is_some() {
                    Some("Reading host settings...  Esc cancels")
                } else {
                    self.error.as_deref()
                },
            );
        }
        let x = (c.w - 1200.) * 0.5;
        let y = (c.h - 740.) * 0.5;
        interface::backdrop(c);
        if self.seats.is_some() {
            return self.draw_seats(c);
        }
        if self.opts.load.is_some() {
            self.draw_saved(c, x, y);
            return self.draw_actions(c, x, y);
        }
        if let Some(list) = &self.maps {
            return list.draw(
                c,
                [x, y],
                self.opts.players.unwrap_or(2),
                self.opts.builders,
                self.error.as_deref(),
            );
        }
        if let Some(list) = &self.products {
            products_view::draw(
                c,
                [x, y],
                list,
                self.error.as_deref(),
                self.opts.factory_design.as_ref(),
            );
            self.product_order.draw(c, [x, y]);
            if let Some(models) = &self.product_models {
                showroom::draw(c, [x, y], list, models);
            }
            return;
        }
        let draft = self.draft.as_ref().map(|d| (d.ids.as_slice(), d.slot));
        preview::draw(c, &self.game, [x + 730., y + 86.], draft);
        if let Some(draft) = &self.draft {
            return draft.draw(c, [x, y], self.error.as_deref());
        }
        let title = if self.opts.placements.is_some() {
            "PLACEMENT SKIRMISH"
        } else {
            "SKIRMISH"
        };
        let instructions = "UP/DOWN SELECT    < > CHANGE";
        let skinned = c.interface.is_some();
        if skinned {
            // Installed builders share the top of this page with the
            // design picker, which starts at x + 450.
            let width = if self.game.world().factory_terms_for(Player(0)).is_some() {
                398.
            } else {
                650.
            };
            page_heading(
                c,
                [x, y],
                width,
                title,
                if self.rules_label().is_some() {
                    ""
                } else {
                    instructions
                },
            );
            interface::frame(c, 0, 0, [x + 24., y + 100., 682., 522.]);
        } else {
            c.text(x + 40., y + 35., title, 3.4, PAPER);
            c.text(x + 40., y + 78., instructions, 1.5, CYAN);
        }
        if let Some(rules) = self.rules_label() {
            let [l, t, w, h] = RULES_BUTTON;
            let rect = [x + l, y + t, w, h];
            if !skinned {
                c.rect(x + 40., y + 54., 398., 39., INK);
            }
            interface::button(c, rect, [f32::NAN; 2], &format!("B  {rules}"), false);
            interface::label(
                c,
                [x + 224., y + 56., 207., 33.],
                "Up/Down   < > Change",
                PAPER,
            );
        }
        if let Some(credits) = self.funds() {
            let [l, t, w, h] = FUNDS_BUTTON;
            let text = format!("C  {credits} CREDITS");
            interface::button(c, [x + l, y + t, w, h], [f32::NAN; 2], &text, false);
        }
        self.draw_design(c, x, y);
        let can_cycle = self.catalog.can_cycle(self.opts.players.unwrap_or(2));
        for (i, label) in LABELS.into_iter().enumerate() {
            let show_arrows = i != 0 || !self.external() || can_cycle;
            if skinned {
                self.draw_skinned_row(c, [x, y], i, i == 0 && can_cycle, show_arrows);
                continue;
            }
            let [l, t, w, h] = row(i);
            let focus = i == self.focus;
            let highlight = if focus { GOLD } else { CYAN };
            c.rect(x + l, y + t, w, h, if focus { ACTIVE } else { PANEL });
            if focus {
                c.rect(x + l, y + t, 4., h, GOLD);
            }
            if i == 4 && self.local_seats() {
                let [l, t, w, h] = SEATS_BUTTON;
                interface::button(c, [x + l, y + t, w, h], [f32::NAN; 2], "P  PLAYERS", false);
            } else if i == 0 && can_cycle {
                let [left, top, width, height] = maps::OPEN;
                c.rect(x + left, y + top, width, height, INK);
                c.text(x + left + 14., y + top + 17., "M  MAP LIST", 1.5, highlight);
            } else {
                c.text(
                    x + l + 20.,
                    y + t + 23.,
                    label,
                    1.8,
                    if focus { PAPER } else { MUTED },
                );
            }
            if show_arrows {
                for (at, sign) in [(235., "<"), (630., ">")] {
                    c.rect(x + at, y + t + 7., 54., h - 14., INK);
                    c.text(x + at + 17., y + t + 22., sign, 2.2, highlight);
                }
            }
            let value = self.value(i);
            let scale = (320. / (9. * value.len() as f32)).min(2.);
            c.text(
                x + 460. - 4.5 * scale * value.len() as f32,
                y + t + 31. - 4. * scale,
                &value,
                scale,
                PAPER,
            );
        }
        let isolated = self.game.finished();
        let hint = if isolated && self.opts.placements.is_some() {
            "These placed units cannot contest the map."
        } else if isolated && self.opts.bots.is_empty() {
            "Separated by water. Press N, choose Join, then F."
        } else if isolated {
            "Opposing forces are separated by water."
        } else if self.opts.builders && self.external() {
            "Builders start on connected land near ore."
        } else if self.opts.placements.is_some() {
            "Start with the units placed on this map."
        } else if can_cycle {
            "Map arrows skip levels with too few starts."
        } else if matches!(self.opts.map, Map::Loose(_)) {
            "Player starts are generated on this terrain."
        } else if self.external() {
            "Only this map is available for this roster."
        } else if self.opts.builders {
            "Start with a builder. Power a base and train a force."
        } else {
            "Start with a factory, a vehicle and 500 credits."
        };
        let message = |c: &mut Canvas, top, text: &str, color| {
            if skinned {
                interface::label(c, [x + 40., y + top - 7., 650., 25.], text, color);
            } else {
                c.text(x + 40., y + top, text, 1.35, color);
            }
        };
        if self.can_find_map() {
            let warning = if isolated {
                "DRAW AT START"
            } else {
                "NO LAND ROUTE"
            };
            interface::label(c, [x + 40., y + 552., 420., 36.], warning, GOLD);
            let [l, t, w, h] = FIND_MAP;
            let rect = [x + l, y + t, w, h];
            if skinned {
                interface::button(c, rect, [f32::NAN; 2], "R  FIND ANOTHER MAP", false);
            } else {
                c.rect(x + l, y + t, w, h, ACTIVE);
                interface::label(c, rect, "R  FIND ANOTHER MAP", CYAN);
            }
        } else if let Some(advice) = self.placement_advice {
            message(c, 565., advice, GOLD);
        } else {
            message(c, 565., hint, PAPER);
        }
        if let Some(error) = self.error.as_deref().or(isolated.then_some(ISOLATED)) {
            message(c, 596., &error.chars().take(52).collect::<String>(), GOLD);
        } else {
            let note = if self.opts.builders && self.external() {
                format!(
                    "Terrain {:016x}    Up to {} if sites fit",
                    self.terrain,
                    self.catalog.capacity()
                )
            } else if self.opts.placements.is_some() {
                format!(
                    "Terrain {:016x}    {} usable slots",
                    self.terrain,
                    self.catalog.capacity()
                )
            } else if matches!(self.opts.map, Map::Loose(_)) {
                format!("Terrain {:016x}    Up to 16 players", self.terrain)
            } else if self.external() {
                format!(
                    "Terrain {:016x}    {} starts",
                    self.terrain,
                    self.catalog.capacity()
                )
            } else if self
                .opts
                .teams
                .as_ref()
                .is_some_and(|ids| !alternating(ids))
            {
                "Changing player count resets custom teams.".to_owned()
            } else if self.opts.teams.is_some() {
                if self.opts.players == Some(2) {
                    "Increase Players to 3 or more for allies.".to_owned()
                } else {
                    "Allies share sight and can send credits.".to_owned()
                }
            } else {
                "Select Teams for two alternating sides.".to_owned()
            };
            message(c, 596., &note, MUTED);
        }
        self.draw_actions(c, x, y);
    }
}

impl Setup {
    fn draw_skinned_row(
        &self,
        c: &mut Canvas,
        [x, y]: [f32; 2],
        i: usize,
        map_list: bool,
        arrows: bool,
    ) {
        let [l, t, w, h] = row(i);
        let color = if i == self.focus { GOLD } else { PAPER };
        interface::frame(c, 35, 0, [x + l, y + t, w, h]);
        if i == self.focus {
            c.rect(x + l + 5., y + t + 8., 4., h - 16., GOLD);
        }
        let [left, top, width, height] = maps::OPEN;
        if i == 4 && self.local_seats() {
            let [l, t, w, h] = SEATS_BUTTON;
            interface::button(c, [x + l, y + t, w, h], [f32::NAN; 2], "P  PLAYERS", false);
        } else if map_list {
            interface::button(
                c,
                [x + left, y + top, width, height],
                [f32::NAN; 2],
                "M  MAP LIST",
                false,
            );
        } else {
            interface::label(c, [x + left, y + t, width, h], LABELS[i], color);
        }
        if arrows {
            for (at, sign) in [(235., "<"), (630., ">")] {
                let rect = [x + at, y + t + 7., 54., h - 14.];
                interface::button(c, rect, [f32::NAN; 2], sign, false);
            }
        }
        let readout = [x + 295., y + t + 7., 329., h - 14.];
        interface::label(c, readout, &self.value(i), color);
    }

    fn draw_actions(&self, c: &mut Canvas, x: f32, y: f32) {
        let back = if c.from_home {
            "ESC  BACK"
        } else {
            "ESC  EXIT"
        };
        let start = if self.opts.autosave.is_some() || !self.opts.bots.is_empty() {
            "ENTER  NETWORK"
        } else {
            "ENTER  PLAY LOCAL"
        };
        for ([l, t, w, h], label, bg, fg) in [
            (BACK, back, ACTIVE, PAPER),
            (NETWORK, "N  NETWORK", ACTIVE, CYAN),
            (START, start, GOLD, INK),
        ] {
            let rect = [x + l, y + t, w, h];
            let status = if l == NETWORK[0] && !self.opts.bots.is_empty() {
                Some(format!("HOST BOTS   {}", self.opts.bots.len()))
            } else if l == NETWORK[0] && self.opts.autosave.is_some() {
                Some("RECOVERY AUTOSAVE ON".to_owned())
            } else {
                None
            };
            if let Some(text) = status {
                if c.interface.is_some() {
                    interface::frame(c, 35, 0, rect);
                    interface::label(c, rect, &text, PAPER);
                } else {
                    c.text(x + l + 12., y + t + 22., &text, 1.7, CYAN);
                }
            } else if c.interface.is_some() {
                if l == START[0] {
                    interface::frame(c, 3, 8, rect);
                    interface::label(c, rect, label, GOLD);
                } else {
                    interface::button(c, rect, [f32::NAN; 2], label, false);
                }
            } else {
                c.rect(x + l, y + t, w, h, bg);
                c.text(
                    x + l + w * 0.5 - 9. * label.len() as f32,
                    y + t + 24.,
                    label,
                    2.,
                    fg,
                );
            }
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use moon2510::world::Player;
    fn setup(args: &str) -> Setup {
        Setup::new(
            crate::options::parse("skirmish".into(), args.split_whitespace().map(String::from))
                .unwrap(),
        )
        .unwrap()
    }

    pub(super) fn isolated_setup(name: &str) -> Result<(Setup, std::path::PathBuf)> {
        const AREA: usize = 32 * 32;
        let mut bytes = vec![0; 32 + 7 * AREA + 4];
        bytes[0] = 32;
        bytes[4] = 32;
        for y in 0..32 {
            for x in 12..20 {
                bytes[32 + 5 * AREA + 4 + 2 * (y * 32 + x)] = 100;
            }
        }
        let path = std::env::temp_dir().join(format!("island-{name}-{}.lnd", std::process::id()));
        std::fs::write(&path, bytes)?;
        let opts = crate::options::parse(
            "skirmish".into(),
            ["--land", path.to_str().unwrap(), "--teams", "0,1,1,0"]
                .into_iter()
                .map(String::from),
        )?;
        let menu = Setup::new(opts)?;
        assert!(menu.game.finished());
        Ok((menu, path))
    }

    #[test]
    fn isolated_teams_can_reconfigure_before_local_or_network_launch() -> Result<()> {
        let (mut menu, path) = isolated_setup("teams")?;
        assert_eq!(menu.placement_advice, None);
        assert!(menu.apply(Action::Start).is_none());
        assert_eq!(menu.error.as_deref(), Some(ISOLATED));
        menu.apply(Action::Network);
        assert!(menu.network.is_some());
        assert!(menu.error.is_none());
        menu.apply(Action::Edit(network::Input::Start));
        assert_eq!(menu.error.as_deref(), Some(ISOLATED));
        assert!(menu.waiting.is_none());
        menu.apply(Action::Edit(network::Input::Back));
        menu.apply(Action::Change(2, true));
        assert!(menu.error.is_none());
        assert!(!menu.game.finished());
        menu.apply(Action::Network);
        assert!(menu.network.is_some());
        menu.apply(Action::Edit(network::Input::Back));
        assert!(menu.apply(Action::Start).is_some());
        std::fs::remove_file(path)?;
        Ok(())
    }

    #[test]
    fn setup_reproduces_direct_launch_and_keeps_custom_teams_until_resize() {
        let mut menu = setup("--teams 15,1,1,15,3 --seed 12 --fog");
        let direct = crate::options::parse(
            "play".into(),
            "--window --arena --teams 15,1,1,15,3 --seed 12 --fog"
                .split_whitespace()
                .map(String::from),
        )
        .unwrap();
        let expected = crate::prepare(direct).unwrap().state.game.save();
        assert_eq!(menu.game.save(), expected);
        assert_eq!(menu.game.world().team(Player(0)), Some(15));
        menu.apply(Action::Change(4, true));
        let launch = menu.apply(Action::Start).unwrap().state;
        assert!(launch.auto);
        assert_eq!(launch.game.save(), expected);
        menu.apply(Action::Change(0, true));
        assert!(menu.game.world().builder_skirmish());
        assert_eq!(menu.opts.teams.as_deref(), Some(&[0, 1, 0, 1][..]));
        let match_state = menu.apply(Action::Start).unwrap().state;
        assert_eq!(menu.game.save(), match_state.game.save());
        // Nobody playing in a window should be cut off in mid-battle.
        assert_eq!(match_state.remaining, crate::options::NO_LIMIT);
    }

    #[test]
    fn setup_changes_are_repeatable_at_both_map_limits() {
        let mut menu = setup("--seed 0");
        let initial = menu.game.save();
        menu.apply(Action::Change(2, true));
        assert_eq!(menu.game.next_sequences().len(), 2);
        menu.apply(Action::Change(1, false));
        assert_eq!(menu.game.next_sequences().len(), 16);
        menu.apply(Action::Change(1, true));
        menu.apply(Action::Change(2, true));
        menu.apply(Action::Change(5, false));
        assert_eq!(menu.opts.seed, Some(u64::MAX));
        menu.apply(Action::Change(5, true));
        assert_eq!(menu.game.save(), initial);
        menu.apply(Action::Change(0, true));
        menu.apply(Action::Change(1, false));
        assert_eq!(menu.game.next_sequences().len(), 4);
        menu.apply(Action::Change(1, true));
        assert_eq!(menu.game.next_sequences().len(), 2);
        menu.apply(Action::Change(3, true));
        assert!(menu.game.world().fog_enabled());
        assert_eq!(
            menu.game.save(),
            menu.apply(Action::Start).unwrap().state.game.save()
        );
    }

    #[test]
    fn setup_pointer_and_keyboard_hit_the_same_controls() {
        let mut menu = setup("--players 16 --seed 18446744073709551615");
        assert_eq!(menu.key(KeyCode::Enter), Some(Action::Start));
        assert_eq!(menu.key(KeyCode::Escape), Some(Action::Quit));
        menu.apply(Action::Focus(false));
        assert_eq!(menu.key(KeyCode::ArrowRight), Some(Action::Change(5, true)));
        menu.apply(Action::Focus(true));
        assert_eq!(menu.key(KeyCode::ArrowLeft), Some(Action::Change(0, false)));
        for (w, h) in [(1200, 740), (900, 1200), (3200, 1500)] {
            let mut c = Canvas::new(w, h);
            menu.draw(&mut c);
            assert!(
                c.vertices
                    .iter()
                    .all(|v| v.pos.into_iter().all(|p| (-1.001..=1.001).contains(&p)))
            );
            let click = |x: f32, y: f32| {
                menu.click(
                    &c,
                    [
                        (x + (c.w - 1200.) * 0.5) * c.scale,
                        (y + (c.h - 740.) * 0.5) * c.scale,
                    ],
                )
            };
            for i in 0..LABELS.len() {
                assert_eq!(click(250., row(i)[1] + 20.), Some(Action::Change(i, false)));
                assert_eq!(click(660., row(i)[1] + 20.), Some(Action::Change(i, true)));
            }
            assert_eq!(click(455., 675.), menu.key(KeyCode::KeyN));
            assert_eq!(click(900., 675.), Some(Action::Start));
            assert_eq!(click(45., 675.), Some(Action::Quit));
            assert_eq!(click(720., 300.), None);
        }
    }

    #[test]
    fn host_can_copy_the_bound_invite_without_leaving_or_pasting() -> Result<()> {
        let mut menu = setup("--arena --seed 33");
        let opening = menu.game.save();
        menu.apply(Action::Network);
        let opts = crate::options::parse(
            "host".into(),
            "127.0.0.1:0 --window --arena --seed 33"
                .split_whitespace()
                .map(String::from),
        )?;
        menu.waiting = Some(Waiting::new(opts));
        assert_eq!(menu.clipboard(KeyCode::KeyC), None);
        let waiting = menu.waiting.as_mut().unwrap();
        assert!(waiting.advance()?.is_none());
        for _ in 0..2000 {
            waiting.refresh_status();
            if waiting.invite().is_some() {
                break;
            }
            std::thread::sleep(std::time::Duration::from_millis(5));
        }
        let address = waiting.invite().expect("host listener");
        assert!(address.starts_with("127.0.0.1:"));
        assert_ne!(address, "127.0.0.1:0");
        let copy = Some(Action::Edit(network::Input::Copy));
        assert_eq!(menu.clipboard(KeyCode::KeyC), copy);
        assert_eq!(menu.key(KeyCode::KeyC), None);
        assert_eq!(menu.clipboard(KeyCode::KeyV), None);
        assert!(menu.network_clipboard(false).is_err());
        for (w, h) in [(600, 370), (1200, 740), (1600, 900), (900, 1400)] {
            let mut c = Canvas::new(w, h);
            menu.draw(&mut c);
            let point = |x: f32| {
                [
                    (x + (c.w - 1200.) * 0.5) * c.scale,
                    (660. + (c.h - 740.) * 0.5) * c.scale,
                ]
            };
            assert_eq!(menu.click(&c, point(450.)), copy);
            assert_eq!(menu.click(&c, point(200.)), Some(Action::Cancel));
            assert_eq!(menu.click(&c, point(300.)), None);
        }
        menu.apply(Action::Cancel);
        assert!(menu.waiting.is_none());
        assert_eq!(menu.game.save(), opening);
        Ok(())
    }

    #[test]
    fn network_setup_cancel_preserves_the_preview_and_local_launch() {
        let mut menu = setup("--builders --teams 1,2,1,2 --fog --seed 33");
        let opening = menu.game.save();
        let mut c = Canvas::new(1200, 740);
        let action = menu.key(KeyCode::KeyN).unwrap();
        assert_eq!(action, Action::Network);
        menu.apply(action);
        assert!(menu.network.is_some());
        menu.draw(&mut c);
        menu.apply(menu.key(KeyCode::Enter).unwrap());
        assert!(menu.waiting.is_some());
        menu.draw(&mut c);
        assert_eq!(menu.key(KeyCode::Enter), None);
        assert_eq!(menu.key(KeyCode::Escape), Some(Action::Cancel));
        menu.apply(Action::Cancel);
        assert!(menu.waiting.is_none() && menu.network.is_some());
        menu.apply(menu.key(KeyCode::Escape).unwrap());
        assert!(menu.network.is_none());
        assert_eq!(menu.game.save(), opening);
        assert_eq!(
            menu.apply(Action::Start).unwrap().state.game.save(),
            opening
        );
    }

    #[test]
    fn autosave_routes_start_to_the_network_form_without_creating_files() {
        let mut menu = setup("--autosave local.resume --fog --players 3");
        menu.apply(Action::Change(5, true));
        let opening = menu.game.save();
        assert_eq!(menu.key(KeyCode::Enter), Some(Action::Network));
        assert_eq!(
            menu.click(&Canvas::new(1200, 740), [900., 675.]),
            Some(Action::Network)
        );
        menu.apply(Action::Network);
        let opts = menu.network.as_ref().unwrap().options(&menu.opts).unwrap();
        assert_eq!(
            opts.autosave.as_deref(),
            Some(std::path::Path::new("local.resume"))
        );
        menu.apply(menu.key(KeyCode::Escape).unwrap());
        assert_eq!(menu.game.save(), opening);
        assert!(menu.network.is_none());
    }

    #[test]
    fn setup_preview_cannot_create_a_recording() {
        let mut opts = setup("").opts;
        // Creating a recording here would fail because this is a directory.
        opts.record = Some(".".into());
        let mut menu = Setup::new(opts).unwrap();
        menu.change(3, true).unwrap();
        let opening = menu.game.save();
        assert!(menu.apply(Action::Start).is_none());
        assert!(menu.error.is_some());
        assert_eq!(menu.game.save(), opening);
    }
}
