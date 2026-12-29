//! The ED army and the human player share a common enemy.
use super::{Land, Layer, Mission, Parameters, Pos, Roster, Session, invalid};
use crate::{archive::Archive, eco::ucs9};
use std::io;

impl Session {
    pub fn ucs9(
        land: Land,
        mission: &Mission,
        params: &Parameters,
        data: &Archive,
        seed: u64,
    ) -> io::Result<Self> {
        Self::ucs9_with_roster(land, mission, params, data, seed).map(|(game, _)| game)
    }

    pub fn ucs9_with_roster(
        land: Land,
        mission: &Mission,
        params: &Parameters,
        data: &Archive,
        seed: u64,
    ) -> io::Result<(Self, Roster)> {
        mission.validate_land(&land)?;
        let point = |n| {
            mission
                .point(n)
                .filter(|p| p.layer == Layer::Surface)
                .map(|p| Pos { x: p.x, y: p.y })
                .ok_or_else(|| invalid(format!("missing UCS9 surface point {n}")))
        };

        let points = [point(21)?, point(22)?, point(30)?, point(31)?, point(32)?];
        let report = ucs9::opening(&data.script("ls_ucs_m09")?, mission, params, data)?;
        if report.funding != [(1, 20000), (2, 500000), (5, 9999999)].into()
            || report.spawns[0].at
                != mission
                    .point(20)
                    .ok_or_else(|| invalid("missing UCS9 commander"))?
        {
            return Err(invalid("unexpected UCS9 setup"));
        }
        let (world, roster) = super::ucs8::alliance(
            land,
            mission,
            params,
            data,
            seed,
            &report.spawns[0],
            super::ucs8::Alliance::Ed,
        )?;
        let profiles = super::ucs8::raiders(params)?;
        let mut kit = params.conquest_kit()?;
        kit.vehicle = params.ucs5_guard()?;
        let game = Self::start_ucs9(world, kit, profiles, points, super::ucs8::launcher(params)?)?;
        Ok((game, roster))
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::world::Player;
    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_ucs9_commanders() -> io::Result<()> {
        let dir = std::env::var_os("MOON_WD").unwrap();
        let data = Archive::open(std::path::Path::new(&dir))?;
        let (mission, land) = data.mission("!ds_ucsmission9")?;
        let (game, roster) =
            Session::ucs9_with_roster(land, &mission, &data.parameters()?, &data, 12)?;
        let w = game.world();
        assert_eq!(roster.len(), 362);
        assert!(w.units().map(|u| u.id()).eq(roster.iter().map(|r| r.0)));
        assert!(w.units().last().unwrap().is_builder());
        assert_eq!(w.conquest_counts(Player(1)), (2, 0));
        assert_eq!(w.conquest_counts(Player(0)), (34, 199));
        assert_eq!(w.conquest_counts(Player(2)), (30, 97));
        assert_eq!(
            [0, 1, 2].map(|p| w
                .units()
                .filter(|u| u.player() == Player(p) && u.is_aircraft())
                .count()),
            [10, 0, 4]
        );
        let bytes = game.save();
        assert_eq!(Session::restore(w.land().clone(), &bytes)?.save(), bytes);
        Ok(())
    }
}
