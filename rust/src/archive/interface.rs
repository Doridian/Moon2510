//! Optional presentation assets under Interface, including update archives.
use super::{Archive, Error, ErrorKind, Result, invalid, rooted_path};

// The largest installed backgrounds decode to 1,573,024 bytes.
pub(super) const MAX_BYTES: usize = 2 * 1024 * 1024;
// Keep links, including GUID links, distinct from terrain and model files
// that happen to use the same .dat and .tex suffixes.
pub(super) const KINDS: [&str; 3] = ["interface.tex", "interface.dat", "interface.int"];

pub(super) fn kind(ext: &[u8; 4]) -> Option<&'static str> {
    KINDS.into_iter().find(|key| {
        key.as_bytes()
            .last_chunk::<4>()
            .is_some_and(|suffix| suffix.eq_ignore_ascii_case(ext))
    })
}

impl Archive {
    /// Full Interface paths after overlay selection, without reading payloads.
    pub fn interface_files(&self) -> impl Iterator<Item = &str> {
        self.members
            .iter()
            .filter(|m| KINDS.contains(&m.extension))
            .map(|m| m.path.as_str())
    }

    /// Read a .tex, .dat or .int by filename or full Interface path.
    /// ASCII case and slash direction are ignored. The suffix is required.
    pub fn interface_file(&self, name: &str) -> Result<Vec<u8>> {
        // A WD name holds at most 255 single-byte characters.
        if name.len() > 2 * 255 {
            return Err(Error::new(
                ErrorKind::InvalidInput,
                "WD interface name too long",
            ));
        }
        let key = if name.contains(['/', '\\']) {
            name.replace('/', "\\")
        } else {
            format!("Interface\\{name}")
        };
        let kind = key
            .as_bytes()
            .last_chunk::<4>()
            .and_then(kind)
            .filter(|_| rooted_path(key.as_bytes(), b"Interface"))
            .ok_or_else(|| Error::new(ErrorKind::InvalidInput, "invalid WD interface name"))?;
        let member = self
            .members
            .iter()
            .find(|m| m.extension == kind && m.path.eq_ignore_ascii_case(&key))
            .ok_or_else(|| Error::new(ErrorKind::NotFound, "WD interface file not found"))?;
        let member = self.resolve(member)?;
        if member.size > MAX_BYTES || member.stored.len() > MAX_BYTES + 64 * 1024 {
            return Err(invalid("oversized WD interface file"));
        }
        Ok(self.contents(member)?.into_owned())
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::archive::{
        COMPRESSED, EXTERNAL, ID, VALUE,
        tests::{fixture, stamped},
    };

    #[test]
    fn interface_files_are_scoped_and_accept_both_slashes() -> Result<()> {
        let a = Archive::parse(fixture(
            true,
            &[
                ("Interface/Dial.tex", COMPRESSED),
                ("Interface/dialogs.dat", 0),
                ("Interface/interface.int", COMPRESSED),
                ("Interface/../bad.tex", 0),
                ("Interface/unrelated.txt", 0),
                ("Textures/Dial.tex", VALUE),
                ("Terrains/dialogs.dat", VALUE),
            ],
        ))?;
        let files = a.interface_files().collect::<Vec<_>>();
        assert_eq!(
            files,
            [
                r"Interface\Dial.tex",
                r"Interface\dialogs.dat",
                r"Interface\interface.int"
            ]
        );
        for file in files {
            assert!(a.interface_file(file)?.starts_with(b"LD\0\x03"));
        }
        assert_eq!(
            a.interface_file("dIAL.TEX")?,
            a.interface_file("INTERFACE/dial.tex")?
        );
        assert_ne!(a.interface_file("dial.tex")?, a.texture("dial")?);
        for bad in [
            "",
            "dial",
            "Interface/.tex",
            "../dial.tex",
            "Interface/../dial.tex",
            "Interface/./dial.tex",
            "Interface//dial.tex",
            "Textures/dial.tex",
            "C:/Interface/dial.tex",
            "Interface/file.wav",
        ] {
            assert_eq!(
                a.interface_file(bad).unwrap_err().kind(),
                ErrorKind::InvalidInput
            );
        }
        Ok(())
    }

    #[test]
    fn optional_interface_members_are_bounded_only_on_read() -> Result<()> {
        let a = Archive::parse(fixture(false, &[("Levels/A.lnd", 0)]))?;
        assert_eq!(a.interface_files().count(), 0);
        assert_eq!(
            a.interface_file("dial.tex").unwrap_err().kind(),
            ErrorKind::NotFound
        );
        let path = "Interface/dial.tex";
        let mut bytes = fixture(false, &[(path, COMPRESSED), ("Levels/A.lnd", 0)]);
        let dir = bytes.len() - u32::from_le_bytes(*bytes.last_chunk().unwrap()) as usize;
        let size = dir + 10 + 1 + path.len() + 1 + 8;
        bytes[size..size + 4].copy_from_slice(&(MAX_BYTES as u32 + 1).to_le_bytes());
        let a = Archive::parse(bytes)?;
        a.land("A")?;
        assert_eq!(
            a.interface_file(path).unwrap_err().to_string(),
            "oversized WD interface file"
        );
        Ok(())
    }

    #[test]
    fn interface_overlay_uses_stamps_and_keeps_links_inside_the_namespace() -> Result<()> {
        use std::fs;
        let dir = std::env::temp_dir().join(format!("moon-interface-{}", std::process::id()));
        fs::create_dir(&dir)?;
        fs::write(
            dir.join("InterfaceEx.wd"),
            stamped(
                false,
                &[("Interface/Bkg00.tex", VALUE), ("Textures/Bkg00.tex", ID)],
                2,
                7,
                "",
            ),
        )?;
        fs::write(
            dir.join("Update21.wd"),
            stamped(true, &[("interface/bkg00.TEX", COMPRESSED)], 3, 8, ""),
        )?;
        for (name, link) in [
            ("alias", "Interface/Bkg00.tex"),
            ("outside", "Textures/Bkg00.tex"),
            ("guid", ">07070707-0707-0707-0707-070707070707"),
        ] {
            let path = format!("Interface/{name}.tex");
            fs::write(
                dir.join(format!("{name}.wd")),
                stamped(false, &[(&path, EXTERNAL)], 4, 0, link),
            )?;
        }
        let a = Archive::open(&dir)?;
        assert_eq!(a.interface_files().count(), 4);
        let updated = a.interface_file("Bkg00.tex")?;
        assert!(updated.starts_with(b"LD\0\x03"));
        assert_eq!(updated, a.interface_file("alias.tex")?);
        for path in ["outside.tex", "guid.tex"] {
            assert_eq!(
                a.interface_file(path).unwrap_err().kind(),
                ErrorKind::NotFound
            );
        }
        drop(a);
        fs::remove_dir_all(dir)
    }

    #[test]
    #[ignore = "requires MOON_WD with Interface, InterfaceEx and Update21"]
    fn installed_interface_overlay() -> Result<()> {
        let dir = std::path::PathBuf::from(std::env::var_os("MOON_WD").unwrap());
        let data = Archive::open(&dir)?;
        let update = Archive::parse(std::fs::read(dir.join("Update21.wd"))?)?;
        assert_eq!(data.interface_files().count(), 81);
        assert_eq!(update.interface_files().count(), 6);
        for path in data.interface_files() {
            let bytes = data.interface_file(path)?;
            assert!(!bytes.is_empty(), "{path}");
            if path.to_ascii_lowercase().ends_with(".tex") {
                assert!(bytes.starts_with(b"TEX\0"), "{path}");
            }
        }
        for path in update.interface_files() {
            assert!(
                data.interface_file(path)? == update.interface_file(path)?,
                "{path}"
            );
        }
        Ok(())
    }
}
