//! Vanguard transfer and the two named units use the presented simulation frame.
use super::{Layer, Player, World, conquest::Guide, ucs5::visible_target};
use moon2510::objective::Ucs8;

impl Guide {
    pub(super) fn ucs8(w: &World, goal: Ucs8, player: Player) -> Self {
        let seen = |p| visible_target(w, player, p, Layer::Surface);
        if !goal.may_order(player) {
            return Self {
                target: None,
                label: "SCRIPTED SEQUENCE   ORDERS PAUSED".into(),
            };
        }
        let (label, target) = match player {
            Player(0) => (
                "DEFEAT UCS AND LC",
                seen(Player(1)).or_else(|| seen(Player(2))),
            ),
            Player(1) if !w.ucs8_transferred() => ("AWAIT FANG", None),
            _ => (
                "LEAVE GOLAN FEWER THAN 10 VEHICLES AND BUILDINGS",
                seen(Player(0)),
            ),
        };
        Self {
            label: label.into(),
            target,
        }
    }
}

pub(super) fn help(goal: Ucs8, player: Player) -> &'static str {
    if !goal.may_order(player) {
        "SPACE STEP   ENTER RUN/PAUSE   HOME CENTER"
    } else if player == Player(1) {
        "1 BUILDER   2 ARMY   3 FACTORY   4 TARGET   5 COMMANDER   6 FANG"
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
    fn installed_ucs8_heroes_transfer() -> Result<()> {
        let data = Archive::open(&std::path::PathBuf::from(
            std::env::var_os("MOON_WD").unwrap(),
        ))?;
        let (m, land) = data.mission("!ds_ucsmission8")?;
        let mut state = client().state.unwrap();
        state.game = Session::ucs8(land, &m, &data.parameters()?, &data, 12)?.with_fog()?;
        state.player = Player(1);
        state.remaining = 1000;
        let mut app = App::new(state);
        let game = &mut app.state.as_mut().unwrap().game;
        let mut host = Host::new(3)?;
        while game.world().tick() < 2095 {
            game.advance(host.seal()?)?;
        }
        let heroes = game.world().ucs8_heroes();
        app.show_frame(4);
        assert!(app.key(KeyCode::Digit6).is_err());
        app.state.as_mut().unwrap().game.advance(host.seal()?)?;
        app.show_frame(0);
        app.key(KeyCode::Digit5)?;
        assert_eq!(app.single(), heroes[0]);
        app.key(KeyCode::Digit6)?;
        assert_eq!(app.single(), heroes[1]);
        app.key(KeyCode::Digit2)?;
        assert!(!app.selected.is_empty());
        assert!(app.selected.iter().all(|&id| !heroes.contains(&Some(id))));
        Ok(())
    }
}
