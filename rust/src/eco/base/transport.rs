//! Inter-level routes for installed and player-built landing zones, plus the ED home carrier inventory.
use super::{Archive, CampaignRuntime, Layer, invalid, io};
use crate::{
    mission::{Mission, Placement},
    parameters::Parameters,
    world::{Building, Player, Pos, Product, Unit, World},
};

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct TransportRoute {
    /// Credits per flight (src/transport.cpp).
    pub cap: u32,
    /// Inter-level leg only. The world omits vertical flight and pad animations.
    pub travel_ticks: u16,
    pub home_pad: Pos,
    pub surface_pad: Pos,
}

pub type Ed4Transport = TransportRoute;

/// Archive-side eligibility for a credit flight. The destination is a live
/// building in the match, so the caller must also check the surface pad.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct ConstructedTransport {
    pub cap: u32,
    pub travel_ticks: u16,
    pub home_pad: Pos,
}

struct Registration<'a> {
    side: u8,
    slot: u32,
    mission: &'a str,
    script: &'a str,
}

const ED4: Registration<'static> = Registration {
    side: 2,
    slot: 4,
    mission: "!ds_edmission4",
    script: r"ED\Missions\LS_ED_M04",
};

const UCS7: Registration<'static> = Registration {
    side: 1,
    slot: 7,
    mission: "!ds_ucsmission7",
    script: r"UCS\Missions\LS_UCS_M07",
};

/// A carrier's permanent home identity is its zero-based index among all
/// mission placements, not its index among carriers or its surface unit ID.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct HomeCarrier {
    pub placement: u32,
    pub at: Pos,
    pub hp: u16,
    pub(crate) product: Product,
}

impl HomeCarrier {
    pub fn max_hp(&self) -> u16 {
        self.product.combat.max_hp
    }

    /// Profile comparison only. Check the issued unit ID separately.
    pub fn matches(&self, unit: &Unit) -> bool {
        unit.is_carrier() && unit.matches_combat(self.product.combat)
    }

    pub fn matches_recipe(&self, world: &World) -> bool {
        (world.ed4()
            || world.ed_campaign() && world.construction_cost(Building::LandingZone).is_some())
            && world
                .recipe_for(Player(1))
                .is_some_and(|r| r.carrier == self.product)
    }
}

impl CampaignRuntime<'_> {
    /// Resolve the active registration and original opening placements.
    /// Availability of the live surface pad is checked during play.
    pub fn ed4_transport(&self, data: &Archive) -> io::Result<Ed4Transport> {
        self.route(data, ED4).map(|(route, _, _)| route)
    }

    /// Resolve the active UCS home-to-surface credit route.
    pub fn ucs7_transport(&self, data: &Archive) -> io::Result<TransportRoute> {
        self.route(data, UCS7).map(|(route, _, _)| route)
    }

    /// Check a route to a player-built pad on the current campaign surface.
    /// A level's building permission cannot be inherited from its home base.
    pub fn constructed_transport(
        &self,
        data: &Archive,
        slot: u32,
    ) -> io::Result<ConstructedTransport> {
        self.constructed_route(data, slot)
            .map(|(route, _, _)| route)
    }

    /// Original ED inventory only. Placement IDs are shared across every
    /// surface, including ED4. The campaign ledger determines availability.
    pub fn constructed_home_carriers(
        &self,
        data: &Archive,
        slot: u32,
    ) -> io::Result<[HomeCarrier; 2]> {
        if self.base_home() != Some(2) {
            return Err(invalid("carrier transfers require the ED home base"));
        }
        let (_, params, home) = self.constructed_route(data, slot)?;
        home_carriers(&params, &home)
    }

    fn constructed_route(
        &self,
        data: &Archive,
        slot: u32,
    ) -> io::Result<(ConstructedTransport, Parameters, Mission)> {
        let (side, faction) = match (self.base_home(), slot) {
            (Some(1), 3 | 4 | 6) => (1, "UCS"),
            (Some(2), 2 | 5 | 6 | 8..=10) => (2, "ED"),
            _ => return Err(invalid("no constructed transport route for this surface")),
        };
        let script_name = format!(r"{faction}\Missions\LS_{faction}_M{slot:02}");
        let registration = Registration {
            side,
            slot,
            mission: &format!("!ds_{faction}mission{slot}"),
            script: &script_name,
        };
        let (route, params, home, surface) = self.endpoints(data, registration)?;
        let pad = params.transport_pad(side)?;
        if surface.placements().iter().any(|p| {
            p.player == side && p.at.layer == Layer::Surface && p.entry.eq_ignore_ascii_case(pad)
        }) {
            return Err(invalid("unexpected preplaced landing zone"));
        }
        let script = data.script(&format!("Scripts/Campaigns/{script_name}"))?;
        let opening = super::startup::audit_with_assets(&script, &surface, &params, data)?;
        if opening.building_enabled(&script, side, pad)? != Some(true) {
            return Err(invalid("surface does not allow a landing zone"));
        }
        // The mission flag cannot substitute for a supported PAR plan.
        if side == 1 {
            params.ucs_landing()?;
        } else {
            params.ed_landing()?;
        }
        Ok((route, params, home))
    }

    /// Original inventory only. A shipment ledger must account for transfers
    /// already made, including any losses, to prevent issuing a carrier twice.
    pub fn ed4_home_carriers(&self, data: &Archive) -> io::Result<[HomeCarrier; 2]> {
        let (_, params, home) = self.route(data, ED4)?;
        home_carriers(&params, &home)
    }

    fn route(
        &self,
        data: &Archive,
        registration: Registration<'_>,
    ) -> io::Result<(TransportRoute, Parameters, Mission)> {
        let side = registration.side;
        let (source, params, home, surface) = self.endpoints(data, registration)?;
        let route = TransportRoute {
            cap: source.cap,
            travel_ticks: source.travel_ticks,
            home_pad: source.home_pad,
            surface_pad: landing(&params, side, surface.placements())?,
        };
        Ok((route, params, home))
    }

    fn endpoints(
        &self,
        data: &Archive,
        registration: Registration<'_>,
    ) -> io::Result<(ConstructedTransport, Parameters, Mission, Mission)> {
        let Registration {
            side,
            slot,
            mission,
            script,
        } = registration;
        let campaign = self.campaign();
        // base_home verifies the original owner, level, mission and script
        // names of all three bases. Also require this home to be active now.
        let home = self
            .levels()
            .iter()
            .find(|l| {
                l.level == side
                    && l.active
                    && l.player == Some(side)
                    && l.slot == 29 + u32::from(side)
            })
            .filter(|_| self.base_home() == Some(side))
            .and_then(|l| campaign.mission(l.slot))
            .ok_or_else(|| invalid("expected an active campaign home base"))?;
        let surface = campaign
            .mission(slot)
            .filter(|m| {
                m.mission_name.eq_ignore_ascii_case(mission)
                    && m.script_name.eq_ignore_ascii_case(script)
            })
            .ok_or_else(|| invalid("unexpected transport mission registration"))?;
        let travel_ticks = self
            .surface_travel_ticks(surface.slot, side)
            .filter(|&ticks| ticks == i32::from(crate::world::CARGO_TRAVEL_TICKS))
            .ok_or_else(|| invalid("missing or unsupported active transport route"))?;
        let params = data.parameters()?;
        let (home, _) = data.mission(&home.mission_name)?;
        let (surface, _) = data.mission(&surface.mission_name)?;
        let route = ConstructedTransport {
            cap: crate::world::CARGO_CAPACITY_CREDITS,
            travel_ticks: travel_ticks as u16,
            home_pad: landing(&params, side, home.placements())?,
        };
        Ok((route, params, home, surface))
    }
}

fn home_carriers(params: &Parameters, home: &Mission) -> io::Result<[HomeCarrier; 2]> {
    if home.skipped_objects() != 0 {
        return Err(invalid("incomplete ED home placements"));
    }
    carriers(params, home.placements())
}

fn carriers(params: &Parameters, placements: &[Placement]) -> io::Result<[HomeCarrier; 2]> {
    let (hull, arm) = params.ed_vehicle_design(true)?;
    if !hull.eq_ignore_ascii_case("EDUOH1") || !arm.eq_ignore_ascii_case("EDSCA1") {
        return Err(invalid("unsupported ED carrier recipe"));
    }
    let product = params.ed_recipe()?.carrier;
    let mut selected = placements.iter().enumerate().filter(|(_, p)| {
        p.player == 2
            && p.at.layer == Layer::Surface
            && p.entry.eq_ignore_ascii_case(hull)
            && matches!(p.parts.as_slice(), [part] if part.eq_ignore_ascii_case(arm))
    });
    let mut next = || {
        let (index, p) = selected
            .next()
            .ok_or_else(|| invalid("missing ED home carrier"))?;
        if p.hp != 100
            || p.electronics != 0
            || p.shield != -1
            || p.links != [None, None]
            || params.placed_combat(p)? != product.combat
        {
            return Err(invalid("ED home carrier differs from the factory profile"));
        }
        Ok(HomeCarrier {
            placement: u32::try_from(index)
                .map_err(|_| invalid("ED home placement index overflow"))?,
            at: Pos {
                x: p.at.x,
                y: p.at.y,
            },
            hp: product.combat.max_hp,
            product,
        })
    };
    let pair = [next()?, next()?];
    if selected.next().is_some() || pair[0].at == pair[1].at {
        return Err(invalid("expected exactly two distinct ED home carriers"));
    }
    Ok(pair)
}

fn landing(params: &Parameters, side: u8, placements: &[Placement]) -> io::Result<Pos> {
    let name = params.transport_pad(side)?;
    let mut pads = placements.iter().filter(|p| {
        p.player == side && p.at.layer == Layer::Surface && p.entry.eq_ignore_ascii_case(name)
    });
    let p = pads
        .next()
        .ok_or_else(|| invalid("missing transport landing zone"))?;
    if pads.next().is_some() || p.hp != 100 || params.disabled_excess(&p.entry, p.electronics)? != 0
    {
        return Err(invalid("expected one intact transport landing zone"));
    }
    Ok(Pos {
        x: p.at.x,
        y: p.at.y,
    })
}

#[cfg(test)]
mod tests {
    use super::*;
    fn check_carriers(data: &Archive, manifest: [HomeCarrier; 2]) -> io::Result<()> {
        use crate::session::Session;

        let params = data.parameters()?;
        let (map, land) = data.mission("!ds_edmission4")?;
        let surface = Session::ed4(land, &map, &params, data, 12)?;
        let home = data.mission("!ds_edmainbase")?.0;
        let placed = home.placements();
        for (entry, (index, x)) in manifest.into_iter().zip([(259, 21), (260, 22)]) {
            let p = &placed[index];
            assert_eq!(entry.placement, index as u32);
            assert_eq!(entry.at, Pos { x, y: 38 });
            assert_eq!((entry.hp, entry.max_hp()), (450, 450));
            assert_eq!(entry.product.combat, params.placed_combat(p)?);
            assert!(entry.matches_recipe(surface.world()));
        }
        // Index 319 is another EDUOH1 carrying EDREPAIR2, not ore.
        let [first, second, repair] = [259, 260, 319].map(|i| placed[i].clone());
        assert!(carriers(&params, &[first.clone(), repair.clone()]).is_err());
        assert!(carriers(&params, &[first.clone(), second.clone(), first.clone()]).is_err());
        let mut bad = second.clone();
        bad.hp = 50;
        assert!(carriers(&params, &[first.clone(), bad]).is_err());
        let items = carriers(&params, &[second, repair, first])?;
        assert_eq!(items.map(|c| c.placement), [0, 2]);
        assert_eq!(items.map(|c| c.at), [manifest[1].at, manifest[0].at]);
        // ED6 starts with the same production vehicles already deployed.
        let (map, land) = data.mission("!ds_edmission6")?;
        let other = Session::ed6(land, &map, &params, data, 12)?;
        assert!(manifest[0].matches_recipe(other.world()));
        assert_eq!(
            other
                .world()
                .units()
                .filter(|u| manifest[0].matches(u))
                .count(),
            8
        );
        // ED7 still has the same carrier recipe, but no active pad route.
        let (map, land) = data.mission("!ds_edmission7")?;
        let unavailable = Session::ed7(land, &map, &params, data, 12)?;
        assert_eq!(
            unavailable.world().recipe_for(Player(1)).unwrap().carrier,
            manifest[0].product
        );
        assert!(!manifest[0].matches_recipe(unavailable.world()));
        Ok(())
    }

    fn check_constructed_carriers(
        data: &Archive,
        slot: u32,
        manifest: [HomeCarrier; 2],
    ) -> io::Result<()> {
        use crate::session::Session;
        let launch = match slot {
            2 => Session::ed2,
            5 => Session::ed5,
            6 => Session::ed6,
            8 => Session::ed8,
            9 => Session::ed9,
            10 => Session::ed10,
            _ => unreachable!(),
        };
        let (map, land) = data.mission(&format!("!ds_edmission{slot}"))?;
        let game = launch(land, &map, &data.parameters()?, data, 12)?;
        assert!(
            manifest
                .iter()
                .all(|entry| entry.matches_recipe(game.world()))
        );
        let mut wrong = manifest[0];
        wrong.product.price += 1;
        assert!(!wrong.matches_recipe(game.world()));
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_constructed_transport() -> io::Result<()> {
        let root = std::env::var_os("MOON_WD").unwrap();
        let data = Archive::open(std::path::Path::new(&root))?;
        for (name, slots, home_pad) in [
            (
                "campaignED_LS",
                &[2, 5, 6, 8, 9, 10][..],
                Pos { x: 32, y: 30 },
            ),
            ("campaignUCS_LS", &[3, 4, 6][..], Pos { x: 22, y: 33 }),
        ] {
            let script = data.script(name)?;
            let mut run = CampaignRuntime::start(&script)?;
            let side = run.base_home().unwrap();
            let mut inventory = None;
            for slot in 1..=10 {
                run.advance_to_choice(500)?;
                if run.can_choose() {
                    assert!(run.constructed_transport(&data, slot).is_err());
                    run.select(slot)?;
                }
                for other in (1..=10).filter(|&n| n != slot) {
                    assert!(run.constructed_transport(&data, other).is_err());
                    assert!(run.constructed_home_carriers(&data, other).is_err());
                }
                if side == 2 && slot == 4 {
                    assert_eq!(inventory, Some(run.ed4_home_carriers(&data)?));
                }
                if side != 2 || !slots.contains(&slot) {
                    assert!(run.constructed_home_carriers(&data, slot).is_err());
                }
                if slots.contains(&slot) {
                    let expected = ConstructedTransport {
                        cap: 5000,
                        travel_ticks: 60,
                        home_pad,
                    };
                    assert_eq!(run.constructed_transport(&data, slot)?, expected);
                    let mut restored = CampaignRuntime::restore(&script, &run.save())?;
                    assert_eq!(restored.constructed_transport(&data, slot)?, expected);
                    if side == 2 {
                        let manifest = run.constructed_home_carriers(&data, slot)?;
                        assert_eq!(*inventory.get_or_insert(manifest), manifest);
                        assert_eq!(restored.constructed_home_carriers(&data, slot)?, manifest);
                        check_constructed_carriers(&data, slot, manifest)?;
                    }
                    restored.tell_campaign(slot as i32, 2)?;
                    assert!(restored.constructed_transport(&data, slot).is_err());
                    assert!(restored.constructed_home_carriers(&data, slot).is_err());
                } else {
                    assert!(run.constructed_transport(&data, slot).is_err());
                }
                run.tell_campaign(slot as i32, if slot == 10 { 4 } else { 1 })?;
                assert!(run.constructed_transport(&data, slot).is_err());
                assert!(run.constructed_home_carriers(&data, slot).is_err());
                match (side, slot) {
                    (_, 10) => break,
                    (1, 3) => run.finish_ucs3(1000)?,
                    (1, 4) => run.finish_ucs4(1000)?,
                    (1, 6) => run.finish_ucs6(1000)?,
                    (2, 1) => run.finish_ed1()?,
                    (2, 2) => run.finish_ed2(1000)?,
                    (2, 3) => run.finish_ed3(1000)?,
                    (2, 4) => run.finish_ed4(1000)?,
                    (2, 5) => run.finish_ed5(1000)?,
                    (2, 7) => run.finish_ed7(1000)?,
                    (2, 8) => run.finish_ed8(1000)?,
                    (2, 9) => run.finish_ed9(1000)?,
                    _ => run.finish_surface(true)?,
                }
            }
        }
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_ucs7_transport() -> io::Result<()> {
        let root = std::env::var_os("MOON_WD").unwrap();
        let data = Archive::open(std::path::Path::new(&root))?;
        let campaign = data.script("campaignUCS_LS")?;
        let mut run = CampaignRuntime::start(&campaign)?;
        for slot in 1..=6 {
            run.advance_to_choice(500)?;
            if run.can_choose() {
                run.select(slot)?;
            }
            assert!(run.ucs7_transport(&data).is_err());
            run.tell_campaign(slot as i32, 1)?;
            match slot {
                3 => run.finish_ucs3(1000)?,
                4 => run.finish_ucs4(1000)?,
                6 => run.finish_ucs6(1000)?,
                _ => run.finish_surface(true)?,
            }
        }
        run.advance_to_choice(500)?;
        assert!(run.ucs7_transport(&data).is_err());
        run.select(7)?;
        assert!(run.ed4_transport(&data).is_err());
        let route = run.ucs7_transport(&data)?;
        assert_eq!(
            route,
            TransportRoute {
                cap: 5000,
                travel_ticks: 60,
                home_pad: Pos { x: 22, y: 33 },
                surface_pad: Pos { x: 32, y: 125 },
            }
        );
        let mut restored = CampaignRuntime::restore(&campaign, &run.save())?;
        assert_eq!(restored.ucs7_transport(&data)?, route);
        restored.tell_campaign(7, 1)?;
        assert!(restored.ucs7_transport(&data).is_err());
        run.tell_campaign(7, 2)?;
        assert!(run.ucs7_transport(&data).is_err());
        let params = data.parameters()?;
        let (surface, _) = data.mission(UCS7.mission)?;
        let pad = surface
            .placements()
            .iter()
            .find(|p| p.entry == "UCSBLZ")
            .unwrap();
        assert!(landing(&params, 1, &[pad.clone(), pad.clone()]).is_err());
        let mut bad = pad.clone();
        bad.player = 2;
        assert!(landing(&params, 1, &[bad]).is_err());
        let mut bad = pad.clone();
        bad.hp = 99;
        assert!(landing(&params, 1, &[bad]).is_err());
        Ok(())
    }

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
        assert!(game.ed4_home_carriers(&data).is_err());
        game.select(4)?;
        let manifest = game.ed4_home_carriers(&data)?;
        check_carriers(&data, manifest)?;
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
        assert_eq!(restored.ed4_home_carriers(&data)?, manifest);
        restored.tell_campaign(4, 1)?;
        assert!(restored.ed4_home_carriers(&data).is_err());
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
        assert!(landing(&params, 2, &[pad.clone(), pad.clone()]).is_err());
        let mut bad = pad.clone();
        bad.electronics = 100;
        assert!(landing(&params, 2, &[bad]).is_err());
        Ok(())
    }
}
