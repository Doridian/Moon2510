//! Native pointers use the visible hit, never a second search through fog.
//! Animation follows local draws, including while paused.
use super::{App, Canvas, Kind, Match};
use crate::display::selection::can_fire;
use moon2510::world::Unit;
use std::collections::BTreeMap;
use winit::{
    event_loop::ActiveEventLoop,
    window::{CursorIcon, CustomCursor, Window},
};

#[derive(Default)]
pub(in crate::display) struct Pointer {
    cache: BTreeMap<(Kind, usize), CustomCursor>,
    active: Option<(Kind, usize)>,
    tick: u64,
}

impl Pointer {
    pub(in crate::display) fn update(
        &mut self,
        events: &ActiveEventLoop,
        window: &Window,
        c: &Canvas,
    ) {
        let Some(cursors) = c
            .interface
            .as_ref()
            .filter(|_| !c.dock.is_some_and(|dock| dock.system_cursor))
            .and_then(|ui| ui.cursors.as_ref())
        else {
            if self.active.take().is_some() {
                window.set_cursor(CursorIcon::Default);
            }
            return;
        };
        let tick = self.tick;
        self.tick = self.tick.wrapping_add(1);
        let kind = c.cursor_kind;
        let key = (kind, cursors.frame(kind, tick));
        if self.active == Some(key) {
            return;
        }
        let cursor = match self.cache.entry(key) {
            std::collections::btree_map::Entry::Occupied(entry) => entry.into_mut(),
            std::collections::btree_map::Entry::Vacant(entry) => {
                let Some(image) = cursors.image(kind, tick) else {
                    return;
                };
                let [width, height] = image.size;
                let [x, y] = image.hotspot;
                let Ok(source) = CustomCursor::from_rgba(image.rgba.clone(), width, height, x, y)
                else {
                    return;
                };
                entry.insert(events.create_custom_cursor(source))
            }
        };
        window.set_cursor(cursor.clone());
        self.active = Some(key);
    }
}

impl App {
    pub(in crate::display) fn order_cursor(&self, state: &Match, hit: Option<&Unit>) -> Kind {
        if self.help_open
            || self.bookmarks.open
            || self.dock.menu
            || self.save_dialog.is_some()
            || self.options.is_some()
            || self.dock.leave == super::Leave::Confirm
            || self.viewing_results()
            || !self.map_order_available(state)
        {
            return Kind::Pointer;
        }
        let world = self.visible_world(state);
        if self.shift
            || self.assign_group
            || self.advance.is_some()
            || self.single().is_some_and(|id| world.can_rally(id))
        {
            return Kind::Move;
        }
        let Some(enemy) = hit.filter(|u| u.player() != state.player) else {
            return Kind::Move;
        };
        if world.hostile(state.player, enemy.player())
            && self
                .selected
                .iter()
                .filter_map(|&id| world.unit(id))
                .any(|u| {
                    u.player() == state.player
                        && u.layer() == self.camera.layer
                        && can_fire(world, u, enemy)
                })
        {
            Kind::Attack
        } else {
            Kind::Blocked
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn visible_target_respects_forced_terrain_and_modal_input() {
        let mut app = crate::display::tests::client();
        let state = app.state.as_ref().unwrap();
        let world = state.game.world();
        let tank = world
            .units()
            .find(|u| u.player() == state.player && world.can_attack_move(u.id()))
            .unwrap();
        let enemy = world
            .units()
            .find(|u| world.hostile(state.player, u.player()) && can_fire(world, tank, u))
            .unwrap();
        app.selected = [tank.id()].into();
        assert_eq!(app.order_cursor(state, None), Kind::Move);
        assert_eq!(app.order_cursor(state, Some(enemy)), Kind::Attack);
        app.shift = true;
        assert_eq!(app.order_cursor(state, Some(enemy)), Kind::Move);
        app.shift = false;
        app.help_open = true;
        assert_eq!(app.order_cursor(state, Some(enemy)), Kind::Pointer);
        app.help_open = false;
        app.selected.clear();
        assert_eq!(app.order_cursor(state, Some(enemy)), Kind::Pointer);
    }
}
