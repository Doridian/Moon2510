//! LS_ED_M08. All command centers must be occupied by neutral RCC outposts.
use super::{
    Appearance, Land, Layer, Mission, Parameters, PlacementKind, Player, Pos, Roster, Session,
    World, invalid,
};
use crate::{
    archive::Archive,
    eco::startup::audit_with_assets,
    parameters::ED_BUILDER,
    world::{AirWeapon, Building},
};
use std::io;

const ED: u8 = 2;
const HUMAN: Player = Player(1);

impl Session {
    pub fn ed8(
        land: Land,
        mission: &Mission,
        params: &Parameters,
        data: &Archive,
        seed: u64,
    ) -> io::Result<Self> {
        Self::ed8_with_roster(land, mission, params, data, seed).map(|(game, _)| game)
    }

    pub fn ed8_with_roster(
        land: Land,
        mission: &Mission,
        params: &Parameters,
        data: &Archive,
        seed: u64,
    ) -> io::Result<(Self, Roster)> {
        mission.validate_land(&land)?;
        let point = |n| {
            mission
                .point(n)
                .filter(|p| p.layer == Layer::Surface)
                .map(|p| Pos { x: p.x, y: p.y })
                .ok_or_else(|| invalid(format!("missing ED8 surface point {n}")))
        };

        let mut points = [point(0)?; 19];
        for (i, p) in points.iter_mut().enumerate() {
            *p = point(i as u32)?;
        }
        let script = data.script("ls_ed_m08")?;
        let report = audit_with_assets(&script, mission, params, data)?;
        if report.funding != [(0, 500000), (2, 10000), (14, 0)].into() || !report.spawns.is_empty()
        {
            return Err(invalid("unexpected ED8 opening"));
        }
        let mut world = World::for_script(land, seed);
        super::ed_landing(&mut world, params, &script, &report)?;
        let mut shape = super::structure_shapes(data, params);
        let mut roster = Roster::new();
        let mut builder = None;
        let mut facilities = [0usize; 5];
        let setup = |e: crate::world::Error| invalid(e.to_string());
        for (kind, u) in mission.units_by_kind(|key| params.kind(key)) {
            if u.hp == 0 {
                continue;
            }
            let owner = match (u.player, u.at.layer) {
                (ED, Layer::Surface) => HUMAN,
                (0, Layer::Surface) => Player(0),
                (14, Layer::Surface) => Player(2),
                _ => return Err(invalid("unexpected ED8 placement")),
            };
            let at = Pos {
                x: u.at.x,
                y: u.at.y,
            };
            let design = Appearance {
                hull: u.entry.clone(),
                parts: std::array::from_fn(|i| u.parts.get(i).cloned()),
            };
            let combat = params.placed_combat(u)?;
            if kind == PlacementKind::Vehicle {
                let supply = owner == Player(0) && u.entry == "EDUAS1" && u.parts.is_empty();
                if params.aircraft_rotor(&u.entry) != supply.then_some(true)
                    || params.air_weapon(&u.parts)? != AirWeapon::None
                {
                    return Err(invalid("unexpected ED8 aircraft or mount"));
                }
            }

            let id = match (u.player, kind) {
                (ED, PlacementKind::Vehicle)
                    if u.entry == ED_BUILDER && combat.weapon.is_none() && builder.is_none() =>
                {
                    builder = Some((at, design, combat, u.hp));
                    continue;
                }
                (ED, PlacementKind::Building) if u.entry != "EDBST" && u.hp == 100 => {
                    let (slot, kind) = match u.entry.as_str() {
                        "EDBBA" => (0, Building::Base),
                        "EDBFA" => (1, Building::Factory),
                        "EDBMI" => (2, Building::Mine),
                        "EDBPP" => (3, Building::PowerPlant),
                        "EDBRE" => (4, Building::Refinery),
                        _ => return Err(invalid("unknown ED8 facility")),
                    };
                    facilities[slot] += 1;
                    let id = world
                        .ed6_facility(at, kind, combat, shape(u)?)
                        .map_err(setup)?;
                    roster.push((id, owner, design));
                    continue;
                }
                (_, PlacementKind::Building) if owner != HUMAN || u.entry == "EDBST" => {
                    world.hostile_outpost(owner, at, false, shape(u)?)
                }
                (_, PlacementKind::Vehicle)
                    if combat.weapon.is_none()
                        && (owner != HUMAN || u.entry == "EDUOH1" && u.parts == ["EDSCA1"]) =>
                {
                    world.spawn(owner, at)
                }
                _ => return Err(invalid(format!("unexpected ED8 object {}", u.entry))),
            }
            .map_err(setup)?;
            world.set_initial_profile(id, combat, u.hp).map_err(setup)?;
            if kind == PlacementKind::Vehicle && u.entry == "EDUAS1" {
                world
                    .configure_aviation(id, Some(true), AirWeapon::None)
                    .map_err(setup)?;
            }
            roster.push((id, owner, design));
        }
        if facilities != [1, 9, 4, 7, 2] {
            return Err(invalid("unexpected ED8 facilities"));
        }
        let (at, design, combat, hp) = builder.ok_or_else(|| invalid("missing ED8 constructor"))?;
        let id = world.spawn(Player(1), at).map_err(setup)?;
        world.set_initial_profile(id, combat, hp).map_err(setup)?;
        roster.push((id, Player(1), design));

        for at in &points[10..14] {
            if !world.unit_at(*at).is_some_and(|u| {
                roster
                    .iter()
                    .any(|(id, p, v)| *id == u.id() && *p == Player(2) && v.hull == "EDBBC")
            }) {
                return Err(invalid("missing ED8 command center"));
            }
        }
        let AirWeapon::Separate(aa) = params.air_weapon(&["EDWHL3".into(), "EDWSR3".into()])?
        else {
            return Err(invalid("missing ED8 anti-air mount"));
        };
        let tank = [
            "EDWHL3".into(),
            "EDWHL3".into(),
            "EDWSI2".into(),
            "EDBANNER".into(),
        ];
        let gunship = ["EDWAMR2".into()];
        if params.aircraft_rotor("EDUBT2").is_some()
            || params.air_weapon(&tank)? != AirWeapon::None
            || params.aircraft_rotor("EDUA41") != Some(true)
            || params.air_weapon(&gunship)? != AirWeapon::Shared
        {
            return Err(invalid("unexpected ED8 raider aviation"));
        }
        let profiles = [
            params.combat_with_shield("EDUBT2", &tank, 3)?,
            params.combat_with_shield("EDUA41", &gunship, 3)?,
        ];
        let game = Self::start_ed8(world, params.ed7_recipe()?, points, profiles, aa)?;
        Ok((game, roster))
    }
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_ed8_opens() -> io::Result<()> {
    let data = Archive::open(std::path::Path::new(&std::env::var_os("MOON_WD").unwrap()))?;
    let (m, l) = data.mission("!ds_edmission8")?;
    let (g, roster) = Session::ed8_with_roster(l.clone(), &m, &data.parameters()?, &data, 12)?;
    let g = g.with_fog()?;
    assert_eq!(g.world().units().filter(|u| u.is_aircraft()).count(), 14);
    for (id, _, design) in roster {
        let u = g.world().unit(id).unwrap();
        assert_eq!(u.is_aircraft(), design.hull == "EDUAS1");
        if u.is_aircraft() {
            assert_eq!(u.player(), Player(0));
            assert!(!u.airborne());
            assert_eq!((u.weapon_damage(), u.anti_air_damage()), (None, None));
        }
    }
    assert_eq!(
        g.world()
            .construction_cost(crate::world::Building::LandingZone),
        Some(500)
    );
    assert_eq!(g.world().units().count(), 671);
    assert_eq!(Session::restore(l, &g.save())?.save(), g.save());
    Ok(())
}
