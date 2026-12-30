//! All players in an installed construction skirmish share one factory product.
use super::{
    ACTIVE, CYAN, Canvas, GOLD, INK, MUTED, Map, Options, PANEL, PAPER, Result, Setup, terrain_id,
};
use moon2510::research::{Mode, Queue};

pub(super) const BUTTON: [f32; 4] = [450., 16., 710., 60.];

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
    pub(super) fn cycle_design(&mut self) -> Result<()> {
        if self.designs.is_empty() {
            return Ok(());
        }
        let mut opts = self.opts.clone();
        opts.factory_design = next(&self.designs, opts.factory_design.as_ref());
        let game = Self::preview(&opts)?;
        if terrain_id(game.world().land()) != self.terrain {
            return Err("Terrain changed. Reopen setup.".into());
        }
        self.game = game;
        self.opts = opts;
        Ok(())
    }

    pub(super) fn draw_design(&self, c: &mut Canvas, x: f32, y: f32) {
        let Some((price, ticks)) = self.game.world().factory_terms() else {
            return;
        };
        let [l, t, w, h] = BUTTON;
        let (x, y) = (x + l, y + t);
        let (bg, label, accent) = if self.designs.is_empty() {
            (PANEL, "FACTORY", MUTED)
        } else {
            (ACTIVE, "D  FACTORY >", CYAN)
        };
        c.rect(x, y, w, h, bg);
        c.text(x + 15., y + 23., label, 1.6, accent);
        c.rect(x + 208., y + 9., 2., h - 18., INK);
        let name = match &self.opts.factory_design {
            Some([hull, weapon]) => format!("{hull} + {weapon}"),
            None => "Default vehicle".into(),
        };
        let terms = format!("All players   {price} credits   {ticks} ticks");
        for (text, top, size, color) in [(name, 11., 1.65, PAPER), (terms, 36., 1.3, GOLD)] {
            let scale = ((w - 242.) / (9. * text.chars().count() as f32)).min(size);
            c.text(x + 226., y + top, &text, scale, color);
        }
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
    fn built_in_maps_have_no_installed_design_control() -> Result<()> {
        use super::super::{KeyCode, Picker};
        for flags in ["--arena", "--builders"] {
            let opts = crate::options::parse("skirmish".into(), std::iter::once(flags.into()))?;
            let setup = Setup::new(opts)?;
            assert_eq!(setup.key(KeyCode::KeyD), None);
            assert_eq!(setup.click(&Canvas::new(1200, 740), [800., 42.]), None);
        }
        Ok(())
    }
}
