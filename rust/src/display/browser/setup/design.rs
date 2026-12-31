//! Installed builders can assign an alternate factory product to selected slots.
use super::{
    ACTIVE, CYAN, Canvas, GOLD, INK, KeyCode, MUTED, Options, PANEL, PAPER, Player, Result, Setup,
    maps, products, terrain_id,
};
use crate::display::interface;
pub(super) const OPEN: [f32; 4] = [815., 16., 95., 60.];

pub(super) fn roster_mask(count: u8) -> u16 {
    debug_assert!((2..=16).contains(&count));
    u16::MAX >> (16 - count)
}

// Zero means everyone uses the chosen design. Removing the final custom
// player also clears the design itself, restoring the default for everyone.
fn toggle(mask: u16, count: u8, slot: u8) -> Option<u16> {
    let all = roster_mask(count);
    let selected = if mask == 0 { all } else { mask };
    match selected ^ (1u16 << slot) {
        0 => None,
        updated if updated == all => Some(0),
        updated => Some(updated),
    }
}

pub(super) fn slot_button(count: u8, slot: u8) -> [f32; 4] {
    if count <= 4 {
        return [920. + 61. * f32::from(slot), 40., 56., 36.];
    }
    let left = 920. + 30. * f32::from(slot % 8);
    if count <= 8 {
        [left, 40., 28., 36.]
    } else {
        [left, 29. + 25. * f32::from(slot / 8), 28., 23.]
    }
}

// Keep the archive order. Map changes within this catalogue use the same PAR.
pub(super) fn choices(opts: &Options) -> Result<Vec<[String; 2]>> {
    Ok(products::catalog(opts)?
        .into_iter()
        .filter(|d| !d.default)
        .map(|d| d.name)
        .collect())
}

fn next(choices: &[[String; 2]], current: Option<&[String; 2]>) -> Option<[String; 2]> {
    let Some([hull, weapon]) = current else {
        return choices.first().cloned();
    };
    let index = choices
        .iter()
        .position(|[h, w]| h.eq_ignore_ascii_case(hull) && w.eq_ignore_ascii_case(weapon))?;
    choices.get(index + 1).cloned()
}

impl Setup {
    pub(super) fn edit_products(&mut self, input: maps::Input) -> Result<()> {
        if input == maps::Input::Open {
            if self.designs.is_empty() {
                return Ok(());
            }
            let super::Map::Mission(dir, _) = &self.opts.map else {
                return Err("No installed map selected".into());
            };
            let data = crate::archive(dir)?;
            let entries = products::read(&data)?;
            if !entries
                .iter()
                .filter(|d| !d.default)
                .map(|d| &d.name)
                .eq(&self.designs)
            {
                return Err("Factory choices changed. Reopen setup.".into());
            }
            let cursor = entries
                .iter()
                .position(|entry| match &self.opts.factory_design {
                    None => entry.default,
                    Some([hull, weapon]) => {
                        entry.name[0].eq_ignore_ascii_case(hull)
                            && entry.name[1].eq_ignore_ascii_case(weapon)
                    }
                })
                .unwrap_or(0);
            self.product_models = super::showroom::load(&data, &entries);
            self.products = Some(maps::List { entries, cursor });
            return Ok(());
        }
        if input == maps::Input::Cancel {
            self.products = None;
            self.product_models = None;
        } else if let Some(list) = &mut self.products
            && let Some(index) = list.navigate(input)
        {
            let entry = &list.entries[index];
            let mut opts = self.opts.clone();
            opts.factory_design = (!entry.default).then(|| entry.name.clone());
            if entry.default {
                opts.factory_slots = 0;
            }
            // Keep both the list and the previous game if preview fails.
            self.preview_design(opts)?;
            self.products = None;
            self.product_models = None;
        }
        Ok(())
    }

    pub(super) fn design_slots(&self) -> u8 {
        if self.designs.is_empty() || self.opts.factory_design.is_none() {
            return 0;
        }
        self.opts
            .players
            .filter(|&n| (2..=16).contains(&n))
            .unwrap_or(0)
    }

    pub(super) fn design_button(&self) -> [f32; 4] {
        let width = if self.designs.is_empty() { 710. } else { 357. };
        [450., 16., width, 60.]
    }

    pub(super) fn design_key(&self, key: KeyCode) -> Option<u8> {
        use KeyCode::*;
        let slot = match key {
            Digit0 | Numpad0 => 0,
            Digit1 | Numpad1 => 1,
            Digit2 | Numpad2 => 2,
            Digit3 | Numpad3 => 3,
            Digit4 | Numpad4 => 4,
            Digit5 | Numpad5 => 5,
            Digit6 | Numpad6 => 6,
            Digit7 | Numpad7 => 7,
            Digit8 | Numpad8 => 8,
            Digit9 | Numpad9 => 9,
            F1 => 10,
            F2 => 11,
            F3 => 12,
            F4 => 13,
            F5 => 14,
            F6 => 15,
            _ => return None,
        };
        (slot < self.design_slots()).then_some(slot)
    }

    pub(super) fn toggle_design(&mut self, slot: u8) -> Result<()> {
        let count = self.design_slots();
        if slot >= count {
            return Ok(());
        }
        let mut opts = self.opts.clone();
        let updated = toggle(opts.factory_slots, count, slot);
        if updated.is_none() {
            opts.factory_design = None;
        }
        opts.factory_slots = updated.unwrap_or_default();
        self.preview_design(opts)
    }

    pub(super) fn cycle_design(&mut self) -> Result<()> {
        if self.designs.is_empty() {
            return Ok(());
        }
        let mut opts = self.opts.clone();
        opts.factory_design = next(&self.designs, opts.factory_design.as_ref());
        if opts.factory_design.is_none() {
            opts.factory_slots = 0;
        }
        self.preview_design(opts)
    }

    fn preview_design(&mut self, opts: Options) -> Result<()> {
        let game = Self::preview(&opts)?;
        if terrain_id(game.world().land()) != self.terrain {
            return Err("Terrain changed. Reopen setup.".into());
        }
        self.opts = opts;
        self.replace_preview(game);
        Ok(())
    }

    pub(super) fn draw_design(&self, c: &mut Canvas, x: f32, y: f32) {
        let world = self.game.world();
        let mask = world.factory_slots();
        let selected = |slot: u8| mask == 0 || mask & (1u16 << slot) != 0;
        let count = self.design_slots();
        let owner = (0..count).find(|&slot| selected(slot)).unwrap_or(0);
        let Some((price, ticks)) = world.factory_terms_for(Player(owner)) else {
            return;
        };
        let skinned = c.interface.is_some();
        if count != 0 {
            let hint = match count {
                11 => "0-9 F1   GOLD = CUSTOM".into(),
                12.. => format!("0-9 F1-F{}  GOLD = CUSTOM", count - 10),
                _ => format!("0-{}  GOLD = CUSTOM", count - 1),
            };
            if skinned {
                let top = y + if count <= 8 { 9. } else { 1. };
                interface::frame(c, 35, 0, [x + 914., top, 252., y + 84. - top]);
                interface::label(c, [x + 920., top + 6., 240., 21.], &hint, PAPER);
            } else {
                let scale = (240. / (9. * hint.len() as f32)).min(1.34);
                c.text(
                    x + 920.,
                    y + if count <= 8 { 19. } else { 12. },
                    &hint,
                    scale,
                    CYAN,
                );
            }
            for slot in 0..count {
                let [l, t, w, h] = slot_button(count, slot);
                let (label, size) = if count <= 4 {
                    (format!("P{slot}"), 1.8)
                } else {
                    (slot.to_string(), 1.35)
                };
                if skinned {
                    let rect = [x + l, y + t, w, h];
                    let active = selected(slot);
                    interface::frame(c, 3, if active { 4 } else { 0 }, rect);
                    interface::label(c, rect, &label, if active { GOLD } else { PAPER });
                    continue;
                }
                let (bg, fg) = if selected(slot) {
                    (GOLD, INK)
                } else {
                    (PANEL, PAPER)
                };
                c.rect(x + l, y + t, w, h, bg);
                c.text(
                    x + l + w * 0.5 - 4.5 * size * label.len() as f32,
                    y + t + h * 0.5 - 4. * size,
                    &label,
                    size,
                    fg,
                );
            }
        }
        if !self.designs.is_empty() {
            let [l, t, w, h] = OPEN;
            if skinned {
                interface::button(c, [x + l, y + t, w, h], [f32::NAN; 2], "L LIST", false);
            } else {
                c.rect(x + l, y + t, w, h, ACTIVE);
                c.text(x + l + 10., y + t + 23., "L LIST", 1.4, CYAN);
            }
        }
        let [l, t, w, h] = self.design_button();
        let (x, y) = (x + l, y + t);
        let (bg, label, accent) = if self.designs.is_empty() {
            (PANEL, "FACTORY", MUTED)
        } else {
            (ACTIVE, "D  FACTORY >", CYAN)
        };
        let name = match &self.opts.factory_design {
            Some([hull, weapon]) => format!("{hull} + {weapon}"),
            None => "Default vehicle".into(),
        };
        let terms = match (0..count)
            .find(|&slot| !selected(slot))
            .and_then(|slot| world.factory_terms_for(Player(slot)))
        {
            Some((cost, time)) => format!("{price} CR {ticks}T   DEFAULT {cost} CR {time}T"),
            None => format!("All players   {price} credits   {ticks} ticks"),
        };
        if skinned {
            let look = if self.designs.is_empty() { 35 } else { 3 };
            interface::frame(c, look, 0, [x, y, w, h]);
            interface::label(c, [x + 8., y + 6., 134., 23.], label, accent);
            interface::label(c, [x + 145., y + 6., w - 153., 23.], &name, PAPER);
            interface::label(c, [x + 8., y + 30., w - 16., 23.], &terms, GOLD);
            return;
        }
        c.rect(x, y, w, h, bg);
        c.text(x + 12., y + 11., label, 1.5, accent);
        let scale = ((w - 200.) / (9. * name.chars().count() as f32)).min(1.6);
        c.text(x + 185., y + 11., &name, scale, PAPER);
        let scale = ((w - 24.) / (9. * terms.len() as f32)).min(1.3);
        c.text(x + 12., y + 36., &terms, scale, GOLD);
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn cli_spelling_cycles_in_catalogue_order_and_wraps_to_default() {
        let designs = [["A".into(), "Gun1".into()], ["A".into(), "Gun2".into()]];
        assert_eq!(next(&designs, None), Some(designs[0].clone()));
        let pair = ["a".into(), "GUN1".into()];
        assert_eq!(next(&designs, Some(&pair)), Some(designs[1].clone()));
        assert_eq!(next(&designs, Some(&designs[1])), None);
        assert_eq!(next(&[], None), None);
    }

    #[test]
    fn player_tiles_and_shortcuts_cover_every_roster_without_clipping() -> Result<()> {
        use super::super::{Action, Picker};
        use KeyCode::*;
        let keys = [
            Digit0, Digit1, Digit2, Digit3, Digit4, Digit5, Digit6, Digit7, Digit8, Digit9, F1, F2,
            F3, F4, F5, F6,
        ];
        let opts = crate::options::parse("skirmish".into(), std::iter::once("--builders".into()))?;
        let mut menu = Setup::new(opts)?;
        let product = ["HULL".into(), "GUN".into()];
        menu.designs.push(product.clone());
        menu.opts.factory_design = Some(product);
        let c = Canvas::new(1200, 740);
        for count in 2..=16 {
            menu.opts.players = Some(count);
            for slot in 0..16 {
                let expected = (slot < count).then_some(Action::FactorySlot(slot));
                assert_eq!(menu.key(keys[usize::from(slot)]), expected);
                if slot >= count {
                    continue;
                }
                let [x, y, w, h] = slot_button(count, slot);
                assert!(x >= OPEN[0] + OPEN[2] && x + w <= 1160. && y + h < 86.);
                for offset in [1., w - 1.] {
                    assert_eq!(menu.click(&c, [x + offset, y + h / 2.]), expected);
                }
                let bit = 1u16 << slot;
                let others = roster_mask(count) ^ bit;
                assert_eq!(toggle(0, count, slot), Some(others));
                assert_eq!(toggle(others, count, slot), Some(0));
                assert_eq!(toggle(bit, count, slot), None);
            }
        }
        Ok(())
    }

    #[test]
    fn resizing_preserves_only_valid_partial_assignments() -> Result<()> {
        let mut opts = crate::options::parse(
            "skirmish".into(),
            "--builders --mission wd map --players 4 --factory-design hull gun --factory-slots 0,2"
                .split_whitespace()
                .map(String::from),
        )?;
        super::super::resize(&mut opts, 3);
        assert_eq!(opts.factory_slots, 0b101);
        super::super::resize(&mut opts, 2);
        assert_eq!(opts.factory_slots, 0);
        opts.factory_slots = 0b11;
        super::super::resize(&mut opts, 2);
        assert_eq!(opts.factory_slots, 0);
        opts.factory_slots = 1;
        super::super::resize(&mut opts, 5);
        assert_eq!(opts.factory_slots, 1);
        assert!(opts.factory_design.is_some());
        opts.factory_slots = 0x8001;
        super::super::resize(&mut opts, 16);
        assert_eq!(opts.factory_slots, 0x8001);
        super::super::resize(&mut opts, 15);
        assert_eq!(opts.factory_slots, 0);
        opts.factory_slots = u16::MAX;
        super::super::resize(&mut opts, 16);
        assert_eq!(opts.factory_slots, 0);
        assert!(opts.factory_design.is_some());
        Ok(())
    }

    #[test]
    fn product_list_owns_its_keys_and_rejects_stale_terrain_without_losing_setup() -> Result<()> {
        use super::super::{Action, Picker};
        use maps::Input;
        let opts = crate::options::parse("skirmish".into(), std::iter::once("--builders".into()))?;
        let mut setup = Setup::new(opts)?;
        let opening = setup.game.save();
        let standard = products::Product {
            number: 1,
            name: ["HULL".into(), "GUN".into()],
            default: true,
            price: 200,
            ticks: 40,
            profile: moon2510::world::FactoryProfile {
                hp: 100,
                armor: 10,
                range_half_tiles: 10,
                damage: 12,
                rounds: 1,
                delay: 8,
                effect: "DIRECT",
            },
        };
        let alternate = products::Product {
            number: 2,
            name: ["OTHER".into(), "GUN".into()],
            default: false,
            ..standard.clone()
        };
        setup.designs.push(alternate.name.clone());
        let canvas = Canvas::new(1200, 740);
        let open = Some(Action::Products(Input::Open));
        assert_eq!(setup.key(KeyCode::KeyL), open);
        assert_eq!(setup.click(&canvas, [875., 42.]), open);
        assert_eq!(setup.click(&canvas, [800., 42.]), Some(Action::Design));
        setup.products = Some(maps::List {
            entries: vec![standard, alternate],
            cursor: 0,
        });
        for key in [KeyCode::KeyM, KeyCode::KeyN, KeyCode::KeyD, KeyCode::Digit1] {
            assert_eq!(setup.key(key), None);
        }
        let step = setup.key(KeyCode::ArrowDown).unwrap();
        setup.apply(step);
        assert_eq!(setup.products.as_ref().unwrap().cursor, 1);
        assert!(setup.game.save() == opening);
        setup.terrain ^= 1;
        let pick = setup.click(&canvas, [200., 130.]).unwrap();
        assert_eq!(pick, Action::Products(Input::Select(0)));
        setup.apply(pick);
        assert!(setup.error.as_ref().unwrap().contains("Terrain changed"));
        assert!(setup.products.is_some());
        assert!(setup.game.save() == opening);
        setup.terrain ^= 1;
        setup.apply(setup.key(KeyCode::Enter).unwrap());
        assert!(setup.error.is_none() && setup.products.is_none());
        assert!(setup.game.save() == opening);
        Ok(())
    }

    #[test]
    fn built_in_maps_have_no_installed_design_control() -> Result<()> {
        use super::super::Picker;
        for flags in ["--arena", "--builders"] {
            let opts = crate::options::parse("skirmish".into(), std::iter::once(flags.into()))?;
            let setup = Setup::new(opts)?;
            assert_eq!(setup.key(KeyCode::KeyD), None);
            assert_eq!(setup.key(KeyCode::KeyL), None);
            assert_eq!(setup.click(&Canvas::new(1200, 740), [875., 42.]), None);
            assert_eq!(setup.key(KeyCode::Digit0), None);
            assert_eq!(setup.click(&Canvas::new(1200, 740), [800., 42.]), None);
        }
        Ok(())
    }
}
