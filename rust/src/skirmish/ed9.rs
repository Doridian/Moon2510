//! Escort the two registered radar vehicles. Once the incoming
//! constructor is released, route it to the neutral headquarters.
use crate::objective::Ed9;
use crate::world::{Command, Player, World};
const ED: Player = Player(1);
const ENEMY: Player = Player(0);
pub fn ed9_orders(w: &World, player: Player, m: Ed9) -> Vec<Command> {
    if !m.may_order(player) || m.outcome().is_some() {
        return vec![];
    }
    let mut orders = vec![];
    let mut spare = Vec::new();
    if player == ED {
        if m.enabled()[2] {
            spare = super::ed8::capture(w, &mut orders, w.ed9_point(2).into_iter());
        } else if let Some(at) = w.ed9_point(25) {
            for (i, id) in w.ed9_radars().into_iter().enumerate() {
                let Some(u) = id.and_then(|id| w.unit(id)) else {
                    continue;
                };
                if !w.ed9_positioned()[i] && u.command().is_none() {
                    let mut to = at;
                    to.x = at.x.saturating_add(i as u16);
                    orders.push(Command::Move { unit: u.id(), to });
                }
            }
        }
    }
    let targets = w
        .visible_units(player)
        .filter(|u| w.hostile(player, u.player()))
        .collect::<Vec<_>>();
    for u in w
        .units()
        .filter(|u| u.player() == player && u.weapon_damage().is_some())
    {
        let unit = u.id();
        if let Some(e) = targets
            .iter()
            .filter(|e| u.can_attack(e))
            .filter(|e| player == ENEMY || e.weapon_damage().is_some() || m.enabled()[2])
            .min_by_key(|e| (u.firing_gap(e), e.weapon_damage().is_none(), e.id()))
        {
            let c = Command::Attack {
                unit,
                target: e.id(),
            };
            if u.command() != Some(c) {
                orders.push(c);
            }
        }
    }
    if !spare.is_empty() {
        super::haul_ore(w, spare, &mut orders);
    }
    orders
}
#[cfg(test)]
mod tests {
    use super::*;
    use crate::archive::Archive;
    use crate::objective::Objective;
    use crate::session::Session;
    use crate::turns::{Host, MachineId, OrderSource};
    use std::io;

    #[test]
    #[ignore = "set MOON_WD to local WDFiles and run in release mode"]
    fn installed_ed9_assault() -> io::Result<()> {
        let dir = std::env::var_os("MOON_WD").unwrap();
        let data = Archive::open(std::path::Path::new(&dir))?;
        let (mission, land) = data.mission("!ds_edmission9")?;
        let params = data.parameters()?;
        for fog in [true, false] {
            let mut game = Session::ed9(land.clone(), &mission, &params, &data, 12)?;
            if fog {
                game = game.with_fog()?;
            }
            let mut prev = (false, false);
            while !game.finished() && game.world().tick() < 40_000 {
                let Objective::Ed9(m) = game.objective() else {
                    unreachable!()
                };
                let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
                for p in [ENEMY, ED, Player(2)] {
                    let mut source =
                        OrderSource::new(MachineId(p.0), game.next_sequences()[usize::from(p.0)])
                            .unwrap();
                    for cmd in ed9_orders(game.world(), p, m) {
                        if let Command::Attack { target, .. } = cmd {
                            assert!(
                                game.world()
                                    .visible_unit(p, game.world().unit(target).unwrap())
                            );
                        }
                        host.submit(source.issue(cmd).unwrap()).unwrap();
                    }
                }
                game.advance(host.seal().unwrap())?;
                let Objective::Ed9(m) = game.objective() else {
                    unreachable!()
                };
                let w = game.world();
                let now = (m.controls(), m.enabled()[2]);
                if now != prev || game.finished() || w.tick().is_multiple_of(2500) {
                    eprintln!(
                        "ED9 fog={fog} t={} {now:?} armies {:?} {:?} {:?} goals {:?}",
                        w.tick(),
                        w.conquest_counts(ENEMY),
                        w.conquest_counts(ED),
                        w.conquest_counts(Player(2)),
                        m.goals()
                    );
                    let checkpoint = game.save();
                    game = Session::restore(land.clone(), &checkpoint)?;
                    assert!(game.save() == checkpoint);
                    prev = now;
                }
            }
            let Objective::Ed9(m) = game.objective() else {
                unreachable!()
            };
            eprintln!("ED9 fog={fog} result at {:?}", m.result_tick());
            assert_eq!(m.outcome(), Some(true));
            assert_eq!(m.result_tick(), Some(4794));
        }
        Ok(())
    }
}
