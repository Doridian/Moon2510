//! Immutable skirmish sides. Player IDs remain command and economy owners.
//! The roster includes eliminated slots so an in-flight shot keeps its side.
use super::{Error, Order, Player, World};

#[derive(Clone, Debug)]
pub(super) struct Teams {
    ids: [u8; 16],
    masks: [u16; 16],
    // Receipts minus payments. The initial wallets and all ore on a
    // skirmish map together fit in i32. Repeated gifts never inflate it.
    net: [i32; 16],
}

impl Teams {
    pub(super) fn new(participants: u16, teams: &[u8]) -> Result<Self, Error> {
        if !(2..=16).contains(&teams.len())
            || participants != u16::MAX >> (16 - teams.len())
            || teams.iter().all(|&t| t == teams[0])
        {
            return Err(Error::InvalidTeams);
        }
        let mut ids = [0; 16];
        ids[..teams.len()].copy_from_slice(teams);
        let mut masks = [0; 16];
        for (slot, &team) in teams.iter().enumerate() {
            *masks
                .get_mut(usize::from(team))
                .ok_or(Error::InvalidTeams)? |= 1 << slot;
        }
        Ok(Self {
            ids,
            masks,
            net: [0; 16],
        })
    }

    pub(super) fn write(&self, bytes: &mut Vec<u8>, participants: u16) {
        let n = participants.count_ones() as usize;
        bytes.extend(&self.ids[..n]);
        for amount in &self.net[..n] {
            bytes.extend(amount.to_le_bytes());
        }
    }

    pub(super) fn read(
        participants: u16,
        input: &mut super::snapshot::Reader<'_>,
    ) -> Result<Self, Error> {
        let n = participants.count_ones() as usize;
        let mut ids = [0; 16];
        for id in &mut ids[..n] {
            *id = input.take::<1>()?[0];
        }
        let mut teams = Self::new(participants, &ids[..n]).map_err(|_| Error::InvalidSnapshot)?;
        let mut totals = [0i64; 16];
        for (&id, amount) in ids[..n].iter().zip(&mut teams.net) {
            *amount = i32::from_le_bytes(input.take()?);
            totals[usize::from(id)] += i64::from(*amount);
        }
        if totals != [0; 16] {
            return Err(Error::InvalidSnapshot);
        }
        Ok(teams)
    }

    pub(super) fn net(&self, slot: usize) -> i32 {
        self.net[slot]
    }

    fn includes(&self, a: Player, b: Player) -> bool {
        self.ids
            .get(usize::from(a.0))
            .is_some_and(|team| Some(team) == self.ids.get(usize::from(b.0)))
    }
}

impl World {
    /// Eligibility only. Earlier orders in a turn can change the balance.
    pub fn can_give(&self, from: Player, to: Player) -> bool {
        from != to
            && self.team(from).is_some()
            && !self.hostile(from, to)
            && self.units().any(|u| u.player == from)
            && self.units().any(|u| u.player == to)
    }

    // PlayerPart::send_money caps the transfer when the order executes.
    // Record only the net change. A gift is never counted as mined ore.
    pub(super) fn give(&mut self, from: Player, to: Player, amount: u32) -> Result<(), Error> {
        if amount == 0 || !self.can_give(from, to) {
            return Err(Error::InvalidGift);
        }
        let src = usize::from(from.0);
        let dst = usize::from(to.0);
        let paid = amount.min(self.credits[src]);
        if paid == 0 {
            return Err(Error::InsufficientCredits);
        }
        let delta = i32::try_from(paid).map_err(|_| Error::InvalidGift)?;
        let teams = self.teams.as_mut().ok_or(Error::InvalidGift)?;
        let debit = teams.net[src]
            .checked_sub(delta)
            .ok_or(Error::InvalidGift)?;
        let credit = teams.net[dst]
            .checked_add(delta)
            .ok_or(Error::InvalidGift)?;
        let received = self.credits[dst]
            .checked_add(paid)
            .ok_or(Error::InvalidGift)?;
        self.credits[src] -= paid;
        self.credits[dst] = received;
        teams.net[src] = debit;
        teams.net[dst] = credit;
        Ok(())
    }

    pub(crate) fn set_teams(&mut self, ids: &[u8]) -> Result<(), Error> {
        if self.tick != 0
            || self.teams.is_some()
            || !(self.generic_skirmish() || self.builder_skirmish())
        {
            return Err(Error::InvalidTeams);
        }
        let teams = Teams::new(self.participants, ids)?;
        if self.units().any(|u| matches!(u.order(), Order::Attack(id) if self.unit(id).is_some_and(|v| teams.includes(u.player, v.player)))) {
            return Err(Error::FriendlyTarget);
        }
        self.teams = Some(teams);
        self.refresh_vision();
        Ok(())
    }

    pub(crate) fn has_teams(&self) -> bool {
        self.teams.is_some()
    }

    /// Explicit team number for this slot, including after elimination.
    pub fn team(&self, player: Player) -> Option<u8> {
        let teams = self.teams.as_ref()?;
        (self.participants & player.bit().ok()? != 0).then(|| teams.ids[usize::from(player.0)])
    }

    pub(super) fn team_mask(&self, player: Player) -> u16 {
        if let Some(teams) = &self.teams
            && let Some(id) = self.team(player)
        {
            teams.masks[usize::from(id)]
        } else {
            player.bit().unwrap_or(0)
        }
    }

    /// None for free-for-all matches, a draw or a game still in progress.
    pub fn winning_team(&self) -> Option<u8> {
        self.team(self.winner()?)
    }
}

#[cfg(test)]
mod tests {
    use crate::world::*;

    const RED: Player = Player(0);
    const BLUE: Player = Player(1);
    const GOLD: Player = Player(2);

    fn group() -> (World, [UnitId; 3]) {
        let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
        let ids = [GOLD, BLUE, RED].map(|p| {
            w.spawn(
                p,
                Pos {
                    x: 4 + u16::from(p.0),
                    y: 4,
                },
            )
            .unwrap()
        });
        (w, ids)
    }

    #[test]
    fn gifts_balance_per_team_and_cannot_create_ore_income() {
        let game = crate::skirmish::builders(4, 12)
            .unwrap()
            .with_teams(&[1, 3, 1, 3])
            .unwrap();
        let mut w = game.world().clone();
        let give = |to, amount| Command::Give { to, amount };
        let restore = |w: &World| World::restore(w.land().clone(), &w.snapshot());
        let initial = w.snapshot();
        w.issue(RED, give(GOLD, u32::MAX)).unwrap();
        assert_eq!((w.credits(RED), w.credits(GOLD)), (0, 3000));
        assert_eq!(w.income(GOLD), 0);
        let mut w = restore(&w).unwrap();
        assert_eq!(w.issue(RED, give(GOLD, 1)), Err(Error::InsufficientCredits));
        for target in [Player(255), RED, BLUE] {
            assert_eq!(w.issue(RED, give(target, 10)), Err(Error::InvalidGift));
        }
        let reject = |bad: World| assert!(matches!(restore(&bad), Err(Error::InvalidSnapshot)));
        let mut bad = w.clone();
        bad.credits[2] += 1;
        bad.teams.as_mut().unwrap().net[2] += 1;
        reject(bad);
        // Total money is unchanged, but one unit has crossed team lines.
        let mut bad = w.clone();
        bad.credits[2] -= 1;
        bad.credits[1] += 1;
        let net = &mut bad.teams.as_mut().unwrap().net;
        net[2] -= 1;
        net[1] += 1;
        reject(bad);
        let mut bad = w.clone();
        bad.teams.as_mut().unwrap().net[0] -= 1;
        bad.teams.as_mut().unwrap().net[2] += 1;
        bad.credits[2] += 1;
        reject(bad);
        // Cyclic gifts leave no artificial debt or income.
        w.issue(GOLD, give(RED, 1500)).unwrap();
        assert_eq!(w.snapshot(), initial);
    }

    #[test]
    fn factory_draw_counts_gifts_only_from_surviving_allies() {
        let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
        let pos = |x, y| Pos { x, y };
        // Only Red has free exits. Its factories box the other two into
        // opposite corners, so losing Gold cannot open a door for Blue.
        let gold = w.spawn_factory(GOLD, pos(0, 0)).unwrap();
        w.spawn_factory(BLUE, pos(15, 15)).unwrap();
        let red = w.spawn_factory(RED, pos(1, 1)).unwrap();
        for at in [pos(0, 1), pos(1, 0), pos(14, 14), pos(14, 15), pos(15, 14)] {
            w.spawn_factory(RED, at).unwrap();
        }
        w.set_teams(&[0, 1, 0]).unwrap();
        let give = |to, amount| Command::Give { to, amount };
        w.issue(RED, give(GOLD, u32::MAX)).unwrap();
        assert_eq!(w.credits(RED), 0);
        assert!(!w.finished());
        w.step().unwrap();
        let mut live = World::restore(w.land().clone(), &w.snapshot()).unwrap();
        let produce = Command::Produce { unit: red };
        assert_eq!(live.issue(RED, produce), Err(Error::InsufficientCredits));
        live.issue(GOLD, give(RED, VEHICLE_COST)).unwrap();
        live.issue(RED, produce).unwrap();
        for _ in 0..BUILD_TICKS {
            live.step().unwrap();
        }
        assert!(
            live.units()
                .any(|u| u.player() == RED && u.building().is_none())
        );

        // Lose the donor before the return gift. Its balance remains in
        // the ledger but no surviving player can spend it.
        w.units.remove(&gold);
        let lost = World::restore(w.land().clone(), &w.snapshot()).unwrap();
        assert_eq!(lost.credits(GOLD), 2 * STARTING_CREDITS);
        assert!(!lost.can_give(GOLD, RED));
        assert!(lost.finished());
        assert_eq!(lost.winner(), None);
    }

    #[test]
    fn elimination_closes_both_ends_of_a_gift_but_keeps_its_history() {
        let (mut w, [ally, _, _]) = group();
        w.set_teams(&[7, 3, 7]).unwrap();
        w.issue(
            RED,
            Command::Give {
                to: GOLD,
                amount: 25,
            },
        )
        .unwrap();
        assert!(w.can_give(RED, GOLD));
        w.tick = 1;
        w.units.remove(&ally);
        let mut w = World::restore(w.land().clone(), &w.snapshot()).unwrap();
        assert_eq!(w.credits(GOLD), 525);
        for (from, to) in [(RED, GOLD), (GOLD, RED)] {
            assert!(!w.can_give(from, to));
            assert_eq!(
                w.issue(from, Command::Give { to, amount: 1 }),
                Err(Error::InvalidGift)
            );
        }
    }

    #[test]
    fn team_rosters_are_complete_immutable_and_checked_during_restore() {
        let (mut w, _) = group();
        let opening = w.snapshot();
        for bad in [&[0, 1][..], &[1, 1, 1], &[0, 1, 16], &[0, 1, 0, 1]] {
            assert_eq!(w.set_teams(bad), Err(Error::InvalidTeams));
            assert_eq!(w.snapshot(), opening);
        }
        w.set_teams(&[15, 7, 15]).unwrap();
        assert_eq!(w.set_teams(&[0, 1, 1]), Err(Error::InvalidTeams));
        assert!(w.spawn(Player(3), Pos { x: 8, y: 9 }).is_err());
        assert_eq!(w.team(Player(3)), None);
        assert_eq!(w.team(Player(16)), None);
        let save = w.snapshot();
        let copy = World::restore(w.land().clone(), &save).unwrap();
        assert_eq!(copy.snapshot(), save);
        assert_eq!(copy.team_mask(GOLD), 0b101);
        // Team IDs follow the version, tick, RNG, last ID, participants and tagged count.
        let offset = 4 + 8 + 4 + 4 + 2 + 4;
        assert_eq!(&save[offset..offset + 3], &[15, 7, 15]);
        for invalid in [[1, 1, 1], [16, 1, 0]] {
            let mut forged = save.clone();
            forged[offset..offset + 3].copy_from_slice(&invalid);
            assert!(matches!(
                World::restore(w.land().clone(), &forged),
                Err(Error::InvalidSnapshot)
            ));
        }
    }

    #[test]
    fn shared_sight_never_confers_control_or_allows_attacking_a_teammate() {
        let (mut w, [ally, enemy, unit]) = group();
        let attack = |target| Command::Attack { unit, target };
        w.issue(RED, attack(ally)).unwrap();
        assert_eq!(w.set_teams(&[3, 1, 3]), Err(Error::FriendlyTarget));
        w.issue(RED, attack(enemy)).unwrap();
        w.set_teams(&[3, 1, 3]).unwrap();
        let save = w.snapshot();
        assert_eq!(w.issue(RED, attack(ally)), Err(Error::FriendlyTarget));
        assert_eq!(
            w.issue(GOLD, Command::Stop { unit }),
            Err(Error::WrongOwner)
        );
        assert_eq!(w.snapshot(), save);
        for _ in 0..40 {
            if w.finished() {
                break;
            }
            w.step().unwrap();
        }
        assert_eq!(w.winning_team(), Some(3));
        assert_eq!(w.winner(), Some(RED));
        let restored = World::restore(w.land().clone(), &w.snapshot()).unwrap();
        assert!(restored.finished());
        assert_eq!(restored.winning_team(), Some(3));
        assert_eq!(restored.team(BLUE), Some(1));
    }

    #[test]
    fn final_enemy_shot_defers_victory_for_both_surviving_allies() {
        // The last shot lands after the survivor earns its first rank.
        final_shot(100, RED);
        final_shot(110, GOLD);
    }

    fn final_shot(damage: u16, winner: Player) {
        let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
        let attacker = |effect| Combat {
            weapon: Some(Weapon {
                effect,
                damage,
                harm: 5,
                burst_hold: Some(0),
                ..Weapon::test_gun()
            }),
            ..Combat::STOCK
        };
        let unit = w
            .spawn_profile(RED, Pos { x: 3, y: 3 }, attacker(Effect::Direct), 100)
            .unwrap();
        let enemy = w
            .spawn_profile(BLUE, Pos { x: 5, y: 3 }, attacker(Effect::Plasma), 100)
            .unwrap();
        w.spawn(GOLD, Pos { x: 8, y: 8 }).unwrap();
        w.set_teams(&[1, 8, 1]).unwrap();
        w.issue(
            RED,
            Command::Attack {
                unit,
                target: enemy,
            },
        )
        .unwrap();
        w.issue(
            BLUE,
            Command::Attack {
                unit: enemy,
                target: unit,
            },
        )
        .unwrap();
        w.step().unwrap();
        assert!(w.unit(enemy).is_none());
        assert!(!w.finished());
        assert_eq!(w.winning_team(), None);
        let mut w = World::restore(w.land().clone(), &w.snapshot()).unwrap();
        // At age three the westbound shot is still on the east boundary.
        for _ in 0..4 {
            assert_eq!(w.winning_team(), None);
            w.step().unwrap();
        }
        assert_eq!(w.unit(unit).map(|u| u.hp()), (winner == RED).then_some(10));
        assert_eq!(w.winner(), Some(winner));
        assert_eq!(w.winning_team(), Some(1));
    }
}
