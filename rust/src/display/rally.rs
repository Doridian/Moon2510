//! Camera access to the displayed producer's assembly point. This uses
//! the marker position, never the terrain or occupants at its destination.
use super::{App, Command};
use moon2510::world::Pos;

pub(super) struct Rally {
    pub target: Option<Pos>,
    pub planned: bool,
}

impl Rally {
    pub fn blocked(&self) -> Option<&'static str> {
        if self.target.is_some() {
            None
        } else if self.planned {
            Some("Rally clear queued. Undo to restore the previous point.")
        } else {
            Some("Right-click terrain to set a rally point.")
        }
    }
}

impl App {
    pub(super) fn selected_rally(&self) -> Option<Rally> {
        let (world, owner) = self.selection_frame()?;
        let id = self.single()?;
        let site = world.unit(id)?;
        if site.player() != owner || site.layer() != self.camera.layer || !world.can_rally(id) {
            return None;
        }
        for &input in self.inputs.iter().rev() {
            if let Command::Rally { unit, to } = input
                && unit == id
            {
                return Some(Rally {
                    target: to,
                    planned: true,
                });
            }
        }
        Some(Rally {
            target: world.rally_point(id),
            planned: false,
        })
    }

    pub(super) fn show_rally(&mut self, rally: Rally) {
        if let Some(at) = rally.target {
            self.camera.focus = [f32::from(at.x) + 0.5, f32::from(at.y) + 0.5];
            self.camera.following = None;
            self.camera.subject = None;
            self.drag_start = None;
            self.panning_map = false;
            self.grab = None;
            self.clicks = Default::default();
        } else {
            self.notice = rally.blocked().map(str::to_owned);
        }
    }
}
