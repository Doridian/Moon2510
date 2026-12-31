//! One selected product, one original product, and one shared set of plans.
use super::*;
use crate::world::{Command, tests::builder_recipe};

const IDS: [u32; 2] = [9 << 16, (13 << 16) + 1];
const SLOTS: u16 = 0b101;

fn opening() -> World {
    let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
    for (player, x) in [(Player(0), 3), (Player(1), 8), (Player(2), 13)] {
        w.spawn(player, Pos { x, y: 6 }).unwrap();
    }
    let mut original = builder_recipe();
    original.vehicle.combat.travel = Travel::vehicle(2);
    w.set_installed_builders(original).unwrap();
    let mut chosen = original.vehicle;
    chosen.price = 600;
    chosen.ticks = 4;
    chosen.combat.weapon.as_mut().unwrap().damage = 120;
    w.select_factory_design(IDS, chosen, false).unwrap();
    w.split = Some(Box::new(Split::new(SLOTS, original)));
    w
}

fn restore(w: &World) -> World {
    let bytes = w.snapshot();
    let copy = World::restore(w.land().clone(), &bytes).unwrap();
    assert_eq!(copy.snapshot(), bytes);
    copy
}

fn reject(w: &World, bytes: &[u8]) {
    assert!(matches!(
        World::restore(w.land().clone(), bytes),
        Err(Error::InvalidSnapshot)
    ));
}

#[test]
fn split_appends_canonical_opening_and_production_history() {
    let mut w = opening();
    let mixed = w.snapshot();
    let split = w.split.take().unwrap();
    let uniform = w.snapshot();
    let tag = mixed
        .iter()
        .zip(&uniform)
        .position(|(a, b)| a != b)
        .unwrap();
    assert_eq!(uniform[tag], 2);
    assert_eq!(mixed[tag], 6);
    assert!(restore(&w).split.is_none());
    let mut extension = SLOTS.to_le_bytes().to_vec();
    write_product(&mut extension, split.original.vehicle);
    let history = extension.len();
    extension.extend([0; 2 + 16 * 8 + 4]); // No switches, orders or launches yet.
    let mask = mixed
        .windows(extension.len())
        .position(|b| b == extension.as_slice())
        .unwrap();
    let mut expected = uniform;
    expected[tag] = SPLIT_RECIPE;
    expected.splice(mask..mask, extension.iter().copied());
    assert_eq!(mixed, expected);
    let scenario = mask + extension.len();
    assert_eq!(mixed[scenario], 4);

    let corrupt = |offset: usize, byte| {
        let mut bytes = mixed.clone();
        bytes[offset] = byte;
        reject(&w, &bytes);
    };
    for bad in [7, 6 | 0x40, 6 | 0x80, 6 | 0xc0] {
        corrupt(tag, bad);
    }
    // The three participants admit exactly six nonempty proper subsets.
    for slots in 0..=u8::MAX {
        if !(1..0b111).contains(&slots) {
            corrupt(mask, slots);
            continue;
        }
        let mut bytes = mixed.clone();
        bytes[mask] = slots;
        let loaded = World::restore(w.land().clone(), &bytes).unwrap();
        assert_eq!(loaded.snapshot(), bytes);
        for player in loaded.players() {
            assert_eq!(
                loaded.factory_design_for(player),
                (slots & (1 << player.0) != 0).then_some(IDS)
            );
        }
    }
    for bit in 0..8 {
        corrupt(mask + 1, 1 << bit);
    }
    for offset in mask + history..scenario {
        corrupt(offset, 1);
    }
    for bad in [0, 1, 3] {
        corrupt(scenario, bad);
    }
    for end in mask..=scenario {
        reject(&w, &mixed[..end]);
    }
    let mut bytes = mixed;
    bytes[tag + 5..tag + 9].copy_from_slice(&IDS[0].to_le_bytes());
    reject(&w, &bytes);
}

#[test]
fn split_rejects_invalid_original_products_even_before_the_first_purchase() {
    let w = opening();
    let original = w.split.as_ref().unwrap().original.vehicle;
    for bad in [
        Product {
            price: 0,
            ..original
        },
        Product {
            ticks: 0,
            ..original
        },
        Product {
            combat: Combat {
                weapon: None,
                ..original.combat
            },
            ..original
        },
        Product {
            combat: Combat {
                travel: Travel::Instant,
                ..original.combat
            },
            ..original
        },
    ] {
        let mut forged = w.clone();
        forged.split.as_mut().unwrap().original.vehicle = bad;
        reject(&w, &forged.snapshot());
    }
}

#[test]
fn split_restores_paid_queues_and_launched_vehicles_by_slot() {
    let mut w = restore(&opening());
    let slots = [(Player(0), 3), (Player(1), 8), (Player(2), 13)];
    for (building, y) in [(Building::PowerPlant, 5), (Building::Factory, 7)] {
        for (owner, x) in slots {
            let unit = w.unit_at(Pos { x, y: 6 }).unwrap().id();
            w.issue(
                owner,
                Command::Construct {
                    unit,
                    building,
                    at: Pos { x, y },
                },
            )
            .unwrap();
        }
        w.step().unwrap();
        w.step().unwrap();
    }
    for (owner, x) in slots {
        let unit = w.unit_at(Pos { x, y: 7 }).unwrap().id();
        w.issue(owner, Command::Produce { unit }).unwrap();
    }
    w.step().unwrap();
    let mut resumed = restore(&w);
    for (owner, x) in slots {
        let selected = owner != Player(1);
        let factory = resumed.unit_at(Pos { x, y: 7 }).unwrap();
        assert_eq!(
            factory.production(),
            Some((1, if selected { 3 } else { 1 }))
        );
        assert_eq!(
            resumed.credits(owner),
            if selected { 19_200 } else { 18_750 }
        );
    }
    // This mask is legal at launch, but contradicts the payments on record.
    let mut forged = w.clone();
    forged.split.as_mut().unwrap().slots = 0b110;
    reject(&w, &forged.snapshot());
    let mut forged = w.clone();
    forged.split.as_mut().unwrap().original.vehicle.price += 1;
    reject(&w, &forged.snapshot());
    for _ in 0..3 {
        w.step().unwrap();
        resumed.step().unwrap();
        assert_eq!(resumed.snapshot(), w.snapshot());
    }
    let launched = restore(&resumed);
    // Even the same ID/owner pairs in reverse order are noncanonical.
    let split = launched.split.as_ref().unwrap();
    assert_eq!(split.vehicles.len(), 2);
    let mut block = Vec::new();
    split.write(&mut block);
    let save = launched.snapshot();
    let end = save.windows(block.len()).position(|b| b == block).unwrap() + block.len();
    let mut reversed = save.clone();
    reversed[end - 10..end].rotate_left(5);
    reject(&launched, &reversed);
    let mut duplicate = save.clone();
    duplicate.copy_within(end - 10..end - 5, end - 5);
    reject(&launched, &duplicate);
    for slot in [0, 3, 4, u8::MAX] {
        let mut bad = save.clone();
        bad[end - 1] = slot;
        reject(&launched, &bad);
    }
    let mut forged = launched.clone();
    let original = &mut forged.split.as_mut().unwrap().original.vehicle;
    original.combat.weapon.as_mut().unwrap().damage += 1;
    reject(&launched, &forged.snapshot());
    for (owner, _) in slots {
        let tank = launched
            .units()
            .find(|u| u.player() == owner && u.weapon_damage().is_some())
            .unwrap();
        assert_eq!(
            tank.weapon_damage(),
            Some(if owner == Player(1) { 200 } else { 120 })
        );
    }
}
