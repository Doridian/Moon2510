//! Installed campaigns have different first slot numbers. Verify that direct
//! launch, campaign launch, recorded play and resumed play use the same state.
use std::fs;
use std::process::{Command, Output};

#[test]
#[ignore = "set MOON_WD to the installed WDFiles directory"]
fn surface_entries_and_incomplete_results() {
    let data = std::env::var("MOON_WD").unwrap();
    let dir = std::env::temp_dir().join(format!("moon-campaign-{}", std::process::id()));
    fs::create_dir(&dir).unwrap();
    let run = |args: &[&str], success: bool| -> Output {
        let result = Command::new(env!("CARGO_BIN_EXE_moon2510"))
            .current_dir(&dir)
            .args(args)
            .output()
            .unwrap();
        assert_eq!(
            result.status.success(),
            success,
            "{args:?} {}",
            String::from_utf8_lossy(&result.stderr)
        );
        result
    };
    for (flag, campaign, slot) in [
        ("--lc", "campaignlc_ds", Some("0")),
        ("--ed1", "campaignED_LS", Some("1")),
        ("--ucs", "campaignUCS_LS", None),
    ] {
        let mid = format!("{campaign}-mid.save");
        let end = format!("{campaign}.save");
        let rec = format!("{campaign}.rec");
        let expected = run(
            &[
                "demo", flag, &data, "--seed", "12", "--fog", "--trace", "--turns", "35",
                "--record", &rec, "--save", &end,
            ],
            true,
        );
        let mut args = vec![
            "demo",
            "--campaign",
            &data,
            campaign,
            "--trace",
            "--turns",
            "19",
            "--seed",
            "12",
            "--fog",
            "--save",
            &mid,
        ];
        if let Some(index) = slot {
            args.extend(["--select", index]);
        }
        let mut resumed = run(&args, true).stdout;
        let invalid = run(
            &[
                "demo",
                "--campaign",
                &data,
                campaign,
                "--after",
                &mid,
                "--turns",
                "1",
            ],
            false,
        );
        assert!(String::from_utf8_lossy(&invalid.stderr).contains("still running"));
        let save = format!("{campaign}-resumed.save");
        resumed.extend(
            run(
                &[
                    "demo", flag, &data, "--trace", "--turns", "16", "--load", &mid, "--save",
                    &save,
                ],
                true,
            )
            .stdout,
        );
        let verified = run(&["replay", &rec, flag, &data, "--trace"], true);
        assert!(
            expected.stdout == resumed && resumed == verified.stdout,
            "{campaign} diverged"
        );
        assert!(
            fs::read(dir.join(save)).unwrap() == fs::read(dir.join(end)).unwrap(),
            "{campaign} changed after restore"
        );
    }
    let invalid = run(
        &[
            "demo",
            "--campaign",
            &data,
            "campaignED_LS",
            "--after",
            "campaignlc_ds-mid.save",
            "--turns",
            "1",
        ],
        false,
    );
    assert!(String::from_utf8_lossy(&invalid.stderr).contains("different map"));
    fs::remove_dir_all(dir).unwrap();
}
