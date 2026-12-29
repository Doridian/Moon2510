//! Starting research buildings in the auxiliary maps, before any script or
//! construction changes. Player::add_lab is called from Building::switch_power,
//! independently of the campaign participation flags.

use super::{Archive, CampaignRuntime, invalid};
use crate::mission::{Location, PlacementKind};
use crate::parameters::{BasePower, Parameters};
use std::io;

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct BaseLab {
    pub level: u8,
    pub player: u8,
    pub at: Location,
    /// Initial percentage, independent of electronics damage.
    pub hp: u8,
    pub disabled: bool,
    /// Estimated opening supply at full daylight. See CampaignRuntime::starting_labs.
    pub powered: bool,
}

impl BaseLab {
    /// Per-level input to the research queue. Level zero (the live mission)
    /// is separate. Only powered labs belonging to this player contribute.
    pub fn counts(labs: &[Self], player: u8) -> [u16; 4] {
        let mut counts = [0u16; 4];
        for lab in labs {
            if lab.player == player && (1..=3).contains(&lab.level) && lab.powered {
                let n = &mut counts[usize::from(lab.level)];
                *n = n.saturating_add(1);
            }
        }
        counts
    }
}

impl CampaignRuntime<'_> {
    /// Enumerate all placed labs in level and mission file order, including
    /// inactive bases. Supply is an opening estimate using intact links, full
    /// daylight and mission order for competing consumers. Does not simulate
    /// battery discharge, runtime load shedding or subsequent power changes.
    pub fn starting_labs(
        &self,
        archive: &Archive,
        params: &Parameters,
    ) -> io::Result<Vec<BaseLab>> {
        if self.levels().iter().all(|l| l.level == 0) {
            return Ok(Vec::new());
        }
        self.base_home()
            .ok_or_else(|| invalid("unsupported auxiliary base layout"))?;
        let mut labs = Vec::new();
        for level in 1..=3 {
            let entry = self
                .campaign()
                .initial_levels()
                .iter()
                .find(|l| l.level == level)
                .and_then(|l| self.campaign().mission(l.slot))
                .ok_or_else(|| invalid("missing base registration"))?;
            let (mission, _) = archive.mission(&entry.mission_name)?;
            let mut sites = Vec::new();
            for (kind, u) in mission.units_by_kind(|k| params.kind(k)) {
                if kind != PlacementKind::Building {
                    continue;
                }
                // Bound the pairwise search for connected source groups.
                if sites.len() == 1024 {
                    return Err(invalid("too many base buildings"));
                }
                sites.push(Site {
                    at: u.at,
                    player: u.player,
                    hp: u.hp,
                    disabled: params.disabled_excess(&u.entry, u.electronics)? != 0,
                    parent: u.links[0],
                    power: params.base_power(&u.entry)?,
                });
            }
            labs.extend(estimate(level, &sites));
        }
        Ok(labs)
    }
}

#[derive(Clone, Copy)]
struct Site {
    at: Location,
    player: u8,
    hp: u8,
    disabled: bool,
    parent: Option<(u16, u16)>,
    power: BasePower,
}

impl Site {
    fn online(&self) -> bool {
        self.hp > 0 && !self.disabled
    }

    fn same_grid(&self, other: &Self) -> bool {
        self.player == other.player && self.at.layer == other.at.layer
    }

    // Building::reaches_power_building_at and reaches_consumer_at.
    fn reaches(&self, other: &Self, radius: u16) -> bool {
        let dx = u32::from(self.at.x.abs_diff(other.at.x));
        let dy = u32::from(self.at.y.abs_diff(other.at.y));
        self.same_grid(other) && dx.max(dy) + dx.min(dy) / 2 <= u32::from(radius)
    }

    fn supply(&self, sites: &[Site]) -> u32 {
        // Generator modules (22) and solar panels (23) are carried by
        // plants (1) and controllers (2), respectively.
        let extra = sites
            .iter()
            .filter(|s| {
                s.online()
                    && self.same_grid(s)
                    && s.parent == Some((self.at.x, self.at.y))
                    && matches!((self.power.purpose, s.power.purpose), (1, 22) | (2, 23))
            })
            .take(usize::from(self.power.carries))
            .map(|s| u32::from(s.power.output))
            .sum::<u32>();
        u32::from(self.power.output) + extra
    }
}

fn estimate(level: u8, sites: &[Site]) -> Vec<BaseLab> {
    // Pool plants, controllers and transmitters connected by source reach.
    // Keep consumers in file order and charge demand at most once per site.
    let mut sources: Vec<_> = sites
        .iter()
        .filter(|s| s.online() && matches!(s.power.purpose, 1..=3))
        .collect();
    let mut powered: Vec<_> = sites
        .iter()
        .map(|s| s.online() && s.power.demand == 0)
        .collect();
    while let Some(first) = sources.pop() {
        let mut grid = vec![first];
        let mut i = 0;
        while i < grid.len() {
            let source = grid[i];
            sources.retain(|s| {
                let linked = source.reaches(s, source.power.source_reach)
                    || s.reaches(source, s.power.source_reach);
                if linked {
                    grid.push(*s);
                }
                !linked
            });
            i += 1;
        }
        let mut left = grid.iter().map(|s| u64::from(s.supply(sites))).sum::<u64>();
        for (site, on) in sites.iter().zip(&mut powered) {
            let need = u64::from(site.power.demand);
            if site.online()
                && !*on
                && need <= left
                && grid.iter().any(|s| s.reaches(site, s.power.reach))
            {
                left -= need;
                *on = true;
            }
        }
    }
    sites
        .iter()
        .zip(powered)
        .filter(|(s, _)| s.power.purpose == 12)
        .map(|(s, powered)| BaseLab {
            level,
            player: s.player,
            at: s.at,
            hp: s.hp,
            disabled: s.disabled,
            powered,
        })
        .collect()
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::mission::Layer;

    fn site(x: u16, purpose: u32) -> Site {
        Site {
            at: Location {
                x,
                y: 0,
                layer: Layer::Surface,
            },
            player: 2,
            hp: 100,
            disabled: false,
            parent: None,
            power: BasePower {
                purpose,
                demand: if purpose == 12 { 50 } else { 0 },
                ..Default::default()
            },
        }
    }

    #[test]
    fn generator_relay_reach_electronics_and_load() {
        let mut plant = site(1, 1);
        plant.power.carries = 1;
        plant.power.source_reach = 5;
        let mut module = site(2, 22);
        module.parent = Some((1, 0));
        module.power.output = 50;
        let mut relay = site(6, 3);
        relay.power.reach = 4;
        let mut damaged = site(10, 12);
        damaged.hp = 25;
        let mut disabled = site(9, 12);
        disabled.disabled = true;
        let mut other = site(9, 12);
        other.player = 1;
        let mut lower = site(9, 12);
        lower.at.layer = Layer::Tunnel;
        let sites = [
            plant,
            module,
            relay,
            site(11, 12),
            disabled,
            other,
            lower,
            damaged,
            site(7, 12),
        ];
        let labs = estimate(3, &sites);
        assert_eq!(
            labs.iter().map(|l| l.powered).collect::<Vec<_>>(),
            [false, false, false, false, true, false]
        );
        assert_eq!(BaseLab::counts(&labs, 2), [0, 0, 0, 1]);
        assert_eq!(BaseLab::counts(&labs, 1), [0; 4]);
        assert!(labs[1].disabled);
        module.disabled = true;
        assert!(!estimate(2, &[plant, module, relay, damaged])[0].powered);
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_base_labs() -> io::Result<()> {
        let archive = Archive::open(&std::path::PathBuf::from(
            std::env::var_os("MOON_WD").unwrap(),
        ))?;
        let params = archive.parameters()?;
        for (name, home) in [
            ("campaignUCS_LS", 1),
            ("campaignED_LS", 2),
            ("campaignlc_ds", 3),
        ] {
            let script = archive.script(name)?;
            let mut run = CampaignRuntime::start(&script)?;
            if home != 1 {
                run.advance_to_choice(200)?;
            }
            let labs = run.starting_labs(&archive, &params)?;
            assert_eq!(labs.len(), 5);
            assert_eq!(
                labs,
                CampaignRuntime::restore(&script, &run.save())?.starting_labs(&archive, &params)?
            );
            for player in 1..=3 {
                let mut expected = [0; 4];
                expected[usize::from(player)] = if player == home { 3 } else { 1 };
                assert_eq!(BaseLab::counts(&labs, player), expected, "{name} {labs:?}");
            }
            if home == 1 {
                assert!(
                    labs.iter()
                        .any(|l| l.hp == 25 && l.player == 1 && !l.disabled && l.powered)
                );
            }
        }
        Ok(())
    }
}
