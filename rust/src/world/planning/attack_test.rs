use super::{Command, Error, Player, Pos, World};
use crate::land::Land;

const US: Player = Player(0);
const THEM: Player = Player(1);

fn at(x: u16) -> Pos {
    Pos { x, y: 4 }
}

#[test]
fn attack_preview_uses_the_displayed_side_of_a_sight_crossing() {
    // The stock shooter's last visible four-tile cell ends at x=15.
    for (from, to) in [(15, 16), (16, 15)] {
        let mut world = World::new(Land::flat(32, 16).unwrap(), 12);
        let unit = world.spawn(US, at(4)).unwrap();
        let target = world.spawn(THEM, at(from)).unwrap();
        world.enable_fog().unwrap();
        let shown = world.clone();
        world
            .issue(
                THEM,
                Command::Move {
                    unit: target,
                    to: at(to),
                },
            )
            .unwrap();
        world.step().unwrap();
        assert_eq!(world.unit(target).unwrap().pos(), at(to));
        assert_eq!(
            shown.visible_unit(US, shown.unit(target).unwrap()),
            from == 15
        );
        assert_eq!(
            world.visible_unit(US, world.unit(target).unwrap()),
            to == 15
        );

        let attack = Command::Attack { unit, target };
        let expected = |x| {
            if x == 15 {
                Ok(())
            } else {
                Err(Error::UnknownUnit)
            }
        };
        assert_eq!(
            world.preview_orders(US, &shown).push(attack),
            expected(from)
        );
        assert_eq!(world.preview_orders(US, &world).push(attack), expected(to));
        assert_eq!(world.issue(US, attack), expected(to));
    }
}

#[test]
fn attack_preview_does_not_report_a_casualty_before_its_frame() {
    let mut world = World::new(Land::flat(32, 16).unwrap(), 12);
    let unit = world.spawn(US, at(4)).unwrap();
    let gun = world.spawn(US, at(5)).unwrap();
    let target = world.spawn(THEM, at(7)).unwrap();
    world.spawn(THEM, at(24)).unwrap();
    world.set_initial_hp(target, 1).unwrap();
    world.enable_fog().unwrap();
    world
        .issue(US, Command::Attack { unit: gun, target })
        .unwrap();
    let shown = world.clone();
    world.step().unwrap();
    assert!(shown.visible_unit(US, shown.unit(target).unwrap()));
    assert!(world.unit(target).is_none());

    let attack = Command::Attack { unit, target };
    world.preview_orders(US, &shown).push(attack).unwrap();
    assert_eq!(
        world.preview_orders(US, &world).push(attack),
        Err(Error::UnknownUnit)
    );
    assert_eq!(world.issue(US, attack), Err(Error::UnknownUnit));
}
