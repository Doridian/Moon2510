//! LS_UCS_M02 defense script. The caller supplies observed counts and loss
//! events and decides how to place requested units. The reference records
//! both layers, including orders and funding, without changing the world.
use super::{Instance, Natives, Script, TEXTS_AT, startup::Spawn};
use crate::mission::{Layer, Location, Mission, Start};
use crate::session::invalid;
use std::io;

const OWNER: i32 = 17;
const COMMAND: i32 = 32;
const OTHER: i32 = 33;
const NAME: i32 = 34;
const FIRST_HANDLE: i32 = 100;

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Order {
    Move(Location),
    Attack(Location),
}

#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Request {
    pub spawn: Spawn,
    pub order: Option<Order>,
}

#[derive(Clone)]
struct Host<'s> {
    script: &'s Script,
    start: Start,
    points: [Location; 7],
    armed: i32,
    enemies: i32,
    tick: u32,
    timers: [u32; 8],
    enabled: bool,
    goal: bool,
    outcome: Option<bool>,
    campaign_message: Option<(i32, i32)>,
    command_alive: bool,
    // Commands may only name a unit requested during the current tick.
    first_handle: i32,
    requests: Vec<Request>,
    funding: Option<(u8, i32)>,
}

impl Host<'_> {
    fn text(&self, address: i32) -> io::Result<String> {
        let offset = address
            .checked_sub(TEXTS_AT)
            .and_then(|n| u32::try_from(n).ok())
            .ok_or_else(|| invalid("invalid UCS2 text address"))?;
        let bytes = self.script.string(offset)?;
        if bytes.len() > 255 || bytes.iter().any(u8::is_ascii_control) {
            return Err(invalid("invalid UCS2 parameter key"));
        }
        Ok(bytes.iter().copied().map(char::from).collect())
    }

    fn point(&self, x: i32, y: i32, layer: i32) -> io::Result<Location> {
        self.points
            .iter()
            .copied()
            .find(|p| {
                i32::from(p.x) == x
                    && i32::from(p.y) == y
                    && i32::from(p.layer == Layer::Tunnel) == layer
            })
            .ok_or_else(|| invalid("unexpected UCS2 command position"))
    }
}

impl Natives for Host<'_> {
    fn call(&mut self, native: u32, args: &[i32], _: &mut [i32]) -> io::Result<i32> {
        match (native, args) {
            (1110, [OWNER, player @ 1..=3]) => return Ok(*player),
            (532, [1]) => return Ok(self.start.y.into()),
            (533, [1]) => return Ok(self.start.x.into()),
            (1080, [OWNER, n @ 0..=6]) => return Ok(self.points[*n as usize].y.into()),
            (1081, [OWNER, n @ 0..=6]) => return Ok(self.points[*n as usize].x.into()),
            (462, [player @ (1 | 3), x, y, z, 0, hull, a, b, c, d, shield]) => {
                if self.requests.len() >= 40 {
                    return Err(invalid("too many UCS2 spawns per tick"));
                }
                let handle = if *player == 1 {
                    if self.tick != 1 || self.command_alive {
                        return Err(invalid("unexpected UCS2 command vehicle"));
                    }
                    self.command_alive = true;
                    COMMAND
                } else {
                    self.first_handle
                        .checked_add(self.requests.len() as i32)
                        .ok_or_else(|| invalid("UCS2 handle overflow"))?
                };
                let part = |p: &i32| (*p != 0).then(|| self.text(*p)).transpose();
                let spawn = Spawn {
                    player: *player as u8,
                    at: self.point(*x, *y, *z)?,
                    hull: self.text(*hull)?,
                    parts: [part(a)?, part(b)?, part(c)?, part(d)?],
                    script: None,
                    shield: *shield,
                };
                self.requests.push(Request { spawn, order: None });
                return Ok(handle);
            }
            (1210 | 1212, [unit, x, y, z]) if *unit >= self.first_handle => {
                let at = self.point(*x, *y, *z)?;
                let request = self
                    .requests
                    .get_mut((*unit - self.first_handle) as usize)
                    .filter(|r| r.spawn.player == 3 && r.order.is_none())
                    .ok_or_else(|| invalid("unexpected UCS2 order target"))?;
                request.order = Some(if native == 1210 {
                    Order::Attack(at)
                } else {
                    Order::Move(at)
                });
            }
            (541, [1, 0x200f]) => return Ok(self.armed),
            (542, [3]) => return Ok(self.enemies),
            (557, [player @ (1 | 3), amount]) if self.funding.is_none() => {
                self.funding = Some((*player as u8, *amount))
            }
            (1072, [OWNER, 0, _]) => {}
            (1109, [OWNER, 0, 1]) => self.enabled = true,
            (1108, [OWNER, 0, 1]) => self.goal = true,
            (1111, [OWNER]) => return Ok(self.tick as i32),
            (1112, [OWNER, n @ (0 | 1)]) if self.outcome.is_none() => self.outcome = Some(*n == 1),
            (1113, [OWNER, timer @ 0..=7, period]) if *period >= 0 => {
                self.timers[*timer as usize] = *period as u32;
            }
            (1114, [mission, result]) if self.campaign_message.is_none() => {
                self.campaign_message = Some((*mission, *result));
            }
            // The only consumer of the player's name is the briefing UI.
            (524, [1]) => return Ok(NAME),
            (938, [OWNER, _, NAME]) => {}
            // Film, camera, messages, permissions, AI configuration and
            // reference bookkeeping have no effect on these observations.
            (88 | 410..=412 | 473 | 479 | 480 | 483 | 484 | 486 | 488 | 489, _)
            | (505..=507 | 526 | 527 | 535 | 536 | 560 | 561, _)
            | (811 | 1070 | 1084 | 1243 | 1244, _) => {}
            _ => {
                return Err(invalid(format!(
                    "unsupported UCS2 native {native} at tick {}",
                    self.tick
                )));
            }
        }
        Ok(0)
    }
}

#[derive(Clone)]
pub struct Defense<'s> {
    instance: Instance<'s>,
    host: Host<'s>,
}

impl<'s> Defense<'s> {
    pub fn new(script: &'s Script, mission: &Mission) -> io::Result<Self> {
        if script.events().len() != 22 || script.states().len() != 8 {
            return Err(invalid("expected a UCS2 mission script"));
        }
        let start = mission
            .starts()
            .iter()
            .find(|start| start.slot == 1)
            .copied()
            .ok_or_else(|| invalid("missing UCS2 start"))?;
        let point = |n| {
            mission
                .point(n)
                .ok_or_else(|| invalid(format!("missing UCS2 point {n}")))
        };
        Ok(Self {
            instance: Instance::new(script, OWNER)?,
            host: Host {
                script,
                start,
                points: [
                    point(0)?,
                    point(1)?,
                    point(2)?,
                    point(3)?,
                    point(4)?,
                    point(5)?,
                    point(6)?,
                ],
                armed: 0,
                enemies: 0,
                tick: 0,
                timers: [0; 8],
                enabled: false,
                goal: false,
                outcome: None,
                campaign_message: None,
                command_alive: false,
                first_handle: FIRST_HANDLE,
                requests: Vec::new(),
                funding: None,
            },
        })
    }

    /// Invoke before object actions. Count armed vehicles for slot 1 and
    /// all vehicles for slot 3. Native 542 excludes buildings on both layers.
    pub fn step(&mut self, armed: u32, enemies: u32) -> io::Result<Vec<Request>> {
        if self.outcome().is_some() {
            self.host.funding = None;
            return Ok(Vec::new());
        }
        let mut next = self.clone();
        let host = &mut next.host;
        host.funding = None;
        host.armed = i32::try_from(armed).map_err(|_| invalid("invalid armed count"))?;
        host.enemies = i32::try_from(enemies).map_err(|_| invalid("invalid enemy count"))?;
        host.tick = host
            .tick
            .checked_add(1)
            .ok_or_else(|| invalid("UCS2 tick overflow"))?;
        next.instance.tick(host)?;
        if host.tick == 1 && !host.command_alive {
            return Err(invalid("missing UCS2 command vehicle"));
        }
        // Earlier timers can disable a later one on its own firing tick.
        for i in 0..8 {
            let period = host.timers[i];
            if period != 0 && host.tick.is_multiple_of(period) {
                next.instance.event(i, &[], host)?;
            }
        }
        let requests = std::mem::take(&mut host.requests);
        host.first_handle = host
            .first_handle
            .checked_add(requests.len() as i32)
            .ok_or_else(|| invalid("UCS2 handle overflow"))?;
        *self = next;
        Ok(requests)
    }

    /// Apply after object actions. The script distinguishes the original
    /// command vehicle from every other vehicle regardless of owner.
    pub fn vehicle_lost(&mut self, command: bool) -> io::Result<()> {
        if self.outcome().is_some() {
            return Ok(());
        }
        if self.host.tick == 0 || (command && !self.host.command_alive) {
            return Err(invalid("invalid UCS2 loss event"));
        }
        self.instance
            .event(11, &[if command { COMMAND } else { OTHER }], &mut self.host)?;
        if command {
            self.host.command_alive = false;
        }
        Ok(())
    }

    pub fn goal(&self) -> bool {
        self.host.goal
    }
    pub fn enabled(&self) -> bool {
        self.host.enabled
    }
    pub fn outcome(&self) -> Option<bool> {
        self.host.outcome
    }
    /// The mission slot and result sent to the campaign before EndMission.
    pub fn campaign_message(&self) -> Option<(i32, i32)> {
        self.host.campaign_message
    }
    /// Slot and balance requested by SetMoney in the most recent step.
    pub fn funding(&self) -> Option<(u8, i32)> {
        self.host.funding
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::archive::Archive;
    use crate::mission::tests::fixture_with_body;

    #[test]
    fn stale_or_duplicate_orders_cannot_change_a_later_wave() {
        let points: Vec<_> = (0..7).map(|n| (n, n + 0x300)).collect();
        let mut bytes = fixture_with_body(true, &points, &[]);
        // Move the synthetic active slot from player two to one.
        let slots = 4 + 16 + 13;
        bytes.copy_within(slots + 12..slots + 18, slots + 6);
        let mission = Mission::parse(&bytes, None).unwrap();
        let script = Script {
            states: vec![0; 8],
            events: vec![0; 22],
            variables_size: 8,
            code: vec![0xb8, 1, 0, 0, 0, 0xc3],
            strings: b"hull\0".to_vec(),
            ..Script::default()
        };
        let mut defense = Defense::new(&script, &mission).unwrap();
        let spawn = [3, 3, 3, 0, 0, TEXTS_AT, 0, 0, 0, 0, 1];
        let first = defense.host.call(462, &spawn, &mut []).unwrap();
        let target = [first, 4, 3, 0];
        defense.host.call(1212, &target, &mut []).unwrap();
        assert!(defense.host.call(1212, &target, &mut []).is_err());
        defense.host.command_alive = true;
        let wave = defense.step(1, 1).unwrap();
        assert_eq!(wave[0].order, mission.point(4).map(Order::Move));
        let second = defense.host.call(462, &spawn, &mut []).unwrap();
        assert_ne!(first, second);
        assert!(defense.host.call(1212, &target, &mut []).is_err());
        assert!(defense.host.requests[0].order.is_none());
        assert!(defense.step(u32::MAX, 1).is_err());
        assert_eq!(defense.host.tick, 1);
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_defense() -> io::Result<()> {
        let path = std::env::var_os("MOON_WD").expect("set MOON_WD");
        let archive = Archive::open(std::path::Path::new(&path))?;
        let (mission, _) = archive.mission("!ds_ucsmission2")?;
        let script = archive.script("ls_ucs_m02")?;
        let mut defense = Defense::new(&script, &mission)?;
        for (loss, end) in [(1, 3), (3, 404), (404, 485), (485, 487), (487, 588)] {
            let mut defeat = defense.clone();
            for tick in 1..=end {
                defeat.step(1, 0)?;
                if tick == loss {
                    defeat.vehicle_lost(true)?;
                }
                assert_eq!(defeat.outcome(), (tick == end).then_some(false));
                assert_eq!(defeat.campaign_message(), (tick == end).then_some((2, 2)));
                assert_eq!(defeat.enabled(), loss >= 485 && tick >= 485);
            }
        }

        for tick in 1..=60076 {
            if tick == 6000 {
                assert_eq!(defense.clone().step(4, 0)?.len(), 1);
                assert_eq!(defense.clone().step(500, 0)?.len(), 40);
            }
            let wave = defense.step(5, 0)?;
            let money = match tick {
                1 => Some((1, 4000)),
                40000 => Some((3, 200000)),
                _ => None,
            };
            assert_eq!(defense.funding(), money);
            match tick {
                1 => {
                    assert_eq!(wave.len(), 8);
                    assert_eq!(wave[0].spawn.player, 1);
                    assert_eq!(Some(wave[0].spawn.at), mission.point(0));
                    assert!(wave[0].order.is_none());
                    for req in &wave[1..] {
                        assert_eq!(Some(req.spawn.at), mission.point(1));
                        assert_eq!(req.order, mission.point(2).map(Order::Move));
                    }
                }
                25000 => {
                    assert_eq!(wave.len(), 6);
                    for (i, req) in wave.iter().enumerate() {
                        assert_eq!(Some(req.spawn.at), mission.point(5));
                        let order = if i < 3 { Order::Attack } else { Order::Move };
                        assert_eq!(req.order, mission.point(6).map(order));
                    }
                }
                t if t < 60000 && t % 6000 == 0 => {
                    let count = [2, 3, 4, 4, 6, 6, 8, 8, 10][t / 6000 - 1];
                    assert_eq!(wave.len(), count);
                    for req in wave {
                        assert_eq!(req.spawn.player, 3);
                        assert_eq!(req.spawn.shield, 3);
                        assert_eq!(Some(req.spawn.at), mission.point(3));
                        assert_eq!(req.order, mission.point(4).map(Order::Move));
                    }
                }
                _ => assert!(wave.is_empty(), "unexpected wave at tick {tick}"),
            }
            if tick == 59999 {
                defense.vehicle_lost(false)?;
            }
            assert_eq!(defense.enabled(), tick >= 485);
            assert_eq!(defense.outcome(), None);
        }
        assert_eq!(defense.host.timers, [0; 8]);
        let mut clear = defense.clone();
        clear.step(5, 0)?;
        assert_eq!(clear.outcome(), Some(true));
        assert_eq!(clear.campaign_message(), Some((2, 1)));
        assert!(!clear.goal());
        assert_eq!(clear.instance.event(13, &[], &mut clear.host)?, 0);
        assert_eq!(clear.campaign_message(), Some((2, 1)));

        // Losses from before the deadline cannot trigger the survivor test.
        for _ in 60077..=60098 {
            defense.step(5, 10)?;
        }
        assert_eq!(defense.outcome(), None);
        defense.vehicle_lost(false)?;
        for _ in 60099..=60198 {
            defense.step(5, 10)?;
            assert_eq!(defense.outcome(), None);
        }
        // The installed script consumes its flag before testing the count.
        // With 11 survivors the next casualty no longer wakes the win path.
        let mut stalled = defense.clone();
        stalled.step(5, 11)?;
        stalled.vehicle_lost(false)?;
        for _ in 60200..=60300 {
            stalled.step(5, 10)?;
        }
        assert_eq!(stalled.outcome(), None);
        defense.step(5, 10)?;
        assert_eq!(defense.outcome(), Some(true));
        assert_eq!(defense.campaign_message(), Some((2, 1)));
        assert!(defense.goal());
        Ok(())
    }
}
