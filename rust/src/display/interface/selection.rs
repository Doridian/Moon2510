//! Owner-only details for the displayed tick. Group buttons follow stable unit order.
pub(super) mod roster;
mod stats;
mod work;
use super::{Action, GOLD, TEXT, button, frame, inside, label};
use crate::{
    Match,
    display::{
        App, Canvas, art, light, models,
        scene::{self, INK, MUTED},
    },
    terminal,
};
use moon2510::world::{Command, Unit, UnitId, World};
use work::Details;

fn health(c: &mut Canvas, [x, y, w, h]: [f32; 4], unit: &Unit) {
    let fraction = f32::from(unit.hp()) / f32::from(unit.max_hp());
    let color = if fraction <= 0.25 {
        0xeb654d
    } else if fraction <= 0.5 {
        GOLD
    } else {
        0x67d694
    };
    c.rect(x, y, w, h, INK);
    c.rect(x, y, w * fraction, h, color);
}

fn name(world: &World, u: &Unit) -> &'static str {
    if let Some(kind) = u.grid_kind() {
        terminal::grid_site_name(kind)
    } else if let Some(kind) = u.lc_kind() {
        terminal::lc_site_name(kind)
    } else if world.is_airfield(u.id()) {
        "AIRFIELD"
    } else if let Some(kind) = u.building() {
        scene::building_name(kind)
    } else if u.is_builder() {
        "BUILDER"
    } else if u.is_carrier() {
        "CARRIER"
    } else if world.placed_courier(u.id()) {
        "COURIER"
    } else if u.is_aircraft() {
        "AIRCRAFT"
    } else if u.is_ship() {
        "SHIP"
    } else if terminal::unarmed(u) {
        "UNARMED VEHICLE"
    } else {
        "VEHICLE"
    }
}

fn ammo(u: &Unit) -> String {
    if let Some((left, capacity)) = u.placed_ammo() {
        if let Some((n, cap)) = u.flank_ammo() {
            return format!("GND {left}/{capacity}  DUAL 2X {n}/{cap}");
        }
        let guns = u
            .linked_guns()
            .max(u.lc_guns())
            .max(u.grid_kind().map_or(0, |k| k.guns()));
        let mut line = format!("AMMO {left}/{capacity}");
        if guns > 1 {
            line.push_str(&format!(" PER GUN X{guns}"));
        }
        if let Some(cost @ 2..) = u.placed_ammo_cost() {
            line.push_str(&format!("  -{cost}/SHOT"));
        }
        return line;
    }
    let mut line = u
        .ammo()
        .map_or_else(String::new, |(n, max)| format!("AMMO {n}/{max}"));
    if !u.shared_anti_air()
        && let Some((n, max)) = u.anti_air_ammo()
    {
        line.push_str(&format!("  AA {n}/{max}"));
    }
    if line.is_empty()
        && let Some((stored, cap)) = u.battery()
    {
        return format!("STORAGE {stored}/{cap}");
    }
    line
}

fn action(u: &Unit, order: Option<Command>) -> String {
    match order {
        Some(Command::Attack { target, .. }) => format!("ATTACK #{}", target.get()),
        Some(Command::Move { to, .. }) => format!("MOVE {},{}", to.x, to.y),
        Some(Command::AttackMove { to, .. }) if to == u.pos() => "HOLD AND ATTACK".into(),
        Some(Command::AttackMove { to, .. }) => format!("ATTACK MOVE {},{}", to.x, to.y),
        Some(Command::Patrol { to, .. }) => format!("PATROL TO {},{}", to.x, to.y),
        Some(Command::Harvest { .. }) if u.cargo() > 0 => "RETURNING CARGO".into(),
        Some(Command::Harvest { at, .. }) => format!("HARVEST {},{}", at.x, at.y),
        Some(Command::Enter { to, .. }) => format!("ENTER {},{}", to.x, to.y),
        Some(Command::Shaft { at, .. }) => format!("SHAFT {},{}", at.x, at.y),
        Some(Command::Construct { building, .. }) => {
            format!("BUILD {}", scene::building_name(building))
        }
        Some(Command::CancelConstruction { .. }) => "CANCEL BUILD".into(),
        Some(Command::Stop { .. }) => "STOP".into(),
        _ => "IDLE".into(),
    }
}

impl App {
    fn selection_title(&self, world: &World, u: &Unit) -> &str {
        if world.factory_choice(u.player()).is_some()
            && u.building().is_none()
            && !terminal::unarmed(u)
        {
            self.product_label(world.alternate_vehicle(u.id()))
        } else {
            name(world, u)
        }
    }

    // Resolve switches against the displayed grid. A switch on another
    // site can change this building's supply without changing its setting.
    fn dock_power(
        &self,
        world: &World,
        u: &Unit,
        work_change: bool,
        supply: Option<bool>,
    ) -> (String, bool) {
        let id = u.id();
        let toggle = self.pending_power(id);
        let mut status = match (toggle, supply) {
            (Some(false), _) => "POWER OFF",
            (_, None) => "POWER ORDER UNAVAILABLE",
            (Some(true), Some(false)) => "ON / NO SUPPLY",
            (Some(true), Some(true)) => "POWER ON",
            (None, Some(_)) if world.can_switch_power(id) && !world.power_enabled(id) => {
                "SWITCHED OFF"
            }
            (None, Some(true)) => "POWERED",
            (None, Some(false)) => "NO POWER",
        }
        .to_owned();
        if work_change
            || toggle.is_some()
            || !self.inputs.is_empty() && supply != Some(world.powered(id))
        {
            status.insert_str(0, "PLAN  ");
        }
        (status, supply == Some(true))
    }

    fn dock_details(&self, state: &Match, u: &Unit) -> Details {
        let supply = if u.player() == state.player && u.building().is_some() {
            self.planned_supply(self.visible_world(state), u)
        } else {
            None
        };
        self.details_with_supply(state, u, supply)
    }

    fn details_with_supply(&self, state: &Match, u: &Unit, supply: Option<bool>) -> Details {
        if u.player() != state.player {
            return Details::plain(Default::default());
        }
        let world = self.visible_world(state);
        let id = u.id();
        let viewer = state.player;
        let balance = || format!("BALANCE {}", self.available(world, viewer));
        let pos = u.pos();
        let mut hull = format!("ARMOR {}", u.armor());
        if let Some((n, max)) = u.shield() {
            hull.push_str(&format!("   SHIELD {n}/{max}"));
        }
        if let Some(rank) = terminal::rank_status(u, viewer) {
            hull.push_str(&format!("   {rank}"));
        }
        if let Some(price) = world.sale_price(id) {
            let pending = self.inputs.iter().rev().find_map(|cmd| match *cmd {
                Command::Sell { unit, enabled } if unit == id => Some(enabled),
                _ => None,
            });
            let line = match (pending, u.sale_ticks()) {
                (Some(true), _) => Some("SALE PLANNED".into()),
                (None, Some(left)) => Some(format!("SELLING IN {left} TICKS")),
                _ => None,
            };
            if let Some(line) = line {
                return Details::plain([line, format!("ON SALE +{price} CR"), balance(), hull]);
            }
        }
        if let Some(details) = self.work_details(state, u, supply) {
            return details;
        }

        let order = scene::dock_order(world, viewer, id, &self.displayed_inputs(world));
        let mut task = action(u, order);
        if u.is_builder() {
            return Details::plain([
                task,
                format!("POSITION {},{}", pos.x, pos.y),
                balance(),
                hull,
            ]);
        }
        if u.building().is_some() {
            task = self.dock_power(world, u, false, supply).0;
            if !terminal::unarmed(u) {
                task.push_str("  AUTO FIRE");
            }
        }
        if u.electronics_offline() {
            task.push_str("  DISABLED");
        }
        let mut info = if terminal::unarmed(u) {
            if u.is_carrier() || u.cargo() > 0 {
                format!("CARGO {}/{}", u.cargo(), world.cargo_capacity())
            } else {
                format!("POSITION {},{}", pos.x, pos.y)
            }
        } else {
            let reload = u.reload_ticks();
            match u.anti_air_reload() {
                Some(_) if u.shared_anti_air() => format!("GROUND + AIR   RELOAD {reload}T"),
                Some(aa) if u.can_attack_ground() => format!("RELOAD   GND {reload}T   AA {aa}T"),
                Some(aa) => format!("AIR ONLY   RELOAD {aa}T"),
                None => format!("GROUND   RELOAD {reload}T"),
            }
        };
        if u.can_attack_ground() && u.cargo() > 0 {
            info.push_str(&format!("  CARGO {}", u.cargo()));
        }
        if let Some(phase) = terminal::flight_status(u) {
            task.push_str(&format!("   {phase}"));
        }
        let mut stock = terminal::supply_status(world, u, viewer).unwrap_or_else(|| ammo(u));
        if stock.is_empty() {
            stock = if let Some(price) = world.sale_price(id) {
                format!("SALE VALUE {price}")
            } else if !terminal::unarmed(u) {
                format!("POSITION {},{}", pos.x, pos.y)
            } else {
                balance()
            };
        }
        Details::plain([task, info, stock, hull])
    }

    // Only a single owned unit gets a portrait. Resolve its displayed
    // loadout and pose even when the camera no longer covers its tile.
    fn dock_portrait(
        &self,
        c: &mut Canvas,
        state: &Match,
        u: &Unit,
        [x, y, w, h]: [f32; 4],
        cursor: [f32; 2],
    ) -> (f32, bool) {
        let side = (w - 244.).min(h).min(144.);
        if c.no_hud || side < 96. {
            return (0., false);
        }
        let world = self.visible_world(state);
        let model = self
            .model
            .as_deref()
            .filter(|_| !self.symbols_only)
            .and_then(|models| {
                let index = models.visible_index(u, world, state.player)?;
                Some((models, index, models.meshes.get(index)?))
            });
        let top = y + (h - side) * 0.5;
        let left = x + 6.;
        let inner = side - 12.;
        let card = [x, top, side, side];
        let hit = model.is_some() && inside(card, cursor);
        let hint = hit && !self.dock.no_tips;
        frame(c, 35, 0, card);
        let top = top + 6.;
        c.rect(left, top, inner, inner, 0x101f2c);
        // The same area switches back to the model (SelectionPage command
        // 0x6000). Without a model the readout remains useful on its own.
        let Some((models, index, mesh)) = model.filter(|_| !self.dock.portrait_stats) else {
            stats::draw(c, u, [left, top, inner, inner], hint);
            return (side, hit);
        };
        for n in 1..8 {
            let offset = n as f32 * inner / 8.;
            let color = if n == 4 { 0x284152 } else { 0x1b3140 };
            c.rect(left + offset, top, 1., inner, color);
            c.rect(left, top + offset, inner, 1., color);
        }

        // Cancel the shader's status-bar allowance in this flat view.
        let span = inner * 0.96;
        let rect = c.model_rect([left + inner * 0.5, top + inner * 0.5 - span * 0.09], span);
        let facing = self.headings.sample(u.id(), self.phase);
        let mut instance = models
            .board_instance(index, u.id(), rect, facing)
            .with_shadow([0.; 4]);
        if !mesh.damage.is_empty() {
            instance = instance.with_health(u.hp(), u.max_hp());
        }
        instance.heat_glow = light::heat_glow(u.player(), state.player, u.temperature());
        instance.signal = art::factory_signal(world, u, state.player);
        c.placements.portrait = Some(models::Portrait {
            index,
            instance,
            split: c.vertices.len(),
            clip: [left / c.w, top / c.h, inner / c.w, inner / c.h],
        });
        let color = art::team(u.player());
        for dx in [0., 1.] {
            for dy in [0., 1.] {
                c.rect(
                    left + dx * (inner - 8.),
                    top + dy * (inner - 2.),
                    8.,
                    2.,
                    color,
                );
                c.rect(
                    left + dx * (inner - 2.),
                    top + dy * (inner - 8.),
                    2.,
                    8.,
                    color,
                );
            }
        }
        if hint {
            let y = top + inner - 23.;
            c.rect(left + 8., y, inner - 16., 19., INK);
            label(c, [left + 8., y, inner - 16., 19.], "SHOW STATS", GOLD);
        }
        (side, hit)
    }

    pub(super) fn dock_selection(
        &self,
        c: &mut Canvas,
        state: &Match,
        [x, y, w, h]: [f32; 4],
        cursor: [f32; 2],
    ) -> Option<Action> {
        let world = self.visible_world(state);
        c.placements.portrait = None;
        let units: Vec<_> = self
            .selected
            .iter()
            .filter_map(|&id| world.unit(id))
            .filter(|u| {
                u.player() == state.player
                    && u.layer() == self.camera.layer
                    && world.visible_unit(state.player, u)
            })
            .collect();
        match units.as_slice() {
            [] => label(c, [x, y, w, h], "NO SELECTION", MUTED),
            [u] => {
                let (reserved, hit) = self.dock_portrait(c, state, u, [x, y, w, h], cursor);
                let (x, w) = (x + reserved, w - reserved);
                let title = self.selection_title(world, u);
                label(
                    c,
                    [x + 6., y + 2., w * 0.55 - 6., 24.],
                    &format!("{title} #{}", u.id().get()),
                    GOLD,
                );
                label(
                    c,
                    [x + w * 0.55, y + 2., w * 0.45 - 6., 24.],
                    &format!("HP {}/{}", u.hp(), u.max_hp()),
                    TEXT,
                );
                health(c, [x + 8., y + 27., w - 16., 4.], u);
                self.dock_details(state, u)
                    .draw(c, [x + 6., y + 33., w - 12., h - 36.]);
                return hit.then_some(Action::Portrait);
            }
            group => {
                let count = group.len();
                const PER_PAGE: usize = 24;
                let pages = count.div_ceil(PER_PAGE);
                // Retain the page only for this group. Layer changes and
                // losses can shrink the visible subset between two clicks.
                let page = self
                    .selection_page
                    .as_ref()
                    .filter(|(members, _)| *members == self.selected)
                    .map_or(0, |(_, index)| (*index).min(pages - 1));
                let start = page * PER_PAGE;
                let shown = count.min(PER_PAGE);
                let mut hit = None;
                if pages > 1 {
                    if page > 0 && button(c, [x + 4., y, 72., 23.], cursor, "PREV", false) {
                        hit = Some(Action::SelectionPage(page - 1));
                    }
                    if page + 1 < pages
                        && button(c, [x + w - 76., y, 72., 23.], cursor, "NEXT", false)
                    {
                        hit = Some(Action::SelectionPage(page + 1));
                    }
                    label(
                        c,
                        [x + 80., y + 2., w - 160., 22.],
                        &format!("{count} SELECTED   {} / {pages}", page + 1),
                        GOLD,
                    );
                } else {
                    label(
                        c,
                        [x + 5., y + 2., w - 10., 22.],
                        &format!("{count} SELECTED   CLICK TO SELECT"),
                        GOLD,
                    );
                }
                let cols = match count {
                    2..=4 => 2,
                    5..=9 => 3,
                    10..=16 => 4,
                    _ => 6,
                };
                let dx = (w - 8.) / cols as f32;
                let dy = (h - 28.) / shown.div_ceil(cols) as f32;
                for (i, u) in group.iter().skip(start).take(shown).enumerate() {
                    let left = x + 6. + (i % cols) as f32 * dx;
                    let top = y + 25. + (i / cols) as f32 * dy;
                    let mut title = format!("#{}", u.id().get());
                    if cols <= 3 {
                        title = format!("{} {title}", name(world, u));
                    }
                    if button(c, [left, top, dx - 4., dy - 4.], cursor, &title, false) {
                        hit = Some(Action::Select(u.id()));
                    }
                    health(c, [left + 3., top + dy - 8., dx - 10., 2.], u);
                }
                return hit;
            }
        }
        None
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::display::tests::client;
    use moon2510::{
        land::Land,
        session::{Session, TICKS_PER_TURN},
        world::{Player, Pos},
    };

    fn details(app: &App, id: UnitId) -> [String; 4] {
        let state = app.state.as_ref().unwrap();
        app.dock_details(state, app.visible_world(state).unit(id).unwrap())
            .lines
    }

    fn hit(app: &App, cursor: [f32; 2]) -> Option<UnitId> {
        let mut c = Canvas::new(1200, 740);
        let state = app.state.as_ref().unwrap();
        match app.dock_selection(&mut c, state, [100., 100., 340., 144.], cursor) {
            Some(Action::Select(id)) => Some(id),
            None => None,
            _ => panic!("unexpected selection action"),
        }
    }

    #[test]
    fn portrait_hit_is_reversible_and_requires_a_displayable_owned_model() {
        let mut app = client();
        let state = app.state.as_ref().unwrap();
        let world = state.game.world();
        let tank = world
            .units()
            .find(|u| u.player() == state.player && u.can_attack_ground())
            .unwrap()
            .id();
        let other = world
            .units()
            .find(|u| u.player() != state.player)
            .unwrap()
            .id();
        let mut catalog = models::Models::default();
        catalog.add_skirmish_models(world);
        let mut c = Canvas::new(1200, 740);
        let draw = |app: &App, c: &mut Canvas, point| {
            c.vertices.clear();
            app.dock_selection(
                c,
                app.state.as_ref().unwrap(),
                [100., 100., 340., 144.],
                point,
            )
        };
        // At this width the 96px square is vertically centered.
        let hit = [101., 125.];
        app.selected = [tank].into();
        assert_eq!(draw(&app, &mut c, hit), None);
        let fallback = c.vertices.len();
        app.model = Some(catalog.into());
        for stats in [false, true] {
            app.dock.portrait_stats = stats;
            assert_eq!(draw(&app, &mut c, hit), Some(Action::Portrait));
            assert_eq!(c.placements.portrait.is_none(), stats);
            assert_eq!(draw(&app, &mut c, [101., 123.]), None);
            assert_eq!(draw(&app, &mut c, [196., 125.]), None);
            if stats {
                assert_eq!(c.vertices.len(), fallback);
            }
        }
        app.symbols_only = true;
        assert_eq!(draw(&app, &mut c, hit), None);
        assert_eq!(c.vertices.len(), fallback);
        app.symbols_only = false;
        app.camera.layer = moon2510::mission::Layer::Tunnel;
        assert_eq!(draw(&app, &mut c, hit), None);
        app.camera.layer = moon2510::mission::Layer::Surface;
        app.selected = [other].into();
        assert_eq!(draw(&app, &mut c, hit), None);
        assert!(details(&app, other).iter().all(String::is_empty));
    }

    #[test]
    fn portrait_follows_displayed_model_and_clears_on_group_or_symbol_view() -> crate::Result<()> {
        let mut app = client();
        let state = app.state.as_ref().unwrap();
        let world = state.game.world();
        let own = |unit: &Unit| unit.player() == state.player;
        let vehicle = world.units().find(|u| own(u) && !u.is_factory()).unwrap();
        let factory = world.units().find(|u| own(u) && u.is_factory()).unwrap();
        let enemy = world.units().find(|u| !own(u)).unwrap().id();
        let mut catalog = models::Models::default();
        catalog.add_skirmish_models(world);
        let index = |u| catalog.visible_index(u, world, state.player).unwrap();
        let (tank, bay) = (index(vehicle), index(factory));
        let (vehicle, factory) = (vehicle.id(), factory.id());
        let draw = |app: &App, c: &mut Canvas, width| {
            let state = app.state.as_ref().unwrap();
            assert!(
                app.dock_selection(c, state, [100., 100., width, 144.], [f32::NAN; 2])
                    .is_none()
            );
        };
        app.selected = [vehicle].into();
        let mut c = Canvas::new(1200, 740);
        draw(&app, &mut c, 440.);
        assert!(c.placements.portrait.is_none());
        app.model = Some(catalog.into());
        for (width, side) in [(340., 96.), (440., 144.)] {
            c.vertices.clear();
            c.placements.yaw = 1.;
            c.placements.perspective = Some([0., 720., 740.]);
            c.rect(0., 0., 1., 1., INK);
            c.placements.split = c.vertices.len();
            draw(&app, &mut c, width);
            let p = c.placements.portrait.as_ref().unwrap();
            assert_eq!(p.index, tank);
            assert!(p.split > c.placements.split && p.split < c.vertices.len());
            assert_eq!(p.split % 3, 0);
            assert!(c.placements.instances.is_empty());
            assert_eq!(p.instance.shadow, [0.; 4]);
            assert_eq!(p.instance.depth_ratio, 1.);
            let inner = side - 12.;
            assert_eq!(
                p.clip,
                [
                    106. / c.w,
                    (172. - inner * 0.5) / c.h,
                    inner / c.w,
                    inner / c.h
                ]
            );
            let mut flat = Canvas::new(1200, 740);
            draw(&app, &mut flat, width);
            assert_eq!(p.instance, flat.placements.portrait.unwrap().instance);
        }
        app.selected = [vehicle, factory].into();
        draw(&app, &mut c, 440.);
        assert!(c.placements.portrait.is_none());
        app.selected = [enemy].into();
        draw(&app, &mut c, 440.);
        assert!(c.placements.portrait.is_none());
        app.selected = [factory].into();
        app.queue(&[Command::Produce { unit: factory }])?;
        draw(&app, &mut c, 440.);
        assert_eq!(
            c.placements.portrait.as_ref().unwrap().instance.signal,
            [0.; 4]
        );
        app.submit()?;
        draw(&app, &mut c, 440.);
        let p = c.placements.portrait.as_ref().unwrap();
        assert_eq!(p.index, bay);
        assert_ne!(p.instance.signal, [0.; 4]);
        app.symbols_only = true;
        draw(&app, &mut c, 440.);
        assert!(c.placements.portrait.is_none());
        Ok(())
    }

    #[test]
    fn large_groups_stay_inside_the_dock_and_on_the_active_layer() -> crate::Result<()> {
        let mut state = client().state.unwrap();
        let mut world = World::new(Land::flat(64, 16)?, 12);
        let mut ids = Vec::new();
        for x in 1..=25 {
            ids.push(world.spawn(Player(0), Pos { x, y: 4 })?);
        }
        world.spawn(Player(1), Pos { x: 57, y: 4 })?;
        state.game = Session::new(world, 2)?;
        let mut app = App::new(state);
        app.selected = ids.iter().copied().collect();
        assert_eq!(hit(&app, [120., 133.]), Some(ids[0]));
        assert_eq!(hit(&app, [410., 225.]), Some(ids[23]));
        assert_eq!(hit(&app, [120., 252.]), None);
        let mut c = Canvas::new(1200, 740);
        let next = [590., 562.];
        let previous = [200., 562.];
        let original = app.selected.clone();
        for (button, index) in [(next, 24), (previous, 0), (next, 24)] {
            assert!(app.dock_click(&mut c, button, crate::display::MouseButton::Left)?);
            assert_eq!(hit(&app, [120., 133.]), Some(ids[index]));
            assert_eq!(app.selected, original);
        }
        app.submit()?;
        assert_eq!(hit(&app, [120., 133.]), Some(ids[24]));
        app.show_frame(crate::display::TICKS_PER_TURN);
        assert_eq!(hit(&app, [120., 133.]), Some(ids[24]));
        let before = app.state.as_ref().unwrap().game.save();
        assert_eq!(hit(&app, [195., 133.]), None);
        app.shift = true;
        assert!(app.dock_click(&mut c, [200., 590.], crate::display::MouseButton::Left)?);
        assert!(!app.selected.contains(&ids[24]));
        assert_eq!(app.selected.len(), 24);
        assert_eq!(hit(&app, [120., 133.]), Some(ids[0]));
        assert!(app.inputs.is_empty());
        assert_eq!(app.state.as_ref().unwrap().game.save(), before);
        app.camera.layer = moon2510::mission::Layer::Tunnel;
        assert_eq!(hit(&app, [120., 133.]), None);
        Ok(())
    }

    #[test]
    fn dock_hits_only_owned_members_and_hides_unseen_attack_targets() -> crate::Result<()> {
        let mut state = client().state.unwrap();
        let mut w = World::new(Land::flat(64, 16)?, 12);
        let first = w.spawn(Player(0), Pos { x: 2, y: 5 })?;
        let ally = w.spawn(Player(1), Pos { x: 4, y: 5 })?;
        let enemy = w.spawn(Player(2), Pos { x: 59, y: 5 })?;
        let second = w.spawn(Player(0), Pos { x: 3, y: 5 })?;
        state.game = Session::new(w, 3)?.with_teams(&[0, 0, 1])?.with_fog()?;
        let before = state.game.save();
        let mut app = App::new(state);
        app.selected = [second, enemy, first, ally].into();
        assert_eq!(hit(&app, [160., 160.]), Some(first));
        assert_eq!(hit(&app, [330., 160.]), Some(second));
        assert_eq!(hit(&app, [160., 112.]), None);
        assert_eq!(hit(&app, [450., 160.]), None);
        app.selected.remove(&second);
        assert_eq!(hit(&app, [160., 160.]), None);
        app.inputs.push(Command::Move {
            unit: first,
            to: Pos { x: 7, y: 6 },
        });
        assert_eq!(details(&app, first)[0], "MOVE 7,6");
        app.inputs.push(Command::Attack {
            unit: first,
            target: enemy,
        });
        assert_eq!(details(&app, first)[0], "IDLE");
        assert_eq!(app.state.as_ref().unwrap().game.save(), before);
        Ok(())
    }

    #[test]
    fn dock_prices_pending_and_paid_queue_entries_at_the_displayed_tick() -> crate::Result<()> {
        let mut app = client();
        let state = app.state.as_ref().unwrap();
        let world = state.game.world();
        let unit = world
            .units()
            .find(|u| u.player() == state.player && u.is_factory())
            .unwrap()
            .id();
        let cash = world.credits(state.player);
        let price = world.vehicle_cost(unit);
        let ticks = world.vehicle_ticks(unit);
        let paid = format!("BALANCE {}   REFUND {price}", cash - price);
        let idle = format!("BALANCE {cash}   COST {price}");
        assert_eq!(details(&app, unit)[3], idle);
        app.queue(&[Command::Produce { unit }])?;
        let planned = details(&app, unit);
        assert!(planned[0].ends_with("QUEUE 1"));
        assert_eq!(planned[1], format!("PLAN START 0/{ticks} TICKS"));
        assert_eq!(planned[3], paid);
        app.submit()?;
        assert_eq!(details(&app, unit)[1], format!("PROGRESS 1/{ticks} TICKS"));
        app.show_frame(TICKS_PER_TURN);
        assert_eq!(
            details(&app, unit)[1],
            format!("PROGRESS {TICKS_PER_TURN}/{ticks} TICKS")
        );
        assert_eq!(details(&app, unit)[3], paid);
        app.queue(&[Command::CancelProduction { unit }])?;
        let cancelled = details(&app, unit);
        assert!(cancelled[0].ends_with("QUEUE 0"));
        assert_eq!(cancelled[1], "PLAN EMPTY");
        assert_eq!(cancelled[3], idle);
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_product_ammo_uses_one_count_for_shared_mounts() -> crate::Result<()> {
        let (w, products) = terminal::armed_products()?;
        for (id, cap) in products.into_iter().zip([100, 60, 100]) {
            let line = ammo(w.unit(id).unwrap());
            assert!(line.starts_with(&format!("AMMO {cap}/{cap}")));
            assert!(!line.contains(" AA "));
        }
        Ok(())
    }
}
