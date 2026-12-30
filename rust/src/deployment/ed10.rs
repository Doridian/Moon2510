use super::{
    Appearance, Land, Layer, Mission, Parameters, PlacementKind, Player, Pos, Roster, Session,
    World, invalid,
};
use crate::{
    archive::Archive,
    eco::startup::audit_with_assets,
    mesh::Footprint,
    parameters::{ED_COURIER, ED_SUPPLY_CENTER, EdSupply, SupplyAmmo},
    research::{Mode, Queue},
    world::{AirWeapon, Building, COURIER_PRICE, COURIER_TICKS, Weapon},
};
use std::io;

// Two identical mounts track and fire together. One magazine value
// represents each synchronized gun's stock, so a refill gives one round
// to each. Armor and shields still resolve every projectile separately.
fn paired(mut c: crate::world::Combat) -> io::Result<crate::world::Combat> {
    let w = c
        .weapon
        .as_mut()
        .ok_or_else(|| invalid("missing paired gun"))?;
    *w = paired_weapon(*w)?;
    Ok(c)
}

fn paired_weapon(mut w: Weapon) -> io::Result<Weapon> {
    w.damage = w
        .damage
        .checked_mul(2)
        .ok_or_else(|| invalid("paired gun damage overflow"))?;
    w.rounds = w
        .rounds
        .checked_mul(2)
        .ok_or_else(|| invalid("paired volley overflow"))?;
    Ok(w)
}

impl Parameters {
    pub(crate) fn ed10_battery(&self) -> io::Result<Weapon> {
        let AirWeapon::Separate(launcher) = self.air_weapon(&["EDWHC2@EDWSR1".into()])? else {
            return Err(invalid("missing ED10 secondary launcher"));
        };
        paired_weapon(launcher)
    }
}

// The starting EDUBT2 fires two identical guns together. The depot must
// be able to replace both magazines in one delivery. Paid heavy tanks
// have one EDWSR3, with the same aggregate load as the paired EDWSR1s.
fn check_supply(supply: EdSupply<'_>, launcher: SupplyAmmo<'_>) -> io::Result<()> {
    let profile = |m: SupplyAmmo<'_>| (m.capacity, m.rounds, m.weight, m.price);
    if supply.room != 500
        || supply.center_demand() != World::DEPOT_DEMAND
        || supply.courier_price() != COURIER_PRICE
        || supply.courier_ticks() != COURIER_TICKS
        || profile(supply.heavy) != (100, 2, 1, 0)
        || profile(supply.rockets) != (100, 2, 1, 0)
        || profile(launcher) != (50, 1, 1, 0)
        || !launcher.ammo.eq_ignore_ascii_case(supply.rockets.ammo)
    {
        return Err(invalid("unsupported ED10 supply profile"));
    }
    Ok(())
}

impl Session {
    pub fn ed10(
        land: Land,
        mission: &Mission,
        params: &Parameters,
        data: &Archive,
        seed: u64,
    ) -> io::Result<Self> {
        Self::ed10_with_roster(land, mission, params, data, seed).map(|v| v.0)
    }
    pub fn ed10_with_roster(
        land: Land,
        mission: &Mission,
        params: &Parameters,
        data: &Archive,
        seed: u64,
    ) -> io::Result<(Self, Roster)> {
        mission.validate_land(&land)?;

        let mut points = [Pos { x: 0, y: 0 }; 20];
        for (i, p) in points.iter_mut().enumerate() {
            let pt = mission
                .point(i as u32)
                .filter(|p| p.layer == Layer::Surface)
                .ok_or_else(|| invalid("missing ED10 point"))?;
            *p = Pos { x: pt.x, y: pt.y };
        }
        let script = data.script("ls_ed_m10")?;
        let report = audit_with_assets(&script, mission, params, data)?;
        if report.funding != [(2, 5000), (3, 900000)].into()
            || !report.spawns.is_empty()
            || report.unsupported.is_some()
        {
            return Err(invalid("unexpected ED10 opening"));
        }
        let q = Queue::new(2, Mode::Campaign).map_err(|_| invalid("ED queue"))?;
        let supply = params
            .ed_supply(data, &script, &report, &q)?
            .ok_or_else(|| invalid("ED10 supply unavailable"))?;
        check_supply(supply, params.ed10_launcher()?)?;
        let mut world = World::new(land, seed);
        super::ed_landing(&mut world, params, &script, &report)?;
        let mut shape = super::structure_shapes(data, params);
        let mut roster = Roster::new();
        let error = |e: crate::world::Error| invalid(e.to_string());

        // Allocate the free facilities, carriers and army in fixed ranges.
        // Two constructors are placed. The second supports live construction.
        let mut placements = Vec::new();
        let mut builders = 0;
        for (k, u) in mission.units_by_kind(|n| params.kind(n)) {
            if u.at.layer != Layer::Surface || u.hp == 0 {
                return Err(invalid("invalid ED10 placement"));
            }
            let rank = match (u.player, k, u.entry.as_str()) {
                (2, PlacementKind::Building, "EDBPP") => 0,
                (2, PlacementKind::Building, "EDBBA") => 1,
                (2, PlacementKind::Building, "EDBMI") => 2,
                (2, PlacementKind::Building, "EDBRE") => 3,
                (2, PlacementKind::Building, ED_SUPPLY_CENTER) if u.parts.is_empty() => 4,
                (2, PlacementKind::Vehicle, "EDUOH1") if u.parts == ["EDSCA1"] => 5,
                (2, PlacementKind::Vehicle, "EDUBT2")
                    if u.parts == ["EDWHC2@EDWSR1"; 2] || u.parts == ["EDWHL3@EDWSL3"; 2] =>
                {
                    6
                }
                (2, PlacementKind::Vehicle, ED_COURIER) if u.parts.is_empty() => 7,
                (2, PlacementKind::Vehicle, "EDUBU1") => {
                    builders += 1;
                    if builders == 1 { 8 } else { 12 }
                }
                (3, PlacementKind::Building, _) => 9,
                (3, PlacementKind::Vehicle, "LCUAS1") if u.parts.is_empty() => 10,
                (3, PlacementKind::Vehicle, "LCUCU3") => 11,
                _ => return Err(invalid("unexpected ED10 design")),
            };
            placements.push((rank, u));
        }
        placements.sort_by_key(|p| p.0);
        for (rank, u) in placements {
            let owner = Player(u8::from(u.player == 2));
            let mut at = Pos {
                x: u.at.x,
                y: u.at.y,
            };
            let mut c = params.placed_combat(u)?;
            if rank == 4 && c != supply.center.combat || rank == 7 && c != supply.courier.combat {
                return Err(invalid("unexpected ED10 supply placement"));
            }
            if matches!(rank, 6 | 11) && matches!(u.parts.as_slice(),[a,b] if a==b) {
                c = paired(c)?;
            }
            let id = match rank {
                0..=3 if u.hp == 100 => {
                    let kind = [
                        Building::PowerPlant,
                        Building::Base,
                        Building::Mine,
                        Building::Refinery,
                    ][rank];
                    world.ed6_facility(at, kind, c, shape(u)?).map_err(error)?
                }
                4 | 9 => {
                    let footprint = if u.entry == "LCBCC" {
                        // These L-shaped corners have an empty mesh anchor. Move
                        // the logical anchor to the opposite side, preserving
                        // every occupied tile and the gap between buildings.
                        let mesh = data.mesh(
                            params
                                .mesh_name(&u.entry)
                                .ok_or_else(|| invalid("missing LC corner mesh"))?,
                        )?;

                        corner(&mesh, u.facing, &mut at)?
                    } else {
                        shape(u)?
                    };
                    let id = world
                        .hostile_outpost(owner, at, false, footprint)
                        .map_err(error)?;
                    world.set_initial_profile(id, c, u.hp).map_err(error)?;
                    id
                }
                _ => world.spawn_profile(owner, at, c, u.hp).map_err(error)?,
            };
            if !matches!(rank, 0..=4 | 9) {
                let mut air = params.air_weapon(&u.parts)?;
                if rank == 6
                    && let AirWeapon::Separate(launcher) = air
                {
                    air = AirWeapon::Separate(paired_weapon(launcher)?);
                }
                world
                    .configure_aviation(id, params.aircraft_rotor(&u.entry), air)
                    .map_err(error)?;
            }
            roster.push((
                id,
                owner,
                Appearance {
                    hull: u.entry.clone(),
                    parts: std::array::from_fn(|i| u.parts.get(i).cloned()),
                },
            ));
        }
        let profiles = [
            paired(params.combat_with_shield(
                "LCUCU3",
                &[
                    "LCWHL2".into(),
                    "LCWHL2".into(),
                    "LCWSL2".into(),
                    "LCBANNER".into(),
                ],
                3,
            )?)?,
            params.combat_with_shield("LCUHT1", &["LCWHC1".into()], 3)?,
            params.combat_with_shield("LCUBO2", &["LCWAS2".into()], 3)?,
        ];
        if params.aircraft_rotor("LCUBO2") != Some(false)
            || params.air_weapon(&["LCWAS2".into()])? != AirWeapon::None
        {
            return Err(invalid("unexpected ED10 bomber"));
        }
        let (recipe, aa) = params.ed7_loadout()?;
        let game =
            Session::start_ed10(world, recipe, points, profiles, aa, params.ed10_battery()?)?;
        Ok((game, roster))
    }
}

// The collision codec requires an occupied corner. Search the mesh's
// occupied corners in row-major order and choose one that preserves all
// offsets. Never drop an occupied cell to fit the 4x4 saved mask.
fn corner(mesh: &crate::mesh::Mesh, facing: u8, at: &mut Pos) -> io::Result<Footprint> {
    let cells: Vec<_> = (-3..=3)
        .flat_map(|y| (-3..=3).map(move |x| (x, y)))
        .filter(|&(x, y)| mesh.occupies(facing, x, y))
        .collect();
    for &(dx, dy) in &cells {
        for (ax, ay) in [(0, 0), (3, 0), (0, 3), (3, 3)] {
            let mut raw = ((ax as u32) << 30) | ((ay as u32) << 28);
            if !cells.iter().all(|&(x, y)| {
                let (x, y) = (x - dx + ax, y - dy + ay);
                if !(0..4).contains(&x) || !(0..4).contains(&y) {
                    return false;
                }
                raw |= 0x8000 >> (y * 4 + x);
                true
            }) {
                continue;
            }
            at.x =
                at.x.checked_add_signed(dx as i16)
                    .ok_or_else(|| invalid("invalid LC corner"))?;
            at.y =
                at.y.checked_add_signed(dy as i16)
                    .ok_or_else(|| invalid("invalid LC corner"))?;
            return Footprint::decode(raw);
        }
    }
    Err(invalid("unsupported LC corner"))
}
#[test]
fn synchronized_guns_preserve_each_shot_and_parallel_reload() {
    let weapon = crate::world::Weapon::test_gun();
    let c = crate::world::Combat {
        max_hp: 500,
        armor: 20,
        sight: 4,
        max_temperature: 0,
        electronics: None,
        shield: None,
        travel: crate::world::Travel::Vehicle { straight: 8 },
        weapon: Some(weapon),
    };
    let p = paired(c).unwrap().weapon.unwrap();
    assert_eq!(p.damage, weapon.damage * 2);
    assert_eq!(p.rounds, weapon.rounds * 2);
    assert_eq!(
        (p.magazine, p.delay, p.damage / p.rounds),
        (weapon.magazine, weapon.delay, weapon.damage / weapon.rounds)
    );
    let mut excessive = c;
    excessive.weapon.as_mut().unwrap().damage = u16::MAX;
    assert!(paired(excessive).is_err());
}
#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_ed10_opens() -> io::Result<()> {
    let data = Archive::open(std::path::Path::new(&std::env::var_os("MOON_WD").unwrap()))?;
    let (m, l) = data.mission("!ds_edmission10")?;
    let params = data.parameters()?;
    let (game, roster) = Session::ed10_with_roster(l.clone(), &m, &params, &data, 12)?;
    let g = game.with_fog()?;
    for (id, owner, design) in &roster {
        if *owner == Player(1) {
            assert_eq!(design.hull == ED_SUPPLY_CENTER, matches!(id.get(), 22..=23));
            assert_eq!(design.hull == ED_COURIER, matches!(id.get(), 52..=59));
        }
    }
    assert_eq!(
        g.world()
            .construction_cost(crate::world::Building::LandingZone),
        Some(500)
    );
    assert_eq!(g.world().units().count(), 581);
    let w = g.world();
    assert_eq!(w.units().filter(|u| u.is_aircraft()).count(), 24);
    assert_eq!(
        w.units().filter(|u| u.anti_air_damage().is_some()).count(),
        10
    );
    for u in w.units().filter(|u| u.anti_air_damage().is_some()) {
        assert_eq!(
            (u.player(), u.weapon_damage(), u.anti_air_damage()),
            (Player(1), Some(200), Some(40))
        );
    }

    let mesh = data.mesh(params.mesh_name("LCBCC").unwrap())?;
    let mut corners = 0;
    for (_, u) in m
        .units_by_kind(|s| params.kind(s))
        .filter(|(_, u)| u.entry == "LCBCC")
    {
        corners += 1;
        let expected: std::collections::BTreeSet<_> = (-3..=3)
            .flat_map(|y| (-3..=3).map(move |x| (x, y)))
            .filter(|&(x, y)| mesh.occupies(u.facing, x, y))
            .map(|(x, y)| Pos {
                x: u.at.x.checked_add_signed(x as i16).unwrap(),
                y: u.at.y.checked_add_signed(y as i16).unwrap(),
            })
            .collect();
        let found = g.world().unit_at(*expected.first().unwrap()).unwrap();
        assert_eq!(
            found.tiles().collect::<std::collections::BTreeSet<_>>(),
            expected
        );
    }
    assert_eq!(corners, 4);
    assert_eq!(Session::restore(l, &g.save())?.save(), g.save());
    Ok(())
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_ed10_external_magazines() -> io::Result<()> {
    let data = Archive::open(std::path::Path::new(&std::env::var_os("MOON_WD").unwrap()))?;
    let params = data.parameters()?;
    let (mission, _) = data.mission("!ds_edmission10")?;
    let script = data.script("ls_ed_m10")?;
    let opening = audit_with_assets(&script, &mission, &params, &data)?;
    let queue = Queue::new(2, Mode::Campaign).unwrap();
    let supply = params.ed_supply(&data, &script, &opening, &queue)?.unwrap();
    let launcher = params.ed10_launcher()?;
    check_supply(supply, launcher)?;
    let battery = params.ed10_battery()?;
    assert_eq!(battery.rounds, 2 * launcher.rounds);
    assert_eq!(battery.rounds, supply.rockets.rounds);
    assert_eq!(2 * launcher.capacity, supply.rockets.capacity);
    let mut wrong = launcher;
    wrong.capacity = supply.rockets.capacity;
    assert!(check_supply(supply, wrong).is_err());
    wrong = launcher;
    wrong.ammo = supply.heavy.ammo;
    assert!(check_supply(supply, wrong).is_err());
    let mut altered = supply;
    altered.center.demand -= 1;
    assert!(check_supply(altered, launcher).is_err());
    let mut short = supply;
    short.room = 499;
    assert!(check_supply(short, launcher).is_err());
    let mut altered = supply;
    altered.courier.price -= 1;
    assert!(check_supply(altered, launcher).is_err());
    let mut altered = supply;
    altered.courier.ticks -= 1;
    assert!(check_supply(altered, launcher).is_err());
    Ok(())
}
