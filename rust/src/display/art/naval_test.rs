use super::{
    Canvas, Facing, Player, SIN, Sprite, UnitStyle, projected_step, ship_muzzle, team, unit,
};
use std::f32::consts::{FRAC_1_SQRT_2, FRAC_PI_2, PI, TAU};

const CENTER: [f32; 2] = [600., 370.];

fn hull(size: f32, armed: bool, facing: Facing) -> Canvas {
    let mut c = Canvas::new(1200, 740);
    Sprite {
        canvas: &mut c,
        origin: CENTER.map(|v| v - size * 0.5),
        scale: size / 32.,
    }
    .ship(team(Player(0)), armed, facing);
    c
}

#[test]
fn flashes_start_at_the_rotating_barrel_tip_across_detail_levels() {
    assert_eq!(ship_muzzle(CENTER, 15.99, Facing::default()), None);
    for (size, length) in [(16., 7.), (35.99, 7.), (36., 11.), (96., 11.)] {
        let scale = size / 32.;
        let d = FRAC_1_SQRT_2;
        for (heading, pivot, turret, [u, v]) in [
            (0., [0., -4.], FRAC_PI_2, [1., 0.]),
            (FRAC_PI_2, [4., 0.], PI, [0., 1.]),
            (SIN.atan2(-1.), [4. * d, 4. * d], -SIN.atan2(1.), [-d, -d]),
        ] {
            let facing = Facing {
                hull: heading,
                turret,
            };
            let Some([x, y]) = ship_muzzle(CENTER, size, facing) else {
                panic!("armed ship missing its muzzle at size {size}");
            };
            assert!((x - CENTER[0] - (pivot[0] + length * u) * scale).abs() < 0.001);
            assert!((y - CENTER[1] - (pivot[1] + length * v) * scale).abs() < 0.001);

            // Only vertices that turn with the turret can define the tip.
            // The bow can project beyond it when aiming straight ahead.
            let aimed = hull(size, true, facing);
            let reversed = hull(
                size,
                true,
                Facing {
                    turret: turret + PI,
                    ..facing
                },
            );
            let mut edges = [f32::INFINITY, f32::NEG_INFINITY];
            for (a, b) in aimed.vertices.iter().zip(&reversed.vertices) {
                if a.pos == b.pos {
                    continue;
                }
                let dx = (1. + a.pos[0]) * CENTER[0] - x;
                let dy = (1. - a.pos[1]) * CENTER[1] - y;
                let along = dx * u + dy * v;
                assert!(along < 0.001);
                if along.abs() < 0.001 {
                    let side = dy * u - dx * v;
                    edges = [edges[0].min(side), edges[1].max(side)];
                }
            }
            assert!(edges[0] < 0. && edges[1] > 0.);
            assert!((edges[0] + edges[1]).abs() < 0.001);
        }
    }
}

#[test]
fn close_hulls_gain_detail_without_turning_unarmed_hardware() {
    for armed in [false, true] {
        let [far, mid, near] =
            [12., 32., 64.].map(|size| hull(size, armed, Facing::default()).vertices.len());
        assert!(far < mid && mid < near);
    }
    for size in [12., 16., 35., 36., 96.] {
        for step in 0..32 {
            let angle = step as f32 * TAU / 32.;
            let facing = Facing {
                hull: angle,
                turret: angle + 0.15,
            };
            let unarmed = hull(size, false, facing);
            let [x, y] = projected_step(size * 0.5, angle);
            for ship in [&unarmed, &hull(size, true, facing)] {
                let mut bow = false;
                for vertex in &ship.vertices {
                    let dx = vertex.pos[0] * CENTER[0];
                    let dy = -vertex.pos[1] * CENTER[1];
                    assert!(dx.abs().max(dy.abs()) <= size * 0.5 + 0.001);
                    bow |= (dx - x).abs() < 0.001 && (dy - y).abs() < 0.001;
                }
                assert!(bow);
            }
            let picture = |c: Canvas| {
                c.vertices
                    .into_iter()
                    .map(|v| (v.pos, v.color))
                    .collect::<Vec<_>>()
            };
            let turned = hull(
                size,
                false,
                Facing {
                    turret: angle + FRAC_PI_2,
                    ..facing
                },
            );
            assert_eq!(picture(unarmed), picture(turned));
        }
    }
}

#[test]
fn close_ship_status_and_selection_stay_upright() -> crate::Result<()> {
    let game = crate::terminal::ship_fixture()?;
    let w = game.world();
    for ship in w.units() {
        let draw = |facing| {
            let mut c = Canvas::new(1200, 740);
            unit(
                &mut c,
                w,
                ship,
                ship.player(),
                (CENTER, 96.),
                UnitStyle {
                    selected: true,
                    show_bars: false,
                    modeled: false,
                    facing: Some(facing),
                },
            );
            c.vertices
                .into_iter()
                .map(|v| (v.pos, v.color))
                .collect::<Vec<_>>()
        };
        let north = Facing {
            hull: 0.,
            turret: FRAC_PI_2,
        };
        let body = hull(96., !crate::terminal::unarmed(ship), north)
            .vertices
            .len();
        let a = draw(north);
        let b = draw(Facing {
            hull: SIN.atan2(-1.),
            turret: -FRAC_PI_2,
        });
        assert_ne!(a[..body], b[..body]);
        assert!(!a[body..].is_empty());
        assert_eq!(a[body..], b[body..]);
    }
    Ok(())
}
