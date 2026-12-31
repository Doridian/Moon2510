//! A failed network turn must never be submitted a second time. Retain
//! just the confirmed recovery data so closing the sockets immediately
//! lets every remaining peer detect the disconnect.
use super::{Canvas, ElementState, MouseButton, WindowEvent, quicksave, rescue_panel};
use crate::{Match, Objective, Result};
use std::path::Path;

// Hand the exact successful export back to Home. Never re-open a file
// that may have been replaced after the player read the confirmation.
pub(super) struct Export {
    pub name: String,
    pub bytes: Vec<u8>,
}

pub(super) struct Rescue {
    player: u8,
    tick: u64,
    reserved: Option<String>,
    bytes: Vec<u8>,
    error: String,
    status: Option<String>,
    saved: Option<String>,
    setup: Option<[f32; 4]>,
    pub(super) reopening: bool,
    cursor: Option<[f32; 2]>,
    button: Option<[f32; 4]>,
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
            saved: None,
            setup: None,
            reopening: false,
            cursor: None,
            button: None,
        }))
    }

    // Never reuse the match cursor or a button from a previous window size.
    // Only a left press on the displayed button can trigger an export.
    pub(super) fn pointer(&mut self, event: &WindowEvent, directory: &Path) -> bool {
        match event {
            WindowEvent::Resized(_) | WindowEvent::ScaleFactorChanged { .. } => {
                self.cursor = None;
                self.button = None;
                self.setup = None;
            }
            WindowEvent::Focused(_) | WindowEvent::CursorLeft { .. } => self.cursor = None,
            WindowEvent::CursorMoved { position, .. } => {
                self.cursor = Some([position.x as f32, position.y as f32]);
            }
            WindowEvent::MouseInput {
                button: MouseButton::Left,
                state: ElementState::Pressed,
                ..
            } => {
                let Some([x, y]) = self.cursor else {
                    return false;
                };
                let hit = |[left, top, right, bottom]: [f32; 4]| {
                    (left..right).contains(&x) && (top..bottom).contains(&y)
                };
                if self.setup.is_some_and(hit) {
                    self.reopening = true;
                    return true;
                }
                if self.button.is_some_and(hit) {
                    self.save_in(directory);
                    return true;
                }
            }
            _ => {}
        }
        false
    }

    pub(super) fn request_setup(&mut self) -> bool {
        self.reopening = self.saved.is_some();
        self.reopening
    }

    pub(super) fn take_export(&mut self) -> Option<Export> {
        if !self.reopening {
            return None;
        }
        Some(Export {
            name: self.saved.take()?,
            bytes: std::mem::take(&mut self.bytes),
        })
    }

    pub(super) fn save_in(&mut self, directory: &Path) {
        if self.saved.is_some() {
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
                    self.saved = Some(name.clone());
                    self.button = None;
                    format!("Saved {name}")
                }
                Err(error) => error.to_string(),
            },
        );
    }

    pub(super) fn draw(&mut self, canvas: &mut Canvas) {
        let cursor = self
            .cursor
            .unwrap_or([f32::NAN; 2])
            .map(|v| v / canvas.scale);
        self.button = rescue_panel::draw(
            canvas,
            self.player,
            self.tick,
            &self.error,
            self.status.as_deref(),
            self.saved.is_some(),
            cursor,
        );
        self.setup =
            (self.saved.is_some() && canvas.from_home).then(|| rescue_panel::setup_bounds(canvas));
    }
}
