//! Mission guidance reads the same presented tick as the units on the board.
//! Script landmarks remain visible in fog. Assault markers require sight.
use super::{Canvas, GOLD, KeyCode, Objective, Player, Pos, World};
use crate::{Match, Result, display::App};
use moon2510::objective::Conquest;
use moon2510::world::Unit;

const HUMAN: Player = Player(1);

pub(super) fn army(w: &World, player: Player) -> impl Iterator<Item = &Unit> {
    w.units().filter(move |u| {
        u.player() == player
            && u.building().is_none()
            && w.lc4_arrival(u) != Some(0)
            && w.ucs9_commander() != Some(u.id())
            && !(w.ucs8() && w.ucs8_heroes().contains(&Some(u.id())))
            && u.range() > 0
            && u.weapon_damage().is_some()
    })
}

pub(in crate::display) struct Guide {
    pub(super) target: Option<Pos>,
    pub(super) label: String,
}

impl Guide {
    fn new(w: &World, goal: Conquest) -> Self {
        let goals = goal.goals();
        let (target, label) = if goals[0] == 0 {
            let at = goal.base();
            let line = if w.explored(HUMAN, at) {
                "BASE SCOUTED   AWAITING BUILDER".into()
            } else {
                format!("SCOUT {},{} TO UNLOCK BUILDER", at.x, at.y)
            };
            (Some(at), line)
        } else if goals[2] == 0 {
            let own = || w.units().filter(|u| u.player() == HUMAN);
            let builder = own().find(|u| u.is_builder()).map(Unit::pos);
            let buildings = own().filter(|u| u.building().is_some()).count();
            let line = if buildings >= 5 {
                "5 STRUCTURES   AWAITING CONFIRMATION".into()
            } else if builder.is_none() {
                "BUILDER LOST   CONSTRUCTION BLOCKED".into()
            } else {
                format!("BUILD FIVE STRUCTURES   {buildings}/5   POWER FACTORIES WITH A PLANT")
            };
            (builder, line)
        } else if !goal.enemy_ai() {
            let at = goal.contact();
            (
                Some(at),
                format!("INTERCEPT REINFORCEMENTS AT {},{}", at.x, at.y),
            )
        } else {
            return Self::assault(w);
        };
        Self { target, label }
    }

    fn assault(w: &World) -> Self {
        let origin = army(w, HUMAN)
            .next()
            .or_else(|| w.units().find(|u| u.player() == HUMAN))
            .map(Unit::pos);
        let mut count = 0;
        let target = w
            .visible_units(HUMAN)
            .filter(|u| u.player() != HUMAN && !u.is_dormant())
            .inspect(|_| count += 1)
            .map(|u| origin.map_or(u.pos(), |at| u.closest_tile(at)))
            .min_by_key(|p| origin.map(|o| o.x.abs_diff(p.x).max(o.y.abs_diff(p.y))));
        let label = if target.is_some() {
            format!("DESTROY ENEMY FORCE   {count} IN SIGHT")
        } else {
            "SCOUT FOR ENEMY VEHICLES AND BUILDINGS".into()
        };
        Self { target, label }
    }
}

impl App {
    pub(in crate::display) fn mission_guide(&self, state: &Match) -> Option<Guide> {
        let world = self.visible_world(state);
        if state.player != HUMAN
            && !world.lc()
            && !world.ucs5()
            && !world.ucs6()
            && !world.ucs7()
            && !world.ucs8()
            && !world.ucs9()
            && !world.ucs10()
            && !world.ed5()
            && !world.ed6()
            && !world.ed7()
            && !world.ed8()
            && !world.ed9()
            && !world.ed10()
        {
            return None;
        }
        match state.game.frame_objective(self.frame_index) {
            Objective::Ucs5(goal) if goal.outcome().is_none() => {
                Some(Guide::ucs5(world, goal, state.player, self.camera.layer))
            }
            Objective::Ucs6(goal) if goal.outcome().is_none() => {
                Some(Guide::ucs6(world, goal, state.player))
            }
            Objective::Ucs10(goal) if goal.outcome().is_none() => {
                Some(Guide::ucs10(world, goal, state.player))
            }
            Objective::Ucs9(goal) if goal.outcome().is_none() => {
                Some(Guide::ucs9(world, goal, state.player))
            }
            Objective::Ucs8(goal) if goal.outcome().is_none() => {
                Some(Guide::ucs8(world, goal, state.player))
            }
            Objective::Ucs7(goal) if goal.outcome().is_none() => {
                Some(Guide::ucs7(world, goal, state.player))
            }
            Objective::Siege(goal) if goal.outcome().is_none() => {
                let own = || world.units().filter(|u| u.player() == HUMAN);
                Some(match goal.goals() {
                    [0, _] => {
                        let target = own().find(|u| u.is_builder()).map(Unit::pos);
                        let built = own().filter(|u| u.building().is_some()).count();
                        Guide {
                            target,
                            label: format!(
                                "BUILD FIVE STRUCTURES   {built}/5   MINE ORE WITH TANKS"
                            ),
                        }
                    }
                    [_, 0] => {
                        let mut guide = Guide::assault(world);
                        guide.label = "DESTROY THE ED BASE   RIGHT CLICK ORE TO FUND TANKS".into();
                        guide
                    }
                    _ => Guide {
                        target: Some(goal.gate()),
                        label: "CONVOY TO TUNNELS   4 GATE   L SWITCH VIEW".into(),
                    },
                })
            }
            Objective::Conquest(goal) if goal.outcome().is_none() => Some(Guide::new(world, goal)),
            Objective::Ed4(goal) if goal.outcome().is_none() => Some(Guide::ed4(world, goal)),
            Objective::Ed10(g) if g.outcome().is_none() => Some(if !g.may_order(state.player) {
                Guide {
                    target: None,
                    label: "ED 10   BRIEFING".into(),
                }
            } else if state.player != HUMAN {
                Guide {
                    target: None,
                    label: "LC   DEFEND YOUR BASE".into(),
                }
            } else {
                Guide::assault(world)
            }),
            Objective::Ed9(g) if g.outcome().is_none() => {
                let (target, label) = if !g.may_order(state.player) {
                    (None, "ED 9   ORDERS PAUSED".to_owned())
                } else if state.player != Player(1) {
                    (None, "LC   HOLD THE LINE".to_owned())
                } else if g.enabled()[2] {
                    (
                        world.ed9_point(2),
                        "ED 9   PARK SUPPORT BESIDE HQ".to_owned(),
                    )
                } else {
                    let n = world.ed9_positioned().into_iter().filter(|b| *b).count();
                    (
                        world.ed9_point(25),
                        format!("ED 9   7 RADAR   5 TARGET   {n}/2 READY"),
                    )
                };
                Some(Guide { target, label })
            }
            Objective::Ed8(g) if g.outcome().is_none() => {
                let (target, task) = if !g.may_order(state.player) {
                    (None, "ORDERS PAUSED".to_owned())
                } else if state.player != Player(1) {
                    (None, "DEFEND THE BASE".to_owned())
                } else if g.enabled()[2] {
                    let (mut taken, mut next) = (0, None);
                    for at in (10..14).filter_map(|i| world.ed8_point(i)) {
                        if world
                            .visible_unit_at(state.player, at)
                            .is_some_and(|u| u.player() == state.player)
                        {
                            taken += 1;
                        } else if next.is_none() {
                            next = Some(at);
                        }
                    }
                    (next, format!("PARK SUPPORT BESIDE RCC   {taken}/4"))
                } else {
                    let target = world
                        .visible_units(state.player)
                        .filter(|u| u.player() == Player(0) && u.building().is_some())
                        .find_map(|u| u.tiles().find(|&p| world.visible(state.player, p)));
                    (target, "DESTROY P0 BUILDINGS".to_owned())
                };
                Some(Guide {
                    target,
                    label: format!("ED 8   {task}   {} TICKS", g.countdown()),
                })
            }
            Objective::Ed6(goal) if goal.outcome().is_none() => {
                Some(Guide::ed6(world, goal, state.player))
            }
            Objective::Ed7(goal) if goal.outcome().is_none() => {
                Some(Guide::ed7(world, goal, state.player))
            }
            Objective::Ed5(goal) if goal.outcome().is_none() => {
                Some(Guide::ed5(world, goal, state.player))
            }
            Objective::Ed3(goal) if goal.outcome().is_none() && !goal.goals().contains(&2) => {
                Some(Guide::ed3(world, goal))
            }
            Objective::Ed2(goal) if goal.goals()[0] == 0 => Some(Guide::ed2(world, goal)),
            Objective::Ed1(goal) if goal.goals()[1] == 0 => Some(Guide::ed1(world, goal)),
            Objective::Lc6(goal) if goal.outcome().is_none() => {
                Some(Guide::lc6(world, goal, state.player))
            }
            Objective::TutorialLc(g) => {
                let (target, label) = if state.player != HUMAN {
                    (
                        None,
                        if g.enemy_ai() {
                            "DEFEND YOUR SHIPS"
                        } else {
                            "AWAITING UCS ACTIVATION"
                        }
                        .into(),
                    )
                } else if !g.enabled(world.tick())[0] {
                    (
                        world.tutorial_lc_home(),
                        format!("EXPLORE   CONTROLLER IN {} TICKS", 603 - world.tick()),
                    )
                } else {
                    let label = match g.completed() {
                        0 => "P   PLACE A SOLAR CONTROLLER".into(),
                        1 => format!(
                            "V   SOLAR PANELS NEAR CONTROLLER   {}/4",
                            world.units().filter(|u| u.lc_kind() == Some(23)).count()
                        ),
                        2 => "A   PLACE A BATTERY".into(),
                        3 => "F   PLACE A FACTORY".into(),
                        4 => "M   PLACE A MINE NEAR ORE".into(),
                        5 => format!(
                            "SELECT FACTORY   B TRAIN TANKS   {}/{}",
                            army(world, HUMAN).count(),
                            g.tank_target()
                        ),
                        _ => g.hint().to_uppercase(),
                    };
                    (
                        if g.completed() < 6 {
                            world.tutorial_lc_home()
                        } else {
                            world
                                .visible_units(HUMAN)
                                .find(|u| u.is_ship())
                                .map(Unit::pos)
                        },
                        label,
                    )
                };
                Some(Guide { target, label })
            }
            Objective::Lc7(goal) if goal.outcome().is_none() => {
                Some(Guide::lc7(world, goal, state.player))
            }
            Objective::Lc8(goal) if goal.outcome().is_none() => {
                Some(Guide::lc8(world, goal, state.player))
            }
            Objective::Lc9(goal) if goal.outcome().is_none() => {
                Some(Guide::lc9(world, goal, state.player))
            }
            Objective::Lc10(goal) if goal.outcome().is_none() => {
                Some(Guide::lc10(world, goal, state.player))
            }
            Objective::Lc5(goal) if goal.outcome().is_none() => {
                Some(Guide::lc5(world, goal, state.player))
            }
            Objective::Lc4(goal) if goal.outcome().is_none() => {
                Some(Guide::lc4(world, goal, state.player))
            }
            Objective::Lc3(goal) if goal.outcome().is_none() => {
                Some(Guide::lc3(world, goal, state.player))
            }
            Objective::Lc2(goal) if goal.outcome().is_none() => {
                Some(Guide::lc2(world, goal, state.player))
            }
            Objective::Lc(goal) if goal.outcome().is_none() => {
                Some(Guide::lc(world, goal, state.player))
            }
            _ => None,
        }
    }

    pub(super) fn mission_header(&self, c: &mut Canvas, w: &World, guide: &Guide, player: Player) {
        if w.ed_campaign() {
            guide.draw_ed_target(c, w);
            if super::builders::ed_factory(w, player) {
                super::ed2::factory_button(c, w);
            }
        } else {
            let mode = if w.tutorial_lc() {
                if player == HUMAN { "LC" } else { "UCS" }
            } else if w.lc7() {
                if player == HUMAN { "LC 7" } else { "ED" }
            } else if w.lc6() {
                if player == HUMAN { "LC 6" } else { "UCS" }
            } else if w.lc5() {
                if player == HUMAN { "LC 5" } else { "UCS" }
            } else if w.lc4() {
                if player == HUMAN { "LC 4" } else { "UCS" }
            } else if w.lc() && player != HUMAN {
                "ED"
            } else if w.lc() {
                "LC"
            } else if w.ucs10() {
                match player {
                    Player(0) => "GOLAN",
                    Player(2) => "ED",
                    Player(3) => "LC",
                    _ => "UCS 10",
                }
            } else if w.ucs9() {
                match player {
                    Player(0) => "GOLAN",
                    Player(2) => "ED",
                    _ => "UCS 9",
                }
            } else if w.ucs8() {
                match player {
                    Player(0) => "GOLAN",
                    Player(2) => "LC",
                    _ => "UCS 8",
                }
            } else if w.ucs6() || w.ucs7() {
                match player {
                    Player(0) => "ED",
                    Player(2) => "LC",
                    _ if w.ucs7() => "UCS 7",
                    _ => "UCS 6",
                }
            } else if w.ucs5() {
                match player {
                    Player(0) => "REBELS",
                    Player(2) => "LC",
                    _ => "UCS 5",
                }
            } else if w.siege() {
                "UCS 4"
            } else {
                "UCS 3"
            };
            let line = format!("{mode}   {}", guide.label);
            c.text(
                45.,
                41.,
                &line,
                (580. / (line.len() as f32 * 9.)).min(1.45),
                GOLD,
            );
        }
        self.shortcuts(c, w, player, Some(guide));
    }

    pub(super) fn focus_mission(&mut self, key: KeyCode, guide: &Guide) -> Result<bool> {
        let Some(state) = &self.state else {
            return Ok(false);
        };
        let at = match key {
            KeyCode::Digit2 => {
                let mut units = army(self.visible_world(state), state.player)
                    .filter(|u| u.layer() == self.camera.layer)
                    .peekable();
                let at = units.peek().ok_or("No armed vehicles available")?.pos();
                self.selected = units.map(Unit::id).collect();
                at
            }
            KeyCode::Digit4 | KeyCode::Digit5 => guide.target.ok_or("No objective in sight")?,
            _ => return Ok(false),
        };
        self.camera.focus = [f32::from(at.x) + 0.5, f32::from(at.y) + 0.5];
        self.camera.following = None;
        self.drag_start = None;
        self.placing = None;
        self.orbital = None;
        Ok(true)
    }
}

#[cfg(test)]
mod tests {
    use super::super::builders::shortcut_box;
    use super::*;
    use crate::display::{MouseButton, PhysicalSize, TICKS_PER_TURN, tests::client};
    use moon2510::{
        land::Land,
        world::{Building, Command},
    };

    #[test]
    fn assault_tracks_only_enemies_in_sight() {
        let mut world = World::new(Land::flat(96, 96).unwrap(), 12);
        world.spawn(HUMAN, Pos { x: 3, y: 45 }).unwrap();
        world.spawn(Player(0), Pos { x: 80, y: 45 }).unwrap();
        let mut seen = world.clone();
        let near = Pos { x: 5, y: 45 };
        seen.spawn(Player(0), near).unwrap();
        world.enable_fog().unwrap();
        seen.enable_fog().unwrap();
        assert_eq!(Guide::assault(&world).target, None);
        let guide = Guide::assault(&seen);
        assert_eq!(guide.target, Some(near));
        assert!(guide.label.contains("1 IN SIGHT"));
    }

    fn click_tile(app: &mut App, at: Pos) -> Result<()> {
        let canvas = Canvas::new(1200, 740);
        let state = app.state.as_ref().unwrap();
        let view = app.camera.view(&canvas, app.visible_world(state));
        app.cursor = view.center(at);
        app.click(PhysicalSize::new(1200, 740), MouseButton::Right)
    }

    fn turn(app: &mut App) -> Result<()> {
        app.submit()?;
        app.show_frame(TICKS_PER_TURN);
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_siege_pad_uses_builder_controls_and_resolves_its_model() -> Result<()> {
        let wd = std::path::PathBuf::from(std::env::var("MOON_WD")?);
        let data = crate::Archive::open(&wd)?;
        let (mission, land) = data.mission("!ds_ucsmission4")?;
        let mut state = client().state.unwrap();
        state.game = crate::Session::ucs_siege(land, &mission, &data.parameters()?, &data, 12)?
            .with_fog()?;
        state.player = HUMAN;
        let mut app = App::new(state);
        app.key(KeyCode::Digit1)?;
        let builder = app.single().unwrap();
        app.key(KeyCode::KeyZ)?;
        let kind = Building::LandingZone;
        assert_eq!(app.placing, Some(kind));
        app.key(KeyCode::Backspace)?;
        assert!(app.placing.is_none());
        app.cursor = [441., 710.];
        app.click(PhysicalSize::new(1200, 740), MouseButton::Left)?;
        assert_eq!(app.placing, Some(kind));
        let state = app.state.as_ref().unwrap();
        let at = *app.sites(state).first().ok_or("no pad site")?;
        let ticks = state.game.world().construction_ticks(kind).unwrap();
        app.frame(&mut Canvas::new(1200, 740), state);
        click_tile(&mut app, at)?;
        assert_eq!(
            app.inputs,
            [Command::Construct {
                unit: builder,
                building: kind,
                at
            }]
        );
        for _ in (0..ticks).step_by(TICKS_PER_TURN) {
            turn(&mut app)?;
        }
        let state = app.state.as_ref().unwrap();
        let world = state.game.world();
        let pad = world.unit_at(at).unwrap();
        assert_eq!(pad.building(), Some(kind));
        assert!(super::super::selected_text(world, Some(pad.id()), None).contains("LANDING PAD"));
        let models = crate::display::models::Models::load(&data, &state.game, &mission)?;
        assert!(models.resolve(pad, world).is_some());
        assert!(app.key(KeyCode::KeyZ).is_err());
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_siege_builder_and_ore_controls() -> Result<()> {
        let wd = std::path::PathBuf::from(std::env::var("MOON_WD")?);
        let data = crate::Archive::open(&wd)?;
        let (mission, land) = data.mission("!ds_ucsmission4")?;
        let mut state = client().state.unwrap();
        state.game = crate::Session::ucs_siege(land, &mission, &data.parameters()?, &data, 12)?
            .with_fog()?;
        let models = crate::display::models::Models::load(&data, &state.game, &mission)?;
        state.player = HUMAN;
        state.remaining = 32_000;
        let mut app = App::new(state);
        app.model = Some(std::sync::Arc::new(models));
        app.key(KeyCode::Digit1)?;
        let builder = app.single().unwrap();
        let state = app.state.as_ref().unwrap();
        assert!(state.game.world().unit(builder).unwrap().is_builder());
        assert!(app.mission_guide(state).unwrap().label.contains("FIVE"));
        app.choose_building(Building::PowerPlant)?;
        assert!(!app.sites(app.state.as_ref().unwrap()).is_empty());
        let mut state = app.state.take().unwrap();
        for _ in 0..1600 {
            let input = crate::automatic_orders(&state.game, HUMAN);
            if let Some(&route @ Command::Harvest { unit, at }) =
                input.iter().find(|c| matches!(c, Command::Harvest { .. }))
            {
                let mut app = App::new(state);
                app.selected = [unit].into();
                app.camera.focus = [at.x as f32 + 0.5, at.y as f32 + 0.5];
                click_tile(&mut app, at)?;
                assert_eq!(app.inputs, [route]);
                return Ok(());
            }
            state
                .game
                .advance(crate::local_turn(&state.game, HUMAN, input)?)?;
        }
        Err("no ore route in UCS4 opening".into())
    }

    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_scout_build_and_cycle_factories() -> Result<()> {
        let wd = std::path::PathBuf::from(std::env::var("MOON_WD")?);
        let data = crate::Archive::open(&wd)?;
        let (mission, land) = data.mission("!ds_ucsmission3")?;
        let mut state = client().state.unwrap();
        state.game = crate::Session::ucs_conquest(land, &mission, &data.parameters()?, &data, 12)?
            .with_fog()?;
        let world = state.game.world();
        let gun = world.units().find(|u| u.ammo().is_some()).unwrap();
        let (rounds, capacity) = gun.ammo().unwrap();
        let hud = super::super::selected_text(world, Some(gun.id()), None);
        assert!(hud.contains(&format!("AMMO {rounds}/{capacity}")));
        state.player = HUMAN;
        state.remaining = 4000;
        let Objective::Conquest(goal) = state.game.objective() else {
            panic!()
        };
        let models = std::sync::Arc::new(crate::display::models::Models::load(
            &data,
            &state.game,
            &mission,
        )?);
        let mut app = App::new(state);
        app.model = Some(models.clone());
        assert!(app.key(KeyCode::Digit1).is_err());
        for i in [1, 3] {
            let [x, y, w, h] = shortcut_box(i);
            app.cursor = [x + w * 0.5, y + h * 0.5];
            app.click(PhysicalSize::new(1200, 740), MouseButton::Left)?;
            assert_eq!(app.selected.len(), 10);
        }
        let at = goal.base();
        assert_eq!(crate::display::tests::markers(&app), (true, true));
        assert_eq!(app.camera.focus, [at.x as f32 + 0.5, at.y as f32 + 0.5]);
        click_tile(&mut app, at)?;
        assert_eq!(app.inputs.len(), 10);
        let world = app.state.as_ref().unwrap().game.world();
        let travel = army(world, HUMAN)
            .map(|u| world.diagonal_ticks(u))
            .max()
            .unwrap();
        // The scouting route takes up to a map width of timed steps.
        for _ in 0..200 * usize::from(travel).div_ceil(TICKS_PER_TURN) {
            turn(&mut app)?;
            if app.key(KeyCode::Digit1).is_ok() {
                break;
            }
        }
        let builder = app.single().ok_or("builder did not arrive")?;
        let state = app.state.as_ref().unwrap();
        assert_eq!(
            app.mission_guide(state).unwrap().target,
            Some(state.game.world().unit(builder).unwrap().pos())
        );
        assert!(app.choose_building(Building::Mine).is_err());
        app.key(KeyCode::KeyZ)?;
        assert_eq!(app.placing, Some(Building::LandingZone));
        for kind in [
            Building::PowerPlant,
            Building::Factory,
            Building::Factory,
            Building::Factory,
            Building::Factory,
        ] {
            app.choose_building(kind)?;
            let state = app.state.as_ref().unwrap();
            // Plant southwest first. The four irregular factories can
            // then all touch the same builder without overlapping.
            let sites = app.sites(state);
            let at = if kind == Building::PowerPlant {
                let center = state.game.world().unit(builder).unwrap().pos();
                let anchor = Pos {
                    x: center.x - 2,
                    y: center.y + 1,
                };
                assert!(sites.contains(&anchor));
                anchor
            } else {
                *sites.first().ok_or("no usable factory site")?
            };
            let ticks = state.game.world().construction_ticks(kind).unwrap();
            app.frame(&mut Canvas::new(800, 500), state);
            click_tile(&mut app, at)?;
            assert_eq!(
                app.inputs,
                [Command::Construct {
                    unit: builder,
                    building: kind,
                    at
                }]
            );
            for _ in (0..ticks).step_by(TICKS_PER_TURN) {
                turn(&mut app)?;
            }
        }
        let mut factories = std::collections::BTreeSet::new();
        for _ in 0..4 {
            app.key(KeyCode::Digit3)?;
            assert!(factories.insert(app.single().unwrap()));
        }
        for _ in 0..21 {
            turn(&mut app)?;
        }
        let state = app.state.as_ref().unwrap();
        assert_eq!(
            app.mission_guide(state).unwrap().target,
            Some(goal.contact())
        );
        let world = state.game.world();
        let ticks = world.vehicle_ticks(app.single().unwrap());
        let previous = world.units().map(Unit::id).max().unwrap();
        app.key(KeyCode::KeyB)?;
        assert_eq!(
            app.inputs,
            [Command::Produce {
                unit: app.single().unwrap()
            }]
        );
        turn(&mut app)?;
        // Hold the opposing player idle to isolate production. A moving
        // opponent could destroy the factory before its tank leaves.
        let game = &mut app.state.as_mut().unwrap().game;
        let mut host = crate::Host::resume(game.next_turn(), game.next_sequences())?;
        for _ in (TICKS_PER_TURN..usize::from(ticks)).step_by(TICKS_PER_TURN) {
            game.advance(host.seal()?)?;
        }
        let save = game.save();
        let restored = crate::Session::restore(game.world().land().clone(), &save)?;
        let rebuilt = crate::display::models::Models::load(&data, &restored, &mission)?;
        assert_eq!(restored.save(), save);
        assert!(army(restored.world(), HUMAN).any(|u| u.id() > previous));
        for unit in restored.world().units() {
            let before = models.index(unit);
            if unit.player() == HUMAN || unit.is_outpost() {
                assert!(before.is_some());
            }
            assert_eq!(rebuilt.index(unit), before);
        }
        Ok(())
    }
}
