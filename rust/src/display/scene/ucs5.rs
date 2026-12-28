//! Guidance follows the displayed layer and perspective. The scripted
//! opening never gives a player access to a rival's camera or orders.
use super::{Layer, Player, Pos, World, conquest::Guide};
use moon2510::objective::Ucs5;

const REBELS: Player = Player(0);
const HUMAN: Player = Player(1);
const LC: Player = Player(2);

// Prefer buildings and mark a tile actually in sight, even if the
// structure's anchor lies in fog.
pub(super) fn visible_target(w: &World, viewer: Player, side: Player, layer: Layer) -> Option<Pos> {
    let origin = w
        .units()
        .find(|u| u.player() == viewer && u.layer() == layer)?
        .pos();
    w.visible_units_on(viewer, layer)
        .filter(|u| u.player() == side)
        .flat_map(|u| {
            u.tiles()
                .filter(|&p| w.visible_on(viewer, layer, p))
                .map(move |p| (u, p))
        })
        .min_by_key(|(u, p)| {
            (
                u.building().is_none(),
                origin.x.abs_diff(p.x).max(origin.y.abs_diff(p.y)),
                u.id(),
                p.y,
                p.x,
            )
        })
        .map(|(_, p)| p)
}

impl Guide {
    pub(super) fn ucs5(w: &World, goal: Ucs5, player: Player, layer: Layer) -> Self {
        let gate = goal.gate();
        let known_gate = (w.explored_on(player, layer, gate) || w.visible_on(player, layer, gate))
            .then_some(gate);
        if !goal.controls() {
            return Self {
                target: known_gate,
                label: if goal.enemy_ai() {
                    "LC INTERVENTION   ORDERS PAUSED".into()
                } else if layer == Layer::Tunnel {
                    "TUNNEL   AUTOMATIC CROSSING   L SURFACE".into()
                } else {
                    "SURFACE   AUTOMATIC OPENING   L TUNNEL".into()
                },
            };
        }
        if layer == Layer::Tunnel {
            return Self {
                target: known_gate,
                label: "TUNNEL   E ENTER GATE   L SURFACE".into(),
            };
        }
        let (side, task) = if player != HUMAN {
            (HUMAN, "FIND UCS FORCES".into())
        } else if goal.goals()[0] == 0 {
            let left = u64::from(goal.timer()).saturating_sub(w.tick());
            (REBELS, format!("DESTROY REBEL BASE   {left} TICKS"))
        } else {
            (LC, "DESTROY LC BUILDINGS".into())
        };
        let target = visible_target(w, player, side, layer);
        let hint = if target.is_some() {
            "4 TARGET"
        } else {
            "SCOUT"
        };
        Self {
            target,
            label: format!("SURFACE   {task}   {hint}"),
        }
    }
}

pub(super) fn help(goal: Ucs5, player: Player) -> &'static str {
    if !goal.controls() {
        "SPACE ADVANCE   L SWITCH LAYER   HOME CENTER"
    } else if player == HUMAN {
        "1 BUILD   RMB ORE   3 FACTORY   B TANK   E GATE   L LAYER"
    } else {
        "2 ARMY   RMB MOVE OR ATTACK   E GATE   L SWITCH LAYER"
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::{
        Archive, Objective, Result, Session,
        display::{App, KeyCode, TICKS_PER_TURN, models::Models, tests::client},
    };
    use moon2510::world::{Building, Command};

    #[test]
    fn opponents_and_layers_do_not_share_spotted_targets() -> Result<()> {
        let gate = Pos { x: 5, y: 4 };
        let at = Pos { x: 4, y: 4 };
        let land = crate::terminal::tunnel_fixture().land().clone();
        let mut w = World::new(land, 12);
        w.setup_tunnels(&[gate])?;
        w.spawn(HUMAN, at)?;
        w.spawn(REBELS, gate)?;
        w.spawn(LC, Pos { x: 28, y: 6 })?;
        w.spawn_tunnel(HUMAN, at)?;
        w.spawn_tunnel(LC, gate)?;
        w.enable_fog()?;
        assert_eq!(
            visible_target(&w, HUMAN, REBELS, Layer::Surface),
            Some(gate)
        );
        assert_eq!(visible_target(&w, HUMAN, LC, Layer::Surface), None);
        assert_eq!(visible_target(&w, HUMAN, REBELS, Layer::Tunnel), None);
        assert_eq!(visible_target(&w, HUMAN, LC, Layer::Tunnel), Some(gate));
        assert_eq!(visible_target(&w, LC, HUMAN, Layer::Surface), None);
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_ucs5_opening_crosses_gate_then_allows_construction() -> Result<()> {
        let root = std::path::PathBuf::from(std::env::var("MOON_WD")?);
        let data = Archive::open(&root)?;
        let (mission, land) = data.mission("!ds_ucsmission5")?;
        let mut state = client().state.unwrap();
        state.game = Session::ucs5(land, &mission, &data.parameters()?, &data, 12)?.with_fog()?;
        state.player = HUMAN;
        state.remaining = 4000;
        let models = Models::load(&data, &state.game, &mission)?;
        let w = state.game.world();
        for owner in [HUMAN, REBELS, LC] {
            assert!(
                w.units()
                    .any(|u| u.player() == owner && models.resolve(u, w).is_some())
            );
        }
        let mut app = App::new(state);
        let unit = app.single().unwrap();
        assert_eq!(app.camera.layer, Layer::Tunnel);
        assert!(app.queue(&[Command::Stop { unit }]).is_err());
        assert!(app.inputs.is_empty());
        let mut rebels = [false; 2];
        for _ in 0..2000 {
            let state = app.state.as_ref().unwrap();
            let Objective::Ucs5(goal) = state.game.objective() else {
                panic!()
            };
            let guide = app.mission_guide(state).unwrap();
            let w = state.game.world();
            for u in w.units().filter(|u| u.player() == REBELS) {
                if let Some(i) = w.ucs5_arrival(u) {
                    assert!(models.resolve(u, w).is_some());
                    rebels[i] = true;
                }
            }
            if let Some(at) = guide.target {
                assert!(
                    w.visible_on(HUMAN, app.camera.layer, at)
                        || at == goal.gate() && w.explored_on(HUMAN, app.camera.layer, at)
                );
            }
            if goal.controls() {
                assert!(guide.label.contains("REBEL"));
                assert_eq!(app.camera.layer, Layer::Surface);
                assert_eq!(rebels, [true; 2]);
                app.key(KeyCode::Digit2)?;
                assert!(!app.selected.is_empty());
                app.key(KeyCode::KeyL)?;
                assert_eq!(app.camera.layer, Layer::Tunnel);
                app.key(KeyCode::Digit1)?;
                assert_eq!(app.camera.layer, Layer::Surface);
                app.choose_building(Building::PowerPlant)?;
                assert!(!app.sites(app.state.as_ref().unwrap()).is_empty());
                return Ok(());
            }
            app.submit()?;
            app.show_frame(TICKS_PER_TURN);
        }
        Err("UCS5 controls did not unlock".into())
    }
}
