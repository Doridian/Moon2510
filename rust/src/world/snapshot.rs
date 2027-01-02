//! Canonical dynamic state, also the input to the per-tick world checksum.
//! The enclosing session identifies the immutable terrain and rules.
use super::production::{Production, QUEUE_LIMIT};
use super::quake::{Gun, Quake};
use super::sell::SALE_TICKS;
use super::shaft::{Shaft, ShaftState};
use super::{
    AirDefense, AirWeapon, Beam, Belt, Effect, Flight, IonSpeed, Layer, RocketKind, Travel,
    VehicleKind,
};
use super::{
    Building, CARGO_CAPACITY, Combat, Error, GridKind, GridSite, MAX_WAYPOINTS, Magazine, Order,
    Plan, Player, Pos, Product, Recipe, Role, Route, Scenario, Shield, Split, Unit, UnitId, Weapon,
    World,
};
use crate::land::Land;
use crate::mesh::Footprint;

mod placed;
mod split;

const VERSION: &[u8; 4] = b"M25\x9c";
const REPAIR_RATES: u32 = 1 << 26;
const LINKED_GUNS: u32 = 1 << 25;
const KILLS: u32 = 1 << 24;
const GUARD_IDLE: u32 = 1 << 23;
const SPLIT_RECIPE: u8 = 6;
const TOWER_PLAN: u8 = 0x20;
const POWER_OFF: u8 = 0x80;
const SELLING: u8 = 0x80;
const HAS_SALES: u8 = 0x80;
// Low three bits hold ammunition harm. The upper five form one tag.
const HARM: u8 = 0b111;
const PLASMA: u8 = 1 << 6;
const AIR_PLASMA: u8 = 0x38;
const UFO_PLASMA: u8 = 0xc8;
const TRACED: u8 = 0xd0;
const UPDATED_ROCKET: u8 = 0xe0;
const ORIGINAL_ROCKET: u8 = 0xe8;
const HEAVY_ROCKET: u8 = 0xf0;
const GUIDED_AIR: u8 = 0xf8;
const ORIGINAL_ION: u8 = 1 << 7;
const ION: u8 = 1 << 5;
const ELECTRIC_BEAM: u8 = 1 << 3;
const THERMAL_BEAM: u8 = 1 << 4;
const VEHICLE: u8 = 8;
const AMPHIBIOUS: u8 = 32;
const SHIP: u8 = 64;
const ELECTRONICS: u8 = 128;

impl GridKind {
    pub(crate) fn decode(tag: u8) -> Option<Self> {
        Some(match tag {
            0 => Self::EdPlant,
            1 => Self::EdTower,
            2 => Self::UcsPlant,
            3 => Self::UcsReactor,
            4 => Self::UcsRelay,
            5 => Self::UcsTower,
            6 => Self::UcsTriple,
            7 => Self::UcsQuad,
            8 => Self::EdHeavy,
            9 => Self::EdSupply,
            10 => Self::UcsSupply,
            _ => return None,
        })
    }
}

impl Unit {
    // Only armed site roles carry this field. Capacity zero marks an
    // unlimited gun, distinct from a finite belt with no rounds left.
    fn write_belt(&self, bytes: &mut Vec<u8>) {
        if self.combat.weapon.is_some() {
            bytes.push(self.belt.map_or(0, |belt| belt.capacity));
            if let Some(belt) = self.belt {
                bytes.push(belt.remaining);
            }
        }
    }
}

impl World {
    /// Little endian, ascending unit ID. Order tags are local to the snapshot
    /// format. Tag 25 stores a whole route here and one waypoint in a turn.
    pub fn snapshot(&self) -> Vec<u8> {
        let mut bytes =
            Vec::with_capacity(32 + 16 * 8 + self.units.len() * 24 + 5 * self.remaining.len());
        bytes.extend(VERSION);
        bytes.extend(self.tick.to_le_bytes());
        bytes.extend(self.random.to_le_bytes());
        bytes.extend(self.last_id.to_le_bytes());
        bytes.extend(self.participants.to_le_bytes());
        // Counts are at most two 256 by 256 grids. The top bit introduces
        // the shaft table and a layer tag on each subsequent unit. Bit
        // 30 puts mutable passage terrain before the occupancy checks.
        // Bit 29 introduces a nonempty table of projectiles.
        // Bit 28 adds team IDs and net credit transfers before the unit data.
        // Bits 27 and 23 insert nonzero production pause and idle guard
        // masks, in that order, before the team table.
        // Bits 26, 25 and 24 include per-unit repair rates, primary mount
        // counts and kills. Omit each column when all values are default.
        let kills = self.units().any(|u| u.kills != 0);
        let linked = self.units().any(|u| u.linked_guns > 1);
        let repairs = self.units().any(|u| u.self_repair != 0);
        let layered = self.tunnels_enabled();
        bytes.extend(
            (self.units.len() as u32
                | if self.guard_idle != 0 { GUARD_IDLE } else { 0 }
                | if kills { KILLS } else { 0 }
                | if linked { LINKED_GUNS } else { 0 }
                | if repairs { REPAIR_RATES } else { 0 }
                | (u32::from(self.production_paused != 0) << 27)
                | (u32::from(self.has_teams()) << 28)
                | (u32::from(!self.projectiles.is_empty()) << 29)
                | (u32::from(self.tutorial_ed1()) << 30)
                | (u32::from(layered) << 31))
                .to_le_bytes(),
        );
        if self.production_paused != 0 {
            bytes.extend(self.production_paused.to_le_bytes());
        }
        if self.guard_idle != 0 {
            bytes.extend(self.guard_idle.to_le_bytes());
        }
        if let Some(teams) = &self.teams {
            teams.write(&mut bytes, self.participants);
        }
        self.write_passage(&mut bytes);
        if layered {
            bytes.extend((self.gates.len() as u32).to_le_bytes());
            for p in self.gates() {
                bytes.extend(p.x.to_le_bytes());
                bytes.extend(p.y.to_le_bytes());
            }
        }
        for unit in self.units() {
            bytes.extend(unit.id.get().to_le_bytes());
            // Bits 0..3 identify the slot, 4 tags flight and 5..6 select
            // the AA configuration. Bit 7 records a manual power cut.
            let air_tag = match unit.air.weapon {
                AirWeapon::None => 0,
                AirWeapon::Shared => 0x20,
                AirWeapon::Separate(_) => 0x40,
            };
            let power = if unit.power_off { POWER_OFF } else { 0 };
            bytes.push(unit.player.0 | air_tag | power | (u8::from(unit.flight.is_some()) << 4));
            if let Some(flight) = unit.flight {
                bytes.extend(flight.encode());
            }
            if let Some(w) = unit.air.separate() {
                bytes.extend([
                    u8::from(w.magazine.is_some()) << 2 | u8::from(w.burst_hold.is_some()) << 4,
                    unit.air.reload,
                ]);
                write_weapon(&mut bytes, w);
                if w.magazine.is_some() {
                    bytes.extend(unit.air.rounds.to_le_bytes());
                    bytes.extend(unit.air.ammo_ticks.to_le_bytes());
                }
            }
            if layered {
                bytes.push(u8::from(unit.layer == Layer::Tunnel));
            }
            bytes.extend(unit.pos.x.to_le_bytes());
            bytes.extend(unit.pos.y.to_le_bytes());
            bytes.extend(unit.hp.to_le_bytes());
            if repairs {
                bytes.extend(unit.self_repair.to_le_bytes());
            }
            if linked {
                bytes.push(unit.linked_guns);
            }
            if kills {
                bytes.extend(unit.kills.to_le_bytes());
            }
            write_combat(&mut bytes, unit.combat);
            if unit.combat.shield.is_some() {
                bytes.extend(unit.charge.to_le_bytes());
                bytes.push(unit.shield_ticks);
            }
            if unit.combat.electronics.is_some() {
                bytes.extend(unit.electronic_damage.to_le_bytes());
                bytes.extend(unit.independent_damage.to_le_bytes());
            }
            if unit.combat.max_temperature != 0 {
                bytes.extend(unit.temperature.to_le_bytes());
                bytes.push(unit.cooling);
            }
            if unit.combat.magazine().is_some() {
                bytes.extend(unit.rounds.to_le_bytes());
                bytes.extend(unit.ammo_ticks.to_le_bytes());
            }
            if unit.combat.travel != Travel::Instant {
                bytes.extend(unit.travel_progress.to_le_bytes());
            }
            if unit.combat.weapon.is_some_and(|w| w.burst_hold.is_some())
                || unit.air.separate().is_some_and(|w| w.burst_hold.is_some())
            {
                bytes.push(unit.fire_check_ticks());
                if let Some(c) = unit.check {
                    // A promotion mid-burst must not change unpaid pulses.
                    if unit.kills != 0 && c.skip > super::firing::SKIP {
                        bytes.push(c.rank);
                    }
                    if unit.air.separate().is_some() {
                        bytes.push(u8::from(c.separate));
                    }
                    bytes.extend(c.target.get().to_le_bytes());
                }
            }
            // A nonzero sale countdown prefixes the ordinary role tag.
            if unit.sell_ticks != 0 {
                bytes.push(SELLING | unit.sell_ticks);
            }
            let order = match &unit.role {
                Role::Vehicle {
                    kind,
                    reload,
                    order,
                    cargo,
                } => {
                    let tag = match kind {
                        VehicleKind::Arena => 0,
                        VehicleKind::Carrier => 5,
                        VehicleKind::Profiled if unit.belt.is_some() => 12,
                        VehicleKind::Profiled => 9,
                    };
                    bytes.extend([tag, *reload, *cargo]);
                    if tag == 12 {
                        unit.write_belt(&mut bytes);
                    }
                    *order
                }
                Role::Grid(site, reload) => {
                    bytes.push(11);
                    bytes.extend(site.footprint.raw().to_le_bytes());
                    bytes.extend([site.kind as u8, *reload, u8::from(site.parent.is_some())]);
                    if let Some(parent) = site.parent {
                        bytes.extend(parent.x.to_le_bytes());
                        bytes.extend(parent.y.to_le_bytes());
                    }
                    unit.write_belt(&mut bytes);
                    if site.kind == GridKind::EdHeavy {
                        bytes.push(unit.flank_rounds);
                    }
                    continue;
                }
                Role::Lc(site, state) => {
                    bytes.push(8);
                    bytes.extend(site.footprint.raw().to_le_bytes());
                    bytes.extend(site.kind.to_le_bytes());
                    bytes.extend([site.guns, state.reload, state.queue.queued]);
                    for word in [
                        site.generation,
                        site.demand,
                        site.panels,
                        site.loading_ticks,
                        site.sale_ticks,
                        state.mining,
                        state.selling,
                        state.queue.remaining,
                    ] {
                        bytes.extend(word.to_le_bytes());
                    }
                    if site.kind == 4 {
                        bytes.extend(site.battery_room.to_le_bytes());
                        bytes.extend(state.energy.to_le_bytes());
                        bytes.push(u8::from(state.discharging));
                    }
                    unit.write_belt(&mut bytes);
                    continue;
                }
                Role::Outpost { dormant, footprint } => {
                    bytes.push(if *dormant { 7 } else { 6 });
                    bytes.extend(footprint.raw().to_le_bytes());
                    continue;
                }
                Role::Building(kind, _) => {
                    bytes.extend([3, *kind as u8]);
                    if *kind == Building::Tower {
                        bytes.push(unit.tower_reload);
                        unit.write_belt(&mut bytes);
                    }
                    continue;
                }
                Role::Builder { order, site } => {
                    bytes.push(2);
                    match site {
                        Some((building, at, ticks, _)) => {
                            bytes.push(*building as u8 + 1);
                            bytes.extend(at.x.to_le_bytes());
                            bytes.extend(at.y.to_le_bytes());
                            bytes.extend(ticks.to_le_bytes());
                        }
                        None => bytes.push(0),
                    }
                    *order
                }
                Role::Producer(kind, q, _) => {
                    bytes.extend([
                        match kind {
                            Building::Base => 4,
                            Building::Harbor => 10,
                            _ => 1,
                        },
                        q.queued | (u8::from(q.repeat) << 6) | (u8::from(q.rally.is_some()) << 7),
                    ]);
                    bytes.extend(q.remaining.to_le_bytes());
                    if let Some(to) = q.rally {
                        bytes.extend(to.x.to_le_bytes());
                        bytes.extend(to.y.to_le_bytes());
                    }
                    continue;
                }
            };
            match order {
                Order::Idle => bytes.push(5),
                Order::Enter(to) => {
                    bytes.push(10);
                    bytes.extend(to.x.to_le_bytes());
                    bytes.extend(to.y.to_le_bytes());
                }
                Order::AttackMove(to) => {
                    bytes.push(23);
                    bytes.extend(to.x.to_le_bytes());
                    bytes.extend(to.y.to_le_bytes());
                }
                Order::Patrol { to, back } => {
                    bytes.push(24);
                    for point in [to, back] {
                        bytes.extend(point.x.to_le_bytes());
                        bytes.extend(point.y.to_le_bytes());
                    }
                }
                Order::Route(route) => {
                    let points = route.points();
                    bytes.extend([25, points.len() as u8]);
                    for point in points {
                        bytes.extend(point.x.to_le_bytes());
                        bytes.extend(point.y.to_le_bytes());
                    }
                }
                Order::Move(to) | Order::Rally(to) => {
                    bytes.push(if matches!(order, Order::Rally(_)) {
                        9
                    } else {
                        7
                    });
                    bytes.extend(to.x.to_le_bytes());
                    bytes.extend(to.y.to_le_bytes());
                }
                Order::Harvest(at) => {
                    bytes.push(0x0d);
                    bytes.extend(at.x.to_le_bytes());
                    bytes.extend(at.y.to_le_bytes());
                }
                Order::Attack(id) => {
                    bytes.push(8);
                    bytes.extend(id.get().to_le_bytes());
                }
            }
        }
        for balance in self.credits {
            bytes.extend(balance.to_le_bytes());
        }
        for delivered in self.income {
            bytes.extend(delivered.to_le_bytes());
        }
        // Optional pad plans extend an ED recipe with one more plan and order
        // counter. Keep UCS pad plans under their existing conquest tags.
        let recipe_tag = match (
            self.recipe.is_some(),
            self.factory_design.is_some(),
            self.landing.is_some(),
        ) {
            (false, false, _) => 0,
            (true, false, false) => 1,
            (true, true, false) if self.split.is_some() => SPLIT_RECIPE,
            (true, true, false) => 2,
            (false, true, _) => 3,
            (true, false, true) => 4,
            (true, true, true) => 5,
        };
        bytes.push(
            recipe_tag
                | if self.tower.is_some() { TOWER_PLAN } else { 0 }
                | (u8::from(self.factory_aa) << 6)
                | (u8::from(self.shipment.is_some()) << 7),
        );
        if let Some(ids) = self.factory_design {
            for id in ids {
                bytes.extend(id.to_le_bytes());
            }
        }
        if let Some(r) = self.recipe {
            for (_, plan) in r
                .plans(self.landing)
                .chain(self.tower.map(|p| (Building::Tower, p)))
            {
                write_combat(&mut bytes, plan.combat);
                bytes.extend(plan.price.to_le_bytes());
                bytes.extend(plan.ticks.to_le_bytes());
                bytes.extend(plan.demand.to_le_bytes());
                bytes.extend(plan.footprint.raw().to_le_bytes());
            }
            for product in [r.vehicle, r.carrier] {
                write_product(&mut bytes, product);
            }
            for n in [r.capacity, r.reach] {
                bytes.extend(n.to_le_bytes());
            }
            // Marked slots use the selected design above. All other slots
            // keep the original vehicle and share every other recipe field.
            if let Some(split) = &self.split {
                split.write(&mut bytes);
            }
        }
        bytes.push(match self.scenario {
            // A raw CampaignDeployment can be saved before its mission
            // takes ownership. Preserve its terrain policy on that path.
            Scenario::Skirmish if self.unbound_script() => 45,
            Scenario::Skirmish if self.placed_products.is_some() => 46,
            Scenario::Skirmish => 0,
            Scenario::TutorialEd => 1,
            Scenario::Passage => 37,
            Scenario::TutorialUcs => 36,
            Scenario::Salvage => 39,
            Scenario::TutorialEd3 => 40,
            Scenario::Ucs if self.scout_wave.is_some() => 13,
            Scenario::Ucs => 2,
            Scenario::Builders => 3,
            Scenario::InstalledBuilders if self.funds != 0 => 45 + self.funds,
            Scenario::InstalledBuilders => 4,
            Scenario::UcsDefense if self.shaft.is_some() => 14,
            Scenario::UcsDefense => 5,
            Scenario::UcsConquest if self.ucs10() => 33,
            Scenario::UcsConquest if self.ucs9() => 30,
            Scenario::UcsConquest if self.ucs8() => 27,
            Scenario::UcsConquest if self.ucs7_cargo() != 0 => 41,
            Scenario::UcsConquest if self.ucs7() => 24,
            Scenario::UcsConquest if self.ucs6() && self.landing.is_some() => 44,
            Scenario::UcsConquest if self.ucs6() => 19,
            Scenario::UcsConquest if self.ucs5() => 17,
            Scenario::UcsConquest if self.siege() && self.landing.is_some() => 43,
            Scenario::UcsConquest if self.siege() => 15,
            Scenario::UcsConquest if self.landing.is_some() => 42,
            Scenario::UcsConquest => 6,
            Scenario::Ed1 => 7,
            Scenario::Ed2 => 8,
            Scenario::Lc if self.lc10() => 34,
            Scenario::Lc if self.lc9() => 31,
            Scenario::Lc if self.lc8() => 28,
            Scenario::Lc if self.tutorial_lc() => 38,
            Scenario::Lc if self.lc7() => 25,
            Scenario::Lc if self.lc2() => 10,
            Scenario::Lc => 9,
            Scenario::Lc3 => 11,
            Scenario::Lc4 => 20,
            Scenario::Lc5 => 21,
            Scenario::Lc6 => 22,
            Scenario::Ed3 => 12,
            Scenario::Ed4 => 16,
            Scenario::Ed5 => 18,
            Scenario::Ed6 => 23,
            Scenario::Ed7 => 26,
            Scenario::Ed8 => 29,
            Scenario::Ed9 => 32,
            Scenario::Ed10 => 35,
        });
        if let Some(products) = &self.placed_products {
            products.write(&mut bytes);
            products.write_orders(&mut bytes);
            products.write_couriers(&mut bytes);
            // The profile is per player, but individual factories may
            // face different directions. Encode live sites in ID order.
            for u in self.units().filter(|u| u.is_factory()) {
                bytes.extend(u.footprint().raw().to_le_bytes());
            }
        }
        if let Some(t) = self.training {
            t.write(&mut bytes);
        }
        if let Some(t) = self.freight {
            t.write(&mut bytes);
        }
        if self.ed7() {
            self.write_ed7(&mut bytes);
        }
        if self.ed6() {
            self.write_ed6(&mut bytes);
        } else if self.ed8() {
            self.write_ed8(&mut bytes);
        } else if self.ed9() {
            self.write_ed9(&mut bytes);
        } else if self.ed10() {
            self.write_ed10(&mut bytes);
        }
        if self.lc10() {
            self.write_lc10(&mut bytes);
        }
        if self.lc9() {
            self.write_lc9(&mut bytes);
        }
        if self.lc8() {
            self.write_lc8(&mut bytes);
        }
        if self.has_orbit() {
            self.write_lc7(&mut bytes);
        }
        if self.lc6() {
            self.write_lc6(&mut bytes);
        }
        if self.lc5() {
            self.write_lc5(&mut bytes);
        }
        if self.lc4() {
            self.write_lc4(&mut bytes);
        }
        self.write_salvage(&mut bytes);
        if let Some(shaft) = self.shaft {
            self.write_defense_air(&mut bytes);
            bytes.extend(shaft.builder.get().to_le_bytes());
            match shaft.state {
                ShaftState::Available => bytes.push(0),
                ShaftState::Building { at, remaining } => {
                    bytes.push(1);
                    for v in [at.x, at.y, remaining] {
                        bytes.extend(v.to_le_bytes());
                    }
                }
                ShaftState::Open => bytes.push(2),
                ShaftState::Cancelled => bytes.push(3),
            }
            bytes.push(u8::from(self.quake.is_some()));
            if let Some(q) = self.quake {
                for v in [q.entry.x, q.entry.y, q.target.x, q.target.y] {
                    bytes.extend(v.to_le_bytes());
                }
                for profile in q.profiles {
                    write_combat(&mut bytes, profile);
                }
                bytes.push(q.radius);
                for gun in q.guns {
                    bytes.extend(gun.map_or(0, |g| g.id.get()).to_le_bytes());
                    if let Some(g) = gun {
                        bytes.extend([u8::from(g.pending), g.skip, u8::from(g.blast.is_some())]);
                        if let Some((p, age)) = g.blast {
                            bytes.extend(p.x.to_le_bytes());
                            bytes.extend(p.y.to_le_bytes());
                            bytes.push(age);
                        }
                    }
                }
            }
        }
        if let Some(w) = self.scout_wave {
            write_combat(&mut bytes, w.cruiser);
            for (a, b) in w.routes {
                for v in [a.x, a.y, b.x, b.y] {
                    bytes.extend(v.to_le_bytes());
                }
            }
        }
        if let Some(s) = &self.escort {
            let k = &s.kit;
            for id in k.allies {
                bytes.extend(id.get().to_le_bytes());
            }
            bytes.extend(s.initial.to_le_bytes());
            for id in [s.crew, s.convoy] {
                bytes.extend(id.map_or(0, UnitId::get).to_le_bytes());
            }
            for profile in [k.repairer, k.builder, k.truck, k.wave[0], k.wave[1]] {
                write_combat(&mut bytes, profile);
            }
            bytes.extend(k.repair_hp.to_le_bytes());
            bytes.extend(k.repair_electronics.to_le_bytes());
            bytes.extend((k.disabled.len() as u32).to_le_bytes());
            for (id, damage) in &k.disabled {
                bytes.extend(id.get().to_le_bytes());
                bytes.extend(damage.to_le_bytes());
            }
        }
        if let Some(c) = self.convoy {
            for p in c.profiles {
                write_combat(&mut bytes, p);
            }
            bytes.extend(c.first.map_or(0, UnitId::get).to_le_bytes());
            write_mount(&mut bytes, c.launcher);
        }
        if self.coalition.is_some() {
            self.write_ucs9(&mut bytes);
        }
        if self.ucs8() {
            self.write_ucs8(&mut bytes);
        }
        if self.ucs7() {
            self.write_ucs7(&mut bytes);
        }
        if let Some(r) = &self.rescue {
            for profile in r.profiles {
                write_combat(&mut bytes, profile);
            }
            for p in r.points {
                bytes.extend(p.x.to_le_bytes());
                bytes.extend(p.y.to_le_bytes());
            }
            for id in [r.initial, r.convoy, r.wave] {
                bytes.extend(id.to_le_bytes());
            }
            bytes.push(u8::from(r.transferred));
        }
        if let Some(r) = self.rebellion {
            for p in r.profiles {
                write_combat(&mut bytes, p);
            }
            bytes.extend(r.initial.to_le_bytes());
            for (first, count) in r.waves {
                bytes.extend(first.to_le_bytes());
                bytes.push(count);
            }
            for p in [r.via, r.to] {
                bytes.extend(p.x.to_le_bytes());
                bytes.extend(p.y.to_le_bytes());
            }
        }
        if let Some(d) = self.defection {
            for p in d.profiles {
                write_combat(&mut bytes, p);
            }
            d.air.write(&mut bytes);
            write_combat(&mut bytes, d.builder);
            for id in d.hq {
                bytes.extend(id.get().to_le_bytes());
            }
            bytes.extend(d.initial.to_le_bytes());
            bytes.push(u8::from(d.switched));
        }
        if let Some(start) = self.opening {
            for id in start.support {
                bytes.extend(id.to_le_bytes());
            }
            bytes.extend(start.cargo.to_le_bytes());
            bytes.push(start.carriers);
            for id in start.arrivals {
                bytes.extend(id.map_or(0, UnitId::get).to_le_bytes());
            }
            bytes.extend(start.receipt.to_le_bytes());
            for p in start.profiles {
                write_combat(&mut bytes, p);
            }
            for (id, mask) in start.sites {
                bytes.extend(id.get().to_le_bytes());
                bytes.extend(mask.raw().to_le_bytes());
            }
        }
        if let Some(profiles) = self.reinforcements {
            for combat in profiles {
                write_combat(&mut bytes, combat);
            }
        }
        if self.ucs3() {
            if let Some((first, count)) = self.ucs_sortie {
                bytes.push(count);
                bytes.extend(first.get().to_le_bytes());
            } else {
                bytes.push(0);
            }
        }
        if let Some(wing) = &self.wing {
            wing.write(&mut bytes);
        }
        if let Some(kit) = self.lc_kit {
            for profile in kit.profiles.into_iter().flatten() {
                write_combat(&mut bytes, profile);
            }
            bytes.extend(kit.initial.to_le_bytes());
            bytes.extend(kit.factories.to_le_bytes());
            bytes.extend(kit.mines.to_le_bytes());
        }
        if let Some(product) = self.defender {
            write_product(&mut bytes, product);
        }
        if let Some(k) = self.kit {
            for p in [k.plant, k.factory].into_iter().chain(self.landing) {
                write_combat(&mut bytes, p.combat);
                bytes.extend(p.price.to_le_bytes());
                bytes.extend(p.ticks.to_le_bytes());
                bytes.extend(p.demand.to_le_bytes());
                bytes.extend(p.footprint.raw().to_le_bytes());
            }
            bytes.extend(k.capacity.to_le_bytes());
            bytes.extend(k.reach.to_le_bytes());
            write_combat(&mut bytes, k.builder);
            write_product(&mut bytes, k.vehicle);
        }
        if self.conquest() || self.ed1() || self.ed2() || self.ed4() || self.ed5() {
            bytes.extend(self.constructor_id.map_or(0, UnitId::get).to_le_bytes());
        }
        if self.timed_ed_economy() {
            self.write_ed_ore(&mut bytes);
        }
        if let Some(load) = self.shipment {
            load.write(&mut bytes);
        }
        // Even eliminated players retain individual histories so a
        // destroyed unit cannot be spent a second time.
        for player in self.players().filter(|&p| self.has_account(p)) {
            let account = &self.accounts[usize::from(player.0)];
            for kind in self.order_slots() {
                bytes.extend(account.building_orders[kind as usize].to_le_bytes());
            }
            let cancelled = account.cancelled.map_or(0, |kind| kind as u8 + 1);
            if account.sold.iter().any(|&n| n != 0) {
                bytes.push(cancelled | HAS_SALES);
                for kind in self.order_slots() {
                    bytes.extend(account.sold[kind as usize].to_le_bytes());
                }
            } else {
                bytes.push(cancelled);
            }
            for ledger in account.production {
                bytes.extend(ledger.paid.to_le_bytes());
                bytes.extend(ledger.launched.to_le_bytes());
            }
        }
        bytes.extend((self.remaining.len() as u32).to_le_bytes());
        for (at, left) in &self.remaining {
            bytes.extend(at.x.to_le_bytes());
            bytes.extend(at.y.to_le_bytes());
            bytes.push(*left);
        }
        self.write_projectiles(&mut bytes);
        self.write_vision(&mut bytes);
        bytes
    }

    /// Caller checks the terrain ID before decoding. Validate every target once
    /// all units are present, including references to higher IDs.
    pub fn restore(land: Land, bytes: &[u8]) -> Result<Self, Error> {
        let mut input = Reader(bytes);
        if &input.take()? != VERSION {
            return Err(Error::UnsupportedSnapshot);
        }
        // Decode scripted placements provisionally. The scenario tag
        // follows the units and determines the final surface rules.
        let mut world = Self::for_script(land, 0);
        world.tick = u64::from_le_bytes(input.take()?);
        world.random = u32::from_le_bytes(input.take()?);
        world.last_id = u32::from_le_bytes(input.take()?);
        world.participants = u16::from_le_bytes(input.take()?);
        let tagged = u32::from_le_bytes(input.take()?);
        if tagged & (1 << 27) != 0 {
            world.production_paused = input.player_mask(world.participants)?;
        }
        if tagged & GUARD_IDLE != 0 {
            world.guard_idle = input.player_mask(world.participants)?;
        }
        if tagged & (1 << 28) != 0 {
            world.teams = Some(super::teams::Teams::read(world.participants, &mut input)?);
        }
        let layered = tagged >> 31 != 0;
        if tagged & (1 << 30) != 0 {
            world.read_passage(&mut input)?;
        }
        let repairs = tagged & REPAIR_RATES != 0;
        let linked = tagged & LINKED_GUNS != 0;
        let count = tagged & (GUARD_IDLE - 1);
        if layered {
            let n = u32::from_le_bytes(input.take()?) as usize;
            if n > world.land.points().len() {
                return Err(Error::InvalidSnapshot);
            }
            for _ in 0..n {
                let at = input.pos()?;
                if !world.standable(at)
                    || !world.standable_on(Layer::Tunnel, at)
                    || world.gates.last().is_some_and(|&p| p >= at)
                {
                    return Err(Error::InvalidSnapshot);
                }
                world.gates.insert(at);
            }
        }
        if count > world.last_id
            || count as usize > world.land.points().len() * if layered { 3 } else { 2 }
        {
            return Err(Error::InvalidSnapshot);
        }

        let mut last = 0;
        let mut water_platform = false;
        let mut eliminated = world.participants;
        let mut pending = [0u32; 16];
        for _ in 0..count {
            let unit = input.unit(tagged)?;
            let bit = unit.player.bit().map_err(|_| Error::InvalidSnapshot)?;
            if unit.id.get() <= last
                || unit.id.get() > world.last_id
                || bit & world.participants == 0
                || !unit
                    .combat
                    .valid_placed(!matches!(unit.role, Role::Vehicle { .. } | Role::Lc(..) | Role::Grid(..) | Role::Building(Building::Tower, _)))
                || !(1..=unit.max_hp()).contains(&unit.hp)
                || unit.self_repair != 0 && !unit.accepts_repair(unit.self_repair)
                || unit.linked_guns != 1 && !unit.accepts_linked_guns(unit.linked_guns)
                || !unit.valid_charge(world.tick, world.peak_temperature(unit.combat.max_temperature))
                || unit.arena_gun() && unit.combat != Combat::STOCK
                // Both mounts must be validated before checking fire timers.
                || !unit.valid_air(world.tick)
                || !unit.valid_ammo(world.tick)
                || matches!(unit.role, Role::Vehicle { reload, .. } if reload > unit.fire_delay_at(0) || world.tick == 0 && reload != 0)
                || unit.layer == Layer::Tunnel && !unit.can_enter()
            {
                return Err(Error::InvalidSnapshot);
            }
            // The scenario tag follows the units. Allow an ED naval yard
            // provisionally, then confirm the mission before accepting it.
            if !world.can_stand(&unit, unit.pos) {
                if !world.ucs7_platform(&unit) {
                    return Err(Error::InvalidSnapshot);
                }
                water_platform = true;
            }
            if let Some((queued, _)) = unit.production() {
                pending[usize::from(unit.player.0)] += u32::from(queued);
            }
            last = unit.id.get();
            eliminated &= !bit;
            world.units.insert(unit.id, unit);
        }
        let deaths = world.last_id - count;
        world.restore_economy(&mut input, pending, deaths)?;
        if tagged & KILLS != 0 {
            world.validate_kills(deaths)?;
        }
        if linked && (!world.generic_skirmish() || !world.units().any(|u| u.linked_guns > 1)) {
            return Err(Error::InvalidSnapshot);
        }
        if repairs && (!world.generic_skirmish() || !world.units().any(|u| u.self_repair != 0)) {
            return Err(Error::InvalidSnapshot);
        }
        if (world.has_teams() || world.production_paused != 0 || world.guard_idle != 0)
            && !(world.generic_skirmish() || world.builder_skirmish())
            || layered != world.tunnels_enabled()
            || layered
                && (!matches!(world.scenario, Scenario::Skirmish | Scenario::Ucs)
                    && world.shaft.is_none()
                    && !world.tutorial_ed1()
                    && !world.siege()
                    && !world.lc8()
                    && !world.lc10()
                    && !world.ucs5()
                    || world.recipe.is_some())
        {
            return Err(Error::InvalidSnapshot);
        }
        if tagged & (1 << 29) != 0 {
            world.read_projectiles(&mut input)?;
        }
        world.validate_factory_vehicles()?;
        world.read_vision(&mut input.0)?;
        // The neutral convoy, vanguard or radar truck can change hands without a death.
        if world.rescue.as_ref().is_some_and(|r| r.transferred) || world.ucs8_transferred() {
            eliminated &= !Player(3).bit()?;
        }
        if world.ed7() {
            eliminated &= world.ed7_deployed();
        }
        if world.lc7() && !world.lc7_landed() {
            eliminated &= !Player(1).bit()?;
        }
        if world.lc6_released() || world.ed9_captured() {
            eliminated &= !Player(2).bit()?;
        }
        if water_platform && !world.ucs7() && !world.tutorial_lc()
            || !input.0.is_empty()
            || world.spare_ids().is_none()
            || eliminated.count_ones() > deaths
            || (deaths != 0
                && (world.tick == 0
                    || world.participants.count_ones() < 2
                        && !world.passage_aboard()
                        && !world.tutorial_ed3()))
        {
            return Err(Error::InvalidSnapshot);
        }
        world.validate_defense_air()?;
        if world.scenario == Scenario::Ucs {
            world.validate_air_roster(world.last_id)?;
        }
        // The sole constructor finishes sites in ID order. Missing
        // buildings can only push the earliest possible finish later.
        let mut built = [0u64; 16];
        for unit in world.units() {
            let earliest = &mut built[usize::from(unit.player.0)];
            if world.tower.is_some()
                && let Some(kind) = unit.building()
            {
                *earliest += u64::from(
                    world
                        .construction_ticks(kind)
                        .ok_or(Error::InvalidSnapshot)?,
                );
            }
            if matches!(&unit.role, Role::Producer(_, q, _) if (q.repeat && !world.skirmish_producer(unit.id)) || q.rally.is_some_and(|p| !world.valid_rally(unit, p)))
                || !world.valid_placed_belt(unit)
                || unit.power_off && !world.can_switch_power(unit.id)
                || unit.sell_ticks != 0 && world.sale_price(unit.id).is_none()
                || unit.sell_ticks != 0
                    && matches!(&unit.role, Role::Producer(_, q, _) if q.queued != 0 || q.repeat)
                // Only the scenario tag tells us whether a dry slope
                // changes the upper bound on accumulated travel ticks.
                || !unit.valid_travel(&world)
                || !unit.valid_electronics(world.tick)
                || !unit.valid_temperature(&world)
                || unit.electronic_damage != 0 && world.quake_gun(unit.id)
                || !world.valid_fire_check(unit, *earliest)
                || !world.valid_flight(unit)
                || unit.air.weapon != AirWeapon::None
                    && unit.building() != Some(Building::Tower)
                    && !world.ucs7()
                    && world.scenario != Scenario::Ucs
                    && !world.ucs8()
                    && world.coalition.is_none()
                    && !world.ucs3()
                    && !world.siege()
                    && !world.generic_skirmish()
                    && !world.lc7()
                    && world.defense_air.is_none()
                    && !world.ed2()
                    && !world.ed3()
                    && !world.ed4()
                    && !world.ed5()
                    && !world.ed6()
                    && !world.ed7()
                    && !world.ed8()
                    && !world.ed10()
                    && !world.lc8()
                    && !world.lc10()
                    && !world.lc1()
                    && !world.lc2()
                    && !world.lc3()
                    && !world.lc4()
                    && !world.lc5()
                    && !world.lc6()
                    && !world.lc9()
                || unit.is_ship()
                    && (world.scenario != Scenario::Skirmish
                        && !world.ucs7()
                        && !((world.tutorial_lc() || world.lc10()) && unit.player == Player(0))
                        || !matches!(
                            unit.role,
                            Role::Vehicle {
                                kind: VehicleKind::Profiled,
                                cargo: 0,
                                ..
                            }
                        ))
            {
                return Err(Error::InvalidSnapshot);
            }
            world
                .validate_order(unit, unit.order())
                .map_err(|_| Error::InvalidSnapshot)?;
        }
        Ok(world)
    }

    fn validate_kills(&self, deaths: u32) -> Result<(), Error> {
        if !(self.generic_skirmish() || self.builder_skirmish()) {
            return Err(Error::InvalidSnapshot);
        }
        let mut total = 0_u64;
        for unit in self.units().filter(|u| u.kills != 0) {
            let kills = u64::from(unit.kills);
            // The first possible shot counts, even on the current tick.
            if !unit.can_earn_kills()
                || self.tick < self.first_vehicle_fire_tick(unit) + (kills - 1)
            {
                return Err(Error::InvalidSnapshot);
            }
            total += kills;
        }
        // Dead shooters no longer carry their kills. A present column must
        // still record at least one kill among the survivors.
        if total == 0 || total > u64::from(deaths) {
            return Err(Error::InvalidSnapshot);
        }
        Ok(())
    }

    fn restore_economy(
        &mut self,
        input: &mut Reader<'_>,
        pending: [u32; 16],
        deaths: u32,
    ) -> Result<(), Error> {
        for value in self.credits.iter_mut().chain(&mut self.income) {
            *value = u32::from_le_bytes(input.take()?);
        }
        let [flags] = input.take()?;
        self.factory_aa = flags & 0x40 != 0;
        let tag = flags & 0x1f;
        let tower = flags & TOWER_PLAN != 0;
        if tag == SPLIT_RECIPE && flags & !TOWER_PLAN != tag
            || tower && !matches!(tag, 1 | 2 | SPLIT_RECIPE)
        {
            return Err(Error::InvalidSnapshot);
        }
        if matches!(tag, 2 | 3 | 5 | SPLIT_RECIPE) {
            self.factory_design = Some([
                u32::from_le_bytes(input.take()?),
                u32::from_le_bytes(input.take()?),
            ]);
        }
        match tag {
            0 | 3 => (),
            1 | 2 | 4 | 5 | SPLIT_RECIPE => {
                let buildings = [
                    input.plan()?,
                    input.plan()?,
                    input.plan()?,
                    input.plan()?,
                    input.plan()?,
                ];
                if matches!(tag, 4 | 5) {
                    self.landing = Some(input.plan()?);
                }
                if tower {
                    let plan = input.plan()?;
                    if !plan.valid_tower() {
                        return Err(Error::InvalidSnapshot);
                    }
                    self.tower = Some(plan);
                }
                let recipe = Recipe {
                    buildings,
                    vehicle: input.product()?,
                    carrier: input.product()?,
                    capacity: u16::from_le_bytes(input.take()?),
                    reach: u16::from_le_bytes(input.take()?),
                };
                if !recipe.valid() {
                    return Err(Error::InvalidSnapshot);
                }
                if tag == SPLIT_RECIPE {
                    self.split = Some(Box::new(Split::read(input, recipe, self)?));
                }
                self.recipe = Some(recipe);
            }
            _ => return Err(Error::InvalidSnapshot),
        }
        let scenario = input.take()?;
        if (tag == SPLIT_RECIPE || tower) && scenario != [4] {
            return Err(Error::InvalidSnapshot);
        }
        self.scenario = match scenario {
            [46] if flags == 0 => {
                let products = super::PlacedProducts::read(input, self)?;
                for unit in self.units.values_mut() {
                    if let Role::Producer(Building::Factory, _, shape) = &mut unit.role {
                        *shape = Footprint::decode(u32::from_le_bytes(input.take()?))
                            .map_err(|_| Error::InvalidSnapshot)?;
                    }
                }
                self.placed_products = Some(Box::new(products));
                Scenario::Skirmish
            }
            [45] if self.recipe.is_none() => Scenario::Skirmish,
            [0] if self.recipe.is_none() || self.participants == 3 => Scenario::Skirmish,
            [39] if self.participants == 7 && self.recipe.is_none() => {
                self.read_salvage(input)?;
                Scenario::Salvage
            }
            [37] if self.participants == 2 && self.recipe.is_none() && self.tutorial_ed1() => {
                Scenario::Passage
            }
            [1] if self.participants == 3 => Scenario::TutorialEd,
            [36] if self.participants == 3 && self.recipe.is_some() => {
                self.training = Some(super::tutorial_ucs::Training::read(input)?);
                self.wing = Some(super::air_roster::Wing::read(input)?);
                Scenario::TutorialUcs
            }
            [40] if self.participants == 2 && self.recipe.is_none() => {
                self.freight = Some(super::tutorial_ed3::Freight::read(input)?);
                Scenario::TutorialEd3
            }
            [tag @ (2 | 13)] if self.participants == 3 && self.recipe.is_none() => {
                if tag == 13 {
                    let cruiser = input.combat()?;
                    let routes = [(input.pos()?, input.pos()?), (input.pos()?, input.pos()?)];
                    self.setup_scout_wave(cruiser, routes)
                        .map_err(|_| Error::InvalidSnapshot)?;
                }
                self.wing = Some(super::air_roster::Wing::read(input)?);
                Scenario::Ucs
            }
            [12] if self.participants == 3 && self.recipe.is_none() => {
                self.escort = Some(input.escort(self.units.len())?);
                self.wing = Some(super::air_roster::Wing::read(input)?);
                Scenario::Ed3
            }
            [26] if self.participants == 7 && self.recipe.is_some() => {
                self.read_ed7(input)?;
                Scenario::Ed7
            }
            [35] if self.participants == 3 && self.recipe.is_some() => {
                self.read_ed10(input)?;
                Scenario::Ed10
            }
            [32] if self.participants == 7 && self.recipe.is_some() => {
                self.read_ed9(input)?;
                Scenario::Ed9
            }
            [29] if self.participants == 7 && self.recipe.is_some() => {
                self.read_ed8(input)?;
                Scenario::Ed8
            }
            [23] if self.participants == 7 && self.recipe.is_some() => {
                self.read_ed6(input)?;
                self.wing = Some(super::air_roster::Wing::read(input)?);
                Scenario::Ed6
            }
            [tag @ (25 | 38)]
                if self.participants == if tag == 38 { 3 } else { 7 } && self.recipe.is_none() =>
            {
                self.read_lc7(tag == 38, input)?;
                self.defender = Some(input.product()?);
                Scenario::Lc
            }
            [22] if self.participants == 7 && self.recipe.is_none() => {
                self.read_lc6(input)?;
                Scenario::Lc6
            }
            [21] if self.participants == 7 && self.recipe.is_none() => {
                self.read_lc5(input)?;
                Scenario::Lc5
            }
            [20] if self.participants == 7 && self.recipe.is_none() => {
                self.read_lc4(input)?;
                Scenario::Lc4
            }
            [11] if self.participants == 3 && self.recipe.is_none() => {
                self.wing = Some(super::air_roster::Wing::read(input)?);
                Scenario::Lc3
            }
            [tag @ (9 | 10 | 28 | 31 | 34)] if self.participants == 3 && self.recipe.is_none() => {
                if tag == 34 {
                    self.read_lc10(input)?;
                }
                if tag == 31 {
                    self.read_lc9(input)?;
                }
                if tag == 28 {
                    self.read_lc8(input)?;
                }
                if tag == 10 {
                    self.wing = Some(super::air_roster::Wing::read(input)?);
                }
                self.lc_kit = Some(super::lc::LcKit {
                    profiles: if tag == 9 {
                        Some([
                            input.combat()?,
                            input.combat()?,
                            input.combat()?,
                            input.combat()?,
                            input.combat()?,
                            input.combat()?,
                        ])
                    } else {
                        None
                    },
                    initial: u32::from_le_bytes(input.take()?),
                    factories: u16::from_le_bytes(input.take()?),
                    mines: u16::from_le_bytes(input.take()?),
                });
                self.defender = Some(input.product()?);
                Scenario::Lc
            }
            [18] if self.participants == 7 && self.recipe.is_some() => {
                self.defection = Some(super::ed5::Defection {
                    profiles: [
                        input.combat()?,
                        input.combat()?,
                        input.combat()?,
                        input.combat()?,
                    ],
                    air: super::ed5::AirRoster::read(input)?,
                    builder: input.combat()?,
                    hq: [input.id()?, input.id()?],
                    initial: u32::from_le_bytes(input.take()?),
                    switched: input.flag()?,
                    losses: (false, false),
                });
                self.constructor_id = UnitId::new(u32::from_le_bytes(input.take()?));
                Scenario::Ed5
            }
            [16] if self.participants == 3 && self.recipe.is_some() => {
                let mut support = [0; 9];
                for id in &mut support {
                    *id = u32::from_le_bytes(input.take()?);
                }
                let cargo = u16::from_le_bytes(input.take()?);
                let [carriers] = input.take()?;
                let mut arrivals = [None; 2];
                for id in &mut arrivals {
                    *id = UnitId::new(u32::from_le_bytes(input.take()?));
                }
                let receipt = u64::from_le_bytes(input.take()?);
                let profiles = [input.combat()?, input.combat()?];
                let mut site = || -> Result<_, Error> {
                    Ok((
                        input.id()?,
                        Footprint::decode(u32::from_le_bytes(input.take()?))
                            .map_err(|_| Error::InvalidSnapshot)?,
                    ))
                };
                self.opening = Some(super::ed4::Opening {
                    support,
                    cargo,
                    carriers,
                    arrivals,
                    receipt,
                    profiles,
                    sites: [site()?, site()?, site()?, site()?],
                });
                self.constructor_id = Some(input.id()?);
                Scenario::Ed4
            }
            [tag @ (7 | 8)] if self.participants == 3 && self.recipe.is_some() => {
                let profiles = [input.combat()?, input.combat()?, input.combat()?];
                let valid = if tag == 7 {
                    Self::ed1_profiles(profiles)
                } else {
                    Self::ed2_profiles(profiles)
                };
                if !valid {
                    return Err(Error::InvalidSnapshot);
                }
                self.reinforcements = Some(profiles);
                self.constructor_id = UnitId::new(u32::from_le_bytes(input.take()?));
                if tag == 7 {
                    Scenario::Ed1
                } else {
                    Scenario::Ed2
                }
            }
            [tag @ (6 | 15 | 17 | 19 | 24 | 27 | 30 | 33 | 41..=44)]
                if matches!(
                    (tag, self.participants),
                    (6 | 15 | 42 | 43, 3)
                        | (17 | 24 | 30 | 41, 7)
                        | (33, 15)
                        | (19 | 27 | 44, 7 | 15)
                ) && self.recipe.is_none() =>
            {
                if matches!(tag, 30 | 33) {
                    self.read_ucs9(input, tag == 33)?;
                } else if tag == 27 {
                    self.read_ucs8(input)?;
                    self.wing = Some(super::air_roster::Wing::read(input)?);
                } else if matches!(tag, 24 | 41) {
                    self.read_ucs7(input, tag == 41)?;
                    self.wing = Some(super::air_roster::Wing::read(input)?);
                } else if matches!(tag, 19 | 44) {
                    let profiles = [
                        input.combat()?,
                        input.combat()?,
                        input.combat()?,
                        input.combat()?,
                    ];
                    let mut points = [Pos { x: 0, y: 0 }; 50];
                    for p in &mut points {
                        *p = input.pos()?;
                    }
                    self.rescue = Some(super::ucs6::Rescue {
                        profiles,
                        points,
                        initial: u32::from_le_bytes(input.take()?),
                        convoy: u32::from_le_bytes(input.take()?),
                        wave: u32::from_le_bytes(input.take()?),
                        transferred: input.flag()?,
                        losses: (false, false),
                    });
                } else if tag == 17 {
                    self.rebellion = Some(super::ucs5::Rebellion {
                        profiles: [
                            input.combat()?,
                            input.combat()?,
                            input.combat()?,
                            input.combat()?,
                        ],
                        initial: u32::from_le_bytes(input.take()?),
                        waves: [
                            (u32::from_le_bytes(input.take()?), input.take::<1>()?[0]),
                            (u32::from_le_bytes(input.take()?), input.take::<1>()?[0]),
                        ],
                        via: input.pos()?,
                        to: input.pos()?,
                    });
                } else if matches!(tag, 15 | 43) {
                    self.convoy = Some(super::siege::Convoy {
                        profiles: [input.combat()?, input.combat()?],
                        first: UnitId::new(u32::from_le_bytes(input.take()?)),
                        launcher: input.mount()?,
                    });
                    self.wing = Some(super::air_roster::Wing::read(input)?);
                } else {
                    let profiles = [input.combat()?, input.combat()?, input.combat()?];
                    if !profiles.iter().all(|p| p.valid(false)) {
                        return Err(Error::InvalidSnapshot);
                    }
                    self.reinforcements = Some(profiles);
                    let [count] = input.take()?;
                    if count != 0 {
                        self.ucs_sortie = Some((input.id()?, count));
                    }
                    self.wing = Some(super::air_roster::Wing::read(input)?);
                }
                let plant = input.plan()?;
                let factory = input.plan()?;
                if matches!(tag, 42..=44) {
                    self.landing = Some(input.plan()?);
                }
                let kit = super::ConquestKit {
                    plant,
                    factory,
                    capacity: u16::from_le_bytes(input.take()?),
                    reach: u16::from_le_bytes(input.take()?),
                    builder: input.combat()?,
                    vehicle: input.product()?,
                };
                if !kit.valid() {
                    return Err(Error::InvalidSnapshot);
                }
                self.constructor_id = UnitId::new(u32::from_le_bytes(input.take()?));
                self.kit = Some(kit);
                Scenario::UcsConquest
            }
            [tag @ (5 | 14)] if self.participants == 3 && self.recipe.is_none() => {
                if tag == 14 {
                    self.read_defense_air(input)?;
                    self.shaft = Some(input.shaft()?);
                    if input.flag()? {
                        self.quake = Some(input.quake()?);
                    }
                }
                let profiles = [input.combat()?, input.combat()?, input.combat()?];
                if !profiles.iter().all(|p| p.valid(false))
                    || self
                        .units()
                        .any(|u| u.player == Player(0) && u.is_factory())
                    || self.income[0] != 0
                {
                    return Err(Error::InvalidSnapshot);
                }
                let defender = input.product()?;
                if !defender.combat.valid(false) || defender.price == 0 || defender.ticks == 0 {
                    return Err(Error::InvalidSnapshot);
                }
                self.defender = Some(defender);
                self.reinforcements = Some(profiles);
                Scenario::UcsDefense
            }
            [tag @ (3 | 4 | 46..=50)] if self.recipe.is_some() => {
                let scenario = if tag == 3 {
                    Scenario::Builders
                } else {
                    self.funds = tag.saturating_sub(45);
                    Scenario::InstalledBuilders
                };
                if !scenario.accepts_builders(self.participants) {
                    return Err(Error::InvalidSnapshot);
                }
                scenario
            }
            _ => return Err(Error::InvalidSnapshot),
        };
        self.script_placement = scenario == [45];
        // Recheck before validating footprints, orders and resource sites.
        if self.land.has_relief()
            && self.enforces_relief()
            && (self.gates.iter().any(|&p| !self.standable(p))
                || self.units().any(|u| !self.can_stand(u, u.pos)))
        {
            return Err(Error::InvalidSnapshot);
        }
        if matches!(tag, 4 | 5) && !self.supports_ed_pad() {
            return Err(Error::InvalidSnapshot);
        }
        // Mission-only plans must be enabled before restoring footprints.
        if self.units().any(|u| {
            (u.building() == Some(Building::Tower)
                || u.construction()
                    .is_some_and(|(k, _, _)| k == Building::Tower))
                && self.tower.is_none()
                && !self.placed_tower(u)
                || (u.is_harbor()
                    || u.construction()
                        .is_some_and(|(k, _, _)| k == Building::Harbor))
                    && (!self.ucs7() || u.player != Player(1))
                || (u.building() == Some(Building::LandingZone)
                    || u.construction()
                        .is_some_and(|(k, _, _)| k == Building::LandingZone))
                    && (self.landing.is_none() || u.player != Player(1))
        }) {
            return Err(Error::InvalidSnapshot);
        }
        if self.timed_ed_economy() {
            self.read_ed_ore(input)?;
        }
        if flags & 0x80 != 0 {
            self.shipment = Some(super::relay::Shipment::read(input)?);
        }
        self.validate_factory_design()?;
        let allow_sales = self.builder_skirmish();
        for slot in 0..self.accounts.len() {
            if !self.has_account(Player(slot as u8)) {
                continue;
            }
            let slots = self.order_slots();
            let account = &mut self.accounts[slot];
            for kind in slots.clone() {
                account.building_orders[kind as usize] = u32::from_le_bytes(input.take()?);
            }
            let [status] = input.take()?;
            account.cancelled = match status & !HAS_SALES {
                0 => None,
                tag if slots.clone().any(|k| k as u8 + 1 == tag) => {
                    Some(Reader::building(tag - 1)?)
                }
                _ => return Err(Error::InvalidSnapshot),
            };
            if status & HAS_SALES != 0 {
                if !allow_sales {
                    return Err(Error::InvalidSnapshot);
                }
                for kind in slots {
                    account.sold[kind as usize] = u32::from_le_bytes(input.take()?);
                }
                if account.sold.iter().all(|&n| n == 0) {
                    return Err(Error::InvalidSnapshot);
                }
            }
            for ledger in &mut account.production {
                ledger.paid = u32::from_le_bytes(input.take()?);
                ledger.launched = u32::from_le_bytes(input.take()?);
            }
        }
        self.validate_passage()?;
        self.validate_shaft()?;
        if !self.valid_quake() {
            return Err(Error::InvalidSnapshot);
        }
        self.restore_sites()?;
        self.validate_placed_products()?;
        self.validate_construction(deaths)?;
        self.validate_shipment()?;
        let count = u32::from_le_bytes(input.take()?) as usize;
        if self.tutorial_ed3() || self.lc_outposts() || self.ed3() {
            return if count == 0 {
                Ok(())
            } else {
                Err(Error::InvalidSnapshot)
            };
        }
        if count > self.land.points().len()
            || (count != 0
                && (self.tick == 0
                    || self.conquest()
                        && !self.siege()
                        && !self.ucs5()
                        && !self.ucs6()
                        && !self.ucs7()
                        && !self.ucs8()
                        && self.coalition.is_none()))
        {
            return Err(Error::InvalidSnapshot);
        }
        // The ED campaign accounts in full or partial loads. Other scenarios pay per ore unit.
        let per_load = self.ed_campaign() || self.lc();
        let capacity = self.cargo_capacity();
        let mut extracted = 0u32;
        let mut loads = [0u32; CARGO_CAPACITY as usize + 1];
        for _ in 0..count {
            let at = input.pos()?;
            let [left] = input.take()?;
            let original = self
                .land
                .point(at.x, at.y)
                .ok_or(Error::InvalidSnapshot)?
                .resources;
            if left >= original
                || !self.lc() && !self.timed_ed_economy() && !self.standable(at)
                || self
                    .remaining
                    .last_key_value()
                    .is_some_and(|(&prev, _)| at <= prev)
            {
                return Err(Error::InvalidSnapshot);
            }
            // Extraction always fills a load unless it empties the deposit.
            let removed = original - left;
            let partial = removed % capacity;
            if partial != 0 {
                if left != 0 {
                    return Err(Error::InvalidSnapshot);
                }
                loads[usize::from(partial)] += 1;
            }
            loads[usize::from(capacity)] += u32::from(removed / capacity);
            extracted += u32::from(if per_load {
                removed.div_ceil(capacity)
            } else {
                removed
            });
            self.remaining.insert(at, left);
        }
        if self.lc() {
            return self.validate_lc_income(extracted);
        }
        // Ore leaves the map exactly once. Any cargo missing from the living
        // fleet and the players' accounts must have gone down with a vehicle.
        let mut unaccounted = extracted;
        for mine in self.ed_mines.values() {
            if mine.ore != 0 {
                let stock = &mut loads[usize::from(mine.ore)];
                *stock = stock.checked_sub(1).ok_or(Error::InvalidSnapshot)?;
                unaccounted -= 1;
            }
        }
        let mut receivers = [false; 16];
        let mut vehicles = [false; 16];
        let mut carrying = [false; 16];
        for unit in self.units() {
            let slot = usize::from(unit.player.0);
            if self.recipe_for(unit.player).is_some() {
                receivers[slot] |= unit.building() == Some(Building::Refinery);
                vehicles[slot] |= unit.is_carrier();
            } else {
                receivers[slot] |= unit.is_factory() && !self.is_airfield(unit.id);
                vehicles[slot] |= matches!(unit.role, Role::Vehicle { .. });
            }
            if unit.cargo() != 0 {
                let count = &mut loads[usize::from(unit.cargo())];
                *count = count.checked_sub(1).ok_or(Error::InvalidSnapshot)?;
                carrying[slot] = true;
                unaccounted -= if per_load { 1 } else { u32::from(unit.cargo()) };
            }
        }
        let mut placed_spend = [0u32; 16];
        for (slot, queued) in pending.into_iter().enumerate() {
            let income = self.income[slot];
            let delivered = if self.timed_ed_economy() && slot == 1 {
                self.ed_delivered(0)?
            } else if per_load {
                if !income.is_multiple_of(super::economy::SALE)
                    || (slot == 0
                        || (self.ed5()
                            || self.ed6()
                            || self.ed7()
                            || self.ed8()
                            || self.ed9()
                            || self.ed10())
                            && slot != 1)
                        && income != 0
                {
                    return Err(Error::InvalidSnapshot);
                }
                income / super::economy::SALE
            } else {
                income
            };
            unaccounted = unaccounted
                .checked_sub(delivered)
                .ok_or(Error::InvalidSnapshot)?;
            let active = self.participants & (1 << slot) != 0;
            // Delivery takes a later tick than loading. Either party may
            // have been destroyed after accessing the ore.
            if delivered != 0 && (!active || self.tick < 2)
                || deaths == 0
                    && (delivered != 0 || carrying[slot])
                    && !(vehicles[slot] && receivers[slot])
            {
                return Err(Error::InvalidSnapshot);
            }
            let available = if active {
                self.starting_credits(slot)
                    .checked_add(income)
                    .and_then(|n| {
                        n.checked_add_signed(self.teams.as_ref().map_or(0, |t| t.net(slot)))
                    })
                    .ok_or(Error::InvalidSnapshot)?
            } else {
                0
            };
            let spent = available
                .checked_sub(self.credits[slot])
                .ok_or(Error::InvalidSnapshot)?;
            let player = Player(slot as u8);
            if self.conquest() || self.tutorial_ed1() {
                continue;
            }
            if self.placed_products.is_some() {
                if self.placed_product(player).is_some() {
                    placed_spend[slot] = spent;
                } else if spent != 0 || queued != 0 || income != 0 || carrying[slot] {
                    return Err(Error::InvalidSnapshot);
                }
            } else if let Some(r) = self.recipe_for(player) {
                let account = &self.accounts[slot];
                if !self.ed6()
                    && !self.ed7()
                    && !self.ed10()
                    && !self.ed8()
                    && (delivered != 0 || carrying[slot])
                    && (account.production[1].launched == 0 && self.imported_carriers() == 0
                        || !self.tutorial_ucs()
                            && self.completed_buildings(player, Building::Mine) == Some(0)
                        || self.completed_buildings(player, Building::Refinery) == Some(0))
                {
                    return Err(Error::InvalidSnapshot);
                }
                let plans = || {
                    r.plans(self.landing)
                        .chain(self.tower.map(|p| (Building::Tower, p)))
                };
                let buildings =
                    plans().map(|(kind, p)| (account.building_orders[kind as usize], p.price));
                let products = self
                    .factory_ledgers(player, r)?
                    .into_iter()
                    .map(|(product, ledger)| (ledger.paid, product.price))
                    .chain([
                        (account.production[1].paid, r.carrier.price),
                        (self.courier_ledger().paid, super::supply::COURIER_PRICE),
                    ]);
                // Orders record the full price. Each sale refunded half of
                // one building's price, rounded down before multiplication.
                let mut balance = u64::from(spent);
                for (kind, plan) in plans() {
                    let sold = account.sold[kind as usize];
                    balance = balance
                        .checked_add(u64::from(sold) * u64::from(plan.price / 2))
                        .ok_or(Error::InvalidSnapshot)?;
                }
                for (count, price) in buildings.chain(products) {
                    balance = balance
                        .checked_sub(u64::from(count) * u64::from(price))
                        .ok_or(Error::InvalidSnapshot)?;
                }
                if balance != 0 {
                    return Err(Error::InvalidSnapshot);
                }
            } else {
                let spent =
                    if slot == 1 && self.shaft.is_some_and(|s| s.state != ShaftState::Available) {
                        spent
                            .checked_sub(Self::SHAFT_PRICE)
                            .ok_or(Error::InvalidSnapshot)?
                    } else {
                        spent
                    };
                let price = self.defender.map_or(super::VEHICLE_COST, |p| p.price);
                if (self.ed5()
                    || self.ed6()
                    || self.ed7()
                    || self.ed8()
                    || self.ed9()
                    || self.ed10()
                    || (self.is_defense() || per_load) && slot == 0)
                    && spent != 0
                    || !spent.is_multiple_of(price)
                    || spent / price < queued
                {
                    return Err(Error::InvalidSnapshot);
                }
                if slot == 1 && self.is_defense() && self.factory_design.is_some() {
                    self.validate_defender_production(spent / price - queued, deaths)?;
                }
            }
        }
        if let Some(products) = &self.placed_products {
            products.validate_orders(self, placed_spend)?;
        }
        // In a builder match only lost carriers could have taken ore
        // with them. Deaths of builders or structures cannot explain it.
        let possible_losses = if self.builder_skirmish() || per_load {
            let launched: u64 = self
                .accounts
                .iter()
                .map(|a| u64::from(a.production[1].launched))
                .sum();
            // Include cross-level and preplaced vehicles, even after death.
            (launched + u64::from(self.imported_carriers()) + self.ed_initial_carriers())
                .checked_sub(self.units().filter(|u| u.is_carrier()).count() as u64)
                .ok_or(Error::InvalidSnapshot)?
        } else {
            u64::from(deaths)
        };
        if self.timed_ed_economy() {
            unaccounted = unaccounted
                .checked_sub(self.ed_losses.mined)
                .ok_or(Error::InvalidSnapshot)?;
        }
        if u64::from(unaccounted)
            > possible_losses
                * if per_load {
                    1
                } else {
                    u64::from(CARGO_CAPACITY)
                }
        {
            return Err(Error::InvalidSnapshot);
        }
        Ok(())
    }
}

pub(super) struct Reader<'a>(&'a [u8]);

impl Reader<'_> {
    pub(super) fn take<const N: usize>(&mut self) -> Result<[u8; N], Error> {
        let (bytes, rest) = self.0.split_first_chunk().ok_or(Error::InvalidSnapshot)?;
        self.0 = rest;
        Ok(*bytes)
    }

    pub(super) fn flag(&mut self) -> Result<bool, Error> {
        match self.take()? {
            [0] => Ok(false),
            [1] => Ok(true),
            _ => Err(Error::InvalidSnapshot),
        }
    }

    // Eliminated players retain their settings. Empty masks must be omitted.
    fn player_mask(&mut self, participants: u16) -> Result<u16, Error> {
        let mask = u16::from_le_bytes(self.take()?);
        if mask == 0 || mask & !participants != 0 {
            return Err(Error::InvalidSnapshot);
        }
        Ok(mask)
    }

    fn shaft(&mut self) -> Result<Shaft, Error> {
        let builder = self.id()?;
        let state = match self.take()? {
            [0] => ShaftState::Available,
            [1] => ShaftState::Building {
                at: self.pos()?,
                remaining: u16::from_le_bytes(self.take()?),
            },
            [2] => ShaftState::Open,
            [3] => ShaftState::Cancelled,
            _ => return Err(Error::InvalidSnapshot),
        };
        Ok(Shaft { builder, state })
    }

    fn quake(&mut self) -> Result<Quake, Error> {
        let mut q = Quake::new(self.pos()?, self.pos()?, [self.combat()?, self.combat()?]);
        [q.radius] = self.take()?;
        for slot in &mut q.guns {
            if let Some(id) = UnitId::new(u32::from_le_bytes(self.take()?)) {
                let pending = self.flag()?;
                let [skip] = self.take()?;
                let blast = if self.flag()? {
                    Some((self.pos()?, self.take::<1>()?[0]))
                } else {
                    None
                };
                *slot = Some(Gun {
                    id,
                    pending,
                    skip,
                    blast,
                });
            }
        }
        Ok(q)
    }

    fn escort(&mut self, count: usize) -> Result<super::ed3::Escort, Error> {
        let allies = [self.id()?, self.id()?, self.id()?];
        let initial = u32::from_le_bytes(self.take()?);
        let crew = UnitId::new(u32::from_le_bytes(self.take()?));
        let convoy = UnitId::new(u32::from_le_bytes(self.take()?));
        let mut kit = super::Ed3Kit {
            allies,
            repairer: self.combat()?,
            builder: self.combat()?,
            truck: self.combat()?,
            wave: [self.combat()?, self.combat()?],
            repair_hp: u16::from_le_bytes(self.take()?),
            repair_electronics: u16::from_le_bytes(self.take()?),
            disabled: Default::default(),
        };
        let n = u32::from_le_bytes(self.take()?) as usize;
        if n > count {
            return Err(Error::InvalidSnapshot);
        }
        let mut previous = 0;
        for _ in 0..n {
            let id = self.id()?;
            if id.get() <= previous {
                return Err(Error::InvalidSnapshot);
            }
            previous = id.get();
            kit.disabled.insert(id, u16::from_le_bytes(self.take()?));
        }
        Ok(super::ed3::Escort {
            kit,
            initial,
            crew,
            convoy,
        })
    }

    pub(super) fn id(&mut self) -> Result<UnitId, Error> {
        UnitId::new(u32::from_le_bytes(self.take()?)).ok_or(Error::InvalidSnapshot)
    }

    pub(super) fn pos(&mut self) -> Result<Pos, Error> {
        Ok(Pos {
            x: u16::from_le_bytes(self.take()?),
            y: u16::from_le_bytes(self.take()?),
        })
    }

    pub(super) fn product(&mut self) -> Result<Product, Error> {
        Ok(Product {
            combat: self.combat()?,
            price: u32::from_le_bytes(self.take()?),
            ticks: u16::from_le_bytes(self.take()?),
        })
    }

    pub(super) fn plan(&mut self) -> Result<Plan, Error> {
        Ok(Plan {
            combat: self.combat()?,
            price: u32::from_le_bytes(self.take()?),
            ticks: u16::from_le_bytes(self.take()?),
            demand: u16::from_le_bytes(self.take()?),
            footprint: Footprint::decode(u32::from_le_bytes(self.take()?))
                .map_err(|_| Error::InvalidSnapshot)?,
        })
    }

    fn building(tag: u8) -> Result<Building, Error> {
        Building::WITH_PAD
            .get(usize::from(tag))
            .copied()
            .ok_or(Error::InvalidSnapshot)
    }

    pub(super) fn mount(&mut self) -> Result<Weapon, Error> {
        let [flags] = self.take()?;
        if flags & !(4 | 16) != 0 {
            return Err(Error::InvalidSnapshot);
        }
        self.weapon(flags)
    }

    pub(super) fn weapon(&mut self, flags: u8) -> Result<Weapon, Error> {
        let rounds = u16::from_le_bytes(self.take()?);
        let damage = u16::from_le_bytes(self.take()?);
        let range = super::WeaponRange::decode(u16::from_le_bytes(self.take()?))
            .ok_or(Error::InvalidSnapshot)?;
        let [delay, effects] = self.take()?;
        let weapon = Weapon {
            rounds,
            damage,
            range,
            delay,
            harm: effects & HARM,
            effect: match effects & !HARM {
                0 => Effect::Direct,
                TRACED => Effect::Traced,
                ELECTRIC_BEAM => Effect::Beam(Beam::Electric),
                THERMAL_BEAM => Effect::Beam(Beam::Thermal),
                ION => Effect::Ion(IonSpeed::Updated),
                ORIGINAL_ION => Effect::Ion(IonSpeed::Original),
                PLASMA => Effect::Plasma,
                AIR_PLASMA => Effect::AirPlasma,
                UFO_PLASMA => Effect::UfoPlasma,
                UPDATED_ROCKET => Effect::PointRocket(RocketKind::Updated),
                ORIGINAL_ROCKET => Effect::PointRocket(RocketKind::Original),
                HEAVY_ROCKET => Effect::PointRocket(RocketKind::Heavy),
                GUIDED_AIR => Effect::GuidedAir,
                _ => return Err(Error::InvalidSnapshot),
            },
            burst_hold: if flags & 16 != 0 {
                Some(self.take::<1>()?[0])
            } else {
                None
            },
            magazine: if flags & 4 != 0 {
                Some(Magazine {
                    capacity: u16::from_le_bytes(self.take()?),
                    cost: u16::from_le_bytes(self.take()?),
                    period: u16::from_le_bytes(self.take()?),
                })
            } else {
                None
            },
        };
        if !weapon.valid_harm() {
            return Err(Error::InvalidSnapshot);
        }
        Ok(weapon)
    }

    fn aviation(&mut self, tag: u8) -> Result<(Option<Flight>, AirDefense), Error> {
        let flight = if tag & 0x10 != 0 {
            Some(Flight::decode(self.take()?)?)
        } else {
            None
        };
        let mut air = AirDefense::default();
        match tag & 0x60 {
            0 => (),
            0x20 => air.weapon = AirWeapon::Shared,
            0x40 => {
                let [flags, reload] = self.take()?;
                if flags & !(4 | 16) != 0 {
                    return Err(Error::InvalidSnapshot);
                }
                let w = self.weapon(flags)?;
                air.weapon = AirWeapon::Separate(w);
                air.reload = reload;
                if w.magazine.is_some() {
                    air.rounds = u16::from_le_bytes(self.take()?);
                    air.ammo_ticks = u16::from_le_bytes(self.take()?);
                }
            }
            _ => return Err(Error::InvalidSnapshot),
        }
        Ok((flight, air))
    }

    pub(super) fn combat(&mut self) -> Result<Combat, Error> {
        let max_hp = u16::from_le_bytes(self.take()?);
        let max_temperature = u16::from_le_bytes(self.take()?);
        let [armor, sight, flags] = self.take()?;
        if flags & 1 == 0 && flags & (4 | 16) != 0 {
            return Err(Error::InvalidSnapshot);
        }
        let travel = match flags & (VEHICLE | AMPHIBIOUS | SHIP) {
            0 => Travel::Instant,
            VEHICLE => Travel::Vehicle {
                straight: u16::from_le_bytes(self.take()?),
                rough: u16::from_le_bytes(self.take()?),
                paved: u16::from_le_bytes(self.take()?),
                shore: u16::from_le_bytes(self.take()?),
            },
            SHIP => Travel::Ship {
                shallow: u16::from_le_bytes(self.take()?),
                deep: u16::from_le_bytes(self.take()?),
            },
            AMPHIBIOUS => Travel::Amphibious {
                straight: u16::from_le_bytes(self.take()?),
                rough: u16::from_le_bytes(self.take()?),
                paved: u16::from_le_bytes(self.take()?),
                shore: u16::from_le_bytes(self.take()?),
                shallow: u16::from_le_bytes(self.take()?),
                deep: u16::from_le_bytes(self.take()?),
            },
            _ => return Err(Error::InvalidSnapshot),
        };
        if !travel.valid() {
            return Err(Error::InvalidSnapshot);
        }
        Ok(Combat {
            max_hp,
            max_temperature,
            armor,
            sight,
            travel,
            weapon: if flags & 1 != 0 {
                Some(self.weapon(flags)?)
            } else {
                None
            },
            shield: if flags & 2 != 0 {
                Some(Shield {
                    capacity: u16::from_le_bytes(self.take()?),
                    period: self.take::<1>()?[0],
                })
            } else {
                None
            },
            electronics: if flags & ELECTRONICS != 0 {
                let spec = super::Electronics {
                    threshold: u16::from_le_bytes(self.take()?),
                    recovers: self.flag()?,
                };
                if !spec.valid() {
                    return Err(Error::InvalidSnapshot);
                }
                Some(spec)
            } else {
                None
            },
        })
    }

    fn order(&mut self) -> Result<Order, Error> {
        Ok(match self.take()? {
            [5] => Order::Idle,
            [7] => Order::Move(self.pos()?),
            [23] => Order::AttackMove(self.pos()?),
            [24] => Order::Patrol {
                to: self.pos()?,
                back: self.pos()?,
            },
            [25] => {
                let [count] = self.take()?;
                let mut buffer = [Pos { x: 0, y: 0 }; MAX_WAYPOINTS];
                let points = buffer
                    .get_mut(..usize::from(count))
                    .ok_or(Error::InvalidSnapshot)?;
                for point in points.iter_mut() {
                    *point = self.pos()?;
                }
                Order::Route(Route::new(points).map_err(|_| Error::InvalidSnapshot)?)
            }
            [10] => Order::Enter(self.pos()?),
            [9] => Order::Rally(self.pos()?),
            [8] => Order::Attack(self.id()?),
            [0x0d] => Order::Harvest(self.pos()?),
            _ => return Err(Error::InvalidSnapshot),
        })
    }

    fn sell_ticks(&mut self) -> Result<u8, Error> {
        if let Some((&tag, rest)) = self.0.split_first()
            && tag & SELLING != 0
        {
            let ticks = tag & !SELLING;
            if !(1..=SALE_TICKS).contains(&ticks) {
                return Err(Error::InvalidSnapshot);
            }
            self.0 = rest;
            Ok(ticks)
        } else {
            Ok(0)
        }
    }

    fn belt(&mut self, combat: Combat) -> Result<Option<Belt>, Error> {
        if combat.weapon.is_none() {
            return Ok(None);
        }
        let [capacity] = self.take()?;
        if capacity == 0 {
            return Ok(None);
        }
        let [remaining] = self.take()?;
        Ok(Some(Belt {
            capacity,
            remaining,
        }))
    }

    fn unit(&mut self, tagged: u32) -> Result<Unit, Error> {
        let layered = tagged >> 31 != 0;
        let id = self.id()?;
        let [tag] = self.take()?;
        let player = Player(tag & 15);
        let (flight, air) = self.aviation(tag)?;
        let layer = if layered {
            match self.take()? {
                [0] => Layer::Surface,
                [1] => Layer::Tunnel,
                _ => return Err(Error::InvalidSnapshot),
            }
        } else {
            Layer::Surface
        };
        let pos = self.pos()?;
        let hp = u16::from_le_bytes(self.take()?);
        let self_repair = if tagged & REPAIR_RATES != 0 {
            u16::from_le_bytes(self.take()?)
        } else {
            0
        };
        let linked_guns = if tagged & LINKED_GUNS != 0 {
            self.take::<1>()?[0]
        } else {
            1
        };
        let kills = if tagged & KILLS != 0 {
            u16::from_le_bytes(self.take()?)
        } else {
            0
        };
        let combat = self.combat()?;
        let (charge, shield_ticks) = if combat.shield.is_some() {
            (u16::from_le_bytes(self.take()?), self.take::<1>()?[0])
        } else {
            (0, 0)
        };
        let (electronic_damage, independent_damage) = if combat.electronics.is_some() {
            (
                u16::from_le_bytes(self.take()?),
                u16::from_le_bytes(self.take()?),
            )
        } else {
            (0, 0)
        };
        let (temperature, cooling) = if combat.max_temperature != 0 {
            (u16::from_le_bytes(self.take()?), self.take::<1>()?[0])
        } else {
            (0, 0)
        };
        let (rounds, ammo_ticks) = if combat.magazine().is_some() {
            (
                u16::from_le_bytes(self.take()?),
                u16::from_le_bytes(self.take()?),
            )
        } else {
            (0, 0)
        };
        let mut tower_reload = 0;
        let mut belt = None;
        let mut flank_rounds = 0;
        Ok(Unit {
            kills,
            linked_guns,
            self_repair,
            flight,
            air,
            power_off: tag & POWER_OFF != 0,
            layer,
            id,
            player,
            pos,
            hp,
            combat,
            charge,
            shield_ticks,
            electronic_damage,
            independent_damage,
            temperature,
            cooling,
            rounds,
            ammo_ticks,
            travel_progress: if combat.travel == Travel::Instant {
                0
            } else {
                u16::from_le_bytes(self.take()?)
            },
            check: if combat.weapon.is_some_and(|w| w.burst_hold.is_some())
                || air.separate().is_some_and(|w| w.burst_hold.is_some())
            {
                let [skip] = self.take()?;
                if skip == 0 {
                    None
                } else {
                    Some(super::FireCheck {
                        rank: if kills != 0 && skip > super::firing::SKIP {
                            self.take::<1>()?[0]
                        } else {
                            0
                        },
                        separate: air.separate().is_some() && self.flag()?,
                        target: self.id()?,
                        skip,
                    })
                }
            } else {
                None
            },
            sell_ticks: self.sell_ticks()?,
            role: match self.take()? {
                [tag @ (0 | 5 | 9 | 12)] => {
                    let [reload, cargo] = self.take()?;
                    if tag == 12 {
                        belt = Some(self.belt(combat)?.ok_or(Error::InvalidSnapshot)?);
                    }
                    if cargo > CARGO_CAPACITY {
                        return Err(Error::InvalidSnapshot);
                    }
                    let order = self.order()?;
                    Role::Vehicle {
                        kind: match tag {
                            0 => VehicleKind::Arena,
                            5 => VehicleKind::Carrier,
                            _ => VehicleKind::Profiled,
                        },
                        reload,
                        order,
                        cargo,
                    }
                }
                [tag @ (1 | 4 | 10)] => {
                    let [flags] = self.take()?;
                    let queued = flags & 0x3f;
                    let remaining = u16::from_le_bytes(self.take()?);
                    let rally = if flags & 0x80 != 0 {
                        Some(self.pos()?)
                    } else {
                        None
                    };
                    if queued > QUEUE_LIMIT || (queued == 0 && remaining != 0) {
                        return Err(Error::InvalidSnapshot);
                    }
                    Role::Producer(
                        if tag == 10 {
                            Building::Harbor
                        } else if tag == 4 {
                            Building::Base
                        } else {
                            Building::Factory
                        },
                        Production {
                            queued,
                            remaining,
                            rally,
                            repeat: flags & 0x40 != 0,
                        },
                        Footprint::SINGLE,
                    )
                }
                [2] => {
                    let site = match self.take()? {
                        [0] => None,
                        [tag] => Some((
                            Self::building(tag - 1)?,
                            self.pos()?,
                            u16::from_le_bytes(self.take()?),
                            Footprint::SINGLE,
                        )),
                    };
                    Role::Builder {
                        order: self.order()?,
                        site,
                    }
                }
                [11] => {
                    let footprint = Footprint::decode(u32::from_le_bytes(self.take()?))
                        .map_err(|_| Error::InvalidSnapshot)?;
                    let [tag, reload] = self.take()?;
                    let site = GridSite {
                        footprint,
                        kind: GridKind::decode(tag).ok_or(Error::InvalidSnapshot)?,
                        parent: if self.flag()? {
                            Some(self.pos()?)
                        } else {
                            None
                        },
                    };
                    belt = self.belt(combat)?;
                    if site.kind == GridKind::EdHeavy {
                        [flank_rounds] = self.take()?;
                    }
                    Role::Grid(site, reload)
                }
                [8] => {
                    let footprint = Footprint::decode(u32::from_le_bytes(self.take()?))
                        .map_err(|_| Error::InvalidSnapshot)?;
                    let kind = i32::from_le_bytes(self.take()?);
                    let [guns, reload, queued] = self.take()?;
                    let mut word = || self.take().map(u16::from_le_bytes);
                    let mut site = super::LcSite {
                        battery_room: 0,
                        footprint,
                        kind,
                        guns,
                        generation: word()?,
                        demand: word()?,
                        panels: word()?,
                        loading_ticks: word()?,
                        sale_ticks: word()?,
                    };
                    let mut state = super::lc::PlantState {
                        energy: 0,
                        discharging: false,
                        reload,
                        mining: word()?,
                        selling: word()?,
                        queue: Production {
                            queued,
                            remaining: word()?,
                            rally: None,
                            repeat: false,
                        },
                    };
                    if kind == 4 {
                        site.battery_room = word()?;
                        state.energy = u32::from_le_bytes(self.take()?);
                        state.discharging = match self.take()? {
                            [0] => false,
                            [1] => true,
                            _ => return Err(Error::InvalidSnapshot),
                        };
                    }
                    belt = self.belt(combat)?;
                    Role::Lc(site, state)
                }
                [tag @ (6 | 7)] => Role::Outpost {
                    dormant: tag == 7,
                    footprint: Footprint::decode(u32::from_le_bytes(self.take()?))
                        .map_err(|_| Error::InvalidSnapshot)?,
                },
                [3] => match Self::building(self.take::<1>()?[0])? {
                    Building::Factory | Building::Base | Building::Harbor => {
                        return Err(Error::InvalidSnapshot);
                    }
                    Building::Tower => {
                        [tower_reload] = self.take()?;
                        belt = self.belt(combat)?;
                        Role::Building(Building::Tower, Footprint::SINGLE)
                    }
                    kind => Role::Building(kind, Footprint::SINGLE),
                },
                _ => return Err(Error::InvalidSnapshot),
            },
            tower_reload,
            belt,
            flank_rounds,
        })
    }
}

pub(super) fn write_mount(bytes: &mut Vec<u8>, gun: Weapon) {
    bytes.push((u8::from(gun.magazine.is_some()) << 2) | (u8::from(gun.burst_hold.is_some()) << 4));
    write_weapon(bytes, gun);
}

pub(super) fn write_weapon(bytes: &mut Vec<u8>, w: Weapon) {
    bytes.extend(w.rounds.to_le_bytes());
    bytes.extend(w.damage.to_le_bytes());
    bytes.extend(w.range.encode().to_le_bytes());
    let effect = match w.effect {
        Effect::Direct => 0,
        Effect::Traced => TRACED,
        Effect::Beam(Beam::Electric) => ELECTRIC_BEAM,
        Effect::Beam(Beam::Thermal) => THERMAL_BEAM,
        Effect::Ion(IonSpeed::Updated) => ION,
        Effect::Ion(IonSpeed::Original) => ORIGINAL_ION,
        Effect::Plasma => PLASMA,
        Effect::AirPlasma => AIR_PLASMA,
        Effect::UfoPlasma => UFO_PLASMA,
        Effect::PointRocket(RocketKind::Updated) => UPDATED_ROCKET,
        Effect::PointRocket(RocketKind::Original) => ORIGINAL_ROCKET,
        Effect::PointRocket(RocketKind::Heavy) => HEAVY_ROCKET,
        Effect::GuidedAir => GUIDED_AIR,
    };
    bytes.extend([w.delay, w.harm | effect]);
    if let Some(hold) = w.burst_hold {
        bytes.push(hold);
    }
    if let Some(m) = w.magazine {
        bytes.extend(m.capacity.to_le_bytes());
        bytes.extend(m.cost.to_le_bytes());
        bytes.extend(m.period.to_le_bytes());
    }
}

fn write_product(bytes: &mut Vec<u8>, product: Product) {
    write_combat(bytes, product.combat);
    bytes.extend(product.price.to_le_bytes());
    bytes.extend(product.ticks.to_le_bytes());
}

pub(super) fn write_combat(bytes: &mut Vec<u8>, combat: Combat) {
    bytes.extend(combat.max_hp.to_le_bytes());
    bytes.extend(combat.max_temperature.to_le_bytes());
    bytes.push(combat.armor);
    bytes.push(combat.sight);
    let movement = match combat.travel {
        Travel::Instant => 0,
        Travel::Vehicle { .. } => VEHICLE,
        Travel::Amphibious { .. } => AMPHIBIOUS,
        Travel::Ship { .. } => SHIP,
    };
    bytes.push(
        u8::from(combat.weapon.is_some())
            | (u8::from(combat.shield.is_some()) << 1)
            | (u8::from(combat.magazine().is_some()) << 2)
            | movement
            | if combat.electronics.is_some() {
                ELECTRONICS
            } else {
                0
            }
            | (u8::from(combat.weapon.is_some_and(|w| w.burst_hold.is_some())) << 4),
    );
    match combat.travel {
        Travel::Instant => {}
        Travel::Vehicle {
            straight,
            rough,
            paved,
            shore,
        } => {
            bytes.extend(straight.to_le_bytes());
            bytes.extend(rough.to_le_bytes());
            bytes.extend(paved.to_le_bytes());
            bytes.extend(shore.to_le_bytes());
        }
        Travel::Ship { shallow, deep } => {
            bytes.extend(shallow.to_le_bytes());
            bytes.extend(deep.to_le_bytes());
        }
        Travel::Amphibious {
            straight,
            rough,
            paved,
            shore,
            shallow,
            deep,
        } => {
            bytes.extend(straight.to_le_bytes());
            bytes.extend(rough.to_le_bytes());
            bytes.extend(paved.to_le_bytes());
            bytes.extend(shore.to_le_bytes());
            bytes.extend(shallow.to_le_bytes());
            bytes.extend(deep.to_le_bytes());
        }
    }
    if let Some(w) = combat.weapon {
        write_weapon(bytes, w);
    }
    if let Some(s) = combat.shield {
        bytes.extend(s.capacity.to_le_bytes());
        bytes.push(s.period);
    }
    if let Some(spec) = combat.electronics {
        bytes.extend(spec.threshold.to_le_bytes());
        bytes.push(u8::from(spec.recovers));
    }
}

#[cfg(test)]
mod belt_tests;

#[cfg(test)]
mod grid_tests;

#[cfg(test)]
mod guard_tests;

#[cfg(test)]
mod kills_tests;

#[cfg(test)]
mod pause_tests;

#[cfg(test)]
mod placed_tests;

#[cfg(test)]
mod power_tests;

#[cfg(test)]
mod sell_tests;

#[cfg(test)]
mod split_tests;

#[cfg(test)]
mod tests {
    use super::*;
    use crate::world::Command;

    #[test]
    fn waypoints_restore_in_order_from_a_single_move_to_a_full_route() {
        let land = Land::flat(16, 16).unwrap();
        let mut world = World::new(land.clone(), 12);
        let unit = world.spawn(Player(0), Pos { x: 2, y: 3 }).unwrap();
        world.spawn(Player(1), Pos { x: 15, y: 15 }).unwrap();
        let points = [4, 5, 4, 7, 8, 9, 10, 11].map(|x| Pos { x, y: 3 });
        for (i, &to) in points.iter().enumerate() {
            let (command, expected) = if i == 0 {
                (Command::Move { unit, to }, Order::Move(to))
            } else {
                (
                    Command::Waypoint { unit, to },
                    Order::Route(Route::new(&points[..=i]).unwrap()),
                )
            };
            world.issue(Player(0), command).unwrap();
            let bytes = world.snapshot();
            world = World::restore(land.clone(), &bytes).unwrap();
            assert_eq!(world.unit(unit).unwrap().order(), expected);
            assert_eq!(world.snapshot(), bytes);
        }
    }

    #[test]
    fn route_rejects_truncation_invalid_counts_and_adjacent_duplicates() {
        let payload = [25, 2, 4, 0, 3, 0, 5, 0, 3, 0];
        let reject = |bytes: &[u8]| {
            assert!(matches!(Reader(bytes).order(), Err(Error::InvalidSnapshot)));
        };
        for end in 0..payload.len() {
            reject(&payload[..end]);
        }
        for count in [0, 1, 9, 255] {
            let mut bytes = vec![25, count];
            for x in 0..count {
                bytes.extend([x, 0, 3, 0]);
            }
            reject(&bytes);
        }
        let mut duplicate = payload;
        duplicate[6] = 4;
        reject(&duplicate);

        let land = Land::flat(16, 16).unwrap();
        let mut world = World::new(land.clone(), 12);
        let unit = world.spawn(Player(0), Pos { x: 2, y: 3 }).unwrap();
        world.spawn(Player(1), Pos { x: 15, y: 15 }).unwrap();
        let to = Pos { x: 4, y: 3 };
        world.issue(Player(0), Command::Move { unit, to }).unwrap();
        world
            .issue(
                Player(0),
                Command::Waypoint {
                    unit,
                    to: Pos { x: 5, ..to },
                },
            )
            .unwrap();
        let mut bytes = world.snapshot();
        let tag = bytes
            .windows(payload.len())
            .position(|b| b == payload)
            .unwrap();
        // Domain checks must extend to the queued destination.
        bytes[tag + 6] = 16;
        assert!(matches!(
            World::restore(land, &bytes),
            Err(Error::InvalidSnapshot)
        ));
    }

    #[test]
    fn patrol_preserves_both_endpoints_and_reverses_on_the_arrival_tick() {
        let land = Land::flat(16, 16).unwrap();
        let mut w = World::new(land.clone(), 12);
        let home = Pos { x: 2, y: 3 };
        let far = Pos { x: 5, ..home };
        let unit = w.spawn(Player(0), home).unwrap();
        w.spawn(Player(1), Pos { x: 15, y: 15 }).unwrap();
        w.issue(Player(0), Command::Patrol { unit, to: far })
            .unwrap();
        let mut resumed = World::restore(land.clone(), &w.snapshot()).unwrap();
        for (x, to, back) in [
            (3, far, home),
            (4, far, home),
            (5, home, far),
            (4, home, far),
            (3, home, far),
            (2, far, home),
            (3, far, home),
        ] {
            w.step().unwrap();
            resumed.step().unwrap();
            let bytes = w.snapshot();
            assert_eq!(resumed.snapshot(), bytes);
            resumed = World::restore(land.clone(), &bytes).unwrap();
            let vehicle = resumed.unit(unit).unwrap();
            assert_eq!(vehicle.pos(), Pos { x, ..home });
            assert_eq!(vehicle.order(), Order::Patrol { to, back });
            assert_eq!(resumed.snapshot(), bytes);
        }
    }

    #[test]
    fn patrol_rejects_truncated_invalid_or_ineligible_routes() {
        let land = Land::flat(16, 16).unwrap();
        let mut w = World::new(land.clone(), 12);
        let back = Pos { x: 2, y: 3 };
        let to = Pos { x: 5, ..back };
        let unit = w.spawn(Player(0), back).unwrap();
        let start = Pos { x: 15, y: 15 };
        let scout = w
            .spawn_profile(Player(1), start, Combat::STOCK, 100)
            .unwrap();
        w.issue(Player(0), Command::Patrol { unit, to }).unwrap();
        w.step().unwrap();
        let bytes = w.snapshot();
        World::restore(land.clone(), &bytes).unwrap();
        let payload = [24, 5, 0, 3, 0, 2, 0, 3, 0];
        let tag = bytes
            .windows(payload.len())
            .position(|b| b == payload)
            .unwrap();
        for end in 0..payload.len() {
            assert!(Reader(&payload[..end]).order().is_err());
        }
        let reject = |bad: &[u8]| {
            assert!(matches!(
                World::restore(land.clone(), bad),
                Err(Error::InvalidSnapshot)
            ));
        };
        // Out-of-map coordinates on either leg, then coincident endpoints.
        for (offset, value) in [(1, 16), (3, 16), (5, 16), (7, 16), (5, 5)] {
            let mut bad = bytes.clone();
            bad[tag + offset] = value;
            reject(&bad);
        }
        let Role::Vehicle { order, .. } = &mut w.units.get_mut(&scout).unwrap().role else {
            unreachable!()
        };
        *order = Order::Patrol { to, back: start };
        reject(&w.snapshot());
    }

    #[test]
    fn attack_move_survives_restore_in_transit_and_on_guard() {
        let land = Land::flat(16, 16).unwrap();
        let mut world = World::new(land.clone(), 12);
        let unit = world.spawn(Player(0), Pos { x: 1, y: 4 }).unwrap();
        world.spawn(Player(1), Pos { x: 15, y: 15 }).unwrap();
        let to = Pos { x: 3, y: 4 };
        let order = Command::AttackMove { unit, to };
        world.issue(Player(0), order).unwrap();
        world.step().unwrap();
        assert_ne!(world.unit(unit).unwrap().pos(), to);
        let moving = world.snapshot();
        let tag = moving
            .windows(5)
            .position(|bytes| bytes == [23, 3, 0, 4, 0])
            .unwrap();
        for (offset, value) in [(tag, 26), (tag + 1, 16), (tag + 3, 16)] {
            let mut bad = moving.clone();
            bad[offset] = value;
            assert!(matches!(
                World::restore(land.clone(), &bad),
                Err(Error::InvalidSnapshot)
            ));
        }
        let mut resumed = World::restore(land.clone(), &moving).unwrap();
        assert_eq!(resumed.snapshot(), moving);
        world.step().unwrap();
        resumed.step().unwrap();
        assert_eq!(world.unit(unit).unwrap().pos(), to);
        assert_eq!(world.snapshot(), resumed.snapshot());
        let mut guard = World::restore(land, &resumed.snapshot()).unwrap();
        for _ in 0..5 {
            guard.step().unwrap();
            world.step().unwrap();
            assert_eq!(guard.unit(unit).unwrap().command(), Some(order));
            assert_eq!(guard.snapshot(), world.snapshot());
        }
    }

    #[test]
    fn shot_tags_are_exclusive_and_preserve_the_ammunition_effects() {
        let cases = [
            (Effect::Direct, 21, 1, 5, 0),
            (Effect::Traced, 0, 1, 5, 0xd0),
            (Effect::Ion(IonSpeed::Updated), 0, 1, 5, 0x20),
            (Effect::Ion(IonSpeed::Original), 0, 1, 5, 0x80),
            (Effect::Plasma, 0, 1, 5, 0x40),
            (Effect::AirPlasma, 0, 1, 5, 0x38),
            (Effect::AirPlasma, 0, 2, 5, 0x38),
            (Effect::UfoPlasma, 0, 2, 3, 0xc8),
            (Effect::PointRocket(RocketKind::Updated), 0, 1, 2, 0xe0),
            (Effect::PointRocket(RocketKind::Updated), 0, 2, 2, 0xe0),
            (Effect::PointRocket(RocketKind::Updated), 0, 3, 2, 0xe0),
            (Effect::PointRocket(RocketKind::Updated), 0, 4, 2, 0xe0),
            (Effect::PointRocket(RocketKind::Original), 0, 1, 2, 0xe8),
            (Effect::PointRocket(RocketKind::Original), 0, 2, 2, 0xe8),
            (Effect::PointRocket(RocketKind::Original), 0, 3, 2, 0xe8),
            (Effect::PointRocket(RocketKind::Original), 0, 4, 2, 0xe8),
            (Effect::PointRocket(RocketKind::Heavy), 0, 1, 3, 0xf0),
            (Effect::GuidedAir, 0, 1, 2, 0xf8),
            (Effect::Beam(Beam::Electric), 9, 1, 5, 0x08),
            (Effect::Beam(Beam::Thermal), 21, 1, 5, 0x10),
        ];
        for (effect, hold, rounds, harm, tag) in cases {
            let gun = Weapon {
                effect,
                harm,
                rounds,
                damage: 120,
                delay: 21,
                burst_hold: Some(hold),
                ..Weapon::test_gun()
            };
            let mut bytes = Vec::new();
            write_mount(&mut bytes, gun);
            assert_eq!(bytes[8], tag | harm);
            let mut input = Reader(&bytes);
            assert_eq!(input.mount().unwrap(), gun);
            assert!(input.0.is_empty());
            // Try every reserved tag with all eight harm values and each
            // legal firing profile, including all zero-hold round counts.
            for byte in 0..=u8::MAX {
                if cases.iter().any(|&(.., known)| known == byte & 0xf8) {
                    continue;
                }
                bytes[8] = byte;
                assert!(Reader(&bytes).mount().is_err(), "accepted {byte:#04x}");
            }
        }
    }

    #[test]
    fn traced_mounts_keep_all_harm_bits_and_require_whole_tiles_and_zero_hold() {
        for harm in 0..=7 {
            for burst_hold in [None, Some(0), Some(1), Some(u8::MAX)] {
                let gun = Weapon {
                    effect: Effect::Traced,
                    harm,
                    burst_hold,
                    ..Weapon::test_gun()
                };
                let mut bytes = Vec::new();
                write_mount(&mut bytes, gun);
                assert_eq!(bytes[8], 0xd0 | harm);
                assert_eq!(
                    Reader(&bytes).mount().ok(),
                    (burst_hold == Some(0)).then_some(gun)
                );
                if burst_hold == Some(0) {
                    assert!(Reader(&bytes[..9]).mount().is_err());
                    // Range sits between the damage and delay fields, in half tiles.
                    bytes[5] |= 1;
                    assert!(Reader(&bytes).mount().is_err());
                    bytes[5] &= !1;
                    bytes[8] = harm;
                    assert_eq!(
                        Reader(&bytes).mount().unwrap(),
                        Weapon {
                            effect: Effect::Direct,
                            ..gun
                        }
                    );
                }
            }
        }
    }

    #[test]
    fn point_rocket_mounts_require_whole_tiles_and_equal_damage_per_round() {
        check_rocket_mounts(Effect::PointRocket(RocketKind::Original), 2, 4);
        check_rocket_mounts(Effect::PointRocket(RocketKind::Updated), 2, 4);
        check_rocket_mounts(Effect::PointRocket(RocketKind::Heavy), 3, 1);
    }

    #[test]
    fn guided_air_mounts_require_single_rounds_harm_two_zero_hold_and_whole_tiles() {
        check_rocket_mounts(Effect::GuidedAir, 2, 1);
    }

    fn check_rocket_mounts(effect: Effect, expected_harm: u8, max_rounds: u16) {
        for rounds in [0, 1, 2, 3, 4, 5, u16::MAX] {
            for damage in 120..=123 {
                for half in [1, 2, 5, 6, 509, 510] {
                    let range = crate::world::WeaponRange::from_half_tiles(half).unwrap();
                    for burst_hold in [None, Some(0), Some(1)] {
                        for harm in 0..=7 {
                            let gun = Weapon {
                                effect,
                                harm,
                                rounds,
                                damage,
                                range,
                                burst_hold,
                                ..Weapon::test_gun()
                            };
                            let mut bytes = Vec::new();
                            write_mount(&mut bytes, gun);
                            let valid = harm == expected_harm
                                && (1..=max_rounds).contains(&rounds)
                                && damage.is_multiple_of(rounds)
                                && burst_hold == Some(0)
                                && half.is_multiple_of(2);
                            assert_eq!(
                                Reader(&bytes).mount().ok(),
                                valid.then_some(gun),
                                "{gun:?}"
                            );
                        }
                    }
                }
            }
        }
    }

    #[test]
    fn air_plasma_mounts_require_matching_harm_rounds_and_hold() {
        for (effect, harm, min_rounds) in [(Effect::AirPlasma, 5, 1), (Effect::UfoPlasma, 3, 2)] {
            for rounds in 0..=3 {
                for burst_hold in [None, Some(0), Some(1)] {
                    for bits in 0..=7 {
                        let gun = Weapon {
                            effect,
                            harm: bits,
                            rounds,
                            damage: 120,
                            burst_hold,
                            ..Weapon::test_gun()
                        };
                        let mut bytes = Vec::new();
                        write_mount(&mut bytes, gun);
                        let valid = bits == harm
                            && (min_rounds..=2).contains(&rounds)
                            && burst_hold == Some(0);
                        assert_eq!(Reader(&bytes).mount().is_ok(), valid, "{gun:?}");
                    }
                }
            }
        }
    }

    #[test]
    fn terrain_times_bind_the_world_checksum_even_before_moving() {
        let land = Land::flat(16, 16).unwrap();
        let mut world = World::new(land.clone(), 12);
        let id = world.spawn(Player(0), Pos { x: 2, y: 3 }).unwrap();
        for amphibious in [false, true] {
            let mut save = |rough, paved, shore| {
                let travel = if amphibious {
                    Travel::Amphibious {
                        straight: 8,
                        rough,
                        paved,
                        shore,
                        shallow: 9,
                        deep: 16,
                    }
                } else {
                    Travel::Vehicle {
                        straight: 8,
                        rough,
                        paved,
                        shore,
                    }
                };
                let profile = Combat {
                    travel,
                    ..Combat::STOCK
                };
                world.set_initial_profile(id, profile, 100).unwrap();
                let mut encoded = Vec::new();
                write_combat(&mut encoded, profile);
                for (offset, ticks) in [(9, rough), (11, paved), (13, shore)] {
                    assert_eq!(encoded[offset..offset + 2], ticks.to_le_bytes());
                    // 47,663 is the first straight time whose diagonal exceeds u16.
                    let mut bad = encoded.clone();
                    bad[offset..offset + 2].copy_from_slice(&47_663u16.to_le_bytes());
                    assert!(Reader(&bad).combat().is_err());
                }
                encoded[9..11].fill(0);
                assert!(Reader(&encoded).combat().is_err());
                let bytes = world.snapshot();
                let restored = World::restore(land.clone(), &bytes).unwrap();
                assert_eq!(restored.unit(id).unwrap().combat.travel, travel);
                assert_eq!(restored.snapshot(), bytes);
                bytes
            };
            let a = save(8, 0, 0);
            for b in [save(264, 0, 0), save(8, 47_662, 0), save(8, 0, 47_662)] {
                assert_ne!(crate::session::checksum(&a), crate::session::checksum(&b));
            }
            let mut old = a;
            old[3] = 132;
            assert!(matches!(
                World::restore(land.clone(), &old),
                Err(Error::UnsupportedSnapshot)
            ));
        }
    }

    #[test]
    fn ship_and_amphibious_profiles_have_one_encoding_per_depth_pair() {
        for (shallow, deep) in [(0, 16), (9, 0), (9, 16)] {
            for (travel, tag) in [
                (Travel::Ship { shallow, deep }, SHIP),
                (
                    Travel::Amphibious {
                        straight: 8,
                        rough: 12,
                        paved: 6,
                        shore: 14,
                        shallow,
                        deep,
                    },
                    AMPHIBIOUS,
                ),
            ] {
                let profile = Combat {
                    max_hp: 300,
                    max_temperature: 500,
                    armor: 25,
                    sight: 3,
                    travel,
                    electronics: None,
                    shield: None,
                    weapon: None,
                };
                let mut bytes = Vec::new();
                write_combat(&mut bytes, profile);
                assert_eq!(bytes[2..4], profile.max_temperature.to_le_bytes());
                assert_eq!(bytes[6], tag);
                let mut input = Reader(&bytes);
                assert_eq!(input.combat().unwrap(), profile);
                assert!(input.0.is_empty());
                for n in 0..bytes.len() {
                    assert!(Reader(&bytes[..n]).combat().is_err());
                }
                // Reject mixed travel flags, zero land speed on hovercraft,
                // missing electronics data and diagonal travel overflow.
                for flags in [tag | VEHICLE, AMPHIBIOUS | SHIP, tag | ELECTRONICS] {
                    let mut bad = bytes.clone();
                    bad[6] = flags;
                    assert!(Reader(&bad).combat().is_err());
                }
                for offset in (7..bytes.len()).step_by(2) {
                    let mut bad = bytes.clone();
                    bad[offset + 1] = 255;
                    assert!(Reader(&bad).combat().is_err());
                }
                if tag == AMPHIBIOUS {
                    assert_eq!(bytes[7..15], [8, 0, 12, 0, 6, 0, 14, 0]);
                    for offset in [7, 9] {
                        let mut bad = bytes.clone();
                        bad[offset] = 0;
                        assert!(Reader(&bad).combat().is_err());
                    }
                }
                let water = bytes.len() - 4;
                bytes[water..].fill(0);
                assert!(Reader(&bytes).combat().is_err());
            }
        }
    }
}
