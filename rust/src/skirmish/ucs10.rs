//! Build a force before the Golan reinforcements land.
use crate::objective::Ucs10;
use crate::world::{Command, Player, World};
#[cfg(test)]
const HUMAN: Player = Player(1);

pub fn ucs10_orders(w: &World, player: Player, mission: Ucs10) -> Vec<Command> {
    if !mission.may_order(player) || mission.outcome().is_some() {
        return vec![];
    }
    super::ucs9::coalition_orders(w, player)
}

#[cfg(test)]
mod tests {
    const GOLAN: Player = Player(0);
    const ED: Player = Player(2);
    use super::*;
    use crate::{
        archive::Archive,
        objective::Objective,
        session::Session,
        turns::{Host, MachineId, OrderSource},
    };

    #[test]
    #[ignore = "set MOON_WD to local WDFiles and run in release mode"]
    fn installed_ucs10_assault() -> std::io::Result<()> {
        let dir = std::env::var_os("MOON_WD").unwrap();
        let data = Archive::open(std::path::Path::new(&dir))?;
        let (mission, land) = data.mission("!ds_ucsmission10")?;
        let params = data.parameters()?;
        for fog in [true, false] {
            let mut game = Session::ucs10(land.clone(), &mission, &params, &data, 12)?;
            if fog {
                game = game.with_fog()?;
            }

            while !game.finished() && game.world().tick() <= 90100 {
                let Objective::Ucs10(m) = game.objective() else {
                    unreachable!()
                };
                let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
                for p in [GOLAN, HUMAN, ED, Player(3)] {
                    let mut source =
                        OrderSource::new(MachineId(p.0), game.next_sequences()[usize::from(p.0)])
                            .unwrap();
                    let commands = ucs10_orders(game.world(), p, m);
                    for cmd in commands {
                        assert!(m.may_order(p));
                        if let Command::Harvest { at, .. } = cmd {
                            assert!(game.world().visible(p, at));
                        }
                        if let Command::Attack { target, .. } = cmd {
                            let w = game.world();
                            let enemy = w.unit(target).unwrap();
                            assert!(w.visible_unit(p, enemy));
                        }
                        host.submit(source.issue(cmd).unwrap()).unwrap();
                    }
                }
                game.advance(host.seal().unwrap())?;
                if matches!(game.world().tick(), 805 | 810 | 6000 | 12000) {
                    let bytes = game.save();
                    game = Session::restore(land.clone(), &bytes)?;
                    assert_eq!(bytes, game.save());
                }
            }
            assert!(
                game.objective().complete(),
                "fog {fog}: {:?}",
                game.objective()
            );
        }
        Ok(())
    }
}
