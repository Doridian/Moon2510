//! Resolve a playable surface through the campaign's own offer and load events.
use super::{Archive, Map, Path, Result, Surface};
use moon2510::eco::{
    campaign::{Campaign, CampaignRuntime, Entry},
    startup,
};
use std::io::{Write, stderr, stdout};

pub(super) fn list(data: &Archive) -> Result<()> {
    let mut count = 0;
    let mut missions = 0;
    for name in data.scripts() {
        let script = data.script(name)?;
        if script.events().len() != 20 {
            continue;
        }
        let mut run = CampaignRuntime::start(&script)?;
        run.advance_to_choice(200)?;
        let campaign = run.campaign();
        writeln!(stdout(), "{}", name.replace('\\', "/").escape_default())?;
        for entry in campaign.missions() {
            let (_, land) = data.mission(&format!("Levels/{}", entry.mission_name))?;
            let logic = data.script(&format!("Scripts/Campaigns/{}", entry.script_name))?;
            if logic.events().len() != 22 {
                return Err("campaign points to a non-mission script".into());
            }
            let status = match run.levels().iter().find(|l| l.slot == entry.slot) {
                Some(level) if level.active => format!("active level {}", level.level),
                Some(level) => format!("loaded level {}", level.level),
                None if run.can_choose() && run.choices().any(|m| m.slot == entry.slot) => {
                    String::from("selectable")
                }
                None => String::from("registered"),
            };
            writeln!(
                stdout(),
                "  {:2}  {:3}x{:<3}  {:16} {}",
                entry.slot,
                land.width(),
                land.height(),
                status,
                entry.mission_name.escape_default()
            )?;
            missions += 1;
        }
        count += 1;
    }
    let _ = writeln!(
        stderr(),
        "{count} campaigns, {missions} registered missions"
    );
    Ok(())
}

pub(super) enum Launch {
    Active(Map),
    Offered(Vec<Entry>, Option<u32>),
}

/// Campaign selection happens before the match. Every party still verifies
/// the resulting terrain, scenario, rules, economy and starting save.
pub(super) fn choose(
    dir: String,
    name: &str,
    slot: Option<u32>,
    builders: bool,
    history: &crate::journal::Journal,
) -> Result<Map> {
    match resolve(dir, name, slot, builders, history)? {
        Launch::Active(map) => Ok(map),
        Launch::Offered(entries, home) => {
            let choices: Vec<_> = entries.iter().map(|m| m.slot).collect();
            let balance = home
                .map(|cash| format!(" (base credits {cash})"))
                .unwrap_or_default();
            Err(format!("choose a mission with --select SLOT from {choices:?}{balance}").into())
        }
    }
}

/// The picker and CLI use the same script events and victory validation.
/// Only entries offered by the running campaign may reach the picker.
pub(super) fn resolve(
    dir: String,
    name: &str,
    slot: Option<u32>,
    builders: bool,
    history: &crate::journal::Journal,
) -> Result<Launch> {
    let data = Archive::open(Path::new(&dir))?;
    let script = data.script(name)?;
    let mut run = history.apply(&data, &script)?;
    // The script keeps the last surface active even after a victory.
    if run.ended() {
        return Err("campaign complete, no more missions to launch".into());
    }
    if let Some(slot) = slot {
        if !run.can_choose() || !run.choices().any(|m| m.slot == slot) {
            return Err(format!("campaign does not currently offer slot {slot}").into());
        }
        run.select(slot)?;
    }
    let home = if let Some(player) = run.base_home() {
        let bases = run.bases(&data)?;
        let base = bases
            .iter()
            .find(|b| b.player == player)
            .ok_or("missing campaign home base")?;
        let _ = writeln!(
            stderr(),
            "Home base script balance {} credits, {} grants, {} messages handled",
            base.cash,
            base.grants.len(),
            base.handled
        );
        Some(base.cash)
    } else {
        None
    };
    if run.can_choose() {
        return Ok(Launch::Offered(run.choices().cloned().collect(), home));
    }
    let level = run
        .levels()
        .iter()
        .find(|l| l.active && l.level == 0)
        .or_else(|| {
            // TutorialED3 opens on the home base. A loaded auxiliary
            // level in a regular campaign must never be a launch target.
            let campaign = run.campaign();
            let destination = campaign.mission(0)?;
            let base = campaign.mission(1)?;
            if !destination
                .mission_name
                .eq_ignore_ascii_case("!TutorialED3")
                || !base.mission_name.eq_ignore_ascii_case("!TutorialEDBase1")
            {
                return None;
            }
            run.levels()
                .iter()
                .find(|l| l.active && l.level == 1 && l.slot == 1 && l.player == Some(2))
        })
        .ok_or("no active surface mission after campaign startup")?;
    let entry = run
        .campaign()
        .mission(level.slot)
        .ok_or("missing active mission registration")?;
    let map = &entry.mission_name;
    let _ = writeln!(
        stderr(),
        "Campaign tick {}, slot {} opened {}",
        run.ticks(),
        entry.slot,
        map.escape_default()
    );
    if builders {
        let logic = data.script(&format!("Scripts/Campaigns/{}", entry.script_name))?;
        if logic.events().len() != 22 {
            return Err("expected mission script for campaign surface".into());
        }
        let _ = writeln!(
            stderr(),
            "Using the campaign terrain for a separate builder skirmish"
        );
        return Ok(Launch::Active(Map::Mission(dir, format!("Levels/{map}"))));
    }
    Ok(Launch::Active(Map::Surface(
        dir.into(),
        Surface::lookup(&data, entry)?,
    )))
}

pub(super) fn audit(data: &Archive, only: Option<&str>) -> Result<()> {
    let mut total = 0;
    let params = data.parameters()?;
    let mut observed = 0;
    let mut failures = 0;
    let mut blocked = std::collections::BTreeMap::<u32, usize>::new();
    for name in data.scripts() {
        let script = data.script(name)?;
        if script.events().len() != 20 {
            continue;
        }
        for entry in Campaign::discover(&script)?.missions() {
            if only.is_some_and(|filter| !filter.eq_ignore_ascii_case(&entry.mission_name)) {
                continue;
            }
            let (mission, _) = data.mission(&format!("Levels/{}", entry.mission_name))?;
            let logic = data.script(&format!("Scripts/Campaigns/{}", entry.script_name))?;
            total += 1;
            let map = entry.mission_name.escape_default().to_string();
            let report = match startup::audit_with_assets(&logic, &mission, &params, data) {
                Ok(report) => report,
                Err(error) => {
                    failures += 1;
                    writeln!(stdout(), "{map}    error {error}")?;
                    continue;
                }
            };
            let outcome = match report.unsupported {
                Some(native) => {
                    *blocked.entry(native).or_default() += 1;
                    format!("stopped at native {native}")
                }
                None => {
                    observed += 1;
                    format!(
                        "first state returned, wait {} ticks",
                        report.wait.unwrap_or_default()
                    )
                }
            };
            writeln!(
                stdout(),
                "{map}    {} calls, {} goals, {} spawn requests, {outcome}",
                report.calls.len(),
                report.goals.len(),
                report.spawns.len()
            )?;
            if only.is_some() {
                for call in report
                    .calls
                    .iter()
                    .filter(|c| matches!(c.native, 542 | 1093 | 1094))
                {
                    if let Some(value) = call.result {
                        writeln!(
                            stdout(),
                            "  query {} {:?} returned {value}",
                            call.native,
                            call.args
                        )?;
                    }
                }
                for (goal, key) in report.goals {
                    writeln!(stdout(), "  goal {goal}  {}", key.escape_default())?;
                }
                for (index, timer) in report.timers.iter().enumerate().filter(|(_, t)| **t > 0) {
                    writeln!(stdout(), "  timer {index}  every {timer} ticks")?;
                }
                for (index, pos) in report.positions {
                    writeln!(
                        stdout(),
                        "  point {index}  {},{} {:?}",
                        pos.x,
                        pos.y,
                        pos.layer
                    )?;
                }
                for (slot, pos) in report.starts {
                    writeln!(
                        stdout(),
                        "  player {slot} start  {},{} {:?}",
                        pos.x,
                        pos.y,
                        pos.layer
                    )?;
                }
                for (slot, amount) in report.funding {
                    writeln!(stdout(), "  player {slot} funding request  {amount}")?;
                }
                for request in report.spawns {
                    writeln!(
                        stdout(),
                        "  player {} requests {} at {},{} {:?}",
                        request.player,
                        request.hull.escape_default(),
                        request.at.x,
                        request.at.y,
                        request.at.layer
                    )?;
                    for part in request.parts.into_iter().flatten() {
                        writeln!(stdout(), "    equipment  {}", part.escape_default())?;
                    }
                }
            }
        }
    }
    if total == 0 {
        return Err("no matching campaign registration".into());
    }
    let _ = writeln!(
        stderr(),
        "{observed}/{total} first states returned. Stops by native {blocked:?}. Errors {failures}"
    );
    let _ = writeln!(
        stderr(),
        "Observed startup requests only. Unit handles assume successful placement."
    );
    if failures > 0 {
        return Err("errors during mission startup audit".into());
    }
    Ok(())
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_campaign_starts_and_choices() {
        let dir = std::env::var("MOON_WD").unwrap();
        let launch = |name: &str, slot, builders| {
            choose(dir.clone(), name, slot, builders, &Default::default())
        };
        assert!(matches!(
            launch("TutorialED", None, false).unwrap(),
            Map::Surface(_, Surface::Tutorial)
        ));
        assert!(matches!(
            launch("campaignUCS_LS", None, false).unwrap(),
            Map::Surface(_, Surface::Ucs1)
        ));
        assert!(matches!(
            launch("campaignED_LS", Some(1), false).unwrap(),
            Map::Surface(_, Surface::Ed1)
        ));
        assert!(matches!(
            launch("campaignlc_ds", Some(0), false).unwrap(),
            Map::Surface(_, Surface::Lc)
        ));
        for (campaign, slot, name) in [
            ("campaignED_LS", 1, "!ds_edmission1"),
            ("campaignlc_ds", 0, "!ds_lcmission1"),
        ] {
            assert!(launch(campaign, None, true).is_err());
            assert!(launch(campaign, Some(slot + 1), true).is_err());
            let Map::Mission(_, mission) = launch(campaign, Some(slot), true).unwrap() else {
                panic!("expected elected terrain");
            };
            assert_eq!(mission.to_ascii_lowercase(), format!("levels/{name}"));
        }
        assert!(launch("TutorialED3", Some(0), true).is_err());
        assert!(launch("campaignUCS_LS", Some(1), false).is_err());
    }
}
