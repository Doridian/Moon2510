//! Split chip for a disabled vehicle, in the same slot as a building's power badge.
use super::{INK, Sprite};

const CHIP: u32 = 0x4bf5ff;
const RECOVERY: u32 = 0x95ffff;
const PERMANENT: u32 = 0xff475d;

impl Sprite<'_> {
    pub(super) fn electronics_badge(&mut self, (damage, limit): (u16, u16), permanent: bool) {
        let remaining = damage.saturating_sub(limit);
        if remaining == 0 {
            return;
        }
        let mut badge = self.status_badge();
        let scale = badge.scale;
        badge.box_at(6, 9, 20, 18, INK);
        badge.box_at(10, 11, 5, 9, CHIP);
        badge.box_at(18, 12, 4, 9, CHIP);
        for y in [11, 15, 19] {
            badge.box_at(7, y, 3, 2, CHIP);
            badge.box_at(22, y + 1, 3, 2, CHIP);
        }
        if permanent {
            for (x, end) in [(9, 23), (23, 9)] {
                badge.canvas.line(
                    badge.at([x, 10]),
                    badge.at([end, 25]),
                    (3. * scale).max(1.35),
                    PERMANENT,
                );
            }
            return;
        }
        // One point recovers each tick. Show time left relative to a
        // saturated (1024) hit on this hull, down to one visible pixel.
        let fraction = f32::from(remaining) / f32::from(1024 - limit);
        let [x, y] = badge.at([8, 23]);
        let (w, h) = (16. * scale, (2. * scale).max(1.));
        badge.canvas.rect(x, y, w, h, 0x22515c);
        badge.canvas.rect(x, y, (w * fraction).max(1.), h, RECOVERY);
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::display::{
        Canvas,
        art::{UnitStyle, unit},
    };
    use moon2510::world::{Command, Player, Pos};

    fn swatch(color: u32) -> [f32; 4] {
        let mut c = Canvas::new(1200, 740);
        c.rect(0., 0., 1., 1., color);
        c.vertices[0].color
    }

    #[test]
    fn freeze_strip_shrinks_to_threshold_and_permanent_failure_has_a_cross() {
        for size in [9., 16., 31., 32., 48., 96., 160.] {
            let draw = |damage, permanent| {
                let mut c = Canvas::new(1200, 740);
                Sprite {
                    canvas: &mut c,
                    origin: [120., 120.],
                    scale: size / 32.,
                }
                .electronics_badge((damage, 224), permanent);
                for v in &c.vertices {
                    let x = (1. + v.pos[0]) * c.w * 0.5;
                    let y = (1. - v.pos[1]) * c.h * 0.5;
                    assert!((120.0..=120. + size).contains(&x));
                    assert!((120.0..=120. + size).contains(&y));
                }
                c.vertices
            };
            assert!(draw(223, false).is_empty());
            assert!(draw(224, false).is_empty());
            let cross = swatch(PERMANENT);
            let strip = swatch(RECOVERY);
            let frozen = draw(1024, true);
            assert!(frozen.iter().any(|v| v.color == cross));
            assert!(!frozen.iter().any(|v| v.color == strip));
            let width = |damage| {
                let vertices = draw(damage, false);
                assert!(!vertices.iter().any(|v| v.color == cross));
                let bar = vertices.as_chunks::<6>().0.last().unwrap();
                assert_eq!(bar[0].color, strip);
                (bar[1].pos[0] - bar[0].pos[0]) * 600.
            };
            assert!((width(1024) - 2. * width(624)).abs() < 0.001);
            assert!((width(225) - 1.).abs() < 0.001);
        }
    }

    #[test]
    fn only_the_owner_with_hud_sees_the_electric_hit() -> crate::Result<()> {
        let (game, target) = crate::terminal::promoted_tank()?;
        let mut world = game.world().clone();
        let shooter = world.unit_at(Pos { x: 25, y: 7 }).unwrap().id();
        world.issue(
            Player(2),
            Command::Attack {
                unit: shooter,
                target,
            },
        )?;
        for _ in 0..60 {
            world.step()?;
            if world.unit(target).unwrap().electronics_offline() {
                break;
            }
        }
        let victim = world.unit(target).unwrap();
        assert!(victim.electronics_offline());
        assert!(crate::terminal::teammate(&world, Player(0), Player(1)));
        assert!(world.hostile(Player(0), Player(2)));
        for viewer in [Player(0), Player(1), Player(2)] {
            for modeled in [true, false] {
                for no_hud in [true, false] {
                    let mut c = Canvas::new(1200, 740);
                    c.no_hud = no_hud;
                    unit(
                        &mut c,
                        &world,
                        victim,
                        viewer,
                        ([120., 120.], 48.),
                        UnitStyle {
                            modeled,
                            ..UnitStyle::default()
                        },
                    );
                    for color in [swatch(CHIP), swatch(RECOVERY)] {
                        assert_eq!(
                            c.vertices.iter().any(|v| v.color == color),
                            !no_hud && viewer == Player(0)
                        );
                    }
                }
            }
        }
        Ok(())
    }
}
