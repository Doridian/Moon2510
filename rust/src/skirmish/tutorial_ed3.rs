//! The campaign offers exactly one mission. Use the builder and its
//! ordinary landing site, then accept the transfer after the first poll.
use super::{Building, Command, Player, World, layout};
use crate::objective::TutorialEd3;
pub fn tutorial_ed3_orders(w: &World, p: Player, lesson: TutorialEd3) -> Vec<Command> {
    if p != Player(1) || !w.tutorial_ed3() {
        return Vec::new();
    }
    let Some(u) = w.units().find(|u| u.is_builder()) else {
        return Vec::new();
    };
    let unit = u.id();
    if lesson.goals()[0] == 1 {
        return vec![Command::Dispatch { unit }];
    }
    let building = Building::Base;
    if u.construction().is_none()
        && w.landing_zone().is_none()
        && let Some(at) = layout::placement(w, u, building)
    {
        return vec![Command::Construct { unit, at, building }];
    }
    Vec::new()
}
