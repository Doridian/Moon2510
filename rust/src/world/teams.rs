//! Immutable skirmish sides. Player IDs remain command and economy owners.
//! The roster includes eliminated slots so an in-flight shot keeps its side.
use super::{Error, Order, Player, World};

#[derive(Clone, Debug)]
pub(super) struct Teams {
    ids: [u8; 16],
    masks: [u16; 16],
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
        Ok(Self { ids, masks })
    }

    pub(super) fn write(&self, bytes: &mut Vec<u8>, participants: u16) {
        bytes.extend(&self.ids[..participants.count_ones() as usize]);
    }

    fn includes(&self, a: Player, b: Player) -> bool {
        self.ids
            .get(usize::from(a.0))
            .is_some_and(|team| Some(team) == self.ids.get(usize::from(b.0)))
    }
}

impl World {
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
        let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
        let attacker = |effect| Combat {
            weapon: Some(Weapon {
                effect,
                damage: 100,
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
        assert!(w.unit(unit).is_none());
        assert_eq!(w.winner(), Some(GOLD));
        assert_eq!(w.winning_team(), Some(1));
    }
}
