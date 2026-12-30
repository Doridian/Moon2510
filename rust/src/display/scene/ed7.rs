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

// A tank needs the depots. Only couriers need to see other units' requests.
const POWERED: u32 = 0x8edaff;
const OFFLINE: u32 = 0x8b8b8b;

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

pub(super) fn marks(w: &World, p: Player, selected: Option<UnitId>) -> Vec<SupplyMark> {
    let Some(selected) = selected.filter(|_| p == HUMAN && (w.ed7() || w.ed10())) else {
        return Vec::new();
    };
    let courier = w.supply_payload(selected).is_some();
    let depots = w.supply_depots();
    if !courier && !depots.contains(&selected) && w.supply_stock(selected).is_none() {
        return Vec::new();
    }
    w.units()
        .filter(|u| u.player() == p)
        .filter_map(|u| {
            let id = u.id();
            let (label, color) = if depots.contains(&id) {
                ("D", if w.powered(id) { POWERED } else { OFFLINE })
            } else if !courier || w.supply_stock(id)? == [0, 0] {
                return None;
            } else if w.supply_empty(id, false) || w.supply_empty(id, true) {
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

pub(super) fn supply_help(w: &World, p: Player, selected: Option<&Unit>) -> Option<&'static str> {
    let unit = selected?;
    if p != HUMAN || unit.player() != p {
        return None;
    }
    let depots = w.supply_depots();
    let id = unit.id();
    if w.supply_payload(id).is_some() {
        return Some(if depots.is_empty() {
            "SHIFT+RMB WITHIN 2 TILES   + TOP UP   ! DRY   DEPOT LOST"
        } else {
            "SHIFT+RMB WITHIN 2 TILES   + TOP UP   ! DRY   BLUE D REFILL   GRAY D OFFLINE"
        });
    }
    if !depots.is_empty() && (depots.contains(&id) || w.supply_stock(id).is_some()) {
        return Some("PARK BESIDE BLUE D FOR 21 TICKS TO REARM   GRAY D OFFLINE");
    }
    None
}

pub(super) fn help(w: &World, goal: Ed7, p: Player, selected: Option<&Unit>) -> &'static str {
    if !goal.may_order(p) {
        "SPACE ADVANCE   ENTER RUN/PAUSE   HOME CENTER"
    } else if p != HUMAN {
        "2 ARMY   3 SUPPORT   5 VISIBLE TARGET   RMB MOVE OR ATTACK"
    } else if let Some(hint) = supply_help(w, p, selected) {
        hint
    } else if let Some(hint) = super::ed1::economy_help(selected) {
        hint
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
        courier_controls(7, 2, 1, 880)
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_ed10_courier_selection_depot_marks_and_move_orders() -> Result<()> {
        courier_controls(10, 8, 2, 1325)
    }

    fn courier_controls(map: u8, planes: usize, sites: usize, ready: u64) -> Result<()> {
        use crate::display::{MouseButton, PhysicalSize};
        use moon2510::world::Command;
        let dir = std::path::PathBuf::from(std::env::var("MOON_WD")?);
        let data = Archive::open(&dir)?;
        let (mission, land) = data.mission(&format!("!ds_edmission{map}"))?;
        let mut state = client().state.unwrap();
        state.player = HUMAN;
        state.game = if map == 7 {
            Session::ed7(land, &mission, &data.parameters()?, &data, 12)?
        } else {
            Session::ed10(land, &mission, &data.parameters()?, &data, 12)?
        }
        .with_fog()?;
        let w = state.game.world();
        let depots: Vec<_> = w
            .supply_depots()
            .into_iter()
            .map(|id| w.unit(id).unwrap().pos())
            .collect();
        assert_eq!(depots.len(), sites);
        let couriers: Vec<_> = w
            .units()
            .filter_map(|u| w.supply_payload(u.id()).map(|_| u.id()))
            .collect();
        assert_eq!(couriers.len(), planes);
        let icons = marks(w, HUMAN, Some(couriers[0]));
        assert_eq!(icons.len(), sites);
        for (icon, id) in icons.into_iter().zip(w.supply_depots()) {
            assert_eq!(icon.label, "D");
            assert_eq!(w.unit(id).unwrap().pos(), icon.at);
            assert_eq!(icon.color, if w.powered(id) { POWERED } else { OFFLINE });
            assert_eq!(marks(w, HUMAN, Some(id)).len(), sites);
            assert!(marks(w, Player(0), Some(id)).is_empty());
        }
        let tank = w
            .units()
            .find(|u| w.supply_stock(u.id()).is_some())
            .unwrap();
        assert_eq!(marks(w, HUMAN, Some(tank.id())).len(), sites);
        assert!(marks(w, Player(0), Some(tank.id())).is_empty());
        assert!(
            supply_help(w, HUMAN, Some(tank))
                .unwrap()
                .contains("21 TICKS")
        );
        assert!(supply_help(w, Player(0), Some(tank)).is_none());
        assert!(marks(w, HUMAN, None).is_empty());
        assert!(marks(w, Player(0), Some(couriers[0])).is_empty());
        let mut host = Host::new(state.game.next_sequences().len() as u8)?;
        while state.game.world().tick() < ready {
            state.game.advance(host.seal()?)?;
        }
        let mut app = App::new(state);
        app.selected.clear();
        for &unit in couriers.iter().chain(couriers.first()) {
            app.key(KeyCode::Digit9)?;
            assert_eq!(app.single(), Some(unit));
        }
        let state = app.state.as_ref().unwrap();
        let w = app.visible_world(state);
        let selected = app.single();
        let courier = w.unit(couriers[0]).unwrap();
        assert!(
            super::super::supply_or_sales(w, HUMAN, Some(courier))
                .unwrap()
                .starts_with("COURIER LOAD")
        );
        assert!(super::super::supply_or_sales(w, Player(0), Some(courier)).is_none());
        assert!(
            supply_help(w, HUMAN, Some(courier))
                .unwrap()
                .contains("SHIFT+RMB WITHIN 2")
        );
        assert!(supply_help(w, Player(0), Some(courier)).is_none());
        if let crate::Objective::Ed7(goal) = state.game.frame_objective(app.frame_index) {
            assert!(help(w, goal, HUMAN, w.unit(selected.unwrap())).contains("SHIFT+RMB WITHIN 2"));
            assert!(!help(w, goal, Player(2), Some(courier)).contains("DEPOT"));
        }
        let tank = w
            .units()
            .find(|u| w.supply_stock(u.id()).is_some())
            .unwrap()
            .pos();
        let size = PhysicalSize::new(1200, 740);
        for to in depots.into_iter().chain([tank]) {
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
        app.shift = false;
        assert!(app.key(KeyCode::KeyC).is_err());
        app.key(KeyCode::Digit3)?;
        let base = app.single().unwrap();
        let before = app.state.as_ref().unwrap().game.save();
        app.key(KeyCode::KeyB)?;
        assert!(app.key(KeyCode::KeyC).is_err());
        app.key(KeyCode::Backspace)?;
        let order = Command::ProduceCourier { unit: base };
        app.key(KeyCode::KeyC)?;
        assert_eq!(app.inputs, [order]);
        assert!(app.key(KeyCode::KeyB).is_err());
        assert!(app.key(KeyCode::KeyC).is_err());
        let state = app.state.as_ref().unwrap();
        let w = state.game.world();
        assert_eq!(app.planned_cost(w), 800);
        assert_eq!(app.available(w, HUMAN), w.credits(HUMAN) - 800);
        app.frame(&mut Canvas::new(size.width, size.height), state);
        assert!(state.game.save() == before);

        // The third panel undoes the planned order. The second orders it again.
        app.cursor = [520., 710.];
        app.click(size, MouseButton::Left)?;
        assert!(app.inputs.is_empty());
        app.cursor = [310., 710.];
        app.click(size, MouseButton::Left)?;
        assert_eq!(app.inputs, [order]);
        let game = &mut app.state.as_mut().unwrap().game;
        let mut source = crate::OrderSource::new(crate::MachineId(1), game.next_sequences()[1])?;
        host.submit(source.issue(app.inputs.pop().unwrap())?)?;
        game.advance(host.seal()?)?;
        let w = game.world();
        assert!(w.courier_queued(base));
        assert!(super::super::selected_text(w, Some(base), None).contains("COURIER"));
        let models = crate::display::models::Models::load(&data, game, &mission)?;
        let original = models.resolve(w.unit(couriers[0]).unwrap(), w).unwrap();
        while game.world().tick() < ready + 300 {
            game.advance(host.seal()?)?;
        }
        let w = game.world();
        assert!(!w.courier_queued(base));
        let new = w
            .units()
            .find(|u| w.supply_payload(u.id()).is_some() && !couriers.contains(&u.id()))
            .unwrap();
        assert_eq!(models.resolve(new, w), Some(original));
        let id = new.id();
        app.selected = [*couriers.last().unwrap()].into();
        app.key(KeyCode::Digit9)?;
        assert_eq!(app.single(), Some(id));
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
