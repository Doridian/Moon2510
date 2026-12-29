use super::*;
use crate::research::tests::project;

fn resume(q: &Queue, items: &[Research]) -> Queue {
    let b = q.encode();
    let loaded = Queue::decode(&b, items).unwrap_or_else(|err| panic!("{err}: {q:?}"));
    assert_eq!(&loaded, q);
    assert_eq!(b, loaded.encode());
    loaded
}

#[test]
fn grant_unlocks_earlier_work_without_restarting_payment() {
    let mut items = [
        project(0, &[]),
        project(1, &[0]),
        project(2, &[]),
        project(3, &[3]),
    ];
    items[3].race = 3;
    let mut q = Queue::new(1, Mode::Campaign).unwrap();
    q.enqueue(&items, 1).unwrap();
    q.enqueue(&items, 2).unwrap();
    q.hold(0, true);
    let labs = [1, 0, 1, 0];
    let mut wallet = [500; 4];
    q.tick(labs, &mut wallet);
    q.grant(&items, 0).unwrap();
    q.set_enabled(&items, 2, false).unwrap();
    q.set_enabled(&items, 3, false).unwrap();
    q.grant(&items, 3).unwrap();
    q.set_paused(true);
    let mut copy = resume(&q, &items);
    assert_eq!(copy.current().unwrap().id, 2);
    assert_eq!(
        (copy.race(), copy.mode(), copy.labs()),
        (1, Mode::Campaign, labs)
    );
    let mut funds = wallet;
    for i in 0..250 {
        if i == 9 {
            q.set_paused(false);
            copy.set_paused(false)
        }
        assert_eq!(q.tick(labs, &mut wallet), copy.tick(labs, &mut funds));
        copy = resume(&copy, &items);
        assert_eq!(q, copy);
        assert_eq!(funds, wallet);
    }
    assert!(copy.granted().eq(0..4));
}

#[test]
fn changing_labs_holds_and_incomplete_payments_resume_exactly() {
    let mut items = [
        project(0, &[]),
        project(1, &[0]),
        project(2, &[]),
        project(3, &[1]),
    ];
    items[3].campaign_ticks = 139;
    let mut q = Queue::new(1, Mode::Campaign).unwrap();
    q.enqueue(&items, 3).unwrap();
    q.enqueue(&items, 2).unwrap();
    let mut funds = [2, 0, 7, 0];
    for t in 0..180 {
        if t == 45 {
            assert!(q.payment_short());
            q.hold(0, true);
        }
        if t == 80 {
            q.hold(0, false);
        }
        if t == 110 {
            funds[1] = 30;
        }
        q.tick(
            match t {
                0..=49 => [1, 0, 1, 0],
                50..=68 => [0; 4],
                69..=100 => [u16::MAX; 4],
                101..=121 => [0, 1, 0, 0],
                122..=147 => [1, 1, 0, 0],
                _ => [1, 2, 0, 0],
            },
            &mut funds,
        );
        q = resume(&q, &items);
    }
    for id in [0, 2] {
        q.cancel(id, &mut funds).unwrap();
    }
    assert_eq!(funds, [2, 30, 7, 0]);
    assert!(resume(&q, &items).entries().is_empty());
}

#[test]
fn varied_queues_round_trip_through_every_boundary() {
    let mut rng = 9u32;
    let mut random = || {
        rng = rng.wrapping_mul(1664525).wrapping_add(1013904223);
        rng
    };
    for t in [0, 1, 19, 20, 21, 40, 79, 100, 1200, u32::MAX] {
        for cost in [0, 1, 101, u32::MAX] {
            let mut items = [project(0, &[]), project(1, &[]), project(2, &[0, 1])];
            for r in &mut items {
                r.skirmish_ticks = t;
                r.skirmish_cost = cost
            }
            let mut q = Queue::new(1, Mode::Skirmish).unwrap();
            q.enqueue(&items, 2).unwrap();
            let mut money = [0; 4];
            let mut labs = [0, 1, 0, 0];
            for _ in 0..160 {
                let id = random() % 3;
                match random() % 32 {
                    0 => q.set_paused(!q.paused()),
                    1 | 2 => {
                        q.hold(id, random() & 1 != 0);
                    }
                    3..=6 => {
                        labs = std::array::from_fn(|_| random().is_multiple_of(5)).map(u16::from);
                        q.set_labs(labs);
                    }
                    7 => money[(random() % 4) as usize] = random(),
                    8 => {
                        q.cancel(id, &mut money).ok();
                        q.enqueue(&items, 2).unwrap();
                    }
                    _ => {
                        q.tick(labs, &mut money);
                    }
                }
                q = resume(&q, &items);
            }
        }
    }
}

#[test]
fn catalog_mismatch_is_atomic_and_empty_queues_have_no_table_identity() {
    let mut items = [project(0, &[]), project(1, &[])];
    let mut q = Queue::new(1, Mode::Campaign).unwrap();
    let pristine = q.encode();
    q.enqueue(&items, 0).unwrap();
    let save = q.encode();
    items[1].name.push('!');
    assert!(Queue::decode(&save, &items).is_err());
    assert_eq!(q.grant(&items, 0), Err(Error::InvalidCatalog));
    assert_eq!(q.set_enabled(&items, 0, false), Err(Error::InvalidCatalog));
    assert_eq!(q.enqueue(&items, 1), Err(Error::InvalidCatalog));
    assert_eq!(q.encode(), save);
    q.cancel(0, &mut [0; 4]).unwrap();
    assert_eq!(q.encode(), pristine);
    assert_eq!(Queue::decode(&pristine, &[]).unwrap(), q);
}

#[test]
fn malformed_checkpoints_fail_even_after_recomputing_checksum() {
    let mut items = [
        project(0, &[]),
        project(1, &[0]),
        project(2, &[]),
        project(3, &[3]),
        project(4, &[]),
    ];
    items[4].race = 3;
    let mut q = Queue::new(1, Mode::Campaign).unwrap();
    q.enqueue(&items, 1).unwrap();
    q.enqueue(&items, 2).unwrap();
    q.grant(&items, 4).unwrap();
    q.set_enabled(&items, 1, false).unwrap();
    q.set_enabled(&items, 4, false).unwrap();
    q.tick([1, 0, 0, 0], &mut [100; 4]);
    let b = resume(&q, &items).encode();
    for i in 0..b.len() {
        assert!(Queue::decode(&b[..i], &items).is_err());
        let mut corrupt = b.clone();
        corrupt[i] ^= 1;
        assert!(Queue::decode(&corrupt, &items).is_err());
    }
    let reject = |mut changed: Vec<u8>| {
        let end = changed.len() - SUM;
        let hash = checksum(&changed[..end]);
        changed[end..].copy_from_slice(&hash.to_le_bytes());
        assert!(Queue::decode(&changed, &items).is_err());
    };
    let mut extended = b.clone();
    extended.push(0);
    reject(extended);
    let base = HEADER + 12;
    for (offset, value) in [
        (4, 0),
        (5, 2),
        (6, 8),
        (7, 21),
        (8, 0),
        (24, 1),
        (24, 9),
        (28, 0),
        (28, 101),
        (32, 255),
        (HEADER, 5),
        (HEADER + 4, 4),
        (HEADER + 8, 0),
        (base, 3),
        (base, 4),
        (base + 4, 99),
        (base + 8, 101),
        (base + 12, 101),
        (base + 28, 1),
        (base + 28, 2),
        (base + ENTRY, 0),
        (base + ENTRY + 8, 80),
        (base + ENTRY + 12, 1),
    ] {
        let mut mutated = b.clone();
        mutated[offset] = value;
        reject(mutated)
    }
    let mut overflow = b.clone();
    overflow[base + 16..base + 20].copy_from_slice(&u32::MAX.to_le_bytes());
    reject(overflow);
    let mut reversed = b.clone();
    for i in 0..ENTRY {
        reversed.swap(base + i, base + ENTRY + i);
    }
    reject(reversed);
    q.hold(0, true);
    q.hold(2, true);
    q.short = true;
    assert!(Queue::decode(&q.encode(), &items).is_err());
}

#[test]
fn installed_rate_and_wire_layout_are_stable() {
    let mut q = Queue::new(1, Mode::Campaign).unwrap();
    q.enqueue(&[project(0, &[])], 0).unwrap();
    q.tick([1, 0, 1, 0], &mut [100; 4]);
    let bytes = q.encode();
    assert_eq!(bytes.len(), 75);
    assert_eq!(bytes[67..], 0xd3d2ba258526c8e6u64.to_le_bytes());
    assert!(!duration_possible(1200, 85, 1019));
    assert!(duration_possible(1200, 85, 1020));
    assert!(!duration_possible(7, 100, 6));
    assert!(duration_possible(7, 100, 5));
}
