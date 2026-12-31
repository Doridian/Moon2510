//! The barrels on a linked vehicle fire together. Both the remaining stock
//! and the cost are per barrel, so the gun count cancels for volleys left.
use super::{Player, TRAVEL_COLUMNS, Unit};

pub(super) struct Magazine {
    left: u16,
    capacity: u16,
    cost: u16,
    guns: u8,
    shared: bool,
}

impl Magazine {
    pub(super) fn inspect(unit: &Unit, viewer: Player) -> Option<Self> {
        if unit.player() != viewer || unit.building().is_some() {
            return None;
        }
        let cost = unit.placed_ammo_cost().filter(|&cost| cost > 1)?;
        let (left, capacity) = unit.placed_ammo()?;
        Some(Self {
            left,
            capacity,
            cost,
            guns: unit.linked_guns(),
            shared: unit.shared_anti_air(),
        })
    }

    pub(super) fn mounts(&self) -> String {
        if self.guns > 1 {
            format!("{} GUNS x {} RDS", self.guns, self.cost)
        } else {
            format!("{} RDS/VOLLEY", self.cost)
        }
    }

    pub(super) fn travel(
        &self,
        reload: u8,
        aim: u8,
        [elapsed, straight, diagonal]: [u16; 3],
    ) -> String {
        let label = if self.guns > 1 { "AMMO/GUN" } else { "AMMO" };
        let ready = match self.left / self.cost {
            0 => "EMPTY".to_owned(),
            1 => "1 VOLLEY".to_owned(),
            n => format!("{n} VOLLEYS"),
        };
        let mut line = format!("{label} {}/{} {ready}", self.left, self.capacity);
        for (name, ticks) in [("R", reload), ("AIM", aim)] {
            if ticks > 0 {
                line.push_str(&format!(" {name}{ticks}T"));
            }
        }
        line.push_str(&format!(" STEP{elapsed}T"));
        // Even for 255-round belts and maximum clocks the count fits
        // beside the progress bar with the shorter volley label.
        if line.len() > TRAVEL_COLUMNS {
            line = line.replace("VOLLEYS", "VOL");
        }
        let role = if self.shared { "SHARED " } else { "GROUND " };
        if role.len() + line.len() <= TRAVEL_COLUMNS {
            line.insert_str(0, role);
        }
        let thresholds = format!(" S{straight} D{diagonal}");
        if line.len() + thresholds.len() <= TRAVEL_COLUMNS {
            line.push_str(&thresholds);
        }
        line
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::display::scene::travel_label;

    #[test]
    fn synchronized_guns_use_per_barrel_stock_and_complete_volleys() {
        let mut belt = Magazine {
            left: 100,
            capacity: 100,
            cost: 2,
            guns: 4,
            shared: true,
        };
        assert_eq!(belt.mounts(), "4 GUNS x 2 RDS");
        assert!(
            belt.travel(0, 0, [0, 8, 11])
                .contains("SHARED AMMO/GUN 100/100 50 VOLLEYS")
        );
        belt.guns = 1;
        belt.shared = false;
        belt.left = 3;
        assert_eq!(belt.mounts(), "2 RDS/VOLLEY");
        assert!(
            belt.travel(0, 0, [0, 8, 11])
                .contains("GROUND AMMO 3/100 1 VOLLEY ")
        );
        belt.left = 1;
        assert!(belt.travel(0, 0, [0, 8, 11]).contains("1/100 EMPTY"));
    }

    #[test]
    fn full_clocks_and_stock_fit_beside_the_travel_gauge() {
        for left in [0, 1, 2, 3, 10, 100, 255] {
            let belt = Magazine {
                left,
                capacity: 255,
                cost: 2,
                guns: 4,
                shared: true,
            };
            let line = belt.travel(u8::MAX, u8::MAX, [u16::MAX; 3]);
            assert!(line.len() <= TRAVEL_COLUMNS, "{line}");
            assert!(line.contains("AMMO/GUN"), "{line}");
            assert!(line.contains("R255T AIM255T STEP65535T"), "{line}");
        }
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_preplaced_volley_counts_are_private_even_on_allied_teams() -> crate::Result<()> {
        let data = crate::archive(std::env::var("MOON_WD")?)?;
        let (mission, land) = data.mission("marevaporum")?;
        let placement = crate::Deployment::read(land, &mission, &data.parameters()?, 12)?;
        let players = u8::try_from(placement.slots().len())?;
        let vaporum = placement.start(players)?;
        let nectaris = crate::terminal::placed_magazines()?;
        for (game, expected) in [(nectaris, [15, 15, 3]), (vaporum, [12, 6, 0])] {
            let world = game.world();
            let mut counts = [0_usize; 3];
            for unit in world.units().filter(|u| u.building().is_none()) {
                let Some((left, _)) = unit.placed_ammo() else {
                    continue;
                };
                let multi = unit.linked_guns() > 1;
                let two = unit.placed_ammo_cost() == Some(2);
                counts[0] += 1;
                counts[1] += usize::from(two);
                counts[2] += usize::from(multi);
                for viewer in world.players() {
                    let own = viewer == unit.player();
                    let line = travel_label(unit, viewer, [0, 8, 11]);
                    assert!(line.len() <= TRAVEL_COLUMNS, "{line}");
                    assert_eq!(line.contains("AMMO"), own, "{line}");
                    assert_eq!(line.contains("/GUN"), own && multi, "{line}");
                    assert_eq!(
                        line.contains(&format!("{} VOLLEYS", left / 2)),
                        own && two,
                        "{line}"
                    );
                    assert_eq!(Magazine::inspect(unit, viewer).is_some(), own && two);
                }
            }
            assert_eq!(counts, expected);
        }
        Ok(())
    }
}
