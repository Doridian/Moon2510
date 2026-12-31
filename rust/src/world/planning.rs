//! Validate a batch locally without testing terrain outside the displayed fog.
//! The provisional world is private and cannot be stepped or saved.
use super::{Building, Command, Domain, Error, Layer, Player, Pos, Unit, UnitId, World};

pub struct OrderPreview<'a> {
    draft: World,
    viewer: Player,
    sight: Option<&'a World>,
}

impl World {
    /// Orders start at the confirmed boundary. During animation the player
    /// may still be seeing a frame with fewer explored cells.
    pub fn preview_orders<'a>(&self, viewer: Player, displayed: &'a World) -> OrderPreview<'a> {
        OrderPreview {
            draft: self.clone(),
            viewer,
            sight: displayed.planning_sight(),
        }
    }

    pub(crate) fn planning_sight(&self) -> Option<&Self> {
        (self.fog_enabled() && (self.generic_skirmish() || self.builder_skirmish())).then_some(self)
    }

    /// Both local clients offer construction only on a scouted footprint.
    /// Test the public bounds before converting signed offsets to tiles.
    /// Execution and bot planning retain their own placement checks.
    pub fn check_site_sight(
        &self,
        viewer: Player,
        building: Building,
        at: Pos,
    ) -> Result<(), Error> {
        if self.planning_sight().is_none() {
            return Ok(());
        }
        let shape = self
            .construction_footprint(building)
            .ok_or(Error::WrongUnitType)?;
        if !shape.fits(
            at,
            self.land.width(),
            self.land.height(),
            self.land.border(),
        ) {
            return Err(Error::Blocked);
        }
        if shape
            .tiles(at)
            .any(|p| !self.visible(viewer, p) || self.unknown_ground(viewer, p))
        {
            return Err(Error::UnscoutedSite);
        }
        Ok(())
    }

    /// Keep the public map limits. Never let an unknown surface corner
    /// decide whether a destination is offered by the local planner.
    pub(crate) fn unknown_ground(&self, viewer: Player, at: Pos) -> bool {
        let b = self.land.border();
        if !(b..self.land.width() - b).contains(&at.x)
            || !(b..self.land.height() - b).contains(&at.y)
        {
            return false;
        }
        // The last row or column of a borderless map has no complete
        // cell. No extra height sample can affect that anchor.
        if at.x + 1 == self.land.width() || at.y + 1 == self.land.height() {
            return !self.explored(viewer, at);
        }
        !self.explored_corners(viewer, at)
    }
}

impl OrderPreview<'_> {
    pub fn push(&mut self, command: Command) -> Result<(), Error> {
        if let Command::Construct { building, at, .. } = command
            && let Some(shown) = self.sight
        {
            shown.check_site_sight(self.viewer, building, at)?;
        }
        self.draft
            .issue_with_sight(self.viewer, command, self.sight)
    }

    /// Show how queued power switches affect the viewer's own buildings.
    pub fn powered(&self, id: UnitId) -> bool {
        self.unit(id).is_some_and(|u| u.player() == self.viewer) && self.draft.powered(id)
    }

    pub fn unit(&self, id: UnitId) -> Option<&Unit> {
        self.draft.unit(id)
    }
}

pub(super) fn provisional(sight: Option<&World>, unit: &Unit, to: Pos) -> bool {
    unit.layer == Layer::Surface
        && unit.domain() != Domain::Air
        && sight.is_some_and(|shown| shown.unknown_ground(unit.player, to))
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::land::Land;

    #[test]
    fn visible_wide_site_waits_for_the_far_corner_without_changing_execution() {
        let owner = Player(1);
        let at = Pos { x: 12, y: 12 };
        let peak = Pos { x: 16, y: 12 };
        let building = Building::Mine;
        for rise in [0, 180] {
            let mut bytes = vec![0; 32 + 7 * 32 * 32 + 4];
            bytes[0] = 32;
            bytes[4] = 32;
            bytes[32 + 2 * (12 * 32 + 16)] = rise;
            let mut w = World::new(Land::parse(&bytes, None).unwrap(), 12);
            w.spawn(Player(0), Pos { x: 28, y: 28 }).unwrap();
            let unit = w.spawn(owner, Pos { x: 11, y: 11 }).unwrap();
            let mut recipe = crate::world::tests::builder_recipe();
            let shape = crate::mesh::Footprint::decode(0x3000_000f).unwrap();
            recipe.buildings[building as usize].footprint = shape;
            w.set_builders(recipe).unwrap();
            w.enable_fog().unwrap();
            assert!(shape.tiles(at).all(|p| w.visible(owner, p)));
            assert!(!w.explored(owner, peak));
            let command = Command::Construct { unit, building, at };
            let expected = if rise == 0 {
                Ok(())
            } else {
                Err(Error::Blocked)
            };
            assert_eq!(w.clone().issue(owner, command), expected);
            assert_eq!(
                w.preview_orders(owner, &w).push(command),
                Err(Error::UnscoutedSite)
            );
            let shown = w.clone();
            w.show_player_area(peak, 4);
            assert_eq!(
                w.preview_orders(owner, &shown).push(command),
                Err(Error::UnscoutedSite)
            );
            assert_eq!(w.preview_orders(owner, &w).push(command), expected);
            assert_eq!(
                w.check_site_sight(owner, building, Pos { x: u16::MAX, y: 12 }),
                Err(Error::Blocked)
            );
        }
    }

    #[test]
    fn rally_checks_only_the_displayed_terrain_until_the_turn_boundary() {
        let mut world = World::new(Land::arena(), 12);
        let owner = Player(1);
        let start = Pos { x: 1, y: 2 };
        let site = world.spawn_factory(owner, start).unwrap();
        world.spawn(Player(0), Pos { x: 29, y: 12 }).unwrap();
        world.enable_fog().unwrap();
        let lake = Pos { x: 19, y: 10 };
        assert!(!world.standable(lake));
        assert!(!world.explored(owner, lake));
        let shown = world.clone();
        world.show_player_area(lake, 4);
        assert!(world.explored_corners(owner, lake));
        let rally = |at| Command::Rally {
            unit: site,
            to: Some(at),
        };
        let mut preview = world.preview_orders(owner, &shown);
        assert_eq!(preview.push(rally(start)), Err(Error::Blocked));
        assert_eq!(
            preview.push(rally(Pos { x: 32, y: 3 })),
            Err(Error::Blocked)
        );
        preview.push(rally(lake)).unwrap();
        let before = world.snapshot();
        assert_eq!(
            world.preview_orders(owner, &world).push(rally(lake)),
            Err(Error::Blocked)
        );
        assert_eq!(world.issue(owner, rally(lake)), Err(Error::Blocked));
        assert_eq!(world.snapshot(), before);
    }
}

#[cfg(test)]
mod attack_test;
