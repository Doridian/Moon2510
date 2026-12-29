//! ED, LC and the human UCS player share a common enemy.
use super::{Land, Layer, Mission, Parameters, Pos, Roster, Session, invalid};
use crate::{archive::Archive, eco::ucs10};
use std::io;

impl Session {
    pub fn ucs10(
        land: Land,
        mission: &Mission,
        params: &Parameters,
        data: &Archive,
        seed: u64,
    ) -> io::Result<Self> {
        Self::ucs10_with_roster(land, mission, params, data, seed).map(|(game, _)| game)
    }

    pub fn ucs10_with_roster(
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
                .ok_or_else(|| invalid(format!("missing UCS10 surface point {n}")))
        };

        let points = [point(10)?, point(11)?, point(1)?, point(2)?, point(3)?];
        let report = ucs10::opening(&data.script("ls_ucs_m10")?, mission, params, data)?;
        if report.funding != [(1, 40000), (2, 500000), (3, 500000), (5, 9999999)].into() {
            return Err(invalid("unexpected UCS10 setup"));
        }
        let (world, roster) = super::ucs8::alliance(
            land,
            mission,
            params,
            data,
            seed,
            &report.spawns[0],
            super::ucs8::Alliance::Both,
        )?;
        let profiles = super::ucs8::raiders(params)?;
        let mut kit = params.conquest_kit()?;
        kit.vehicle = params.ucs5_guard()?;
        let game = Self::start_ucs10(world, kit, profiles, points, super::ucs8::launcher(params)?)?;
        Ok((game, roster))
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::world::Player;
    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_ucs10_commanders() -> io::Result<()> {
        let dir = std::env::var_os("MOON_WD").unwrap();
        let data = Archive::open(std::path::Path::new(&dir))?;
        let (mission, land) = data.mission("!ds_ucsmission10")?;
        let (game, roster) =
            Session::ucs10_with_roster(land, &mission, &data.parameters()?, &data, 12)?;
        let w = game.world();
        assert_eq!(roster.len(), 1044);
        assert!(w.units().map(|u| u.id()).eq(roster.iter().map(|r| r.0)));
        assert!(w.units().last().unwrap().is_builder());
        assert_eq!(w.conquest_counts(Player(1)), (26, 77));
        assert_eq!(w.conquest_counts(Player(0)), (86, 671));
        assert_eq!(w.conquest_counts(Player(2)), (6, 59));
        assert_eq!(w.conquest_counts(Player(3)), (9, 110));
        assert_eq!(game.next_sequences().len(), 4);
        assert!(w.hostile(Player(3), Player(0)));
        assert!(!w.hostile(Player(3), Player(1)));
        assert!(!w.hostile(Player(2), Player(3)));
        assert_eq!(
            w.units()
                .filter(|u| u.player() == Player(1) && u.is_factory())
                .count(),
            15
        );
        assert_eq!(
            w.units()
                .filter(|u| u.player() == Player(1) && u.is_power_plant())
                .count(),
            7
        );
        assert_eq!(
            [0, 1, 2, 3].map(|p| w
                .units()
                .filter(|u| u.player() == Player(p) && u.is_aircraft())
                .count()),
            [35, 6, 6, 9]
        );
        let bytes = game.save();
        assert_eq!(Session::restore(w.land().clone(), &bytes)?.save(), bytes);
        Ok(())
    }
}
