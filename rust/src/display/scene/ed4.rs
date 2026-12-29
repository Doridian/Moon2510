//! ED4 starts with two productive bases and a landing zone. All three
//! count towards the script's goal. Only the bases can train carriers.
use super::{Player, World, conquest::Guide};
use moon2510::{objective::Ed4, world::Unit};

const HUMAN: Player = Player(1);

pub(super) fn shipment(
    viewer: Player,
    amount: u32,
    pending: u32,
    carriers: u8,
    waiting: u8,
    done: bool,
) -> Option<String> {
    if viewer != HUMAN || amount == 0 && carriers == 0 {
        return None;
    }
    let status = |in_transit: bool| {
        if !in_transit {
            "DELIVERED"
        } else if done {
            "RETURNING"
        } else {
            "IN TRANSIT"
        }
    };
    let mut text = String::new();
    if amount != 0 {
        text = format!("{amount} CR {}", status(pending != 0));
    }
    if carriers != 0 {
        if !text.is_empty() {
            text.push_str("   ");
        }
        let count = if waiting != 0 && waiting < carriers {
            format!("{waiting}/{carriers}")
        } else {
            carriers.to_string()
        };
        let kind = if carriers == 1 { "CARRIER" } else { "CARRIERS" };
        text.push_str(&format!("{count} {kind} {}", status(waiting != 0)));
    }
    Some(text)
}

impl Guide {
    pub(super) fn ed4(world: &World, goal: Ed4) -> Self {
        if goal.goals()[0] == 0 {
            let own = || world.units().filter(|u| u.player() == HUMAN);
            let target = own().find(|u| u.is_builder()).map(Unit::pos);
            let built = own().filter(|u| u.building().is_some()).count();
            return Self {
                target,
                label: format!("ED 4  EXPAND BASE   {built}/8 BUILDINGS"),
            };
        }

        // Never reveal the UCS attack order. Show only spotted structures
        // or a landmark already revealed by the opening briefing.
        let mut count = 0;
        let first = world
            .visible_units(HUMAN)
            .filter(|u| u.player() != HUMAN && u.building().is_some())
            .inspect(|_| count += 1)
            .map(Unit::pos)
            .min_by_key(|p| (p.y, p.x));
        let target = first.or_else(|| goal.point(1).filter(|&p| world.explored(HUMAN, p)));
        let remaining = u64::from(goal.timer()).saturating_sub(world.tick());
        Self {
            target,
            label: format!("ED 4  UCS BLDG IN SIGHT {count}   WAVE IN {remaining}"),
        }
    }
}

pub(super) fn build_hint(world: &World) -> &'static str {
    if world.units().any(|u| u.player() == HUMAN && u.is_factory()) {
        "P MORE POWER   F FACTORY"
    } else {
        "F FACTORY NEAR POWER"
    }
}

pub(super) fn help(selected: Option<&Unit>) -> &'static str {
    if selected.is_some_and(Unit::is_carrier) {
        "RMB MINE TO HAUL   4 NEXT CARRIER   S STOP"
    } else {
        "1 BUILD   6 FACTORY   B TANK   2 ARMY   5 TARGET   RMB ATTACK"
    }
}

#[cfg(test)]
mod tests {
    use super::super::{Canvas, ed2::FACTORY_BOX};
    use super::*;
    use crate::{
        Result,
        display::{
            App, KeyCode, MouseButton, PhysicalSize, TICKS_PER_TURN,
            tests::{client, markers},
        },
    };
    use moon2510::world::Building;
    use moon2510::world::Command;

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_cargo_changes_only_human_rendering() -> Result<()> {
        let wd = std::path::PathBuf::from(std::env::var("MOON_WD")?);
        let data = crate::Archive::open(&wd)?;
        let (mission, land) = data.mission("!ds_edmission4")?;
        let params = data.parameters()?;
        let draw = |p: Player, shipping: bool| -> Result<_> {
            let mut state = client().state.unwrap();
            let game = crate::Session::ed4(land.clone(), &mission, &params, &data, 12)?;
            state.game = if shipping {
                game.with_ed4_cargo(430)?
            } else {
                game
            }
            .with_fog()?;
            state.player = p;
            state.remaining = 500;
            let app = App::new(state);
            let mut canvas = Canvas::new(800, 500);
            app.frame(&mut canvas, app.state.as_ref().unwrap());
            Ok(canvas
                .vertices
                .into_iter()
                .map(|v| (v.pos, v.color, v.uv))
                .collect::<Vec<_>>())
        };
        assert!(draw(HUMAN, false)? != draw(HUMAN, true)?);
        assert!(draw(Player(0), false)? == draw(Player(0), true)?);
        Ok(())
    }

    #[test]
    fn carriers_can_ship_alone_or_arrive_after_the_money() {
        assert_eq!(shipment(Player(0), 0, 0, 2, 1, false), None);
        assert_eq!(
            shipment(HUMAN, 0, 0, 1, 1, false).as_deref(),
            Some("1 CARRIER IN TRANSIT")
        );
        assert_eq!(
            shipment(HUMAN, 5000, 0, 2, 1, false).as_deref(),
            Some("5000 CR DELIVERED   1/2 CARRIERS IN TRANSIT")
        );
        assert_eq!(
            shipment(HUMAN, 0, 0, 2, 1, true).as_deref(),
            Some("1/2 CARRIERS RETURNING")
        );
        assert_eq!(
            shipment(HUMAN, 0, 0, 2, 0, true).as_deref(),
            Some("2 CARRIERS DELIVERED")
        );
    }

    #[test]
    fn shipment_status_is_private_and_distinguishes_return_from_receipt() {
        assert_eq!(shipment(Player(0), 500, 500, 2, 2, false), None);
        assert_eq!(shipment(HUMAN, 0, 0, 0, 0, true), None);
        for (pending, done, label) in [
            (500, false, "IN TRANSIT"),
            (500, true, "RETURNING"),
            (0, false, "DELIVERED"),
            (0, true, "DELIVERED"),
        ] {
            assert_eq!(
                shipment(HUMAN, 500, pending, 0, 0, done),
                Some(format!("500 CR {label}"))
            );
        }
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_ed4_bases_and_repeat_construction() -> Result<()> {
        let wd = std::path::PathBuf::from(std::env::var("MOON_WD")?);
        let data = crate::Archive::open(&wd)?;
        let (mission, land) = data.mission("!ds_edmission4")?;
        let mut state = client().state.unwrap();
        state.game =
            crate::Session::ed4(land, &mission, &data.parameters()?, &data, 12)?.with_fog()?;
        state.player = HUMAN;
        state.remaining = 500;
        let mut app = App::new(state);
        let guide = app.mission_guide(app.state.as_ref().unwrap()).unwrap();
        assert!(guide.label.contains("4/8 BUILDINGS"));
        app.key(KeyCode::Digit5)?;
        assert_eq!(markers(&app), (true, true));
        let mut bases = vec![];
        for _ in 0..3 {
            app.key(KeyCode::Digit3)?;
            let id = app.single().unwrap();
            let u = app.state.as_ref().unwrap().game.world().unit(id).unwrap();
            assert!(u.production().is_some() && !u.is_outpost());
            bases.push(id);
        }
        assert_ne!(bases[0], bases[1]);
        assert_eq!(bases[0], bases[2]);
        app.key(KeyCode::Digit1)?;
        let unit = app.single().unwrap();
        for building in [Building::PowerPlant, Building::Factory] {
            app.choose_building(building)?;
            let state = app.state.as_ref().unwrap();
            let at = app.sites(state)[0];
            let ticks = state.game.world().construction_ticks(building).unwrap();
            let c = Canvas::new(800, 500);
            app.cursor = app
                .camera
                .view(&c, app.visible_world(state))
                .center(at)
                .map(|v| v * c.scale);
            app.click(PhysicalSize::new(800, 500), MouseButton::Right)?;
            assert_eq!(app.inputs, [Command::Construct { unit, building, at }]);
            for _ in (0..ticks).step_by(TICKS_PER_TURN) {
                app.submit()?;
            }
            app.show_frame(TICKS_PER_TURN);
        }
        let [x, y, w, h] = FACTORY_BOX;
        app.cursor = [x + w * 0.5, y + h * 0.5];
        app.click(PhysicalSize::new(1200, 740), MouseButton::Left)?;
        let factory = app.single().unwrap();
        app.key(KeyCode::KeyB)?;
        assert_eq!(app.inputs, [Command::Produce { unit: factory }]);
        Ok(())
    }
}
