//! ED6. The dam markers come from the script after the briefing. Before
//! then only visible enemy tiles can be used as attack markers.
use super::{Player, World, conquest::Guide};
use moon2510::{objective::Ed6, world::Unit};

const HUMAN: Player = Player(1);

impl Guide {
    pub(super) fn ed6(world: &World, goal: Ed6, player: Player) -> Self {
        if !goal.may_order(player) {
            return Self {
                target: None,
                label: "ED 6   SCRIPTED SEQUENCE   ORDERS PAUSED".into(),
            };
        }
        if player != HUMAN {
            let target = world
                .visible_units(player)
                .filter(|u| u.player() == HUMAN)
                .filter_map(|u| {
                    let pos = u.tiles().find(|&p| world.visible(player, p))?;
                    Some((world.ed6_arrival(u) != Some(3), u.id(), pos))
                })
                .min()
                .map(|(_, _, pos)| pos);
            return Self {
                target,
                label: "ED 6   PROTECT THE DAM   STOP THE TRUCKS".into(),
            };
        }
        let count = world.ed6_trucks().into_iter().flatten().count();
        if goal.goals()[0] == 1 {
            let parked = world.ed6_parked();
            let target = parked
                .iter()
                .position(|&full| !full)
                .and_then(|i| world.ed6_point(7 + i));
            let label = if let Some(p) = target {
                format!(
                    "7 TRUCK   PARK AT {},{}   {}/2 IN PLACE",
                    p.x,
                    p.y,
                    parked.iter().filter(|&&b| b).count()
                )
            } else {
                "HOLD BOTH TRUCKS IN PLACE".into()
            };
            return Self { target, label };
        }
        let target = world
            .visible_units(player)
            .filter(|u| u.player() == Player(0) && u.building().is_some())
            .find_map(|u| u.tiles().find(|&p| world.visible(player, p)));
        let action = if !world
            .units()
            .any(|u| u.player() == HUMAN && u.building().is_none() && u.can_attack_ground())
        {
            "6 FACTORY   B PRODUCE TANKS"
        } else if target.is_some() {
            "DESTROY P0 BUILDINGS"
        } else {
            "SCOUT FOR P0 BUILDINGS"
        };
        Self {
            target,
            label: format!("ED 6   {action}   {count} TRUCKS"),
        }
    }
}

pub(super) fn help(goal: Ed6, player: Player, selected: Option<&Unit>) -> &'static str {
    if !goal.may_order(player) {
        "SPACE ADVANCE   ENTER RUN/PAUSE   HOME CENTER"
    } else if player != HUMAN {
        "2 ARMY   3 SUPPORT   5 VISIBLE TARGET   RMB MOVE OR ATTACK"
    } else if let Some(hint) = super::ed1::economy_help(selected) {
        hint
    } else if goal.goals()[0] == 1 {
        "7 NEXT TRUCK   5 NEXT SITE   PARK ONE TRUCK AT EACH MARKER"
    } else if selected.is_some_and(Unit::is_factory) {
        "B PRODUCE TANK   2 ARMY   5 TARGET   7 TRUCK   KEEP TWO ALIVE"
    } else if selected.is_some_and(Unit::is_carrier) {
        "RMB MINE TO HAUL   4 NEXT CARRIER   S STOP"
    } else {
        "1 BUILD   2 ARMY   5 TARGET   6 FACTORY   7 TRUCK   KEEP TWO ALIVE"
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::{
        Archive, Host, Result, Session,
        display::{App, KeyCode, tests::client},
    };
    use moon2510::world::Command;

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_ed6_cycle_trucks_and_respect_briefing() -> Result<()> {
        let dir = std::path::PathBuf::from(std::env::var_os("MOON_WD").unwrap());
        let data = Archive::open(&dir)?;
        let (mission, land) = data.mission("!ds_edmission6")?;
        let mut state = client().state.unwrap();
        state.game = Session::ed6(land, &mission, &data.parameters()?, &data, 12)?.with_fog()?;
        state.remaining = 100;
        state.player = HUMAN;
        let trucks = state.game.world().ed6_trucks().map(Option::unwrap);
        let mut app = App::new(state);
        app.key(KeyCode::Digit6)?;
        assert!(
            app.state
                .as_ref()
                .unwrap()
                .game
                .world()
                .unit(app.single().unwrap())
                .unwrap()
                .is_factory()
        );
        for truck in trucks.into_iter().chain([trucks[0]]) {
            app.key(KeyCode::Digit7)?;
            assert_eq!(app.single(), Some(truck));
        }
        let mut host = Host::new(3)?;
        let game = &mut app.state.as_mut().unwrap().game;
        while game.world().tick() < 65 {
            game.advance(host.seal()?)?;
        }
        assert_eq!(game.frame(2).tick(), 63);
        let stop = Command::Stop { unit: trucks[0] };
        app.show_frame(2);
        assert!(app.queue(&[stop]).is_err());
        app.show_frame(3);
        app.queue(&[stop])?;
        let state = app.state.as_ref().unwrap();
        let world = app.visible_world(state);
        if let Some(at) = app.mission_guide(state).unwrap().target {
            assert!(world.visible(HUMAN, at));
            assert!(
                world
                    .visible_units(HUMAN)
                    .any(|u| u.player() == Player(0) && u.tiles().any(|tile| tile == at))
            );
        }
        Ok(())
    }
}
