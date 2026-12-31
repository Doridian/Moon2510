//! Keep typing, including Space and command shortcuts, out of the match.
use super::{App, Canvas, MouseButton, Result, SaveAction, SaveDialog};
use crate::display::{ElementState, PhysicalSize, WindowEvent, shortcut_key};
use std::path::Path;

impl App {
    pub(in crate::display) fn open_save_dialog(&mut self) -> Result<()> {
        let state = self.state.as_ref().ok_or("Waiting for turn confirmation")?;
        if state.peer.is_some()
            || state.playback.is_some()
            || state.game.objective() != crate::Objective::None
        {
            return Err("Save As requires a local skirmish".into());
        }
        if state.finished() {
            return Err("Match has ended".into());
        }
        if !self.inputs.is_empty() {
            return Err("Submit or undo queued orders before saving".into());
        }
        if self.save_dialog.is_none() {
            self.save_dialog = Some(SaveDialog::new(state.player.0, state.game.world().tick()));
            self.dock.resume |= self.running;
            self.running = false;
            self.dock.menu = false;
            self.drag_start = None;
            self.panning_map = false;
            self.grab = None;
            self.clicks = Default::default();
        }
        Ok(())
    }

    fn finish_save_action(&mut self, action: SaveAction, directory: &Path) {
        if self.save_dialog.is_none() {
            return;
        }
        if let SaveAction::Save(label) = action
            && let Err(e) = self.save_named_in(directory, &label)
        {
            if let Some(dialog) = &mut self.save_dialog {
                dialog.error(e.to_string());
            }
            return;
        }
        self.save_dialog = None;
        self.close_menu();
    }

    pub(in crate::display) fn save_event(
        &mut self,
        event: &WindowEvent,
        size: PhysicalSize<u32>,
    ) -> bool {
        let Some(dialog) = &mut self.save_dialog else {
            return false;
        };
        let action = match event {
            WindowEvent::KeyboardInput {
                event,
                is_synthetic,
                ..
            } => shortcut_key(event.physical_key, event.state, event.repeat, *is_synthetic)
                .and_then(|key| dialog.key(key, event.text.as_deref())),
            WindowEvent::MouseInput {
                button: MouseButton::Left,
                state: ElementState::Pressed,
                ..
            } => {
                let c = Canvas::new(size.width, size.height);
                dialog.click(&c, self.cursor.map(|v| v / c.scale))
            }
            WindowEvent::MouseInput { .. }
            | WindowEvent::MouseWheel { .. }
            | WindowEvent::PinchGesture { .. }
            | WindowEvent::RotationGesture { .. } => None,
            _ => return false,
        };
        if let Some(action) = action {
            self.finish_save_action(action, Path::new("."));
        }
        true
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::display::{KeyCode, tests::client};
    use std::fs;

    #[test]
    fn named_save_waits_for_confirmation_and_preserves_pause_and_selection() -> Result<()> {
        let dir = std::env::temp_dir().join(format!("moon-confirm-save-{}", std::process::id()));
        fs::create_dir(&dir)?;
        for running in [false, true] {
            let mut app = client();
            let state = app.state.as_ref().unwrap();
            let opening = state.game.save();
            let selected = app.selected.clone();
            app.running = running;
            app.key(KeyCode::F7)?;
            assert!(!app.running && app.save_dialog.is_some());
            assert!(
                app.save_dialog
                    .as_mut()
                    .unwrap()
                    .key(KeyCode::KeyB, Some("B"))
                    .is_none()
            );
            assert!(
                app.save_dialog
                    .as_mut()
                    .unwrap()
                    .key(KeyCode::Space, None)
                    .is_none()
            );
            app.finish_save_action(SaveAction::Cancel, &dir);
            assert_eq!(app.running, running);
            assert_eq!(fs::read_dir(&dir)?.count(), 0);
            app.key(KeyCode::F7)?;
            let label = "Home Base".to_owned();
            app.finish_save_action(SaveAction::Save(label.clone()), &dir.join("not-created"));
            assert!(app.save_dialog.is_some() && !app.running);
            app.finish_save_action(SaveAction::Save(label), &dir);
            assert_eq!(app.running, running);
            assert!(app.save_dialog.is_none());
            assert_eq!(app.selected, selected);
            assert!(app.inputs.is_empty());
            let file = fs::read_dir(&dir)?.next().unwrap()?.path();
            assert_eq!(fs::read(&file)?, opening);
            fs::remove_file(file)?;
            assert_eq!(app.state.as_ref().unwrap().game.save(), opening);
        }
        fs::remove_dir(dir)?;
        Ok(())
    }
}
