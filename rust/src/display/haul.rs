//! Show a collector's ordered source and a known delivery building. Never
//! predict a factory choice for a vehicle with several possible unloaders.
use super::{App, Command, scene};
use moon2510::world::Pos;

pub(super) struct Haul {
    pub source: Pos,
    pub delivery: Option<Pos>,
    pub carrier: bool,
}

impl Haul {
    pub fn target(&self, delivery: bool) -> Option<Pos> {
        if delivery {
            self.delivery
        } else {
            Some(self.source)
        }
    }

    pub fn label(&self, delivery: bool) -> &'static str {
        match (self.carrier, delivery) {
            (true, false) => "R MINE",
            (true, true) => "R REFINERY",
            (false, false) => "R DEPOSIT",
            (false, true) => "R FACTORY",
        }
    }

    pub fn blocked(&self, delivery: bool) -> Option<&'static str> {
        (delivery && self.delivery.is_none())
            .then_some("No single delivery site. Release Shift to see the source.")
    }
}

impl App {
    pub(super) fn selected_haul(&self) -> Option<Haul> {
        let (world, owner) = self.selection_frame()?;
        let id = self.single()?;
        let unit = world.unit(id)?;
        if unit.player() != owner || unit.layer() != self.camera.layer || unit.building().is_some()
        {
            return None;
        }
        let Command::Harvest { at, .. } = scene::dock_order(world, owner, id, &self.inputs)? else {
            return None;
        };
        let carrier = unit.is_carrier();
        let delivery = if carrier {
            world
                .carrier_refineries(owner)
                .find_map(|(mine, site)| (mine == at).then_some(site))
        } else {
            world.sole_unloader(owner)
        };
        Some(Haul {
            source: at,
            delivery,
            carrier,
        })
    }

    pub(super) fn show_haul(&mut self, route: Haul) {
        if let Some(at) = route.target(self.shift) {
            self.center_view([f32::from(at.x) + 0.5, f32::from(at.y) + 0.5]);
        } else {
            self.notice = route.blocked(self.shift).map(str::to_owned);
        }
    }
}
