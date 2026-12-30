//! Native artifact selection shared by the replay and TCP tests.
//! Missing artifacts must never downgrade a three-platform run.
use std::path::{Path, PathBuf};

const LINUX: &str = "rust-x86_64-unknown-linux-gnu";
const WINDOWS: &str = "rust-x86_64-pc-windows-msvc";
const MAC: &str = "rust-aarch64-apple-darwin";

pub(crate) fn native_outputs() -> Option<Vec<PathBuf>> {
    let (root, targets): (_, &[_]) = match (
        std::env::var_os("MOON_INTERCHANGE"),
        std::env::var_os("MOON_INTERCHANGE_MAC_LINUX"),
        std::env::var_os("MOON_INTERCHANGE_LINUX_WINDOWS"),
    ) {
        (None, None, None) => return None,
        (Some(root), None, None) => (root, &[LINUX, WINDOWS, MAC]),
        (None, Some(root), None) => (root, &[LINUX, MAC]),
        (None, None, Some(root)) => (root, &[LINUX, WINDOWS]),
        _ => panic!("choose only one native artifact root"),
    };
    let root = PathBuf::from(root);
    assert!(root.is_dir(), "missing artifact root {}", root.display());
    let mut builds = Vec::new();
    for target in targets {
        let path = root.join(target);
        assert!(path.is_dir(), "missing native artifact {}", path.display());
        let dir = path.canonicalize().unwrap();
        assert!(
            !builds.contains(&dir),
            "duplicate native artifact {}",
            dir.display()
        );
        builds.push(dir);
    }
    Some(builds)
}

// A two-platform run takes the checkpoint and reference from the second
// build, so even a recording without a checkpoint crosses platforms.
pub(crate) fn roles(builds: &[PathBuf]) -> [&Path; 3] {
    match builds {
        [first, second, third] => [first, second, third],
        [first, second] => [first, second, second],
        _ => panic!("expected two or three native artifacts"),
    }
}
