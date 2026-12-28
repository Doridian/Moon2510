//! A targeting pass shares one map per movement domain. Vehicles may
//! move out of the way, but visible structures divide the terrain.
use super::{Unit, World};
use crate::mesh::Footprint;
use crate::world::{Pos, Scenario};
use std::collections::BTreeMap;

pub(crate) struct FiringRegions<'a> {
    world: &'a World,
    labels: Vec<u32>,
}

impl World {
    pub(crate) fn generic_skirmish(&self) -> bool {
        self.scenario == Scenario::Skirmish
    }

    pub(crate) fn firing_regions(&self, actor: &Unit) -> FiringRegions<'_> {
        let movers: BTreeMap<_, _> = self
            .visible_units_on(actor.player, actor.layer)
            .filter(|u| {
                u.building().is_none()
                    && (!u.airborne() || actor.is_aircraft())
                    && self.can_stand(actor, u.pos)
            })
            .map(|u| (u.pos, ()))
            .collect();
        let mut labels = vec![0; self.land.points().len()];
        for (i, region) in self
            .movement_regions_for(actor.domain(), actor.player, &movers)
            .into_iter()
            .enumerate()
        {
            for at in region {
                labels[self.index(at)] = i as u32 + 1;
            }
        }
        FiringRegions {
            world: self,
            labels,
        }
    }
}

impl FiringRegions<'_> {
    pub(crate) fn reaches(&self, actor: &Unit, target: &Unit) -> bool {
        let label = self.labels[self.world.index(actor.pos)];
        // A mobile target in the same component can at least be
        // approached to an adjacent tile, inside even minimum range.
        if self.labels[self.world.index(target.pos)] == label {
            return true;
        }
        let land = self.world.land();
        // A rotated 4x4 mask can extend three cells from its anchor.
        let r = actor.range_against(target).tiles()
            + if target.footprint() == Footprint::SINGLE {
                0
            } else {
                3
            };
        let at = target.pos;
        for y in at.y.saturating_sub(r)..=(at.y + r).min(land.height() - 1) {
            for x in at.x.saturating_sub(r)..=(at.x + r).min(land.width() - 1) {
                let pos = Pos { x, y };
                if self.labels[self.world.index(pos)] == label
                    && actor.reaches_target_from(pos, target)
                {
                    return true;
                }
            }
        }
        false
    }
}
