//! Local shortcuts and queue controls shared by builder modes.
#[cfg(test)]
mod courier;
mod product;
mod sale;
use super::{Canvas, GOLD, INK, KeyCode, MUTED, PAPER, art};
use crate::{Match, Result, display::App};
use moon2510::world::{Building, Command, Player, QUEUE_LIMIT, Unit, UnitId, World};

const SHORTCUTS: [(KeyCode, &str); 4] = [
    (KeyCode::Digit1, "1 BUILDER"),
    (KeyCode::Digit2, "2 BASE"),
    (KeyCode::Digit3, "3 FACTORY"),
    (KeyCode::Digit4, "4 CARRIER"),
];

pub(super) fn shortcut_box(i: usize) -> [f32; 4] {
    [640. + i as f32 * 136., 35., 130., 23.]
}

/// Share the P and T headings across columns to leave the rest of the
/// builder header free for income and shortcuts, even at sixteen slots.
fn compact_roster(c: &mut Canvas, world: &World, viewer: Player, count: usize) {
    let teams = world.team(viewer).is_some();
    let player_y = if teams { 41. } else { 46.5 };
    c.text(24., player_y - 4., "P", 1., PAPER);
    if teams {
        c.text(24., 47., "T", 1., PAPER);
    }
    let step = 276. / count as f32;
    let scale = ((step - 2.) / 18.).min(if teams { 1. } else { 1.4 });
    for (i, p) in world.players().enumerate() {
        let x = 36. + step * i as f32;
        let color = art::team(p);
        c.rect(
            x,
            35.,
            step - 1.,
            23.,
            if p == viewer { color } else { 0x172833 },
        );
        let mut number = |y: f32, value: u8| {
            let label = value.to_string();
            c.text(
                x + (step - 1. - 9. * scale * label.len() as f32) * 0.5,
                y - 4. * scale,
                &label,
                scale,
                if p == viewer { INK } else { color },
            );
        };
        number(player_y, p.0);
        if let Some(team) = world.team(p) {
            number(51., team);
            if crate::terminal::teammate(world, viewer, p) {
                c.rect(x, 56., step - 1., 2., art::ALLY);
            }
        }
    }
}

pub(super) fn team_roster(c: &mut Canvas, world: &World, viewer: Player) {
    let count = world.players().count();
    if world.builder_skirmish() && count > 4 {
        compact_roster(c, world, viewer, count);
        return;
    }
    let width = if world.builder_skirmish() {
        288.
    } else {
        c.w - 48.
    };
    let step = (width / count as f32).min(112.);
    for (i, p) in world.players().enumerate() {
        let Some(team) = world.team(p) else { continue };
        let x = 24. + i as f32 * step;
        let color = art::team(p);
        let label = format!("P{} T{team}", p.0);
        c.rect(
            x,
            35.,
            step - 4.,
            23.,
            if p == viewer { color } else { 0x172833 },
        );
        let offset = if crate::terminal::teammate(world, viewer, p) {
            art::ally_mark(c, [x + 8., 46.], 4.);
            16.
        } else {
            5.
        };
        let scale = ((step - 6. - offset) / (9. * label.len() as f32)).min(1.4);
        c.text(
            x + offset,
            46. - 4. * scale,
            &label,
            scale,
            if p == viewer { INK } else { color },
        );
    }
}

fn producer_box(c: &Canvas, i: usize) -> [f32; 4] {
    [24. + i as f32 * 222., c.h - 50., 214., 42.]
}

fn construction_cancel_box(c: &Canvas) -> [f32; 4] {
    [880., c.h - 50., 296., 42.]
}

#[derive(Default)]
pub(in crate::display) struct QueuePlan {
    pub(in crate::display) total: usize,
    pub(in crate::display) pending: usize,
    pub(in crate::display) cancelled: usize,
    pub(in crate::display) lost_head: bool,
    pub(in crate::display) next_head: bool,
    pub(in crate::display) repeat: Option<bool>,
}

fn cancel_button(c: &mut Canvas, price: u32, enabled: bool, repeat: bool) {
    let [x, y, w, h] = producer_box(c, 2);
    let color = if enabled { GOLD } else { MUTED };
    c.rect(x, y, w, h, 0x172833);
    c.rect(x, y, 3., h, color);
    c.text(x + 12., y + 7., "X  CANCEL LAST", 1.35, color);
    let refund = if repeat && enabled {
        format!("+{price} CR / AUTO OFF")
    } else {
        format!("REFUND {price} CR")
    };
    c.text(
        x + 12.,
        y + 24.,
        &refund,
        ((w - 24.) / (9. * refund.len() as f32)).min(1.08),
        MUTED,
    );
}

fn repeat_button(c: &mut Canvas, repeat: bool, pending: bool, note: &str) {
    let [x, y, w, h] = producer_box(c, 3);
    let color = if repeat { art::ALLY } else { PAPER };
    let mode = if repeat { "ON" } else { "OFF" };
    let prefix = if pending { "V  PLAN AUTO" } else { "V  AUTO" };
    c.rect(x, y, w, h, 0x172833);
    c.rect(x, y, 3., h, color);
    c.text(x + 12., y + 7., &format!("{prefix} {mode}"), 1.35, color);
    c.text(x + 12., y + 24., note, 1.08, MUTED);
}

struct ProductionLayout {
    airfield: bool,
    courier: Option<(u32, u16)>,
    making_courier: bool,
    queue_slot: usize,
}

impl ProductionLayout {
    fn new(world: &World, id: UnitId, inputs: &[Command]) -> Self {
        let airfield = world.is_airfield(id);
        let courier = world.courier_terms(id);
        // Keep X and V in slots 2 and 3 for skirmishes. Mixed LC factories
        // have no sale button, leaving slot 4 free for their queue.
        let queue_slot = if airfield || courier.is_none() {
            1
        } else if world.skirmish_producer(id) {
            4
        } else {
            2
        };
        Self {
            airfield,
            courier,
            making_courier: App::courier_after(world, id, inputs),
            queue_slot,
        }
    }

    fn courier_slot(&self) -> usize {
        usize::from(!self.airfield)
    }

    fn allows_repeat(&self) -> bool {
        !self.airfield && !self.making_courier
    }
}

fn production_button(
    c: &mut Canvas,
    slot: usize,
    label: &str,
    price: u32,
    ticks: u16,
    team: Player,
    enabled: bool,
) {
    let [x, y, w, h] = producer_box(c, slot);
    c.rect(x, y, w, h, 0x172833);
    c.rect(x, y, 3., h, if enabled { art::team(team) } else { MUTED });
    c.text(
        x + 12.,
        y + 7.,
        label,
        1.35,
        if enabled { GOLD } else { MUTED },
    );
    c.text(
        x + 12.,
        y + 24.,
        &format!("{price} CR / {ticks} TICKS"),
        1.08,
        MUTED,
    );
}

fn contains([x, y, w, h]: [f32; 4], [u, v]: [f32; 2]) -> bool {
    (x..x + w).contains(&u) && (y..y + h).contains(&v)
}

pub(super) fn ed_factory(world: &World, player: Player) -> bool {
    player == Player(1)
        && (world.ed2()
            || world.ed4()
            || world.ed5()
            || world.ed6()
            || world.ed7()
            || world.ed8()
            || world.ed9()
            || world.ed10())
}

// Drawing and hit testing must agree for all three command sides.
fn shortcut_visible(world: &World, player: Player, key: KeyCode) -> bool {
    if (world.ed5() || world.ed6() || world.ed7() || world.ed8() || world.ed9() || world.ed10())
        && player != Player(1)
    {
        return matches!(key, KeyCode::Digit2 | KeyCode::Digit3);
    }
    if (super::lc::research_defense(world) || world.has_orbit()) && player == Player(0)
        || (world.ucs5()
            || world.ucs6()
            || world.ucs7()
            || world.ucs8()
            || (world.ucs9() || world.ucs10()))
            && player != Player(1)
    {
        return !matches!(key, KeyCode::Digit1 | KeyCode::Digit3);
    }
    true
}

pub(super) fn air_defense(world: &World, u: &Unit) -> bool {
    u.layer() == super::Layer::Surface
        && u.anti_air_damage().is_some()
        && !world.lc10_scripted(u.id())
}

pub(super) fn pilotable(world: &World, u: &Unit) -> bool {
    u.is_aircraft() && !world.lc10_scripted(u.id()) && world.lc4_arrival(u) != Some(0)
}

fn matches_key(u: &Unit, key: KeyCode, world: &World) -> bool {
    if key == KeyCode::Digit9 {
        return pilotable(world, u);
    }
    if key == KeyCode::Digit8 {
        return air_defense(world, u);
    }
    if (world.ucs9() || world.ucs10()) && key == KeyCode::Digit5 {
        return world.ucs9_commander() == Some(u.id());
    }
    if world.ucs8() && matches!(key, KeyCode::Digit5 | KeyCode::Digit6) {
        return world.ucs8_heroes()[usize::from(key == KeyCode::Digit6)] == Some(u.id());
    }
    if world.ucs7() && key == KeyCode::Digit5 {
        return world.ucs7_airfield() == Some(u.id());
    }
    if world.ucs7() && key == KeyCode::Digit6 {
        return u.is_aircraft() && u.can_attack_ground();
    }
    if world.ucs7() && key == KeyCode::Digit7 {
        return u.is_harbor();
    }
    if key == KeyCode::Digit0 {
        return u.is_ship();
    }
    if world.ed9() && key == KeyCode::Digit7 {
        return world.ed9_radars().contains(&Some(u.id()));
    }
    if world.ed6() && key == KeyCode::Digit7 {
        return u.player() == Player(1) && world.ed6_arrival(u) == Some(3);
    }
    if world.lc9() {
        return match (u.player(), key) {
            (Player(1), KeyCode::Digit1) => world.lc9_tech() == Some(u.id()),
            (Player(1), KeyCode::Digit3) => world.lc9_is_ion(u.id()),
            (Player(0), KeyCode::Digit1) => world.lc9_hq() == Some(u.id()),
            (Player(0), KeyCode::Digit3) => u.building().is_none() && crate::terminal::unarmed(u),
            _ => false,
        };
    }
    if world.lc6() {
        return match (u.player(), key) {
            (Player(1), KeyCode::Digit1) => world.lc6_target() == Some(u.id()),
            (Player(1), KeyCode::Digit3) => world.lc6_hq() == Some(u.id()),
            (Player(0), KeyCode::Digit1) => world.lc6_guard() == Some(u.id()),
            (Player(0), KeyCode::Digit3) => u.building().is_none() && crate::terminal::unarmed(u),
            _ => false,
        };
    }
    if world.lc5() {
        return key == KeyCode::Digit1 && u.building().is_none() && crate::terminal::unarmed(u);
    }
    if world.lc4() {
        return match (u.player(), key) {
            (Player(1), KeyCode::Digit1) => Some(u.id()) == world.lc4_hacker(),
            (Player(0), KeyCode::Digit1) => Some(u.id()) == world.lc4_hq(),
            (Player(1), KeyCode::Digit3) => Some(u.id()) == world.lc4_lz(),
            (Player(0), KeyCode::Digit3) => u.building().is_none() && crate::terminal::unarmed(u),
            _ => false,
        };
    }
    if world.ed3() {
        return match key {
            KeyCode::Digit1 => world.repairer(u),
            KeyCode::Digit3 => world.truck(u),
            KeyCode::Digit4 => world.ed3_allied(u),
            _ => false,
        };
    }
    if world.lc3()
        || (world.ed5() || world.ed6() || world.ed7() || world.ed8() || world.ed9() || world.ed10())
            && u.player() != Player(1)
    {
        return key == KeyCode::Digit3 && u.building().is_none() && crate::terminal::unarmed(u);
    }
    if world.has_orbit() && key == KeyCode::Digit1 {
        return u.lc_kind() == Some(2);
    }
    if world.lc2() {
        return match key {
            KeyCode::Digit1 if u.player() == Player(0) => u.is_outpost(),
            KeyCode::Digit1 => u.is_power_plant(),
            KeyCode::Digit3 if u.player() == Player(1) => u.is_factory(),
            KeyCode::Digit3 | KeyCode::Digit5 => {
                u.building().is_none() && crate::terminal::unarmed(u)
            }
            _ => false,
        };
    }
    match key {
        KeyCode::Digit1 => u.is_builder() || u.lc_kind() == Some(12),
        KeyCode::Digit2 => !u.is_outpost() && u.building() == Some(Building::Base),
        KeyCode::Digit3 if world.ed_campaign() => {
            !u.is_outpost() && u.building() == Some(Building::Base)
        }
        KeyCode::Digit3 | KeyCode::Digit6 => u.is_factory(),
        KeyCode::Digit4 => u.is_carrier(),
        _ => false,
    }
}

impl App {
    pub(in crate::display) fn order_courier(&mut self) -> Result<()> {
        let Some(state) = &self.state else {
            return Ok(());
        };
        let world = state.game.world();
        if state.auto || state.finished() || state.playback.is_some() {
            return Ok(());
        }
        let eligible =
            |u: &Unit| u.player() == state.player && world.courier_terms(u.id()).is_some();
        if !world.units().any(eligible) {
            return Ok(());
        }
        let unit = self
            .single()
            .filter(|&id| world.unit(id).is_some_and(eligible))
            .ok_or(if world.ed_campaign() {
                "Select a base with 3 to order a courier"
            } else {
                "Select your airfield or LC factory to order a courier"
            })?;
        self.queue(&[Command::ProduceCourier { unit }])
    }

    pub(in crate::display) fn focus_builder_unit(&mut self, key: KeyCode) -> Result<bool> {
        if !matches!(
            key,
            KeyCode::Digit0
                | KeyCode::Digit5
                | KeyCode::Digit6
                | KeyCode::Digit7
                | KeyCode::Digit8
                | KeyCode::Digit9
        ) && !SHORTCUTS.iter().any(|&(k, _)| key == k)
        {
            return Ok(false);
        }
        let Some(state) = &self.state else {
            return Ok(false);
        };
        let world = self.visible_world(state);
        if key == KeyCode::Digit5 && world.ucs6() && state.player == Player(1) {
            let mut trucks = world
                .units()
                .filter(|u| u.player() == state.player && world.ucs6_arrival(u) == Some(0))
                .peekable();
            let at = trucks
                .peek()
                .ok_or("No convoy trucks under your control")?
                .pos();
            self.selected = trucks.map(Unit::id).collect();
            self.camera.focus = [f32::from(at.x) + 0.5, f32::from(at.y) + 0.5];
            self.camera.following = None;
            self.drag_start = None;
            self.placing = None;
            self.orbital = None;
            return Ok(true);
        }
        let extra_keys = (world.ucs7() || world.ucs8()) && state.player == Player(1);
        // Generic deployments can include ships for any participant. Check
        // only this player's displayed fleet after control group recall.
        let fleet = key == KeyCode::Digit0
            && state.game.objective() == crate::Objective::None
            && world
                .units()
                .any(|u| u.player() == state.player && u.is_ship());
        if key == KeyCode::Digit5
            && !(world.ed_campaign()
                || world.lc2()
                || extra_keys
                || (world.ucs9() || world.ucs10()) && state.player == Player(1))
            || key == KeyCode::Digit6 && !ed_factory(world, state.player) && !extra_keys
            || key == KeyCode::Digit7
                && !((world.ed6() || world.ed9() || world.ed10() || world.ucs7())
                    && state.player == Player(1))
            || key == KeyCode::Digit0 && !(fleet || world.ucs7() && state.player == Player(1))
        {
            return Ok(false);
        }
        if let Some(guide) = self.mission_guide(state) {
            if world.ed3() && matches!(key, KeyCode::Digit1 | KeyCode::Digit3) {
                let units: Vec<_> = world
                    .units()
                    .filter(|u| u.player() == state.player && matches_key(u, key, world))
                    .collect();
                let first = units.first().ok_or("No matching vehicles available")?;
                self.camera.focus = super::symbol(first).0;
                self.camera.following = None;
                self.drag_start = None;
                self.placing = None;
                self.orbital = None;
                self.selected = units.into_iter().map(Unit::id).collect();
                return Ok(true);
            }
            if world.lc5() && key == KeyCode::Digit3 {
                let at =
                    super::lc::colony(world, state.player).ok_or("No colony buildings in sight")?;
                self.camera.focus = [f32::from(at.x) + 0.5, f32::from(at.y) + 0.5];
                self.camera.following = None;
                self.drag_start = None;
                return Ok(true);
            }
            if world.lc3() && key == KeyCode::Digit1 {
                let guns = self.known_guns();
                if guns.is_empty() {
                    return Err("No artillery marked".into());
                }
                let mut next = guns
                    .iter()
                    .map(|p| [f32::from(p.x) + 0.5, f32::from(p.y) + 0.5]);
                let from = self.camera.position(world);
                let first = next.clone().next().expect("at least one marked gun");
                self.camera.focus = if next.any(|p| p == from) {
                    next.next().unwrap_or(first)
                } else {
                    first
                };
                self.camera.following = None;
                self.drag_start = None;
                return Ok(true);
            }
            let target = if world.ed_campaign() {
                KeyCode::Digit5
            } else {
                KeyCode::Digit4
            };
            if key == KeyCode::Digit2 || key == target {
                return self.focus_mission(key, &guide);
            }
        } else if !(fleet
            || matches!(key, KeyCode::Digit8 | KeyCode::Digit9)
            || world.builder_skirmish()
            || world.tutorial_ucs() && state.player == Player(1))
        {
            return Ok(false);
        }
        // Cycle matching units in stable ID order.
        let mut choices = world
            .units()
            .filter(|u| u.player() == state.player && matches_key(u, key, world));
        let Some(first) = choices.next() else {
            return Err("No matching unit available".into());
        };
        let next = self
            .single()
            .filter(|&id| world.unit(id).is_some_and(|u| matches_key(u, key, world)))
            .and_then(|id| choices.find(|u| u.id() > id))
            .unwrap_or(first);
        self.selected = [next.id()].into();
        self.advance = None;
        if self.camera.layer != next.layer() {
            self.camera.layer = next.layer();
            self.headings
                .observe(world, state.player, self.camera.layer);
        }
        self.camera.focus = super::symbol(next).0;
        self.camera.following = None;
        self.placing = None;
        self.orbital = None;
        self.drag_start = None;
        Ok(true)
    }

    fn construction_cancel(&self, state: &Match) -> Option<(u32, bool)> {
        let world = self.visible_world(state);
        let unit = self.single()?;
        if state.auto || !world.builder_skirmish() || world.unit(unit)?.player() != state.player {
            return None;
        }
        let refund = world.construction_refund(unit)?;
        let pending = self.inputs.contains(&Command::CancelConstruction { unit });
        Some((refund, pending))
    }

    pub(super) fn draw_construction_cancel(&self, c: &mut Canvas, state: &Match) -> bool {
        let Some((refund, pending)) = self.construction_cancel(state) else {
            return false;
        };
        let [x, y, w, h] = construction_cancel_box(c);
        let color = if pending { MUTED } else { GOLD };
        let title = if pending {
            "CANCEL QUEUED"
        } else {
            "X  CANCEL BUILD"
        };
        let label = format!("{title}   +{refund} CR");
        let hint = if pending
            && matches!(self.inputs.last(), Some(Command::CancelConstruction { unit }) if Some(*unit) == self.single())
        {
            "BACKSPACE UNDO"
        } else if pending {
            "REFUND PLANNED"
        } else {
            "FULL REFUND"
        };
        let note = self.notice.as_deref().unwrap_or(hint);
        c.rect(x, y, w, h, 0x172833);
        c.rect(x, y, 3., h, color);
        for (line, dy, scale, paint) in
            [(label.as_str(), 7., 1.35, color), (note, 24., 1.18, MUTED)]
        {
            c.text(
                x + 12.,
                y + dy,
                line,
                ((w - 24.) / (9. * line.len() as f32)).min(scale),
                paint,
            );
        }
        true
    }

    pub(in crate::display) fn builder_hud_hit(
        &self,
        c: &Canvas,
        state: &Match,
        cursor: [f32; 2],
    ) -> Option<KeyCode> {
        let world = self.visible_world(state);
        if ed_factory(world, state.player) && contains(super::ed2::FACTORY_BOX, cursor) {
            return Some(KeyCode::Digit6);
        }
        if world.ed_campaign() && contains(super::ed1::target_box(world), cursor) {
            return Some(KeyCode::Digit5);
        }
        if world.builder_skirmish() || state.game.objective() != crate::Objective::None {
            for (i, &(key, _)) in SHORTCUTS.iter().enumerate() {
                if shortcut_visible(world, state.player, key) && contains(shortcut_box(i), cursor) {
                    return Some(key);
                }
            }
        }
        let id = self.single()?;
        let unit = world.unit(id)?;
        if state.auto || state.finished() || unit.player() != state.player {
            return None;
        }
        if contains(sale::button(c), cursor) && self.sale_control(state).is_some() {
            return Some(KeyCode::KeyY);
        }
        if state.playback.is_none()
            && world.can_switch_power(id)
            && contains(super::power_box(c), cursor)
        {
            return Some(KeyCode::KeyO);
        }
        if unit.is_builder() && contains(construction_cancel_box(c), cursor) {
            return self
                .construction_cancel(state)
                .and_then(|(_, pending)| (!pending).then_some(KeyCode::KeyX));
        }
        if unit.production().is_none() && world.lc4_lz() != Some(id) {
            return None;
        }
        let layout = ProductionLayout::new(world, id, &self.inputs);
        // Only purchases need power. A blackout must not lock out refunds,
        // repeat controls or undo. Campaigns retain their scripted checks.
        let purchase = |key| {
            (!world.skirmish_producer(id) || self.purchase_power(world, unit).is_none())
                .then_some(key)
        };
        if !layout.airfield && contains(producer_box(c, 0), cursor) {
            purchase(KeyCode::KeyB)
        } else if layout.courier.is_some()
            && contains(producer_box(c, layout.courier_slot()), cursor)
        {
            purchase(KeyCode::KeyC)
        } else if world.skirmish_producer(id) && contains(producer_box(c, 2), cursor) {
            Some(if self.factory_switch(world, unit).is_some() {
                KeyCode::KeyD
            } else {
                KeyCode::KeyX
            })
        } else if world.skirmish_producer(id)
            && layout.allows_repeat()
            && contains(producer_box(c, 3), cursor)
        {
            Some(KeyCode::KeyV)
        } else if self.can_undo_production(id)
            && contains(producer_box(c, layout.queue_slot), cursor)
        {
            Some(KeyCode::Backspace)
        } else {
            None
        }
    }

    fn can_undo_production(&self, unit: UnitId) -> bool {
        matches!(
            self.inputs.last(),
            Some(
                Command::Produce { unit: id }
                | Command::ProduceCourier { unit: id }
                | Command::CancelProduction { unit: id }
                | Command::RepeatProduction { unit: id, .. }
                | Command::FactoryDesign { unit: id, .. }
            ) if *id == unit
        )
    }

    // An accepted edit applies after the whole turn, even if an earlier
    // frame still shows a vehicle that has already left the queue. Keep
    // untouched sites, observers and undo on the displayed frame.
    fn edited_queue(&self, id: UnitId) -> Option<(usize, bool)> {
        let state = self.state.as_ref()?;
        let confirmed = state.game.world();
        let displayed = self.visible_world(state);
        if displayed.tick() == confirmed.tick()
            || !self.inputs.iter().any(|&input| {
                matches!(input,
                Command::Produce { unit } | Command::ProduceCourier { unit }
                | Command::CancelProduction { unit } if unit == id)
            })
        {
            return None;
        }
        let owned = |site: &&Unit| site.player() == state.player;
        let (before, left) = displayed.unit(id).filter(owned)?.production()?;
        let (after, remaining) = confirmed.unit(id).filter(owned)?.production()?;
        // Repeat can replace the head without changing the queue count.
        Some((usize::from(after), before != after || remaining > left))
    }

    // X switches off repeat only when it empties the queue. Apply gestures
    // in order so a later purchase doesn't quietly switch it on again.
    pub(in crate::display) fn queue_preview(&self, id: UnitId, queued: usize) -> QueuePlan {
        let (queued, next_head) = self.edited_queue(id).unwrap_or((queued, false));
        let mut plan = QueuePlan {
            total: queued,
            next_head,
            ..QueuePlan::default()
        };
        for &cmd in &self.inputs {
            match cmd {
                Command::Produce { unit } | Command::ProduceCourier { unit } if unit == id => {
                    plan.pending += 1;
                    plan.total += 1;
                }
                Command::CancelProduction { unit } if unit == id => {
                    plan.cancelled += 1;
                    plan.total = plan.total.saturating_sub(1);
                    if plan.total == 0 {
                        // Buying again cannot recover the old head's work.
                        plan.lost_head = queued > 0;
                        plan.repeat = Some(false);
                    }
                }
                Command::RepeatProduction { unit, enabled } if unit == id => {
                    plan.repeat = Some(enabled);
                }
                _ => {}
            }
        }
        plan
    }

    // The confirmed timer stays on the first status line. Show the work
    // still paid for after these commands, before another tick or auto-buy.
    pub(in crate::display) fn planned_queue_line(
        &self,
        world: &World,
        viewer: Player,
        id: UnitId,
        design: Option<&str>,
    ) -> Option<String> {
        if self.inputs.is_empty() || !world.skirmish_producer(id) {
            return None;
        }
        let unit = world.unit(id).filter(|u| u.player() == viewer)?;
        let (queued, left) = unit.production()?;
        let plan = self.queue_preview(id, usize::from(queued));
        if plan.pending == 0 && plan.cancelled == 0 {
            return None;
        }
        let courier = Self::courier_after(world, id, &self.inputs);
        let status = if plan.total == 0 {
            "PLAN EMPTY".into()
        } else {
            let ticks = if courier {
                world.courier_terms(id)?.1
            } else {
                world.vehicle_ticks(id)
            };
            let (action, done) = if plan.lost_head {
                ("RESTART", 0)
            } else if plan.next_head || queued == 0 {
                ("START", 0)
            } else {
                ("KEEP", ticks.saturating_sub(left))
            };
            format!("PLAN {action} {done}/{ticks} TICKS")
        };
        let label = if courier || world.is_airfield(id) {
            Some("COURIER")
        } else if plan.total == 0 && world.courier_terms(id).is_some() {
            None
        } else {
            design.filter(|_| unit.is_factory())
        };
        let mut line = match label {
            Some(key) => format!("{key}   {status}"),
            None => status,
        };
        if plan.total > 0 && unit.is_factory() && !courier {
            super::ground_magazine(world, viewer, &mut line);
        }
        Some(line)
    }

    pub(in crate::display) fn production_key(&mut self, key: KeyCode) -> Result<()> {
        let Some(state) = &self.state else {
            return Ok(());
        };
        if state.auto
            || state.playback.is_some()
            || state.finished()
            || state.game.objective() != crate::Objective::None
        {
            return Ok(());
        }
        let world = self.visible_world(state);
        let unit = self
            .single()
            .filter(|&id| {
                world.skirmish_producer(id)
                    && world.unit(id).is_some_and(|u| u.player() == state.player)
            })
            .ok_or("Select your factory or base first")?;
        let command = match key {
            KeyCode::KeyD => {
                let switch = world
                    .unit(unit)
                    .and_then(|site| self.factory_switch(world, site))
                    .ok_or("Select an idle factory with two designs")?;
                if let Some(reason) = switch.blocked {
                    return Err(reason.into());
                }
                Command::FactoryDesign {
                    unit,
                    alternate: switch.alternate,
                }
            }
            KeyCode::KeyX => Command::CancelProduction { unit },
            KeyCode::KeyV => {
                if !ProductionLayout::new(world, unit, &self.inputs).allows_repeat() {
                    return Err("Courier production cannot repeat".into());
                }
                let (queued, _) = world
                    .unit(unit)
                    .and_then(Unit::production)
                    .ok_or("Producer unavailable")?;
                let plan = self.queue_preview(unit, usize::from(queued));
                Command::RepeatProduction {
                    unit,
                    enabled: !plan.repeat.unwrap_or_else(|| world.repeat_production(unit)),
                }
            }
            _ => return Ok(()),
        };
        self.queue(&[command])
    }

    pub(super) fn builder_header(&self, c: &mut Canvas, world: &World, player: Player) {
        let (start, stride) = if world.team(player).is_some() || world.players().count() > 4 {
            team_roster(c, world, player);
            (320., 160.)
        } else {
            for (i, p) in world.players().enumerate() {
                let x = 24. + i as f32 * 52.;
                let team = art::team(p);
                c.rect(x, 35., 46., 23., if p == player { team } else { 0x172833 });
                c.text(
                    x + 11.,
                    41.,
                    &format!("P{}", p.0),
                    1.4,
                    if p == player { INK } else { team },
                );
            }
            (244., 198.)
        };
        let credits = world.credits(player);
        let available = self.available(world, player);
        let labels = [
            (format!("{} CR EARNED", world.income(player)), 0x76e9ac),
            (
                if available > credits {
                    format!("{} CR REFUND", available - credits)
                } else {
                    format!("{} CR PLANNED", credits - available)
                },
                GOLD,
            ),
        ];
        for (i, (text, color)) in labels.iter().enumerate() {
            c.text(
                start + i as f32 * stride,
                41.,
                text,
                ((stride - 12.) / (9. * text.len() as f32)).min(1.36),
                *color,
            );
        }
        self.shortcuts(c, world, player, None);
    }

    pub(super) fn shortcuts(
        &self,
        c: &mut Canvas,
        world: &World,
        player: Player,
        guide: Option<&super::conquest::Guide>,
    ) {
        for (i, &(key, label)) in SHORTCUTS.iter().enumerate() {
            if !shortcut_visible(world, player, key) {
                continue;
            }
            let [x, y, w, h] = shortcut_box(i);
            let available = world
                .units()
                .any(|u| u.player() == player && matches_key(u, key, world));
            let active = self
                .single()
                .and_then(|id| world.unit(id))
                .is_some_and(|u| matches_key(u, key, world));
            let (label, available, active) = match (guide, key) {
                (Some(_), KeyCode::Digit1) if world.lc9() => (
                    if player == Player(1) {
                        "1 TECH"
                    } else {
                        "1 HQ"
                    },
                    available,
                    active,
                ),
                (Some(_), KeyCode::Digit3) if world.lc9() => (
                    if player == Player(1) {
                        "3 ION"
                    } else {
                        "3 SUPPORT"
                    },
                    available,
                    active,
                ),
                (Some(_), KeyCode::Digit1) if world.lc6() => (
                    if player == Player(1) {
                        "1 RADAR"
                    } else {
                        "1 GUARD"
                    },
                    available,
                    active,
                ),
                (Some(_), KeyCode::Digit3) if world.lc6() => (
                    if player == Player(1) {
                        "3 HQ"
                    } else {
                        "3 SUPPORT"
                    },
                    available,
                    active,
                ),
                (Some(guide), KeyCode::Digit4) if world.lc6() && player == Player(1) => {
                    ("4 DROP-OFF", guide.target.is_some(), false)
                }
                (Some(_), KeyCode::Digit1) if world.lc5() => (
                    if player == Player(1) {
                        "1 SCOUT"
                    } else {
                        "1 SUPPORT"
                    },
                    available,
                    active,
                ),
                (Some(_), KeyCode::Digit3) if world.lc5() => (
                    "3 COLONY",
                    super::lc::colony(world, player).is_some(),
                    false,
                ),
                (Some(_), KeyCode::Digit1) if world.lc4() => (
                    if player == Player(1) {
                        "1 HACKER"
                    } else {
                        "1 HQ"
                    },
                    available,
                    active,
                ),
                (Some(_), KeyCode::Digit3) if world.lc4() => (
                    if player == Player(1) {
                        "3 LANDING"
                    } else {
                        "3 SUPPORT"
                    },
                    available,
                    active,
                ),
                (Some(_), KeyCode::Digit1 | KeyCode::Digit3) if world.ed3() => {
                    let label = if key == KeyCode::Digit1 {
                        "1 REPAIR"
                    } else {
                        "3 TRUCKS"
                    };
                    let all = world
                        .units()
                        .filter(|u| u.player() == player && matches_key(u, key, world))
                        .map(Unit::id);
                    (
                        label,
                        available,
                        available && all.eq(self.selected.iter().copied()),
                    )
                }
                (Some(_), KeyCode::Digit4) if world.ed3() => ("4 ALLIES", available, active),
                (Some(_), KeyCode::Digit1) if world.lc3() => {
                    ("1 GUNS", !self.known_guns().is_empty(), false)
                }
                (Some(_), KeyCode::Digit1) if world.has_orbit() => ("1 GRID", available, active),
                (Some(_), KeyCode::Digit1) if world.lc2() => (
                    if player == Player(0) {
                        "1 OUTPOST"
                    } else {
                        "1 GRID"
                    },
                    available,
                    active,
                ),
                (Some(_), KeyCode::Digit3)
                    if world.lc3()
                        || world.lc2() && player == Player(0)
                        || (world.ed5()
                            || world.ed6()
                            || world.ed7()
                            || world.ed8()
                            || world.ed9()
                            || world.ed10())
                            && player != Player(1) =>
                {
                    ("3 SUPPORT", available, active)
                }
                (Some(_), KeyCode::Digit1) if world.lc() => ("1 LABS", available, active),
                (Some(_), KeyCode::Digit2) => {
                    let mut army = super::conquest::army(world, player)
                        .filter(|u| u.layer() == self.camera.layer)
                        .peekable();
                    let available = army.peek().is_some();
                    (
                        "2 ARMY",
                        available,
                        available && army.map(Unit::id).eq(self.selected.iter().copied()),
                    )
                }
                (Some(_), KeyCode::Digit3) if world.ed_campaign() => ("3 BASE", available, active),
                (Some(goal), KeyCode::Digit4)
                    if super::lc::research_defense(world) && player == Player(1) =>
                {
                    ("4 THREAT", goal.target.is_some(), false)
                }
                (Some(goal), KeyCode::Digit4) if !world.ed_campaign() => {
                    ("4 TARGET", goal.target.is_some(), false)
                }
                _ => (label, available, active),
            };
            c.rect(x, y, w, h, if active { 0x304653 } else { 0x172833 });
            if active {
                c.rect(x, y + h - 2., w, 2., art::team(player));
            }
            c.text(
                x + 9.,
                y + 6.,
                label,
                1.38,
                if available { PAPER } else { MUTED },
            );
        }
    }

    pub(super) fn producer_panel(
        &self,
        c: &mut Canvas,
        world: &World,
        u: &Unit,
        local: bool,
        sale: Option<&sale::Sale>,
    ) {
        let id = u.id();
        let landing = world.lc4_lz() == Some(id);
        let layout = ProductionLayout::new(world, id, &self.inputs);
        let (queued, limit) = if landing {
            (usize::from(world.lc4_requisition().is_some()), 1)
        } else if let Some((queued, _)) = u.production() {
            (
                usize::from(queued),
                if layout.airfield {
                    1
                } else {
                    usize::from(QUEUE_LIMIT)
                },
            )
        } else {
            return;
        };
        let item = if u.is_harbor() {
            "SHIP"
        } else if world.ucs7_airfield() == Some(id) {
            "BOMBER"
        } else if landing {
            "HACKER"
        } else if world.lc() {
            "DEFENDER"
        } else if u.is_factory() {
            "VEHICLE"
        } else if world.tutorial_ucs() {
            "HARVESTER"
        } else {
            "CARRIER"
        };
        let courier = layout.courier;
        let making_courier = layout.making_courier;
        let QueuePlan {
            total,
            pending,
            cancelled,
            repeat: plan,
            ..
        } = self.queue_preview(id, queued);
        let repeat = plan.unwrap_or_else(|| world.repeat_production(id));
        let price = world.vehicle_cost(id);
        let power = self.pending_power(id);
        let skirmish = world.skirmish_producer(id);
        let switched_off = world.can_switch_power(id) && !world.power_enabled(id);
        let available = if landing {
            world.lc4_can_replace()
        } else if skirmish {
            self.purchase_power(world, u).is_none()
        } else {
            world.powered(id) && power != Some(false)
        };
        let credits = self.available(world, u.player());
        let selling = sale.is_some_and(sale::Sale::running);
        let switch = self.factory_switch(world, u);
        let switching = switch.as_ref().is_some_and(|s| s.pending);
        let enabled = !layout.airfield
            && !switching
            && !selling
            && !making_courier
            && total < limit
            && available
            && credits >= price;
        if !layout.airfield {
            production_button(
                c,
                0,
                &format!("B  ADD {item}"),
                price,
                world.vehicle_ticks(id),
                u.player(),
                enabled,
            );
            product::draw(self, c, world, id);
        }
        let can_order_courier = !selling
            && total == 0
            && !repeat
            && available
            && courier.is_some_and(|(cost, _)| credits >= cost);
        if let Some((cost, ticks)) = courier {
            production_button(
                c,
                layout.courier_slot(),
                "C  ADD COURIER",
                cost,
                ticks,
                u.player(),
                can_order_courier,
            );
        }
        let [x, y, w, h] = producer_box(c, layout.queue_slot);
        let undo = self.can_undo_production(id);
        c.rect(x, y, w, h, 0x172833);
        let paused = skirmish && self.planned_production_pause(world, u.player());
        let queue = if making_courier {
            "COURIER  1/1".to_owned()
        } else if skirmish && (pending > 0 || cancelled > 0) {
            format!("PLAN {total}/{limit} +{pending} -{cancelled}")
        } else {
            format!("QUEUE {total}/{limit}")
        };
        let scale = ((w - 24.) / (9. * queue.len() as f32)).min(1.35);
        c.text(x + 12., y + 7., &queue, scale, PAPER);
        let note = if skirmish && undo {
            "BACKSPACE UNDO LAST".into()
        } else if cancelled > 0 {
            format!("{cancelled} CANCELED")
        } else if undo {
            format!("{pending} NEW   UNDO LAST")
        } else {
            format!("{pending} NEW THIS TURN")
        };
        let hint = if skirmish {
            if selling {
                "SALE IN PROGRESS"
            } else if switching {
                "DESIGN QUEUED"
            } else if power == Some(false) {
                "POWER OFF QUEUED"
            } else if power == Some(true) && available {
                "POWER ON QUEUED"
            } else if switched_off && power.is_none() {
                "O TURN POWER ON"
            } else if paused {
                "U RESUME PRODUCTION"
            } else if !available {
                "POWER NEEDED"
            } else if making_courier {
                "COURIER ONLY   X CANCEL"
            } else if repeat && courier.is_some() {
                "V OFF FOR COURIER"
            } else if total >= limit {
                "QUEUE FULL"
            } else if !enabled && !can_order_courier {
                "NEED CREDITS"
            } else if courier.is_some() && total == 0 {
                "RMB CENTER TO LOAD"
            } else if courier.is_some() {
                "C NEEDS EMPTY QUEUE"
            } else if u.is_factory() {
                "RMB SET RALLY"
            } else {
                "4 NEXT CARRIER"
            }
        } else if landing {
            if enabled {
                "B REQUEST REPLACEMENT HACKER"
            } else if total != 0 {
                "DELIVERY PENDING"
            } else if self.available(world, u.player()) < price {
                "INSUFFICIENT CREDITS"
            } else {
                "REPLACEMENT UNAVAILABLE"
            }
        } else if !world.powered(id) && world.lc() {
            "GRID OFFLINE"
        } else if !world.powered(id) {
            "POWER PLANT NEEDED NEARBY"
        } else if making_courier {
            "COURIER ORDERED   9 NEXT COURIER"
        } else if courier.is_some() && total > 0 {
            "COURIER NEEDS AN IDLE BASE"
        } else if total >= limit {
            "QUEUE FULL"
        } else if !enabled {
            "INSUFFICIENT CREDITS"
        } else if u.is_harbor() {
            "0 NEXT SHIP   KEEP WATER EXIT OPEN"
        } else if world.ucs7_airfield() == Some(id) {
            "6 NEXT BOMBER   RMB ATTACK SHIP"
        } else if world.conquest() || world.lc() {
            "3 NEXT FACTORY   2 ARMY   RMB MOVE OR ATTACK"
        } else if u.is_factory() {
            "SELECT VEHICLES THEN RMB TO MOVE OR ATTACK"
        } else {
            if world.tutorial_ucs() {
                "4 SELECT HARVESTER THEN RMB ORE"
            } else {
                "4 SELECT CARRIER THEN RMB MINE"
            }
        };
        let text = self.notice.as_deref().unwrap_or(hint);
        // A sale control or mixed queue can occupy the fifth slot.
        let compact = sale.is_some() || layout.queue_slot == 4;
        let note = if compact && (self.notice.is_some() || !undo) {
            text
        } else {
            &note
        };
        c.text(
            x + 12.,
            y + 24.,
            note,
            ((w - 24.) / (9. * note.len() as f32)).min(1.08),
            if undo || self.notice.is_some() {
                GOLD
            } else {
                MUTED
            },
        );
        let left = if skirmish {
            // Cancelling the latest paid item needs neither power nor a
            // clear exit. The queue count undoes a pending gesture.
            if let Some(switch) = switch {
                switch.draw(c);
            } else {
                let refund = if making_courier || layout.airfield {
                    courier.map_or(0, |(cost, _)| cost)
                } else {
                    price
                };
                cancel_button(c, refund, total > 0, repeat && total == 1);
            }
            let note = if selling {
                "CANCEL SALE FIRST"
            } else if switching {
                "DESIGN QUEUED"
            } else if !repeat {
                if total > 0 {
                    "PAID JOBS KEPT"
                } else if paused {
                    "PRODUCTION PAUSED"
                } else {
                    "BUY WHEN IDLE"
                }
            } else if total > 0 {
                "OFF KEEPS PAID JOBS"
            } else if power.is_some() {
                "POWER CHANGE QUEUED"
            } else if switched_off {
                "POWER SWITCH OFF"
            } else if paused {
                "AUTO BUY PAUSED"
            } else if !available {
                "WAITING FOR POWER"
            } else if credits < price {
                "WAITING FOR CREDITS"
            } else {
                "TRY NEXT TICK"
            };
            if layout.allows_repeat() {
                repeat_button(c, repeat, plan.is_some(), note);
            }
            if compact {
                return;
            }
            let [x, _, w, _] = producer_box(c, if layout.allows_repeat() { 3 } else { 2 });
            x + w + 20.
        } else {
            x + w + 20.
        };
        c.text(
            left,
            y + 7.,
            text,
            ((1155. - left) / (9. * text.len() as f32)).min(1.35),
            PAPER,
        );
        let speed = if !local {
            ""
        } else if self.speed == super::Speed::Fast {
            "   TAB 1X"
        } else {
            "   TAB 8X"
        };
        let controls = if skirmish {
            format!("ENTER RUN/PAUSE{speed}")
        } else {
            format!("ENTER RUN/PAUSE{speed}   HOME CENTER")
        };
        c.text(
            left,
            y + 24.,
            &controls,
            ((1155. - left) / (9. * controls.len() as f32)).min(1.22),
            MUTED,
        );
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::display::{MouseButton, PhysicalSize, TICKS_PER_TURN, tests::client};
    use moon2510::skirmish;

    fn game(count: u8, slot: u8) -> App {
        let mut state = client().state.unwrap();
        state.game = skirmish::builders(count, 12).unwrap().with_fog().unwrap();
        state.player = Player(slot);
        App::new(state)
    }

    pub(super) fn click(app: &mut App, [x, y, w, h]: [f32; 4]) {
        let canvas = Canvas::new(800, 500);
        app.cursor = [(x + w / 2.) * canvas.scale, (y + h / 2.) * canvas.scale];
        app.click(PhysicalSize::new(800, 500), MouseButton::Left)
            .unwrap();
    }

    #[test]
    fn compact_builder_roster_keeps_sixteen_player_and_team_numbers_inside_header() -> Result<()> {
        let land = moon2510::land::Land::flat(64, 64)?;
        let mut teams = [15; 16];
        teams[0] = 0;
        let game = skirmish::start_match(land.clone(), 16, None, 12)?;
        let allied = skirmish::start_match(land, 16, None, 12)?.with_teams(&teams)?;
        for world in [game.world(), allied.world()] {
            let mut c = Canvas::new(1200, 740);
            compact_roster(&mut c, world, Player(15), 16);
            let mut glyphs = [0; 16];
            for rect in c.vertices.as_chunks::<6>().0 {
                let [x, y] = rect[0].pos;
                let [right, bottom] = rect[2].pos;
                assert!(right > x && y > bottom);
                assert!(right <= 2. * 312. / c.w - 1. && bottom >= 1. - 2. * 58. / c.h);
                let left = (x + 1.) * c.w * 0.5;
                if left >= 36. && (right - x) * c.w * 0.5 < 2. {
                    let slot = ((left - 36.) / (276. / 16.)) as usize;
                    glyphs[slot] |= if (1. - y) * c.h * 0.5 < 46. { 1 } else { 2 };
                }
            }
            if world.team(Player(15)).is_some() {
                assert_eq!(glyphs, [3; 16]);
            } else {
                assert!(glyphs.iter().all(|&pixels| pixels != 0));
            }
        }
        Ok(())
    }

    #[test]
    fn team_rosters_fit_above_the_map_and_clear_builder_income() -> crate::Result<()> {
        let land = moon2510::land::Land::flat(64, 64)?;
        let mut teams = [15; 16];
        teams[0] = 0;
        for (game, right) in [
            (
                skirmish::start_match(land, 16, None, 12)?.with_teams(&teams)?,
                1176.,
            ),
            (skirmish::builders(4, 12)?.with_teams(&teams[..4])?, 312.),
        ] {
            let mut c = Canvas::new(800, 500);
            team_roster(&mut c, game.world(), Player(1));
            assert!(!c.vertices.is_empty());
            assert!(c.vertices.iter().all(|v| {
                v.pos[0] <= 2. * right / c.w - 1. && v.pos[1] >= 1. - 2. * super::super::TOP / c.h
            }));
        }
        Ok(())
    }

    #[test]
    fn unassigned_zero_leaves_a_shipless_selection_alone() -> Result<()> {
        for mut app in [client(), game(2, 1)] {
            let selected = app.selected.clone();
            let focus = app.camera.focus;
            app.key(KeyCode::Digit0)?;
            assert_eq!(app.selected, selected);
            assert_eq!(app.camera.focus, focus);
            assert!(app.inputs.is_empty());
        }
        Ok(())
    }

    #[test]
    fn ship_shortcut_cycles_owned_ships_unless_group_zero_is_assigned() -> Result<()> {
        let mut state = client().state.unwrap();
        state.game = crate::terminal::ship_fixture()?.with_fog()?;
        let before = state.game.save();
        let mut app = App::new(state);
        for player in [Player(0), Player(1)] {
            app.state.as_mut().unwrap().player = player;
            let state = app.state.as_ref().unwrap();
            let ships: Vec<_> = app
                .visible_world(state)
                .units()
                .filter(|u| u.player() == player && u.is_ship())
                .map(|u| (u.id(), super::super::symbol(u).0))
                .collect();
            assert_eq!(ships.len(), 2);
            app.selected.clear();
            for &(id, focus) in ships.iter().chain(ships.first()) {
                app.key(KeyCode::Digit0)?;
                assert_eq!(app.single(), Some(id));
                assert_eq!(app.camera.focus, focus);
            }

            // A recalled group stays on the first ship. Clearing the group
            // restores cycling through the armed and unarmed ships.
            app.assign_group = true;
            app.key(KeyCode::Digit0)?;
            app.assign_group = false;
            app.key(KeyCode::Digit0)?;
            assert_eq!(app.single(), Some(ships[0].0));
            app.selected.clear();
            app.assign_group = true;
            app.key(KeyCode::Digit0)?;
            app.assign_group = false;
            app.key(KeyCode::Digit0)?;
            app.key(KeyCode::Digit0)?;
            assert_eq!(app.single(), Some(ships[1].0));
        }
        assert!(app.inputs.is_empty() && app.undo.is_empty());
        assert_eq!(app.state.as_ref().unwrap().game.save(), before);
        Ok(())
    }

    #[test]
    fn shortcuts_recenter_only_local_units_at_all_four_starts() {
        assert!(!client().focus_builder_unit(KeyCode::Digit1).unwrap());
        for count in 2..=4 {
            for slot in 0..count {
                let mut app = game(count, slot);
                app.camera.focus = [32., 32.];
                app.selected.clear();
                click(&mut app, shortcut_box(0));
                let state = app.state.as_ref().unwrap();
                let world = state.game.world();
                let unit = world.unit(app.single().unwrap()).unwrap();
                assert!(unit.is_builder() && unit.player() == state.player);
                assert_eq!(
                    app.camera.focus,
                    [unit.pos().x as f32 + 0.5, unit.pos().y as f32 + 0.5]
                );
                let mut canvas = Canvas::new(800, 500);
                let view = app.camera.view(&canvas, world);
                assert_eq!(
                    view.pick(&canvas, world, view.center(unit.pos())),
                    Some(unit.pos())
                );
                app.frame(&mut canvas, state);
                assert!(app.inputs.is_empty());
            }
        }
    }

    #[test]
    fn repeat_clicks_plan_and_undo_without_prepaying_or_removing_paid_work() -> Result<()> {
        let mut app = client();
        let state = app.state.as_ref().unwrap();
        let w = state.game.world();
        let player = state.player;
        let factory = |owner| {
            w.units()
                .find(|u| u.player() == owner && u.is_factory())
                .unwrap()
                .id()
        };
        let unit = factory(player);
        let enemy = factory(Player(1));
        let credits = w.credits(player);
        let price = w.vehicle_cost(unit);
        let mut c = Canvas::new(800, 500);
        app.selected = [enemy].into();
        assert!(app.key(KeyCode::KeyV).is_err());
        app.selected = [unit].into();
        click(&mut app, producer_box(&c, 3));
        assert_eq!(
            app.inputs,
            [Command::RepeatProduction {
                unit,
                enabled: true
            }]
        );
        assert_eq!(app.queue_preview(unit, 0).repeat, Some(true));
        let state = app.state.as_ref().unwrap();
        let w = state.game.world();
        assert!(!w.repeat_production(unit));
        assert_eq!(app.available(w, player), credits);
        app.producer_panel(&mut c, w, w.unit(unit).unwrap(), true, None);
        assert!(
            c.vertices
                .iter()
                .all(|v| v.pos.iter().all(|p| p.abs() <= 1.))
        );
        app.key(KeyCode::KeyV)?;
        assert_eq!(app.queue_preview(unit, 0).repeat, Some(false));
        click(&mut app, producer_box(&c, 1));
        assert_eq!(app.queue_preview(unit, 0).repeat, Some(true));
        app.submit()?;
        app.show_frame(TICKS_PER_TURN);
        let w = app.state.as_ref().unwrap().game.world();
        assert!(w.repeat_production(unit));
        assert_eq!(w.credits(player), credits - price);
        assert_eq!(w.unit(unit).unwrap().production().unwrap().0, 1);
        app.key(KeyCode::KeyV)?;
        assert_eq!(
            app.inputs,
            [Command::RepeatProduction {
                unit,
                enabled: false
            }]
        );
        let plan = app.queue_preview(unit, 1);
        assert_eq!((plan.total, plan.repeat), (1, Some(false)));
        app.key(KeyCode::Backspace)?;
        app.key(KeyCode::KeyB)?;
        app.key(KeyCode::KeyX)?;
        assert_eq!(app.queue_preview(unit, 1).repeat, None);
        app.key(KeyCode::KeyX)?;
        assert_eq!(app.queue_preview(unit, 1).repeat, Some(false));
        app.key(KeyCode::KeyV)?;
        assert_eq!(app.queue_preview(unit, 1).repeat, Some(true));
        app.key(KeyCode::Backspace)?;
        assert_eq!(app.queue_preview(unit, 1).repeat, Some(false));
        Ok(())
    }

    #[test]
    fn equal_queue_totals_can_restart_or_keep_paid_work() -> Result<()> {
        use KeyCode::{Backspace, KeyB, KeyU, KeyV, KeyX};

        for (first, second, expected, left, repeat) in [
            (KeyX, KeyB, "PLAN RESTART 0/20 TICKS", 20, false),
            (KeyB, KeyX, "PLAN KEEP 5/20 TICKS", 15, true),
        ] {
            let mut app = client();
            let state = app.state.as_ref().unwrap();
            let owner = state.player;
            let id = state
                .game
                .world()
                .units()
                .find(|u| u.is_factory() && u.player() == owner)
                .unwrap()
                .id();
            app.selected = [id].into();
            let line = |app: &App| {
                let state = app.state.as_ref().unwrap();
                app.planned_queue_line(app.visible_world(state), owner, id, None)
            };
            app.key(KeyV)?;
            assert_eq!(line(&app), None);
            app.key(KeyB)?;
            assert_eq!(line(&app).as_deref(), Some("PLAN START 0/20 TICKS"));
            app.submit()?;
            app.show_frame(TICKS_PER_TURN);
            let save = app.state.as_ref().unwrap().game.save();
            // Freeze work at acceptance, making the next turn's timer
            // directly comparable to the local preview.
            app.key(KeyU)?;
            app.key(first)?;
            let previous = line(&app);
            if first == KeyX {
                assert_eq!(previous.as_deref(), Some("PLAN EMPTY"));
            }
            app.key(second)?;
            let plan = app.queue_preview(id, 1);
            assert_eq!((plan.total, plan.pending, plan.cancelled), (1, 1, 1));
            assert_eq!(line(&app).as_deref(), Some(expected));
            app.key(Backspace)?;
            assert_eq!(line(&app), previous);
            app.key(second)?;
            let state = app.state.as_ref().unwrap();
            let world = state.game.world();
            assert_eq!(app.planned_queue_line(world, Player(1), id, None), None);
            assert_eq!(app.available(world, owner), world.credits(owner));
            let mut canvas = Canvas::new(800, 500);
            app.frame(&mut canvas, state);
            let mut label = Canvas::new(800, 500);
            label.text(24., canvas.board_bottom() + 25., expected, 1.37, GOLD);
            assert!(canvas.vertices.windows(label.vertices.len()).any(|window| {
                window
                    .iter()
                    .zip(&label.vertices)
                    .all(|(a, b)| a.pos == b.pos && a.color == b.color)
            }));
            assert_eq!(state.game.save(), save);
            app.submit()?;
            app.show_frame(TICKS_PER_TURN);
            let world = app.state.as_ref().unwrap().game.world();
            assert!(world.production_paused(owner));
            assert_eq!(world.unit(id).unwrap().production(), Some((1, left)));
            assert_eq!(world.repeat_production(id), repeat);
            assert_eq!(line(&app), None);
        }
        Ok(())
    }

    #[test]
    fn factory_refund_frees_queue_space_and_can_fund_a_team_gift() -> Result<()> {
        let mut state = client().state.unwrap();
        let land = moon2510::land::Land::flat(64, 64)?;
        let game = skirmish::start_match(land, 3, None, 12)?.with_teams(&[0, 0, 1])?;
        let mut world = game.world().clone();
        let player = state.player;
        let unit = world
            .units()
            .find(|u| u.player() == player && u.is_factory())
            .unwrap()
            .id();
        let price = world.vehicle_cost(unit);
        for _ in 0..QUEUE_LIMIT {
            world.issue(player, Command::Produce { unit })?;
        }
        state.game = crate::Session::new(world, 3)?;
        let before = state.game.save();
        let mut app = App::new(state);
        app.selected = [unit].into();
        let mut canvas = Canvas::new(800, 500);
        let count = usize::from(QUEUE_LIMIT);
        assert!(app.key(KeyCode::KeyG).is_err());
        assert!(app.key(KeyCode::KeyB).is_err());
        click(&mut app, producer_box(&canvas, 2));
        assert_eq!(app.inputs, [Command::CancelProduction { unit }]);
        let plan = app.queue_preview(unit, count);
        assert_eq!(
            (plan.total, plan.pending, plan.cancelled),
            (count - 1, 0, 1)
        );
        app.frame(&mut canvas, app.state.as_ref().unwrap());
        app.key(KeyCode::KeyB)?;
        let plan = app.queue_preview(unit, count);
        assert_eq!((plan.total, plan.pending, plan.cancelled), (count, 1, 1));
        app.key(KeyCode::Backspace)?;
        app.key(KeyCode::KeyG)?;
        assert_eq!(
            app.inputs.last(),
            Some(&Command::Give {
                to: Player(1),
                amount: price
            })
        );
        app.key(KeyCode::Backspace)?;
        click(&mut app, producer_box(&canvas, 1));
        assert!(app.inputs.is_empty());
        assert_eq!(before, app.state.as_ref().unwrap().game.save());
        Ok(())
    }

    #[test]
    fn cancellation_is_clickable_only_on_the_owners_paid_site() -> Result<()> {
        let mut app = game(4, 2);
        let unit = app.single().unwrap();
        let building = Building::PowerPlant;
        app.choose_building(building)?;
        let state = app.state.as_ref().unwrap();
        let at = app.sites(state)[0];
        let price = state.game.world().construction_cost(building).unwrap();
        app.queue(&[Command::Construct { unit, at, building }])?;
        app.placing = None;
        assert_eq!(app.construction_cancel(app.state.as_ref().unwrap()), None);
        app.submit()?;
        app.show_frame(TICKS_PER_TURN);
        let mut c = Canvas::new(800, 500);
        let button = construction_cancel_box(&c);
        let [x, y, _, _] = button;
        let point = [x + 10., y + 10.];
        app.state.as_mut().unwrap().player = Player(1);
        let state = app.state.as_ref().unwrap();
        assert!(!app.draw_construction_cancel(&mut c, state));
        assert_eq!(app.builder_hud_hit(&c, state, point), None);
        app.state.as_mut().unwrap().player = Player(2);
        let state = app.state.as_ref().unwrap();
        assert_eq!(app.construction_cancel(state), Some((price, false)));
        assert!(app.draw_construction_cancel(&mut c, state));
        assert!(!c.vertices.is_empty());
        assert!(
            c.vertices
                .iter()
                .all(|v| v.pos.iter().all(|p| p.abs() <= 1.))
        );
        let before = state.game.save();
        click(&mut app, button);
        assert_eq!(app.inputs, [Command::CancelConstruction { unit }]);
        let state = app.state.as_ref().unwrap();
        assert_eq!(app.builder_hud_hit(&c, state, point), None);
        assert_eq!(app.construction_cancel(state), Some((price, true)));
        let w = state.game.world();
        assert_eq!(
            app.available(w, state.player),
            w.credits(state.player) + price
        );
        assert!(w.unit(unit).unwrap().construction_tiles().any(|p| p == at));
        app.frame(&mut c, state);
        assert_eq!(before, state.game.save());
        app.key(KeyCode::Backspace)?;
        assert_eq!(
            app.builder_hud_hit(&c, app.state.as_ref().unwrap(), point),
            Some(KeyCode::KeyX)
        );
        click(&mut app, button);
        app.submit()?;
        app.show_frame(TICKS_PER_TURN);
        assert_eq!(app.construction_cancel(app.state.as_ref().unwrap()), None);
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_placed_factory_power_button_controls_only_the_owners_bay() -> Result<()> {
        let mut state = client().state.unwrap();
        state.game = crate::terminal::placed_solar_fixture()?;
        let owner = Player(0);
        let unit = state
            .game
            .world()
            .units()
            .find(|u| u.is_factory() && u.player() == owner)
            .unwrap()
            .id();
        let mut app = App::new(state);
        app.selected = [unit].into();
        let c = Canvas::new(800, 500);
        let button = super::super::power_box(&c);
        let [x, y, _, _] = button;
        let mut expected = Canvas::new(800, 500);
        app.power_switch(app.state.as_ref().unwrap())
            .unwrap()
            .draw(&mut expected);
        for viewer in [Player(1), Player(2), owner] {
            app.state.as_mut().unwrap().player = viewer;
            let state = app.state.as_ref().unwrap();
            assert!(app.sale_control(state).is_none());
            assert_eq!(
                app.builder_hud_hit(&c, state, [x + 5., y + 5.]),
                (viewer == owner).then_some(KeyCode::KeyO)
            );
            assert_eq!(app.power_switch(state).is_some(), viewer == owner);
            let mut frame = Canvas::new(800, 500);
            app.frame(&mut frame, state);
            let drawn = frame
                .vertices
                .windows(expected.vertices.len())
                .any(|vertices| {
                    vertices
                        .iter()
                        .zip(&expected.vertices)
                        .all(|(a, b)| a.pos == b.pos && a.color == b.color)
                });
            assert_eq!(drawn, viewer == owner);
            if viewer != owner {
                assert!(app.key(KeyCode::KeyO).is_err());
                assert!(app.inputs.is_empty());
            }
        }
        let status = |app: &App| {
            app.power_switch(app.state.as_ref().unwrap())
                .unwrap()
                .status
        };
        assert_eq!(status(&app), "POWERED");
        click(&mut app, button);
        assert_eq!(
            app.inputs,
            [Command::Power {
                unit,
                enabled: false
            }]
        );
        assert_eq!(status(&app), "POWER OFF QUEUED");
        app.key(KeyCode::KeyO)?;
        assert_eq!(status(&app), "POWER ON QUEUED");
        app.key(KeyCode::Backspace)?;
        assert_eq!(status(&app), "POWER OFF QUEUED");
        app.submit()?;
        app.show_frame(TICKS_PER_TURN);
        assert_eq!(status(&app), "MANUAL OFF");
        app.key(KeyCode::KeyO)?;
        app.submit()?;
        app.show_frame(TICKS_PER_TURN);
        assert_eq!(status(&app), "POWERED");
        Ok(())
    }

    #[test]
    fn power_button_is_local_and_tracks_each_buildings_pending_switch() -> Result<()> {
        let mut app = game(4, 2);
        let builder = app.single().unwrap();
        assert!(app.key(KeyCode::KeyO).is_err());
        let mut c = Canvas::new(800, 500);
        let button = super::super::power_box(&c);
        let [x, y, w, h] = button;
        assert!(x > 624. && x + w < 786. && y + h < producer_box(&c, 0)[1]);
        let mut sites = Vec::new();
        for building in [
            Building::PowerPlant,
            Building::Base,
            Building::Factory,
            Building::Mine,
            Building::Refinery,
        ] {
            app.selected = [builder].into();
            app.choose_building(building)?;
            let state = app.state.as_ref().unwrap();
            let at = app.sites(state)[0];
            let ticks = state.game.world().construction_ticks(building).unwrap();
            app.queue(&[Command::Construct {
                unit: builder,
                at,
                building,
            }])?;
            app.placing = None;
            for _ in (0..ticks).step_by(TICKS_PER_TURN) {
                app.submit()?;
            }
            app.show_frame(TICKS_PER_TURN);
            let state = app.state.as_ref().unwrap();
            let site = state
                .game
                .world()
                .units()
                .find(|u| u.player() == state.player && u.building() == Some(building))
                .unwrap();
            sites.push(site.id());
        }
        let status = |app: &App| {
            app.power_switch(app.state.as_ref().unwrap())
                .unwrap()
                .status
        };
        let before = app.state.as_ref().unwrap().game.save();
        for &unit in &sites {
            app.selected = [unit].into();
            assert_eq!(status(&app), "POWERED");
            click(&mut app, button);
            assert_eq!(
                app.inputs.last(),
                Some(&Command::Power {
                    unit,
                    enabled: false
                })
            );
            assert_eq!(status(&app), "POWER OFF QUEUED");
            app.frame(&mut c, app.state.as_ref().unwrap());
            c.vertices.clear();
        }
        app.selected = [sites[0]].into();
        app.key(KeyCode::KeyU)?;
        app.key(KeyCode::KeyO)?;
        assert_eq!(status(&app), "POWER ON QUEUED");
        app.key(KeyCode::Backspace)?;
        assert_eq!(status(&app), "POWER OFF QUEUED");
        assert_eq!(
            app.inputs.last(),
            Some(&Command::PauseProduction { paused: true })
        );
        assert_eq!(before, app.state.as_ref().unwrap().game.save());
        // Leave only the plant switched off. Its consumers remain enabled.
        for _ in 0..sites.len() {
            app.key(KeyCode::Backspace)?;
        }
        app.submit()?;
        app.show_frame(TICKS_PER_TURN);
        assert_eq!(status(&app), "MANUAL OFF");
        app.selected = [sites[1]].into();
        assert_eq!(status(&app), "ON / NO SUPPLY");
        app.key(KeyCode::KeyO)?;
        assert_eq!(status(&app), "POWER OFF QUEUED");
        app.key(KeyCode::Backspace)?;
        app.state.as_mut().unwrap().player = Player(3);
        let state = app.state.as_ref().unwrap();
        assert!(app.power_switch(state).is_none());
        assert_eq!(app.builder_hud_hit(&c, state, [x + 5., y + 5.]), None);
        assert!(app.key(KeyCode::KeyO).is_err());
        assert!(app.inputs.is_empty());
        Ok(())
    }

    pub(super) fn app_with_base() -> Result<(App, UnitId)> {
        let mut app = game(4, 2);
        let unit = app.single().unwrap();
        for building in [Building::PowerPlant, Building::Base] {
            app.choose_building(building)?;
            let state = app.state.as_ref().unwrap();
            let at = app.sites(state)[0];
            let ticks = state.game.world().construction_ticks(building).unwrap();
            app.queue(&[Command::Construct { unit, at, building }])?;
            app.placing = None;
            for _ in (0..ticks).step_by(TICKS_PER_TURN) {
                app.submit()?;
            }
            app.show_frame(TICKS_PER_TURN);
        }
        app.key(KeyCode::Digit2)?;
        Ok((app, unit))
    }

    // Compare the rendered status stripe, hit test and actual mouse order.
    // Use the first slot, which is a carrier at the base and a courier at
    // a placed airfield.
    fn assert_purchase_click(app: &mut App, enabled: bool) {
        let state = app.state.as_ref().unwrap();
        let world = app.visible_world(state);
        let unit = app.single().unwrap();
        let site = world.unit(unit).unwrap();
        let mut canvas = Canvas::new(800, 500);
        let button = producer_box(&canvas, 0);
        let [x, y, _, h] = button;
        app.producer_panel(
            &mut canvas,
            world,
            site,
            true,
            app.sale_control(state).as_ref(),
        );
        let mut stripe = Canvas::new(800, 500);
        stripe.rect(
            x,
            y,
            3.,
            h,
            if enabled {
                art::team(state.player)
            } else {
                MUTED
            },
        );
        assert!(canvas.vertices.as_chunks::<6>().0.iter().any(|rect| {
            rect.iter()
                .zip(&stripe.vertices)
                .all(|(a, b)| a.pos == b.pos && a.color == b.color)
        }));
        let (key, order) = if world.is_airfield(unit) {
            (KeyCode::KeyC, Command::ProduceCourier { unit })
        } else {
            (KeyCode::KeyB, Command::Produce { unit })
        };
        assert_eq!(
            app.builder_hud_hit(&canvas, state, [x + 5., y + 5.]),
            enabled.then_some(key)
        );
        let mut expected = app.inputs.clone();
        if enabled {
            expected.push(order);
        }
        click(app, button);
        assert_eq!(app.inputs, expected);
    }

    #[test]
    fn diagnostic_carrier_button_tracks_queued_plant_and_base_switches() -> Result<()> {
        for toggle_plant in [true, false] {
            let (mut app, _) = app_with_base()?;
            let base = app.single().unwrap();
            let state = app.state.as_ref().unwrap();
            let site = if toggle_plant {
                state
                    .game
                    .world()
                    .units()
                    .find(|u| u.player() == state.player && u.is_power_plant())
                    .unwrap()
                    .id()
            } else {
                base
            };
            assert!(state.game.world().powered(base));
            app.selected = [site].into();
            app.key(KeyCode::KeyO)?;
            app.selected = [base].into();
            assert_purchase_click(&mut app, false);
            app.submit()?;
            app.show_frame(TICKS_PER_TURN);
            assert!(!app.state.as_ref().unwrap().game.world().powered(base));
            assert_purchase_click(&mut app, false);

            app.selected = [site].into();
            app.key(KeyCode::KeyO)?;
            app.selected = [base].into();
            assert_purchase_click(&mut app, true);
            app.key(KeyCode::Backspace)?;
            app.key(KeyCode::Backspace)?;
            assert_purchase_click(&mut app, false);
            assert!(app.inputs.is_empty());
        }
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn diagnostic_courier_button_tracks_queued_airfield_switches() -> Result<()> {
        let mut state = client().state.unwrap();
        let mut world = crate::terminal::placed_solar_fixture()?.world().clone();
        let unit = world
            .units()
            .find(|u| {
                u.player() == state.player && world.is_airfield(u.id()) && world.powered(u.id())
            })
            .unwrap()
            .id();
        let (price, _) = world.courier_terms(unit).unwrap();
        let short = price.saturating_sub(world.credits(state.player));
        if short > 0 {
            world.issue(
                Player(2),
                Command::Give {
                    to: state.player,
                    amount: short,
                },
            )?;
        }
        state.game = crate::Session::new(world, 4)?;
        let mut app = App::new(state);
        app.selected = [unit].into();
        app.key(KeyCode::KeyO)?;
        assert_purchase_click(&mut app, false);
        app.key(KeyCode::KeyO)?;
        assert_purchase_click(&mut app, true);
        Ok(())
    }

    #[test]
    fn local_queue_planning_and_undo_do_not_debit_the_wallet() -> Result<()> {
        let (mut app, unit) = app_with_base()?;
        let base = app.single().unwrap();
        let canvas = Canvas::new(800, 500);
        let before = app.state.as_ref().unwrap().game.save();
        // A skirmish base has only its ordinary carrier product.
        app.key(KeyCode::KeyC)?;
        assert!(app.inputs.is_empty());
        click(&mut app, producer_box(&canvas, 3));
        assert_eq!(app.queue_preview(base, 0).repeat, Some(true));
        app.key(KeyCode::Backspace)?;
        click(&mut app, producer_box(&canvas, 0));
        app.key(KeyCode::KeyB)?;
        assert_eq!(app.inputs, [Command::Produce { unit: base }; 2]);
        click(&mut app, producer_box(&canvas, 1));
        let state = app.state.as_ref().unwrap();
        let world = state.game.world();
        assert_eq!(app.inputs, [Command::Produce { unit: base }]);
        assert_eq!(app.planned_cost(world), world.vehicle_cost(base));
        app.frame(&mut Canvas::new(800, 500), state);
        assert_eq!(before, state.game.save());
        let ticks = world.vehicle_ticks(base);
        assert_eq!(
            app.planned_queue_line(world, Player(2), base, Some("FACTORY DESIGN")),
            Some(format!("PLAN START 0/{ticks} TICKS"))
        );
        // Rallying onto an occupied tile must neither order the builder
        // nor replace the carrier in the production queue.
        let at = world.unit(unit).unwrap().pos();
        app.cursor = app
            .camera
            .view(&canvas, world)
            .center(at)
            .map(|v| v * canvas.scale);
        app.click(PhysicalSize::new(800, 500), MouseButton::Right)?;
        assert_eq!(
            app.inputs.last(),
            Some(&Command::Rally {
                unit: base,
                to: Some(at)
            })
        );
        app.key(KeyCode::Backspace)?;
        assert_eq!(app.inputs, [Command::Produce { unit: base }]);
        app.key(KeyCode::KeyX)?;
        let plan = app.queue_preview(base, 0);
        assert_eq!((plan.total, plan.pending, plan.cancelled), (0, 1, 1));
        assert!(app.key(KeyCode::KeyX).is_err());
        let world = app.state.as_ref().unwrap().game.world();
        assert_eq!(app.available(world, Player(2)), world.credits(Player(2)));
        app.key(KeyCode::Backspace)?;
        assert_eq!(app.inputs, [Command::Produce { unit: base }]);
        app.key(KeyCode::KeyB)?;
        for _ in (0..ticks * 2).step_by(TICKS_PER_TURN) {
            app.submit()?;
        }
        app.show_frame(TICKS_PER_TURN);
        app.key(KeyCode::Digit4)?;
        let first = app.single();
        click(&mut app, shortcut_box(3));
        assert_ne!(first, app.single());
        app.key(KeyCode::Digit4)?;
        assert_eq!(first, app.single());
        Ok(())
    }
}
