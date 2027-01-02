//! Switch only fresh installed openings. Keep the setup intact until the
//! requested rules, archive member, roster and factory recipes all validate.
use super::{Catalog, Map, Mode, Options, Result, Session, Setup, design, map_label, terrain_id};
use crate::host_settings::Source;

#[derive(Clone, Copy, PartialEq, Eq)]
enum Rules {
    Placements,
    Builders,
    Stock,
}

impl Rules {
    fn current(opts: &Options) -> Self {
        if opts.builders {
            Self::Builders
        } else if opts.placements.is_some() {
            Self::Placements
        } else {
            Self::Stock
        }
    }

    fn next(self) -> Self {
        match self {
            Self::Placements => Self::Builders,
            Self::Builders => Self::Stock,
            Self::Stock => Self::Placements,
        }
    }

    fn label(self) -> &'static str {
        match self {
            Self::Placements => "PLACEMENTS",
            Self::Builders => "BUILDERS",
            Self::Stock => "STOCK",
        }
    }
}

struct Opening {
    opts: Options,
    catalog: Catalog,
    game: Session,
    designs: Vec<[String; 2]>,
}

impl Setup {
    pub(super) fn rules_label(&self) -> Option<&'static str> {
        (matches!(self.opts.map, Map::Mission(..))
            && matches!(self.opts.mode, Mode::Play | Mode::Demo)
            && self.opts.settings == Source::Manual
            && self.opts.load.is_none()
            && self.opts.recover.is_none()
            && self.recovery.is_none()
            && self.game.world().tick() == 0)
            .then(|| Rules::current(&self.opts).label())
    }

    fn opening_for(&self, rules: Rules, dir: &str, name: &str) -> Result<Opening> {
        let mut opts = self.opts.clone();
        opts.builders = rules == Rules::Builders;
        opts.credits = opts.credits.filter(|_| opts.builders);
        opts.placements = (rules == Rules::Placements).then(|| dir.to_owned());
        if self.catalog.browsing {
            opts.map = Map::Browse(dir.into());
        }
        let mut catalog = Catalog::open(&mut opts)?;
        let count = opts.players.unwrap_or(2);
        let game = if catalog.browsing {
            // The same terrain can have different mission starts. Match the
            // entire archive member, never its list index or display label.
            let current = catalog
                .choices(count)
                .into_iter()
                .find(|entry| catalog.member(entry.index).is_some_and(|m| m.name == name));
            if let Some(entry) = current {
                match catalog.choose(&mut opts, entry.index) {
                    Ok(game) => game,
                    // Builders need connected sites near ore. Only the
                    // preview checks whether the advertised limit fits.
                    Err(e)
                        if opts.builders
                            && e.downcast_ref::<std::io::Error>()
                                .is_some_and(|e| e.kind() == std::io::ErrorKind::Unsupported) =>
                    {
                        catalog.preview(&mut opts, None)?
                    }
                    Err(e) => return Err(e),
                }
            } else {
                catalog.preview(&mut opts, None)?
            }
        } else {
            // A --mission choice remains pinned even if another member
            // would be playable under the requested rules.
            if catalog.capacity() < count {
                return Err(format!("Only {} slots on this map.", catalog.capacity()).into());
            }
            Self::preview(&opts)?
        };
        let designs = design::choices(&opts)?;
        Ok(Opening {
            opts,
            catalog,
            game,
            designs,
        })
    }

    /// What every side starts with, where that can still be changed.
    pub(super) fn funds(&self) -> Option<u32> {
        self.rules_label()
            .and_then(|_| self.game.world().builder_funds())
    }

    pub(super) fn cycle_funds(&mut self) -> Result<()> {
        let now = self.funds().ok_or("Credits require installed builders")?;
        let mut amounts = moon2510::world::BUILDER_FUNDS;
        amounts.sort_unstable();
        let next = amounts.iter().position(|&n| n == now).unwrap_or(0) + 1;
        let mut opts = self.opts.clone();
        opts.credits = Some(amounts[next % amounts.len()]);
        let game = Self::preview(&opts)?;
        self.opts = opts;
        self.replace_preview(game);
        Ok(())
    }

    pub(super) fn cycle_rules(&mut self) -> Result<()> {
        if self.rules_label().is_none() {
            return Err("Rules require a fresh installed skirmish.".into());
        }
        let Map::Mission(dir, name) = &self.opts.map else {
            return Err("Select an installed mission first.".into());
        };
        if self
            .opts
            .placements
            .as_ref()
            .is_some_and(|params| params != dir)
        {
            return Err("Separate --placements archive locks these rules.".into());
        }
        if self.opts.factory_design.is_some() || self.opts.factory_slots != 0 {
            return Err("Choose the default factory design first (L).".into());
        }
        let next = Rules::current(&self.opts).next();
        let (opening, skipped) = match self.opening_for(next, dir, name) {
            Ok(opening) => (opening, false),
            Err(_) => match self.opening_for(next.next(), dir, name) {
                Ok(opening) => (opening, true),
                Err(_) => {
                    let count = self.opts.players.unwrap_or(2);
                    return Err(if count > 2 {
                        format!("No other rules for {count}. Try fewer players.").into()
                    } else {
                        "No other rules fit this map and archive.".into()
                    });
                }
            },
        };
        let Opening {
            opts,
            catalog,
            game,
            designs,
        } = opening;
        let terrain = terrain_id(game.world().land());
        let changed = matches!(&opts.map, Map::Mission(_, member) if member != name);
        let prior = if changed {
            terrain_id(&crate::terrain(self.opts.map.clone())?.0)
        } else {
            terrain
        };
        if self.terrain != prior {
            return Err("Terrain changed. Reopen setup.".into());
        }
        let mode = Rules::current(&opts).label();
        self.error = match (skipped, changed) {
            (true, true) => Some(format!("Skipped {}. New map for {mode}.", next.label())),
            (true, false) => Some(format!("{} unavailable. Using {mode}.", next.label())),
            (false, true) => Some(format!("Map changed to {}", map_label(&opts))),
            (false, false) => None,
        };
        self.terrain = terrain;
        self.catalog = catalog;
        self.opts = opts;
        self.designs = designs;
        self.product_models = None;
        self.product_order = Default::default();
        self.replace_preview(game);
        Ok(())
    }
}

#[cfg(test)]
mod tests {
    use super::super::{Action, KeyCode, Picker};
    use super::*;

    fn setup(flags: &[&str]) -> Result<Setup> {
        Setup::new(crate::options::parse(
            "skirmish".into(),
            flags.iter().map(|flag| (*flag).to_owned()),
        )?)
    }

    #[test]
    fn only_fresh_installed_openings_can_switch_rules() -> Result<()> {
        let mut menu = setup(&["--arena"])?;
        let opening = menu.preview_save();
        assert_eq!(menu.rules_label(), None);
        assert!(menu.key(KeyCode::KeyB).is_none());
        assert!(menu.cycle_rules().is_err());
        menu.opts.map = Map::Mission("data".into(), "member".into());
        assert_eq!(menu.rules_label(), Some("STOCK"));
        menu.opts.load = Some("checkpoint".into());
        assert_eq!(menu.rules_label(), None);
        menu.opts.load = None;
        menu.opts.recover = Some("recovery".into());
        assert_eq!(menu.rules_label(), None);
        menu.opts.recover = None;
        menu.opts.settings = Source::Preview { bots: 0 };
        assert_eq!(menu.rules_label(), None);
        menu.opts.settings = Source::Manual;
        menu.opts.placements = Some("external.wd".into());
        assert!(
            menu.cycle_rules()
                .unwrap_err()
                .to_string()
                .contains("--placements")
        );
        assert_eq!(menu.opts.placements.as_deref(), Some("external.wd"));
        assert_eq!(menu.preview_save(), opening);
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to installed WDFiles"]
    fn installed_rules_keep_the_mission_teams_fog_and_local_seat() -> Result<()> {
        let dir = std::env::var("MOON_WD")?;
        let mut menu = setup(&[
            "--mission",
            &dir,
            "marenectaris",
            "--placements",
            &dir,
            "--teams",
            "4,8",
            "--seed",
            "712",
            "--fog",
        ])?;
        menu.set_seat(Some(1))?;
        let opening = menu.preview_save();
        for expected in ["BUILDERS", "STOCK", "PLACEMENTS"] {
            let action = menu.key(KeyCode::KeyB).unwrap();
            assert_eq!(action, Action::Rules);
            assert!(menu.apply(action).is_none());
            assert!(menu.error.is_none(), "{:?}", menu.error);
            assert_eq!(menu.rules_label(), Some(expected));
            assert!(!menu.catalog.browsing);
            assert!(matches!(&menu.opts.map, Map::Mission(path, name)
                if path == &dir && name == "marenectaris"));
            assert_eq!(menu.opts.host_slot, Some(1));
            assert_eq!(menu.opts.players, Some(2));
            assert_eq!(menu.opts.teams.as_deref(), Some(&[4, 8][..]));
            assert_eq!(menu.opts.seed, Some(712));
            assert!(menu.game.world().fog_enabled());
            assert_eq!(menu.game.world().builder_skirmish(), expected == "BUILDERS");
            assert_eq!(menu.designs.is_empty(), expected != "BUILDERS");
            assert_eq!(
                menu.launch_data()?.unwrap().game().save(),
                menu.preview_save()
            );
        }
        assert_eq!(menu.preview_save(), opening);
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to installed WDFiles"]
    fn installed_rule_switch_refuses_to_drop_design_seats_or_bots() -> Result<()> {
        let dir = std::env::var("MOON_WD")?;
        let mut menu = setup(&[
            "--builders",
            "--mission",
            &dir,
            "marenectaris",
            "--players",
            "16",
            "--bots",
            "15",
        ])?;
        let opening = menu.preview_save();
        assert!(menu.cycle_rules().is_err());
        assert_eq!(menu.preview_save(), opening);
        menu.cycle_design()?;
        menu.toggle_design(0)?;
        let split = menu.preview_save();
        let slots = menu.opts.factory_slots;
        assert_ne!(slots, 0);
        assert!(
            menu.cycle_rules()
                .unwrap_err()
                .to_string()
                .contains("default factory")
        );
        assert_eq!(menu.preview_save(), split);
        assert_eq!(menu.opts.players, Some(16));
        assert_eq!(menu.opts.bots, [15]);
        assert_eq!(menu.opts.factory_slots, slots);
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to installed WDFiles"]
    fn installed_browse_rebuilds_eligible_catalog_and_matches_preview() -> Result<()> {
        let dir = std::env::var("MOON_WD")?;
        let mut menu = setup(&["--browse", &dir, "--placements", &dir])?;
        let choices = menu.catalog.choices(2).len();
        let Map::Mission(_, original) = menu.opts.map.clone() else {
            panic!("unresolved archive")
        };
        menu.cycle_rules()?;
        assert_eq!(menu.rules_label(), Some("BUILDERS"));
        assert!(menu.catalog.browsing);
        assert!(menu.catalog.choices(2).len() > choices);
        assert_eq!(
            menu.catalog
                .choices(2)
                .iter()
                .filter(|entry| entry.selected)
                .count(),
            1
        );
        assert_eq!(menu.catalog.capacity(), 16);
        assert!(!menu.designs.is_empty());
        if matches!(&menu.opts.map, Map::Mission(_, member) if member != &original) {
            assert!(menu.error.is_some());
        }
        assert_eq!(
            menu.launch_data()?.unwrap().game().save(),
            menu.preview_save()
        );
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_starting_credits_cycle_and_reach_the_match() -> Result<()> {
        let dir = std::env::var("MOON_WD")?;
        let mut menu = setup(&["--browse", &dir, "--builders"])?;
        // The factory panel beside the heading once covered this button.
        let c = crate::display::Canvas::new(1200, 740);
        for at in [[230., 60.], [327., 72.], [425., 85.]] {
            assert_eq!(menu.click(&c, at), Some(Action::Funds));
        }
        let [left, _, width, _] = super::super::FUNDS_BUTTON;
        assert!(left + width <= menu.design_button()[0]);
        let mut seen = Vec::new();
        for _ in 0..moon2510::world::BUILDER_FUNDS.len() {
            assert_eq!(menu.key(KeyCode::KeyC), Some(Action::Funds));
            assert!(menu.apply(Action::Funds).is_none());
            assert_eq!(menu.error, None);
            seen.push(menu.funds().unwrap());
        }
        assert_eq!(seen, [30_000, 50_000, 100_000, 5_000, 10_000, 20_000]);
        menu.apply(Action::Funds);
        let game = menu.apply(Action::Start).unwrap().state.game;
        assert_eq!(game.world().credits(moon2510::world::Player(1)), 30_000);
        // Other rules have no such choice and must not inherit it.
        while menu.opts.builders {
            menu.apply(Action::Rules);
        }
        assert_eq!((menu.funds(), menu.opts.credits), (None, None));
        assert_eq!(menu.key(KeyCode::KeyC), None);
        Ok(())
    }
}
