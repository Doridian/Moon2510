//! A rotating recovery file for one live TCP participant. Only replace a
//! name we created for this run, and only after writing the entire bundle.
use moon2510::{peer::Peer, session::Session};
use std::fs::{self, File};
use std::io::{self, Write};
use std::path::{Path, PathBuf};

pub(super) struct RecoveryFile(PathBuf);

fn write_new(path: &Path, bytes: &[u8]) -> io::Result<()> {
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
        Ok(Self(path))
    }

    pub(super) fn path(&self) -> &Path {
        &self.0
    }

    pub(super) fn update(&self, peer: &Peer, game: &Session) -> io::Result<()> {
        self.replace(&peer.encode_recovery(game)?).map_err(|error| {
            io::Error::new(
                error.kind(),
                format!("cannot update recovery file {}: {error}", self.0.display()),
            )
        })
    }

    fn replace(&self, bytes: &[u8]) -> io::Result<()> {
        let mut temp = self.0.as_os_str().to_owned();
        temp.push(".part");
        let temp = Path::new(&temp);
        write_new(temp, bytes)?;
        if let Err(error) = fs::rename(temp, &self.0) {
            let _ = fs::remove_file(temp);
            return Err(error);
        }
        Ok(())
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn interrupted_update_preserves_the_last_complete_file() {
        let dir = std::env::temp_dir().join(format!("moon-recovery-test-{}", std::process::id()));
        fs::create_dir(&dir).unwrap();
        let path = dir.join("match");
        let temp = dir.join("match.part");
        write_new(&path, b"first").unwrap();
        let file = RecoveryFile(path.clone());
        assert!(write_new(&path, b"clobber").is_err());
        file.replace(b"second").unwrap();
        assert!(!temp.exists());
        write_new(&temp, b"partial").unwrap();
        assert!(file.replace(b"third").is_err());
        assert_eq!(fs::read(&path).unwrap(), b"second");
        assert_eq!(fs::read(&temp).unwrap(), b"partial");
        fs::remove_file(temp).unwrap();
        fs::remove_file(path).unwrap();
        fs::remove_dir(dir).unwrap();
    }
}
