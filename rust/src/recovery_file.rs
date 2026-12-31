//! A rotating recovery file for one live TCP participant. Only replace a
//! name we created for this run, and only after writing the entire bundle.
use moon2510::{peer::Peer, session::Session};
use std::ffi::OsString;
use std::fs::{self, File};
use std::io::{self, Read, Write};
use std::path::{Path, PathBuf};
use unicode_normalization::UnicodeNormalization;

pub(super) struct RecoveryFile {
    path: PathBuf,
    // One locally encoded bundle, bounded by MAX_RECOVERY.
    previous: Vec<u8>,
}

fn part_path(path: &Path) -> PathBuf {
    let mut name = path.as_os_str().to_owned();
    name.push(".part");
    name.into()
}

fn output_key(path: &Path) -> io::Result<PathBuf> {
    // A dangling symlink also occupies a name for create_new.
    match fs::symlink_metadata(path) {
        Ok(_) => return Err(io::ErrorKind::AlreadyExists.into()),
        Err(e) if e.kind() == io::ErrorKind::NotFound => {}
        Err(e) => return Err(e),
    }
    // Path::file_name strips a trailing slash or '/.', but neither can
    // be part of a new file path.
    let name = path
        .file_name()
        .filter(|name| {
            path.as_os_str()
                .as_encoded_bytes()
                .ends_with(name.as_encoded_bytes())
        })
        .ok_or_else(|| io::Error::new(io::ErrorKind::InvalidInput, "expected a file name"))?;
    // Resolve directory links and '..' in filesystem order. The final
    // component must be absent, so canonicalize only its parent.
    let parent = path
        .parent()
        .filter(|p| !p.as_os_str().is_empty())
        .unwrap_or(Path::new("."));
    let dir = fs::canonicalize(parent)?;
    if !dir.is_dir() {
        return Err(io::ErrorKind::NotADirectory.into());
    }
    Ok(dir.join(name))
}

// Approximate case-insensitive volumes conservatively during preflight.
// Compare components so a non-Unicode parent cannot hide a Unicode alias in
// the leaf. Keep opaque names byte-distinct apart from the old ASCII fold.
fn folded_output(path: &Path) -> impl Iterator<Item = OsString> {
    path.components().map(|part| {
        let name = part.as_os_str();
        match name.to_str() {
            Some(s) => s
                .nfc()
                .flat_map(char::to_lowercase)
                .flat_map(char::to_uppercase)
                .nfc()
                .collect::<String>()
                .into(),
            None => name.to_ascii_uppercase(),
        }
    })
}

/// Diagnose output problems before anyone plays. A name that is taken or a
/// missing directory found at the end would cost the whole game.
/// No files are reserved here. All writes still require create_new.
pub(super) fn preflight(opts: &crate::options::Options) -> crate::Result<()> {
    let temp = opts.autosave.as_deref().map(part_path);
    let mut outputs: Vec<(&str, PathBuf)> = Vec::new();
    for (flag, path) in [
        (
            "--screenshot",
            opts.screenshot.as_ref().map(|(_, path)| Path::new(path)),
        ),
        (
            "--effects",
            opts.effects.as_ref().map(|(_, path)| Path::new(path)),
        ),
        ("--save-journal", opts.save_journal.as_deref()),
        ("--record", opts.record.as_deref().map(Path::new)),
        ("--save", opts.save.as_deref().map(Path::new)),
        ("--autosave", opts.autosave.as_deref()),
        ("--autosave .part", temp.as_deref()),
    ] {
        let Some(path) = path else { continue };
        let key =
            output_key(path).map_err(|e| format!("cannot use {flag} {}: {e}", path.display()))?;
        if let Some((other, _)) = outputs.iter().find(|(_, prior)| {
            *prior == key
                || cfg!(any(windows, target_os = "macos"))
                    && folded_output(prior).eq(folded_output(&key))
        }) {
            return Err(format!("{flag} {} conflicts with {other}", path.display()).into());
        }
        outputs.push((flag, key));
    }
    Ok(())
}

pub(super) fn write_new(path: &Path, bytes: &[u8]) -> io::Result<()> {
    let mut file = File::create_new(path)?;
    if let Err(error) = file.write_all(bytes).and_then(|()| file.sync_all()) {
        drop(file);
        let _ = fs::remove_file(path);
        return Err(error);
    }
    Ok(())
}

impl RecoveryFile {
    pub(super) fn create(path: PathBuf, peer: &Peer, game: &Session) -> io::Result<Self> {
        let bytes = peer.encode_recovery(game)?;
        write_new(&path, &bytes).map_err(|error| {
            io::Error::new(
                error.kind(),
                format!("cannot create recovery file {}: {error}", path.display()),
            )
        })?;
        Ok(Self {
            path,
            previous: bytes,
        })
    }

    pub(super) fn path(&self) -> &Path {
        &self.path
    }

    pub(super) fn update(&mut self, peer: &Peer, game: &Session) -> io::Result<()> {
        self.replace(peer.encode_recovery(game)?).map_err(|error| {
            io::Error::new(
                error.kind(),
                format!(
                    "cannot update recovery file {}: {error}",
                    self.path.display()
                ),
            )
        })
    }

    fn check_previous(&self) -> io::Result<()> {
        let changed = || io::Error::new(io::ErrorKind::AlreadyExists, "checkpoint changed on disk");
        let meta = fs::symlink_metadata(&self.path)?;
        if !meta.is_file() || meta.len() != self.previous.len() as u64 {
            return Err(changed());
        }
        let mut file = File::open(&self.path)?;
        let mut buffer = [0; 8192];
        for expected in self.previous.chunks(buffer.len()) {
            let block = &mut buffer[..expected.len()];
            file.read_exact(block)?;
            if block != expected {
                return Err(changed());
            }
        }
        if file.read(&mut [0])? != 0 {
            return Err(changed());
        }
        Ok(())
    }

    fn replace(&mut self, bytes: Vec<u8>) -> io::Result<()> {
        let part = part_path(&self.path);
        write_new(&part, &bytes)?;
        // Check immediately before rotation. A concurrent writer can still
        // race the rename, so each running peer needs its own output path.
        if let Err(error) = self
            .check_previous()
            .and_then(|()| fs::rename(&part, &self.path))
        {
            let _ = fs::remove_file(&part);
            return Err(error);
        }
        self.previous = bytes;
        Ok(())
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn network_modes() -> impl Iterator<Item = &'static str> {
        ["host", "join"]
            .into_iter()
            .chain(cfg!(feature = "graphics").then_some("skirmish"))
    }

    fn check(mode: &str, paths: &[(&str, &Path)]) -> crate::Result<()> {
        let args = matches!(mode, "host" | "join")
            .then(|| "127.0.0.1:2510".to_owned())
            .into_iter()
            .chain(
                paths
                    .iter()
                    .flat_map(|(flag, path)| [flag.to_string(), path.display().to_string()]),
            );
        preflight(&crate::options::parse(mode.to_owned(), args)?)
    }

    #[test]
    #[cfg(feature = "graphics")]
    fn replay_effects_preflight_preserves_existing_files_and_rejects_aliases() -> crate::Result<()>
    {
        let dir = std::env::temp_dir().join(format!("moon-effects-output-{}", std::process::id()));
        fs::create_dir(&dir)?;
        let data = dir.join("WDFiles");
        fs::create_dir(&data)?;
        let audio = dir.join("clip.wav");
        let checkpoint = dir.join("clip.save");
        let check = |output: &Path, flag: &str, other: &Path| {
            let args = [
                "match.rec",
                "--campaign",
                data.to_str().unwrap(),
                "campaignED_LS",
                "--frames",
                "0",
                "4",
                "--effects",
                data.to_str().unwrap(),
                output.to_str().unwrap(),
                flag,
                other.to_str().unwrap(),
            ];
            let opts = crate::options::parse("replay".into(), args.into_iter().map(str::to_owned))?;
            preflight(&opts)
        };
        check(&audio, "--save", &checkpoint)?;
        assert!(!audio.exists() && !checkpoint.exists());
        for flag in ["--save", "--save-journal"] {
            let error = check(&audio, flag, &data.join("../clip.wav"))
                .unwrap_err()
                .to_string();
            assert!(
                error.contains("--effects") && error.contains(flag),
                "{error}"
            );
        }
        write_new(&audio, b"keep")?;
        for output in [&audio, &dir.join("missing/clip.wav")] {
            let error = check(output, "--save", &checkpoint)
                .unwrap_err()
                .to_string();
            assert!(error.contains("--effects"), "{error}");
        }
        assert_eq!(fs::read(&audio)?, b"keep");
        assert!(!checkpoint.exists());
        fs::remove_file(audio)?;
        fs::remove_dir(data)?;
        fs::remove_dir(dir)?;
        Ok(())
    }

    // These used to fail only after the mission had been won.
    #[test]
    fn local_play_refuses_an_unusable_output_before_it_starts() -> crate::Result<()> {
        let dir = std::env::temp_dir().join(format!("moon-local-{}", std::process::id()));
        fs::create_dir(&dir)?;
        let taken = dir.join("taken");
        write_new(&taken, b"keep")?;
        let fresh = dir.join("fresh");
        let data = dir.display().to_string();
        let campaign = |save: &Path, journal: &Path| {
            let args = [
                "--campaign",
                &data,
                "campaignUCS_LS",
                "--save",
                &save.display().to_string(),
                "--save-journal",
                &journal.display().to_string(),
            ]
            .map(str::to_owned);
            preflight(&crate::options::parse("play".into(), args.into_iter())?)
        };
        for path in [&taken, &dir.join("missing/file")] {
            for flag in ["--save", "--record"] {
                let error = check("play", &[(flag, path)]).unwrap_err().to_string();
                assert!(error.contains(flag), "{error}");
            }
            for (save, journal, flag) in [
                (path.as_path(), fresh.as_path(), "--save"),
                (fresh.as_path(), path.as_path(), "--save-journal"),
            ] {
                let error = campaign(save, journal).unwrap_err().to_string();
                assert!(error.contains(&format!("{flag} ")), "{error}");
            }
        }
        assert!(campaign(&fresh, &fresh).is_err());
        campaign(&fresh, &dir.join("journal"))?;
        assert_eq!(fs::read(&taken)?, b"keep");
        assert!(!fresh.exists());
        fs::remove_file(taken)?;
        fs::remove_dir(dir)?;
        Ok(())
    }

    #[test]
    fn network_preflight_checks_all_names_without_reserving_them() -> crate::Result<()> {
        let dir = std::env::temp_dir().join(format!("moon-outputs-{}", std::process::id()));
        fs::create_dir(&dir)?;
        let record = dir.join("match.rec");
        let save = dir.join("match.save");
        let resume = dir.join("match.resume");
        let part = dir.join("match.resume.part");
        let paths: [(&str, &Path); 3] = [
            ("--record", &record),
            ("--save", &save),
            ("--autosave", &resume),
        ];
        for mode in network_modes() {
            check(mode, &paths)?;
            assert!(fs::read_dir(&dir)?.next().is_none());
            for path in [&record, &save, &resume, &part] {
                write_new(path, b"keep")?;
                let error = check(mode, &paths).unwrap_err().to_string();
                assert!(error.contains(&path.display().to_string()), "{error}");
                assert_eq!(fs::read(path)?, b"keep");
                fs::remove_file(path)?;
            }
        }
        assert!(check("join", &[("--record", &dir.join("missing/file"))]).is_err());
        assert!(check("join", &[("--record", &dir.join("missing/"))]).is_err());
        assert!(check("host", &[("--save", &dir)]).is_err());
        fs::remove_dir(dir)?;
        Ok(())
    }

    #[test]
    fn preflight_catches_output_aliases() -> crate::Result<()> {
        let dir = std::env::temp_dir().join(format!("moon-aliases-{}", std::process::id()));
        fs::create_dir(&dir)?;
        let child = dir.join("child");
        fs::create_dir(&child)?;
        let file = dir.join("match");
        let alias = child.join("../match");
        let part = child.join("../match.part");
        for (first, second, path) in [
            ("--record", "--save", &alias),
            ("--autosave", "--record", &file),
            ("--autosave", "--save", &alias),
            ("--autosave", "--record", &part),
            ("--autosave", "--save", &part),
        ] {
            for mode in network_modes() {
                let error = check(mode, &[(first, &file), (second, path)])
                    .unwrap_err()
                    .to_string();
                assert!(
                    error.contains(first) && error.contains(second),
                    "{mode} {error}"
                );
            }
        }
        assert!(check("play", &[("--record", &file), ("--save", &alias)]).is_err());
        #[cfg(any(windows, target_os = "macos"))]
        assert!(
            check(
                "join",
                &[("--record", &file), ("--save", &dir.join("MATCH"))]
            )
            .is_err()
        );
        #[cfg(unix)]
        {
            let link = dir.join("link");
            std::os::unix::fs::symlink(&child, &link)?;
            assert!(
                check(
                    "host",
                    &[
                        ("--save", &link.join("one")),
                        ("--record", &child.join("one"))
                    ]
                )
                .is_err()
            );
            fs::remove_file(&link)?;
            std::os::unix::fs::symlink(&file, &link)?;
            assert!(check("join", &[("--record", &link)]).is_err());
            assert!(link.is_symlink());
            fs::remove_file(link)?;
        }
        fs::remove_dir(child)?;
        fs::remove_dir(dir)?;
        Ok(())
    }

    #[test]
    fn network_preflight_unicode_sibling_and_part_aliases() -> crate::Result<()> {
        let dir = std::env::temp_dir().join(format!("moon-unicode-{}", std::process::id()));
        fs::create_dir(&dir)?;
        let resume = dir.join("Équipe.resume");
        for (name, flag) in [
            ("équipe.resume", "--autosave"),
            ("E\u{301}quipe.resume", "--autosave"),
            ("e\u{301}quipe.resume.PART", "--autosave .part"),
        ] {
            let alias = dir.join(name);
            let expected = if flag == "--autosave" {
                resume.clone()
            } else {
                part_path(&resume)
            };
            assert!(folded_output(&expected).eq(folded_output(&alias)));
            for mode in network_modes() {
                let result = check(mode, &[("--autosave", &resume), ("--record", &alias)]);
                if cfg!(any(windows, target_os = "macos")) {
                    let error = result.unwrap_err().to_string();
                    assert!(
                        error.contains(flag) && error.contains("--record"),
                        "{error}"
                    );
                } else {
                    result?;
                }
            }
        }
        check(
            "host",
            &[
                ("--autosave", &resume),
                ("--record", &dir.join("Equipe.resume.part")),
            ],
        )?;
        fs::remove_dir(dir)?;
        Ok(())
    }

    #[cfg(unix)]
    #[test]
    fn folded_output_preserves_non_unicode_components() {
        use std::os::unix::ffi::OsStrExt;
        fn raw(bytes: &[u8]) -> &Path {
            Path::new(std::ffi::OsStr::from_bytes(bytes))
        }
        let dir = raw(b"folder-\xff");
        let other = raw(b"folder-\xfe");
        let first = dir.join("Équipe");
        assert!(folded_output(&first).eq(folded_output(&dir.join("e\u{301}quipe"))));
        assert!(!folded_output(&first).eq(folded_output(&other.join("Équipe"))));
        assert!(folded_output(dir).eq(folded_output(raw(b"FOLDER-\xff"))));
    }

    #[test]
    fn interrupted_update_preserves_the_last_complete_file() {
        let dir = std::env::temp_dir().join(format!("moon-recovery-test-{}", std::process::id()));
        fs::create_dir(&dir).unwrap();
        let path = dir.join("match");
        let temp = dir.join("match.part");
        write_new(&path, b"first").unwrap();
        let mut file = RecoveryFile {
            path: path.clone(),
            previous: b"first".to_vec(),
        };
        assert!(write_new(&path, b"clobber").is_err());
        file.replace(b"second".to_vec()).unwrap();
        assert!(!temp.exists());
        write_new(&temp, b"partial").unwrap();
        assert!(file.replace(b"third".to_vec()).is_err());
        assert_eq!(fs::read(&path).unwrap(), b"second");
        assert_eq!(fs::read(&temp).unwrap(), b"partial");
        fs::remove_file(temp).unwrap();
        fs::remove_file(path).unwrap();
        fs::remove_dir(dir).unwrap();
    }

    #[test]
    fn rotation_checks_the_entire_previous_bundle_and_can_retry() -> io::Result<()> {
        let dir = std::env::temp_dir().join(format!("moon-rotate-{}", std::process::id()));
        fs::create_dir(&dir)?;
        let path = dir.join("match");
        let part = part_path(&path);
        let previous = vec![9; 8193];
        let mut file = RecoveryFile {
            path: path.clone(),
            previous: previous.clone(),
        };
        let mut refuse = || {
            assert!(file.replace(vec![4]).is_err());
            assert!(!part.exists());
        };
        refuse();
        assert!(!path.exists());
        fs::create_dir(&path)?;
        refuse();
        fs::remove_dir(&path)?;
        #[cfg(unix)]
        {
            let target = dir.join("other");
            write_new(&target, &previous)?;
            std::os::unix::fs::symlink(&target, &path)?;
            refuse();
            assert!(path.is_symlink());
            fs::remove_file(&path)?;
            fs::remove_file(target)?;
        }
        let mut changed = previous.clone();
        changed[8192] = 0;
        write_new(&path, &changed)?;
        refuse();
        assert_eq!(fs::read(&path)?, changed);
        fs::write(&path, &previous)?;
        file.replace(vec![5])?;
        file.replace(vec![6])?;
        assert_eq!(fs::read(&path)?, [6]);
        fs::remove_file(path)?;
        fs::remove_dir(dir)
    }
}
