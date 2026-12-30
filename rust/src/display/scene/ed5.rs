//! ED5 guidance follows the displayed tick, including the two changes
//! in command availability during the ambush and constructor briefing.
use super::{Player, Pos, World, conquest::Guide};
use moon2510::{objective::Ed5, world::Unit};

const HUMAN: Player = Player(1);

// Never point to a hidden HQ or to the script's private wave destination.
// A visible corner of a building need not expose its anchor.
fn threat(world: &World, viewer: Player, buildings: bool) -> Option<Pos> {
    let hq = world.ed5_hq()?;
    world
        .visible_units(viewer)
        .filter(|u| world.hostile(viewer, u.player()))
        .flat_map(|u| {
            u.tiles()
                .filter(|&p| world.visible(viewer, p))
                .map(move |p| (u, p))
        })
        .min_by_key(|(u, p)| {
            (
                u.building().is_some() != buildings,
                !hq.contains(&u.id()),
                u.id(),
                p.y,
                p.x,
            )
        })
        .map(|(_, p)| p)
}

impl Guide {
    pub(super) fn ed5(world: &World, goal: Ed5, player: Player) -> Self {
        let side = match player {
            Player(0) => "REBELS",
            HUMAN => "ED 5",
            _ => "ALLIES",
        };
        if !goal.may_order(player) {
            return Self {
                target: None,
                label: format!("{side}   BRIEFING   ORDERS PAUSED"),
            };
        }
        if player == HUMAN && !goal.contact() {
            // The scout waypoint triggers the ambush. It gives no unit data.
            return Self {
                target: goal.point(3),
                label: "ED 5   SCOUT THE SOUTHERN BASE".into(),
            };
        }
        let buildings = goal.enemy_ai();
        let target = threat(world, player, buildings);
        let label = match player {
            Player(0) => "REBELS   ATTACK THE ALLIANCE".into(),
            Player(2) => "ALLIES   DEFEND YOUR BASE".into(),
            _ if !world.ed5_switched() => "ED 5   AMBUSH".into(),
            _ if !buildings => "ED 5   STOP THE AMBUSH   PROTECT ALLIES".into(),
            _ => {
                let remaining = u64::from(goal.timer()).saturating_sub(world.tick());
                format!("ED 5   DESTROY REBEL BASE   WAVE IN {remaining}")
            }
        };
        Self { target, label }
    }
}

pub(super) fn help(goal: Ed5, player: Player, selected: Option<&Unit>) -> &'static str {
    if !goal.may_order(player) {
        "SPACE ADVANCE   ENTER RUN/PAUSE   HOME CENTER"
    } else if player != HUMAN {
        "2 ARMY   3 SUPPORT   5 VISIBLE TARGET   RMB MOVE OR ATTACK"
    } else if !goal.contact() {
        "2 ARMY   5 SCOUT POINT   RMB MOVE"
    } else if let Some(hint) = super::ed1::economy_help(selected) {
        hint
    } else if selected.is_some_and(Unit::is_carrier) {
        "RMB MINE TO HAUL   4 NEXT CARRIER   S STOP"
    } else if goal.enemy_ai() {
        "1 BUILD   6 FACTORY   B TANK   2 ARMY   5 VISIBLE TARGET"
    } else {
        "2 ARMY   5 VISIBLE TARGET   RMB MOVE OR ATTACK"
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::{
        Archive, Host, Result, Session,
        display::{App, KeyCode, TICKS_PER_TURN, tests::client},
    };
    use moon2510::world::Command;

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_ed5_orders_unlock_at_the_displayed_tick() -> Result<()> {
        let dir = std::path::PathBuf::from(std::env::var_os("MOON_WD").unwrap());
        let data = Archive::open(&dir)?;
        let (mission, land) = data.mission("!ds_edmission5")?;
        let mut state = client().state.unwrap();
        state.game = Session::ed5(land, &mission, &data.parameters()?, &data, 12)?.with_fog()?;
        state.remaining = 100;
        state.player = HUMAN;
        let mut app = App::new(state);
        app.key(KeyCode::Digit2)?;
        assert_eq!(app.selected.len(), 20);
        let unit = *app.selected.first().unwrap();
        let stop = Command::Stop { unit };
        assert!(app.queue(&[stop]).is_err());

        let mut host = Host::new(3)?;
        let state = app.state.as_mut().unwrap();
        for _ in (0..380).step_by(TICKS_PER_TURN) {
            state.game.advance(host.seal()?)?;
        }
        assert_eq!(state.game.frame(0).tick(), 376);
        app.show_frame(0);
        assert!(app.queue(&[stop]).is_err());
        assert!(app.inputs.is_empty());
        app.show_frame(1);
        app.queue(&[stop])?;
        assert_eq!(app.inputs, [stop]);
        app.key(KeyCode::Digit5)?;
        let state = app.state.as_ref().unwrap();
        let scout = mission.point(3).unwrap();
        let w = app.visible_world(state);
        assert_eq!(
            app.mission_guide(state).unwrap().target,
            Some(Pos {
                x: scout.x,
                y: scout.y
            })
        );
        assert_eq!(threat(w, HUMAN, true), None);

        // Allied support units have their own camera and selection cycle.
        app.state.as_mut().unwrap().player = Player(2);
        app.key(KeyCode::Digit3)?;
        let state = app.state.as_ref().unwrap();
        let support = app
            .visible_world(state)
            .unit(app.single().unwrap())
            .unwrap();
        assert_eq!(support.player(), Player(2));
        assert!(support.weapon_damage().is_none());
        assert_eq!(app.mission_guide(state).unwrap().target, None);
        Ok(())
    }
}
