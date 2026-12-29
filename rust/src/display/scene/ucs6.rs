//! The convoy has a neutral owner until the ED base falls. Only reveal
//! live truck positions to a player who can see them or owns them.
use super::{Layer, Player, World, conquest::Guide, ucs5::visible_target};
use moon2510::objective::Ucs6;

const HUMAN: Player = Player(1);
const ED: Player = Player(0);
const LC: Player = Player(2);

impl Guide {
    pub(super) fn ucs6(w: &World, goal: Ucs6, player: Player) -> Self {
        let remaining = u64::from(goal.timer()).saturating_sub(w.tick());
        let target = |enemy| visible_target(w, player, enemy, Layer::Surface);
        if player != HUMAN {
            return Self {
                target: target(HUMAN),
                label: if goal.may_order(player) {
                    "FIND UCS FORCES   4 VISIBLE TARGET".into()
                } else {
                    "SCRIPTED MOVEMENT   ORDERS PAUSED".into()
                },
            };
        }
        if goal.goals().contains(&2) {
            return Self {
                target: None,
                label: "OBJECTIVE FAILED".into(),
            };
        }
        if !goal.convoy() {
            let builder = w.units().find(|u| u.player() == HUMAN && u.is_builder());
            return Self {
                target: builder.map(|u| u.pos()),
                label: if goal.controls() {
                    format!("BUILD AN ARMY   DO NOT SCOUT   {remaining} TICKS")
                } else {
                    "PREPARE FOR THE CONVOY   ORDERS PAUSED".into()
                },
            };
        }
        if !goal.transferred() {
            if !goal.controls() {
                return Self {
                    target: target(Player(3))
                        .or_else(|| w.ucs6_point(6).filter(|&at| w.explored(player, at))),
                    label: "CONVOY IN TRANSIT   ORDERS PAUSED".into(),
                };
            }
            return Self {
                target: target(ED),
                label: format!("DESTROY ED BUILDINGS   {remaining} TICKS"),
            };
        }
        let trucks = w.ucs6_trucks().into_iter().flatten().count();
        let task = if goal.timer() == 0 {
            "PROTECT THE CONVOY".into()
        } else {
            format!("DESTROY LC   {remaining} TICKS")
        };
        Self {
            target: target(LC),
            label: format!("{task}   {trucks} TRUCKS   KEEP 3"),
        }
    }
}

pub(super) fn help(goal: Ucs6, player: Player) -> &'static str {
    if !goal.may_order(player) {
        "SPACE ADVANCE   HOME CENTER   ARROWS PAN"
    } else if player != HUMAN {
        "2 ARMY   4 TARGET   RMB MOVE OR ATTACK"
    } else if goal.transferred() {
        "2 ARMY   4 TARGET   5 TRUCKS   RMB MOVE   S STOP"
    } else {
        "1 BUILDER   RMB ORE   2 ARMY   3 FACTORY   B TANK   4 TARGET"
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::{
        Archive, Host, Result, Session,
        display::{App, KeyCode, TICKS_PER_TURN, tests::client},
    };
    use moon2510::world::{Building, Command};

    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_ucs6_delays_orders_and_keeps_rival_locations_private() -> Result<()> {
        let root = std::path::PathBuf::from(std::env::var("MOON_WD")?);
        let data = Archive::open(&root)?;
        let (mission, land) = data.mission("!ds_ucsmission6")?;
        let mut state = client().state.unwrap();
        state.game = Session::ucs6(land, &mission, &data.parameters()?, &data, 12)?.with_fog()?;
        state.player = HUMAN;
        state.remaining = 100;
        let mut app = App::new(state);
        app.key(KeyCode::Digit1)?;
        let unit = app.single().unwrap();
        assert!(app.queue(&[Command::Stop { unit }]).is_err());
        assert!(app.inputs.is_empty());
        let mut host = Host::new(3)?;
        let state = app.state.as_mut().unwrap();
        for _ in (0..205).step_by(TICKS_PER_TURN) {
            state.game.advance(host.seal()?)?;
        }
        assert_eq!(state.game.frame(2).tick(), 203);
        app.show_frame(2);
        assert!(app.queue(&[Command::Stop { unit }]).is_err());
        app.show_frame(3);
        app.key(KeyCode::KeyZ)?;
        assert_eq!(app.placing, Some(Building::LandingZone));
        app.key(KeyCode::Backspace)?;
        app.queue(&[Command::Stop { unit }])?;
        assert_eq!(app.inputs, [Command::Stop { unit }]);
        let state = app.state.as_ref().unwrap();
        let guide = app.mission_guide(state).unwrap();
        assert!(guide.label.contains("DO NOT SCOUT"));
        assert_eq!(
            guide.target,
            Some(state.game.world().unit(unit).unwrap().pos())
        );
        for rival in [ED, LC] {
            app.state.as_mut().unwrap().player = rival;
            assert_eq!(
                app.mission_guide(app.state.as_ref().unwrap())
                    .unwrap()
                    .target,
                None
            );
        }
        app.state.as_mut().unwrap().player = HUMAN;
        assert!(app.key(KeyCode::Digit5).is_err());
        app.choose_building(Building::PowerPlant)?;
        assert!(!app.sites(app.state.as_ref().unwrap()).is_empty());
        Ok(())
    }
}
