//! An armed and an unarmed ship per side through the normal placement loader.
use moon2510::parameters::Parameters;

fn parameters(repair: u32) -> crate::Result<Parameters> {
    let mut bytes = b"PAR\0".to_vec();
    for n in [0u32, 1, u32::MAX, 0, 1, 3] {
        bytes.extend(n.to_le_bytes());
    }
    let mut entry = |name: &[u8], fields: &[u32], weapon: bool| {
        bytes.extend((name.len() as u32).to_le_bytes());
        bytes.extend(name);
        bytes.extend(0u32.to_le_bytes());
        bytes.extend((fields.len() as u32).to_le_bytes());
        bytes.extend((0..fields.len()).map(|i| u8::from(i == 24 && weapon)));
        for (i, field) in fields.iter().enumerate() {
            if weapon && i == 24 {
                bytes.extend(5u32.to_le_bytes());
                bytes.extend(b"round");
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
    entry(b"boat", &boat, false);
    let mut gun = [0; 37];
    gun[0] = 0x102;
    gun[14] = 3;
    gun[23] = 1;
    gun[25..35].copy_from_slice(&[u32::MAX, 6, 3, 8, 0, 0, 12, 1, 0, 0]);
    entry(b"gun", &gun, true);
    let mut shell = [0; 36];
    shell[0] = 0x10401;
    shell[21..23].copy_from_slice(&[6, 1]);
    shell[27..33].copy_from_slice(&[60, 0, 0, 0, 1, 2]);
    shell[33] = 18;
    entry(b"round", &shell, false);
    bytes.extend([0; 8]);
    Ok(Parameters::parse(&bytes)?)
}

pub(crate) fn ship_fixture() -> crate::Result<crate::Session> {
    fleet(0, &[(12, 11), (19, 20)])
}

pub(crate) fn repair_fleet() -> crate::Result<crate::Session> {
    Ok(fleet(3, &[(12, 11), (19, 20), (25, 26)])?.with_teams(&[0, 0, 1])?)
}

fn fleet(repair: u32, starts: &[(u8, u8)]) -> crate::Result<crate::Session> {
    let params = parameters(repair)?;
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
    let land = moon2510::land::Land::parse(&sea, None)?;
    let mut map = b"MD\0\x06".to_vec();
    map.extend(0u32.to_le_bytes()); // no title
    map.extend(3u32.to_le_bytes());
    map.extend(b"sea");
    map.push(1); // navigable water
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
        for (at, y, gun) in [(x, 7, " # gun"), (escort, 9, "")] {
            let line = format!("{at},{y},0,0,{slot},100,0,0,-1 boat{gun}");
            map.extend((line.len() as u32).to_le_bytes());
            map.extend(line.as_bytes());
        }
    }
    map.extend(0u32.to_le_bytes());
    let mission = moon2510::mission::Mission::parse(&map, None)?;
    Ok(crate::Deployment::read(land, &mission, &params, 12)?.start(starts.len() as u8)?)
}
