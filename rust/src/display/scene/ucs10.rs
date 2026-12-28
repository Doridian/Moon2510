//! ED, LC and UCS share a target but use their respective fog views.
use super::{Layer, Player, World, conquest::Guide, ucs5::visible_target};
use moon2510::objective::Ucs10;

impl Guide {
    pub(super) fn ucs10(w: &World, goal: Ucs10, player: Player) -> Self {
        let seen = |p| visible_target(w, player, p, Layer::Surface);
        if !goal.may_order(player) {
            return Self {
                target: None,
                label: "SCRIPTED SEQUENCE   ORDERS PAUSED".into(),
            };
        }
        let (label, target) = match player {
            Player(0) => (
                "DESTROY ED OR LC BASE OR UCS COMMANDER",
                seen(Player(1))
                    .or_else(|| seen(Player(2)))
                    .or_else(|| seen(Player(3))),
            ),
            _ => ("DESTROY ALL GOLAN VEHICLES AND BUILDINGS", seen(Player(0))),
        };
        Self {
            label: format!("{label}   {} TICKS", goal.remaining()),
            target,
        }
    }
}

pub(super) fn help(goal: Ucs10, player: Player) -> &'static str {
    if !goal.may_order(player) {
        "SPACE STEP   ENTER RUN/PAUSE   HOME CENTER"
    } else if player == Player(1) {
        "1 BUILDER   2 ARMY   3 FACTORY   4 TARGET   5 COMMANDER"
    } else {
        "2 ARMY   4 VISIBLE TARGET   RMB ORDER"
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
    fn installed_ucs10_commander_and_army() -> Result<()> {
        let data = Archive::open(&std::path::PathBuf::from(
            std::env::var_os("MOON_WD").unwrap(),
        ))?;
        let (m, land) = data.mission("!ds_ucsmission10")?;
        let mut state = client().state.unwrap();
        state.game = Session::ucs10(land, &m, &data.parameters()?, &data, 12)?.with_fog()?;
        state.player = Player(1);
        state.remaining = 1000;
        let mut app = App::new(state);
        let game = &mut app.state.as_mut().unwrap().game;
        let mut host = Host::new(4)?;
        while game.world().tick() < 810 {
            game.advance(host.seal()?)?;
        }
        let commander = game.world().ucs9_commander();
        app.show_frame(4);
        app.key(KeyCode::Digit5)?;
        assert_eq!(app.single(), commander);
        app.key(KeyCode::Digit3)?;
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
        app.key(KeyCode::KeyB)?;
        app.key(KeyCode::Digit1)?;
        assert!(
            app.state
                .as_ref()
                .unwrap()
                .game
                .world()
                .unit(app.single().unwrap())
                .unwrap()
                .is_builder()
        );
        Ok(())
    }
}
