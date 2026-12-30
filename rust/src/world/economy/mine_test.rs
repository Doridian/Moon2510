use super::refinery_test::{
    MINE, PLANT, VEIN, advance, build, completed_mine, destroy, mine_on, resume,
};
use super::*;

#[test]
fn extraction_scans_the_three_tile_square_by_column_then_row() {
    let corner = Pos { x: 10, y: 8 };
    let land = Land::flat(32, 32)
        .unwrap()
        .with_deposit(9, 11, 70)
        .with_deposit(10, 7, 71)
        .with_deposit(10, 14, 4)
        .with_deposit(corner.x, corner.y, 3)
        .with_deposit(VEIN.x, VEIN.y, 11);
    let mut w = mine_on(land);
    assert_eq!(w.mine_deposit(MINE), Some(corner));
    advance(&mut w, 160);
    assert_eq!(w.ed_mining(), Some((160, 3)));
    assert_eq!(w.resources(corner), 0);
    assert_eq!(w.resources(VEIN), 11);
    assert_eq!(resume(&w).mine_deposit(MINE), Some(Pos { x: 10, y: 14 }));
}

#[test]
fn mine_search_accepts_underwater_ore_and_clips_at_the_map_edge() {
    let w = mine_on(Land::arena().with_deposit(10, 5, 8).with_deposit(0, 0, 1));
    let wet = Pos { x: 10, y: 5 };
    assert!(!w.standable(wet));
    assert_eq!(w.mine_deposit(Pos { x: 13, y: 8 }), Some(wet));
    assert_eq!(w.mine_deposit(Pos { x: 2, y: 1 }), Some(Pos { x: 0, y: 0 }));
}

#[test]
fn power_loss_on_either_boundary_delays_that_transition() {
    for (tick, after) in [(159, (160, 8)), (191, (192, 8))] {
        let mut w = completed_mine();
        advance(&mut w, tick);
        let before = w.ed_mining();
        let vein = w.resources(VEIN);
        destroy(&mut w, Building::PowerPlant);
        advance(&mut w, 50);
        let mut w = resume(&w);
        build(&mut w, Building::PowerPlant, PLANT);
        assert_eq!(w.ed_mining(), before);
        assert_eq!(w.resources(VEIN), vein);
        w.step().unwrap();
        assert_eq!(w.ed_mining(), Some(after));
        assert_eq!(w.resources(VEIN), 3);
    }
}

#[test]
fn destruction_before_extraction_does_not_charge_a_lost_load() {
    let mut w = completed_mine();
    advance(&mut w, 159);
    destroy(&mut w, Building::Mine);
    assert_eq!(w.ed_losses.mined, 0);
    assert_eq!(w.resources(VEIN), 11);
    let mut w = resume(&w);
    build(&mut w, Building::Mine, MINE);
    advance(&mut w, 159);
    assert_eq!(w.resources(VEIN), 11);
    w.step().unwrap();
    assert_eq!(resume(&w).ed_mining(), Some((160, 8)));
}

fn rejected(w: &World) {
    assert!(World::restore(w.land().clone(), &w.snapshot()).is_err());
}

#[test]
fn restore_checks_mine_time_load_size_and_losses_against_completed_sites() {
    let mut w = completed_mine();
    let id = w.ore_sites().find(|s| s.1 == Building::Mine).unwrap().0;
    w.ed_mines.insert(
        id,
        Mine {
            progress: 159,
            target: Some(VEIN),
            ore: 0,
        },
    );
    rejected(&w);
    w.ed_mines.clear();
    advance(&mut w, 160);
    for (progress, ore) in [(159, 8), (160, 0), (160, 3), (192, 8), (193, 8)] {
        let mut early = w.clone();
        early.ed_mines.get_mut(&id).unwrap().progress = progress;
        early.ed_mines.get_mut(&id).unwrap().ore = ore;
        rejected(&early);
    }
    // The ore and elapsed time balance, but the only mine is still alive.
    let mut lost = w.clone();
    lost.ed_losses.mine(lost.ed_mines.remove(&id));
    rejected(&lost);
    destroy(&mut w, Building::Mine);
    assert_eq!(resume(&w).ed_losses.mined, 1);
    w.ed_losses.mined = 0;
    rejected(&w);
}
