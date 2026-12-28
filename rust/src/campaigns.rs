//! Resolve a playable surface through the campaign's own offer and load events.
use super::{Archive, Map, Path, Result};
use moon2510::eco::{
    campaign::{Campaign, CampaignRuntime},
    startup,
};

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
        println!("{}", name.replace('\\', "/").escape_default());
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
            println!(
                "  {:2}  {:3}x{:<3}  {:16} {}",
                entry.slot,
                land.width(),
                land.height(),
                status,
                entry.mission_name.escape_default()
            );
            missions += 1;
        }
        count += 1;
    }
    eprintln!("{count} campaigns, {missions} registered missions");
    Ok(())
}

/// Campaign selection happens before the match. Every party still verifies
/// the resulting terrain, scenario, rules, economy and starting save.
pub(super) fn choose(
    dir: String,
    name: &str,
    slot: Option<u32>,
    builders: bool,
    after: &[std::path::PathBuf],
) -> Result<Map> {
    let data = Archive::open(Path::new(&dir))?;
    let script = data.script(name)?;
    let mut run = CampaignRuntime::start(&script)?;
    run.advance_to_choice(200)?;
    for (i, path) in after.iter().enumerate() {
        let slot = match i {
            0 => 1,
            1 => 2,
            2 => {
                // The second victory offers slot 3. Reproduce the choice
                // made before starting the third saved surface.
                run.select(3)?;
                3
            }
            _ => return Err("only the first three UCS results are supported".into()),
        };
        let entry = run
            .levels()
            .iter()
            .find(|l| l.active && l.level == 0 && l.slot == slot)
            .and_then(|l| run.campaign().mission(l.slot))
            .ok_or("no matching active mission for --after")?;
        let expected = format!("!ds_ucsmission{slot}");
        if !entry.mission_name.eq_ignore_ascii_case(&expected)
            || data
                .script(&format!("Scripts/Campaigns/{}", entry.script_name))?
                .id()
                != data.script(&format!("ls_ucs_m0{slot}"))?.id()
        {
            return Err(format!("expected UCS mission {slot} for --after").into());
        }
        let (_, land) = data.mission(&expected)?;
        let previous =
            crate::Session::restore(land, &crate::read_file(path, crate::replay::MAX_SAVE)?)?;
        let at = match (slot, previous.objective()) {
            (1, crate::Objective::Ucs(route)) => route.result_tick(),
            (2, crate::Objective::Defense(d)) => d.result_tick(),
            (3, crate::Objective::Conquest(c)) => c.result_tick(),
            _ => return Err(format!("expected a UCS mission {slot} result").into()),
        }
        .ok_or("the previous mission is still running")?;
        let won = previous.objective().complete();
        // Preserve actual mission time. The last network turn may include
        // padding after TellCampaign and before the next campaign tick.
        for _ in 0..at {
            run.tick()?;
        }
        run.tell_campaign(slot as i32, if won { 1 } else { 2 })?;
        if run.ended() || !won {
            return Err("the UCS campaign ended in defeat".into());
        }
        let count = run.messages().len();
        if slot == 3 {
            run.finish_ucs3(previous.world().credits(crate::Player(1)))?;
        } else {
            run.finish_surface(true)?;
        }
        if run.messages().len() > count {
            eprintln!(
                "Campaign queued {} base messages. Auxiliary bases are not simulated.",
                run.messages().len() - count
            );
        }
        run.advance_to_choice(200)?;
    }
    if let Some(slot) = slot {
        if !run.can_choose() || !run.choices().any(|m| m.slot == slot) {
            return Err(format!("campaign does not currently offer slot {slot}").into());
        }
        run.select(slot)?;
    } else if run.can_choose() {
        let choices: Vec<_> = run.choices().map(|m| m.slot).collect();
        return Err(format!("choose a mission with --select SLOT from {choices:?}").into());
    }
    let level = run
        .levels()
        .iter()
        .find(|l| l.active && l.level == 0)
        .ok_or("no active surface mission after campaign startup")?;
    let entry = run
        .campaign()
        .mission(level.slot)
        .ok_or("missing active mission registration")?;
    let map = &entry.mission_name;
    let logic = data.script(&format!("Scripts/Campaigns/{}", entry.script_name))?;
    if logic.events().len() != 22 {
        return Err("expected mission script for campaign surface".into());
    }
    eprintln!(
        "Campaign tick {}, slot {} opened {}",
        run.ticks(),
        entry.slot,
        map.escape_default()
    );
    if builders {
        eprintln!("Using the campaign terrain for a separate builder skirmish");
        return Ok(Map::Mission(dir, format!("Levels/{map}")));
    }
    if map.eq_ignore_ascii_case("!TutorialED") && logic.id() == data.script("TutorialEDmis")?.id() {
        return Ok(Map::Tutorial(dir.into()));
    }
    if map.eq_ignore_ascii_case("!ds_ucsmission1") && logic.id() == data.script("ls_ucs_m01")?.id()
    {
        return Ok(Map::Ucs(dir.into()));
    }
    if map.eq_ignore_ascii_case("!ds_ucsmission2") && logic.id() == data.script("ls_ucs_m02")?.id()
    {
        return Ok(Map::Defense(dir.into()));
    }
    if map.eq_ignore_ascii_case("!ds_ucsmission3") && logic.id() == data.script("ls_ucs_m03")?.id()
    {
        return Ok(Map::Conquest(dir.into()));
    }
    Err(format!(
        "{} has no playable objective yet. Add --builders to play a skirmish on its terrain",
        map.escape_default()
    )
    .into())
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
                    println!("{map}    error {error}");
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
            println!(
                "{map}    {} calls, {} goals, {} spawn requests, {outcome}",
                report.calls.len(),
                report.goals.len(),
                report.spawns.len()
            );
            if only.is_some() {
                for call in report
                    .calls
                    .iter()
                    .filter(|c| matches!(c.native, 542 | 1093 | 1094))
                {
                    if let Some(value) = call.result {
                        println!("  query {} {:?} returned {value}", call.native, call.args);
                    }
                }
                for (goal, key) in report.goals {
                    println!("  goal {goal}  {}", key.escape_default());
                }
                for (index, timer) in report.timers.iter().enumerate().filter(|(_, t)| **t > 0) {
                    println!("  timer {index}  every {timer} ticks");
                }
                for (index, pos) in report.positions {
                    println!("  point {index}  {},{} {:?}", pos.x, pos.y, pos.layer);
                }
                for (slot, pos) in report.starts {
                    println!("  player {slot} start  {},{} {:?}", pos.x, pos.y, pos.layer);
                }
                for (slot, amount) in report.funding {
                    println!("  player {slot} funding request  {amount}");
                }
                for request in report.spawns {
                    println!(
                        "  player {} requests {} at {},{} {:?}",
                        request.player,
                        request.hull.escape_default(),
                        request.at.x,
                        request.at.y,
                        request.at.layer
                    );
                    for part in request.parts.into_iter().flatten() {
                        println!("    equipment  {}", part.escape_default());
                    }
                }
            }
        }
    }
    if total == 0 {
        return Err("no matching campaign registration".into());
    }
    eprintln!(
        "{observed}/{total} first states returned. Stops by native {blocked:?}. Errors {failures}"
    );
    eprintln!("Observed startup requests only. Unit handles assume successful placement.");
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
        let launch = |name: &str, slot, builders| choose(dir.clone(), name, slot, builders, &[]);
        assert!(matches!(
            launch("TutorialED", None, false).unwrap(),
            Map::Tutorial(_)
        ));
        assert!(matches!(
            launch("campaignUCS_LS", None, false).unwrap(),
            Map::Ucs(_)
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
