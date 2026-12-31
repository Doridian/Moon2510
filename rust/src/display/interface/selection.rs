//! Owner-only details for the displayed tick. Group buttons follow stable unit order.
use super::{GOLD, TEXT, button, label};
use crate::{
    Match,
    display::{
        App, Canvas,
        scene::{self, INK, MUTED},
    },
    terminal,
};
use moon2510::world::{Building, Command, Unit, UnitId, World};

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

fn power(world: &World, id: UnitId) -> &'static str {
    if world.can_switch_power(id) && !world.power_enabled(id) {
        "SWITCHED OFF"
    } else if world.powered(id) {
        "POWERED"
    } else {
        "NO POWER"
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
    fn dock_details(&self, state: &Match, u: &Unit) -> [String; 4] {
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
        if let Some(left) = u.sale_ticks()
            && let Some(price) = world.sale_price(id)
        {
            return [
                format!("SELLING IN {left} TICKS"),
                format!("REFUND {price}"),
                balance(),
                hull,
            ];
        }
        if let Some((queued, left)) = u.production() {
            let plan = self.queue_preview(id, usize::from(queued));
            let repeat = plan.repeat.unwrap_or_else(|| world.repeat_production(id));
            let courier = world.is_airfield(id) || Self::courier_after(world, id, &self.inputs);
            let (product, price, ticks) =
                if courier && let Some((price, ticks)) = world.courier_terms(id) {
                    ("COURIER", price, ticks)
                } else {
                    let product = if u.building() == Some(Building::Base) {
                        "CARRIER"
                    } else {
                        self.factory_label(state).unwrap_or("VEHICLE")
                    };
                    (product, world.vehicle_cost(id), world.vehicle_ticks(id))
                };
            let mut status = power(world, id).to_string();
            if world.production_paused(viewer) {
                status.push_str("  PAUSED");
            }
            if repeat {
                status.push_str("  REPEAT");
            }
            let progress = self
                .planned_queue_line(world, viewer, id, None)
                .unwrap_or_else(|| match (queued, left) {
                    (0, _) => format!("IDLE   {ticks} TICKS EACH"),
                    (_, 0) => "EXIT BLOCKED".into(),
                    _ => format!("PROGRESS {}/{ticks} TICKS", ticks.saturating_sub(left)),
                });
            let term = if plan.total > 0 { "REFUND" } else { "COST" };
            return [
                format!("{product}   QUEUE {}", plan.total),
                progress,
                status,
                format!("{}   {term} {price}", balance()),
            ];
        }
        let order = scene::dock_order(world, viewer, id, &self.displayed_inputs(world));
        let mut task = action(u, order);
        if u.is_builder() {
            let mut clock = format!("POSITION {},{}", pos.x, pos.y);
            let mut funds = balance();
            if let Some((kind, _, left)) = u.construction()
                && let Some(total) = world.construction_ticks(kind)
            {
                clock = format!("PROGRESS {}/{total} TICKS", total.saturating_sub(left));
                if !matches!(order, Some(Command::CancelConstruction { .. }))
                    && let Some(cost) = world.construction_refund(id)
                {
                    funds.push_str(&format!("   REFUND {cost}"));
                }
            }
            return [task, clock, funds, hull];
        }
        if u.building().is_some() {
            task = power(world, id).into();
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
        [task, info, stock, hull]
    }

    pub(super) fn dock_selection(
        &self,
        c: &mut Canvas,
        state: &Match,
        [x, y, w, h]: [f32; 4],
        cursor: [f32; 2],
    ) -> Option<UnitId> {
        let world = self.visible_world(state);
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
                let title = if world.factory_choice(state.player).is_some()
                    && u.building().is_none()
                    && !terminal::unarmed(u)
                {
                    self.product_label(world.alternate_vehicle(u.id()))
                } else {
                    name(world, u)
                };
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
                let dy = (h - 36.) / 4.;
                for (i, line) in self.dock_details(state, u).iter().enumerate() {
                    label(
                        c,
                        [x + 6., y + 33. + dy * i as f32, w - 12., dy],
                        line,
                        [TEXT, TEXT, GOLD, MUTED][i],
                    );
                }
            }
            group => {
                let count = group.len();
                let shown = count.min(24);
                let hint = if shown < count {
                    "SHOWING FIRST 24"
                } else {
                    "CLICK TO SELECT"
                };
                label(
                    c,
                    [x + 5., y + 2., w - 10., 22.],
                    &format!("{count} SELECTED   {hint}"),
                    GOLD,
                );
                let cols = match count {
                    2..=4 => 2,
                    5..=9 => 3,
                    10..=16 => 4,
                    _ => 6,
                };
                let dx = (w - 8.) / cols as f32;
                let dy = (h - 28.) / shown.div_ceil(cols) as f32;
                let mut hit = None;
                for (i, u) in group.iter().take(shown).enumerate() {
                    let left = x + 6. + (i % cols) as f32 * dx;
                    let top = y + 25. + (i / cols) as f32 * dy;
                    let mut title = format!("#{}", u.id().get());
                    if cols <= 3 {
                        title = format!("{} {title}", name(world, u));
                    }
                    if button(c, [left, top, dx - 4., dy - 4.], cursor, &title, false) {
                        hit = Some(u.id());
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
    }

    fn hit(app: &App, cursor: [f32; 2]) -> Option<UnitId> {
        let mut c = Canvas::new(1200, 740);
        let state = app.state.as_ref().unwrap();
        app.dock_selection(&mut c, state, [100., 100., 340., 144.], cursor)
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
