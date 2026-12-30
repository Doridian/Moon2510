//! ED7 supplies seven mines at (1..=7, 4). Only the first three reach
//! column zero. Their work begins during the briefing, before any orders.
use super::*;

const FIRST: Pos = Pos { x: 0, y: 1 };
const NEXT: Pos = Pos { x: 0, y: 2 };

fn field(first: u8, next: u8, capacity: u16) -> (World, [UnitId; 3]) {
    let land = Land::flat(32, 32)
        .unwrap()
        .with_deposit(FIRST.x, FIRST.y, first)
        .with_deposit(NEXT.x, NEXT.y, next);
    let w = tests::start_on(land, capacity).world().clone();
    let ids = shared_mines(&w);
    (w, ids)
}

fn shared_mines(w: &World) -> [UnitId; 3] {
    [1, 2, 3].map(|x| {
        let mine = w.unit_at(Pos { x, y: 4 }).unwrap();
        assert_eq!(mine.building(), Some(Building::Mine));
        mine.id()
    })
}

// The first vein runs out during the second mine's partial extraction.
// The third mine must spend another full cycle on the untouched vein.
pub(super) fn check_fortification(w: &World) {
    let (ground, progress) = match w.tick() {
        155 => ([11, 5], [(155, 0); 3]),
        160 => ([0, 5], [(160, 8), (160, 3), (0, 0)]),
        165 => ([0, 5], [(165, 8), (165, 3), (5, 0)]),
        320 => ([0, 0], [(192, 8), (192, 3), (160, 5)]),
        355 | 1000 => ([0, 0], [(192, 8), (192, 3), (192, 5)]),
        _ => unreachable!(),
    };
    assert_eq!([FIRST, NEXT].map(|p| w.resources(p)), ground);
    assert_eq!(
        shared_mines(w).map(|id| w.ed_mining_at(id)),
        progress.map(Some)
    );
}

fn advance(w: &mut World, ticks: u16) {
    for _ in 0..ticks {
        w.step().unwrap();
    }
}

fn resume(w: &World) -> World {
    let bytes = w.snapshot();
    let restored = World::restore(w.land().clone(), &bytes).unwrap();
    assert_eq!(restored.snapshot(), bytes);
    restored
}

#[test]
fn shared_vein_pays_out_in_id_order_and_loser_restarts_on_the_next_vein() {
    let (mut w, [a, b, c]) = field(11, 5, 500);
    advance(&mut w, 159);
    for id in [a, b, c] {
        assert_eq!(w.ed_mining_at(id), Some((159, 0)));
    }
    let mut restored = resume(&w);
    w.step().unwrap();
    restored.step().unwrap();
    assert_eq!(w.snapshot(), restored.snapshot());
    assert_eq!(w.resources(FIRST), 0);
    assert_eq!(w.resources(NEXT), 5);
    assert_eq!(w.ed_mining_at(a), Some((160, 8)));
    assert_eq!(w.ed_mining_at(b), Some((160, 3)));
    assert_eq!(w.ed_mining_at(c), Some((0, 0)));

    let mut w = resume(&w);
    advance(&mut w, 159);
    assert_eq!(w.ed_mining_at(a), Some((192, 8)));
    assert_eq!(w.ed_mining_at(b), Some((192, 3)));
    assert_eq!(w.ed_mining_at(c), Some((159, 0)));
    assert_eq!(w.resources(NEXT), 5);
    w.step().unwrap();
    assert_eq!(w.resources(NEXT), 0);
    assert_eq!(resume(&w).ed_mining_at(c), Some((160, 5)));
    for id in [a, b, c] {
        let at = w.unit(id).unwrap().pos();
        assert_eq!(w.mine_deposit(at), None);
        assert!(w.mine_available(at));
    }
}

#[test]
fn restore_rejects_mine_target_skipping_a_nonempty_vein() {
    let (mut w, [_, _, c]) = field(11, 5, 500);
    let (mut later, _) = field(0, 5, 500);
    advance(&mut w, 159);
    advance(&mut later, 159);
    let at = w.unit(c).unwrap().pos();
    assert_eq!(w.resources(FIRST), 11);
    assert_eq!(w.mine_deposit(at), Some(FIRST));
    assert_eq!(later.mine_deposit(at), Some(NEXT));
    assert_eq!(w.ed_mining_at(c), Some((159, 0)));
    assert_eq!(w.ed_mining_at(c), later.ed_mining_at(c));
    // Change only C's target. Both veins are within reach, but no mine
    // could have skipped FIRST while its original eleven ore remain.
    let mut forged = resume(&w);
    forged.ed_mines.insert(c, later.ed_mines[&c]);
    assert!(World::restore(w.land().clone(), &forged.snapshot()).is_err());
}

#[test]
fn blackout_preserves_the_exhausted_target_across_restore() {
    // A single surviving plant can run 25 factories, 4 bases and one
    // mine. The others are still committed to FIRST when it runs dry.
    let (mut w, [a, b, c]) = field(3, 8, 25 * 30 + 4 * 10 + 15);
    advance(&mut w, 159);
    for unit in w.units.values_mut() {
        if unit.is_power_plant() && unit.pos().x != 1 {
            unit.hp = 0;
        }
    }
    w.step().unwrap();
    assert!(w.powered(a));
    assert_eq!(w.ed_mining_at(a), Some((160, 3)));
    assert_eq!(w.resources(FIRST), 0);
    for id in [b, c] {
        assert!(!w.powered(id));
        assert_eq!(w.ed_mining_at(id), Some((159, 0)));
    }
    let mut w = resume(&w);
    // Free the 30 power needed by both stalled mines. Neither may
    // transfer its 159 completed ticks to the untouched second vein.
    let factory = w.unit_at(Pos { x: 1, y: 2 }).unwrap().id();
    w.units.get_mut(&factory).unwrap().hp = 0;
    w.step().unwrap();
    for id in [b, c] {
        assert!(w.powered(id));
        assert_eq!(w.ed_mining_at(id), Some((0, 0)));
    }
    assert_eq!(w.resources(NEXT), 8);
    w.step().unwrap();
    for id in [b, c] {
        assert_eq!(w.ed_mining_at(id), Some((1, 0)));
    }
}

#[test]
fn destroying_a_loaded_mine_loses_only_its_own_load() {
    let (mut w, [a, b, c]) = field(11, 0, 500);
    advance(&mut w, 160);
    assert_eq!(w.ed_mining_at(a), Some((160, 8)));
    assert_eq!(w.ed_mining_at(b), Some((160, 3)));
    assert_eq!(w.ed_mining_at(c), Some((0, 0)));
    w.units.get_mut(&a).unwrap().hp = 0;
    w.step().unwrap();
    assert_eq!(w.ed_mining_at(a), None);
    assert_eq!(w.ed_mining_at(b), Some((161, 3)));
    let mut w = resume(&w);
    advance(&mut w, 31);
    assert_eq!(w.resources(FIRST), 0);
    assert_eq!(resume(&w).ed_mining_at(b), Some((192, 3)));
    assert!(w.mine_available(w.unit(b).unwrap().pos()));
    assert!(!w.mine_available(w.unit(c).unwrap().pos()));
    assert_eq!(w.income(HUMAN), 0);
}
