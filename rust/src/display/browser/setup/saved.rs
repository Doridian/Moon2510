//! Loaded skirmishes keep their simulation settings. Do not render the
//! terrain or current unit positions before a player has chosen a side.
use super::*;

impl Setup {
    pub(super) fn saved_key(&self, key: KeyCode) -> Option<Action> {
        Some(match key {
            KeyCode::KeyN => Action::Network,
            KeyCode::Escape => Action::Quit,
            KeyCode::Enter | KeyCode::NumpadEnter => self.start_action(),
            _ if self.start_action() != Action::Start => return None,
            KeyCode::ArrowLeft | KeyCode::ArrowUp => Action::Change(4, false),
            KeyCode::ArrowRight | KeyCode::ArrowDown | KeyCode::Space => Action::Change(4, true),
            _ => return None,
        })
    }

    pub(super) fn change_controller(&mut self, next: bool) {
        let n = self.game.next_sequences().len() as u8;
        let here = if matches!(self.opts.mode, Mode::Demo) {
            n
        } else {
            self.opts.host_slot.unwrap_or(0)
        };
        let slot = (here + if next { 1 } else { n }) % (n + 1);
        self.opts.mode = if slot == n { Mode::Demo } else { Mode::Play };
        self.opts.host_slot = (slot < n).then_some(slot);
    }

    pub(super) fn draw_saved(&self, c: &mut Canvas, x: f32, y: f32) {
        let tick = format!("TICK {}", self.game.world().tick());
        let controller = (self.start_action() == Action::Start).then(|| {
            if matches!(self.opts.mode, Mode::Demo) {
                "Watch bots".to_owned()
            } else {
                format!("Play as P{}", self.opts.host_slot.unwrap_or(0))
            }
        });
        let message = self.error.as_deref().or_else(|| {
            self.game
                .finished()
                .then_some("This saved match has ended.")
        });
        let error = message.map(|s| s.chars().take(52).collect::<String>());
        network::summary(c, &self.opts, self.terrain, x + 730., y + 112.);
        let skinned = c.interface.is_some();
        if skinned {
            page_heading(c, [x, y], 650., "RESUME SKIRMISH", "SAVED GAME");
            interface::frame(c, 0, 0, [x + 24., y + 100., 682., 522.]);
            interface::frame(c, 35, 0, [x + 40., y + 112., 650., 267.]);
            let banner = [x + 54., y + 126., 622., 49.];
            interface::frame(c, 23, 0, banner);
            interface::heading(c, banner, &tick, GOLD);
        } else {
            c.text(x + 40., y + 35., "RESUME SKIRMISH", 3.4, PAPER);
            c.text(x + 40., y + 78., "SAVED GAME", 1.5, CYAN);
            c.rect(x + 40., y + 112., 650., 267., PANEL);
            c.text(x + 62., y + 137., &tick, 2.8, PAPER);
        }
        let line = |c: &mut Canvas, left, top, text: &str, size, color| {
            if skinned {
                interface::label(c, [x + 54., y + top - 10., 622., 32.], text, color);
            } else {
                c.text(x + left, y + top, text, size, color);
            }
        };
        line(c, 62., 204., "MAP, TEAMS AND FOG ARE LOCKED", 1.65, CYAN);
        line(
            c,
            62.,
            257.,
            "For network play, each peer needs a copy",
            1.55,
            PAPER,
        );
        line(
            c,
            62.,
            285.,
            "of the same save and the same terrain.",
            1.55,
            PAPER,
        );
        line(
            c,
            62.,
            338.,
            "Current unit positions stay hidden until play.",
            1.35,
            MUTED,
        );
        if let Some(label) = controller {
            let [l, t, w, h] = row(4);
            if skinned {
                interface::frame(c, 35, 0, [x + l, y + t, w, h]);
                interface::label(c, [x + 53., y + t, 174., h], "Control", GOLD);
                interface::label(c, [x + 295., y + t, 329., h], &label, GOLD);
            } else {
                c.rect(x + l, y + t, w, h, ACTIVE);
                c.text(x + l + 20., y + t + 23., "Control", 1.8, PAPER);
                c.text(
                    x + 460. - 9. * label.len() as f32,
                    y + t + 23.,
                    &label,
                    2.,
                    PAPER,
                );
            }
            for (left, sign) in [(235., "<"), (630., ">")] {
                if skinned {
                    interface::button(
                        c,
                        [x + left, y + t + 7., 54., h - 14.],
                        [f32::NAN; 2],
                        sign,
                        false,
                    );
                } else {
                    c.rect(x + left, y + t + 7., 54., h - 14., INK);
                    c.text(x + left + 17., y + t + 22., sign, 2.2, GOLD);
                }
            }
            line(
                c,
                40.,
                491.,
                "Left / Right selects a local player.",
                1.55,
                PAPER,
            );
            line(
                c,
                40.,
                530.,
                "Bots take the remaining slots in local play.",
                1.5,
                MUTED,
            );
        } else {
            line(c, 40., 430., "Enter opens network setup.", 1.7, CYAN);
        }
        if let Some(error) = error {
            line(c, 40., 591., &error, 1.35, GOLD);
        }
    }
}

#[cfg(test)]
use super::map_archives as maps;

#[cfg(test)]
mod tests {
    use super::*;
    use std::fs;

    struct Library(std::path::PathBuf);

    impl Drop for Library {
        fn drop(&mut self) {
            let _ = fs::remove_dir_all(&self.0);
        }
    }

    #[test]
    fn setup_matches_flat_and_arena_checkpoints_only_without_a_pinned_map() -> Result<()> {
        let setup = |args: &[&str]| {
            Setup::new(crate::options::parse(
                "skirmish".into(),
                args.iter().copied().map(str::to_owned),
            )?)
        };
        assert!(matches!(setup(&[])?.opts.map, Map::Arena));
        let root = std::env::temp_dir().join(format!("moon-builtin-{}", std::process::id()));
        fs::create_dir(&root)?;
        let library = Library(root);
        let file = library.0.join("checkpoint");
        let path = file.to_str().unwrap();
        for (land, label) in [(Land::flat(32, 16)?, "Flat"), (Land::arena(), "Arena")] {
            let mut game = crate::skirmish::start_match(land, 3, None, 712)?
                .with_teams(&[1, 2, 1])?
                .with_fog()?;
            game.advance(crate::local_turn(&game, Player(0), Vec::new())?)?;
            for (flag, bytes) in [
                ("--load", game.save()),
                ("--recover", Recovery::new(&game).encode()?),
            ] {
                fs::write(&file, bytes)?;
                let menu = setup(&[flag, path])?;
                assert_eq!(map_label(&menu.opts), label);
                assert_eq!(menu.opts.teams.as_deref(), Some(&[1, 2, 1][..]));
                assert!(menu.opts.fog);
                let start = menu.launch_data()?.expect("checkpoint launch");
                assert_eq!(matches!(&start, Start::Recover(_)), flag == "--recover");
                assert_eq!(start.game().save(), game.save());
                assert_eq!(setup(&["--arena", flag, path]).is_ok(), label == "Arena");
            }
        }
        Ok(())
    }

    // Both fixtures begin with the same raw LND3. Raise the first corner
    // so only the chosen copy matches the saved terrain.
    fn raised(mut archive: Vec<u8>) -> Vec<u8> {
        assert_eq!(&archive[8..12], b"LD\0\x03");
        archive[8 + 24] += 1;
        archive
    }

    #[test]
    fn browse_resumes_the_frozen_checkpoint_on_renamed_terrain() -> Result<()> {
        let root = std::env::temp_dir().join(format!("moon-resume-map-{}", std::process::id()));
        fs::create_dir(&root)?;
        let library = Library(root);
        let dir = library.0.to_str().unwrap();
        let file = library.0.join("previewed match");
        let renamed = library.0.join("renamed.wd");
        let data = crate::Archive::parse(raised(maps::decoy_only()))?;
        let (mission, land) = data.mission("ADecoy")?;
        let starts: Vec<_> = mission
            .starts()
            .iter()
            .map(|p| moon2510::world::Pos { x: p.x, y: p.y })
            .collect();
        let mut game = crate::skirmish::start_match(land, 2, Some(&starts), 712)?
            .with_teams(&[9, 4])?
            .with_fog()?;
        let earlier = game.save();
        let recovery = Recovery::new(&game).encode()?;
        game.advance(crate::local_turn(&game, Player(0), Vec::new())?)?;
        let expected = game.save();
        // The first entry has the original name but the wrong terrain.
        // HostField matches the land and has completely different starts.
        fs::write(library.0.join("first.wd"), maps::decoy_only())?;
        for (flag, bytes, replacement) in [
            ("--load", expected.clone(), earlier),
            ("--recover", Recovery::new(&game).encode()?, recovery),
        ] {
            fs::write(&renamed, raised(maps::archive(true)))?;
            fs::write(&file, bytes)?;
            let opts = crate::options::parse(
                "skirmish".into(),
                ["--browse", dir, flag, file.to_str().unwrap()]
                    .into_iter()
                    .map(String::from),
            )?;
            let mut menu = Setup::new(opts)?;
            assert_eq!(map_label(&menu.opts), "HostField");
            assert_eq!(menu.preview_save(), expected);
            assert_eq!(menu.opts.teams.as_deref(), Some(&[9, 4][..]));
            assert!(menu.opts.fog);
            assert_eq!(menu.network.is_some(), flag == "--recover");
            fs::write(&file, replacement)?;
            let start = menu.launch_data()?.expect("checkpoint launch");
            assert_eq!(matches!(&start, Start::Recover(_)), flag == "--recover");
            assert_eq!(start.game().save(), expected);
            if flag == "--load" {
                let played = menu.apply(Action::Start).expect("local resume");
                assert_eq!(played.state.game.save(), expected);
            }
            // The file was frozen, but current local assets still need to match.
            fs::write(&renamed, maps::archive(true))?;
            assert!(menu.launch_data().is_err());
        }
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_resume_keeps_controller_clicks_and_hides_the_battlefield() -> Result<()> {
        let data = crate::archive(std::env::var("MOON_WD")?)?;
        let mut menu = Setup::new(crate::options::parse(
            "skirmish".into(),
            ["--arena", "--players", "4", "--fog"]
                .into_iter()
                .map(String::from),
        )?)?;
        let before = menu.preview_save();
        // The setup already holds the game. Painting it must be independent
        // of the saved file's continued availability.
        menu.opts.load = Some("unavailable".into());
        let mut c = Canvas::new(1200, 740);
        c.interface = Some(interface::Interface::load(&data, "EDsolid")?.into());
        for (x, next) in [(260., false), (650., true)] {
            let action = menu.click(&c, [x, row(4)[1] + 30.]);
            assert_eq!(action, Some(Action::Change(4, next)));
            assert!(menu.apply(action.unwrap()).is_none());
            menu.draw_saved(&mut c, 0., 0.);
            assert!(c.vertices.iter().any(|v| v.uv[1] >= 2.));
            assert!(c.placements.instances.is_empty() && c.placements.surface.is_empty());
            assert_eq!(menu.preview_save(), before);
            c.vertices.clear();
        }
        Ok(())
    }

    #[test]
    fn loaded_roster_is_locked_and_survives_file_replacement() -> Result<()> {
        let mut game = crate::skirmish::builders(4, 12)?
            .with_teams(&[15, 9, 9, 15])?
            .with_fog()?;
        game.advance(crate::local_turn(&game, Player(1), Vec::new())?)?;
        let bytes = game.save();
        let file = std::env::temp_dir().join(format!("moon-loaded-{}.save", std::process::id()));
        crate::recovery_file::write_new(&file, &bytes)?;
        let opts = crate::options::parse(
            "skirmish".into(),
            ["--builders", "--load", file.to_str().unwrap()]
                .into_iter()
                .map(String::from),
        )?;
        let mut menu = Setup::new(opts)?;
        std::fs::write(&file, b"changed after inspection")?;
        let mut c = Canvas::new(1200, 740);
        menu.draw(&mut c);
        assert_eq!(menu.key(KeyCode::KeyT), None);
        assert_eq!(menu.click(&c, [750., 598.]), None);
        assert_eq!(menu.click(&c, [258., 143.]), None);
        assert_eq!(menu.opts.teams.as_deref(), Some([15, 9, 9, 15].as_slice()));
        assert!(menu.opts.fog);
        for key in [
            KeyCode::ArrowLeft,
            KeyCode::ArrowLeft,
            KeyCode::KeyN,
            KeyCode::Escape,
        ] {
            assert!(menu.apply(menu.key(key).unwrap()).is_none());
        }
        let played = menu.apply(Action::Start).unwrap().state;
        std::fs::remove_file(file)?;
        assert_eq!(played.player, Player(3));
        assert!(!played.auto);
        assert_eq!(played.game.save(), bytes);
        menu.apply(Action::Change(4, true));
        let watched = menu.apply(Action::Start).unwrap().state;
        assert!(watched.auto);
        assert_eq!(watched.game.save(), bytes);
        Ok(())
    }
}
