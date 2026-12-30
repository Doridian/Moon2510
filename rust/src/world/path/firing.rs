//! A targeting pass shares one map per movement domain. Vehicles may
//! move out of the way, but visible structures divide the terrain.
use super::{Domain, Unit, World};
use crate::mesh::Footprint;
use crate::world::{Pos, Scenario};
use std::collections::{BTreeMap, BTreeSet};

pub(crate) struct FiringRegions<'a> {
    world: &'a World,
    labels: Vec<u32>,
    reserved: BTreeMap<Pos, ()>,
    banks: BTreeMap<u32, Vec<Pos>>,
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
            reserved: movers,
            banks: BTreeMap::new(),
        }
    }
}

impl FiringRegions<'_> {
    /// Neither side has a shot yet. Approach a bank from which a stock
    /// gun can hit a tile in the opposing vehicles' movement region.
    pub(crate) fn reserve_bank(&mut self, actor: &Unit) -> Option<Pos> {
        if !actor.arena_gun() || actor.domain() != Domain::Ground || self.world.fog_enabled() {
            return None;
        }
        let world = self.world;
        let labels = &self.labels;
        let home = labels[world.index(actor.pos)];
        if home == 0 {
            return None;
        }
        let tiles = self.banks.entry(home).or_insert_with(|| {
            let enemies: BTreeSet<_> = world
                .visible_units_on(actor.player, actor.layer)
                .filter(|u| u.arena_gun() && world.hostile(actor.player, u.player))
                .map(|u| labels[world.index(u.pos)])
                .filter(|&label| label != 0 && label != home)
                .collect();
            let mut tiles = Vec::new();
            if enemies.is_empty() {
                return tiles;
            }
            let land = world.land();
            let width = usize::from(land.width());
            let r = actor.weapon_range().tiles();
            for (i, &label) in labels.iter().enumerate() {
                if label != home {
                    continue;
                }
                let x = (i % width) as u16;
                let y = (i / width) as u16;
                // Cardinal neighbours are in the same region unless
                // blocked. Only inspect the perimeter for a firing lane.
                if !(x > 0 && labels[i - 1] == 0
                    || x + 1 < land.width() && labels[i + 1] == 0
                    || y > 0 && labels[i - width] == 0
                    || y + 1 < land.height() && labels[i + width] == 0)
                {
                    continue;
                }
                let from = Pos { x, y };
                let faces_enemy = (y.saturating_sub(r)..=(y + r).min(land.height() - 1)).any(|y| {
                    (x.saturating_sub(r)..=(x + r).min(land.width() - 1)).any(|x| {
                        let at = Pos { x, y };
                        enemies.contains(&labels[world.index(at)]) && actor.reaches_from(from, at)
                    })
                });
                if faces_enemy {
                    tiles.push(from);
                }
            }
            tiles
        });
        let to = tiles
            .iter()
            .copied()
            .filter(|at| *at == actor.pos || !self.reserved.contains_key(at))
            .min_by_key(|at| {
                (
                    actor.pos.x.abs_diff(at.x) + actor.pos.y.abs_diff(at.y),
                    at.y,
                    at.x,
                )
            })?;
        self.reserved.insert(to, ());
        Some(to)
    }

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
