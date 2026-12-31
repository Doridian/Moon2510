//! Decorative map objects yield to gameplay on the displayed tick.
use super::{BTreeMap, Canvas, Layer, Player, Pos, View, World};
use crate::display::{
    facing::{Facing, placed_angle},
    models::{Models, Stage},
};

#[cfg(test)]
mod tests;

impl View {
    fn foliage_tiles(
        &self,
        c: &Canvas,
        world: &World,
        player: Player,
        sites: impl Iterator<Item = (Pos, u8, usize)>,
    ) -> BTreeMap<Pos, (u8, usize)> {
        let mut trees = BTreeMap::new();
        if self.layer != Layer::Surface || self.size < 16. {
            return trees;
        }
        let land = world.land();
        let border = land.border();
        for (at, angle, index) in sites {
            if !self.symbol_visible(c, (self.center(at), self.size))
                || !world.visible(player, at)
                || at.x < border
                || at.x >= land.width() - border
                || at.y < border
                || at.y >= land.height() - border
                || land.bridge(at.x, at.y).is_some()
                || land
                    .point(at.x, at.y)
                    .is_none_or(|p| p.water > p.height || p.resources != 0)
            {
                continue;
            }
            trees.insert(at, (angle, index));
        }
        if trees.is_empty() {
            return trees;
        }
        for unit in world.units().filter(|u| u.layer() == self.layer) {
            // A site may be visible even when its builder is hidden.
            for tile in world.visible_construction_tiles(player, unit) {
                trees.remove(&tile);
            }
            if !world.visible_unit(player, unit) {
                continue;
            }
            for tile in unit.tiles() {
                trees.remove(&tile);
            }
            // A moving hull overlaps up to four tiles. Include aircraft
            // lift in the projected bounds, even over an empty ground cell.
            if unit.airborne() || self.offsets.contains_key(&unit.id()) {
                let [dx, dy] = self.offsets.get(&unit.id()).copied().unwrap_or_default();
                let x = f32::from(unit.pos().x) + dx;
                let y = f32::from(unit.pos().y) + dy - f32::from(unit.altitude()) / 64.;
                for y in y.floor() as u16..=y.ceil() as u16 {
                    for x in x.floor() as u16..=x.ceil() as u16 {
                        trees.remove(&Pos { x, y });
                    }
                }
            }
        }
        trees
    }

    pub(super) fn foliage(&self, c: &mut Canvas, world: &World, player: Player, models: &Models) {
        for (at, (angle, index)) in self.foliage_tiles(c, world, player, models.foliage()) {
            let hull = placed_angle(angle);
            let rect = c.model_rect(self.center(at), self.size);
            let mut instance = models.meshes[index].instance(rect, Facing { hull, turret: hull });
            instance.stage = Stage::Foliage;
            instance.shadow = [0.; 4];
            c.placements
                .instances
                .entry(index)
                .or_default()
                .push(instance);
        }
    }
}
