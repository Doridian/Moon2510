//! Allied raiders share a goal. Each player's targeting shortcut uses
//! that side's own sight, even while the script is showing the attack.
use super::{Canvas, GOLD, INK, Player, Pos, UnitId, World, conquest::Guide};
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

// The board and minimap use the same marks while a courier is selected.
pub(super) struct SupplyMark {
    pub(super) at: Pos,
    label: &'static str,
    color: u32,
}

impl SupplyMark {
    pub(super) fn draw(&self, c: &mut Canvas, [x, y]: [f32; 2], scale: f32) {
        let d = 5.5 * scale;
        c.rect(x - d, y - d, d * 2., d * 2., INK);
        c.text(
            x - 4. * scale,
            y - 4. * scale,
            self.label,
            scale,
            self.color,
        );
    }
}

pub(super) fn marks(w: &World, p: Player, courier: Option<UnitId>) -> Vec<SupplyMark> {
    if p != HUMAN || courier.and_then(|id| w.ed7_payload(id)).is_none() {
        return Vec::new();
    }
    let depot = w.ed7_depot();
    w.units()
        .filter(|u| u.player() == p)
        .filter_map(|u| {
            let id = u.id();
            let (label, color) = if Some(id) == depot {
                ("D", 0x8edaff)
            } else if w.ed7_stock(id)? == [0, 0] {
                return None;
            } else if w.ed7_empty(id, false) || w.ed7_empty(id, true) {
                ("!", 0xff7964)
            } else {
                ("+", GOLD)
            };
            Some(SupplyMark {
                at: u.pos(),
                label,
                color,
            })
        })
        .collect()
}

pub(super) fn help(w: &World, goal: Ed7, p: Player, selected: Option<&Unit>) -> &'static str {
    if !goal.may_order(p) {
        "SPACE ADVANCE   ENTER RUN/PAUSE   HOME CENTER"
    } else if p != HUMAN {
        "2 ARMY   3 SUPPORT   5 VISIBLE TARGET   RMB MOVE OR ATTACK"
    } else if selected.is_some_and(|u| w.ed7_payload(u.id()).is_some()) {
        if w.ed7_depot().is_some() {
            "SHIFT+RMB WITHIN 2 TILES   + TOP UP   ! DRY   BLUE D DEPOT"
        } else {
            "SHIFT+RMB WITHIN 2 TILES   + TOP UP   ! DRY   DEPOT LOST"
        }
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

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_ed7_courier_selection_depot_mark_and_move_orders() -> Result<()> {
        use crate::display::{MouseButton, PhysicalSize};
        use moon2510::world::Command;
        let dir = std::path::PathBuf::from(std::env::var("MOON_WD")?);
        let data = Archive::open(&dir)?;
        let (mission, land) = data.mission("!ds_edmission7")?;
        let mut state = client().state.unwrap();
        state.player = HUMAN;
        state.game = Session::ed7(land, &mission, &data.parameters()?, &data, 12)?.with_fog()?;
        let w = state.game.world();
        let depot = w.unit(w.ed7_depot().unwrap()).unwrap().pos();
        let couriers: Vec<_> = w
            .units()
            .filter_map(|u| w.ed7_payload(u.id()).map(|_| u.id()))
            .collect();
        assert_eq!(couriers.len(), 2);
        let icons = marks(w, HUMAN, Some(couriers[0]));
        assert_eq!(icons.len(), 1);
        assert_eq!(icons[0].label, "D");
        assert_eq!(icons[0].at, depot);
        assert!(marks(w, HUMAN, None).is_empty());
        assert!(marks(w, Player(0), Some(couriers[0])).is_empty());
        let mut host = Host::new(3)?;
        while state.game.world().tick() < 880 {
            state.game.advance(host.seal()?)?;
        }
        let mut app = App::new(state);
        app.key(KeyCode::Digit6)?;
        for &unit in couriers.iter().chain(couriers.first()) {
            app.key(KeyCode::Digit9)?;
            assert_eq!(app.single(), Some(unit));
        }
        let state = app.state.as_ref().unwrap();
        let w = app.visible_world(state);
        let selected = app.single();
        let courier = w.unit(couriers[0]).unwrap();
        assert!(
            crate::terminal::ed7_supply(w, courier, HUMAN)
                .unwrap()
                .starts_with("COURIER LOAD")
        );
        assert!(crate::terminal::ed7_supply(w, courier, Player(2)).is_none());
        let crate::Objective::Ed7(goal) = state.game.frame_objective(app.frame_index) else {
            unreachable!()
        };
        assert!(help(w, goal, HUMAN, w.unit(selected.unwrap())).contains("SHIFT+RMB WITHIN 2"));
        assert!(!help(w, goal, Player(2), Some(courier)).contains("DEPOT"));
        let tank = w
            .units()
            .find(|u| w.ed7_stock(u.id()).is_some())
            .unwrap()
            .pos();
        let size = PhysicalSize::new(1200, 740);
        for to in [depot, tank] {
            let state = app.state.as_ref().unwrap();
            let mut c = Canvas::new(size.width, size.height);
            app.camera.focus = [f32::from(to.x) + 0.5, f32::from(to.y) + 0.5];
            app.cursor = app.camera.view(&c, app.visible_world(state)).center(to);
            app.frame(&mut c, state);
            app.shift = true;
            app.click(size, MouseButton::Right)?;
            assert_eq!(
                app.inputs,
                [Command::Move {
                    unit: couriers[0],
                    to
                }]
            );
            app.key(KeyCode::Backspace)?;
        }
        Ok(())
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
