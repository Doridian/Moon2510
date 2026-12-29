//! Allied raiders share a goal. Each player's targeting shortcut uses
//! that side's own sight, even while the script is showing the attack.
use super::{Player, World, conquest::Guide};
use moon2510::{objective::Ed7, world::Unit};

const HUMAN: Player = Player(1);

impl Guide {
    pub(super) fn ed7(w: &World, m: Ed7, p: Player) -> Self {
        if !m.may_order(p) {
            return Self {
                target: None,
                label: "ED 7   SCRIPTED SEQUENCE   ORDERS PAUSED".into(),
            };
        }
        let target = w
            .visible_units(p)
            .filter(|u| w.hostile(p, u.player()))
            .filter_map(|u| {
                let at = u.tiles().find(|&at| w.visible(p, at))?;
                let preferred = if p == HUMAN {
                    u.airborne()
                } else {
                    u.building().is_some()
                };
                Some((!preferred, u.id(), at))
            })
            .min()
            .map(|(_, _, at)| at);
        let label = if p != HUMAN {
            "DESTROY ALL DEFENDING ED STRUCTURES".into()
        } else if m.countdown() == 0 {
            "KEEP A BUILDING   REDUCE RAIDERS BELOW TEN".into()
        } else {
            let sites = w
                .units()
                .filter(|u| u.player() == HUMAN && u.building().is_some())
                .count();
            format!(
                "HOLD THE DAM   {sites} BUILDINGS   {}T TO LAST WAVE",
                m.countdown()
            )
        };
        Self { label, target }
    }
}

pub(super) fn help(goal: Ed7, p: Player, selected: Option<&Unit>) -> &'static str {
    if !goal.may_order(p) {
        "SPACE ADVANCE   ENTER RUN/PAUSE   HOME CENTER"
    } else if p != HUMAN {
        "2 ARMY   3 SUPPORT   5 VISIBLE TARGET   RMB MOVE OR ATTACK"
    } else if selected.is_some_and(Unit::is_carrier) {
        "RMB MINE TO HAUL   4 CARRIER   S STOP"
    } else {
        "2 ARMY   4 CARRIER   5 THREAT   6 FACTORY   B PRODUCE"
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::{
        Archive, Host, Result, Session,
        display::{App, KeyCode, tests::client},
    };

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_ed7_orders_follow_the_displayed_briefing() -> Result<()> {
        production(false)?;
        production(true)
    }

    fn production(custom: bool) -> Result<()> {
        use moon2510::research::{Mode, Queue};
        let dir = std::path::PathBuf::from(std::env::var_os("MOON_WD").unwrap());
        let data = Archive::open(&dir)?;
        let (mission, land) = data.mission("!ds_edmission7")?;
        let mut state = client().state.unwrap();
        let params = data.parameters()?;
        state.game = Session::ed7(land, &mission, &params, &data, 12)?;
        let (label, price) = if custom {
            let queue = Queue::new(2, Mode::Campaign)?;
            let design = params.ground_designs(&queue)?.next().unwrap();
            state.game = state
                .game
                .with_factory_design(&params, &queue, design.ids)?;
            (
                format!("{} + {}", design.hull, design.weapon),
                design.price(),
            )
        } else {
            ("EDUHT3 + EDWHL3 + EDWSR3".into(), 2600)
        };
        state.game = state.game.with_fog()?;
        state.player = Player(0);
        assert!(super::super::factory_key(&data, &state).is_none());
        state.player = HUMAN;
        assert_eq!(super::super::factory_key(&data, &state), Some(label));
        let mut app = App::new(state);
        let mut host = Host::new(3)?;
        let game = &mut app.state.as_mut().unwrap().game;
        while game.world().tick() < 880 {
            game.advance(host.seal()?)?;
        }
        app.show_frame(1);
        app.key(KeyCode::Digit6)?;
        assert!(app.key(KeyCode::KeyB).is_err());
        app.show_frame(2);
        app.key(KeyCode::KeyB)?;
        let state = app.state.as_ref().unwrap();
        let w = app.visible_world(state);
        assert_eq!(w.tick(), 878);
        assert_eq!(app.planned_cost(w), price);
        if let Some(at) = app.mission_guide(state).unwrap().target {
            assert!(w.visible(HUMAN, at));
        }
        app.key(KeyCode::Digit2)?;
        assert!(!app.selected.is_empty());
        Ok(())
    }
}
