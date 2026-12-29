//! Preview base research or persist one order to a new campaign journal.
use crate::journal::Action;
use crate::journal::Funding;
use crate::{Archive, Result, Surface, journal::Journal};
use std::{io::Write, path::Path};

const USAGE: &str = "research WDFILES CAMPAIGN [--journal FILE] \
    [[--select SLOT] [--plan KEY | --design NAME | --designs | --vehicles] | (--queue KEY | --cancel KEY | --hold KEY | \
    --release KEY | --pause | --resume) --save-journal FILE]";

// Resolve keys against the installed catalog only after checking that this
// invocation describes one unambiguous edit to a new file.
enum Change {
    Project(fn(u32) -> Action, String),
    Pause(bool),
}

pub(super) fn run(mut args: impl Iterator<Item = String>, mut out: impl Write) -> Result<()> {
    let dir = args.next().ok_or(USAGE)?;
    let name = args.next().ok_or(USAGE)?;
    enum Report {
        Plan(String),
        Designs(Option<String>),
        Vehicles,
    }
    let (mut journal, mut select, mut report) = (None, None, None);
    let (mut change, mut save) = (None, None);
    while let Some(flag) = args.next() {
        let mut value = || {
            args.next()
                .filter(|s| !s.is_empty() && !s.starts_with("--"))
                .ok_or(USAGE)
        };
        match flag.as_str() {
            "--journal" if journal.is_none() => journal = Some(value()?),
            "--select" if select.is_none() => select = Some(value()?.parse::<u32>()?),
            "--designs" if report.is_none() => report = Some(Report::Designs(None)),
            "--design" if report.is_none() => report = Some(Report::Designs(Some(value()?))),
            "--vehicles" if report.is_none() => report = Some(Report::Vehicles),
            "--plan" if report.is_none() => report = Some(Report::Plan(value()?)),
            "--save-journal" if save.is_none() => save = Some(value()?),
            _ if change.is_some() => return Err(USAGE.into()),
            "--queue" => change = Some(Change::Project(Action::Queue, value()?)),
            "--cancel" => change = Some(Change::Project(Action::Cancel, value()?)),
            "--hold" => change = Some(Change::Project(Action::Hold, value()?)),
            "--release" => change = Some(Change::Project(Action::Release, value()?)),
            "--pause" => change = Some(Change::Pause(true)),
            "--resume" => change = Some(Change::Pause(false)),
            _ => return Err(USAGE.into()),
        }
    }
    let edit = match (change, save) {
        (Some(c), Some(path)) if select.is_none() && report.is_none() => Some((c, path)),
        (None, None) => None,
        _ => return Err(USAGE.into()),
    };
    let history = Journal::open(&[], journal.as_deref().map(Path::new))?;
    let data = Archive::open(Path::new(&dir))?;
    let script = data.script(&name)?;
    let params = data.parameters()?;
    if let Some((change, path)) = edit {
        let action = match change {
            Change::Pause(on) => Action::Pause(on),
            Change::Project(order, key) => {
                let item = params.research_named(&key).ok_or("unknown research key")?;
                order(item.id)
            }
        };
        let funded = history.order(&data, &script, action, Path::new(&path))?;
        return funded.describe(&params, &mut out);
    }
    let (run, funding) = history.selected(&data, &script, select)?;
    if run.ended() {
        return Err("campaign complete".into());
    }
    let player = run
        .base_home()
        .ok_or("campaign has no supported home base")?;
    let items = params.research_items();
    let (mut queue, cash) = if let Some(mut funding) = funding {
        let planning = matches!(report, Some(Report::Plan(_)));
        if planning && history.has_orders() {
            return Err("--plan requires a journal without research orders".into());
        }
        funding.describe(&params, &mut out)?;
        if planning {
            funding.queue.set_labs([0; 4]);
        }
        let cash = funding.cash();
        (funding.queue, cash)
    } else {
        let mut preview = Funding::preview(&data, &run)?;
        let cash = preview.cash();
        // --plan estimates unaccelerated base ticks.
        preview.queue.set_labs([0; 4]);
        writeln!(
            out,
            "Home base {} at tick {}   {} script credits",
            player,
            run.ticks().max(1),
            cash
        )?;
        for key in preview.unknown {
            writeln!(out, "Skipped missing research key {}", key.escape_default())?;
        }
        (preview.queue, cash)
    };
    if matches!(report, Some(Report::Vehicles)) {
        writeln!(
            out,
            "Compatible researched ground vehicles. Mission restrictions still apply."
        )?;
        let surface = select
            .and_then(|slot| run.campaign().mission(slot))
            .and_then(|entry| Surface::lookup(&data, entry).ok())
            .filter(|map| map.factory_race() == Some(queue.race()));
        if surface.is_none() {
            writeln!(
                out,
                "Weapon capability only. {}",
                if select.is_some() {
                    "Custom factory designs are unavailable on this mission."
                } else {
                    "Use --select SLOT to check mission targeting."
                }
            )?;
        }
        writeln!(
            out,
            "Custom vehicles have one primary weapon and no shield."
        )?;
        for unit in params.ground_designs(&queue)? {
            let targets = match surface {
                Some(map) => map.factory_targets(unit.can_attack_air()),
                None if unit.can_attack_air() => "Dual-purpose",
                None => "Ground only",
            };
            writeln!(
                out,
                "  {} + {}   {}   {} credits   {} ticks   HP {}   armor {}   range {}   {targets}",
                unit.hull,
                unit.weapon,
                unit.ammo,
                unit.price(),
                unit.ticks(),
                unit.max_hp(),
                unit.armor(),
                unit.range()
            )?;
        }
        return Ok(());
    }
    if let Some(Report::Designs(design)) = report {
        writeln!(
            out,
            "Design research for the home faction. Production and map restrictions are separate."
        )?;
        if design.is_none() {
            for entry in params.designs(&queue)?.filter(|e| e.best) {
                writeln!(
                    out,
                    "  {:?}   {}   level {}",
                    entry.kind, entry.name, entry.level
                )?;
            }
        } else if let Some(name) = design {
            let entry = params
                .design_status(&name, &queue)?
                .ok_or("unknown design for this faction")?;
            let status = if entry.best {
                "Ready"
            } else if entry.unlocked {
                "Superseded"
            } else if entry.missing.is_empty() {
                "No upgrade trigger"
            } else {
                "Locked"
            };
            writeln!(
                out,
                "{status}   {:?}   {}   level {}",
                entry.kind, entry.name, entry.level
            )?;
            for id in entry.missing {
                let item = params.research(id).ok_or("invalid design prerequisite")?;
                let reason = if queue.entries().iter().any(|e| e.id == id) {
                    "Queued"
                } else if item.script_only() {
                    "Script grant"
                } else if !queue.is_enabled(items, id) {
                    "Unavailable"
                } else {
                    "Needs"
                };
                writeln!(out, "  {reason}   {}", item.name)?;
            }
        }
        return Ok(());
    }
    if let Some(Report::Plan(name)) = report {
        let item = params.research_named(&name).ok_or("unknown research key")?;
        if queue.has(item.id) {
            writeln!(out, "Already granted   {}", item.name)?;
            return Ok(());
        }
        queue.enqueue(items, item.id)?;
        let mut credits = 0u64;
        let mut ticks = 0u64;
        for entry in queue.entries() {
            writeln!(
                out,
                "  {}   {} credits   {} ticks",
                items[entry.id as usize].name, entry.cost, entry.whole_time
            )?;
            credits += u64::from(entry.cost);
            ticks += u64::from(entry.whole_time);
        }
        writeln!(
            out,
            "Plan total   {credits} credits   {ticks} base ticks   {} credit shortfall",
            credits.saturating_sub(u64::from(cash))
        )?;
    } else {
        for item in items {
            let label = if queue.has(item.id) {
                "Granted"
            } else if queue.ready(items, item.id)
                && !queue.entries().iter().any(|e| e.id == item.id)
            {
                "Ready"
            } else {
                continue;
            };
            writeln!(out, "  {label}   {}", item.name)?;
        }
    }
    Ok(())
}

#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn rejects_invalid_flags_before_opening_a_campaign() {
        for flags in [
            "--select",
            "--select -1",
            "--plan a --plan b",
            "--plan a --designs",
            "--designs --plan a",
            "--design a --queue b --save-journal out",
            "--design a --designs",
            "--bad key",
            "--journal a --journal b",
        ] {
            let args = format!("missing unknown {flags}");
            let mut out = Vec::new();
            assert!(run(args.split_whitespace().map(str::to_owned), &mut out).is_err());
            assert!(out.is_empty());
        }
    }
    #[test]
    fn rejects_ambiguous_changes_before_opening_the_archive() {
        for flags in [
            "--queue item",
            "--cancel item --save-journal",
            "--hold --save-journal file",
            "--pause --resume --save-journal file",
            "--queue key --cancel key --save-journal file",
            "--save-journal file",
            "--save-journal file --pause --save-journal second",
            "--select 1 --resume --save-journal file",
            "--queue key --save-journal file --plan key",
            "--release key --save-journal file --hold key",
        ] {
            let args = format!("missing unknown {flags}");
            let mut out = Vec::new();
            let err = run(args.split_whitespace().map(str::to_owned), &mut out).expect_err(flags);
            assert_eq!(err.to_string(), USAGE, "{flags}");
            assert!(out.is_empty());
        }
    }

    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_research_orders_branch_without_modifying_the_source() -> Result<()> {
        use std::fs;
        let wd = std::env::var("MOON_WD")?;
        let dir = std::env::temp_dir().join(format!("moon-research-{}", std::process::id()));
        fs::create_dir(&dir)?;
        let inspect = |from: &str, flags: &[&str], to: &str| -> Result<String> {
            let mut args = vec![wd.clone(), "campaignED_LS".to_owned()];
            if !from.is_empty() {
                args.extend([
                    "--journal".to_owned(),
                    dir.join(from).to_string_lossy().into_owned(),
                ]);
            }
            args.extend(flags.iter().copied().map(str::to_owned));
            if !to.is_empty() {
                args.extend([
                    "--save-journal".to_owned(),
                    dir.join(to).to_string_lossy().into_owned(),
                ]);
            }
            let mut out = Vec::new();
            run(args.into_iter(), &mut out)?;
            Ok(String::from_utf8(out)?)
        };
        let key = "RES_ED_MOBART";
        let opened = inspect("", &["--queue", "res_ed_mobart"], "start")?;
        assert!(opened.contains("Active   RES_ED_MOBART"), "{opened}");
        let source = fs::read(dir.join("start"))?;
        let before = inspect("start", &[], "")?;
        assert!(before.starts_with(&opened));
        assert!(!before.contains("Ready   RES_ED_MOBART"));
        assert!(inspect("start", &["--plan", key], "").is_err());
        assert!(inspect("start", &["--pause"], "start").is_err());
        for flags in [
            &["--queue", "unknown"][..],
            &["--queue", key],
            &["--queue", "RES_ED_WSI1"],
            &["--release", key],
            &["--pause", "--select", "1"],
            &["--pause", "--resume"],
        ] {
            assert!(inspect("start", flags, "invalid").is_err(), "{flags:?}");
            assert!(!dir.join("invalid").exists());
        }
        for (from, flags, to, expected) in [
            ("start", &["--pause"][..], "paused", "research paused"),
            ("paused", &["--resume"], "running", "research running"),
            ("running", &["--hold", key], "held", "Held   RES_ED_MOBART"),
            (
                "held",
                &["--release", key],
                "released",
                "Active   RES_ED_MOBART",
            ),
            ("released", &["--cancel", key], "empty", "research idle"),
        ] {
            let status = inspect(from, flags, to)?;
            assert!(status.contains(expected), "{status}");
            assert!(inspect(to, &[], "")?.starts_with(&status));
        }
        assert_eq!(inspect("start", &[], "")?, before);
        assert_eq!(fs::read(dir.join("start"))?, source);
        fs::remove_dir_all(dir)?;
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_planner_replays_permissions_without_spending() -> Result<()> {
        let wd = std::env::var("MOON_WD")?;
        let inspect = |name: &str, flags: &[&str]| -> Result<String> {
            let args = [wd.as_str(), name]
                .into_iter()
                .chain(flags.iter().copied())
                .map(str::to_owned);
            let mut out = Vec::new();
            run(args, &mut out)?;
            Ok(String::from_utf8(out)?)
        };
        let catalog = inspect("campaignED_LS", &["--vehicles"])?;
        assert!(catalog.contains("Dual-purpose") && catalog.contains("Ground only"));
        assert!(!catalog.contains("ground only here"));
        let ed = inspect("campaignED_LS", &["--select", "1", "--vehicles"])?;
        assert!(ed.contains("Dual-purpose (ground only here)"));
        assert!(!ed.contains("ground + air"));
        let vehicles = inspect("campaignlc_ds", &["--select", "0", "--vehicles"])?;
        assert!(vehicles.contains("Dual-purpose (ground + air)"));
        let before = inspect("campaignED_LS", &[])?;
        assert!(before.contains("Ready   RES_ED_MOBART"));
        let plan = inspect(
            "campaignED_LS",
            &["--select", "1", "--plan", "res_ed_mobart"],
        )?;
        assert!(
            plan.contains("22000 credits   26400 base ticks   0 credit shortfall"),
            "{plan}"
        );
        assert!(inspect("campaignED_LS", &["--plan", "RES_ED_WSI1"]).is_err());
        assert!(inspect("campaignED_LS", &["--plan", "missing"]).is_err());
        assert_eq!(before, inspect("campaignED_LS", &[])?);
        assert!(inspect("campaignUCS_LS", &[])?.contains("Granted   RES_UCS_WCH2"));
        let lc = inspect("campaignlc_ds", &["--select", "0"])?;
        assert!(lc.contains("Skipped missing research key RES_LC_ULU1"));
        assert!(lc.contains("Ready   RES_LCMINEUPD"));
        assert!(
            lc.contains("Skipped missing research key RES_LC_SOB1"),
            "{lc}"
        );
        Ok(())
    }
}
