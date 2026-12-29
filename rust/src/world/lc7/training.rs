//! TutorialLC shares the orbital delivery queue and power economy with LC7.
//! There is no research camp, scout flight or reinforcement wave here.
use super::*;

#[derive(Clone, Debug)]
pub(super) struct Training {
    pub(super) home: Pos,
    pub(super) enemy: Pos,
    pub(super) spare: Combat,
    pub(super) grants: u32,
    pub(super) helper: Option<UnitId>,
    pub(super) unlock: u8,
}

impl World {
    pub(crate) fn set_lc_tutorial(
        &mut self,
        starts: [Pos; 2],
        spare: Combat,
        plans: [OrbitPlan; 6],
        product: Product,
    ) -> Result<(), Error> {
        if self.scenario != Scenario::Skirmish
            || self.tick != 0
            || self.participants != 3
            || self.recipe.is_some()
            || self.last_id != 15
            || self.conquest_counts(LC) != (3, 0)
            || self.conquest_counts(ED) != (3, 9)
        {
            return Err(Error::InvalidProfile);
        }
        self.scenario = Scenario::Lc;
        self.credits = [0; 16];
        self.defender = Some(product);
        let [home, enemy] = starts;
        self.orbit = Some(Lc7 {
            training: Some(Training {
                home,
                enemy,
                spare,
                grants: 0,
                helper: None,
                unlock: 0,
            }),
            points: [home; 12],
            profiles: [spare; 3],
            plans,
            initial: self.last_id,
            delivered: [0; 6],
            pending: vec![],
            scouts: None,
            arrivals: 0,
            waves: BTreeMap::new(),
        });
        self.start_exploration(false)?;
        self.validate_lc(0)
    }
    fn training(&self) -> Option<&Training> {
        self.orbit.as_ref()?.training.as_ref()
    }
    pub fn tutorial_lc(&self) -> bool {
        self.training().is_some()
    }
    pub fn has_orbit(&self) -> bool {
        self.orbit.is_some()
    }
    pub fn tutorial_lc_home(&self) -> Option<Pos> {
        Some(self.training()?.home)
    }
    pub(crate) fn tutorial_lc_enemy(&self) -> Option<Pos> {
        Some(self.training()?.enemy)
    }
    pub fn training_grants(&self) -> u32 {
        self.training().map_or(0, |g| g.grants)
    }
    pub fn training_helper(&self) -> Option<UnitId> {
        self.training()?
            .helper
            .filter(|&id| self.unit(id).is_some())
    }
    pub(crate) fn unlock_lesson(&mut self, n: u8) {
        self.orbit
            .as_mut()
            .and_then(|r| r.training.as_mut())
            .expect("tutorial")
            .unlock = n;
    }
    pub(crate) fn training_unlock(&self) -> Option<u8> {
        Some(self.training()?.unlock)
    }
    pub(crate) fn training_delivered(&self, k: Orbital) -> u32 {
        self.orbit.as_ref().map_or(0, |r| r.delivered[k as usize])
    }
    pub fn orbital_unlocked(&self, k: Orbital) -> bool {
        self.orbit.is_some()
            && self.training_unlock().is_none_or(|n| {
                n >= match k {
                    Orbital::Controller => 1,
                    Orbital::Panel => 2,
                    Orbital::Battery => 3,
                    Orbital::Factory => 4,
                    Orbital::Mine => 5,
                    Orbital::Tower => u8::MAX,
                }
            })
    }
    pub(crate) fn training_rescue(&mut self) {
        let Some(g) = self.training() else { return };
        let Some(at) = self.shore_tiles(g.home, 1).into_iter().next() else {
            return;
        };
        let combat = g.spare;
        if self.require_spare_id().is_err() {
            return;
        }
        let Ok(id) = self.place(
            LC,
            at,
            Role::Vehicle {
                kind: VehicleKind::Profiled,
                order: Order::Idle,
                reload: 0,
                cargo: 0,
            },
        ) else {
            return;
        };
        self.apply_profile(id, combat);
        let lesson = self
            .orbit
            .as_mut()
            .and_then(|r| r.training.as_mut())
            .expect("training");
        lesson.grants += 1;
        lesson.helper = Some(id);
        self.refresh_vision();
    }
}

impl Training {
    pub(super) fn valid(&self, w: &World, r: &Lc7) -> bool {
        let n = self.grants;
        let t = w.tick;
        r.initial == 15
            && r.arrivals == 0
            && r.scouts.is_none()
            && r.waves.is_empty()
            && self.unlock <= 5
            && w.standable(self.home)
            && self.enemy.x < w.land.width()
            && self.enemy.y < w.land.height()
            && self.home != self.enemy
            && self.spare.valid(false)
            && self.spare.weapon.is_some()
            && u64::from(n) <= t.saturating_sub(754) / 51
            && (n == 0) == self.helper.is_none()
            && (n == 0 || w.units().all(|u| u.player != LC || u.id.get() > r.initial))
            && self.helper.is_none_or(|id| {
                id.get() > r.initial
                    && id.get() <= w.last_id
                    && w.unit(id).is_none_or(|u| {
                        u.combat == self.spare && u.player == LC && u.building().is_none()
                    })
            })
            && Orbital::ALL.into_iter().all(|k| {
                w.orbital_unlocked(k)
                    || r.delivered[k as usize] == 0 && !r.pending.iter().any(|(v, _, _)| *v == k)
            })
    }
}
