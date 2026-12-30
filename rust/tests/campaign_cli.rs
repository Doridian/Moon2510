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
        ("--tutorial-ed1", "TutorialED1", None),
        ("--tutorial-ed2", "TutorialED2", None),
        ("--tutorial", "TutorialED", None),
        ("--tutorial-lc", "TutorialLC", None),
        ("--tutorial-ed3", "TutorialED3", None),
        ("--tutorial-ucs", "TutorialUCS", None),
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
        // Training has no campaign journal callback. Neither kind of
        // unfinished save may advance a campaign.
        if !campaign.starts_with("Tutorial") {
            assert!(String::from_utf8_lossy(&invalid.stderr).contains("still running"));
        }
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

/// Generate a real victory save with ED following the script's rally
/// orders. Let both bots take over in the next mission.
#[test]
#[ignore = "set MOON_WD to the installed WDFiles directory"]
fn lc_campaign_completes() -> Result<(), Box<dyn std::error::Error>> {
    use moon2510::{
        archive::Archive,
        objective::Objective,
        session::Session,
        skirmish::lc_orders,
        turns::{Host, MachineId, OrderSource},
        world::Player,
    };
    let data = fs::canonicalize(std::env::var("MOON_WD")?)?;
    let archive = Archive::open(&data)?;
    let (mission, land) = archive.mission("!ds_lcmission1")?;
    let mut game = Session::lc(land, &mission, &archive.parameters()?, &archive, 12)?.with_fog()?;
    while !game.finished() && game.world().tick() < 80_000 {
        let Objective::Lc(goal) = game.objective() else {
            return Err("missing LC defense".into());
        };
        let mut host = Host::resume(game.next_turn(), game.next_sequences())?;
        let mut source = OrderSource::new(MachineId(1), game.next_sequences()[1])?;
        for command in lc_orders(game.world(), Player(1), goal) {
            assert!(host.submit(source.issue(command)?)?);
        }
        game.advance(host.seal()?)?;
    }
    assert!(game.objective().complete());
    let dir = std::env::temp_dir().join(format!("moon-lc-{}", std::process::id()));
    fs::create_dir(&dir)?;
    fs::write(dir.join("first.save"), game.save())?;
    let launch = |args: &[&str]| {
        Command::new(env!("CARGO_BIN_EXE_moon2510"))
            .current_dir(&dir)
            .args(["demo", "--seed", "12", "--fog", "--campaign"])
            .arg(&data)
            .args(["campaignlc_ds", "--after", "first.save"])
            .args(args)
            .output()
    };
    let check_base = |output: &Output, cash: u32, grants: u32, messages: u32| {
        let log = String::from_utf8_lossy(&output.stderr);
        assert!(log.contains(&format!("Home base script balance {cash} credits, {grants} grants, {messages} messages handled")),"{log}");
    };
    let mut cash = 5000 + game.world().credits(Player(1));
    let second = launch(&["--select", "1", "--save", "second.save"])?;
    assert!(
        second.status.success(),
        "{}",
        String::from_utf8_lossy(&second.stderr)
    );
    check_base(&second, cash, 1, 1);
    let (_, land) = archive.mission("!ds_lcmission2")?;
    let won = Session::restore(land, &fs::read(dir.join("second.save"))?)?;
    assert!(matches!(won.objective(),Objective::Lc2(g) if g.outcome()==Some(true)));
    cash += won.world().credits(Player(1));
    let next = launch(&[
        "--after",
        "second.save",
        "--select",
        "2",
        "--builders",
        "--turns",
        "1",
    ])?;
    assert!(
        next.status.success(),
        "{}",
        String::from_utf8_lossy(&next.stderr)
    );
    assert!(
        String::from_utf8_lossy(&next.stderr)
            .to_ascii_lowercase()
            .contains("!ds_lcmission3")
    );
    let third = launch(&[
        "--after",
        "second.save",
        "--select",
        "2",
        "--save",
        "third.save",
        "--save-journal",
        "through3.journal",
    ])?;
    assert!(
        third.status.success(),
        "{}",
        String::from_utf8_lossy(&third.stderr)
    );
    check_base(&third, cash, 2, 2);
    let (_, land) = archive.mission("!ds_lcmission3")?;
    let won = Session::restore(land, &fs::read(dir.join("third.save"))?)?;
    assert!(
        matches!(won.objective(),Objective::Lc3(g) if g.outcome()==Some(true) && g.goals()==[1,1])
    );
    cash += won.world().credits(Player(1));
    let fourth = launch(&[
        "--after",
        "second.save",
        "--after",
        "third.save",
        "--select",
        "3",
        "--save",
        "fourth.save",
    ])?;
    assert!(
        fourth.status.success(),
        "{}",
        String::from_utf8_lossy(&fourth.stderr)
    );
    assert!(
        String::from_utf8_lossy(&fourth.stderr)
            .to_ascii_lowercase()
            .contains("!ds_lcmission4")
    );
    check_base(&fourth, cash, 3, 4);
    let victory = fs::read(dir.join("fourth.save"))?;
    let (_, land) = archive.mission("!ds_lcmission4")?;
    let won = Session::restore(land, &victory)?;
    assert!(
        matches!(won.objective(), Objective::Lc4(g) if g.outcome()==Some(true) && g.goals()==[1;3])
    );
    assert_eq!(won.next_sequences().len(), 2);
    assert_eq!(won.world().credits(Player(1)), 2000);
    let resume = |journal: &str, slot: &str, args: &[&str]| {
        Command::new(env!("CARGO_BIN_EXE_moon2510"))
            .current_dir(&dir)
            .args(["demo", "--seed", "12", "--fog", "--campaign"])
            .arg(&data)
            .args(["campaignlc_ds", "--journal", journal, "--select", slot])
            .args(args)
            .output()
    };
    let from_journal = resume(
        "through3.journal",
        "3",
        &[
            "--save",
            "journal.save",
            "--save-journal",
            "through4.journal",
        ],
    )?;
    assert!(
        from_journal.status.success(),
        "{}",
        String::from_utf8_lossy(&from_journal.stderr)
    );
    check_base(&from_journal, cash, 3, 4);
    assert!(fs::read(dir.join("journal.save"))? == victory);
    cash += won.world().credits(Player(1));
    let fifth = resume(
        "through4.journal",
        "4",
        &["--save", "fifth.save", "--save-journal", "through5.journal"],
    )?;
    let log = String::from_utf8_lossy(&fifth.stderr);
    assert!(fifth.status.success(), "{log}");
    assert!(log.to_ascii_lowercase().contains("!ds_lcmission5"), "{log}");
    assert!(
        log.contains(&format!(
            "Home base script balance {cash} credits, 4 grants"
        )),
        "{log}"
    );
    let (_, land) = archive.mission("!ds_lcmission5")?;
    let won = Session::restore(land, &fs::read(dir.join("fifth.save"))?)?;
    assert!(
        matches!(won.objective(), Objective::Lc5(g) if g.outcome()==Some(true) && g.goals()==[1;3])
    );
    assert_eq!(won.next_sequences().len(), 2);
    assert_eq!(won.world().credits(Player(1)), 5000);
    cash += won.world().credits(Player(1));
    let sixth = resume(
        "through5.journal",
        "5",
        &["--save", "sixth.save", "--save-journal", "through6.journal"],
    )?;
    let log = String::from_utf8_lossy(&sixth.stderr);
    assert!(sixth.status.success(), "{log}");
    assert!(log.to_ascii_lowercase().contains("!ds_lcmission6"), "{log}");
    assert!(
        log.contains(&format!(
            "Home base script balance {cash} credits, 5 grants"
        )),
        "{log}"
    );
    let (_, land) = archive.mission("!ds_lcmission6")?;
    let won = Session::restore(land, &fs::read(dir.join("sixth.save"))?)?;
    assert!(
        matches!(won.objective(), Objective::Lc6(g) if g.outcome()==Some(true) && g.goals()==[1;3])
    );
    assert_eq!(won.next_sequences().len(), 2);
    assert_eq!(won.world().credits(Player(1)), 10000);
    cash += won.world().credits(Player(1));
    let seventh = resume(
        "through6.journal",
        "6",
        &[
            "--save",
            "seventh.save",
            "--save-journal",
            "through7.journal",
        ],
    )?;
    let log = String::from_utf8_lossy(&seventh.stderr);
    assert!(seventh.status.success(), "{log}");
    assert!(log.to_ascii_lowercase().contains("!ds_lcmission7"), "{log}");
    assert!(
        log.contains(&format!(
            "Home base script balance {cash} credits, 6 grants"
        )),
        "{log}"
    );
    let (_, land) = archive.mission("!ds_lcmission7")?;
    let won = Session::restore(land, &fs::read(dir.join("seventh.save"))?)?;
    assert!(matches!(won.objective(), Objective::Lc7(g) if g.outcome()==Some(true)));
    assert_eq!(won.next_sequences().len(), 2);
    cash += won.world().credits(Player(1));
    let eighth = resume(
        "through7.journal",
        "7",
        &[
            "--save",
            "eighth.save",
            "--save-journal",
            "through8.journal",
        ],
    )?;
    let log = String::from_utf8_lossy(&eighth.stderr);
    assert!(eighth.status.success(), "{log}");
    assert!(log.to_ascii_lowercase().contains("!ds_lcmission8"), "{log}");
    assert!(
        log.contains(&format!(
            "Home base script balance {cash} credits, 7 grants"
        )),
        "{log}"
    );
    let (_, land) = archive.mission("!ds_lcmission8")?;
    let won = Session::restore(land, &fs::read(dir.join("eighth.save"))?)?;
    assert!(matches!(won.objective(),Objective::Lc8(g) if g.outcome()==Some(true)));
    assert_eq!(won.next_sequences().len(), 2);
    assert_eq!(won.world().lc8_waves().count(), 14);
    cash += won.world().credits(Player(1));
    let ninth = resume(
        "through8.journal",
        "8",
        &["--save", "ninth.save", "--save-journal", "through9.journal"],
    )?;
    let log = String::from_utf8_lossy(&ninth.stderr);
    assert!(ninth.status.success(), "{log}");
    assert!(log.to_ascii_lowercase().contains("!ds_lcmission9"), "{log}");
    assert!(
        log.contains(&format!(
            "Home base script balance {cash} credits, 8 grants"
        )),
        "{log}"
    );
    let (_, land) = archive.mission("!ds_lcmission9")?;
    let won = Session::restore(land, &fs::read(dir.join("ninth.save"))?)?;
    assert!(matches!(won.objective(),Objective::Lc9(g) if g.outcome()==Some(true)));
    assert_eq!(won.next_sequences().len(), 2);
    assert!(won.world().lc9_disabled());
    cash += won.world().credits(Player(1));
    let tenth = resume(
        "through9.journal",
        "9",
        &["--save", "final.save", "--save-journal", "final.journal"],
    )?;
    let log = String::from_utf8_lossy(&tenth.stderr);
    assert!(tenth.status.success(), "{log}");
    assert!(
        log.to_ascii_lowercase().contains("!ds_lcmission10"),
        "{log}"
    );
    assert!(
        log.contains(&format!(
            "Home base script balance {cash} credits, 9 grants"
        )),
        "{log}"
    );
    check_ending(&archive, &dir, &data, "lc", "campaignlc_ds", &log)?;
    let wrong = launch(&[
        "--after",
        "first.save",
        "--select",
        "2",
        "--builders",
        "--turns",
        "1",
    ])?;
    assert!(!wrong.status.success());
    assert!(String::from_utf8_lossy(&wrong.stderr).contains("different map"));
    fs::remove_dir_all(dir)?;
    Ok(())
}

#[test]
#[ignore = "release only, set MOON_WD to the installed WDFiles directory"]
fn ucs_campaign_completes() -> Result<(), Box<dyn std::error::Error>> {
    play_missions("UCS")
}

#[test]
#[ignore = "release only, set MOON_WD to the installed WDFiles directory"]
fn ed_campaign_completes() -> Result<(), Box<dyn std::error::Error>> {
    play_missions("ED")
}

fn play_missions(faction: &str) -> Result<(), Box<dyn std::error::Error>> {
    use moon2510::{archive::Archive, session::Session, world::Player};

    let data = fs::canonicalize(std::env::var("MOON_WD")?)?;
    let archive = Archive::open(&data)?;
    let dir = std::env::temp_dir().join(format!("moon-{faction}-{}", std::process::id()));
    fs::create_dir(&dir)?;
    let run = |args: &[&str]| -> Result<String, Box<dyn std::error::Error>> {
        let result = Command::new(env!("CARGO_BIN_EXE_moon2510"))
            .current_dir(&dir)
            .args(["demo", "--campaign"])
            .arg(&data)
            .arg(format!("campaign{faction}_LS"))
            .args(if args.contains(&"--load") {
                &[][..]
            } else {
                &["--seed", "12", "--fog"][..]
            })
            .args(args)
            .output()?;
        let messages = String::from_utf8(result.stderr)?;
        assert!(result.status.success(), "{args:?} {messages}");
        Ok(messages)
    };
    let mut history = Vec::new();
    // ED starts with 30,000 in the home base. Its first mission sends a
    // fixed 10,000. Missions 2..4 each transfer the remaining credits.
    // UCS has 20,000 before slot 3. Add the actual balances from
    // slots 3 and 4 so a new factory design still checks both payouts.
    let mut cash = if faction == "ED" { 40_000 } else { 20_000 };
    for (slot, name) in [("1", "one"), ("2", "two"), ("3", "three"), ("4", "four")] {
        // Import two loose results, then continue from the journal alone.
        let mut args = if slot == "4" {
            vec![
                "--journal",
                "three.journal",
                "--save-journal",
                "four.journal",
            ]
        } else {
            history.clone()
        };
        if slot == "3" {
            args.extend(["--save-journal", "three.journal"]);
        }
        if faction == "ED" || matches!(slot, "3" | "4") {
            args.extend(["--select", slot]);
        }
        args.extend(["--save", name]);
        let log = run(&args)?;
        assert!(log.contains(&format!("{faction} victory")), "{log}");
        if (faction == "ED" && slot != "1") || matches!(slot, "3" | "4") {
            let (_, land) = archive.mission(&format!(
                "!ds_{}mission{slot}",
                faction.to_ascii_lowercase()
            ))?;
            let result = Session::restore(land, &fs::read(dir.join(name))?)?;
            cash += result.world().credits(Player(1));
        }
        // Branch the first two factory missions from the same history
        // as the default run. Check both standalone and campaign loads.
        if faction == "UCS" && matches!(slot, "3" | "4") {
            let mut branch = history.clone();
            let save = format!("choice{slot}.save");
            let rec = format!("choice{slot}.rec");
            branch.extend([
                "--select",
                slot,
                "--factory-design",
                "UCSUML3",
                "UCSWSCH2",
                "--turns",
                "100",
                "--record",
                &rec,
                "--save",
                &save,
            ]);
            let chosen = run(&branch)?;
            assert!(
                chosen.contains("UCSUML3 + UCSWSCH2   650 credits   900 ticks"),
                "{chosen}"
            );
            let (_, land) = archive.mission(&format!("!ds_ucsmission{slot}"))?;
            let bytes = fs::read(dir.join(&save))?;
            let saved = Session::restore(land, &bytes)?;
            assert_eq!(saved.world().factory_race(), Some(1));
            assert!(saved.world().factory_design().is_some());
            let direct = format!("--ucs{slot}");
            let replayed = format!("choice{slot}-played.save");
            let output = Command::new(env!("CARGO_BIN_EXE_moon2510"))
                .current_dir(&dir)
                .args(["replay", &rec, &direct])
                .arg(&data)
                .args(["--save", &replayed])
                .output()?;
            assert!(
                output.status.success(),
                "{}",
                String::from_utf8_lossy(&output.stderr)
            );
            assert!(bytes == fs::read(dir.join(&replayed))?);
            let mut resume = history.clone();
            resume.extend(["--select", slot, "--load", &save, "--turns", "1"]);
            run(&resume)?;
        }
        history.extend(["--after", name]);
    }
    if faction == "ED" {
        // Replay the same two victories with a home-base research order.
        // Its funding must leave the original battle saves untouched.
        let research = |args: &[&str]| -> Result<String, Box<dyn std::error::Error>> {
            let result = Command::new(env!("CARGO_BIN_EXE_moon2510"))
                .current_dir(&dir)
                .arg("research")
                .arg(&data)
                .arg("campaignED_LS")
                .args(args)
                .output()?;
            assert!(
                result.status.success(),
                "{args:?} {}",
                String::from_utf8_lossy(&result.stderr)
            );
            Ok(String::from_utf8(result.stdout)?)
        };
        let key = "RES_ED_MOBART";
        let opening = research(&["--queue", key, "--save-journal", "orders"])?;
        assert!(opening.contains("18480 ticks left"), "{opening}");
        let selected = research(&["--journal", "orders", "--select", "1", "--design", "EDWART"])?;
        assert!(
            selected.contains("29976 credits")
                && selected.contains("24/22000 credits paid")
                && selected.contains("Locked   Weapon   EDWART")
                && selected.contains("Queued   RES_ED_MOBART"),
            "{selected}"
        );
        let finish_first = |orders: &str, journal: &str| {
            run(&[
                "--journal",
                orders,
                "--select",
                "1",
                "--load",
                "one",
                "--save-journal",
                journal,
            ])
        };
        finish_first("orders", "paid")?;
        let paid = research(&["--journal", "paid", "--design", "edwart"])?;
        assert!(
            paid.contains("Home base   18000 credits")
                && paid.contains("research idle")
                && paid.contains("Ready   Weapon   EDWART"),
            "{paid}"
        );
        // ED1 now lasts long enough to finish the artillery. Queue SDI
        // behind it on a separate branch to exercise a partial refund.
        let extra = "RES_ED_SDI";
        research(&[
            "--journal",
            "orders",
            "--queue",
            extra,
            "--save-journal",
            "both",
        ])?;
        finish_first("both", "partial")?;
        let partial = research(&["--journal", "partial", "--design", "EDWART"])?;
        let (amount, _) = partial
            .split_once("Active   RES_ED_SDI   ")
            .and_then(|(_, entry)| entry.split_once("/10000 credits paid"))
            .ok_or_else(|| format!("expected partially funded SDI in {partial}"))?;
        let spent: u32 = amount.parse()?;
        assert!((1..10_000).contains(&spent), "{partial}");
        assert!(
            partial.contains(&format!("Home base   {} credits", 18_000 - spent)),
            "{partial}"
        );
        research(&[
            "--journal",
            "partial",
            "--cancel",
            extra,
            "--save-journal",
            "cancelled",
        ])?;
        assert_eq!(
            research(&["--journal", "cancelled", "--design", "EDWART"])?,
            paid
        );
        run(&[
            "--journal",
            "paid",
            "--select",
            "2",
            "--load",
            "two",
            "--save-journal",
            "researched",
        ])?;
        let complete = research(&["--journal", "researched", "--design", "EDWART"])?;
        assert!(complete.contains("Ready   Weapon   EDWART"), "{complete}");
        assert_eq!(
            paid,
            research(&["--journal", "paid", "--design", "EDWART"])?
        );
        // The surface grants the heavy hull on entry to ED3. The
        // weapon is earned separately, so the very same three victories
        // without the research order cannot authorize this save.
        let before = research(&["--journal", "researched", "--vehicles"])?;
        assert!(!before.contains("EDUHT3 + EDWART"));
        let preview = research(&["--journal", "researched", "--select", "3", "--vehicles"])?;
        assert!(preview.contains("EDUHT3 + EDWART"), "{preview}");
        run(&[
            "--journal",
            "researched",
            "--select",
            "3",
            "--load",
            "three",
            "--save-journal",
            "hulls",
        ])?;
        let armed = research(&["--journal", "hulls", "--select", "4", "--vehicles"])?;
        let recipe = "EDUHT3 + EDWART   MIS_EDG1   2000 credits   2400 ticks";
        assert!(armed.contains(recipe), "{armed}");
        let ordinary = research(&["--journal", "three.journal", "--select", "4", "--vehicles"])?;
        assert!(
            ordinary.contains("EDUHT3 + ") && !ordinary.contains(recipe),
            "{ordinary}"
        );
        let selected = run(&[
            "--journal",
            "hulls",
            "--select",
            "4",
            "--factory-design",
            "EDUHT3",
            "EDWART",
            "--ed4-cargo",
            "5000",
            "--ed4-carriers",
            "2",
            "--turns",
            "10",
            "--save",
            "artillery",
        ])?;
        assert!(
            selected.contains("EDUHT3 + EDWART   2000 credits   2400 ticks"),
            "{selected}"
        );
        let (_, land) = archive.mission("!ds_edmission4")?;
        let read = |file: &str| Session::restore(land.clone(), &fs::read(dir.join(file))?);
        let before = read("artillery")?;
        assert_eq!(before.world().tick(), 50);
        assert_eq!(before.world().ed4_in_transit(), 5000);
        assert_eq!(before.world().ed4_carriers_in_transit(), 2);
        run(&[
            "--journal",
            "hulls",
            "--select",
            "4",
            "--load",
            "artillery",
            "--turns",
            "2",
            "--save",
            "first-drop",
        ])?;
        let first = read("first-drop")?;
        let w = first.world();
        assert_eq!(w.tick(), 60);
        assert_eq!(w.ed4_in_transit(), 0);
        assert_eq!(w.ed4_carriers_in_transit(), 1);
        assert_eq!(w.ed4_carrier_id(0), None);
        let first_id = w.ed4_carrier_id(1).ok_or("missing first delivery")?;
        assert!(
            w.unit(first_id)
                .is_some_and(|u| u.is_carrier() && u.hp() == 450)
        );
        run(&[
            "--journal",
            "hulls",
            "--select",
            "4",
            "--load",
            "first-drop",
            "--turns",
            "2",
            "--save",
            "landed",
        ])?;
        let landed = read("landed")?;
        assert_eq!(landed.world().tick(), 70);
        assert_eq!(landed.world().ed4_cargo(), 5000);
        assert_eq!(landed.world().ed4_in_transit(), 0);
        assert_eq!(landed.world().ed4_carriers_in_transit(), 0);
        assert_eq!(landed.world().ed4_carrier_id(1), Some(first_id));
        assert!(
            landed
                .world()
                .ed4_carrier_id(0)
                .is_some_and(|id| id > first_id)
        );
        run(&[
            "--journal",
            "three.journal",
            "--select",
            "4",
            "--ed4-carriers",
            "1",
            "--turns",
            "14",
            "--save",
            "vehicle-only",
        ])?;
        let single = read("vehicle-only")?;
        assert_eq!(single.world().ed4_cargo(), 0);
        assert!(single.world().ed4_carrier_id(0).is_some());
        assert_eq!(single.world().ed4_carrier_id(1), None);
        run(&[
            "--journal",
            "hulls",
            "--select",
            "4",
            "--factory-design",
            "EDUHT3",
            "EDWART",
            "--ed4-cargo",
            "5000",
            "--ed4-carriers",
            "2",
            "--turns",
            "14",
            "--save",
            "continuous",
        ])?;
        assert!(fs::read(dir.join("continuous"))? == fs::read(dir.join("landed"))?);
        run(&[
            "--journal",
            "hulls",
            "--select",
            "4",
            "--factory-design",
            "EDUHT3",
            "EDWART",
            "--turns",
            "14",
            "--save",
            "no-shipment",
        ])?;
        let baseline = read("no-shipment")?;
        assert_eq!(
            landed.world().credits(Player(1)),
            baseline.world().credits(Player(1)) + 5000
        );
        let rejected = Command::new(env!("CARGO_BIN_EXE_moon2510"))
            .current_dir(&dir)
            .args(["demo", "--campaign"])
            .arg(&data)
            .args([
                "campaignED_LS",
                "--journal",
                "three.journal",
                "--select",
                "4",
                "--load",
                "artillery",
                "--turns",
                "1",
            ])
            .output()?;
        assert!(!rejected.status.success());
        assert!(
            String::from_utf8(rejected.stderr)?
                .contains("unavailable or incompatible ground design")
        );
        // Branch the default assault with a shipment. Use the same win
        // in both histories so the only account difference is MOBART.
        run(&[
            "--journal",
            "hulls",
            "--select",
            "4",
            "--ed4-cargo",
            "5000",
            "--ed4-carriers",
            "2",
            "--save",
            "airlift",
            "--save-journal",
            "supplied",
        ])?;
        let delivered = read("airlift")?;
        assert!(delivered.objective().complete());
        assert_eq!(delivered.world().ed4_in_transit(), 0);
        assert_eq!(delivered.world().ed4_carriers(), 2);
        assert_eq!(delivered.world().ed4_carriers_in_transit(), 0);
        let payout = delivered.world().credits(Player(1));
        let old_payout = read("four")?.world().credits(Player(1));
        let after = cash - old_payout - 5000 + payout;
        let funded = research(&[
            "--journal",
            "supplied",
            "--select",
            "5",
            "--design",
            "EDWART",
        ])?;
        assert!(
            funded.contains(&format!("Home base   {} credits", after - 22000)),
            "{funded}"
        );
        run(&[
            "--journal",
            "three.journal",
            "--select",
            "4",
            "--load",
            "airlift",
            "--save-journal",
            "airlift-only",
        ])?;
        let shipped = research(&[
            "--journal",
            "airlift-only",
            "--select",
            "5",
            "--design",
            "EDWART",
        ])?;
        assert!(
            shipped.contains(&format!("Home base   {after} credits")),
            "{shipped}"
        );
        let queued = research(&[
            "--journal",
            "airlift-only",
            "--queue",
            "RES_ED_MOBART",
            "--save-journal",
            "new-order",
        ])?;
        assert!(
            queued.contains(&format!("Home base   {after} credits")),
            "{queued}"
        );
        assert_eq!(
            research(&["--journal", "new-order", "--design", "EDWART"])?
                .lines()
                .next(),
            queued.lines().next()
        );
    }
    let skirmish = |mut args: Vec<&str>| {
        if faction == "ED" {
            args.extend(["--select", "5"]);
        }
        args.extend(["--builders", "--turns", "1"]);
        run(&args)
    };
    let log = skirmish(history)?;
    for name in ["one", "two", "three", "four", "three.journal"] {
        fs::remove_file(dir.join(name))?;
    }
    assert_eq!(skirmish(vec!["--journal", "four.journal"])?, log);
    assert!(
        log.to_ascii_lowercase().contains(&format!(
            "slot 5 opened !ds_{}mission5",
            faction.to_ascii_lowercase()
        )),
        "{log}"
    );
    assert!(
        log.contains(&format!("Home base script balance {cash} credits")),
        "{log}"
    );
    // The UCS campaign starts slot five automatically. ED selects it.
    let mut fifth = vec!["--journal", "four.journal"];
    if faction == "ED" {
        fifth.extend(["--select", "5"]);
    }
    let mut short = fifth.clone();
    short.extend(["--turns", "2", "--save", "campaign.save"]);
    run(&short)?;
    let flag = if faction == "ED" { "--ed5" } else { "--ucs5" };
    let direct = Command::new(env!("CARGO_BIN_EXE_moon2510"))
        .current_dir(&dir)
        .args(["demo", flag])
        .arg(&data)
        .args([
            "--seed",
            "12",
            "--fog",
            "--turns",
            "2",
            "--save",
            "direct.save",
        ])
        .output()?;
    assert!(
        direct.status.success(),
        "{}",
        String::from_utf8_lossy(&direct.stderr)
    );
    let bytes = fs::read(dir.join("campaign.save"))?;
    assert!(bytes == fs::read(dir.join("direct.save"))?);
    let (_, land) = archive.mission(&format!("!ds_{}mission5", faction.to_ascii_lowercase()))?;
    let start = Session::restore(land.clone(), &bytes)?;
    assert_eq!(start.next_sequences().len(), 3);
    assert_eq!(start.world().tick(), 10);
    fifth.extend(["--save-journal", "five.journal", "--save", "five.save"]);
    let victory = run(&fifth)?;
    assert!(victory.contains(&format!("{faction} victory")), "{victory}");
    if faction == "ED" {
        let end = Session::restore(land, &fs::read(dir.join("five.save"))?)?;
        cash += end.world().credits(Player(1));
    }
    let sixth = run(&[
        "--journal",
        "five.journal",
        "--select",
        "6",
        "--builders",
        "--turns",
        "1",
    ])?;
    assert!(
        sixth.to_ascii_lowercase().contains(&format!(
            "slot 6 opened !ds_{}mission6",
            faction.to_ascii_lowercase()
        )),
        "{sixth}"
    );
    assert!(
        sixth.contains(&format!("Home base script balance {cash} credits")),
        "{sixth}"
    );
    let victory = run(&[
        "--journal",
        "five.journal",
        "--select",
        "6",
        "--save-journal",
        "six.journal",
        "--save",
        "six.save",
    ])?;
    assert!(victory.contains(&format!("{faction} victory")), "{victory}");
    let (_, land) = archive.mission(&format!("!ds_{}mission6", faction.to_ascii_lowercase()))?;
    let end = Session::restore(land, &fs::read(dir.join("six.save"))?)?;
    assert_eq!(end.next_sequences().len(), 3);
    let mut seventh = vec!["--journal", "six.journal"];
    if faction == "UCS" {
        assert!(end.world().ucs6());
        cash += end.world().credits(Player(1));
        // Continue the default campaign separately. The shipment branch
        // must debit once on victory, even if we resume just before unloading.
        run(&[
            "--journal",
            "six.journal",
            "--select",
            "7",
            "--ucs7-cargo",
            "5000",
            "--turns",
            "11",
            "--save",
            "in-flight.save",
        ])?;
        let (_, land) = archive.mission("!ds_ucsmission7")?;
        let before = Session::restore(land.clone(), &fs::read(dir.join("in-flight.save"))?)?;
        assert_eq!(before.world().tick(), 55);
        assert_eq!(before.world().ucs7_in_transit(), 5000);
        run(&[
            "--journal",
            "six.journal",
            "--select",
            "7",
            "--load",
            "in-flight.save",
            "--save",
            "delivered.save",
            "--save-journal",
            "delivered.journal",
        ])?;
        let landed = Session::restore(land, &fs::read(dir.join("delivered.save"))?)?;
        assert!(landed.objective().complete());
        assert_eq!(landed.world().ucs7_cargo(), 5000);
        assert_eq!(landed.world().ucs7_in_transit(), 0);
        let next = run(&[
            "--journal",
            "delivered.journal",
            "--select",
            "8",
            "--turns",
            "1",
        ])?;
        assert!(
            next.contains(&format!("Home base   {} credits", cash - 5000)),
            "{next}"
        );
        seventh.extend(["--select", "7"]);
    } else {
        // ED6 makes no transfer. The campaign loads ED7 automatically.
        assert!(end.world().ed6());
    }
    seventh.extend(["--save-journal", "seven.journal", "--save", "seven.save"]);
    let victory = run(&seventh)?;
    let faction_id = faction.to_ascii_lowercase();
    assert!(
        victory
            .to_ascii_lowercase()
            .contains(&format!("slot 7 opened !ds_{faction_id}mission7")),
        "{victory}"
    );
    assert!(
        victory.contains(&format!("Home base script balance {cash} credits")),
        "{victory}"
    );
    assert!(victory.contains(&format!("{faction} victory")), "{victory}");
    let (_, land) = archive.mission(&format!("!ds_{faction_id}mission7"))?;
    let end = Session::restore(land, &fs::read(dir.join("seven.save"))?)?;
    assert_eq!(end.next_sequences().len(), 3);
    if faction == "UCS" {
        assert!(end.world().ucs7());
    } else {
        assert!(end.world().ed7());
        cash += end.world().credits(Player(1));
    }
    let eighth = run(&[
        "--journal",
        "seven.journal",
        "--select",
        "8",
        "--save-journal",
        "eight.journal",
        "--save",
        "eight.save",
    ])?;
    assert!(
        eighth
            .to_ascii_lowercase()
            .contains(&format!("slot 8 opened !ds_{faction_id}mission8")),
        "{eighth}"
    );
    assert!(
        eighth.contains(&format!("Home base script balance {cash} credits")),
        "{eighth}"
    );
    assert!(eighth.contains(&format!("{faction} victory")), "{eighth}");
    let (_, land) = archive.mission(&format!("!ds_{faction_id}mission8"))?;
    let end = Session::restore(land, &fs::read(dir.join("eight.save"))?)?;
    assert_eq!(end.next_sequences().len(), 3);
    let mut ninth = vec!["--journal", "eight.journal"];
    if faction == "ED" {
        assert!(end.world().ed8());
        cash += end.world().credits(Player(1));
        ninth.extend(["--select", "9"]);
    } else {
        assert!(end.world().ucs8());
    }
    ninth.extend(["--save-journal", "nine.journal", "--save", "nine.save"]);
    let result = run(&ninth)?;
    assert!(
        result
            .to_ascii_lowercase()
            .contains(&format!("slot 9 opened !ds_{faction_id}mission9")),
        "{result}"
    );
    assert!(
        result.contains(&format!("Home base script balance {cash} credits")),
        "{result}"
    );
    assert!(result.contains(&format!("{faction} victory")), "{result}");
    let (_, land) = archive.mission(&format!("!ds_{faction_id}mission9"))?;
    let end = Session::restore(land, &fs::read(dir.join("nine.save"))?)?;
    let mut tenth = vec!["--journal", "nine.journal"];
    if faction == "ED" {
        assert!(end.world().ed9());
        cash += end.world().credits(Player(1));
        tenth.extend(["--select", "10"]);
    } else {
        assert!(end.world().ucs9());
    }
    tenth.extend(["--save", "final.save", "--save-journal", "final.journal"]);
    let next = run(&tenth)?;
    assert!(
        next.to_ascii_lowercase()
            .contains(&format!("slot 10 opened !ds_{faction_id}mission10")),
        "{next}"
    );
    assert!(
        next.contains(&format!("Home base script balance {cash} credits")),
        "{next}"
    );
    check_ending(
        &archive,
        &dir,
        &data,
        &faction_id,
        &format!("campaign{faction}_LS"),
        &next,
    )?;
    fs::remove_dir_all(dir)?;
    Ok(())
}

fn check_ending(
    archive: &moon2510::archive::Archive,
    dir: &std::path::Path,
    data: &std::path::Path,
    faction: &str,
    script: &str,
    messages: &str,
) -> Result<(), Box<dyn std::error::Error>> {
    assert!(messages.contains("Campaign complete"), "{messages}");
    let (_, land) = archive.mission(&format!("!ds_{faction}mission10"))?;
    let game = moon2510::session::Session::restore(land, &fs::read(dir.join("final.save"))?)?;
    assert!(game.objective().complete());
    let report = Command::new(env!("CARGO_BIN_EXE_moon2510"))
        .current_dir(dir)
        .arg("journal")
        .arg(data)
        .arg(script)
        .arg("final.journal")
        .output()?;
    assert!(
        report.status.success(),
        "{}",
        String::from_utf8_lossy(&report.stderr)
    );
    let text = String::from_utf8(report.stdout)?;
    assert_eq!(text.matches("Won slot ").count(), 10);
    assert!(text.ends_with("Campaign complete\n"), "{text}");
    assert!(!text.contains("Active slot") && !text.contains("Offered slot"));
    // The final level stays active in the VM. Replaying the journal
    // must not start that map a second time.
    let result = Command::new(env!("CARGO_BIN_EXE_moon2510"))
        .current_dir(dir)
        .args(["demo", "--campaign"])
        .arg(data)
        .arg(script)
        .args(["--journal", "final.journal", "--turns", "1"])
        .output()?;
    let log = String::from_utf8(result.stderr)?;
    assert!(
        !result.status.success() && log.contains("campaign complete, no more missions to launch"),
        "{log}"
    );
    Ok(())
}

#[test]
#[ignore = "release only, set MOON_WD to the installed WDFiles directory"]
fn consecutive_home_shipments_charge_once_across_replays_and_payouts()
-> Result<(), Box<dyn std::error::Error>> {
    use moon2510::{archive::Archive, session::Session, world::Player};
    let data = fs::canonicalize(std::env::var("MOON_WD")?)?;
    let archive = Archive::open(&data)?;
    let dir = std::env::temp_dir().join(format!("moon-reservations-{}", std::process::id()));
    fs::create_dir(&dir)?;
    let run = |slot: &str, args: &[&str]| -> Result<String, Box<dyn std::error::Error>> {
        let mut cmd = Command::new(env!("CARGO_BIN_EXE_moon2510"));
        cmd.current_dir(&dir)
            .args(["demo", "--campaign"])
            .arg(&data)
            .args(["campaignED_LS", "--select", slot]);
        if !args.contains(&"--load") {
            cmd.args(["--seed", "12", "--fog"]);
        }
        let result = cmd.args(args).output()?;
        let messages = String::from_utf8(result.stderr)?;
        assert!(result.status.success(), "{slot} {args:?} {messages}");
        Ok(messages)
    };
    let restore = |slot: &str, file: &str| -> Result<Session, Box<dyn std::error::Error>> {
        let (_, land) = archive.mission(&format!("!ds_edmission{slot}"))?;
        Ok(Session::restore(land, &fs::read(dir.join(file))?)?)
    };
    run("1", &["--save-journal", "one"])?;
    run(
        "2",
        &[
            "--journal",
            "one",
            "--pad-carriers",
            "2",
            "--turns",
            "113",
            "--save",
            "vehicles",
        ],
    )?;
    let trucks = restore("2", "vehicles")?;
    assert_eq!(trucks.world().pad_cargo(), 0);
    assert_eq!(trucks.world().pad_carriers(), 2);
    assert_eq!(trucks.world().pad_carriers_in_transit(), 0);
    run(
        "2",
        &[
            "--journal",
            "one",
            "--pad-cargo",
            "3000",
            "--pad-carriers",
            "1",
            "--turns",
            "111",
            "--save",
            "flying",
        ],
    )?;
    let flying = restore("2", "flying")?;
    assert_eq!(flying.world().pad_eta(), Some(5));
    assert_eq!(flying.world().pad_in_transit(), 3000);
    let mut cash = 40_000;
    for (slot, input, output, amount, extra) in [
        ("2", "one", "two", 3000, ["--load", "flying"].as_slice()),
        ("3", "two", "three", 0, &[]),
        (
            "4",
            "three",
            "four",
            1500,
            &["--ed4-cargo", "1500", "--ed4-carriers", "1"],
        ),
        ("5", "four", "five", 2500, &["--pad-cargo", "2500"]),
    ] {
        if slot == "4" || slot == "5" {
            let request = if slot == "4" {
                ["--ed4-carriers", "2"]
            } else {
                ["--pad-carriers", "1"]
            };
            let refused = Command::new(env!("CARGO_BIN_EXE_moon2510"))
                .current_dir(&dir)
                .args(["demo", "--campaign"])
                .arg(&data)
                .args([
                    "campaignED_LS",
                    "--journal",
                    input,
                    "--select",
                    slot,
                    "--turns",
                    "1",
                ])
                .args(request)
                .output()?;
            let message = String::from_utf8(refused.stderr)?;
            assert!(
                !refused.status.success() && message.contains("insufficient home carriers"),
                "{message}"
            );
        }
        let file = format!("{slot}.save");
        let mut args = vec![
            "--journal",
            input,
            "--save-journal",
            output,
            "--save",
            &file,
        ];
        args.extend(extra);
        if slot == "2" {
            args.extend(["--record", "flight.rec"]);
        }
        let log = run(slot, &args)?;
        if slot != "2" {
            assert!(
                log.contains(&format!("Home base   {cash} credits")),
                "{log}"
            );
        }
        let end = restore(slot, &file)?;
        assert!(end.objective().complete());
        let w = end.world();
        assert_eq!(w.pad_cargo() + w.ed4_cargo(), amount);
        assert_eq!(
            w.pad_carriers() + w.ed4_carriers(),
            u8::from(matches!(slot, "2" | "4"))
        );
        assert_eq!(w.pad_carriers_in_transit() + w.ed4_carriers_in_transit(), 0);
        assert_eq!(w.pad_in_transit() + w.ed4_in_transit(), 0);
        cash = cash - amount + w.credits(Player(1));
    }
    let log = run("6", &["--journal", "five", "--turns", "1"])?;
    assert!(
        log.contains(&format!("Home base   {cash} credits")),
        "{log}"
    );
    let result = Command::new(env!("CARGO_BIN_EXE_moon2510"))
        .current_dir(&dir)
        .args(["replay", "flight.rec", "--ed2"])
        .arg(&data)
        .args(["--save", "played"])
        .output()?;
    assert!(
        result.status.success(),
        "{}",
        String::from_utf8_lossy(&result.stderr)
    );
    assert!(fs::read(dir.join("2.save"))? == fs::read(dir.join("played"))?);
    fs::remove_dir_all(dir)?;
    Ok(())
}

#[test]
#[ignore = "set MOON_WD to the installed WDFiles directory"]
fn installed_route_rejects_an_empty_air_roster() -> Result<(), Box<dyn std::error::Error>> {
    use moon2510::{
        archive::Archive,
        session::Session,
        world::{Player, Pos, World},
    };
    let wd = std::env::var("MOON_WD")?;
    let data = Archive::open(std::path::Path::new(&wd))?;
    let (mission, land) = data.mission("!ds_ucsmission1")?;
    let original = Session::ucs_with_tunnels(land.clone(), &mission, &data.parameters()?, 12)?;
    let moon2510::objective::Objective::Ucs(goal) = original.objective() else {
        unreachable!()
    };
    let mut w = World::new(land.clone(), 12);
    let standable: Vec<_> = (0..land.height())
        .flat_map(|y| (0..land.width()).map(move |x| Pos { x, y }))
        .filter(|&at| w.standable(at))
        .take(2)
        .collect();
    w.spawn(Player(0), standable[0])?;
    let unit = w.spawn(Player(1), standable[1])?;
    let demo = Session::new(w, 2)?.with_ucs(unit, goal.first(), goal.exit())?;
    let bytes = demo.save();
    // This is a valid synthetic route for engine tests.
    assert_eq!(Session::restore(land, &bytes)?.save(), bytes);
    let dir = std::env::temp_dir().join(format!("moon-roster-{}", std::process::id()));
    fs::create_dir(&dir)?;
    fs::write(dir.join("test.save"), bytes)?;
    let recording = moon2510::replay::Recorder::start(Vec::new(), &demo)?.finish()?;
    fs::write(dir.join("test.rec"), recording)?;
    fs::write(
        dir.join("test.resume"),
        moon2510::peer::Recovery::new(&demo).encode()?,
    )?;
    for args in [
        &["demo", "--ucs", &wd, "--load", "test.save", "--turns", "1"][..],
        &["replay", "test.rec", "--ucs", &wd],
        &[
            "join",
            "127.0.0.1:0",
            "--slot",
            "1",
            "--ucs",
            &wd,
            "--recover",
            "test.resume",
        ],
        &[
            "demo",
            "--campaign",
            &wd,
            "campaignUCS_LS",
            "--after",
            "test.save",
        ],
    ] {
        let result = Command::new(env!("CARGO_BIN_EXE_moon2510"))
            .current_dir(&dir)
            .args(args)
            .output()?;
        assert!(
            !result.status.success(),
            "synthetic route loaded as installed UCS1: {args:?}"
        );
        let message = String::from_utf8_lossy(&result.stderr);
        assert!(message.contains("air roster"), "{args:?} {message}");
    }
    fs::remove_dir_all(dir)?;
    Ok(())
}
