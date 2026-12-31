#![cfg(feature = "graphics")]

use std::fs;
use std::io::{self, Cursor, Read};
use std::path::PathBuf;
use std::process::{Command, Output, Stdio};

#[path = "support/effects.rs"]
mod effects;

const ROW: usize = 1280 * 4;
const FRAME: usize = ROW * 768;

fn image(bytes: &[u8]) -> Vec<u8> {
    let mut png = png::Decoder::new(Cursor::new(bytes)).read_info().unwrap();
    let mut pixels = vec![0; FRAME];
    let frame = png.next_frame(&mut pixels).unwrap();
    png.finish().unwrap();
    assert_eq!((frame.width, frame.height), (1280, 768));
    assert_eq!(frame.color_type, png::ColorType::Rgba);
    assert_eq!(frame.bit_depth, png::BitDepth::Eight);
    pixels
}

struct Run(PathBuf, &'static str);

impl Drop for Run {
    fn drop(&mut self) {
        let _ = fs::remove_dir_all(&self.0);
    }
}

impl Run {
    fn new(case: &str, map: &'static str) -> Self {
        let dir = std::env::temp_dir().join(format!("moon-shot-{case}-{}", std::process::id()));
        fs::create_dir(&dir).unwrap();
        Self(dir, map)
    }

    fn invoke(&self, args: &[&str], code: i32) -> Output {
        let output = Command::new(env!("CARGO_BIN_EXE_moon2510"))
            .current_dir(&self.0)
            .args(args)
            .arg(self.1)
            .output()
            .unwrap();
        assert_eq!(
            output.status.code(),
            Some(code),
            "{args:?}: {}",
            String::from_utf8_lossy(&output.stderr)
        );
        output
    }

    // Record ticks 11..=30 so the requested tick 23 only works as an
    // absolute tick and falls between confirmed turn boundaries.
    fn demo(case: &str) -> (Self, Vec<u8>) {
        let run = Self::new(case, "--builders");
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
#[ignore = "requires a working GPU adapter or software Vulkan"]
fn frames_with_effects_preserve_pixels_and_sync_the_first_shot() {
    let run = Run::new("effects", "--arena");
    let (recording, end) = effects::duel();
    fs::write(run.0.join("game.rec"), &recording).unwrap();
    fs::write(run.0.join("Sounds.wd"), effects::archive()).unwrap();
    let read = |name| fs::read(run.0.join(name)).unwrap();

    // The last turn follows the selected clip. A bad digest must leave both
    // streams untouched, including the WAV header.
    let mut broken = recording;
    let last = broken.len() - 5;
    broken[last] ^= 1;
    fs::write(run.0.join("broken.rec"), broken).unwrap();
    let bad = run.invoke(
        &[
            "replay",
            "broken.rec",
            "--frames",
            "6",
            "6",
            "--effects",
            ".",
            "bad.wav",
            "--save",
            "bad.save",
        ],
        1,
    );
    assert!(String::from_utf8_lossy(&bad.stderr).contains("tick 15 orders diverged"));
    assert!(bad.stdout.is_empty());
    assert!(!run.0.join("bad.wav").exists());
    assert!(!run.0.join("bad.save").exists());

    let quiet = run.invoke(
        &[
            "replay",
            "game.rec",
            "--frames",
            "0",
            "1",
            "--effects",
            ".",
            "quiet.wav",
        ],
        0,
    );
    assert_eq!(quiet.stdout.len(), 6 * FRAME);
    drop(quiet);
    let silence = read("quiet.wav");
    assert!(effects::samples(&silence, 2).iter().all(|&b| b == 0));

    // Reusing the silent clip's name must fail before any video is sent.
    let refused = run.invoke(
        &[
            "replay",
            "game.rec",
            "--frames",
            "6",
            "6",
            "--effects",
            ".",
            "quiet.wav",
            "--save",
            "refused.save",
        ],
        1,
    );
    assert!(refused.stdout.is_empty());
    assert!(read("quiet.wav") == silence);
    assert!(!run.0.join("refused.save").exists());

    let shot = run.invoke(
        &[
            "replay",
            "game.rec",
            "--frames",
            "6",
            "6",
            "--effects",
            ".",
            "shot.wav",
            "--save",
            "mixed.save",
        ],
        0,
    );
    assert_eq!(shot.stdout.len(), 3 * FRAME);
    assert!(
        effects::samples(&read("shot.wav"), 1)
            .iter()
            .any(|&b| b != 0)
    );
    let plain = run.invoke(
        &[
            "replay",
            "game.rec",
            "--frames",
            "6",
            "6",
            "--save",
            "plain.save",
        ],
        0,
    );
    assert!(shot.stdout == plain.stdout);
    assert!(read("mixed.save") == end && read("plain.save") == end);
}

#[test]
#[ignore = "requires a working GPU adapter or software Vulkan"]
fn frames_with_effects_remove_incomplete_audio_when_the_encoder_quits() {
    let run = Run::new("effects-closed", "--arena");
    fs::write(run.0.join("game.rec"), effects::duel().0).unwrap();
    fs::write(run.0.join("Sounds.wd"), effects::archive()).unwrap();
    let mut child = Command::new(env!("CARGO_BIN_EXE_moon2510"))
        .current_dir(&run.0)
        .args(["replay", "game.rec", run.1, "--frames", "6", "7"])
        .args(["--effects", ".", "lost.wav", "--save", "lost.save"])
        .stdout(Stdio::piped())
        .stderr(Stdio::piped())
        .spawn()
        .unwrap();
    // Start reading the second tick so the first tick of audio has already
    // been mixed. Dropping the reader breaks the remaining video writes.
    let limit = (3 * FRAME + 1) as u64;
    let mut video = child.stdout.take().unwrap().take(limit);
    let encoder = std::thread::spawn(move || io::copy(&mut video, &mut io::sink()));
    let output = child.wait_with_output().unwrap();
    let received = encoder.join().unwrap().unwrap();
    let message = String::from_utf8_lossy(&output.stderr);
    assert_eq!(received, limit, "{message}");
    assert_eq!(output.status.code(), Some(1), "{message}");
    assert!(
        message.contains("moon2510:") && !message.contains("panicked"),
        "{message}"
    );
    assert!(!run.0.join("lost.wav").exists());
    assert!(!run.0.join("lost.save").exists());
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
    let cyan = [0x48, 0xe6, 0xf4];
    let coral = [0xff, 0x79, 0x64];
    // Exclude the HUD, portrait buttons and tactical minimap.
    let count = |pixels: &[u8], color: [u8; 3]| {
        pixels
            .as_chunks::<ROW>()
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

#[test]
fn frames_reject_invalid_ranges_and_damaged_tails_before_streaming() {
    let (run, _) = Run::demo("frames-invalid");
    let reject = |file, first, last| {
        let out = run.invoke(
            &[
                "replay",
                file,
                "--frames",
                first,
                last,
                "--save",
                "invalid.save",
            ],
            1,
        );
        assert!(out.stdout.is_empty(), "emitted {} bytes", out.stdout.len());
        assert!(!run.0.join("invalid.save").exists());
        String::from_utf8_lossy(&out.stderr).into_owned()
    };
    assert!(reject("game.rec", "9", "15").contains("before replay checkpoint"));
    assert!(reject("game.rec", "15", "31").contains("before requested tick"));

    let mut tape = fs::read(run.0.join("game.rec")).unwrap();
    let bad = run.0.join("broken.rec");
    let end = tape.len() - 4;
    fs::write(&bad, &tape[..end]).unwrap();
    reject("broken.rec", "15", "16");
    tape[end - 1] ^= 1;
    fs::write(bad, tape).unwrap();
    assert!(reject("broken.rec", "15", "16").contains("tick 30 orders diverged"));
}

#[test]
#[ignore = "requires a working GPU adapter or software Vulkan"]
fn frames_cross_a_turn_boundary_and_match_the_settled_screenshots() {
    let (run, _) = Run::demo("frames-gpu");
    let replay = |args: &[&str]| {
        let mut command = vec![
            "replay",
            "game.rec",
            "--perspective",
            "1",
            "--camera",
            "54",
            "54",
            "3",
        ];
        command.extend_from_slice(args);
        run.invoke(&command, 0).stdout
    };
    let bytes = replay(&["--frames", "15", "16", "--save", "frames.save"]);
    assert_eq!(bytes.len(), 6 * FRAME);
    let read = |name| fs::read(run.0.join(name)).unwrap();
    assert!(read("frames.save") == read("end"));

    // The tick counter in the header stays fixed for all three samples.
    // The third sample renders the same settled board as a standalone PNG.
    const HEADER: usize = 48 * ROW;
    let samples = bytes.as_chunks::<FRAME>().0;
    assert!(samples[2][..HEADER] != samples[5][..HEADER]);
    for (group, (tick, file)) in samples
        .as_chunks::<3>()
        .0
        .iter()
        .zip([("15", "15.png"), ("16", "16.png")])
    {
        assert!(replay(&["--screenshot", tick, file]).is_empty());
        let png = image(&read(file));
        assert!(
            group.iter().all(|s| s[..HEADER] == png[..HEADER]),
            "tick {tick} header"
        );
        assert!(
            group[2].as_slice() == png.as_slice(),
            "tick {tick} settled frame"
        );
    }
}

#[test]
#[ignore = "requires a working GPU adapter or software Vulkan"]
fn no_hud_frames_match_the_png_and_preserve_player_fog() {
    let (run, _) = Run::demo("no-hud");
    let replay = |player: &str, args: &[&str]| {
        let mut command = vec![
            "replay",
            "game.rec",
            "--perspective",
            player,
            "--camera",
            "54",
            "54",
            "3",
        ];
        command.extend_from_slice(args);
        run.invoke(&command, 0).stdout
    };
    let read = |name| fs::read(run.0.join(name)).unwrap();
    let frames = replay(
        "1",
        &["--no-hud", "--frames", "15", "15", "--save", "clean.save"],
    );
    assert_eq!(frames.len(), 3 * FRAME);
    assert!(read("clean.save") == read("end"));
    replay(
        "1",
        &[
            "--no-hud",
            "--screenshot",
            "15",
            "clean.png",
            "--save",
            "shot.save",
        ],
    );
    let clean = image(&read("clean.png"));
    assert!(frames[2 * FRAME..] == clean[..]);
    assert!(read("shot.save") == read("end"));

    // The normal HUD paints opaque bars across the outermost scanlines.
    // The same bands above and below the builder should show textured ground.
    replay("1", &["--screenshot", "15", "normal.png"]);
    let normal = image(&read("normal.png"));
    let ink = [0x0a, 0x11, 0x1b];
    let unseen = [0x0f, 0x1b, 0x27];
    for line in [0, FRAME - ROW] {
        let center = line + 576 * 4..line + 704 * 4;
        assert!(
            normal[center.clone()]
                .as_chunks::<4>()
                .0
                .iter()
                .all(|p| p[..3] == ink)
        );
        let ground = clean[center].as_chunks::<4>().0;
        assert!(ground.iter().any(|p| p[..3] != ink && p[..3] != unseen));
        assert!(ground.iter().any(|p| *p != ground[0]));
    }

    // P0 has never seen this part of the map, even with the camera over P1.
    assert!(
        clean
            .as_chunks::<4>()
            .0
            .iter()
            .any(|p| p[..3] == [0xff, 0x79, 0x64])
    );
    replay("0", &["--no-hud", "--screenshot", "15", "hidden.png"]);
    let hidden = image(&read("hidden.png"));
    assert!(hidden.as_chunks::<4>().0.iter().all(|p| p[..3] == unseen));
}

#[test]
#[ignore = "requires a working GPU adapter or software Vulkan"]
fn frames_accept_a_single_checkpoint_and_stop_on_a_closed_encoder() {
    let (run, _) = Run::demo("opening-frames");
    let export = ["replay", "game.rec", "--frames", "10", "10"];
    let bytes = run.invoke(&export, 0).stdout;
    assert_eq!(bytes.len(), 3 * FRAME);
    run.invoke(
        &["replay", "game.rec", "--screenshot", "10", "checkpoint.png"],
        0,
    );
    let checkpoint = image(&fs::read(run.0.join("checkpoint.png")).unwrap());
    assert!(
        bytes
            .as_chunks::<FRAME>()
            .0
            .iter()
            .all(|s| s.as_slice() == checkpoint.as_slice())
    );

    let (read, write) = std::io::pipe().unwrap();
    drop(read);
    let output = Command::new(env!("CARGO_BIN_EXE_moon2510"))
        .current_dir(&run.0)
        .args(export)
        .args(["--builders", "--save", "lost.save"])
        .stdout(write)
        .output()
        .unwrap();
    assert_eq!(output.status.code(), Some(1));
    let message = String::from_utf8_lossy(&output.stderr);
    assert!(
        message.contains("moon2510:") && !message.contains("panicked"),
        "{message}"
    );
    assert!(!run.0.join("lost.save").exists());
}

#[test]
#[ignore = "requires the repository model pack and a working GPU adapter or software Vulkan"]
fn basin_art_changes_the_picture_but_preserves_every_turn() {
    let run = Run::new("basin-models", "--builders");
    let original = run.invoke(
        &[
            "demo",
            "--players",
            "4",
            "--fog",
            "--seed",
            "12",
            "--turns",
            "40",
            "--record",
            "yard.rec",
            "--save",
            "original",
            "--trace",
        ],
        0,
    );
    let read = |name: &str| fs::read(run.0.join(name)).unwrap();
    let pack = PathBuf::from(env!("CARGO_MANIFEST_DIR")).join("../art/models");
    let capture = |models: &std::path::Path, png: &str, save: &str| {
        let result = Command::new(env!("CARGO_BIN_EXE_moon2510"))
            .current_dir(&run.0)
            .env("MOON_MODELS", models)
            .args([
                "replay",
                "yard.rec",
                "--builders",
                "--camera",
                "10",
                "10",
                "5",
                "--screenshot",
                "125",
                png,
                "--trace",
                "--save",
                save,
            ])
            .output()
            .unwrap();
        assert!(
            result.status.success(),
            "{}",
            String::from_utf8_lossy(&result.stderr)
        );
        assert_eq!(result.stdout, original.stdout);
        assert!(read(save) == read("original"));
        image(&read(png))
    };
    let symbols = capture(std::path::Path::new("off"), "symbols.png", "symbols.save");
    let buildings = capture(&pack, "base.png", "base.save");
    // Ignore menus, timers and the minimap.
    let changed = symbols
        .as_chunks::<ROW>()
        .0
        .iter()
        .zip(buildings.as_chunks::<ROW>().0)
        .skip(90)
        .take(570)
        .flat_map(|(a, b)| {
            a[30 * 4..1020 * 4]
                .as_chunks::<4>()
                .0
                .iter()
                .zip(b[30 * 4..1020 * 4].as_chunks::<4>().0)
        })
        .filter(|(a, b)| a != b)
        .count();
    assert!(changed > 100, "only {changed} board pixels changed");
}

#[test]
#[ignore = "requires a working GPU adapter or software Vulkan"]
fn camera_rotation_changes_pixels_and_preserves_the_recorded_match() {
    let (run, expected) = Run::demo("yaw");
    let capture = |angle: &str| {
        let path = format!("{angle}.png");
        let replay = run.invoke(
            &[
                "replay",
                "game.rec",
                "--yaw",
                angle,
                "--screenshot",
                "23",
                &path,
                "--trace",
                "--save",
                angle,
            ],
            0,
        );
        assert_eq!(replay.stdout, expected);
        assert!(fs::read(run.0.join(angle)).unwrap() == fs::read(run.0.join("end")).unwrap());
        image(&fs::read(run.0.join(path)).unwrap())
    };
    let north = capture("0");
    let turned = capture("330");
    assert!(north[100 * ROW..620 * ROW] != turned[100 * ROW..620 * ROW]);
}
