//! Import only the host's numerical skirmish settings. Joining is a
//! separate action and still compares the entire starting state.
use super::{Map, Progress, Result, Setup, design, terrain_id};
use crate::network_status::Monitor;
use moon2510::peer::{HostSettings, SkirmishMap, query_settings};
use moon2510::research::{Mode, Queue};
use std::net::TcpStream;
use std::sync::{Arc, Mutex};
use std::thread::JoinHandle;
use std::time::Duration;

pub(super) struct Query {
    // Dropping the monitor interrupts socket IO even if the host stalls.
    _monitor: Arc<Mutex<Monitor>>,
    job: JoinHandle<std::io::Result<HostSettings>>,
}

impl Setup {
    pub(super) fn fetch_settings(&mut self) -> Result<()> {
        if self.fetch.is_some()
            || self.waiting.is_some()
            || self.opts.load.is_some()
            || self.opts.recover.is_some()
            || !self.opts.bots.is_empty()
        {
            return Err("Host settings require a fresh guest setup.".into());
        }
        let addr = self
            .network
            .as_ref()
            .ok_or("Open network setup.")?
            .query_address()?;
        let monitor = Arc::new(Mutex::new(Monitor::default()));
        let progress = Progress(Some(Arc::downgrade(&monitor)));
        let job = std::thread::Builder::new()
            .name("host settings".into())
            .spawn(move || {
                progress.check()?;
                let stream = TcpStream::connect_timeout(&addr, Duration::from_secs(4))?;
                progress.watch(&stream)?;
                query_settings(stream)
            })?;
        self.fetch = Some(Query {
            _monitor: monitor,
            job,
        });
        Ok(())
    }

    pub(super) fn poll_fetch(&mut self) -> bool {
        let Some(fetch) = self.fetch.as_ref() else {
            return false;
        };
        if !fetch.job.is_finished() {
            return true;
        }
        let query = self.fetch.take().expect("pending settings query");
        let result = query
            .job
            .join()
            .map_err(|_| "Host settings worker failed".into())
            .and_then(|settings| self.adopt_settings(&settings?));
        self.error = result
            .err()
            .map(|e: Box<dyn std::error::Error>| e.to_string());
        false
    }

    pub(super) fn adopt_settings(&mut self, settings: &HostSettings) -> Result<()> {
        let mut opts = self.opts.clone();
        if opts.load.is_some() || opts.recover.is_some() || !opts.bots.is_empty() {
            return Err("Use a fresh guest setup without local bots.".into());
        }
        if settings.open == 0 {
            return Err("No guest slots are currently available.".into());
        }
        // Local files are never selected by a remote name. Retain the
        // active catalogue and its capacity when using installed maps.
        match (settings.map, &opts.map) {
            (SkirmishMap::Arena, Map::Flat | Map::Arena) => opts.map = Map::Arena,
            (SkirmishMap::Flat | SkirmishMap::Basin, Map::Flat | Map::Arena) => {
                opts.map = Map::Flat
            }
            (SkirmishMap::Loose, Map::Loose(_)) => {}
            (SkirmishMap::Mission, Map::Mission(..)) if !opts.builders => {}
            (SkirmishMap::Builders, Map::Mission(..)) if opts.builders => {}
            (SkirmishMap::Builders, _) => {
                return Err("Select the host map with --builders and retry.".into());
            }
            (SkirmishMap::Mission | SkirmishMap::Loose, _) => {
                return Err("Select the host map locally and retry.".into());
            }
            _ => return Err("Open a built-in skirmish map and retry.".into()),
        }
        opts.builders = matches!(settings.map, SkirmishMap::Basin | SkirmishMap::Builders);
        opts.players = Some(settings.count);
        opts.teams.clone_from(&settings.teams);
        opts.seed = Some(settings.seed);
        opts.fog = settings.fog;
        opts.factory_design = match (&opts.map, settings.design) {
            (_, None) => None,
            (Map::Mission(dir, _), Some(ids)) if opts.builders => {
                let params = crate::archive(dir)?.parameters()?;
                let design = params.ground_design_by_id(&Queue::new(2, Mode::Skirmish)?, ids)?;
                Some([design.hull.to_owned(), design.weapon.to_owned()])
            }
            _ => return Err("Unexpected factory design from host.".into()),
        };
        let game = Self::preview(&opts)?;
        let terrain = terrain_id(game.world().land());
        if terrain != settings.terrain {
            return Err("Terrain differs. Select the host map locally.".into());
        }
        if !settings.matches(&game) {
            return Err("Starting state differs. Check the map and game data.".into());
        }
        if game.finished() {
            return Err(super::ISOLATED.into());
        }
        let designs = design::choices(&opts)?;
        let network = self.network.as_mut().ok_or("Open network setup.")?;
        network.query_address()?;
        // Commit only after validating every field and reproducing the save.
        network.adopt(settings);
        self.game = game;
        self.terrain = terrain;
        self.designs = designs;
        self.opts = opts;
        Ok(())
    }
}
