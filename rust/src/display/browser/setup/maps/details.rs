//! The highlight belongs to this picker. It never creates a match or
//! projects placements, starting positions or ore markers onto the terrain.
use super::{Canvas, Choice, GOLD, INK, MUTED, PANEL, PAPER, terrain_id};
use crate::{
    Archive, Land,
    display::{interface, scene::minimap},
    host_settings::Entry,
};

pub(super) struct Details {
    land: Land,
    starts: usize,
    ore: u32,
    tiles: String,
}

impl Details {
    pub(super) fn read(archive: &Archive, entry: &Entry) -> Option<Self> {
        let (mission, land) = archive.mission(&entry.name).ok()?;
        if terrain_id(&land) != entry.terrain {
            return None;
        }
        let tiles = if let Some(climate) = land.climate() {
            format!("TEREN{}", climate + 1)
        } else if let Some(name) = land.tiles_name() {
            name.chars().filter(|c| !c.is_control()).take(24).collect()
        } else if land.tiles_id().is_some() {
            "Custom".into()
        } else {
            "Unspecified".into()
        };
        // Archive::mission checks the header total against the ore grid.
        Some(Self {
            land,
            starts: mission.starts().len(),
            ore: mission.resources(),
            tiles,
        })
    }
}

pub(super) fn draw(
    c: &mut Canvas,
    [x, y]: [f32; 2],
    entry: &Choice,
    details: Option<&Details>,
    builders: bool,
) {
    if c.interface.is_some() {
        interface::frame(c, 35, 0, [x, y, 416., 506.]);
    } else {
        c.rect(x, y, 416., 506., PANEL);
    }
    interface::label(c, [x + 12., y + 8., 392., 36.], &entry.label, GOLD);
    c.rect(x + 12., y + 46., 392., 294., INK);
    let Some(data) = details else {
        interface::label(
            c,
            [x + 12., y + 46., 392., 294.],
            "Terrain preview unavailable",
            MUTED,
        );
        return;
    };
    minimap::preview(c, &data.land, [x + 208., y + 193.], 282.);
    // Public placements may have fewer owners than start markers. Builder
    // maps can generate additional starts, subject to the site check.
    let capacity = if builders {
        "PLAYER LIMIT"
    } else {
        "USABLE SLOTS"
    };
    let dimensions = format!("{} x {}", data.land.width(), data.land.height());
    for (i, (name, value)) in [
        ("SIZE IN TILES", dimensions),
        ("TILESET", data.tiles.clone()),
        ("MAP STARTS", data.starts.to_string()),
        (capacity, entry.capacity.to_string()),
        ("ORE TOTAL", data.ore.to_string()),
    ]
    .into_iter()
    .enumerate()
    {
        let top = y + 346. + i as f32 * 30.;
        interface::label(c, [x + 16., top, 180., 28.], name, MUTED);
        interface::label(c, [x + 198., top, 202., 28.], &value, PAPER);
    }
}

#[cfg(test)]
mod tests {
    use super::super::super::map_archives;
    use super::*;

    fn archive(cell: usize) -> crate::Result<Archive> {
        // In this fixture both missions reference the same level but
        // place their players on opposite diagonals.
        let mut bytes = map_archives::archive(false);
        let start = 8 + 24 + 4 * 32 * 16 + cell;
        bytes[start..start + 2].copy_from_slice(&[200, 100]);
        let headers: Vec<_> = bytes
            .windows(4)
            .enumerate()
            .filter_map(|(i, b)| (b == b"MD\0\x06").then_some(i))
            .collect();
        assert_eq!(headers.len(), 2);
        for header in headers {
            let total = header + 12 + "LocalLand".len() + 1;
            bytes[total..total + 4].copy_from_slice(&300u32.to_le_bytes());
        }
        Ok(Archive::parse(bytes)?)
    }

    #[test]
    fn details_use_the_exact_member_and_never_draw_ore_or_starts() -> crate::Result<()> {
        let first = archive(70)?;
        let other = archive(350)?;
        let mut entry = Entry {
            name: "ADecoy.mis".into(),
            capacity: 2,
            terrain: terrain_id(&first.mission("ADecoy")?.1),
        };
        let a = Details::read(&first, &entry).unwrap();
        assert_eq!(
            (a.land.width(), a.land.height(), a.starts, a.ore),
            (32, 16, 2, 300)
        );
        assert!(Details::read(&other, &entry).is_none());
        entry.name = "ZLocal.mis".into();
        entry.terrain = terrain_id(&other.mission("ZLocal")?.1);
        let b = Details::read(&other, &entry).unwrap();
        assert_ne!(a.land, b.land);
        entry.name = "Missing.mis".into();
        assert!(Details::read(&other, &entry).is_none());

        let draw_panel = |data: &Details| {
            let mut c = Canvas::new(1200, 740);
            let choice = Choice {
                index: 1,
                label: "Map".into(),
                capacity: 2,
                selected: false,
            };
            draw(&mut c, [744., 72.], &choice, Some(data), false);
            c.vertices
                .into_iter()
                .map(|v| (v.pos, v.color, v.uv))
                .collect::<Vec<_>>()
        };
        let panel = draw_panel(&a);
        assert!(!panel.is_empty());
        assert!(panel == draw_panel(&b));
        Ok(())
    }
}
