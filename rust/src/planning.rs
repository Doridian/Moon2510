//! Read-only preview of the base scripts' research permissions and costs.
//! Never debit a campaign when inspecting a proposed queue.
use crate::{Archive, Result, journal::Journal};
use moon2510::eco::base::BaseResearch;
use std::{io::Write, path::Path};

const USAGE: &str = "research WDFILES CAMPAIGN [--journal FILE] [--select SLOT] [--plan KEY]";

pub(super) fn run(mut args: impl Iterator<Item = String>, mut out: impl Write) -> Result<()> {
    let dir = args.next().ok_or(USAGE)?;
    let name = args.next().ok_or(USAGE)?;
    let (mut journal, mut select, mut plan) = (None, None, None);
    while let Some(flag) = args.next() {
        let value = args.next().ok_or(USAGE)?;
        match flag.as_str() {
            "--journal" if journal.is_none() => journal = Some(value),
            "--select" if select.is_none() => select = Some(value.parse::<u32>()?),
            "--plan" if plan.is_none() => plan = Some(value),
            _ => return Err(USAGE.into()),
        }
    }
    let history = Journal::open(&[], journal.as_deref().map(Path::new))?;
    let data = Archive::open(Path::new(&dir))?;
    let script = data.script(&name)?;
    let mut run = history.apply(&data, &script)?;
    if run.ended() {
        return Err("campaign complete".into());
    }
    if let Some(slot) = select {
        run.select(slot)?;
    }
    let player = run
        .base_home()
        .ok_or("campaign has no supported home base")?;
    // UCS starts directly on a surface at tick zero. Allow the initial
    // base script state to run once on this independent preview branch.
    if run.ticks() == 0 {
        run.tick()?;
    }
    let bases = run.bases(&data)?;
    let home = bases
        .iter()
        .find(|b| b.player == player)
        .ok_or("missing home base")?;
    let params = data.parameters()?;
    let items = params.research_items();
    let BaseResearch { mut queue, unknown } = BaseResearch::replay(&params, &bases, player)?;
    writeln!(
        out,
        "Home base {} at tick {}   {} script credits",
        player,
        run.ticks(),
        home.cash
    )?;
    for key in unknown {
        writeln!(out, "Skipped missing research key {}", key.escape_default())?;
    }
    if let Some(name) = plan {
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
            credits.saturating_sub(u64::from(home.cash))
        )?;
    } else {
        for item in items {
            let label = if queue.has(item.id) {
                "Granted"
            } else if queue.ready(items, item.id) {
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
        Ok(())
    }
}
