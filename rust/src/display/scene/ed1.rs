//! ED Lost Souls mission 1. The first landmark is the scripted base area.
//! Once secured, direct the player to the new builder and then their mine.
use super::{Building, Canvas, GOLD, INK, PAPER, Player, World, conquest::Guide};
use moon2510::{objective::Ed1, world::Unit};

const HUMAN: Player = Player(1);
pub(super) fn target_box(world: &World) -> [f32; 4] {
    let right = if world.ed2()
        || world.ed4()
        || world.ed5()
        || world.ed6()
        || world.ed7()
        || world.ed8()
        || world.ed9()
        || world.ed10()
    {
        super::ed2::FACTORY_BOX[0] - 8.
    } else {
        630.
    };
    [24., 35., right - 24., 23.]
}

impl Guide {
    pub(super) fn ed1(world: &World, goal: Ed1) -> Self {
        let base = goal.base();
        if goal.goals()[0] == 0 {
            let count = world
                .visible_units(HUMAN)
                .filter(|u| u.player() != HUMAN && u.is_outpost())
                .count();
            return Self {
                target: Some(base),
                label: format!(
                    "ED 1  LC BASE {},{}   {count} STRUCTURES IN SIGHT",
                    base.x, base.y
                ),
            };
        }
        let (name, at, progress) = if let Some(mine) = world
            .units()
            .find(|u| u.player() == HUMAN && u.building() == Some(Building::Mine))
        {
            let status = crate::terminal::mine_status(world, mine, HUMAN).unwrap_or_default();
            ("MINE", mine.pos(), status)
        } else if let Some(builder) = world
            .units()
            .find(|u| u.player() == HUMAN && u.is_builder())
        {
            ("BUILDER", builder.pos(), String::new())
        } else {
            ("BASE", base, String::new())
        };
        Self {
            target: Some(at),
            label: format!(
                "ED 1  {name} {},{}  {progress}  {}/50000 CR",
                at.x,
                at.y,
                world.credits(HUMAN)
            ),
        }
    }

    pub(super) fn draw_ed_target(&self, c: &mut Canvas, world: &World) {
        let [x, y, w, h] = target_box(world);
        c.rect(x, y, w, h, 0x263541);
        c.rect(x, y, 25., h, GOLD);
        c.text(x + 7., y + 6., "5", 1.48, INK);
        c.text(
            x + 35.,
            y + 6.,
            &self.label,
            ((w - 44.) / (9. * self.label.len() as f32)).min(1.36),
            PAPER,
        );
    }
}

pub(super) fn next_build_step(world: &World) -> &'static str {
    let built = |kind| {
        world
            .units()
            .any(|u| u.player() == HUMAN && u.building() == Some(kind))
    };
    if !built(Building::PowerPlant) {
        "P POWER NEAR ORE"
    } else if (world.ed2() || world.ed5()) && !built(Building::Factory) {
        "F FACTORY NEAR POWER"
    } else if !built(Building::Base) {
        "H BASE NEAR POWER"
    } else if !built(Building::Mine) {
        "M MINE NEAR ORE"
    } else if !built(Building::Refinery) {
        "R REFINERY NEAR MINE"
    } else {
        "3 BASE   B ADD CARRIER"
    }
}

/// Group totals are useful while commanding carriers. Selecting a site
/// always shows its own clock, even if another refinery is selling ore.
pub(super) fn site_panel(
    world: &World,
    viewer: Player,
    selected: Option<&Unit>,
    kind: Building,
) -> Option<String> {
    if viewer != HUMAN || !world.timed_ed_economy() {
        return None;
    }
    // The left line is available in every ED mission, including ED1 where
    // the mine already appears in the objective bar.
    if kind == Building::Refinery
        && let Some(status) =
            selected.and_then(|u| crate::terminal::transfer_status(world, u, viewer))
    {
        return Some(status);
    }
    let owns = |u: &Unit| u.player() == viewer && u.building() == Some(kind);
    let site = if let Some(site) = selected.filter(|u| owns(u)) {
        site
    } else {
        let mut sites = world.units().filter(|u| owns(u)).peekable();
        let first = sites.next()?;
        if sites.peek().is_some() {
            let mut count = 0;
            let mut total = 0u64;
            let mut unloading = 0;
            for u in std::iter::once(first).chain(sites) {
                count += 1;
                total += match kind {
                    Building::Mine => u64::from(
                        world
                            .ed_mining_at(u.id())
                            .is_some_and(|(ticks, _)| ticks == World::ED_MINE_TICKS),
                    ),
                    Building::Refinery => {
                        unloading += usize::from(world.ed_unloading_at(u.id()).is_some());
                        world
                            .ed_refining_at(u.id())
                            .map_or(0, |(loads, _)| u64::from(loads))
                    }
                    _ => return None,
                };
            }
            return Some(if kind == Building::Mine {
                format!("{count} MINES  {total} READY   SELECT FOR DETAILS")
            } else {
                format!("{count} REFINERIES  {unloading} UNLOADING  {total} IN SALE QUEUES")
            });
        }
        if kind == Building::Refinery
            && world.ed_unloading_at(first.id()).is_none()
            && world
                .ed_refining_at(first.id())
                .is_none_or(|(loads, _)| loads == 0)
        {
            return None;
        }
        first
    };
    let id = site.id().get();
    match kind {
        Building::Mine => Some(format!(
            "MINE #{id}  {}",
            crate::terminal::mine_status(world, site, viewer)?
        )),
        Building::Refinery => Some(format!(
            "#{id}  {}",
            crate::terminal::refinery_status(world, site, viewer)?
        )),
        _ => None,
    }
}

pub(super) fn economy_help(selected: Option<&Unit>) -> Option<&'static str> {
    match selected.filter(|u| u.player() == HUMAN)?.building()? {
        Building::Mine => {
            Some("DIG 160 + LIFT 32 POWERED TICKS   READY LOADS CAN BE COLLECTED WITHOUT POWER")
        }
        Building::Refinery => Some(
            "QUEUE IN 32 POWERED TICKS AFTER DELIVERY   SELL 5 CR PER POWERED TICK X 50 + 1T CLOSE",
        ),
        _ => None,
    }
}

pub(super) fn help(world: &World, selected: Option<&Unit>, goal: Ed1) -> &'static str {
    if goal.goals()[0] == 0 {
        "2 ARMY   5 LC BASE   RMB MOVE OR ATTACK   DESTROY ALL LC STRUCTURES"
    } else if !world
        .units()
        .any(|u| u.player() == HUMAN && u.building() == Some(Building::Mine))
    {
        if world.units().any(|u| u.player() == HUMAN && u.is_builder()) {
            "1 BUILDER   P POWER   H BASE   M MINE NEAR ORE   R REFINERY"
        } else {
            "BUILDER LOST   2 ARMY   5 BASE"
        }
    } else if selected.is_some_and(Unit::is_carrier) {
        "5 FIND MINE   RMB MINE TO HAUL   4 NEXT CARRIER   S STOP"
    } else {
        "1 BUILD   3 BASE   B ADD CARRIER   4 CARRIER   RMB MINE"
    }
}

#[cfg(test)]
mod tests {
    use super::super::builders::shortcut_box;
    use super::*;
    use crate::{
        Match, Result,
        display::{
            App, KeyCode, MouseButton, PhysicalSize,
            tests::{client, markers},
        },
    };
    use moon2510::world::{Command, Pos};

    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_ed10_selection_replaces_totals_with_the_owners_exact_site() -> Result<()> {
        let wd = std::path::PathBuf::from(std::env::var("MOON_WD")?);
        let data = crate::Archive::open(&wd)?;
        let (mission, land) = data.mission("!ds_edmission10")?;
        let game = crate::Session::ed10(land, &mission, &data.parameters()?, &data, 12)?;
        let w = game.world();
        for (kind, summary) in [
            (Building::Mine, "8 MINES  0 READY"),
            (
                Building::Refinery,
                "4 REFINERIES  0 UNLOADING  0 IN SALE QUEUES",
            ),
        ] {
            assert!(site_panel(w, HUMAN, None, kind).is_some_and(|s| s.starts_with(summary)));
            assert!(site_panel(w, Player(0), None, kind).is_none());
            for site in w
                .units()
                .filter(|u| u.player() == HUMAN && u.building() == Some(kind))
            {
                let panel = site_panel(w, HUMAN, Some(site), kind).ok_or("missing site details")?;
                assert!(panel.contains(&format!("#{}  ", site.id().get())));
                assert!(site_panel(w, Player(0), Some(site), kind).is_none());
                if kind == Building::Refinery {
                    assert_eq!(panel.contains("IDLE"), w.powered(site.id()));
                    assert_eq!(panel.contains("NO POWER"), !w.powered(site.id()));
                } else if w.mine_deposit(site.pos()).is_some() {
                    assert!(panel.contains("DIG 0/160"));
                    assert_eq!(panel.contains("NO POWER"), !w.powered(site.id()));
                } else {
                    assert!(panel.contains("DEPLETED"));
                }
            }
        }
        Ok(())
    }

    fn installed() -> Result<Match> {
        let wd = std::path::PathBuf::from(std::env::var("MOON_WD")?);
        let data = crate::Archive::open(&wd)?;
        let (mission, land) = data.mission("!ds_edmission1")?;
        let mut state = client().state.unwrap();
        state.game =
            crate::Session::ed1(land, &mission, &data.parameters()?, &data, 12)?.with_fog()?;
        state.player = HUMAN;
        state.remaining = 10000;
        Ok(state)
    }

    fn click(app: &mut App, [x, y, w, h]: [f32; 4]) -> Result<()> {
        let c = Canvas::new(800, 500);
        app.cursor = [(x + w / 2.) * c.scale, (y + h / 2.) * c.scale];
        app.click(PhysicalSize::new(800, 500), MouseButton::Left)
    }

    fn order(app: &mut App, at: Pos) -> Result<()> {
        let c = Canvas::new(800, 500);
        let world = app.visible_world(app.state.as_ref().unwrap());
        app.cursor = app.camera.view(&c, world).center(at).map(|v| v * c.scale);
        app.click(PhysicalSize::new(800, 500), MouseButton::Right)
    }

    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_army_and_objective_clicks_keep_fog_and_selection() -> Result<()> {
        let state = installed()?;
        let crate::Objective::Ed1(goal) = state.game.objective() else {
            panic!()
        };
        let base = goal.base();
        let mut app = App::new(state);
        for key in [KeyCode::Digit1, KeyCode::Digit3, KeyCode::Digit4] {
            assert!(app.key(key).is_err());
        }
        click(&mut app, shortcut_box(1))?;
        let army = app.selected.clone();
        assert_eq!(army.len(), 20);
        let start = app.camera.focus;
        let target = target_box(app.state.as_ref().unwrap().game.world());
        click(&mut app, target)?;
        let state = app.state.as_ref().unwrap();
        assert!(
            app.mission_guide(state)
                .unwrap()
                .label
                .contains("0 STRUCTURES IN SIGHT")
        );
        assert_eq!(markers(&app), (true, true));
        let target = app.camera.focus;
        assert_eq!(target, [base.x as f32 + 0.5, base.y as f32 + 0.5]);
        app.key(KeyCode::Digit2)?;
        assert_eq!(app.camera.focus, start);
        app.key(KeyCode::Digit5)?;
        assert_eq!(app.camera.focus, target);
        assert_eq!(app.selected, army);
        order(&mut app, base)?;
        assert_eq!(app.inputs.len(), 20);
        assert!(
            app.inputs
                .iter()
                .all(|cmd| matches!(cmd, Command::Move { .. }))
        );
        Ok(())
    }

    #[cfg(not(debug_assertions))]
    #[test]
    #[ignore = "release only, set MOON_WD to the installed WDFiles directory"]
    fn installed_mining_shortcuts_after_the_assault() -> Result<()> {
        let mut state = installed()?;
        // Let both bots play until the mining route is ready for orders.
        while !state.finished() && state.game.world().tick() < 40_000 {
            let w = state.game.world();
            if w.units().any(|u| u.is_carrier())
                && w.units().any(|u| u.building() == Some(Building::Refinery))
            {
                break;
            }
            state.advance(crate::automatic_orders(&state.game, HUMAN))?;
        }
        let mut app = App::new(state);
        app.key(KeyCode::Digit1)?;
        let builder = app.single().unwrap();
        click(&mut app, shortcut_box(2))?;
        let base = app.single().unwrap();
        app.key(KeyCode::KeyB)?;
        assert_eq!(app.inputs, [Command::Produce { unit: base }]);
        click(&mut app, shortcut_box(3))?;
        let carrier = app.single().unwrap();
        app.key(KeyCode::Digit5)?;
        let state = app.state.as_ref().unwrap();
        let w = state.game.world();
        assert!(w.unit(builder).unwrap().is_builder());
        assert!(w.unit(carrier).unwrap().is_carrier());
        let site = w
            .units()
            .find(|u| u.building() == Some(Building::Mine))
            .unwrap();
        let mine = site.pos();
        let mine_id = site.id();
        let refinery = w
            .units()
            .find(|u| u.building() == Some(Building::Refinery))
            .ok_or("missing refinery")?;
        let refinery_id = refinery.id();
        assert!(economy_help(Some(site)).is_some_and(|s| s.contains("DIG 160 + LIFT 32")));
        assert!(
            economy_help(Some(refinery)).is_some_and(
                |s| s.contains("32 POWERED TICKS") && s.contains("5 CR PER POWERED TICK")
            )
        );
        assert!(economy_help(w.unit(carrier)).is_none());
        let guide = app.mission_guide(state).unwrap();
        assert_eq!(guide.target, Some(mine));
        let status = crate::terminal::mine_status(w, site, HUMAN).ok_or("missing mine status")?;
        assert!(guide.label.contains(&status));
        assert!(
            guide
                .label
                .contains(&format!("{}/50000 CR", w.credits(HUMAN)))
        );
        assert!(crate::terminal::mine_status(w, site, Player(0)).is_none());
        assert!(site_panel(w, HUMAN, None, Building::Refinery).is_none());
        let before = w.income(HUMAN);
        let step_ticks = usize::from(w.diagonal_ticks(w.unit(carrier).unwrap()));
        order(&mut app, mine)?;
        assert_eq!(
            app.inputs.last(),
            Some(&Command::Harvest {
                unit: carrier,
                at: mine
            })
        );
        // Include both reservations, pickup and retraction, then delivery,
        // unloading and a sale tick. The second retraction overlaps unloading.
        let limit = usize::from(World::ED_MINE_TICKS)
            + 20 * step_ticks
            + 2
            + usize::from(World::ED_TRANSFER_TICKS)
            + usize::from(World::ED_DELIVERY_TICK)
            + usize::from(World::ED_UNLOAD_TICKS)
            + 1;
        let mut saw_unload = false;
        let mut stages = [[false; 2]; 2];
        let mut delivery_start = None;
        for _ in (0..limit).step_by(crate::display::TICKS_PER_TURN) {
            app.submit()?;
            app.show_frame(crate::display::TICKS_PER_TURN);
            let state = app.state.as_ref().unwrap();
            let world = state.game.world();
            let earned = world.income(HUMAN);
            if let Some((dock, elapsed)) = world.ed_transfer_at(carrier) {
                let selected = world.unit(carrier).ok_or("missing carrier")?;
                let (delivery, action, handoff) = if dock == mine_id {
                    (false, "PICKUP", World::ED_PICKUP_TICK)
                } else {
                    assert_eq!(dock, refinery_id);
                    delivery_start = Some(world.tick() - u64::from(elapsed));
                    (true, "DELIVERY", World::ED_DELIVERY_TICK)
                };
                let retracting = elapsed >= handoff;
                stages[usize::from(delivery)][usize::from(retracting)] = true;
                assert_eq!(selected.cargo() != 0, delivery != retracting);
                let panel = site_panel(world, HUMAN, Some(selected), Building::Refinery)
                    .ok_or("missing transfer progress")?;
                assert!(panel.contains(&format!("#{}  ", dock.get())));
                assert!(panel.contains(if retracting { "RETRACT" } else { action }));
                assert_eq!(panel.contains("REDIRECT CANCELS"), !retracting);
                assert!(site_panel(world, Player(0), Some(selected), Building::Refinery).is_none());
            }
            if let Some(elapsed) = world.ed_unloading_at(refinery_id) {
                let panel = site_panel(world, HUMAN, None, Building::Refinery)
                    .ok_or("missing unload progress")?;
                assert!(panel.contains(&format!("UNLOAD {elapsed}/32")));
                assert!(site_panel(world, Player(0), None, Building::Refinery).is_none());
                assert!(!panel.contains("SELL"));
                assert_eq!(earned, before);
                saw_unload = true;
            }
            if earned > before {
                assert!(saw_unload);
                assert_eq!(stages, [[true; 2]; 2]);
                let (loads, paid) = world
                    .ed_refining_at(refinery_id)
                    .ok_or("missing active sale")?;
                assert_eq!(
                    world.tick() - delivery_start.ok_or("missing delivery")?,
                    57 + u64::from(paid)
                );
                // Even adjacent docks must wait a full cycle for the next load.
                assert_eq!(loads, 1);
                assert_eq!(earned - before, u32::from(paid) * 5);
                let status = site_panel(world, HUMAN, None, Building::Refinery)
                    .ok_or("missing refinery status")?;
                assert!(status.contains(&format!("REFINERY  {loads} LOAD")));
                assert!(status.contains(&format!("SELL {paid}/50  +5 CR/T")));
                assert!(site_panel(world, Player(0), None, Building::Refinery).is_none());
                assert!(
                    app.mission_guide(state)
                        .unwrap()
                        .label
                        .contains(&format!("{}/50000 CR", world.credits(HUMAN)))
                );
                return Ok(());
            }
        }
        Err("carrier did not deliver ore".into())
    }
}
