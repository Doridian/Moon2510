//! Live effects follow the confirmed frame that actually reached the window.
//! Redraws, retained replay history and interpolation share the same tick.
use super::{App, Canvas, Cues, gather};
use moon2510::{mission::Layer, world::Player};

type Frame = (u64, Player, Layer);

pub(in crate::display) struct Gate {
    latest: u64,
    pending: Option<Frame>,
    hidden: bool,
}

impl Gate {
    pub(in crate::display) fn new(tick: u64) -> Self {
        Self {
            latest: tick,
            pending: None,
            hidden: false,
        }
    }

    // Loading a local bookmark starts a new branch. A replay seek does not.
    pub(in crate::display) fn reset(&mut self, tick: u64) {
        self.latest = tick;
        self.pending = None;
    }

    pub(in crate::display) fn occluded(&mut self, hidden: bool) {
        self.hidden = hidden;
        if hidden {
            self.pending = None;
        }
    }
}

impl App {
    fn sound_frame(&self) -> Option<Frame> {
        let state = self.state.as_ref()?;
        if self.sound_gate.hidden
            || self.rescue.is_some()
            || self.exchange.is_some()
            || self.inspecting_tick
            || self.review_back != 0
            || self.bookmarks.open
            || self.help_open
            || self.viewing_results()
        {
            return None;
        }
        Some((
            self.visible_world(state).tick(),
            state.player,
            self.camera.layer,
        ))
    }

    pub(in crate::display) fn observe_sound_tick(&mut self) {
        let Some(state) = &self.state else { return };
        let tick = self.visible_world(state).tick();
        let frame = self.sound_frame();
        // Catch-up keeps at most one candidate. Advance past silent ticks
        // too, so reviewing them later cannot reveal an earlier battle.
        if tick > self.sound_gate.latest {
            self.sound_gate.latest = tick;
            self.sound_gate.pending = frame;
        } else if self.sound_gate.pending != frame {
            self.sound_gate.pending = None;
        }
    }

    pub(in crate::display) fn take_sound_tick(&mut self, presented: bool) -> bool {
        let pending = self.sound_gate.pending.take();
        presented && pending.is_some() && pending == self.sound_frame()
    }

    pub(in crate::display) fn play_presented_sounds(&mut self, canvas: &Canvas, presented: bool) {
        let due = self.take_sound_tick(presented);
        if due && self.sound.as_ref().is_some_and(|s| s.lost()) {
            // One attempt per loss. Without any device left the volume
            // control in Options can try again later.
            let volume = self.sound.take().map_or(0, |s| s.volume());
            eprintln!("Sound device lost. Opening the current one");
            if let Err(error) = self.set_effect_volume(volume) {
                self.notice = Some(format!("Sound unavailable ({error})"));
            }
        }
        if due && self.sound.is_some() {
            let mut cues = Cues::default();
            gather(&mut cues, self, canvas);
            if let Some(sound) = &mut self.sound {
                sound.send(cues);
            }
        }
    }
}

#[cfg(test)]
mod tests {
    use crate::Result;
    use crate::display::{KeyCode, tests::client};
    use moon2510::session::TICKS_PER_TURN;

    #[test]
    fn manual_steps_advance_once_even_at_the_settled_turn_boundary() -> Result<()> {
        let mut app = client();
        assert!(!app.take_sound_tick(true));
        app.step_once()?;
        assert!(!app.running);
        for index in 0..TICKS_PER_TURN {
            app.show_frame(index);
            assert!(app.take_sound_tick(true));
            assert!(!app.take_sound_tick(true));
        }
        app.show_frame(TICKS_PER_TURN);
        assert!(!app.take_sound_tick(true));
        Ok(())
    }

    #[test]
    fn hidden_skipped_and_covered_frames_cannot_sound_on_a_later_redraw() -> Result<()> {
        let mut app = client();
        app.step_once()?;
        assert!(!app.take_sound_tick(false));
        assert!(!app.take_sound_tick(true));
        app.show_frame(1);
        app.sound_gate.occluded(true);
        app.show_frame(2);
        app.sound_gate.occluded(false);
        assert!(!app.take_sound_tick(true));
        app.show_frame(3);
        app.help_open = true;
        assert!(!app.take_sound_tick(true));
        app.help_open = false;
        assert!(!app.take_sound_tick(true));
        app.show_frame(4);
        assert!(app.take_sound_tick(true));
        Ok(())
    }

    #[test]
    fn restoring_a_bookmark_silently_restarts_the_local_timeline() -> Result<()> {
        let mut app = client();
        app.key(KeyCode::F5)?;
        app.key(KeyCode::Escape)?;
        app.step_once()?;
        assert!(app.take_sound_tick(true));
        app.show_frame(TICKS_PER_TURN);
        app.key(KeyCode::F9)?;
        assert_eq!(app.state.as_ref().unwrap().game.world().tick(), 0);
        assert!(!app.take_sound_tick(true));
        app.step_once()?;
        assert!(app.take_sound_tick(true));
        Ok(())
    }
}
