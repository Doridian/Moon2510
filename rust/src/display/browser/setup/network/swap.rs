//! Recovery can swap the two live peers without switching either player's
//! side. A fresh file has no authoritative assignment of remote bots.
use super::super::NETWORK;
use super::{ACTIVE, CYAN, Canvas, Network, Options, Result, action};

impl Network {
    pub(super) fn known_pair(&self, opts: &Options) -> Option<Vec<u8>> {
        let count = opts.players?;
        let cfg = &self.config;
        let bots = if cfg.hosting {
            opts.bots.clone()
        } else if let Some(roster) = &cfg.roster {
            roster.bots.clone()
        } else {
            self.swap_bots.clone().unwrap_or_default()
        };
        // A guest can have joined manually. Never infer bots from an
        // occupied slot, and do not choose among several possible hosts.
        (bots.len() + 2 == usize::from(count)
            && cfg.slot != cfg.host_slot
            && [cfg.slot, cfg.host_slot]
                .iter()
                .all(|id| *id < count && !bots.contains(id)))
        .then_some(bots)
    }

    pub(in crate::display::browser::setup) fn swap_host(
        &mut self,
        opts: &mut Options,
    ) -> Result<()> {
        let Some(bots) = self.swap_bots.as_deref() else {
            return Err("No two-peer recovery assignment".into());
        };
        let cfg = &mut self.config;
        if self.draft.is_some() || !cfg.recovery {
            return Err("Finish editing before changing host".into());
        }
        cfg.assign_bots(opts, if cfg.hosting { &[] } else { bots })?;
        std::mem::swap(&mut cfg.host_slot, &mut cfg.slot);
        cfg.toggle_role();
        self.focus = super::ADDRESS;
        self.caret = None;
        Ok(())
    }

    pub(super) fn swap_rect(&self) -> [f32; 4] {
        let [x, y, w, h] = NETWORK;
        [x, y, if self.config.hosting { 248. } else { w }, h]
    }

    pub(super) fn draw_swap(&self, c: &mut Canvas, [x, y]: [f32; 2]) {
        let [l, t, w, h] = self.swap_rect();
        let label = if self.config.hosting {
            let rest = NETWORK[2] - w - 6.;
            let text = if self.focus == super::ADDRESS {
                "BOTS"
            } else {
                "B  BOTS"
            };
            action(c, [x + l + w + 6., y + t, rest, h], text, ACTIVE, CYAN);
            format!("H JOIN AS P{}", self.config.host_slot)
        } else {
            format!("H HOST AS P{}", self.config.slot)
        };
        action(c, [x + l, y + t, w, h], &label, ACTIVE, CYAN);
    }
}

#[cfg(test)]
mod tests {
    use super::super::{HOST, Input, KeyCode, ROLE};
    use super::*;
    use crate::options::parse;

    fn setup(count: u8) -> crate::Result<Options> {
        parse(
            "skirmish".into(),
            ["--players".into(), count.to_string()].into_iter(),
        )
    }

    #[test]
    fn swapping_requires_a_known_pair_and_explicit_recovery() -> crate::Result<()> {
        let mut opts = setup(3)?;
        let mut form = Network::new(&opts);
        assert_eq!(form.key(KeyCode::KeyH), None);
        form.config.toggle_role();
        assert_eq!(form.known_pair(&opts), None);
        // Another connection can occupy P2 without being a bot.
        form.config.adopt(3, 0, 0, 2, 40);
        let mut review = form.into_recovery(&opts);
        assert_eq!(review.key(KeyCode::KeyH), None);
        assert!(review.swap_host(&mut opts).is_err());
        assert!(!review.config.hosting && opts.bots.is_empty());

        let mut form = Network::new(&opts);
        form.config.toggle_role();
        form.config.adopt(3, 0, 4, 2, 40);
        let mut review = form.into_recovery(&opts);
        assert_eq!(review.key(KeyCode::KeyH), Some(Input::SwapHost));
        review.swap_host(&mut opts)?;
        assert!(review.config.hosting);
        assert_eq!(review.config.host_slot, 1);
        assert_eq!(opts.bots, [2]);
        review.swap_host(&mut opts)?;
        assert_eq!(review.config.slot, 1);
        assert!(!review.config.hosting && opts.bots.is_empty());
        review.apply(Input::Change(HOST, true));
        assert_eq!(review.key(KeyCode::KeyH), None);
        review.apply(Input::Change(ROLE, true));
        assert!(review.swap_host(&mut opts).is_err());
        Ok(())
    }
}
