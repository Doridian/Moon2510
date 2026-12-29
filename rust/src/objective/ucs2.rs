//! LS_UCS_M02 survival and attack timers. Script waits skip the
//! requested number of whole ticks, then poll on the following tick.
use super::{ENEMY, HUMAN, Objective};
use crate::session::{TICKS_PER_TURN, invalid, take};
use crate::world::{Pos, UnitId, World};
use std::io;

pub const DEADLINE: u64 = 60_000;
pub const WAVE_INTERVAL: u64 = 6_000;
const CHECK: u64 = 60_077;
const CLEANUP: u64 = 60_098;

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub struct Defense {
    tracked: UnitId,
    entry: Pos,
    target: Pos,
    casualty: bool,
    outcome: Option<bool>,
    // Zero until the actual terminal state call, before turn padding.
    end: u64,
}

fn poll(t: u64) -> bool {
    matches!(t, 1 | 3 | 404 | 485)
        || (487..=CHECK).contains(&t) && (t - 487).is_multiple_of(101)
        || t >= CLEANUP && (t - CLEANUP).is_multiple_of(101)
}

fn enemies(w: &World) -> usize {
    w.units()
        .filter(|u| u.player() == ENEMY && u.building().is_none())
        .count()
}

// Retain the casualty trigger across polls if more than ten survive.
// Also allow a defended surface to win when the constructor was lost
// before opening the only entrance. Otherwise the six unreachable units
// can prevent any further casualty or campaign result.
fn cleanup(w: &World, casualty: bool) -> bool {
    if casualty {
        return enemies(w) <= 10;
    }
    w.tunnels_enabled()
        && w.shaft_builder().is_none()
        && w.gates().next().is_none()
        && (1..=6).contains(&enemies(w))
        && w.units()
            .filter(|u| u.player() == ENEMY)
            .all(|u| u.layer() == crate::mission::Layer::Tunnel)
}

impl Defense {
    pub(crate) fn new(w: &World, tracked: UnitId, entry: Pos, target: Pos) -> io::Result<Self> {
        Self {
            tracked,
            entry,
            target,
            casualty: false,
            outcome: None,
            end: 0,
        }
        .validated(w)
    }

    pub fn tracked(self) -> UnitId {
        self.tracked
    }
    pub fn entry(self) -> Pos {
        self.entry
    }
    pub fn target(self) -> Pos {
        self.target
    }
    /// Mission time of the campaign message before padding the terminal turn.
    pub fn result_tick(self) -> Option<u64> {
        self.outcome.map(|_| self.end)
    }

    pub fn outcome(self) -> Option<bool> {
        self.outcome
    }

    pub(super) fn description(self) -> String {
        match self.outcome {
            Some(true) => "UCS victory - command vehicle survived".into(),
            Some(false) => "UCS defeat - command vehicle lost".into(),
            None => format!(
                "UCS defense - protect #{} through tick 60000",
                self.tracked.get()
            ),
        }
    }

    pub(super) fn step(&mut self, w: &World) {
        let Some(tick) = w.tick().checked_add(1) else {
            return;
        };
        if self.outcome.is_some() || !poll(tick) {
            return;
        }
        if w.unit(self.tracked).is_none() {
            self.outcome = Some(false);
        } else if tick == CHECK && enemies(w) == 0 || tick >= CLEANUP && cleanup(w, self.casualty) {
            self.outcome = Some(true);
        }
        if self.outcome.is_some() {
            self.end = tick;
        }
    }

    pub(super) fn encode(self) -> Vec<u8> {
        let mut b = vec![
            5,
            match self.outcome {
                None => 0,
                Some(true) => 1,
                Some(false) => 2,
            },
            u8::from(self.casualty),
        ];
        b.extend(self.tracked.get().to_le_bytes());
        for v in [self.entry.x, self.entry.y, self.target.x, self.target.y] {
            b.extend(v.to_le_bytes());
        }
        b.extend(self.end.to_le_bytes());
        b
    }

    pub(super) fn decode(mut data: &[u8], world: &World) -> io::Result<Self> {
        let outcome = match take(&mut data)? {
            [0] => None,
            [1] => Some(true),
            [2] => Some(false),
            _ => return Err(invalid("unknown defense outcome")),
        };
        let casualty = match take(&mut data)? {
            [0] => false,
            [1] => true,
            _ => return Err(invalid("invalid casualty flag")),
        };
        let tracked = UnitId::new(u32::from_le_bytes(take(&mut data)?))
            .ok_or_else(|| invalid("zero command vehicle"))?;
        let mut point = || -> io::Result<Pos> {
            Ok(Pos {
                x: u16::from_le_bytes(take(&mut data)?),
                y: u16::from_le_bytes(take(&mut data)?),
            })
        };
        let entry = point()?;
        let target = point()?;
        let end = u64::from_le_bytes(take(&mut data)?);
        if !data.is_empty() {
            return Err(invalid("trailing defense state"));
        }
        Self {
            tracked,
            entry,
            target,
            casualty,
            outcome,
            end,
        }
        .validated(world)
    }

    fn validated(self, w: &World) -> io::Result<Self> {
        let unit = w.unit(self.tracked);
        let t = w.tick();
        if !w.players().eq([ENEMY, HUMAN])
            || !w.standable(self.entry)
            || !w.standable(self.target)
            || self.entry == self.target
            || !w.has_issued(self.tracked)
            || unit.is_some_and(|u| u.player() != HUMAN || u.building().is_some() || u.is_builder())
            || self.casualty && t < DEADLINE
            || self.outcome.is_some()
                && (!poll(self.end)
                    || t.checked_sub(self.end)
                        .is_none_or(|age| age >= TICKS_PER_TURN as u64))
        {
            return Err(invalid("invalid defense deployment or schedule"));
        }
        let valid = match self.outcome {
            None => {
                self.end == 0
                    && (unit.is_some() || t > 0)
                    && !(t >= CHECK && enemies(w) == 0 && !self.casualty)
            }
            Some(true) => {
                unit.is_some()
                    && (self.end == CHECK && enemies(w) == 0
                        || self.end >= CLEANUP && cleanup(w, self.casualty))
            }
            Some(false) => unit.is_none() && self.end >= 3,
        };
        if !valid {
            return Err(invalid("inconsistent defense result"));
        }
        Ok(self)
    }
}

impl Objective {
    pub(crate) fn reinforce(self, world: &mut World) -> usize {
        let Self::Defense(d) = self else {
            return 0;
        };
        if d.outcome.is_some() {
            return 0;
        }
        let tick = world.tick().saturating_add(1);
        if tick == 25_000 {
            world.send_tunnel_wave();
        }
        if tick < DEADLINE && tick.is_multiple_of(WAVE_INTERVAL) {
            let armed = world
                .units()
                .filter(|u| {
                    u.player() == HUMAN
                        && u.building().is_none()
                        && !u.is_builder()
                        && !u.is_carrier()
                })
                .count();
            let n = (tick / WAVE_INTERVAL) as usize;
            let k = (n + armed / 5).min(40);
            let wave = match n {
                1..=3 => vec![0; k],
                4..=7 => [0, 1].repeat(k / 2),
                _ => [0, 2].repeat(k / 2),
            };
            world.send_wave(d.entry, d.target, &wave);
        }
        if tick >= DEADLINE {
            world.missing_vehicles()
        } else {
            0
        }
    }

    pub(crate) fn casualties(&mut self, w: &World, before: usize) {
        if let Self::Defense(d) = self
            && d.outcome.is_none()
            && w.tick() >= DEADLINE
            && w.missing_vehicles() > before
        {
            d.casualty = true;
        }
    }
}

impl crate::session::Session {
    /// Consume only the initial state at load. The save includes all the
    /// resolved wave profiles and coordinates needed for deterministic play.
    pub fn ucs_defense(
        land: crate::land::Land,
        mission: &crate::mission::Mission,
        params: &crate::parameters::Parameters,
        script: &crate::eco::Script,
        seed: u64,
    ) -> io::Result<Self> {
        use crate::mission::Layer;
        let setup = crate::eco::startup::audit(script, mission)?;
        if setup.spawns.len() != 8
            || setup.spawns[0].player != 1
            || !setup.spawns[0].hull.eq_ignore_ascii_case("UCSU4L1")
            || setup.spawns[1..].iter().any(|s| s.player != 3)
            || setup.funding.get(&1) != Some(&4000)
        {
            return Err(invalid("unexpected UCS mission 2 starting orders"));
        }
        let mut deploy =
            crate::deployment::Deployment::campaign(land, mission, params, &setup, &[3, 1], seed)?;
        let point = |n| {
            mission
                .point(n)
                .filter(|p| p.layer == Layer::Surface)
                .map(|p| Pos { x: p.x, y: p.y })
                .ok_or_else(|| invalid("missing UCS2 rally point"))
        };
        // The AA launchers are part of the ten placed escort designs,
        // not an upgrade for later factory products on the same hull.
        let escorts = deploy.roster.iter().filter_map(|(id, owner, design)| {
            (*owner == HUMAN && design.hull.eq_ignore_ascii_case("UCSUHL1")
                && matches!(&design.parts, [Some(part), None, None, None] if part.eq_ignore_ascii_case("UCSWBHC1@UCSWSSR3")))
                .then_some(*id)
        });
        let bomber = deploy.world.prepare_defense_air(params, escorts)?;
        let profiles = [
            params.combat_with_shield("LCUCR3", &["LCWHL2".into(), "LCBANNER".into()], 3)?,
            bomber,
            params.combat_with_shield("LCUHT1", &["LCWHC1".into()], 3)?,
        ];
        if profiles.iter().any(|combat| combat.weapon.is_none()) {
            return Err(invalid("missing surface wave weapon"));
        }
        let mut builders = mission.placements().iter().filter(|p| {
            p.player == 1
                && p.hp > 0
                && p.at.layer == Layer::Surface
                && p.entry == crate::parameters::UCS_BUILDER
        });
        let builder = builders
            .next()
            .ok_or_else(|| invalid("missing UCS2 constructor"))?;
        if builder.hp != 100 || builders.next().is_some() || !params.is_builder(&builder.entry) {
            return Err(invalid("invalid UCS2 constructor"));
        }
        let tunnel = |n| {
            mission
                .point(n)
                .filter(|p| p.layer == Layer::Tunnel)
                .map(|p| Pos { x: p.x, y: p.y })
                .ok_or_else(|| invalid("missing UCS2 tunnel point"))
        };
        deploy
            .world
            .setup_shaft(
                Pos {
                    x: builder.at.x,
                    y: builder.at.y,
                },
                params.placed_combat(builder)?,
            )
            .map_err(|e| invalid(format!("UCS2 constructor: {e}")))?;
        let mut game = Self::new(deploy.world, 2)?;
        game.start_defense(
            deploy.spawned[0],
            point(3)?,
            point(4)?,
            profiles,
            params.ucs_defender()?,
        )?;
        game.setup_quake(
            tunnel(5)?,
            tunnel(6)?,
            params.ucs2_tunnel_raiders()?.map(|r| r.combat),
        )?;
        for unit in deploy.spawned.into_iter().skip(1) {
            game.initial_move(ENEMY, unit, point(2)?)?;
        }
        Ok(game)
    }
}

#[cfg(test)]
mod tests;
