//! UCS7. The quake site is the player's original home. Targets are
//! filtered by the active client's visibility on the presented tick.
use super::{Layer, Player, World, conquest::Guide, ucs5::visible_target};
use moon2510::objective::Ucs7;

const HUMAN: Player = Player(1);
const ED: Player = Player(0);
const LC: Player = Player(2);

impl Guide {
    pub(super) fn ucs7(w: &World, goal: Ucs7, player: Player) -> Self {
        if !goal.may_order(player) {
            return Self {
                target: None,
                label: "SCRIPTED SEQUENCE   ORDERS PAUSED".into(),
            };
        }
        let seen = |side| visible_target(w, player, side, Layer::Surface);
        if player != HUMAN {
            return Self {
                target: seen(HUMAN),
                label: "DESTROY UCS BUILDINGS   4 VISIBLE TARGET".into(),
            };
        }
        let [ed, lc, ships] = goal.goals();
        if ships == 1 {
            return Self {
                target: None,
                label: "FLEET SUNK   SURVIVE THE EARTHQUAKE".into(),
            };
        }
        let fleet = goal.enabled()[2];
        let target = if fleet {
            w.visible_units(player)
                .filter(|u| u.player() == ED && u.is_ship() && u.can_attack_ground())
                .find_map(|u| u.tiles().find(|&tile| w.visible(player, tile)))
        } else if ed == 1 {
            seen(LC)
        } else if lc == 1 {
            seen(ED)
        } else {
            seen(ED).or_else(|| seen(LC))
        };
        let task = if fleet {
            "SINK ED SHIPS"
        } else if ed == 1 {
            "CLEAR LC BASE"
        } else if lc == 1 {
            "CLEAR ED BASE"
        } else {
            "CLEAR BOTH BASES"
        };
        let mut label = task.to_string();
        if let Some(home) = w.ucs7_home() {
            if !w.ucs7_has_backup() {
                label.push_str(&format!(
                    "   BUILD BEYOND RADIUS 20 FROM {},{}",
                    home.x, home.y
                ));
            } else if target.is_some() {
                label.push_str("   4 VISIBLE TARGET");
            } else {
                label.push_str("   SCOUT");
            }
        }
        Self { target, label }
    }
}

pub(super) fn help(goal: Ucs7, player: Player) -> &'static str {
    if !goal.may_order(player) {
        "SPACE ADVANCE   ENTER RUN/PAUSE   HOME CENTER"
    } else if player != HUMAN {
        "2 ARMY   4 TARGET   RMB MOVE OR ATTACK"
    } else if goal.enabled()[2] {
        "5 AIRFIELD   6 BOMBER   7 HARBOR   0 SHIP   B PRODUCE   RMB ATTACK"
    } else {
        "1 BUILDER   H BUILD HARBOR   2 ARMY   3 FACTORY   5 AIRFIELD   7 HARBOR"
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
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_ucs7_harbor_controls() -> Result<()> {
        use super::super::{Canvas, selected_text};
        use crate::display::{MouseButton, PhysicalSize, models::Models};
        use moon2510::world::{Building, Pos};
        let wd = std::path::PathBuf::from(std::env::var("MOON_WD")?);
        let data = Archive::open(&wd)?;
        let (mission, land) = data.mission("!ds_ucsmission7")?;
        let mut state = client().state.unwrap();
        state.game = Session::ucs7(land.clone(), &mission, &data.parameters()?, &data, 12)?
            .with_ucs7_cargo(5000)?
            .with_fog()?;
        state.player = HUMAN;
        let mut host = Host::new(3)?;
        let mut source =
            crate::OrderSource::new(crate::MachineId(1), state.game.next_sequences()[1])?;
        let mut advance = |game: &mut Session, orders: Vec<Command>, ticks: u64| -> Result<()> {
            for command in orders {
                host.submit(source.issue(command)?)?;
            }
            let end = game.world().tick() + ticks;
            while game.world().tick() < end {
                game.advance(host.seal()?)?;
            }
            Ok(())
        };
        advance(&mut state.game, vec![], 330)?;
        let mut app = App::new(state);
        app.key(KeyCode::Digit1)?;
        let unit = app.single().unwrap();
        assert!(app.key(KeyCode::Digit7).is_err());
        assert!(app.key(KeyCode::Digit0).is_err());
        let game = &mut app.state.as_mut().unwrap().game;
        // A dry peninsula with deep water to the east and space for a plant to the west.
        let to = Pos { x: 125, y: 163 };
        advance(game, vec![Command::Move { unit, to }], 1800)?;
        let w = game.world();
        assert_eq!(w.unit(unit).unwrap().pos(), to);
        app.key(KeyCode::Digit1)?;
        let game = &mut app.state.as_mut().unwrap().game;
        let at = Pos { x: 123, y: 163 };
        assert!(game.world().can_place(unit, Building::PowerPlant, at));
        let ticks = game
            .world()
            .construction_ticks(Building::PowerPlant)
            .unwrap();
        advance(
            game,
            vec![Command::Construct {
                unit,
                building: Building::PowerPlant,
                at,
            }],
            ticks.into(),
        )?;
        app.key(KeyCode::KeyH)?;
        assert_eq!(app.placing, Some(Building::Harbor));
        app.key(KeyCode::Backspace)?;
        let size = PhysicalSize::new(1200, 740);
        app.cursor = [441., 710.];
        app.click(size, MouseButton::Left)?;
        assert_eq!(app.placing, Some(Building::Harbor));
        let state = app.state.as_ref().unwrap();
        let at = Pos { x: 126, y: 163 };
        assert!(app.sites(state).contains(&at));
        let mut canvas = Canvas::new(size.width, size.height);
        app.cursor = app
            .camera
            .view(&canvas, app.visible_world(state))
            .center(at);
        app.frame(&mut canvas, state);
        app.click(size, MouseButton::Right)?;
        assert_eq!(
            app.inputs,
            [Command::Construct {
                unit,
                building: Building::Harbor,
                at
            }]
        );
        let game = &mut app.state.as_mut().unwrap().game;
        let ticks = game.world().construction_ticks(Building::Harbor).unwrap();
        advance(game, std::mem::take(&mut app.inputs), ticks.into())?;
        let w = game.world();
        let harbor = w.ucs7_harbor().unwrap();
        let models = Models::load(&data, game, &mission)?;
        assert!(models.resolve(w.unit(harbor).unwrap(), w).is_some());
        assert!(selected_text(w, Some(harbor), None).contains("HARBOR"));
        app.key(KeyCode::Digit7)?;
        assert_eq!(app.single(), Some(harbor));
        app.key(KeyCode::KeyB)?;
        app.cursor = [105., 710.];
        app.click(size, MouseButton::Left)?;
        assert_eq!(app.inputs, [Command::Produce { unit: harbor }; 2]);
        let game = &mut app.state.as_mut().unwrap().game;
        let ticks = game.world().vehicle_ticks(harbor);
        advance(game, std::mem::take(&mut app.inputs), ticks.into())?;
        app.key(KeyCode::Digit0)?;
        let w = app.state.as_ref().unwrap().game.world();
        let ship = w.unit(app.single().unwrap()).unwrap();
        assert!(ship.is_ship());
        assert_eq!(ship.player(), HUMAN);
        assert!(models.resolve(ship, w).is_some());
        assert!(selected_text(w, app.single(), None).contains("SHIP"));
        let first = ship.id();
        app.queue(&[Command::Move {
            unit: first,
            to: Pos { x: 135, y: 163 },
        }])?;
        let game = &mut app.state.as_mut().unwrap().game;
        advance(game, std::mem::take(&mut app.inputs), ticks.into())?;
        *game = Session::restore(land, &game.save())?;
        app.key(KeyCode::Digit0)?;
        let second = app.single().unwrap();
        assert!(second > first);
        app.key(KeyCode::Digit0)?;
        assert_eq!(app.single(), Some(first));
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_ucs7_shipment_is_private_and_follows_delivery() -> Result<()> {
        use super::super::{selected_text, shipment};
        let root = std::path::PathBuf::from(std::env::var_os("MOON_WD").unwrap());
        let data = Archive::open(&root)?;
        let (mission, land) = data.mission("!ds_ucsmission7")?;
        let mut game = Session::ucs7(land, &mission, &data.parameters()?, &data, 12)?
            .with_ucs7_cargo(1250)?
            .with_fog()?;
        let w = game.world();
        let pad = w.ucs7_pad().unwrap();
        assert!(selected_text(w, Some(pad), None).contains("LANDING ZONE"));
        assert!(
            shipment(w, HUMAN, false)
                .unwrap()
                .starts_with("1250 CR IN TRANSIT   PAD ")
        );
        assert_eq!(
            shipment(w, HUMAN, true).as_deref(),
            Some("1250 CR RETURNING")
        );
        for side in [ED, LC] {
            assert_eq!(shipment(w, side, false), None);
        }
        let mut host = Host::new(3)?;
        while game.world().tick() < 60 {
            game.advance(host.seal()?)?;
        }
        assert_eq!(
            shipment(game.world(), HUMAN, false).as_deref(),
            Some("1250 CR DELIVERED")
        );
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_ucs7_orders_follow_airfield_briefing() -> Result<()> {
        let root = std::path::PathBuf::from(std::env::var_os("MOON_WD").unwrap());
        let data = Archive::open(&root)?;
        let (mission, land) = data.mission("!ds_ucsmission7")?;
        let mut state = client().state.unwrap();
        use super::super::{factory_key, factory_line};
        use moon2510::research::{Mode, Queue};
        let params = data.parameters()?;
        state.game = Session::ucs7(land, &mission, &params, &data, 12)?;
        state.player = HUMAN;
        let (hull, gun) = params.ucs_vehicle_design(true);
        assert_eq!(factory_key(&data, &state), Some(format!("{hull} + {gun}")));
        let queue = Queue::new(1, Mode::Campaign)?;
        let d = params.ground_designs(&queue)?.next().expect("UCS design");
        state.game = state
            .game
            .with_factory_design(&params, &queue, d.ids)?
            .with_fog()?;
        state.remaining = 1000;
        state.player = ED;
        assert!(factory_key(&data, &state).is_none());
        state.player = HUMAN;
        let key = factory_key(&data, &state).unwrap();
        assert_eq!(key, format!("{} + {}", d.hull, d.weapon));
        let w = state.game.world();
        let unit = w.ucs7_airfield().unwrap();
        assert!(factory_line(w, HUMAN, unit, &key).is_none());
        let id = w
            .units()
            .find(|u| u.player() == HUMAN && u.is_factory())
            .unwrap()
            .id();
        assert_eq!(
            factory_line(w, HUMAN, id, &key),
            Some(format!("{key}   {} CR   {} TICKS", d.price(), d.ticks()))
        );
        let mut app = App::new(state);
        app.key(KeyCode::Digit5)?;
        assert_eq!(app.single(), Some(unit));
        assert!(app.key(KeyCode::Digit6).is_err());
        let game = &mut app.state.as_mut().unwrap().game;
        let mut host = Host::new(3)?;
        while game.world().tick() < 330 {
            game.advance(host.seal()?)?;
        }
        assert_eq!(game.frame(0).tick(), 326);
        app.show_frame(0);
        assert!(app.key(KeyCode::KeyB).is_err());
        app.show_frame(1);
        app.key(KeyCode::KeyB)?;
        assert_eq!(app.inputs, [Command::Produce { unit }]);
        let state = app.state.as_ref().unwrap();
        let guide = app.mission_guide(state).unwrap();
        assert!(guide.label.contains("RADIUS"));
        if let Some(p) = guide.target {
            assert!(app.visible_world(state).visible(HUMAN, p));
        }
        Ok(())
    }
}
