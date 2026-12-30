//! ED Lost Souls mission 1. The first landmark is the scripted base area.
//! Once secured, direct the player to the new builder and then their mine.
use super::{Building, Canvas, GOLD, INK, PAPER, Player, World, conquest::Guide};
use moon2510::{objective::Ed1, world::Unit};

const HUMAN: Player = Player(1);
pub(super) fn target_box(world: &World) -> [f32; 4] {
    let right = if world.ed2()
        || world.ed4()
        || world.ed5()
        || world.ed6()
        || world.ed7()
        || world.ed8()
        || world.ed9()
        || world.ed10()
    {
        super::ed2::FACTORY_BOX[0] - 8.
    } else {
        630.
    };
    [24., 35., right - 24., 23.]
}

impl Guide {
    pub(super) fn ed1(world: &World, goal: Ed1) -> Self {
        let base = goal.base();
        if goal.goals()[0] == 0 {
            let count = world
                .visible_units(HUMAN)
                .filter(|u| u.player() != HUMAN && u.is_outpost())
                .count();
            return Self {
                target: Some(base),
                label: format!(
                    "ED 1  LC BASE {},{}   {count} STRUCTURES IN SIGHT",
                    base.x, base.y
                ),
            };
        }
        let (name, at, progress) = if let Some(mine) = world
            .units()
            .find(|u| u.player() == HUMAN && u.building() == Some(Building::Mine))
        {
            let status = crate::terminal::mine_status(world, mine, HUMAN).unwrap_or_default();
            ("MINE", mine.pos(), status)
        } else if let Some(builder) = world
            .units()
            .find(|u| u.player() == HUMAN && u.is_builder())
        {
            ("BUILDER", builder.pos(), String::new())
        } else {
            ("BASE", base, String::new())
        };
        Self {
            target: Some(at),
            label: format!(
                "ED 1  {name} {},{}  {progress}  {}/50000 CR",
                at.x,
                at.y,
                world.credits(HUMAN)
            ),
        }
    }

    pub(super) fn draw_ed_target(&self, c: &mut Canvas, world: &World) {
        let [x, y, w, h] = target_box(world);
        c.rect(x, y, w, h, 0x263541);
        c.rect(x, y, 25., h, GOLD);
        c.text(x + 7., y + 6., "5", 1.48, INK);
        c.text(
            x + 35.,
            y + 6.,
            &self.label,
            ((w - 44.) / (9. * self.label.len() as f32)).min(1.36),
            PAPER,
        );
    }
}

pub(super) fn next_build_step(world: &World) -> &'static str {
    let built = |kind| {
        world
            .units()
            .any(|u| u.player() == HUMAN && u.building() == Some(kind))
    };
    if !built(Building::PowerPlant) {
        "P POWER NEAR ORE"
    } else if (world.ed2() || world.ed5()) && !built(Building::Factory) {
        "F FACTORY NEAR POWER"
    } else if !built(Building::Base) {
        "H BASE NEAR POWER"
    } else if !built(Building::Mine) {
        "M MINE NEAR ORE"
    } else if !built(Building::Refinery) {
        "R REFINERY NEAR MINE"
    } else {
        "3 BASE   B ADD CARRIER"
    }
}

pub(super) fn economy_help(selected: Option<&Unit>) -> Option<&'static str> {
    match selected.filter(|u| u.player() == HUMAN)?.building()? {
        Building::Mine => {
            Some("DIG 160 + LIFT 32 POWERED TICKS   READY LOADS CAN BE COLLECTED WITHOUT POWER")
        }
        Building::Refinery => {
            Some("EACH LOAD PAYS 5 CR PER POWERED TICK FOR 50 TICKS   THEN 1 TICK TO CLOSE")
        }
        _ => None,
    }
}

pub(super) fn help(world: &World, selected: Option<&Unit>, goal: Ed1) -> &'static str {
    if goal.goals()[0] == 0 {
        "2 ARMY   5 LC BASE   RMB MOVE OR ATTACK   DESTROY ALL LC STRUCTURES"
    } else if !world
        .units()
        .any(|u| u.player() == HUMAN && u.building() == Some(Building::Mine))
    {
        if world.units().any(|u| u.player() == HUMAN && u.is_builder()) {
            "1 BUILDER   P POWER   H BASE   M MINE NEAR ORE   R REFINERY"
        } else {
            "BUILDER LOST   2 ARMY   5 BASE"
        }
    } else if selected.is_some_and(Unit::is_carrier) {
        "5 FIND MINE   RMB MINE TO HAUL   4 NEXT CARRIER   S STOP"
    } else {
        "1 BUILD   3 BASE   B ADD CARRIER   4 CARRIER   RMB MINE"
    }
}

#[cfg(test)]
mod tests {
    use super::super::builders::shortcut_box;
    use super::*;
    use crate::{
        Match, Result,
        display::{
            App, KeyCode, MouseButton, PhysicalSize,
            tests::{client, markers},
        },
    };
    use moon2510::world::{Command, Pos};

    fn installed() -> Result<Match> {
        let wd = std::path::PathBuf::from(std::env::var("MOON_WD")?);
        let data = crate::Archive::open(&wd)?;
        let (mission, land) = data.mission("!ds_edmission1")?;
        let mut state = client().state.unwrap();
        state.game =
            crate::Session::ed1(land, &mission, &data.parameters()?, &data, 12)?.with_fog()?;
        state.player = HUMAN;
        state.remaining = 10000;
        Ok(state)
    }

    fn click(app: &mut App, [x, y, w, h]: [f32; 4]) -> Result<()> {
        let c = Canvas::new(800, 500);
        app.cursor = [(x + w / 2.) * c.scale, (y + h / 2.) * c.scale];
        app.click(PhysicalSize::new(800, 500), MouseButton::Left)
    }

    fn order(app: &mut App, at: Pos) -> Result<()> {
        let c = Canvas::new(800, 500);
        let world = app.visible_world(app.state.as_ref().unwrap());
        app.cursor = app.camera.view(&c, world).center(at).map(|v| v * c.scale);
        app.click(PhysicalSize::new(800, 500), MouseButton::Right)
    }

    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_army_and_objective_clicks_keep_fog_and_selection() -> Result<()> {
        let state = installed()?;
        let crate::Objective::Ed1(goal) = state.game.objective() else {
            panic!()
        };
        let base = goal.base();
        let mut app = App::new(state);
        for key in [KeyCode::Digit1, KeyCode::Digit3, KeyCode::Digit4] {
            assert!(app.key(key).is_err());
        }
        click(&mut app, shortcut_box(1))?;
        let army = app.selected.clone();
        assert_eq!(army.len(), 20);
        let start = app.camera.focus;
        let target = target_box(app.state.as_ref().unwrap().game.world());
        click(&mut app, target)?;
        let state = app.state.as_ref().unwrap();
        assert!(
            app.mission_guide(state)
                .unwrap()
                .label
                .contains("0 STRUCTURES IN SIGHT")
        );
        assert_eq!(markers(&app), (true, true));
        let target = app.camera.focus;
        assert_eq!(target, [base.x as f32 + 0.5, base.y as f32 + 0.5]);
        app.key(KeyCode::Digit2)?;
        assert_eq!(app.camera.focus, start);
        app.key(KeyCode::Digit5)?;
        assert_eq!(app.camera.focus, target);
        assert_eq!(app.selected, army);
        order(&mut app, base)?;
        assert_eq!(app.inputs.len(), 20);
        assert!(
            app.inputs
                .iter()
                .all(|cmd| matches!(cmd, Command::Move { .. }))
        );
        Ok(())
    }

    #[cfg(not(debug_assertions))]
    #[test]
    #[ignore = "release only, set MOON_WD to the installed WDFiles directory"]
    fn installed_mining_shortcuts_after_the_assault() -> Result<()> {
        let mut state = installed()?;
        // Let both bots play until the mining route is ready for orders.
        while !state.finished() && state.game.world().tick() < 40_000 {
            let w = state.game.world();
            if w.units().any(|u| u.is_carrier())
                && w.units().any(|u| u.building() == Some(Building::Refinery))
            {
                break;
            }
            state.advance(crate::automatic_orders(&state.game, HUMAN))?;
        }
        let mut app = App::new(state);
        app.key(KeyCode::Digit1)?;
        let builder = app.single().unwrap();
        click(&mut app, shortcut_box(2))?;
        let base = app.single().unwrap();
        app.key(KeyCode::KeyB)?;
        assert_eq!(app.inputs, [Command::Produce { unit: base }]);
        click(&mut app, shortcut_box(3))?;
        let carrier = app.single().unwrap();
        app.key(KeyCode::Digit5)?;
        let state = app.state.as_ref().unwrap();
        let w = state.game.world();
        assert!(w.unit(builder).unwrap().is_builder());
        assert!(w.unit(carrier).unwrap().is_carrier());
        let site = w
            .units()
            .find(|u| u.building() == Some(Building::Mine))
            .unwrap();
        let mine = site.pos();
        let refinery = w.units().find(|u| u.building() == Some(Building::Refinery));
        assert!(economy_help(Some(site)).is_some_and(|s| s.contains("DIG 160 + LIFT 32")));
        assert!(economy_help(refinery).is_some_and(|s| s.contains("5 CR PER POWERED TICK")));
        assert!(economy_help(w.unit(carrier)).is_none());
        let guide = app.mission_guide(state).unwrap();
        assert_eq!(guide.target, Some(mine));
        let status = crate::terminal::mine_status(w, site, HUMAN).ok_or("missing mine status")?;
        assert!(guide.label.contains(&status));
        assert!(
            guide
                .label
                .contains(&format!("{}/50000 CR", w.credits(HUMAN)))
        );
        assert!(crate::terminal::mine_status(w, site, Player(0)).is_none());
        assert!(crate::terminal::refinery_status(w, HUMAN).is_none());
        let before = w.income(HUMAN);
        let step_ticks = usize::from(w.diagonal_ticks(w.unit(carrier).unwrap()));
        order(&mut app, mine)?;
        assert_eq!(
            app.inputs.last(),
            Some(&Command::Harvest {
                unit: carrier,
                at: mine
            })
        );
        // One full mine cycle, twenty timed steps for hauling, then a sale tick.
        let limit = usize::from(World::ED_MINE_TICKS) + 20 * step_ticks + 1;
        for _ in (0..limit).step_by(crate::display::TICKS_PER_TURN) {
            app.submit()?;
            app.show_frame(crate::display::TICKS_PER_TURN);
            let state = app.state.as_ref().unwrap();
            let earned = state.game.world().income(HUMAN);
            if earned > before {
                let world = state.game.world();
                let (loads, paid) = world.ed_refining().ok_or("missing active sale")?;
                // Even adjacent docks must wait a full cycle for the next load.
                assert_eq!(loads, 1);
                assert_eq!(earned - before, u32::from(paid) * 5);
                let status = crate::terminal::refinery_status(world, HUMAN)
                    .ok_or("missing refinery status")?;
                assert!(status.contains(&format!("REFINERY  {loads} LOAD")));
                assert!(status.contains(&format!("  {paid}/50 TICKS  +5 CR/T")));
                assert!(crate::terminal::refinery_status(world, Player(0)).is_none());
                assert!(
                    app.mission_guide(state)
                        .unwrap()
                        .label
                        .contains(&format!("{}/50000 CR", world.credits(HUMAN)))
                );
                return Ok(());
            }
        }
        Err("carrier did not deliver ore".into())
    }
}
