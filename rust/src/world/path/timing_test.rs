use super::*;
use crate::land::Land;
use crate::world::{Combat, Command, Travel};

const FROM: Pos = Pos { x: 6, y: 7 };
const TO: Pos = Pos { x: 8, y: 7 };

fn crossing(rough: u16, block_north: bool) -> Vec<(u64, Pos)> {
    // Four rows of paired rough corners paint exactly three rough
    // cells at (7, 6..=8). Kind 2 wins the ties on the surrounding rim.
    const TERRAIN: usize = 32 + 3 * 256;
    let mut bytes = vec![0; 32 + 7 * 256 + 4];
    bytes[0] = 16;
    bytes[4] = 16;
    bytes[TERRAIN..TERRAIN + 256].fill(2);
    for y in 6..=9 {
        let i = TERRAIN + 16 * y + 7;
        bytes[i..i + 2].fill(5);
    }
    let mut w = World::new(Land::parse(&bytes, None).unwrap(), 12);
    let profile = Combat {
        travel: Travel::Vehicle { straight: 4, rough },
        ..Combat::STOCK
    };
    let owner = Player(0);
    let unit = w.spawn_profile(owner, FROM, profile, 100).unwrap();
    let obstacle = if block_north {
        Pos { x: 7, y: 6 }
    } else {
        Pos { x: 13, y: 13 }
    };
    w.spawn(Player(1), obstacle).unwrap();
    w.issue(owner, Command::Move { unit, to: TO }).unwrap();
    let occupied = w.known_obstacles(owner, Layer::Surface, false, |_| false);
    let plan = w.travel_search(w.unit(unit).unwrap(), &occupied, |at| at == TO);
    let mut moves = Vec::new();
    while w.tick() < 20 && w.unit(unit).unwrap().command().is_some() {
        let before = w.unit(unit).unwrap().pos();
        w.step().unwrap();
        let after = w.unit(unit).unwrap().pos();
        if after != before {
            moves.push((w.tick(), after));
        }
    }
    assert_eq!(w.unit(unit).unwrap().pos(), TO);
    assert_eq!(plan, Some((moves[0].1, TO)));
    moves
}

#[test]
fn two_steps_or_four_depend_on_the_rough_exit_time() {
    // Each clear diagonal takes floor(4 * 11 / 8) = 5. The symmetric
    // detours cost 18 ticks; the direct route costs 4 plus the rough exit.
    assert_eq!(crossing(13, false), [(4, Pos { x: 7, y: 7 }), (17, TO)]);
    // Equal elapsed time keeps the route with fewer steps.
    assert_eq!(crossing(14, false), [(4, Pos { x: 7, y: 7 }), (18, TO)]);
    assert_eq!(
        crossing(15, false),
        [
            (4, Pos { x: 6, y: 6 }),
            (9, Pos { x: 7, y: 5 }),
            (14, Pos { x: 8, y: 6 }),
            (18, TO),
        ]
    );
}

#[test]
fn occupied_corner_rules_out_the_preferred_northern_detour() {
    // The guard occupies neither endpoint of either northern diagonal.
    assert_eq!(
        crossing(15, true),
        [
            (4, Pos { x: 6, y: 8 }),
            (9, Pos { x: 7, y: 9 }),
            (14, Pos { x: 8, y: 8 }),
            (18, TO),
        ]
    );
}
