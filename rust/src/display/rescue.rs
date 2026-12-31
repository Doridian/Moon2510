//! A failed network turn must never be submitted a second time. Retain
//! just the confirmed recovery data so closing the sockets immediately
//! lets every remaining peer detect the disconnect.
use super::{Canvas, ElementState, MouseButton, WindowEvent, quicksave, rescue_panel};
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
            saved: false,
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
                if let (Some([x, y]), Some([left, top, right, bottom])) = (self.cursor, self.button)
                    && (left..right).contains(&x)
                    && (top..bottom).contains(&y)
                {
                    self.save_in(directory);
                    return true;
                }
            }
            _ => {}
        }
        false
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
            self.saved,
            cursor,
        );
    }
}
