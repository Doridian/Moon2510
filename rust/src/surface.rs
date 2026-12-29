//! Keep direct launch, campaign selection and save validation on the same
//! mission definition. A campaign entry must match both terrain and script.
use crate::{Archive, Deployment, Land, Mission, Objective, Result, Session};
use moon2510::eco::campaign::{CampaignRuntime, Entry};
use moon2510::world::Player;

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub(super) enum Surface {
    Tutorial,
    Passage,
    Salvage,
    TutorialLc,
    Ed1,
    Ed2,
    Ed3,
    Ed4,
    Ed5,
    Ed6,
    Ed7,
    Ed8,
    Ed9,
    Ed10,
    Lc,
    Lc2,
    Lc3,
    Lc4,
    Lc5,
    Lc6,
    Lc7,
    Lc8,
    Lc9,
    Lc10,
    Ucs1,
    Ucs2,
    Ucs3,
    Ucs4,
    Ucs5,
    Ucs6,
    Ucs7,
    Ucs8,
    Ucs9,
    Ucs10,
    TutorialUcs,
    TutorialEd3,
}

impl Surface {
    pub(super) const ALL: [Self; 36] = [
        Self::Tutorial,
        Self::Passage,
        Self::Salvage,
        Self::TutorialLc,
        Self::Ed1,
        Self::Ed2,
        Self::Ed3,
        Self::Ed4,
        Self::Ed5,
        Self::Ed6,
        Self::Ed7,
        Self::Ed8,
        Self::Ed9,
        Self::Ed10,
        Self::Lc,
        Self::Lc2,
        Self::Lc3,
        Self::Lc4,
        Self::Lc5,
        Self::Lc6,
        Self::Lc7,
        Self::Lc8,
        Self::Lc9,
        Self::Lc10,
        Self::Ucs1,
        Self::Ucs2,
        Self::Ucs3,
        Self::Ucs4,
        Self::Ucs5,
        Self::Ucs6,
        Self::Ucs7,
        Self::Ucs8,
        Self::Ucs9,
        Self::Ucs10,
        Self::TutorialUcs,
        Self::TutorialEd3,
    ];

    fn registration(self) -> (&'static str, &'static str) {
        match self {
            Self::Salvage => ("!TutorialED2", "TutorialED2mis"),
            Self::Passage => ("!TutorialED1", "TutorialED1mis"),
            Self::TutorialUcs => ("!TutorialUCS", "TutorialUCSmis"),
            Self::TutorialLc => ("!TutorialLC", "TutorialLCmis"),
            Self::TutorialEd3 => ("!TutorialEDBase1", "TutorialED3base1"),
            Self::Tutorial => ("!TutorialED", "TutorialEDmis"),
            Self::Ed1 => ("!ds_edmission1", "ls_ed_m01"),
            Self::Ed2 => ("!ds_edmission2", "ls_ed_m02"),
            Self::Ed3 => ("!ds_edmission3", "ls_ed_m03"),
            Self::Ed4 => ("!ds_edmission4", "ls_ed_m04"),
            Self::Ed5 => ("!ds_edmission5", "ls_ed_m05"),
            Self::Ed6 => ("!ds_edmission6", "ls_ed_m06"),
            Self::Ed7 => ("!ds_edmission7", "ls_ed_m07"),
            Self::Ed8 => ("!ds_edmission8", "ls_ed_m08"),
            Self::Ed9 => ("!ds_edmission9", "ls_ed_m09"),
            Self::Ed10 => ("!ds_edmission10", "ls_ed_m10"),
            Self::Lc => ("!ds_lcmission1", "ds_lc_M0101"),
            Self::Lc2 => ("!ds_lcmission2", "ds_lc_M0201"),
            Self::Lc3 => ("!ds_lcmission3", "ds_lc_M0301"),
            Self::Lc4 => ("!ds_lcmission4", "ds_lc_M0401"),
            Self::Lc5 => ("!ds_lcmission5", "ds_lc_M0501"),
            Self::Lc6 => ("!ds_lcmission6", "ds_lc_M0601"),
            Self::Lc7 => ("!ds_lcmission7", "ds_lc_M0701"),
            Self::Lc8 => ("!ds_lcmission8", "ds_lc_M0801"),
            Self::Lc9 => ("!ds_lcmission9", "ds_lc_M0901"),
            Self::Lc10 => ("!ds_lcmission10", "ds_lc_M1001"),
            Self::Ucs1 => ("!ds_ucsmission1", "ls_ucs_m01"),
            Self::Ucs2 => ("!ds_ucsmission2", "ls_ucs_m02"),
            Self::Ucs3 => ("!ds_ucsmission3", "ls_ucs_m03"),
            Self::Ucs4 => ("!ds_ucsmission4", "ls_ucs_m04"),
            Self::Ucs7 => ("!ds_ucsmission7", "ls_ucs_m07"),
            Self::Ucs8 => ("!ds_ucsmission8", "ls_ucs_m08"),
            Self::Ucs9 => ("!ds_ucsmission9", "ls_ucs_m09"),
            Self::Ucs10 => ("!ds_ucsmission10", "ls_ucs_m10"),
            Self::Ucs6 => ("!ds_ucsmission6", "ls_ucs_m06"),
            Self::Ucs5 => ("!ds_ucsmission5", "ls_ucs_m05"),
        }
    }

    pub(super) fn factory_race(self) -> Option<u8> {
        use Surface::*;
        match self {
            Ucs2 | Ucs3 | Ucs4 | Ucs5 | Ucs6 | Ucs7 | Ucs8 | Ucs9 | Ucs10 => Some(1),
            Ed1 | Ed2 | Ed4 | Ed5 | Ed6 | Ed7 | Ed8 | Ed9 | Ed10 => Some(2),
            Lc | Lc2 | Lc7 | Lc8 | Lc9 | Lc10 => Some(3),
            _ => None,
        }
    }

    /// Dual-purpose primary mounts only. A custom design never inherits
    /// the mission's extra launcher.
    pub(super) fn supports_factory_aa(self) -> bool {
        use Surface::*;
        matches!(
            self,
            Ed2 | Ed4
                | Ed5
                | Ed6
                | Ed7
                | Ed8
                | Ed10
                | Ucs2
                | Ucs3
                | Ucs4
                | Ucs7
                | Ucs8
                | Ucs9
                | Ucs10
                | Lc
                | Lc2
                | Lc7
                | Lc8
                | Lc9
                | Lc10
        )
    }

    pub(super) fn factory_targets(self, dual: bool) -> &'static str {
        if !dual {
            "Ground only"
        } else if self.supports_factory_aa() {
            "Dual-purpose (ground + air)"
        } else {
            "Dual-purpose (ground only here)"
        }
    }

    /// Supports reserving home credits for delivery after pad construction.
    pub(super) fn supports_pad(self) -> bool {
        matches!(
            self,
            Self::Ed2
                | Self::Ed5
                | Self::Ed6
                | Self::Ed8
                | Self::Ed9
                | Self::Ed10
                | Self::Ucs3
                | Self::Ucs4
                | Self::Ucs6
        )
    }

    pub(super) fn name(self) -> &'static str {
        self.registration().0
    }

    pub(super) fn lookup(data: &Archive, entry: &Entry) -> Result<Self> {
        let logic = data.script(&format!("Scripts/Campaigns/{}", entry.script_name))?;
        for surface in Self::ALL {
            let (name, script) = surface.registration();
            if entry.mission_name.eq_ignore_ascii_case(name)
                && logic.id() == data.script(script)?.id()
            {
                return Ok(surface);
            }
        }
        Err(format!(
            "{} has no playable objective yet. Add --builders to play a skirmish on its terrain",
            entry.mission_name.escape_default()
        )
        .into())
    }

    /// Command streams can differ from the number of armies on the map.
    pub(super) fn players(self) -> u8 {
        match self {
            Self::Ucs10 => 4,
            Self::Salvage
            | Self::Ucs5
            | Self::Ucs6
            | Self::Ucs7
            | Self::Ucs8
            | Self::Ucs9
            | Self::Ed5
            | Self::Ed6
            | Self::Ed7
            | Self::Ed8
            | Self::Ed9 => 3,
            _ => 2,
        }
    }

    pub(super) fn start(
        self,
        data: &Archive,
        land: Land,
        mission: &Mission,
        seed: u64,
    ) -> Result<Session> {
        let p = data.parameters()?;
        let game = match self {
            Self::Salvage => Session::tutorial_ed2(land, mission, &p, data, seed)?,
            Self::Passage => Session::tutorial_ed1(land, mission, &p, seed)?,
            Self::TutorialLc => Session::tutorial_lc(land, mission, &p, data, seed)?,
            Self::Tutorial => Deployment::read(land, mission, &p, seed)?.start_ed_tutorial(&p)?,
            Self::Ed1 => Session::ed1(land, mission, &p, data, seed)?,
            Self::Ed2 => Session::ed2(land, mission, &p, data, seed)?,
            Self::Ed3 => Session::ed3_with_roster(land, mission, &p, data, seed)?.0,
            Self::Ed4 => Session::ed4(land, mission, &p, data, seed)?,
            Self::Ed5 => Session::ed5(land, mission, &p, data, seed)?,
            Self::Ed6 => Session::ed6(land, mission, &p, data, seed)?,
            Self::Ed7 => Session::ed7(land, mission, &p, data, seed)?,
            Self::Ed8 => Session::ed8(land, mission, &p, data, seed)?,
            Self::Ed9 => Session::ed9(land, mission, &p, data, seed)?,
            Self::Ed10 => Session::ed10(land, mission, &p, data, seed)?,
            Self::Lc => Session::lc(land, mission, &p, data, seed)?,
            Self::Lc2 => Session::lc2_with_roster(land, mission, &p, data, seed)?.0,
            Self::Lc3 => Session::lc3_with_roster(land, mission, &p, data, seed)?.0,
            Self::Lc4 => Session::lc4_with_roster(land, mission, &p, data, seed)?.0,
            Self::Lc5 => Session::lc5_with_roster(land, mission, &p, data, seed)?.0,
            Self::Lc6 => Session::lc6_with_roster(land, mission, &p, data, seed)?.0,
            Self::Lc7 => Session::lc7_with_roster(land, mission, &p, data, seed)?.0,
            Self::Lc8 => Session::lc8_with_roster(land, mission, &p, data, seed)?.0,
            Self::Lc9 => Session::lc9_with_roster(land, mission, &p, data, seed)?.0,
            Self::Lc10 => Session::lc10_with_roster(land, mission, &p, data, seed)?.0,
            Self::Ucs1 => Session::ucs_with_tunnels(land, mission, &p, seed)?,
            Self::Ucs2 => Session::ucs_defense(
                land,
                mission,
                &p,
                &data.script(self.registration().1)?,
                seed,
            )?,
            Self::Ucs3 => Session::ucs_conquest(land, mission, &p, data, seed)?,
            Self::Ucs4 => Session::ucs_siege(land, mission, &p, data, seed)?,
            Self::Ucs6 => Session::ucs6(land, mission, &p, data, seed)?,
            Self::Ucs7 => Session::ucs7(land, mission, &p, data, seed)?,
            Self::Ucs8 => Session::ucs8(land, mission, &p, data, seed)?,
            Self::Ucs9 => Session::ucs9(land, mission, &p, data, seed)?,
            Self::Ucs10 => Session::ucs10(land, mission, &p, data, seed)?,
            Self::TutorialUcs => Session::tutorial_ucs(land, mission, &p, data, seed)?,
            Self::TutorialEd3 => Session::tutorial_ed3(land, mission, &p, data, seed)?,
            Self::Ucs5 => Session::ucs5(land, mission, &p, data, seed)?,
        };
        if game.next_sequences().len() != usize::from(self.players()) {
            return Err(format!("inconsistent player count for {}", self.name()).into());
        }
        Ok(game)
    }

    // Restoring a self-consistent snapshot cannot establish that it came
    // from the selected map. Air assignments precede the first random draw
    // that can affect gameplay. Keep the saved seed and all casualties.
    pub(super) fn check_deployment(
        self,
        data: &Archive,
        m: &Mission,
        game: &Session,
    ) -> Result<()> {
        let w = game.world();
        if !w.tracks_air_roster() {
            return Ok(());
        }
        let opening = self.start(data, w.land().clone(), m, 2510)?;
        if !w.matches_air_roster(opening.world()) {
            return Err("air roster or deployment differs from the installed mission".into());
        }
        if let (Objective::Ed3(saved), Objective::Ed3(expected)) =
            (game.objective(), opening.objective())
            && !saved.matches_route(&expected)
        {
            return Err("ED3 route differs from the installed mission".into());
        }
        if let (Objective::Ucs(saved), Objective::Ucs(expected)) =
            (game.objective(), opening.objective())
            && (saved.tracked() != expected.tracked()
                || saved.first() != expected.first()
                || saved.exit() != expected.exit()
                || saved.tunnel().is_some() && saved.tunnel() != expected.tunnel())
        {
            return Err("UCS route differs from the installed mission".into());
        }
        Ok(())
    }

    pub(super) fn accepts(self, game: &Session) -> bool {
        // A synthetic defense can share the objective and terrain while
        // omitting the UCS2 shaft, escorts and paid factory. Such a save
        // would otherwise skip the installed product checks entirely.
        if self.factory_race() != game.world().factory_race() {
            return false;
        }
        let objective = game.objective();
        match self {
            Self::Salvage => matches!(objective, Objective::Salvage(_)),
            Self::Passage => matches!(objective, Objective::Passage(_)),
            Self::Tutorial => objective.is_ed(),
            Self::TutorialLc => matches!(objective, Objective::TutorialLc(_)),
            Self::Ed1 => objective.is_ed1(),
            Self::Ed2 => objective.is_ed2(),
            Self::Ed3 => objective.is_ed3(),
            Self::Ed4 => objective.is_ed4(),
            Self::Ed5 => objective.is_ed5(),
            Self::Ed6 => matches!(objective, Objective::Ed6(_)),
            Self::Ed7 => matches!(objective, Objective::Ed7(_)),
            Self::Ed8 => matches!(objective, Objective::Ed8(_)),
            Self::Ed9 => matches!(objective, Objective::Ed9(_)),
            Self::Ed10 => matches!(objective, Objective::Ed10(_)),
            Self::Lc => matches!(objective, Objective::Lc(_)),
            Self::Lc2 => matches!(objective, Objective::Lc2(_)),
            Self::Lc3 => matches!(objective, Objective::Lc3(_)),
            Self::Lc4 => matches!(objective, Objective::Lc4(_)),
            Self::Lc5 => matches!(objective, Objective::Lc5(_)),
            Self::Lc6 => matches!(objective, Objective::Lc6(_)),
            Self::Lc7 => matches!(objective, Objective::Lc7(_)),
            Self::Lc8 => matches!(objective, Objective::Lc8(_)),
            Self::Lc9 => matches!(objective, Objective::Lc9(_)),
            Self::Lc10 => matches!(objective, Objective::Lc10(_)),
            Self::Ucs1 => matches!(objective, Objective::Ucs(_)),
            Self::Ucs2 => objective.is_defense(),
            Self::Ucs3 => objective.is_conquest(),
            Self::Ucs4 => matches!(objective, Objective::Siege(_)),
            Self::Ucs6 => matches!(objective, Objective::Ucs6(_)),
            Self::Ucs7 => matches!(objective, Objective::Ucs7(_)),
            Self::Ucs8 => matches!(objective, Objective::Ucs8(_)),
            Self::Ucs9 => matches!(objective, Objective::Ucs9(_)),
            Self::Ucs10 => matches!(objective, Objective::Ucs10(_)),
            Self::TutorialUcs => matches!(objective, Objective::TutorialUcs(_)),
            Self::TutorialEd3 => matches!(objective, Objective::TutorialEd3(_)),
            Self::Ucs5 => matches!(objective, Objective::Ucs5(_)),
        }
    }

    pub(super) fn turns(self) -> u32 {
        match self {
            Self::Passage | Self::Salvage => 6_000,
            Self::TutorialUcs => 8000,
            Self::TutorialEd3 => 8000,
            Self::Tutorial | Self::Ucs1 => 4000,
            Self::TutorialLc => 8000,
            Self::Ed3 | Self::Ed2 | Self::Lc2 | Self::Lc3 | Self::Lc4 | Self::Lc5 | Self::Lc6 => {
                20_000
            }
            Self::Ed1 | Self::Lc | Self::Ucs2 | Self::Ucs3 => 14_000,
            Self::Ucs4 => 32_000,
            Self::Lc7
            | Self::Lc8
            | Self::Lc9
            | Self::Lc10
            | Self::Ed4
            | Self::Ed5
            | Self::Ed6
            | Self::Ed7
            | Self::Ed8
            | Self::Ed9
            | Self::Ed10
            | Self::Ucs5
            | Self::Ucs6
            | Self::Ucs7
            | Self::Ucs8
            | Self::Ucs9
            | Self::Ucs10 => 80_000,
        }
    }

    pub(super) fn report(
        self,
        run: &mut CampaignRuntime<'_>,
        slot: u32,
        previous: &Session,
    ) -> Result<()> {
        let mission = previous.objective();
        if !self.accepts(previous) {
            return Err(format!("expected a {} result", self.name()).into());
        }
        // Stop at TellCampaign. A final committed turn can include several
        // ticks of padding which must not advance the campaign clock.
        let at = match (slot, mission) {
            (0, Objective::Lc(e)) => e.result_tick(),
            (1, Objective::Lc2(e)) => e.result_tick(),
            (2, Objective::Lc3(e)) => e.result_tick(),
            (3, Objective::Lc4(e)) => e.result_tick(),
            (4, Objective::Lc5(e)) => e.result_tick(),
            (5, Objective::Lc6(e)) => e.result_tick(),
            (6, Objective::Lc7(e)) => e.result_tick(),
            (7, Objective::Lc8(e)) => e.result_tick(),
            (8, Objective::Lc9(e)) => e.result_tick(),
            (9, Objective::Lc10(e)) => e.result_tick(),
            (1, Objective::Ed1(e)) => e.result_tick(),
            (2, Objective::Ed2(e)) => e.result_tick(),
            (3, Objective::Ed3(e)) => e.result_tick(),
            (4, Objective::Ed4(e)) => e.result_tick(),
            (5, Objective::Ed5(e)) => e.result_tick(),
            (6, Objective::Ed6(e)) => e.result_tick(),
            (7, Objective::Ed7(e)) => e.result_tick(),
            (8, Objective::Ed8(e)) => e.result_tick(),
            (9, Objective::Ed9(e)) => e.result_tick(),
            (10, Objective::Ed10(e)) => e.result_tick(),
            (1, Objective::Ucs(route)) => route.result_tick(),
            (2, Objective::Defense(d)) => d.result_tick(),
            (3, Objective::Conquest(c)) => c.result_tick(),
            (4, Objective::Siege(s)) => s.result_tick(),
            (6, Objective::Ucs6(u)) => u.result_tick(),
            (7, Objective::Ucs7(u)) => u.result_tick(),
            (8, Objective::Ucs8(u)) => u.result_tick(),
            (9, Objective::Ucs9(u)) => u.result_tick(),
            (10, Objective::Ucs10(u)) => u.result_tick(),
            (5, Objective::Ucs5(u)) => u.result_tick(),
            _ => return Err("unsupported campaign result".into()),
        }
        .ok_or("the previous mission is still running")?;
        for _ in 0..at {
            run.tick()?;
        }
        let won = mission.complete();
        // The final scripts use status 4 and end immediately, without
        // the regular EndMission event or any transfer of credits.
        if won && matches!(self, Self::Ucs10 | Self::Ed10 | Self::Lc10) {
            run.tell_campaign(slot as i32, 4)?;
            return Ok(());
        }
        if self == Self::Lc4 && !won {
            // The installed script reports the previous slot on defeat.
            run.tell_campaign(2, 2)?;
        } else {
            run.tell_campaign(slot as i32, if won { 1 } else { 2 })?;
        }
        if run.ended() || !won {
            return Err("the campaign ended in defeat".into());
        }
        match self {
            Self::Lc => run.finish_lc(previous.world().credits(Player(1)))?,
            Self::Lc2 => run.finish_lc2(previous.world().credits(Player(1)))?,
            Self::Lc3 => run.finish_lc3(previous.world().credits(Player(1)))?,
            Self::Lc4 => run.finish_lc4(previous.world().credits(Player(1)))?,
            Self::Lc5 => run.finish_lc5(previous.world().credits(Player(1)))?,
            Self::Lc6 => run.finish_lc6(previous.world().credits(Player(1)))?,
            Self::Lc7 => run.finish_lc7(previous.world().credits(Player(1)))?,
            Self::Lc8 => run.finish_lc8(previous.world().credits(Player(1)))?,
            Self::Lc9 => run.finish_lc9(previous.world().credits(Player(1)))?,
            Self::Ed1 => run.finish_ed1()?,
            Self::Ed2 => run.finish_ed2(previous.world().credits(Player(1)))?,
            Self::Ed3 => run.finish_ed3(previous.world().credits(Player(1)))?,
            Self::Ed4 => run.finish_ed4(previous.world().credits(Player(1)))?,
            Self::Ed5 => run.finish_ed5(previous.world().credits(Player(1)))?,
            Self::Ed7 => run.finish_ed7(previous.world().credits(Player(1)))?,
            Self::Ed8 => run.finish_ed8(previous.world().credits(Player(1)))?,
            Self::Ed9 => run.finish_ed9(previous.world().credits(Player(1)))?,
            Self::Ucs3 => run.finish_ucs3(previous.world().credits(Player(1)))?,
            Self::Ucs6 => run.finish_ucs6(previous.world().credits(Player(1)))?,
            Self::Ucs4 => run.finish_ucs4(previous.world().credits(Player(1)))?,
            _ => run.finish_surface(true)?,
        }
        run.advance_to_choice(200)?;
        Ok(())
    }
}

#[test]
#[ignore = "set MOON_WD to installed WDFiles"]
fn installed_air_rosters_match_across_seeds_and_resume() -> Result<()> {
    let wd = std::env::var_os("MOON_WD").unwrap();
    let data = Archive::open(std::path::Path::new(&wd))?;
    let mut checked = Vec::new();
    for surface in Surface::ALL {
        let (m, land) = data.mission(surface.name())?;
        let fresh = surface.start(&data, land.clone(), &m, 12)?;
        if fresh.world().tracks_air_roster() {
            let game = Session::restore(land, &fresh.save())?;
            surface.check_deployment(&data, &m, &game)?;
            checked.push(surface);
        }
    }
    for surface in [
        Surface::Ed3,
        Surface::Ed6,
        Surface::Lc4,
        Surface::Lc5,
        Surface::Lc6,
        Surface::Ucs8,
        Surface::Ucs9,
    ] {
        assert!(checked.contains(&surface), "{surface:?}");
    }
    assert!(checked.contains(&Surface::Ed7));
    assert!(checked.contains(&Surface::Ed10));
    assert!(checked.contains(&Surface::Ucs7));
    assert!(checked.contains(&Surface::Ucs1));
    assert!(checked.contains(&Surface::Ucs10));
    Ok(())
}

#[test]
#[ignore = "set MOON_WD to installed WDFiles"]
fn installed_ed3_rejects_swapped_reinforcement_entries() -> Result<()> {
    let wd = std::env::var_os("MOON_WD").unwrap();
    let data = Archive::open(std::path::Path::new(&wd))?;
    let surface = Surface::Ed3;
    let (mission, land) = data.mission(surface.name())?;
    let mut save = surface.start(&data, land.clone(), &mission, 12)?.save();
    // Both locations are legal tiles. Swap the future raid and repair
    // crew entries in the objective, leaving the world intact.
    let mut entries = Vec::new();
    for n in [7, 9] {
        let at = mission.point(n).unwrap();
        entries.extend(at.x.to_le_bytes());
        entries.extend(at.y.to_le_bytes());
    }
    let at = save
        .windows(entries.len())
        .position(|v| v == entries)
        .unwrap();
    save[at..at + entries.len()].rotate_left(entries.len() / 2);
    let (payload, sum) = save.split_last_chunk_mut::<8>().unwrap();
    sum.copy_from_slice(&moon2510::session::checksum(payload).to_le_bytes());
    let game = Session::restore(land, &save)?;
    let error = surface
        .check_deployment(&data, &mission, &game)
        .unwrap_err();
    assert!(error.to_string().contains("ED3 route"), "{error}");
    Ok(())
}
