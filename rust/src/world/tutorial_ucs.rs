//! UCS training uses the same power and manufacturing ledger as the ED
//! tutorial. Its ore harvesters drive directly to a deposit and unload at
//! a refinery. Assistance in the first lessons is independent of ore sales.
use super::*;
const HUMAN: Player = Player(1);
const ED: Player = Player(0);

#[derive(Debug, Clone, Copy)]
pub(super) struct Training {
    pub home: Pos,
    pub target: Pos,
    pub assistance: u32,
    pub stage: u8,
    pub builder: Combat,
    pub replaced: u32,
    pub abandoned: [u32; 5],
}
impl Training {
    pub(super) fn write(self, bytes: &mut Vec<u8>) {
        for p in [self.home, self.target] {
            bytes.extend(p.x.to_le_bytes());
            bytes.extend(p.y.to_le_bytes());
        }
        bytes.push(self.stage);
        snapshot::write_combat(bytes, self.builder);
        for n in [self.assistance, self.replaced]
            .into_iter()
            .chain(self.abandoned)
        {
            bytes.extend(n.to_le_bytes());
        }
    }
    pub(super) fn read(r: &mut snapshot::Reader<'_>) -> Result<Self, Error> {
        let home = r.pos()?;
        let target = r.pos()?;
        let [stage] = r.take()?;
        let builder = r.combat()?;
        let mut word = || r.take().map(u32::from_le_bytes);
        let assistance = word()?;
        let replaced = word()?;
        let abandoned = [word()?, word()?, word()?, word()?, word()?];
        if !assistance.is_multiple_of(2000) || assistance > i32::MAX as u32 - 20000 || stage > 7 {
            return Err(Error::InvalidSnapshot);
        }
        Ok(Self {
            home,
            target,
            stage,
            builder,
            assistance,
            replaced,
            abandoned,
        })
    }
}
impl World {
    pub fn tutorial_ucs(&self) -> bool {
        self.training.is_some()
    }
    pub fn tutorial_ucs_target(&self) -> Option<Pos> {
        Some(self.training?.target)
    }
    pub(crate) fn tutorial_stage(&self) -> Option<u8> {
        Some(self.training?.stage)
    }
    pub(crate) fn set_tutorial_ucs(
        &mut self,
        id: UnitId,
        recipe: Recipe,
        home: Pos,
        target: Pos,
    ) -> Result<(), Error> {
        self.set_construction(id, recipe)?;
        if self.scenario != Scenario::Skirmish || !self.standable(home) || !self.standable(target) {
            return Err(Error::InvalidProfile);
        }
        self.training = Some(Training {
            home,
            target,
            stage: 0,
            builder: self.units[&id].combat,
            assistance: 0,
            replaced: 0,
            abandoned: [0; 5],
        });
        self.scenario = Scenario::TutorialUcs;
        self.register_air_roster()?;
        self.credits[..2].fill(20000);
        self.start_exploration(false)?;
        self.validate_training()
    }
    pub(crate) fn tutorial_stage_changed(&mut self, n: u8) {
        if let Some(t) = &mut self.training {
            t.stage = n;
        }
    }
    pub(super) fn training_unlocked(&self, kind: Building) -> bool {
        self.training.is_none_or(|s| {
            s.stage
                >= match kind {
                    Building::PowerPlant => 1,
                    Building::Base => 2,
                    Building::Refinery => 3,
                    Building::Factory => 6,
                    Building::Mine | Building::LandingZone | Building::Harbor | Building::Tower => {
                        u8::MAX
                    }
                }
        })
    }

    pub(crate) fn tutorial_assist(&mut self, replace: bool) {
        let Some(s) = self.training else {
            return;
        };
        if self.credits[1] < 2000 && s.assistance <= i32::MAX as u32 - 22000 {
            self.training.as_mut().expect("training").assistance += 2000;
            self.credits[1] += 2000;
        }
        if replace
            && !self.units().any(Unit::is_builder)
            && self.require_spare_id().is_ok()
            && let Some(at) = self.shore_tiles(s.home, 1).first().copied()
            && let Ok(id) = self.place(
                HUMAN,
                at,
                Role::Builder {
                    order: Order::Idle,
                    site: None,
                },
            )
        {
            self.apply_profile(id, s.builder);
            let s = self.training.as_mut().expect("training");
            s.replaced += 1;
            if let Some(kind) = self.accounts[1].cancelled.take() {
                s.abandoned[kind as usize] += 1;
            }
            self.refresh_vision();
        }
    }

    pub(super) fn validate_training(&self) -> Result<(), Error> {
        let bad = Error::InvalidSnapshot;
        self.validate_air_roster(self.last_id)?;
        let s = self.training.ok_or(bad)?;
        let r = self.recipe.ok_or(bad)?;
        if self.scenario != Scenario::TutorialUcs
            || self.participants != 3
            || !self.standable(s.home)
            || !self.standable(s.target)
            || !s.builder.valid(false)
            || s.builder.weapon.is_some()
            || self.credits[0] != 20000
            || self.income[0] != 0
            || u64::from(s.replaced) > self.tick.saturating_sub(673) / 51
            || s.replaced > self.lost_units()
            || u64::from(s.assistance / 2000) > self.tick.saturating_sub(673) / 51
            || s.abandoned.iter().map(|&v| u64::from(v)).sum::<u64>() > u64::from(s.replaced)
            || r.plan(Building::Mine).footprint != r.plan(Building::Refinery).footprint
            || self.units().any(|u| {
                u.is_builder() && u.combat != s.builder
                    || u.player == ED
                        && !(matches!(
                            u.role,
                            Role::Vehicle {
                                kind: VehicleKind::Profiled,
                                cargo: 0,
                                ..
                            } | Role::Outpost { dormant: false, .. }
                        ))
            })
            || Building::ALL.into_iter().any(|b| {
                !self.training_unlocked(b) && self.accounts[1].building_orders[b as usize] != 0
            })
        {
            return Err(bad);
        }
        Ok(())
    }
}
#[cfg(test)]
mod tests {
    use super::*;
    use crate::{
        session::Session,
        turns::{Host, MachineId, OrderSource},
    };

    fn game() -> Session {
        let mut world = World::new(Land::flat(32, 32).unwrap(), 12);
        let r = crate::world::tests::builder_recipe();
        let home = Pos { x: 5, y: 5 };
        let target = Pos { x: 7, y: 5 };
        world
            .spawn_profile(ED, target, r.vehicle.combat, 100)
            .unwrap();
        let id = world
            .spawn_profile(HUMAN, home, r.carrier.combat, 100)
            .unwrap();
        Session::start_tutorial_ucs(world, id, r, home, target).unwrap()
    }

    #[test]
    #[ignore = "release cross-platform tutorial replay"]
    fn tutorial_ucs_interchange() {
        let end = crate::interchange::mission(game(), "tutorialucs", 620);
        assert!(
            end.world()
                .construction_cost(Building::PowerPlant)
                .is_some()
        );
        assert_eq!(end.world().construction_cost(Building::Mine), None);
    }

    #[test]
    fn replacement_arrives_at_first_failed_plant_poll_after_reload() {
        let mut game = game();
        let builder = game.world().units().find(|u| u.is_builder()).unwrap().id();
        let attacker = game
            .world()
            .units()
            .find(|u| u.player() == ED)
            .unwrap()
            .id();
        assert_eq!(game.world().construction_cost(Building::PowerPlant), None);
        while game.world().tick() < 725 {
            let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
            if game.world().tick() == 0 {
                let mut commands =
                    OrderSource::new(MachineId(0), game.next_sequences()[0]).unwrap();
                host.submit(
                    commands
                        .issue(Command::Attack {
                            unit: attacker,
                            target: builder,
                        })
                        .unwrap(),
                )
                .unwrap();
            }
            game.advance(host.seal().unwrap()).unwrap();
            if game.world().tick() == 720 {
                assert!(!game.world().units().any(Unit::is_builder));
                game = Session::restore(game.world().land().clone(), &game.save()).unwrap();
                game.capture_frames();
            }
        }
        assert!(!game.frame(2).units().any(Unit::is_builder));
        assert!(game.frame(3).units().any(Unit::is_builder));
        let restored = Session::restore(game.world().land().clone(), &game.save()).unwrap();
        assert_eq!(restored.save(), game.save());
    }
}
