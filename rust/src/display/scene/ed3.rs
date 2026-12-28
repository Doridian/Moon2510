//! ED rescue and escort. Repair is an ordinary move to a free tile next
//! to the building. The simulation starts repairs when the crew is idle.
use super::{Canvas, GOLD, INK, Player, Unit, UnitId, World, conquest::Guide};
use crate::display::App;
use moon2510::{objective::Ed3, world::Command};
use std::collections::BTreeSet;

impl Guide {
    pub(super) fn ed3(world: &World, goal: Ed3) -> Self {
        let (target, label) = crate::terminal::escort_goal(world, goal);
        Self { target, label }
    }
}

impl App {
    pub(in crate::display) fn repair_orders(&self, world: &World, target: &Unit) -> Vec<Command> {
        let mut avoid: Vec<_> = self
            .inputs
            .iter()
            .filter_map(|order| match order {
                Command::Move { unit, to } if !self.selected.contains(unit) => Some(*to),
                _ => None,
            })
            .collect();
        self.selected
            .iter()
            .filter_map(|&unit| {
                let to = world.repair_position(world.unit(unit)?, target, &avoid)?;
                avoid.push(to);
                Some(Command::Move { unit, to })
            })
            .collect()
    }
}

pub(super) fn highlight(w: &World, u: &Unit) -> Option<u32> {
    if w.ed3_allied(u) {
        Some(if w.disabled(u) { 0xff9061 } else { 0x7de8bd })
    } else if w.truck(u) {
        Some(GOLD)
    } else if w.repairer(u) {
        Some(0x7de8bd)
    } else {
        None
    }
}

// A diamond marks the convoy. A plus marks repair crews. Allied
// structures show a check or a warning even with the 3D models disabled.
pub(super) fn symbol(c: &mut Canvas, w: &World, u: &Unit, [x, y]: [f32; 2], size: f32) {
    let Some(color) = highlight(w, u) else { return };
    let d = (size * 0.18).clamp(4., 9.);
    let x = x + size * 0.32;
    let y = y - size * 0.23;
    c.rect(x - d, y - d, 2. * d, 2. * d, INK);
    let a = 0.65 * d;
    if w.repairer(u) {
        c.rect(x - a, y - 1., a * 2., 2., color);
        c.rect(x - 1., y - a, 2., a * 2., color);
    } else if w.truck(u) {
        c.tri([x - a, y], [x + a, y], [x, y - a], color);
        c.tri([x - a, y], [x + a, y], [x, y + a], color);
    } else if w.disabled(u) {
        c.rect(x - 1., y - a, 2., a, color);
        c.rect(x - 1., y + a * 0.45, 2., 2., color);
    } else {
        let mid = [x - a * 0.3, y + a * 0.55];
        c.line([x - a, y], mid, 2., color);
        c.line(mid, [x + a, y - a * 0.6], 2., color);
    }
}

pub(super) fn help(w: &World, player: Player, selected: &BTreeSet<UnitId>) -> &'static str {
    let mut units = selected.iter().filter_map(|&id| w.unit(id));
    if player != Player(1) {
        "RMB MOVE OR ATTACK   S STOP"
    } else if units.clone().any(|u| w.repairer(u)) {
        "RMB FRIENDLY BUILDING   IDLE CREWS REPAIR NEARBY"
    } else if units.any(|u| w.truck(u)) {
        "5 EXIT   RMB MOVE   KEEP FOUR TRUCKS WITHIN 15 TILES"
    } else {
        "1 REPAIR CREWS   2 ARMY   3 CONVOY   4 NEXT ALLY   5 GOAL"
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::{
        Result,
        display::{Canvas, KeyCode, MouseButton, PhysicalSize, tests::client},
    };

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_ed3_repairs_are_ordinary_moves() -> Result<()> {
        let data = crate::Archive::open(std::path::Path::new(&std::env::var("MOON_WD")?))?;
        let (mission, land) = data.mission("!ds_edmission3")?;
        let (game, _) =
            crate::Session::ed3_with_roster(land, &mission, &data.parameters()?, &data, 12)?;
        let mut state = client().state.unwrap();
        state.game = game.with_fog()?;
        state.player = Player(1);
        state.remaining = 500;
        let mut app = App::new(state);
        app.key(KeyCode::Digit2)?;
        assert_eq!(app.selected.len(), 10);
        assert!(app.key(KeyCode::Digit1).is_err());
        assert!(app.key(KeyCode::Digit3).is_err());
        let mut ids = BTreeSet::new();
        for _ in 0..3 {
            app.key(KeyCode::Digit4)?;
            ids.insert(app.single().unwrap());
        }
        assert_eq!(ids.len(), 3);
        let mut state = app.state.take().unwrap();
        while state.game.world().tick() < 2000
            && !state
                .game
                .world()
                .units()
                .any(|u| state.game.world().repairer(u))
        {
            state.advance(crate::automatic_orders(&state.game, state.player))?;
        }
        let mut app = App::new(state);
        app.key(KeyCode::Digit1)?;
        assert_eq!(app.selected.len(), 5);
        app.key(KeyCode::Digit5)?;
        let state = app.state.as_ref().unwrap();
        let world = app.visible_world(state);
        let guide = app.mission_guide(state).unwrap();
        assert!(guide.label.contains("REPAIR ALLIES") && guide.label.contains("T LEFT"));
        let target = world.unit_at(guide.target.unwrap()).unwrap();
        assert!(world.ed3_allied(target) && world.disabled(target));
        let mut canvas = Canvas::new(1200, 740);
        let view = app.camera.view(&canvas, world);
        let at = view.center(target.pos());
        symbol(&mut canvas, world, target, at, 22.);
        assert!(!canvas.vertices.is_empty());
        app.cursor = at;
        app.click(PhysicalSize::new(1200, 740), MouseButton::Right)?;
        let mut tiles = BTreeSet::new();
        for &order in &app.inputs {
            let Command::Move { unit, to } = order else {
                panic!()
            };
            assert!(app.selected.contains(&unit) && tiles.insert(to));
        }
        assert!(tiles.len() > 1);
        app.key(KeyCode::Backspace)?;
        assert!(app.inputs.is_empty());
        Ok(())
    }
}
