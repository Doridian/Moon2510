//! Mouse access to every control group without displacing the command grid.
//! The strip dispatches the same digits as the keyboard, including shortcuts
//! that become available again when the last member of a group is lost.
use super::{
    App, Canvas, GOLD, Leave, Match, MouseButton, Result, TEXT, button,
    commands::{SHORTCUTS, present_shortcuts},
    frame, inside, label,
};
use crate::display::{groups::DIGITS, scene::MUTED};
use moon2510::world::{Player, Unit, World};

const WIDTH: f32 = 488.;
const HEIGHT: f32 = 42.;

fn area(c: &Canvas) -> [f32; 4] {
    [c.w - WIDTH, c.board_bottom() - HEIGHT, WIDTH, HEIGHT]
}

fn cell(c: &Canvas, digit: usize) -> [f32; 4] {
    let [x, y, ..] = area(c);
    [x + 84. + digit as f32 * 40., y + 4., 36., 32.]
}

impl Canvas {
    pub(in crate::display) fn over_group_strip(&self, cursor: [f32; 2]) -> bool {
        self.group_strip && inside(area(self), cursor)
    }
}

#[derive(Clone, Copy, PartialEq, Eq)]
enum Action {
    Set,
    Clear,
    Recall,
    Add,
    Shortcut,
    Empty,
}

impl Action {
    fn hint(self, digit: usize) -> String {
        match self {
            Self::Set => format!("Save this selection as group {digit}."),
            Self::Clear => format!("Clear group {digit}."),
            Self::Recall => format!("Recall group {digit}. Shift adds mobile units."),
            Self::Add => format!("Add mobile units from group {digit}."),
            Self::Shortcut => format!("{}   Cycle through matching units.", SHORTCUTS[digit].1),
            Self::Empty => "Select units and hold Ctrl or Command to save a group.".into(),
        }
    }
}

impl App {
    fn first_member<'a>(&self, world: &'a World, player: Player, digit: usize) -> Option<&'a Unit> {
        self.groups[digit]
            .iter()
            .find_map(|&id| world.unit(id).filter(|u| u.player() == player))
    }

    pub(super) fn group_strip_visible(&self, c: &Canvas) -> bool {
        let Some(state) = &self.state else {
            return false;
        };
        if c.dock.is_none()
            || !self.dock.panel
            || self.dock.menu
            || self.dock.leave == Leave::Confirm
            || self.save_dialog.is_some()
            || self.options.is_some()
            || !self.shows_dock_commands(c, state)
        {
            return false;
        }
        let world = self.visible_world(state);
        self.assign_group
            || (0..DIGITS.len()).any(|i| self.first_member(world, state.player, i).is_some())
    }

    fn group_action(&self, first: Option<&Unit>, shortcut: bool) -> Action {
        if self.assign_group {
            if !self.selected.is_empty() {
                Action::Set
            } else if first.is_some() {
                Action::Clear
            } else {
                Action::Empty
            }
        } else if let Some(unit) = first {
            if self.shift && unit.building().is_none() {
                Action::Add
            } else {
                Action::Recall
            }
        } else if shortcut {
            Action::Shortcut
        } else {
            Action::Empty
        }
    }

    pub(super) fn draw_group_strip(&self, c: &mut Canvas, state: &Match, cursor: [f32; 2]) {
        if !c.group_strip {
            return;
        }
        let world = self.visible_world(state);
        let [x, y, w, h] = area(c);
        frame(c, 35, 0, [x, y, w, h]);
        let mode = if !self.assign_group {
            "GROUPS"
        } else if self.selected.is_empty() {
            "CLEAR"
        } else {
            "SET"
        };
        label(c, [x + 4., y + 4., 76., 32.], mode, GOLD);
        for (digit, shortcut) in present_shortcuts(state, world).into_iter().enumerate() {
            let first = self.first_member(world, state.player, digit);
            let action = self.group_action(first, shortcut);
            let rect = cell(c, digit);
            let text = digit.to_string();
            if action == Action::Empty {
                label(c, rect, &text, MUTED);
            } else {
                button(
                    c,
                    rect,
                    cursor,
                    &text,
                    first.is_some() && self.groups[digit] == self.selected,
                );
            }
            if first.is_some() {
                c.rect(rect[0] + 5., y + 37., rect[2] - 10., 2., GOLD);
            }
            if inside(rect, cursor)
                && !self.dock.no_tips
                && self.grab.is_none()
                && !self.panning_map
                && self.drag_start.is_none()
            {
                frame(c, 35, 0, [x, y - 44., w, 42.]);
                label(
                    c,
                    [x + 8., y - 38., w - 16., 30.],
                    &action.hint(digit),
                    TEXT,
                );
            }
        }
    }

    pub(super) fn group_strip_click(
        &mut self,
        c: &Canvas,
        cursor: [f32; 2],
        which: MouseButton,
    ) -> Result<bool> {
        if !c.over_group_strip(cursor) {
            return Ok(false);
        }
        // Consume all buttons and the gaps so even an empty slot cannot
        // accidentally become a move, waypoint or construction order.
        if which == MouseButton::Left
            && let Some(state) = &self.state
            && !state.finished()
            && self.group_strip_visible(c)
            && let Some(digit) = (0..DIGITS.len()).find(|&i| inside(cell(c, i), cursor))
        {
            let world = self.visible_world(state);
            let first = self.first_member(world, state.player, digit);
            let shortcut = present_shortcuts(state, world)[digit];
            if self.group_action(first, shortcut) != Action::Empty {
                self.key(DIGITS[digit])?;
            }
        }
        Ok(true)
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::display::tests::client;
    use moon2510::{skirmish, world::UnitId};

    fn canvas(app: &App, width: u32, height: u32) -> Canvas {
        let mut c = Canvas::new(width, height);
        c.dock = Some(app.dock);
        c.group_strip = app.group_strip_visible(&c);
        c
    }

    fn center(c: &Canvas, digit: usize) -> [f32; 2] {
        let [x, y, w, h] = cell(c, digit);
        [x + w * 0.5, y + h * 0.5]
    }

    fn click(app: &mut App, digit: usize) -> Result<()> {
        let mut c = canvas(app, 1200, 740);
        let cursor = center(&c, digit);
        assert!(c.over_group_strip(cursor));
        assert!(app.dock_click(&mut c, cursor, MouseButton::Left)?);
        Ok(())
    }

    #[test]
    fn assign_recall_and_clear_every_slot_without_issuing_orders() -> Result<()> {
        let mut app = client();
        let before = app.state.as_ref().unwrap().game.save();
        let id = app.single().unwrap();
        assert!(!canvas(&app, 1200, 740).group_strip);
        app.assign_group = true;
        for i in 0..10 {
            click(&mut app, i)?;
            assert_eq!(app.groups[i], app.selected);
            assert_eq!(app.groups.iter().filter(|g| g.contains(&id)).count(), i + 1);
        }
        app.assign_group = false;
        for i in 0..10 {
            app.selected.clear();
            click(&mut app, i)?;
            assert_eq!(app.single(), Some(id));
        }
        app.assign_group = true;
        app.selected.clear();
        for i in 0..10 {
            click(&mut app, i)?;
            assert!(app.groups[i].is_empty());
        }
        app.assign_group = false;
        assert!(!canvas(&app, 1200, 740).group_strip);
        assert!(app.inputs.is_empty() && app.undo.is_empty());
        assert_eq!(app.state.as_ref().unwrap().game.save(), before);
        Ok(())
    }

    #[test]
    fn shift_recall_filters_foreign_and_stale_members_and_matches_the_keyboard() -> Result<()> {
        let mut state = client().state.unwrap();
        state.game = crate::terminal::team_fixture()?;
        let mut app = App::new(state);
        let [a, b, ally, enemy, gone] = [1, 2, 3, 4, 99].map(|v| UnitId::new(v).unwrap());
        app.groups[7] = [ally, enemy, gone].into();
        assert!(!canvas(&app, 1200, 740).group_strip);
        app.groups[7].insert(a);
        app.selected = [b].into();
        app.shift = true;
        click(&mut app, 7)?;
        assert_eq!(app.selected, [a, b].into());
        assert_eq!(app.groups[7], [a].into());
        app.shift = false;
        click(&mut app, 7)?;
        assert_eq!(app.single(), Some(a));
        Ok(())
    }

    #[test]
    fn an_unassigned_digit_preserves_its_shortcut_and_empty_cells_absorb_clicks() -> Result<()> {
        let mut state = client().state.unwrap();
        state.game = skirmish::builders(2, 12)?;
        let mut app = App::new(state);
        let builder = app.single().unwrap();
        app.groups[9].insert(builder);
        app.selected.clear();
        click(&mut app, 1)?;
        assert_eq!(app.single(), Some(builder));
        let selection = app.selected.clone();
        let mut c = canvas(&app, 800, 500);
        let [x, y, w, _] = cell(&c, 6);
        let empty = center(&c, 6);
        let live = center(&c, 9);
        for (cursor, which) in [
            ([x + w + 1., y + 8.], MouseButton::Left),
            (empty, MouseButton::Left),
            (live, MouseButton::Right),
        ] {
            assert!(app.dock_click(&mut c, cursor, which)?);
            assert_eq!(app.selected, selection);
            assert!(app.inputs.is_empty());
        }
        Ok(())
    }

    #[test]
    fn strip_is_reserved_only_when_visible_and_stays_above_the_grid() {
        let mut app = client();
        app.assign_group = true;
        for (width, height) in [(800, 500), (900, 1440), (2560, 1080)] {
            let mut c = canvas(&app, width, height);
            let state = app.state.as_ref().unwrap();
            let view = app.board_view(&c, app.visible_world(state));
            let [x, y, w, h] = area(&c);
            assert_eq!(y + h, c.board_bottom());
            assert!(view.on_board(&c, [x - 1., y + 1.]));
            assert!(view.on_board(&c, [x + 1., y - 1.]));
            assert!(!c.over_group_strip([x + 1., y + h]));
            for i in 0..10 {
                assert!(!view.on_board(&c, center(&c, i)));
            }
            app.draw_group_strip(&mut c, state, [f32::NAN; 2]);
            assert!(!c.vertices.is_empty());
            assert!(c.vertices.iter().all(|v| {
                let u = (v.pos[0] + 1.) * 0.5 * c.w;
                let v = (1. - v.pos[1]) * 0.5 * c.h;
                (x - 0.01..=x + w + 0.01).contains(&u) && (y - 0.01..=y + h + 0.01).contains(&v)
            }));
        }
        app.dock.panel = false;
        assert!(!canvas(&app, 1200, 740).group_strip);
        app.dock.panel = true;
        app.dock.menu = true;
        assert!(!canvas(&app, 1200, 740).group_strip);
        app.dock.menu = false;
        app.help_open = true;
        assert!(!canvas(&app, 1200, 740).group_strip);
        app.help_open = false;
        app.state.as_mut().unwrap().auto = true;
        assert!(!canvas(&app, 1200, 740).group_strip);
    }
}
