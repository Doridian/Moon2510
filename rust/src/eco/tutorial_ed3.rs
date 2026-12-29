//! Installed TutorialED3 campaign, base and mission scripts. No game bytes
//! enter the session. The two script instances share the player's variables.
use super::{Instance, Natives, Script, campaign::CampaignRuntime};
use crate::{
    session::invalid,
    world::{Player, World},
};
use std::io;

pub struct Transport<'s> {
    campaign: CampaignRuntime<'s>,
    base: Instance<'s>,
    mission: Instance<'s>,
    selected: bool,
    returned: bool,
    status: Status,
}

const OWNER: i32 = 17;
const ED: i32 = 258;
#[derive(Default, Clone)]
struct Status {
    goals: [u8; 5],
    enabled: [bool; 5],
    vars: [i32; 2],
    offer: bool,
    button: bool,
}

#[derive(Clone)]
struct Host<'a> {
    surface: bool,
    state: Status,
    world: &'a World,
}
impl Natives for Host<'_> {
    fn call(&mut self, n: u32, a: &[i32], _: &mut [i32]) -> io::Result<i32> {
        let goal = |i| match (self.surface, i) {
            (true, 0..=1) => Ok(3 + i as usize),
            (false, 0..=2) => Ok(i as usize),
            _ => Err(invalid("invalid transport lesson")),
        };
        let w = self.world;
        let s = &mut self.state;
        match (n, a) {
            (1110, [OWNER, p @ 1..=3]) => return Ok(256 + p),
            (1107, [OWNER, i]) => return Ok(i32::from(s.goals[goal(*i)?])),
            (1108, [OWNER, i, value @ 0..=1]) => s.goals[goal(*i)?] = *value as u8,
            (1109, [OWNER, i, value @ 0..=1]) => s.enabled[goal(*i)?] = *value != 0,
            (1114, [0, 1]) if !self.surface && !s.offer => s.offer = true,
            (1088, [OWNER, 1]) if self.surface && !s.button => s.button = true,
            (557, [ED, 0]) if self.surface => {}
            (557, [ED, 10000]) if !self.surface && w.tick() == 0 => {}
            (539, [ED]) if !self.surface => {
                return Ok(w
                    .units()
                    .filter(|u| u.player() == Player(1) && u.building().is_some())
                    .count() as i32);
            }
            (542, [ED]) if self.surface => return Ok(i32::from(w.delivery().is_some())),
            (556, [ED]) if self.surface => {
                return Ok(w.delivery().map_or(0, |(_, _, credits)| credits as i32));
            }
            (551, [ED, i @ 1..=2]) => return Ok(s.vars[*i as usize - 1]),
            (552, [ED, i @ 1..=2, v @ 0..=1]) => s.vars[*i as usize - 1] = *v,
            // Coordinates are only used for the briefing camera. String,
            // reference, AI and permission requests have no goals attached.
            (
                399 | 402 | 479 | 505 | 506 | 524 | 527 | 532 | 533 | 535 | 536 | 560 | 561 | 938
                | 1071 | 1072 | 1084,
                _,
            ) => {}
            _ => return Err(invalid(format!("unsupported transport request {n}"))),
        }
        Ok(0)
    }
}
impl<'s> Transport<'s> {
    pub fn new(campaign: &'s Script, base: &'s Script, mission: &'s Script) -> io::Result<Self> {
        let campaign = CampaignRuntime::start(campaign)?;
        if !campaign
            .levels()
            .iter()
            .any(|l| l.level == 1 && l.slot == 1 && l.active)
            || campaign.can_choose()
            || mission.events().get(13).is_none_or(|pc| *pc == 0)
            || base.events().len() != 22
        {
            return Err(invalid("expected ED transport training scripts"));
        }
        Ok(Self {
            campaign,
            base: Instance::new(base, OWNER)?,
            mission: Instance::new(mission, OWNER)?,
            selected: false,
            returned: false,
            status: Status::default(),
        })
    }
    pub fn goals(&self) -> [u8; 5] {
        self.status.goals
    }
    pub fn enabled(&self) -> [bool; 5] {
        self.status.enabled
    }

    /// Tick the campaign, then base and surface in that order. Accept the
    /// completion button at the earliest opportunity. Event 13 runs before
    /// the base polls the shared variables again.
    pub fn step(&mut self, w: &World) -> io::Result<()> {
        if !w.tutorial_ed3() || w.tick() != u64::from(self.campaign.ticks()) {
            return Err(invalid("expected next ED transport world"));
        }
        if self.status.button && !self.returned {
            let mut host = Host {
                surface: true,
                state: self.status.clone(),
                world: w,
            };
            self.mission.event(13, &[], &mut host)?;
            self.status = host.state;
            self.campaign.finish_surface(true)?;
            self.returned = true;
        } else if !self.selected && w.freight_sent().is_some() {
            self.campaign.select(0)?;
            if !self
                .campaign
                .levels()
                .iter()
                .any(|l| l.level == 0 && l.slot == 0 && l.active)
            {
                return Err(invalid("inactive transport destination"));
            }
            self.selected = true;
        } else {
            self.campaign.tick()?;
        }
        let mut host = Host {
            surface: false,
            state: self.status.clone(),
            world: w,
        };
        self.base.tick(&mut host)?;
        self.status = host.state;
        if std::mem::take(&mut self.status.offer) {
            self.campaign.tell_campaign(0, 1)?;
            if !self.campaign.choices().map(|e| e.slot).eq([0]) {
                return Err(invalid("unexpected transport choice"));
            }
        }
        if self.selected && !self.returned {
            let mut host = Host {
                surface: true,
                state: self.status.clone(),
                world: w,
            };
            self.mission.tick(&mut host)?;
            self.status = host.state;
        }
        Ok(())
    }
}
