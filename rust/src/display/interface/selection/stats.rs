//! Portrait alternative for one visible owned unit. Only use its displayed
//! profile, including promotions. A save need not have a matching catalog.
use super::{Canvas, GOLD, INK, MUTED, TEXT, Unit, health, label, terminal};
use moon2510::world::GridKind;

// Rated damage before armor, per mount. C++ shows an aggregate over 20
// ticks, which would misrepresent pulsed fire and mixed weapons here.
fn lines(unit: &Unit) -> Vec<String> {
    let mut rows = Vec::with_capacity(6);
    let heavy = unit.grid_kind() == Some(GridKind::EdHeavy);
    if unit.can_attack_ground() {
        let guns = unit
            .linked_guns()
            .max(unit.lc_guns())
            .max(unit.grid_kind().map_or(0, GridKind::guns));
        let role = if unit.shared_anti_air() && !heavy {
            "DUAL"
        } else {
            "GND"
        };
        let damage = match unit.weapon_damage() {
            Some(n) if guns > 1 && !heavy => format!("{guns}x{n}"),
            Some(n) => n.to_string(),
            // The arena's unprofiled gun rolls 24 + Random() % 8.
            None => "24-31".into(),
        };
        rows.push(format!("{role} DMG {damage}"));
        rows.push(format!("RANGE {}", unit.range()));
    }
    if (heavy || !unit.shared_anti_air())
        && let (Some(damage), Some(range)) = (unit.anti_air_damage(), unit.anti_air_range())
    {
        rows.push(if heavy {
            format!("DUAL DMG 2x{damage}")
        } else {
            format!("AA DMG {damage}")
        });
        rows.push(format!("RANGE {range}"));
    }
    if rows.is_empty() {
        rows.push("UNARMED".into());
    }
    rows.push(format!("ARMOR {}", unit.armor()));
    if let Some((charge, capacity)) = unit.shield() {
        rows.push(format!("SHIELD {charge}/{capacity}"));
    }
    if rows.len() < 6
        && let Some(repair) = terminal::repair_status(unit, unit.player())
    {
        rows.push(repair);
    }
    if rows.len() < 6 {
        rows.push(format!("POS {},{}", unit.pos().x, unit.pos().y));
    }
    rows
}

pub(super) fn draw(c: &mut Canvas, unit: &Unit, [x, y, w, h]: [f32; 4], hint: bool) {
    let rows = lines(unit);
    let dy = (h - 12.) / (rows.len() + 1) as f32;
    let rect = |i: usize| [x + 2., y + dy * i as f32, w - 4., dy];
    label(
        c,
        rect(0),
        if hint { "SHOW MODEL" } else { "UNIT STATS" },
        GOLD,
    );
    for (i, text) in rows.iter().enumerate() {
        label(
            c,
            rect(i + 1),
            text,
            if text.starts_with("RANGE") {
                MUTED
            } else {
                TEXT
            },
        );
    }
    // As in SelectionPage::set_bars, keep the shield track while depleted.
    let left = x + 4.;
    let width = w - 8.;
    let bottom = y + h;
    health(c, [left, bottom - 6., width, 3.], unit);
    if let Some((charge, capacity)) = unit.shield() {
        let fill = f32::from(charge) / f32::from(capacity);
        c.rect(left, bottom - 11., width, 3., INK);
        c.rect(left, bottom - 11., width * fill, 3., 0x62d7ee);
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::display::tests::client;

    #[test]
    fn only_an_armed_arena_unit_gets_a_random_damage_range() {
        let app = client();
        let world = app.state.as_ref().unwrap().game.world();
        let tank = world.units().find(|u| u.can_attack_ground()).unwrap();
        let factory = world.units().find(|u| u.is_factory()).unwrap();
        let armed = lines(tank);
        assert_eq!(armed[0], "GND DMG 24-31");
        assert_eq!(armed[1], format!("RANGE {}", tank.range()));
        let unarmed = lines(factory);
        assert_eq!(unarmed[0], "UNARMED");
        assert!(
            !unarmed
                .iter()
                .any(|s| s.contains("DMG") || s.contains("RANGE"))
        );
    }

    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_towers_distinguish_flanking_and_shared_guns() -> crate::Result<()> {
        let data = crate::archive(std::env::var("MOON_WD")?)?;
        let (mission, land) = data.mission("aegeansea")?;
        let game = crate::Deployment::read(land, &mission, &data.parameters()?, 12)?.start(4)?;
        let tower = |kind| {
            game.world()
                .units()
                .find(|u| u.grid_kind() == Some(kind))
                .unwrap()
        };
        let heavy = lines(tower(GridKind::EdHeavy));
        assert_eq!(
            &heavy[..4],
            ["GND DMG 30", "RANGE 8", "DUAL DMG 2x15", "RANGE 8"]
        );
        let shared = tower(GridKind::UcsTriple);
        let rows = lines(shared);
        assert_eq!(
            rows[0],
            format!("DUAL DMG 3x{}", shared.weapon_damage().unwrap())
        );
        assert_eq!(rows.iter().filter(|s| s.starts_with("RANGE")).count(), 1);
        Ok(())
    }
}
