//! Inspect the selected factory's saved vehicle before committing credits.
use super::{
    App, Canvas, GOLD, INK, MUTED, PAPER, Player, UnitId, World, art, contains, producer_box,
};
use moon2510::world::FactoryProfile;

const WIDTH: f32 = 556.;
const HEIGHT: f32 = 86.;

pub(super) fn draw(app: &App, c: &mut Canvas, world: &World, id: UnitId) {
    if c.no_hud || app.help_open || app.bookmarks.open {
        return;
    }
    let Some(state) = &app.state else { return };
    let Some(profile) = world.factory_profile(state.player, id) else {
        return;
    };
    let button = producer_box(c, 0);
    let hover = app.grab.is_none()
        && app.drag_start.is_none()
        && !app.panning_map
        && contains(button, app.cursor.map(|v| v / c.scale));
    let [x, y, w, _] = button;
    let accent = if hover { GOLD } else { MUTED };
    c.rect(x + w - 22., y + 5., 14., 14., accent);
    c.text(x + w - 20., y + 7., "i", 1.25, INK);
    if hover {
        card(c, state.player, app.factory_label(state), &profile);
    }
}

fn reach(half_tiles: u16) -> String {
    let fraction = if half_tiles.is_multiple_of(2) {
        ""
    } else {
        ".5"
    };
    format!("{}{fraction}", half_tiles / 2)
}

fn card(c: &mut Canvas, owner: Player, label: Option<&str>, profile: &FactoryProfile) {
    let x = producer_box(c, 0)[0];
    let y = c.board_bottom() - HEIGHT - 6.;
    c.rect(x, y, WIDTH, HEIGHT, INK);
    c.rect(x + 1., y + 1., WIDTH - 2., 30., 0x203342);
    c.rect(x, y, 4., HEIGHT, art::team(owner));
    let title = format!("P{}  {}", owner.0, label.unwrap_or("FACTORY VEHICLE"));
    let weapon = format!("GROUND / {}", profile.effect);
    for (left, width, text, color) in [(16., 324., title, PAPER), (352., 192., weapon, GOLD)] {
        let scale = (width / (9. * text.chars().count() as f32)).min(1.5);
        c.text(x + left, y + 16. - 4. * scale, &text, scale, color);
    }
    // Volley is the total across all shots, including special effects.
    let fields = [
        ("HP", profile.hp.to_string()),
        ("ARMOR", profile.armor.to_string()),
        ("RANGE", reach(profile.range_half_tiles)),
        ("VOLLEY", profile.damage.to_string()),
        ("SHOTS", profile.rounds.to_string()),
        ("DELAY", format!("{}T", profile.delay)),
    ];
    for (i, (key, value)) in fields.into_iter().enumerate() {
        let left = x + 16. + i as f32 * 90.;
        c.text(left, y + 40., key, 1.25, MUTED);
        let scale = (80. / (9. * value.len() as f32)).min(1.7);
        c.text(left, y + 60., &value, scale, PAPER);
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::display::{scene::factory_keys, tests::client};

    #[test]
    fn half_tile_ranges_and_largest_fields_fit_above_the_hud() {
        assert_eq!(reach(1), "0.5");
        assert_eq!(reach(20), "10");
        assert_eq!(reach(21), "10.5");
        let profile = FactoryProfile {
            hp: u16::MAX,
            armor: u16::MAX,
            range_half_tiles: 509,
            damage: u16::MAX,
            rounds: 3,
            delay: u8::MAX,
            effect: "ION",
        };
        let long = "A".repeat(90);
        for label in [None, Some(long.as_str())] {
            let mut c = Canvas::new(800, 500);
            card(&mut c, Player(3), label, &profile);
            let x = producer_box(&c, 0)[0];
            let y = c.board_bottom() - HEIGHT - 6.;
            assert!(!c.vertices.is_empty());
            for v in &c.vertices {
                let left = (1. + v.pos[0]) * c.w * 0.5;
                let top = (1. - v.pos[1]) * c.h * 0.5;
                assert!((x - 0.01..=x + WIDTH + 0.01).contains(&left));
                assert!((y - 0.01..=y + HEIGHT + 0.01).contains(&top));
            }
        }
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_unpowered_factories_preview_their_own_vehicle_after_restore() -> crate::Result<()>
    {
        use moon2510::{
            research::{Mode, Queue},
            session::TICKS_PER_TURN,
            skirmish,
            turns::{Host, MachineId, OrderNo, OrderSource},
            world::{Building, Command},
        };
        let wd = std::path::PathBuf::from(std::env::var("MOON_WD")?);
        let data = crate::Archive::open(&wd)?;
        let params = data.parameters()?;
        let queue = Queue::new(2, Mode::Skirmish)?;
        let (hull, gun) = params.ed_vehicle_design(false)?;
        let default = params.ground_design(&queue, hull, gun)?;
        let custom = params
            .ground_designs(&queue)?
            .find(|d| {
                d.max_hp() != default.max_hp()
                    || d.damage() != default.damage()
                    || d.range() != default.range()
            })
            .expect("distinct opening design");
        let (map, land) = data.mission("Every Army")?;
        let mut game = skirmish::installed_builders(land, &map, &params, 2, 12)?
            .with_builder_design_slots(&params, custom.ids, 0b10)?
            .with_fog()?;
        let mut host = Host::new(2)?;
        let building = Building::Factory;
        for builder in game.world().units().filter(|u| u.is_builder()) {
            let mut source = OrderSource::new(MachineId(builder.player().0), OrderNo(0))?;
            let unit = builder.id();
            let at = crate::terminal::build_sites(game.world(), unit, building)[0];
            host.submit(source.issue(Command::Construct { unit, building, at })?)?;
        }
        let ticks = game.world().construction_ticks(building).unwrap();
        for _ in (0..ticks).step_by(TICKS_PER_TURN) {
            game.advance(host.seal()?)?;
        }
        let save = game.save();
        let mut state = client().state.unwrap();
        state.game = crate::Session::restore(game.world().land().clone(), &save)?;
        let mut app = App::new(state);
        app.factory_keys = factory_keys(&data, app.state.as_ref().unwrap()).unwrap();
        app.symbols_only = true;
        // The default keeps the ED key spelling. An explicit design
        // gets its label from the PAR components selected by ID.
        for (owner, design, (hull, gun)) in [
            (Player(0), default, (hull, gun)),
            (Player(1), custom, (custom.hull, custom.weapon)),
        ] {
            app.state.as_mut().unwrap().player = owner;
            let state = app.state.as_ref().unwrap();
            let w = state.game.world();
            let factory = w
                .units()
                .find(|u| u.is_factory() && u.player() == owner)
                .unwrap();
            let enemy = w
                .units()
                .find(|u| u.is_factory() && u.player() != owner)
                .unwrap();
            assert!(!w.powered(factory.id()));
            app.selected = [factory.id()].into();
            let profile = w.factory_profile(owner, factory.id()).unwrap();
            assert_eq!(profile.hp, design.max_hp());
            assert_eq!(profile.damage, design.damage());
            assert_eq!(profile.range_half_tiles.div_ceil(2), design.range());
            let mut expected = Canvas::new(800, 500);
            let label = format!("{hull} + {gun}");
            card(&mut expected, owner, Some(&label), &profile);
            for slot in [0, 1] {
                let mut c = Canvas::new(800, 500);
                let [x, y, width, height] = producer_box(&c, slot);
                app.cursor = [x + width / 2., y + height / 2.].map(|p| p * c.scale);
                draw(&app, &mut c, w, enemy.id());
                assert!(c.vertices.is_empty());
                app.producer_panel(&mut c, w, factory, true, None);
                let above = c
                    .vertices
                    .iter()
                    .filter(|v| (1. - v.pos[1]) * c.h * 0.5 < c.board_bottom());
                if slot == 0 {
                    let key = |v: &crate::display::Vertex| (v.pos, v.color);
                    assert!(above.map(key).eq(expected.vertices.iter().map(key)));
                } else {
                    assert_eq!(above.count(), 0);
                }
            }
            assert_eq!(state.game.save(), save);
            assert!(app.inputs.is_empty());
        }
        Ok(())
    }
}
