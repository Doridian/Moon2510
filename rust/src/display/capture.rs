//! F12 takes the currently presented frame. The worker holds a submitted
//! GPU target and an output name, never the match or its network handles.
use super::{App, Canvas, Result, quicksave::screenshot_in};
use std::{
    path::PathBuf,
    thread::{self, JoinHandle},
};

pub(super) struct Export(JoinHandle<std::result::Result<String, String>>);

impl Export {
    pub(super) fn finished(&self) -> bool {
        self.0.is_finished()
    }

    pub(super) fn report(self) -> String {
        match self.0.join() {
            Ok(Ok(name)) => format!("Saved {name}"),
            Ok(Err(error)) => format!("Screenshot failed: {error}"),
            Err(_) => "Screenshot worker stopped".into(),
        }
    }
}

impl App {
    pub(super) fn capture_window(&mut self) -> Result<()> {
        if self.frame_export.is_some() {
            return Err("Screenshot in progress".into());
        }
        let state = self.state.as_ref().ok_or("Waiting for turn confirmation")?;
        let size = self.window.as_ref().ok_or("No game window")?.inner_size();
        if size.width == 0 || size.height == 0 {
            return Err("Restore the window before capturing".into());
        }
        let mut canvas = Canvas::new(size.width, size.height);
        self.frame(&mut canvas, state);
        let target = self
            .gpu
            .as_mut()
            .ok_or("No graphics device")?
            .capture(&canvas)?;
        self.start_export(PathBuf::from("."), move || target.png())
    }

    fn start_export(
        &mut self,
        directory: PathBuf,
        encode: impl FnOnce() -> Result<Vec<u8>> + Send + 'static,
    ) -> Result<()> {
        let state = self.state.as_ref().ok_or("Waiting for turn confirmation")?;
        let reserved = state.save.clone();
        let slot = state.player.0;
        let tick = self.visible_world(state).tick();
        let job = thread::Builder::new()
            .name("screenshot".into())
            .spawn(move || {
                encode()
                    .and_then(|bytes| {
                        screenshot_in(&directory, reserved.as_deref(), slot, tick, &bytes)
                    })
                    .map_err(|e| e.to_string())
            })?;
        self.frame_export = Some(Export(job));
        self.notice = Some("Saving screenshot".into());
        Ok(())
    }

    pub(super) fn poll_export(&mut self) {
        if self.frame_export.as_ref().is_some_and(Export::finished)
            && let Some(job) = self.frame_export.take()
        {
            let message = job.report();
            if self
                .notice
                .as_deref()
                .is_none_or(|s| matches!(s, "Saving screenshot" | "Screenshot in progress"))
            {
                self.notice = Some(message);
                if let Some(window) = &self.window {
                    window.request_redraw();
                }
            }
        }
    }
}

#[cfg(test)]
mod tests {
    use super::super::{KeyCode, result, tests::client};
    use super::*;
    use std::{fs, sync::mpsc};

    #[test]
    fn screenshot_keeps_the_presented_tick_and_does_not_block_play() -> Result<()> {
        let mut app = client();
        let dir = std::env::temp_dir().join(format!("moon-window-png-{}", std::process::id()));
        fs::create_dir(&dir)?;
        app.submit()?;
        let state = app.state.as_ref().unwrap();
        assert_eq!(state.game.world().tick(), 5);
        assert_eq!(app.visible_world(state).tick(), 1);
        let saved = state.game.save();
        let (tx, rx) = mpsc::channel();
        app.start_export(dir.clone(), move || {
            rx.recv_timeout(std::time::Duration::from_secs(5))?;
            Ok(vec![1, 2, 3])
        })?;
        app.poll_export();
        assert!(app.frame_export.is_some());
        assert_eq!(
            app.key(KeyCode::F12).unwrap_err().to_string(),
            "Screenshot in progress"
        );
        app.show_frame(4);
        tx.send(())?;
        let state = result(app)?;
        assert_eq!(state.game.save(), saved);
        assert_eq!(fs::read(dir.join("moon-p0-t1.png"))?, [1, 2, 3]);
        fs::remove_dir_all(dir)?;
        Ok(())
    }

    #[test]
    fn failed_capture_cannot_discard_a_confirmed_match() -> Result<()> {
        let mut app = client();
        let saved = app.state.as_ref().unwrap().game.save();
        app.start_export(
            PathBuf::from("."),
            || Err("simulated readback error".into()),
        )?;
        assert_eq!(result(app)?.game.save(), saved);
        Ok(())
    }
}
