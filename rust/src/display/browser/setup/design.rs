//! Installed builders can assign an alternate factory product to selected slots.
use super::{
    ACTIVE, CYAN, Canvas, GOLD, INK, KeyCode, MUTED, Map, Options, PANEL, PAPER, Player, Result,
    Setup, terrain_id,
};
use moon2510::research::{Mode, Queue};

pub(super) fn slot_button(slot: u8) -> [f32; 4] {
    [920. + 61. * f32::from(slot), 40., 56., 36.]
}

// Keep the archive order. Map changes within this catalogue use the same PAR.
pub(super) fn choices(opts: &Options) -> Result<Vec<[String; 2]>> {
    let Map::Mission(dir, _) = &opts.map else {
        return Ok(Vec::new());
    };
    if !opts.builders {
        return Ok(Vec::new());
    }
    let params = crate::archive(dir)?.parameters()?;
    let queue = Queue::new(2, Mode::Skirmish)?;
    let mut choices = Vec::new();
    for design in params.ground_designs(&queue)? {
        if params.is_builder_default(&design)? {
            continue;
        }
        // Match the campaign selector's bound on installed hull/gun pairs.
        if choices.len() == 4096 {
            return Err("too many vehicle designs".into());
        }
        choices.push([design.hull.to_owned(), design.weapon.to_owned()]);
    }
    Ok(choices)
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
    pub(super) fn design_slots(&self) -> u8 {
        if self.designs.is_empty() || self.opts.factory_design.is_none() {
            return 0;
        }
        self.opts
            .players
            .filter(|&n| (2..=4).contains(&n))
            .unwrap_or(0)
    }

    pub(super) fn design_button(&self) -> [f32; 4] {
        let width = if self.design_slots() > 0 { 460. } else { 710. };
        [450., 16., width, 60.]
    }

    pub(super) fn design_key(&self, key: KeyCode) -> Option<u8> {
        use KeyCode::*;
        let slot = match key {
            Digit0 | Numpad0 => 0,
            Digit1 | Numpad1 => 1,
            Digit2 | Numpad2 => 2,
            Digit3 | Numpad3 => 3,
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
        let all = (1u8 << count) - 1;
        let selected = if opts.factory_slots == 0 {
            all
        } else {
            opts.factory_slots
        };
        let updated = selected ^ (1 << slot);
        if updated == 0 {
            opts.factory_design = None;
        }
        opts.factory_slots = if updated == all { 0 } else { updated };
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
        self.game = game;
        self.opts = opts;
        Ok(())
    }

    pub(super) fn draw_design(&self, c: &mut Canvas, x: f32, y: f32) {
        let world = self.game.world();
        let mask = world.factory_slots();
        let selected = |slot: u8| mask == 0 || mask & (1u8 << slot) != 0;
        let count = self.design_slots();
        let owner = (0..count).find(|&slot| selected(slot)).unwrap_or(0);
        let Some((price, ticks)) = world.factory_terms_for(Player(owner)) else {
            return;
        };
        if count != 0 {
            c.text(
                x + 920.,
                y + 19.,
                &format!("0-{}  GOLD = CUSTOM", count - 1),
                1.34,
                CYAN,
            );
            for slot in 0..count {
                let [l, t, w, h] = slot_button(slot);
                let (bg, fg) = if selected(slot) {
                    (GOLD, INK)
                } else {
                    (PANEL, PAPER)
                };
                c.rect(x + l, y + t, w, h, bg);
                c.text(x + l + 12., y + t + 11., &format!("P{slot}"), 1.8, fg);
            }
        }
        let [l, t, w, h] = self.design_button();
        let (x, y) = (x + l, y + t);
        let (bg, label, accent) = if self.designs.is_empty() {
            (PANEL, "FACTORY", MUTED)
        } else {
            (ACTIVE, "D  FACTORY >", CYAN)
        };
        c.rect(x, y, w, h, bg);
        c.text(x + 12., y + 11., label, 1.5, accent);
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
        Ok(())
    }

    #[test]
    fn built_in_maps_have_no_installed_design_control() -> Result<()> {
        use super::super::Picker;
        for flags in ["--arena", "--builders"] {
            let opts = crate::options::parse("skirmish".into(), std::iter::once(flags.into()))?;
            let setup = Setup::new(opts)?;
            assert_eq!(setup.key(KeyCode::KeyD), None);
            assert_eq!(setup.key(KeyCode::Digit0), None);
            assert_eq!(setup.click(&Canvas::new(1200, 740), [800., 42.]), None);
        }
        Ok(())
    }
}
