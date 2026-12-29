//! Opening pads and the credit-only home route for ED4.
use super::{Archive, CampaignRuntime, Layer, invalid, io};
use crate::{mission::Placement, parameters::Parameters, world::Pos};

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Ed4Transport {
    /// Credits per flight (src/transport.cpp).
    pub cap: u32,
    /// Inter-level leg only. The world omits vertical flight and pad animations.
    pub travel_ticks: u16,
    pub home_pad: Pos,
    pub surface_pad: Pos,
}

impl CampaignRuntime<'_> {
    /// Resolve the active registration and original opening placements.
    /// Availability of the live surface pad is checked during play.
    pub fn ed4_transport(&self, data: &Archive) -> io::Result<Ed4Transport> {
        let campaign = self.campaign();
        let home = self
            .levels()
            .iter()
            .find(|l| l.level == 2 && l.active && l.player == Some(2) && l.slot == 31)
            .filter(|_| self.base_home() == Some(2))
            .and_then(|l| campaign.mission(l.slot))
            .ok_or_else(|| invalid("ED home base is not active"))?;
        let surface = campaign
            .mission(4)
            .filter(|m| {
                m.mission_name.eq_ignore_ascii_case("!ds_edmission4")
                    && m.script_name.eq_ignore_ascii_case(r"ED\Missions\LS_ED_M04")
            })
            .ok_or_else(|| invalid("expected ED4 mission registration"))?;
        let travel_ticks = self
            .surface_travel_ticks(surface.slot, 2)
            .filter(|&ticks| ticks == 60)
            .ok_or_else(|| invalid("missing or unsupported active ED4 route"))?;
        let params = data.parameters()?;
        if !params.has_ed_transport() {
            return Err(invalid("expected ED landing zone linked to EDUTA1"));
        }
        let pad = |name: &str| {
            let (mission, _) = data.mission(name)?;
            landing(&params, mission.placements())
        };
        Ok(Ed4Transport {
            cap: 5000,
            travel_ticks: travel_ticks as u16,
            home_pad: pad(&home.mission_name)?,
            surface_pad: pad(&surface.mission_name)?,
        })
    }
}

fn landing(params: &Parameters, placements: &[Placement]) -> io::Result<Pos> {
    let mut pads = placements.iter().filter(|p| {
        p.player == 2 && p.at.layer == Layer::Surface && p.entry.eq_ignore_ascii_case("EDBLZ")
    });
    let p = pads
        .next()
        .ok_or_else(|| invalid("missing ED landing zone"))?;
    if pads.next().is_some() || p.hp != 100 || params.disabled_excess(&p.entry, p.electronics)? != 0
    {
        return Err(invalid("expected one intact ED landing zone"));
    }
    Ok(Pos {
        x: p.at.x,
        y: p.at.y,
    })
}

#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_ed4_transport() -> io::Result<()> {
        let root = std::env::var_os("MOON_WD").unwrap();
        let data = Archive::open(std::path::Path::new(&root))?;
        let campaign = data.script("campaignED_LS")?;
        let mut game = CampaignRuntime::start(&campaign)?;
        game.advance_to_choice(200)?;
        for slot in 1..=3 {
            game.select(slot)?;
            assert!(game.ed4_transport(&data).is_err());
            game.tell_campaign(slot as i32, 1)?;
            match slot {
                1 => game.finish_ed1()?,
                2 => game.finish_ed2(2500)?,
                _ => game.finish_ed3(3250)?,
            }
            game.advance_to_choice(200)?;
        }
        assert!(game.ed4_transport(&data).is_err());
        game.select(4)?;
        let route = game.ed4_transport(&data)?;
        assert_eq!(
            route,
            Ed4Transport {
                cap: 5000,
                travel_ticks: 60,
                home_pad: Pos { x: 32, y: 30 },
                surface_pad: Pos { x: 144, y: 29 }
            }
        );
        let mut restored = CampaignRuntime::restore(&campaign, &game.save())?;
        assert_eq!(restored.ed4_transport(&data)?, route);
        restored.tell_campaign(4, 1)?;
        assert!(restored.ed4_transport(&data).is_err());
        game.tell_campaign(4, 2)?;
        assert!(game.ed4_transport(&data).is_err());
        let params = data.parameters()?;
        let (home, _) = data.mission("!ds_edmainbase")?;
        let pad = home
            .placements()
            .iter()
            .find(|p| p.entry == "EDBLZ")
            .unwrap();
        assert!(landing(&params, &[pad.clone(), pad.clone()]).is_err());
        let mut bad = pad.clone();
        bad.electronics = 100;
        assert!(landing(&params, &[bad]).is_err());
        Ok(())
    }
}
