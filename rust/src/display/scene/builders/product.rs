//! Inspect the selected factory's saved vehicle before committing credits.
use super::{
    App, Canvas, Command, GOLD, INK, MUTED, PAPER, Player, Unit, UnitId, World, art, contains,
    producer_box,
};
use crate::display::interface::{frame, label};
use moon2510::{turns::ORDERS_PER_MACHINE, world::FactoryProfile};

const WIDTH: f32 = 556.;
const HEIGHT: f32 = 86.;

// The empty queue has no item to cancel, so its button can show the other
// product. Use the same offer for drawing, hit testing and the keyboard.
pub(in crate::display) struct Switch<'a> {
    pub(super) alternate: bool,
    pub(super) pending: bool,
    pub(in crate::display) blocked: Option<&'static str>,
    label: &'a str,
    cost: u32,
    ticks: u16,
}

impl App {
    pub(in crate::display) fn factory_switch(
        &self,
        world: &World,
        site: &Unit,
    ) -> Option<Switch<'_>> {
        let state = self.state.as_ref()?;
        if state.auto
            || state.playback.is_some()
            || site.player() != state.player
            || !site.is_factory()
        {
            return None;
        }
        let alternate = !world.factory_choice(state.player)?;
        let (cost, ticks) = world.factory_choice_terms(alternate)?;
        let id = site.id();
        let plan = self.queue_preview(id, usize::from(site.production()?.0));
        if plan.total > 0 {
            return None;
        }
        let pending = self
            .inputs
            .iter()
            .any(|cmd| matches!(cmd, Command::FactoryDesign { .. }));
        let blocked = if pending {
            Some("DESIGN QUEUED")
        } else if plan.cancelled > 0 {
            Some("CONFIRM REFUND FIRST")
        } else if plan.repeat.unwrap_or_else(|| world.repeat_production(id)) {
            Some("V  TURN AUTO OFF")
        } else if self.sale_control(state).is_some_and(|sale| sale.running()) {
            Some("Y  CANCEL SALE FIRST")
        } else if self.inputs.iter().any(|order| {
            // App::preview isolates changes from priced orders at any other
            // vehicle factory. Carrier production is independent.
            matches!(*order,
                Command::Produce { unit } | Command::CancelProduction { unit }
                if world.unit(unit).is_some_and(Unit::is_factory))
        }) {
            Some("Confirm vehicle orders before changing design.")
        } else if self.inputs.len() >= ORDERS_PER_MACHINE as usize {
            Some("Order limit reached. Undo or advance the turn.")
        } else {
            None
        };
        Some(Switch {
            alternate,
            pending,
            blocked,
            label: self.product_label(alternate),
            cost,
            ticks,
        })
    }

    /// Show both saved recipes in the same order as the dock buttons.
    /// Local archives supply component names only, never comparison values.
    pub(in crate::display) fn compare_designs(
        &self,
        c: &mut Canvas,
        world: &World,
        active: bool,
        [x, bottom, width]: [f32; 3],
        blocked: Option<&str>,
    ) {
        let Some(left) = comparison(world, false) else {
            return;
        };
        let Some(right) = comparison(world, true) else {
            return;
        };
        let height = 90. + left.len() as f32 * 22.;
        let y = bottom - height;
        if x < 0. || y < 0. || width < 300. {
            return;
        }
        frame(c, 35, 0, [x, y, width, height]);
        let column = (width - 132.) / 2.;
        let pending = self
            .inputs
            .iter()
            .any(|cmd| matches!(cmd, Command::FactoryDesign { .. }));
        label(c, [x + 8., y + 8., 112., 22.], "DESIGN", GOLD);
        for (alternate, title, values) in [(false, "DEFAULT", &left), (true, "ALT", &right)] {
            let left = x + 120. + f32::from(alternate) * column;
            let cell = |dy| [left, y + dy, column, 22.];
            let current = active == alternate;
            let caption = if current {
                format!("{title}  NOW")
            } else if pending {
                format!("{title}  NEXT")
            } else {
                title.to_owned()
            };
            label(
                c,
                cell(8.),
                &caption,
                if current || pending { GOLD } else { PAPER },
            );
            label(c, cell(30.), self.product_label(alternate), PAPER);
            for (i, (field, value)) in values.iter().enumerate() {
                let dy = 56. + i as f32 * 22.;
                if !alternate {
                    label(c, [x + 8., y + dy, 112., 22.], field, MUTED);
                }
                label(c, cell(dy), value, PAPER);
            }
        }
        let action = if active {
            "Select DEFAULT or press D for future vehicles."
        } else {
            "Select ALT or press D for future vehicles."
        };
        label(
            c,
            [x + 10., bottom - 29., width - 20., 22.],
            blocked.unwrap_or(action),
            GOLD,
        );
    }
}

fn comparison(world: &World, alternate: bool) -> Option<[(&'static str, String); 7]> {
    let (cost, ticks) = world.factory_choice_terms(alternate)?;
    let stats = world.factory_choice_profile(alternate)?;
    Some([
        ("Build", format!("{cost} CR / {ticks}T")),
        ("HP / Armor", format!("{} / {}", stats.hp, stats.armor)),
        ("Weapon", stats.effect.to_owned()),
        ("Range", stats.range_text()),
        ("Volley", stats.damage.to_string()),
        ("Shots", stats.rounds.to_string()),
        ("Delay", format!("{}T", stats.delay)),
    ])
}

impl Switch<'_> {
    pub(super) fn draw(&self, c: &mut Canvas) {
        let [x, y, w, h] = producer_box(c, 2);
        let prefix = if self.pending { "NEXT" } else { "D  TO" };
        let color = if self.blocked.is_none() || self.pending {
            GOLD
        } else {
            MUTED
        };
        let title = format!("{prefix} {}", self.label);
        let terms = format!("{} CR / {} TICKS", self.cost, self.ticks);
        let note = if self.pending {
            &terms
        } else {
            self.blocked.unwrap_or(&terms)
        };
        c.rect(x, y, w, h, 0x172833);
        c.rect(x, y, 3., h, color);
        for (line, offset, scale, ink) in
            [(title.as_str(), 7., 1.35, color), (note, 24., 1.08, MUTED)]
        {
            c.text(
                x + 12.,
                y + offset,
                line,
                ((w - 24.) / (9. * line.chars().count() as f32)).min(scale),
                ink,
            );
        }
    }
}

pub(super) fn draw(app: &App, c: &mut Canvas, world: &World, id: UnitId) {
    if c.no_hud || app.help_open || app.bookmarks.open {
        return;
    }
    let Some(state) = &app.state else { return };
    let Some(profile) = world.factory_profile(state.player, id) else {
        return;
    };
    let button = producer_box(c, 0);
    let pointer = app.grab.is_none() && app.drag_start.is_none() && !app.panning_map;
    let cursor = app.cursor.map(|v| v / c.scale);
    let hover = pointer && contains(button, cursor);
    let [x, y, w, _] = button;
    let accent = if hover { GOLD } else { MUTED };
    c.rect(x + w - 22., y + 5., 14., 14., accent);
    c.text(x + w - 20., y + 7., "i", 1.25, INK);
    if hover {
        card(
            c,
            state.player,
            app.factory_label(state),
            &profile,
            world.placed_aa(state.player).unwrap_or(false),
            world.placed_capacity(state.player),
        );
    } else if pointer
        && contains(producer_box(c, 2), cursor)
        && let Some(switch) = world
            .unit(id)
            .and_then(|site| app.factory_switch(world, site))
    {
        let bottom = c.board_bottom() - 6.;
        app.compare_designs(
            c,
            world,
            !switch.alternate,
            [x, bottom, WIDTH],
            switch.blocked,
        );
    }
}

fn card(
    c: &mut Canvas,
    owner: Player,
    label: Option<&str>,
    profile: &FactoryProfile,
    dual: bool,
    capacity: Option<u8>,
) {
    let x = producer_box(c, 0)[0];
    let y = c.board_bottom() - HEIGHT - 6.;
    c.rect(x, y, WIDTH, HEIGHT, INK);
    c.rect(x + 1., y + 1., WIDTH - 2., 30., 0x203342);
    c.rect(x, y, 4., HEIGHT, art::team(owner));
    let title = format!("P{}  {}", owner.0, label.unwrap_or("FACTORY VEHICLE"));
    let targets = if dual { "GROUND + AIR" } else { "GROUND" };
    let weapon = format!("{targets} / {}", profile.effect);
    for (left, width, text, color) in [(16., 324., title, PAPER), (352., 192., weapon, GOLD)] {
        let scale = (width / (9. * text.chars().count() as f32)).min(1.5);
        c.text(x + left, y + 16. - 4. * scale, &text, scale, color);
    }
    // Volley is the total across all shots, including special effects.
    let fields = [
        ("HP", profile.hp.to_string()),
        ("ARMOR", profile.armor.to_string()),
        ("RANGE", profile.range_text()),
        ("VOLLEY", profile.damage.to_string()),
        ("SHOTS", profile.rounds.to_string()),
        ("DELAY", format!("{}T", profile.delay)),
    ];
    let stride = if capacity.is_some() { 76. } else { 90. };
    let ammo = capacity.map(|n| ("AMMO", n.to_string()));
    for (i, (key, value)) in fields.into_iter().chain(ammo).enumerate() {
        let left = x + 16. + i as f32 * stride;
        c.text(left, y + 40., key, 1.25, MUTED);
        let scale = ((stride - 10.) / (9. * value.len() as f32)).min(1.7);
        c.text(left, y + 60., &value, scale, PAPER);
    }
}

#[cfg(test)]
mod tests {
    use super::super::{KeyCode, tests::click};
    use super::*;
    use crate::display::{scene::factory_keys, tests::client};
    use moon2510::{
        research::{Mode, Queue},
        session::TICKS_PER_TURN,
        skirmish,
        turns::{Host, MachineId, OrderNo, OrderSource},
        world::Building,
    };

    #[test]
    fn uniform_factories_keep_the_cancel_button() {
        let mut app = client();
        let state = app.state.as_ref().unwrap();
        let world = state.game.world();
        let site = world
            .units()
            .find(|u| u.is_factory() && u.player() == state.player)
            .unwrap();
        app.selected = [site.id()].into();
        assert!(app.factory_switch(world, site).is_none());
        let c = Canvas::new(800, 500);
        let [x, y, ..] = producer_box(&c, 2);
        assert_eq!(
            app.builder_hud_hit(&c, state, [x + 1., y + 1.]),
            Some(KeyCode::KeyX)
        );
        assert!(app.key(KeyCode::KeyD).is_err());
        assert!(app.inputs.is_empty());
    }

    fn build(game: &mut crate::Session, buildings: &[Building]) -> crate::Result<()> {
        let mut host = Host::new(2)?;
        let mut sources = [0, 1].map(|slot| OrderSource::new(MachineId(slot), OrderNo(0)).unwrap());
        for &building in buildings {
            for builder in game.world().units().filter(|u| u.is_builder()) {
                let unit = builder.id();
                let at = crate::terminal::build_sites(game.world(), unit, building)[0];
                let source = &mut sources[usize::from(builder.player().0)];
                host.submit(source.issue(Command::Construct { unit, building, at })?)?;
            }
            let ticks = game.world().construction_ticks(building).unwrap();
            for _ in (0..ticks).step_by(TICKS_PER_TURN) {
                game.advance(host.seal()?)?;
            }
        }
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_factory_switch_prices_undo_and_replay_follow_the_presented_design()
    -> crate::Result<()> {
        use moon2510::replay::{Recorder, Replay};
        use std::{
            fs::{self, File},
            io::BufReader,
        };
        let wd = std::path::PathBuf::from(std::env::var("MOON_WD")?);
        let data = crate::Archive::open(&wd)?;
        let params = data.parameters()?;
        let queue = Queue::new(2, Mode::Skirmish)?;
        let (hull, gun) = params.ed_vehicle_design(false)?;
        // The installed opening pairs can have the same price.
        let selected = params
            .ground_designs(&queue)?
            .find(|d| !params.is_builder_default(d).unwrap())
            .expect("alternate opening design");
        let original = format!("{hull} + {gun}");
        let alternate = format!("{} + {}", selected.hull, selected.weapon);
        let (map, land) = data.mission("Every Army")?;
        let mut state = client().state.unwrap();
        state.game = skirmish::installed_builders(land.clone(), &map, &params, 2, 12)?
            .with_builder_design_slots(&params, selected.ids, 0b10)?;
        build(&mut state.game, &[Building::PowerPlant, Building::Factory])?;
        let player = state.player;
        let world = state.game.world();
        let [unit, enemy] = [player, Player(1)].map(|p| {
            world
                .units()
                .find(|u| u.is_factory() && u.player() == p)
                .unwrap()
                .id()
        });
        let credits = world.credits(player);
        let mut app = App::new(state);
        assert_eq!(
            app.factory_label(app.state.as_ref().unwrap()),
            Some("DEFAULT")
        );
        app.factory_keys = factory_keys(&data, app.state.as_ref().unwrap()).unwrap();
        app.selected = [enemy].into();
        assert!(app.key(KeyCode::KeyD).is_err());
        app.selected = [unit].into();
        for key in [KeyCode::KeyV, KeyCode::KeyY, KeyCode::KeyB] {
            app.key(key)?;
            assert!(app.key(KeyCode::KeyD).is_err());
            app.key(KeyCode::Backspace)?;
        }
        let mut c = Canvas::new(800, 500);
        click(&mut app, producer_box(&c, 2));
        assert_eq!(
            app.inputs,
            [Command::FactoryDesign {
                unit,
                alternate: true
            }]
        );
        for key in [KeyCode::KeyD, KeyCode::KeyB, KeyCode::KeyX] {
            assert!(app.key(key).is_err());
        }
        let state = app.state.as_ref().unwrap();
        let w = app.visible_world(state);
        let switch = app.factory_switch(w, w.unit(unit).unwrap()).unwrap();
        assert!(switch.pending);
        assert_eq!(switch.label, alternate);
        assert_eq!(
            (switch.cost, switch.ticks),
            (selected.price(), selected.ticks())
        );
        assert_eq!(app.factory_label(state), Some(original.as_str()));
        assert_eq!(app.available(w, player), credits);
        app.frame(&mut c, state);
        click(&mut app, producer_box(&c, 1));
        assert!(app.inputs.is_empty());
        app.key(KeyCode::KeyD)?;

        let path = std::env::temp_dir().join(format!("moon-switch-{}.rec", std::process::id()));
        let game = &app.state.as_ref().unwrap().game;
        let mut tape = Recorder::start(File::create_new(&path)?, game)?;
        let turn = crate::local_turn(game, player, app.inputs.clone())?;
        let mut recorded = crate::Session::restore(land.clone(), &game.save())?;
        tape.record(&turn, &recorded.advance(turn.clone())?)?;
        drop(tape.finish()?);
        app.submit()?;
        app.show_frame(TICKS_PER_TURN);
        app.key(KeyCode::KeyB)?;
        let state = app.state.as_ref().unwrap();
        assert_eq!(app.planned_cost(state.game.world()), selected.price());
        assert_eq!(app.factory_label(state), Some(alternate.as_str()));
        assert_eq!(
            state.game.world().factory_profile(player, unit),
            Some(selected.factory_profile())
        );
        app.key(KeyCode::KeyX)?;
        assert!(app.key(KeyCode::KeyD).is_err());
        assert_eq!(
            app.available(app.state.as_ref().unwrap().game.world(), player),
            credits
        );
        app.key(KeyCode::Backspace)?;
        app.key(KeyCode::Backspace)?;
        app.key(KeyCode::KeyD)?;
        assert_eq!(
            app.inputs,
            [Command::FactoryDesign {
                unit,
                alternate: false
            }]
        );

        // Reopen with both players on the alternate. Reviewing the earlier
        // boundary must still show the initial default without reloading PAR.
        let (game, reader) = Replay::open(land, BufReader::new(File::open(&path)?))?;
        let mut state = client().state.unwrap();
        state.game = game;
        state.auto = true;
        state.playback = Some(reader);
        let mut viewer = App::new(state);
        viewer.submit()?;
        viewer.factory_keys = factory_keys(&data, viewer.state.as_ref().unwrap()).unwrap();
        for (key, expected) in [
            (KeyCode::PageUp, &original),
            (KeyCode::PageDown, &alternate),
        ] {
            viewer.key(key)?;
            viewer.key(KeyCode::KeyD)?;
            assert!(viewer.inputs.is_empty());
            assert_eq!(
                viewer.factory_label(viewer.state.as_ref().unwrap()),
                Some(expected.as_str())
            );
        }
        drop(viewer);
        fs::remove_file(path)?;
        Ok(())
    }

    #[test]
    fn half_tile_ranges_and_largest_fields_fit_above_the_hud() {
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
        for (label, capacity) in [(None, None), (Some(long.as_str()), Some(u8::MAX))] {
            let mut c = Canvas::new(800, 500);
            card(&mut c, Player(3), label, &profile, false, capacity);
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
    fn installed_placed_factory_uses_the_viewers_saved_vehicle() -> crate::Result<()> {
        use crate::display::scene::factory_line;
        let data = crate::archive(std::env::var("MOON_WD")?)?;
        let game = crate::terminal::placed_solar_fixture()?;
        let mut state = client().state.unwrap();
        state.game = crate::Session::restore(game.world().land().clone(), &game.save())?;
        let mut app = App::new(state);
        let labels = factory_keys(&data, app.state.as_ref().unwrap()).unwrap();
        for (slot, name, fallback, dual) in [
            (0, "UCSUSL1 + UCSWTCH1", "UCS VEHICLE", true),
            (1, "EDUST1 + EDWCA1", "ED VEHICLE", false),
            (2, "LCULU1 + LCWCH1", "LC VEHICLE", true),
            (3, "UCSUSL1 + UCSWTCH1", "UCS VEHICLE", true),
        ] {
            let owner = Player(slot);
            app.state.as_mut().unwrap().player = owner;
            let state = app.state.as_ref().unwrap();
            let w = app.visible_world(state);
            let factory = w
                .units()
                .find(|u| u.is_factory() && u.player() == owner && !w.is_airfield(u.id()))
                .unwrap();
            let other = w
                .units()
                .find(|u| u.is_factory() && u.player() != owner)
                .unwrap();
            let id = factory.id();
            let profile = w.factory_profile(owner, id).unwrap();
            assert_eq!(w.placed_aa(owner), Some(dual));
            let (kind, capacity) = if dual {
                ("SHARED", 100)
            } else {
                ("GROUND", 60)
            };
            assert_eq!(w.placed_capacity(owner), Some(capacity));
            assert!(app.factory_switch(w, factory).is_none());
            let mut c = Canvas::new(1200, 740);
            let [x, y, _, _] = producer_box(&c, 0);
            app.cursor = [x + 10., y + 10.];
            for local in [false, true] {
                app.factory_keys = if local {
                    labels.clone()
                } else {
                    Default::default()
                };
                let label = app.factory_label(state).unwrap();
                assert!(
                    label.eq_ignore_ascii_case(if local { name } else { fallback }),
                    "{label}"
                );
                assert_eq!(
                    factory_line(w, owner, id, label),
                    Some(format!(
                        "{label}   {} CR   {} TICKS   {kind} AMMO {capacity}",
                        w.vehicle_cost(id),
                        w.vehicle_ticks(id)
                    ))
                );
                assert!(factory_line(w, owner, other.id(), label).is_none());
                c.vertices.clear();
                draw(&app, &mut c, w, other.id());
                assert!(c.vertices.is_empty());
                draw(&app, &mut c, w, id);
                let mut expected = Canvas::new(1200, 740);
                card(
                    &mut expected,
                    owner,
                    Some(label),
                    &profile,
                    dual,
                    Some(capacity),
                );
                assert!(c.vertices.windows(expected.vertices.len()).any(|row| {
                    row.iter()
                        .zip(&expected.vertices)
                        .all(|(a, b)| a.pos == b.pos && a.color == b.color)
                }));
            }
        }
        assert!(app.inputs.is_empty());
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_unpowered_factories_preview_their_own_vehicle_after_restore() -> crate::Result<()>
    {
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
        build(&mut game, &[Building::Factory])?;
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
            assert_eq!(profile, design.factory_profile());
            assert_eq!(profile.hp, design.max_hp());
            assert_eq!(profile.damage, design.damage());
            assert_eq!(profile.range_half_tiles.div_ceil(2), design.range());
            for (alternate, product) in [(false, default), (true, custom)] {
                let rows = comparison(w, alternate).unwrap();
                let stats = product.factory_profile();
                assert_eq!(
                    rows[0].1,
                    format!("{} CR / {}T", product.price(), product.ticks())
                );
                assert_eq!(rows[1].1, format!("{} / {}", stats.hp, stats.armor));
                assert_eq!(rows[3].1, stats.range_text());
                assert_eq!(rows[4].1, stats.damage.to_string());
            }
            let mut expected = Canvas::new(800, 500);
            let label = format!("{hull} + {gun}");
            card(&mut expected, owner, Some(&label), &profile, false, None);
            for slot in [0, 1, 2] {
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
                } else if slot == 2 {
                    assert!(above.count() > expected.vertices.len());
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
