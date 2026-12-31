//! Input given while a network turn is being exchanged. The worker owns the
//! match for that long, so nothing can be selected or ordered. Keep the
//! events in order and handle them once the confirmed turn is back.
use super::{App, KeyCode, MouseButton, WindowEvent, interface};
use std::collections::VecDeque;

// Far more than anyone gives in one turn. A stalled peer can take minutes.
const LIMIT: usize = 256;

#[derive(Default)]
pub(super) struct Input(VecDeque<WindowEvent>);

impl Input {
    pub(super) fn clear(&mut self) {
        self.0.clear();
    }

    fn push(&mut self, event: &WindowEvent) {
        // Only the last of successive positions matters to a click or a box.
        if matches!(event, WindowEvent::CursorMoved { .. })
            && let Some(last @ WindowEvent::CursorMoved { .. }) = self.0.back_mut()
        {
            *last = event.clone();
        } else if self.0.len() < LIMIT || !starts_something(event) {
            self.0.push_back(event.clone());
        }
    }
}

// Past the limit still take what ends a drag or lets go of a modifier.
fn starts_something(event: &WindowEvent) -> bool {
    match event {
        WindowEvent::MouseInput { state, .. } => state.is_pressed(),
        WindowEvent::ModifiersChanged(_) | WindowEvent::Focused(_) => false,
        _ => true,
    }
}

impl App {
    /// Whether to keep this event for after the exchange. Dialogs, leaving,
    /// F8 and the turn clock need no match and work at once.
    pub(super) fn hold_input(&mut self, event: &WindowEvent, key: Option<KeyCode>) -> bool {
        if self.exchange.is_none()
            || self.rescue.is_some()
            || self.options.is_some()
            || self.save_dialog.is_some()
            || self.dock.leave == interface::Leave::Confirm
        {
            return false;
        }
        let hold = match event {
            WindowEvent::KeyboardInput { .. } => match key {
                None | Some(KeyCode::F8 | KeyCode::Space | KeyCode::Enter) => false,
                Some(KeyCode::Escape) => !self.escape_leaves_match(),
                Some(_) => true,
            },
            WindowEvent::MouseInput { button, .. } => matches!(
                button,
                MouseButton::Left | MouseButton::Right | MouseButton::Middle
            ),
            WindowEvent::CursorMoved { .. }
            | WindowEvent::CursorLeft { .. }
            | WindowEvent::ModifiersChanged(_)
            | WindowEvent::MouseWheel { .. }
            | WindowEvent::PinchGesture { .. }
            | WindowEvent::RotationGesture { .. }
            | WindowEvent::Focused(_) => true,
            _ => false,
        };
        if hold {
            self.held.push(event);
        }
        hold
    }

    /// The next held event, once there is a match to give it to.
    pub(super) fn release_input(&mut self) -> Option<WindowEvent> {
        if self.exchange.is_some() || self.state.is_none() {
            return None;
        }
        self.held.0.pop_front()
    }
}
