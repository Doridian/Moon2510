//! A failed network turn must never be submitted a second time. Retain
//! just the confirmed recovery data so closing the sockets immediately
//! lets every remaining peer detect the disconnect.
use super::{Canvas, quicksave, rescue_panel};
use crate::{Match, Objective, Result};
use std::path::Path;

pub(super) struct Rescue {
    player: u8,
    tick: u64,
    reserved: Option<String>,
    bytes: Vec<u8>,
    error: String,
    status: Option<String>,
    saved: bool,
}

impl Rescue {
    pub(super) fn capture(state: &Match, error: &str) -> Result<Option<Self>> {
        let Some(peer) = &state.peer else {
            return Ok(None);
        };
        if state.game.objective() != Objective::None || state.game.finished() {
            return Ok(None);
        }
        Ok(Some(Self {
            player: state.player.0,
            tick: state.game.world().tick(),
            reserved: state.save.clone(),
            bytes: peer.encode_recovery(&state.game)?,
            error: error.to_owned(),
            status: None,
            saved: false,
        }))
    }

    pub(super) fn save_in(&mut self, directory: &Path) {
        if self.saved {
            return;
        }
        self.status = Some(
            match quicksave::export_in(
                directory,
                self.reserved.as_deref(),
                self.player,
                self.tick,
                true,
                &self.bytes,
            ) {
                Ok(name) => {
                    self.saved = true;
                    format!("Saved {name}")
                }
                Err(error) => error.to_string(),
            },
        );
    }

    pub(super) fn draw(&self, canvas: &mut Canvas) {
        rescue_panel::draw(
            canvas,
            self.player,
            self.tick,
            &self.error,
            self.status.as_deref(),
            self.saved,
        );
    }
}
