//! Listing commands may be piped to a reader that stops before the last row.
use std::fs;
use std::process::Command;

// A single uncompressed campaign with an empty setup state and no missions.
fn archive() -> Vec<u8> {
    let mut eco = b"ECO\0".to_vec();
    for word in [2u32, 8, 0, 0, 0, 1, 0, 3] {
        eco.extend(word.to_le_bytes());
    }
    eco.extend([0; 3 * 20]); // campaign handlers
    eco.extend(20u32.to_le_bytes());
    eco.extend([0; 20 * 4]); // campaign events
    eco.extend(1u32.to_le_bytes());
    eco.push(0xc3); // return

    let mut data = b"\xff\xa1\xd0\x10WD\0\x02".to_vec();
    let offset = data.len() as u32;
    let size = eco.len() as u32;
    data.extend(eco);
    let mut directory = vec![0; 8];
    directory.extend(1u16.to_le_bytes());
    let path = b"Scripts/Test.ecoMP";
    directory.push(path.len() as u8);
    directory.extend(path);
    directory.push(0);
    for word in [offset, size, size] {
        directory.extend(word.to_le_bytes());
    }
    directory.extend((directory.len() as u32 + 4).to_le_bytes());
    data.extend(directory);
    data
}

#[test]
fn closed_pipe_during_listings_returns_an_error_without_panicking() {
    let dir = std::env::temp_dir().join(format!("moon-list-{}", std::process::id()));
    fs::create_dir(&dir).unwrap();
    fs::write(dir.join("Scripts.wd"), archive()).unwrap();
    for mode in ["campaigns", "scripts"] {
        let mut cmd = Command::new(env!("CARGO_BIN_EXE_moon2510"));
        cmd.arg(mode).arg(&dir);
        let ok = cmd.output().unwrap();
        assert!(ok.status.success(), "{ok:?}");
        assert!(String::from_utf8_lossy(&ok.stdout).contains("Scripts/Test.ecoMP"));

        let (read, write) = std::io::pipe().unwrap();
        drop(read);
        let result = cmd.stdout(write).output().unwrap();
        let diagnostic = String::from_utf8_lossy(&result.stderr);
        assert_eq!(result.status.code(), Some(1), "{mode} {diagnostic}");
        assert!(diagnostic.contains("moon2510:"), "{diagnostic}");
        assert!(!diagnostic.contains("panicked"), "{diagnostic}");
    }
    fs::remove_dir_all(dir).unwrap();
}
