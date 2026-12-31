//! Open options from the game menu without resuming a paused game.
//! The same letter on the battlefield remains a power switch.
#[cfg(any(test, feature = "sound"))]
use super::Result;
use super::{App, Canvas, MouseButton};
use crate::display::{ElementState, PhysicalSize, WindowEvent, shortcut_key};

impl App {
    pub(in crate::display) fn open_options(&mut self) {
        self.dock.menu = false;
        self.options = Some(0);
        self.notice = None;
        self.drag_start = None;
        self.grab = None;
        self.panning_map = false;
        self.clicks = Default::default();
    }

    pub(in crate::display) fn close_options(&mut self) {
        self.options = None;
        self.notice = None;
        self.dock.menu = true;
    }

    #[cfg(feature = "sound")]
    pub(in crate::display) fn set_effect_volume(&mut self, percent: u8) -> Result<()> {
        if self.sound.is_none() && percent != 0 {
            let path = self
                .sound_dir
                .as_deref()
                .ok_or("Sound archive unavailable")?;
            self.sound = Some(crate::display::effects::Live::open(std::path::Path::new(
                path,
            ))?);
        }
        if let Some(output) = &self.sound {
            output.set_volume(percent);
        }
        Ok(())
    }

    pub(in crate::display) fn options_event(
        &mut self,
        event: &WindowEvent,
        size: PhysicalSize<u32>,
    ) -> bool {
        if self.options.is_none() || self.rescue.is_some() {
            return false;
        }
        let result = match event {
            WindowEvent::KeyboardInput {
                event,
                is_synthetic,
                ..
            } => {
                let Some(key) =
                    shortcut_key(event.physical_key, event.state, event.repeat, *is_synthetic)
                else {
                    return true;
                };
                self.notice = None;
                self.options_key(key)
            }
            WindowEvent::MouseInput {
                button: MouseButton::Left,
                state: ElementState::Pressed,
                ..
            } => {
                let c = Canvas::new(size.width, size.height);
                self.notice = None;
                self.options_click(&c, self.cursor.map(|v| v / c.scale))
            }
            WindowEvent::MouseInput { .. }
            | WindowEvent::MouseWheel { .. }
            | WindowEvent::PinchGesture { .. }
            | WindowEvent::RotationGesture { .. } => return true,
            _ => return false,
        };
        self.finish_input(result);
        true
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::display::{KeyCode, tests::client};
    #[test]
    fn options_round_trip_never_unpauses_or_issues_power_orders() -> Result<()> {
        for running in [false, true] {
            let mut app = client();
            app.running = running;
            let before = app.state.as_ref().unwrap().game.save();
            let mut c = Canvas::new(1200, 740);
            assert!(app.dock_click(&mut c, [32., 725.], MouseButton::Left)?);
            assert!(app.dock.menu && !app.running);
            app.key(KeyCode::KeyO)?;
            assert_eq!(app.options, Some(0));
            assert!(!app.running && !app.dock.menu);
            app.options_key(KeyCode::Escape)?;
            assert!(app.options.is_none() && app.dock.menu && !app.running);
            app.key(KeyCode::Escape)?;
            assert_eq!(app.running, running);
            assert!(app.inputs.is_empty());
            assert_eq!(app.state.as_ref().unwrap().game.save(), before);
        }
        Ok(())
    }

    #[cfg(feature = "sound")]
    #[test]
    fn unavailable_effects_do_not_start_a_device_or_change_orders() -> Result<()> {
        let mut app = client();
        app.set_effect_volume(0)?;
        assert!(app.set_effect_volume(10).is_err());
        assert!(app.sound.is_none() && app.inputs.is_empty());
        Ok(())
    }
}
