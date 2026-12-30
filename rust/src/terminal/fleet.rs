//! Synthetic ship and ground engagements through the normal placement loader.
use moon2510::land::Land;
use moon2510::parameters::Parameters;

fn parameters(repair: u32) -> crate::Result<Parameters> {
    let mut bytes = b"PAR\0".to_vec();
    for n in [0u32, 1, u32::MAX, 0, 1, 6] {
        bytes.extend(n.to_le_bytes());
    }
    let mut entry = |name: &[u8], fields: &[u32], ammo: Option<&[u8]>| {
        bytes.extend((name.len() as u32).to_le_bytes());
        bytes.extend(name);
        bytes.extend(0u32.to_le_bytes());
        bytes.extend((fields.len() as u32).to_le_bytes());
        bytes.extend((0..fields.len()).map(|i| u8::from(i == 24 && ammo.is_some())));
        for (i, field) in fields.iter().enumerate() {
            if i == 24
                && let Some(round) = ammo
            {
                bytes.extend((round.len() as u32).to_le_bytes());
                bytes.extend(round);
            } else {
                bytes.extend(field.to_le_bytes());
            }
        }
    };
    let mut boat = [0; 49];
    boat[0] = 0x00c0_0101;
    boat[14] = 100;
    boat[15] = repair;
    boat[21] = 2;
    boat[35..39].copy_from_slice(&[7, 8, 4, 16]);
    entry(b"boat", &boat, None);
    let mut tank = [0; 49];
    tank[0] = 0x00c0_0101;
    tank[14] = 100;
    tank[31] = 1;
    entry(b"tank", &tank, None);
    let mut gun = [0; 37];
    gun[0] = 0x102;
    gun[14] = 3;
    gun[23] = 1;
    gun[25..35].copy_from_slice(&[u32::MAX, 6, 3, 8, 0, 0, 12, 1, 0, 0]);
    entry(b"gun", &gun, Some(b"round"));
    let mut shell = [0; 36];
    shell[0] = 0x10401;
    shell[21..23].copy_from_slice(&[6, 1]);
    shell[27..33].copy_from_slice(&[60, 0, 0, 0, 1, 2]);
    shell[33] = 18;
    entry(b"round", &shell, None);
    let mut beam = [0; 37];
    beam[0] = 0x102;
    beam[26..35].copy_from_slice(&[3, 1, 6, 0, 0, 12, 0, 40, 10]);
    entry(b"beam", &beam, Some(b"pulse"));
    let mut pulse = [0; 36];
    pulse[0] = 0x10401;
    pulse[21] = 3;
    pulse[28] = 8;
    pulse[32..34].copy_from_slice(&[5, 60]);
    entry(b"pulse", &pulse, None);
    bytes.extend([0; 8]);
    Ok(Parameters::parse(&bytes)?)
}

pub(crate) fn ship_fixture() -> crate::Result<crate::Session> {
    fleet(0, " # gun", &[(12, 11), (19, 20)])
}

pub(crate) fn repair_fleet() -> crate::Result<crate::Session> {
    Ok(fleet(3, " # beam beam beam", &[(12, 11), (19, 20), (25, 26)])?.with_teams(&[0, 0, 1])?)
}

/// Only the opposing scout is in range.
pub(crate) fn promoted_tank() -> crate::Result<(crate::Session, moon2510::world::UnitId)> {
    use moon2510::turns::{Host, MachineId, OrderNo, OrderSource};
    use moon2510::world::{Command, Pos};
    let mut game = deploy(
        Land::flat(32, 16)?,
        0,
        "tank",
        " # beam",
        8,
        &[(11, 10), (4, 3), (25, 13)],
    )?
    .with_teams(&[0, 0, 1])?;
    let unit = game.world().unit_at(Pos { x: 11, y: 7 }).unwrap().id();
    let target = game.world().unit_at(Pos { x: 13, y: 8 }).unwrap().id();
    let mut host = Host::new(3)?;
    let mut source = OrderSource::new(MachineId(0), OrderNo(0))?;
    host.submit(source.issue(Command::Attack { unit, target })?)?;
    game.capture_frames();
    for _ in 0..30 {
        game.advance(host.seal()?)?;
        if game.world().unit(target).is_none() {
            return Ok((game, unit));
        }
    }
    Err("the tank never destroyed the opposing scout".into())
}

fn fleet(repair: u32, mounts: &str, starts: &[(u8, u8)]) -> crate::Result<crate::Session> {
    let mut sea = vec![0; 32 + 5 * 32 * 16 + 4];
    sea[0] = 32;
    sea[4] = 16;
    for y in 0..16 {
        for x in 0..32 {
            let depth: u16 = if (5..=10).contains(&y) {
                if (6..=9).contains(&y) { 500 } else { 180 }
            } else if (x / 4) % 2 == 0 && (4..=11).contains(&y) {
                130
            } else {
                0
            };
            sea.extend(depth.to_le_bytes());
        }
    }
    deploy(Land::parse(&sea, None)?, repair, "boat", mounts, 9, starts)
}

pub(super) fn ridge_duel(height: u16) -> crate::Result<crate::Session> {
    let mut bytes = vec![0; 32 + 7 * 32 * 16 + 4];
    bytes[0] = 32;
    bytes[4] = 16;
    let offset = 32 + 2 * (7 * 32 + 15);
    bytes[offset..offset + 2].copy_from_slice(&height.to_le_bytes());
    // Each scout sees the opposing gun's four-tile sight cell. Neither
    // side can see the cell between them when fog is enabled.
    deploy(
        Land::parse(&bytes, None)?,
        0,
        "tank",
        " # beam",
        6,
        &[(11, 17), (17, 11)],
    )
}

fn deploy(
    land: Land,
    repair: u32,
    hull: &str,
    mounts: &str,
    escort_y: u8,
    starts: &[(u8, u8)],
) -> crate::Result<crate::Session> {
    let params = parameters(repair)?;
    let mut map = b"MD\0\x06".to_vec();
    map.extend(0u32.to_le_bytes()); // no title
    map.extend(3u32.to_le_bytes());
    map.extend(b"sea");
    map.push(u8::from(hull == "boat")); // navigable water
    map.extend(0u32.to_le_bytes()); // ore
    map.extend(32u16.to_le_bytes());
    map.extend(16u16.to_le_bytes());
    map.extend(0u32.to_le_bytes());
    for &(x, _) in starts {
        map.extend(1u32.to_le_bytes());
        map.extend([x, 7]);
    }
    map.extend(vec![0; (16 - starts.len()) * 6 + 4]); // inactive slots, no grid edits or script points
    for (slot, &(x, escort)) in starts.iter().enumerate() {
        for (at, y, gun) in [(x, 7, mounts), (escort, escort_y, "")] {
            let line = format!("{at},{y},0,0,{slot},100,0,0,-1 {hull}{gun}");
            map.extend((line.len() as u32).to_le_bytes());
            map.extend(line.as_bytes());
        }
    }
    map.extend(0u32.to_le_bytes());
    let mission = moon2510::mission::Mission::parse(&map, None)?;
    Ok(crate::Deployment::read(land, &mission, &params, 12)?.start(starts.len() as u8)?)
}
