//! Skirmish control groups belong to the local view, alongside the selection.
//! Ctrl (or Command on macOS) and a digit replaces a group. Assigning an
//! empty selection clears it. Shift and a digit adds the recalled units.
use super::{App, BTreeSet, KeyCode, UnitId};

const DIGITS: [KeyCode; 10] = [
    KeyCode::Digit0,
    KeyCode::Digit1,
    KeyCode::Digit2,
    KeyCode::Digit3,
    KeyCode::Digit4,
    KeyCode::Digit5,
    KeyCode::Digit6,
    KeyCode::Digit7,
    KeyCode::Digit8,
    KeyCode::Digit9,
];

pub(super) type Groups = [BTreeSet<UnitId>; DIGITS.len()];

impl App {
    // Let unassigned keys (including groups lost in combat) fall through to
    // the normal shortcuts. Use the displayed frame for casualties and gates.
    pub(super) fn group_key(&mut self, key: KeyCode) -> bool {
        let Some(index) = DIGITS.iter().position(|&code| code == key) else {
            return false;
        };
        let Some(state) = &self.state else {
            return false;
        };
        if state.game.objective() != crate::Objective::None {
            return false;
        }
        let world = state.game.frame(self.frame_index);
        let owned = |id| world.unit(id).filter(|u| u.player() == state.player);
        let group = &mut self.groups[index];
        if self.assign_group {
            group.clone_from(&self.selected);
            group.retain(|&id| owned(id).is_some_and(|u| u.layer() == self.camera.layer));
            if group.len() > 1 {
                group.retain(|&id| owned(id).is_some_and(|u| u.building().is_none()));
            }
            self.notice = Some(if group.is_empty() {
                format!("GROUP {index} CLEARED")
            } else {
                format!(
                    "GROUP {index} SAVED   {} SELECTED   SHIFT+{index} ADD",
                    group.len()
                )
            });
            return true;
        }

        group.retain(|&id| owned(id).is_some());
        let Some(first) = group.first().and_then(|&id| owned(id)) else {
            return false;
        };
        // The first survivor chooses the layer. Keep split groups intact
        // for later recalls when the rest have passed through the gate.
        let layer = first.layer();
        if first.building().is_some() {
            self.selected = [first.id()].into();
        } else {
            let mobile = |&id: &UnitId| {
                owned(id).is_some_and(|u| u.layer() == layer && u.building().is_none())
            };
            if self.shift {
                self.selected.retain(mobile);
            } else {
                self.selected.clear();
            }
            self.selected.extend(group.iter().copied().filter(mobile));
        }
        if self.camera.layer != layer {
            self.camera.layer = layer;
            self.headings.observe(world, state.player, layer);
        }
        let at = first.pos();
        self.camera.focus = [f32::from(at.x) + 0.5, f32::from(at.y) + 0.5];
        self.camera.following = None;
        self.drag_start = None;
        self.placing = None;
        self.attack_move = false;
        self.orbital = None;
        true
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::{
        Result, Session,
        display::{Building, MouseButton, PhysicalSize, tests::client},
    };
    use moon2510::{mission::Layer, skirmish};

    fn assign(app: &mut App, key: KeyCode) -> Result<()> {
        app.assign_group = true;
        app.key(key)?;
        app.assign_group = false;
        Ok(())
    }

    #[test]
    fn shift_merges_once_and_stale_or_allied_members_are_ignored() -> Result<()> {
        let mut state = client().state.unwrap();
        state.game = crate::terminal::team_fixture()?;
        let before = state.game.save();
        let mut app = App::new(state);
        let [a, b, ally, enemy, gone] = [1, 2, 3, 4, 99].map(|id| UnitId::new(id).unwrap());
        app.selected = [a, ally, enemy].into();
        assign(&mut app, KeyCode::Digit0)?;
        assert_eq!(app.groups[0], BTreeSet::from([a]));
        app.groups[0].extend([gone, ally, enemy]);
        app.selected = [b].into();
        app.shift = true;
        app.key(KeyCode::Digit0)?;
        app.key(KeyCode::Digit0)?;
        assert_eq!(app.selected, BTreeSet::from([a, b]));
        assert_eq!(app.groups[0], BTreeSet::from([a]));
        app.shift = false;
        assign(&mut app, KeyCode::Digit9)?;
        app.selected.clear();
        app.key(KeyCode::Digit9)?;
        assert_eq!(app.selected, BTreeSet::from([a, b]));
        assert!(app.inputs.is_empty() && app.undo.is_empty());
        assert_eq!(before, app.state.as_ref().unwrap().game.save());
        Ok(())
    }

    #[test]
    fn buildings_stay_singly_selected_and_recall_cancels_placement() -> Result<()> {
        let mut app = client();
        let mobile = app.single().unwrap();
        let world = app.state.as_ref().unwrap().game.world();
        let site = world
            .units()
            .find(|u| u.player() == crate::Player(0) && u.is_factory())
            .unwrap()
            .id();
        assign(&mut app, KeyCode::Digit5)?;
        app.selected = [site].into();
        assign(&mut app, KeyCode::Digit6)?;
        app.shift = true;
        app.placing = Some(Building::Base);
        app.drag_start = Some([42., 110.]);
        app.key(KeyCode::Digit5)?;
        assert!(app.placing.is_none() && app.drag_start.is_none());
        assert_eq!(app.single(), Some(mobile));
        app.key(KeyCode::Digit6)?;
        assert_eq!(app.single(), Some(site));
        Ok(())
    }

    #[test]
    fn builder_shortcuts_survive_clear_casualties_and_hud_clicks() -> Result<()> {
        let mut state = client().state.unwrap();
        state.game = skirmish::builders(2, 12)?;
        let mut app = App::new(state);
        let builder = app.single().unwrap();
        assign(&mut app, KeyCode::Digit1)?;
        app.selected.clear();
        assign(&mut app, KeyCode::Digit1)?;
        assert!(app.groups[1].is_empty());
        app.key(KeyCode::Digit1)?;
        assert_eq!(app.single(), Some(builder));
        app.groups[1].insert(UnitId::new(99).unwrap());
        app.selected.clear();
        app.key(KeyCode::Digit1)?;
        assert_eq!(app.single(), Some(builder));
        assert!(app.groups[1].is_empty());
        assign(&mut app, KeyCode::Digit1)?;
        app.selected.clear();
        app.assign_group = true;
        app.cursor = [700., 45.];
        app.click(PhysicalSize::new(1200, 740), MouseButton::Left)?;
        assert_eq!(app.single(), Some(builder));
        assert_eq!(app.groups[1], BTreeSet::from([builder]));
        Ok(())
    }

    #[test]
    fn recall_switches_layer_and_never_combines_units_across_levels() -> Result<()> {
        let mut state = client().state.unwrap();
        state.game = Session::new(crate::terminal::tunnel_fixture(), 2)?;
        let mut app = App::new(state);
        let ground = app.single().unwrap();
        assign(&mut app, KeyCode::Digit1)?;
        app.key(KeyCode::KeyL)?;
        let tunnel = UnitId::new(2).unwrap();
        app.selected = [ground, tunnel].into();
        assign(&mut app, KeyCode::Digit2)?;
        assert_eq!(app.groups[2], BTreeSet::from([tunnel]));
        app.shift = true;
        app.key(KeyCode::Digit1)?;
        assert_eq!(app.camera.layer, Layer::Surface);
        assert_eq!(app.single(), Some(ground));
        app.key(KeyCode::Digit2)?;
        assert_eq!(app.camera.layer, Layer::Tunnel);
        assert_eq!(app.single(), Some(tunnel));
        Ok(())
    }
}
