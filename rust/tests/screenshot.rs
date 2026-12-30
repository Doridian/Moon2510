#![cfg(feature = "graphics")]

use std::fs;
use std::io::Cursor;
use std::path::PathBuf;
use std::process::{Command, Output};

struct Run(PathBuf);

impl Drop for Run {
    fn drop(&mut self) {
        let _ = fs::remove_dir_all(&self.0);
    }
}

impl Run {
    fn invoke(&self, args: &[&str], code: i32) -> Output {
        let output = Command::new(env!("CARGO_BIN_EXE_moon2510"))
            .current_dir(&self.0)
            .args(args)
            .arg("--builders")
            .output()
            .unwrap();
        assert_eq!(output.status.code(), Some(code), "{args:?}: {output:?}");
        output
    }

    // Record ticks 11..=30 so the requested tick 23 only works as an
    // absolute tick and falls between confirmed turn boundaries.
    fn demo(case: &str) -> (Self, Vec<u8>) {
        let dir = std::env::temp_dir().join(format!("moon-shot-{case}-{}", std::process::id()));
        fs::create_dir(&dir).unwrap();
        let run = Self(dir);
        run.invoke(
            &[
                "demo", "--fog", "--seed", "12", "--turns", "2", "--save", "start",
            ],
            0,
        );
        let demo = run.invoke(
            &[
                "demo", "--load", "start", "--turns", "4", "--record", "game.rec", "--save", "end",
                "--trace",
            ],
            0,
        );
        assert_eq!(demo.stdout.split_inclusive(|&b| b == b'\n').count(), 20);
        (run, demo.stdout)
    }
}

#[test]
fn screenshot_rejects_invalid_ticks_and_damaged_tails_before_rendering() {
    let (run, _) = Run::demo("invalid");
    let reject = |file, tick| {
        let out = run.invoke(
            &[
                "replay",
                file,
                "--screenshot",
                tick,
                "frame.png",
                "--save",
                "invalid.save",
            ],
            1,
        );
        assert!(!run.0.join("frame.png").exists());
        assert!(!run.0.join("invalid.save").exists());
        String::from_utf8_lossy(&out.stderr).into_owned()
    };
    assert!(reject("game.rec", "9").contains("before replay checkpoint at tick 10"));
    assert!(reject("game.rec", "31").contains("before requested tick 31"));

    let missing = run.invoke(
        &[
            "replay",
            "game.rec",
            "--perspective",
            "15",
            "--screenshot",
            "23",
            "absent.png",
        ],
        1,
    );
    assert!(String::from_utf8_lossy(&missing.stderr).contains("player 15 is absent"));
    assert!(!run.0.join("absent.png").exists());

    // Basin is 64 by 64. Test each upper bound with the other axis at zero.
    for [x, y, zoom] in [["64", "0", "0.4"], ["0", "64", "5"]] {
        let out = run.invoke(
            &[
                "replay",
                "game.rec",
                "--camera",
                x,
                y,
                zoom,
                "--screenshot",
                "23",
                "bad.png",
                "--save",
                "bad.save",
            ],
            1,
        );
        assert!(
            String::from_utf8_lossy(&out.stderr).contains("camera"),
            "{out:?}"
        );
        assert!(!run.0.join("bad.png").exists());
        assert!(!run.0.join("bad.save").exists());
    }

    let mut tape = fs::read(run.0.join("game.rec")).unwrap();
    let bad = run.0.join("broken.rec");
    let end = tape.len() - 4;
    fs::write(&bad, &tape[..end]).unwrap(); // Missing terminator.
    reject("broken.rec", "23");
    tape[end - 1] ^= 1; // Last turn's orders hash.
    fs::write(bad, tape).unwrap();
    assert!(reject("broken.rec", "23").contains("tick 30 orders diverged"));
}

#[test]
#[ignore = "requires a working GPU adapter or software Vulkan"]
fn screenshot_at_a_mid_turn_tick_preserves_the_full_trace_and_save() {
    let (run, expected) = Run::demo("gpu");
    let replay = run.invoke(
        &[
            "replay",
            "game.rec",
            "--screenshot",
            "23",
            "frame.png",
            "--trace",
            "--save",
            "replayed",
        ],
        0,
    );
    assert_eq!(replay.stdout, expected);
    let read = |name| fs::read(run.0.join(name)).unwrap();
    assert!(read("replayed") == read("end"));

    let bytes = read("frame.png");
    let image = |bytes: &[u8]| {
        let mut png = png::Decoder::new(Cursor::new(bytes)).read_info().unwrap();
        let mut pixels = vec![0; 1280 * 768 * 4];
        let frame = png.next_frame(&mut pixels).unwrap();
        png.finish().unwrap();
        assert_eq!((frame.width, frame.height), (1280, 768));
        assert_eq!(frame.color_type, png::ColorType::Rgba);
        assert_eq!(frame.bit_depth, png::BitDepth::Eight);
        pixels
    };
    let cyan = [0x48, 0xe6, 0xf4];
    let coral = [0xff, 0x79, 0x64];
    // Exclude the HUD, portrait buttons and tactical minimap.
    let count = |pixels: &[u8], color: [u8; 3]| {
        pixels
            .as_chunks::<{ 1280 * 4 }>()
            .0
            .iter()
            .skip(90)
            .take(570)
            .flat_map(|row| row[30 * 4..1020 * 4].as_chunks::<4>().0)
            .filter(|p| p[..3] == color)
            .count()
    };
    let first = image(&bytes);
    let home = count(&first, cyan);
    assert!(home > 0 && count(&first, coral) == 0);
    let other = run.invoke(
        &[
            "replay",
            "game.rec",
            "--perspective",
            "1",
            "--screenshot",
            "23",
            "p1.png",
            "--trace",
            "--save",
            "p1.save",
        ],
        0,
    );
    let second = image(&read("p1.png"));
    assert!(count(&second, coral) > 0 && count(&second, cyan) == 0);
    assert_eq!(other.stdout, expected);
    assert!(read("p1.save") == read("end"));

    // P0 starts at (9,9). Panning to P1's (54,54) at the same zoom must
    // leave P0 off screen without revealing P1 through the fog.
    let closeup = |tile, png, save| {
        let shot = run.invoke(
            &[
                "replay",
                "game.rec",
                "--camera",
                tile,
                tile,
                "5",
                "--screenshot",
                "23",
                png,
                "--trace",
                "--save",
                save,
            ],
            0,
        );
        assert_eq!(shot.stdout, expected);
        assert!(read(save) == read("end"));
        image(&read(png))
    };
    let near = closeup("9", "home.png", "home.save");
    assert!(count(&near, cyan) > home);
    assert_eq!(count(&near, coral), 0);
    let far = closeup("54", "away.png", "away.save");
    assert_eq!(count(&far, cyan) + count(&far, coral), 0);

    run.invoke(
        &["replay", "game.rec", "--screenshot", "10", "frame.png"],
        1,
    );
    assert!(read("frame.png") == bytes);
    run.invoke(
        &["replay", "game.rec", "--screenshot", "10", "start.png"],
        0,
    );
    assert!(read("start.png") != bytes);
}
