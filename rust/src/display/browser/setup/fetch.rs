//! Import only the host's numerical skirmish settings. Joining is a
//! separate action and still compares the entire starting state.
use super::{Progress, Result, Setup, design, terrain_id};
use crate::network_status::Monitor;
use moon2510::peer::{HostSettings, query_settings};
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
        crate::host_settings::apply(&mut opts, settings)?;
        let game = Self::preview(&opts)?;
        let terrain = terrain_id(game.world().land());
        crate::host_settings::verify(&game, settings)?;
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
