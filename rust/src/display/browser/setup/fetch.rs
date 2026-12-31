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
            || self.opts.recover.is_some()
            || !self.opts.bots.is_empty()
        {
            return Err("Host settings require a guest without recovery or local bots.".into());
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
        let network = self.network.as_mut().ok_or("Open network setup.")?;
        network.query_address()?;
        // A tick-zero save is still a checkpoint. Never let a settings
        // query replace a previewed save or choose another map for it.
        if self.opts.load.is_some() != settings.saved_tick.is_some() {
            return Err(if self.opts.load.is_some() {
                "The host is starting a fresh game. Reopen setup without --load."
            } else {
                "The host is resuming a save. Open the same save locally with --load."
            }
            .into());
        }
        if settings.open == 0 {
            return Err("No guest slots are currently available.".into());
        }
        if self.opts.load.is_some() {
            if !settings.matches(&self.game) {
                return Err(
                    "Saved game differs. Open the same checkpoint and terrain as the host.".into(),
                );
            }
            network.adopt(settings);
            return Ok(());
        }
        let (selected, opts, game) = self.catalog.matching(&self.opts, settings)?;
        let terrain = terrain_id(game.world().land());
        if game.finished() {
            return Err(super::ISOLATED.into());
        }
        let designs = design::choices(&opts)?;
        // Commit only after validating every field and reproducing the save.
        network.adopt(settings);
        self.catalog.select(selected);
        self.terrain = terrain;
        self.designs = designs;
        self.opts = opts;
        self.replace_preview(game);
        Ok(())
    }
}
