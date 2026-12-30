use super::{Paint::*, Rig};
use std::f32::consts::{FRAC_1_SQRT_2, FRAC_PI_6};

pub(super) fn build(r: &mut Rig) {
    // Diagonal headframe. Local u runs across the hoist, v toward the apron.
    let at = |u: f32, v: f32, z| [(v - u) * FRAC_1_SQRT_2, -(v + u) * FRAC_1_SQRT_2, z];
    r.plate([0., 0., 0.06], [1.64, 1.64, 0.12], 0.22, Soot);
    r.plate([0., 0., 0.14], [1.55, 1.55, 0.1], 0.22, Bronze);
    r.plate(at(0., -0.08, 0.2), [0.97, 0.97, 0.08], 0.28, Iron);
    r.plate(at(0., -0.08, 0.24), [0.87, 0.87, 0.05], 0.26, Copper);
    r.plate(at(0., -0.08, 0.26), [0.75, 0.75, 0.035], 0.22, Soot);

    // Splayed trestles leave the shaft open between the two hauling lines.
    for side in [-1., 1.] {
        let foot = at(side * 0.49, 0.23, 0.25);
        let heel = at(side * 0.45, -0.53, 0.25);
        let cap = at(side * 0.32, -0.25, 1.07);
        let knee = at(side * 0.41, 0., 0.64);
        r.plate(foot, [0.23, 0.23, 0.18], 0.05, Team);
        r.plate(heel, [0.22, 0.22, 0.17], 0.045, Iron);
        r.beam(foot, cap, 0.118, Copper);
        r.beam(heel, cap, 0.105, Bronze);
        r.beam(heel, knee, 0.055, Steel);
        r.beam(knee, at(side * 0.39, -0.4, 0.64), 0.06, Sand);
        r.plate(cap, [0.18, 0.18, 0.16], 0.04, Team);
        r.plate(at(side * 0.32, -0.25, 1.16), [0.1, 0.1, 0.05], 0.025, Lamp);
    }
    r.beam(at(-0.35, -0.25, 1.06), at(0.35, -0.25, 1.06), 0.13, Bronze);
    r.beam(at(0., -0.26, 1.06), at(0., -0.26, 1.34), 0.14, Steel);

    // Faceted sheave with raised rim segments, open spokes and a bright axle cap.
    let rim = |i: i32, v| {
        let (s, c) = (i as f32 * FRAC_PI_6).sin_cos();
        at(0.25 * c, v, 1.34 + 0.25 * s)
    };
    for i in 0..12 {
        let width = if i % 2 == 0 { 0.072 } else { 0.062 };
        r.beam(rim(i, -0.13), rim(i + 1, -0.13), width, Sand);
    }
    for (i, v) in [(0, -0.145), (2, -0.15), (4, -0.155)] {
        r.beam(rim(i, v), rim(i + 6, v), 0.046, Copper);
    }
    r.beam(at(0., -0.36, 1.34), at(0., -0.065, 1.34), 0.128, Iron);
    r.beam(at(0., -0.08, 1.34), at(0., -0.035, 1.34), 0.075, Silver);
    r.beam(at(-0.25, -0.13, 1.34), at(-0.25, -0.13, 0.26), 0.028, Iron);

    // A loaded skip is partway up the shaft.
    let hook = at(0.22, -0.025, 0.79);
    r.beam(rim(0, -0.13), hook, 0.032, Iron);
    for u in [0.09, 0.35] {
        r.beam(hook, at(u, -0.025, 0.58), 0.028, Silver);
    }
    r.plate(at(0.22, -0.025, 0.49), [0.24, 0.24, 0.17], 0.068, Bronze);
    r.plate(at(0.22, -0.025, 0.57), [0.275, 0.275, 0.05], 0.08, Sand);
    r.plate(at(0.22, -0.025, 0.6), [0.215, 0.215, 0.05], 0.065, Ore);
    r.plate(at(0.19, -0.02, 0.63), [0.12, 0.11, 0.065], 0.04, Gold);

    // Armored conveyor trough runs to the front edge of the pad.
    r.beam(at(-0.23, 0.19, 0.27), at(-0.23, 0.75, 0.27), 0.26, Rubber);
    for u in [-0.38, -0.08] {
        r.beam(at(u, 0.17, 0.37), at(u, 0.76, 0.37), 0.074, Steel);
    }
    for (u, v, w, color) in [
        (-0.26, 0.26, 0.16, Gold),
        (-0.19, 0.4, 0.125, Ore),
        (-0.27, 0.54, 0.14, Gold),
        (-0.2, 0.68, 0.105, Gold),
    ] {
        r.plate(at(u, v, 0.415), [w, w, w * 0.8], w * 0.33, color);
    }

    // Low winding house on the right, drive motor on the opposite flank.
    r.plate([0.17, -0.55, 0.34], [0.42, 0.41, 0.35], 0.085, Copper);
    r.plate([0.17, -0.55, 0.52], [0.45, 0.44, 0.09], 0.08, Team);
    r.plate([0.37, -0.55, 0.4], [0.055, 0.23, 0.085], 0.02, Glass);
    for x in [0.07, 0.17, 0.27] {
        r.plate([x, -0.55, 0.57], [0.055, 0.26, 0.04], 0.01, Soot);
    }
    r.plate([0.53, -0.64, 0.245], [0.26, 0.23, 0.14], 0.055, Iron);
    r.plate([0.53, -0.64, 0.32], [0.2, 0.17, 0.06], 0.04, Team);
    r.plate([0.55, 0.45, 0.29], [0.39, 0.53, 0.25], 0.07, Bronze);
    r.plate([0.55, 0.45, 0.41], [0.42, 0.56, 0.08], 0.065, Shade);
    r.beam([0.55, 0.24, 0.49], [0.55, 0.66, 0.49], 0.18, Copper);
    for y in [0.31, 0.59] {
        r.plate([0.55, y, 0.485], [0.235, 0.065, 0.23], 0.02, Sand);
    }
}
