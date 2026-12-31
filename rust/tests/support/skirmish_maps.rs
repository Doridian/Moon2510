//! Tiny uncompressed WD archives for finding a hosted map by its initial state.

type Starts = [[u8; 2]; 2];
const STARTS: Starts = [[2, 2], [26, 12]];
const DECOY: (&str, Starts) = ("ADecoy.mis", [[2, 12], [26, 2]]);

pub fn archive(host: bool) -> Vec<u8> {
    if host {
        pack("HostLand", &[("HostField.mis", STARTS)])
    } else {
        // Alphabetically first, the decoy matches the terrain but not the starts.
        pack("LocalLand", &[DECOY, ("ZLocal.mis", STARTS)])
    }
}

pub fn decoy_only() -> Vec<u8> {
    pack("LocalLand", &[DECOY])
}

pub fn land() -> Vec<u8> {
    const N: usize = 32 * 16;
    let mut data = b"LD\0\x03".to_vec();
    for word in [32u32, 16, 0, 0, 0] {
        // dimensions, no border, empty name and tileset
        data.extend(word.to_le_bytes());
    }
    // Same surface defaults as Land::flat.
    for _ in 0..N {
        data.extend(0x800u16.to_le_bytes());
    }
    data.extend([0x40; N]); // tunnels
    data.extend([3; N]); // terrain
    data.extend([0; N]); // resources
    data.extend(0u32.to_le_bytes()); // minimap base height
    data.extend([0; 2 * N]); // water
    data
}

fn mission(level: &str, starts: Starts) -> Vec<u8> {
    let mut data = b"MD\0\x06".to_vec();
    data.extend(0u32.to_le_bytes()); // empty title
    data.extend((level.len() as u32).to_le_bytes());
    data.extend(level.as_bytes());
    data.push(0); // water
    data.extend(0u32.to_le_bytes()); // resources
    data.extend(32u16.to_le_bytes());
    data.extend(16u16.to_le_bytes());
    data.extend(0u32.to_le_bytes()); // flags
    for start in starts {
        data.extend(1u32.to_le_bytes()); // active
        data.extend(start);
    }
    data.extend([0; 14 * 6]); // inactive players
    data.extend([0; 2 + 2 + 4]); // no grid changes, points or objects
    data
}

fn pack(level: &str, missions: &[(&str, Starts)]) -> Vec<u8> {
    let mut data = b"\xff\xa1\xd0\x10WD\0\x02".to_vec();
    let mut directory = vec![0; 8]; // timestamp
    directory.extend((1 + missions.len() as u16).to_le_bytes());
    let mut add = |path: &str, bytes: Vec<u8>| {
        directory.push(path.len() as u8);
        directory.extend(path.as_bytes());
        directory.push(0); // raw member, no metadata
        let size = bytes.len() as u32;
        for word in [data.len() as u32, size, size] {
            directory.extend(word.to_le_bytes());
        }
        data.extend(bytes);
    };
    add(&format!("Levels/{level}.lnd"), land());
    for &(name, starts) in missions {
        add(name, mission(level, starts));
    }
    directory.extend((directory.len() as u32 + 4).to_le_bytes());
    data.extend(directory);
    data
}
