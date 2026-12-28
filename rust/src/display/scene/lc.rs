//! LC defense controls use the currently presented tick, including the
//! first-tick credit grant and the scripted pause before the first wave.
use super::{Canvas, GOLD, INK, Player, View, World, conquest::Guide};
use moon2510::{objective::Lc, world::Unit};

const HUMAN: Player = Player(1);

pub(super) fn labs(world: &World) -> impl Iterator<Item = &Unit> {
    world.units().filter(|u| u.lc_kind() == Some(12))
}

impl Guide {
    pub(super) fn lc(world: &World, goal: Lc, player: Player) -> Self {
        if player == Player(0) {
            let aim = goal.target();
            let target = world
                .visible_units(player)
                .filter(|u| u.lc_kind() == Some(12))
                .min_by_key(|u| u.pos().x.abs_diff(aim.x).max(u.pos().y.abs_diff(aim.y)))
                .map(Unit::pos);
            let label = if target.is_some() {
                "ATTACK RESEARCH CENTER"
            } else {
                "ADVANCE TO THE ATTACK POINT"
            };
            return Self {
                target: Some(target.unwrap_or(aim)),
                label: label.into(),
            };
        }
        let status = if world.tick() == 0 {
            "SPACE FOR STARTING CREDITS".into()
        } else if world.research_centers() < 3 {
            "RESEARCH CENTER LOST".into()
        } else if !world.units().any(|u| u.lc_kind() == Some(2)) {
            "GRID OFFLINE   CONTROLLERS LOST".into()
        } else if !goal.enabled()[1] {
            "REPEL THE ED ATTACK".into()
        } else if goal.wave() < 6 {
            let left = goal.timers()[0].saturating_sub(world.tick());
            format!("WAVE {}/6 IN {left} TICKS", goal.wave() + 1)
        } else {
            "FINAL WAVE".into()
        };
        // The direction marker tracks visible threats first. Unseen enemies
        // cannot affect this ordering or disclose their arrival locations.
        let aim = goal.target();
        let target = world
            .visible_units(HUMAN)
            .filter(|u| u.player() != HUMAN)
            .map(Unit::pos)
            .min_by_key(|p| p.x.abs_diff(aim.x).max(p.y.abs_diff(aim.y)))
            .unwrap_or(aim);
        Self {
            target: Some(target),
            label: format!("DEFEND LABS {}/3   {status}", world.research_centers()),
        }
    }
}

impl View {
    pub(super) fn mark_labs(&self, c: &mut Canvas, world: &World) {
        for lab in labs(world) {
            let ([x, y], size) = self.unit_symbol(lab);
            if !self.on_board(c, [x, y]) {
                continue;
            }
            let radius = size * 0.48;
            let width = (size * 0.05).clamp(1.5, 3.);
            for dx in [-1., 1.] {
                for dy in [-1., 1.] {
                    let corner = [x + dx * radius, y + dy * radius];
                    for (stroke, color) in [(width + 1.5, INK), (width, GOLD)] {
                        c.line(
                            corner,
                            [corner[0] - dx * size * 0.20, corner[1]],
                            stroke,
                            color,
                        );
                        c.line(
                            corner,
                            [corner[0], corner[1] - dy * size * 0.20],
                            stroke,
                            color,
                        );
                    }
                }
            }
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::{
        Result,
        display::{App, KeyCode, MouseButton, PhysicalSize, TICKS_PER_TURN, tests::client},
    };
    use moon2510::world::Command;

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_lc_lab_shortcuts_production_and_army() -> Result<()> {
        let wd = std::path::PathBuf::from(std::env::var("MOON_WD")?);
        let data = crate::Archive::open(&wd)?;
        let (mission, land) = data.mission("!ds_lcmission1")?;
        let mut state = client().state.unwrap();
        state.game =
            crate::Session::lc(land, &mission, &data.parameters()?, &data, 12)?.with_fog()?;
        state.player = Player(0);
        let mut invader = App::new(state);
        invader.key(KeyCode::Digit2)?;
        assert_eq!(invader.selected.len(), 28);
        invader.key(KeyCode::Digit4)?;
        let state = invader.state.as_ref().unwrap();
        let crate::Objective::Lc(goal) = state.game.objective() else {
            panic!()
        };
        let guide = invader.mission_guide(state).unwrap();
        assert_eq!(guide.target, Some(goal.target()));
        assert!(!guide.label.contains("RESEARCH CENTER"));
        assert!(
            state
                .game
                .world()
                .visible_units(Player(0))
                .all(|u| u.lc_kind() != Some(12))
        );
        invader.key(KeyCode::Home)?;
        let tank = invader.selected.first().copied().unwrap();
        let world = invader.state.as_ref().unwrap().game.world();
        assert_eq!(
            invader.camera.focus,
            super::super::symbol(world.unit(tank).unwrap()).0
        );
        invader.key(KeyCode::KeyS)?;
        let halt = invader.inputs;
        assert_eq!(halt.len(), 28);
        let mut state = invader.state.unwrap();
        state.player = HUMAN;
        state.remaining = 500;
        let mut app = App::new(state);
        app.key(KeyCode::Digit1)?;
        let first = app.single().unwrap();
        let world = app.state.as_ref().unwrap().game.world();
        assert_eq!(world.unit(first).unwrap().lc_kind(), Some(12));
        assert_eq!(
            app.camera.focus,
            super::super::symbol(world.unit(first).unwrap()).0
        );
        app.key(KeyCode::Digit1)?;
        assert_ne!(app.single(), Some(first));
        assert!(app.key(KeyCode::Digit2).is_err());
        app.submit()?;
        app.show_frame(TICKS_PER_TURN);
        app.key(KeyCode::Digit3)?;
        let unit = app.single().unwrap();
        let w = app.state.as_ref().unwrap().game.world();
        assert_eq!(w.credits(HUMAN), 3000);
        let ticks = w.vehicle_ticks(unit);
        let factory = w.unit(unit).unwrap();
        assert!(factory.is_factory());
        let tile = factory.tiles().find(|&p| p != factory.pos()).unwrap();
        let canvas = Canvas::new(1200, 740);
        app.cursor = app.camera.view(&canvas, w).center(tile);
        app.selected.clear();
        app.click(PhysicalSize::new(1200, 740), MouseButton::Left)?;
        assert_eq!(app.single(), Some(unit));
        app.key(KeyCode::KeyB)?;
        assert_eq!(app.inputs, [Command::Produce { unit }]);
        app.submit()?;
        // The human invader counters the script's initial advance with
        // Stop. This control test is independent of either bot's tactics.
        let game = &mut app.state.as_mut().unwrap().game;
        let mut halt = Some(halt);
        for _ in (TICKS_PER_TURN..usize::from(ticks)).step_by(TICKS_PER_TURN) {
            let mut host = crate::Host::resume(game.next_turn(), game.next_sequences())?;
            if let crate::Objective::Lc(goal) = game.objective()
                && goal.enemy_ai()
                && let Some(orders) = halt.take()
            {
                let mut source =
                    crate::OrderSource::new(crate::MachineId(0), game.next_sequences()[0])?;
                for order in orders {
                    host.submit(source.issue(order)?)?;
                }
            }
            game.advance(host.seal()?)?;
        }
        app.show_frame(TICKS_PER_TURN);
        app.key(KeyCode::Digit2)?;
        let defender = app.single().unwrap();
        let w = app.state.as_ref().unwrap().game.world();
        assert!(w.unit(defender).unwrap().building().is_none());
        assert!(w.credits(HUMAN) > 2300);
        app.key(KeyCode::Digit4)?;
        assert_eq!(app.single(), Some(defender));
        Ok(())
    }
}
