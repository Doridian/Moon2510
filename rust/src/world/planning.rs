//! Validate a batch locally without testing terrain outside the displayed fog.
//! The provisional world is private and cannot be stepped or saved.
use super::{Command, Domain, Error, Layer, Player, Pos, Unit, UnitId, World};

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
        self.draft
            .issue_with_sight(self.viewer, command, self.sight)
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
