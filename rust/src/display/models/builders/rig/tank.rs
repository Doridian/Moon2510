//! A low, broad hull with split fenders and a chevron on the rotating roof.
use super::{Paint::*, Rig};

pub(super) fn build(r: &mut Rig, loaded: bool) {
    r.plate([0., 0., 0.23], [1.63, 0.82, 0.28], 0.12, Iron);
    r.plate([-0.02, 0., 0.37], [1.58, 0.84, 0.19], 0.15, Steel);
    r.plate([0.65, 0., 0.46], [0.29, 0.68, 0.08], 0.08, Team);
    r.plate([0.79, 0., 0.35], [0.12, 0.54, 0.13], 0.04, Iron);

    for s in [-1., 1.] {
        let y = s * 0.51;
        r.plate([-0.01, y, 0.35], [1.56, 0.34, 0.10], 0.08, Shade);
        r.plate([0.32, y, 0.42], [0.74, 0.26, 0.08], 0.06, Team);
        r.plate([-0.40, y, 0.41], [0.56, 0.26, 0.06], 0.06, Team);
        r.plate([0.76, y, 0.39], [0.09, 0.15, 0.08], 0.02, Lamp);
        r.plate([-0.77, y, 0.39], [0.08, 0.16, 0.07], 0.02, Tail);
    }

    // Recessed grille behind the turret ring.
    r.plate([-0.61, 0., 0.46], [0.32, 0.54, 0.05], 0.04, Rubber);
    for x in [-0.71, -0.61, -0.51] {
        r.plate([x, 0., 0.49], [0.046, 0.45, 0.03], 0.01, Steel);
    }
    r.plate([0., 0., 0.49], [0.77, 0.77, 0.08], 0.22, Rubber);

    // A shallow ore rack on the engine deck clears the rotating barrel.
    if loaded {
        r.plate([-0.64, 0., 0.515], [0.34, 0.68, 0.07], 0.035, Iron);
        for (y, paint) in [(-0.205, Gold), (0., Ore), (0.205, Gold)] {
            r.plate([-0.64, y, 0.56], [0.245, 0.205, 0.085], 0.065, paint);
        }
    }
    r.turret();
    r.plate([-0.04, 0., 0.57], [0.82, 0.71, 0.12], 0.19, Iron);
    r.plate([-0.06, 0., 0.67], [0.80, 0.65, 0.20], 0.16, Team);
    for s in [-1., 1.] {
        r.beam([0.12, s * 0.33, 0.66], [0.32, s * 0.16, 0.66], 0.13, Steel);
        r.beam([0.06, s * 0.11, 0.78], [0.17, 0., 0.78], 0.05, Silver);
    }
    r.plate([-0.18, 0.10, 0.78], [0.29, 0.29, 0.07], 0.08, Shade);
    r.plate([-0.18, 0.10, 0.82], [0.20, 0.20, 0.03], 0.06, Steel);
    r.plate([-0.10, -0.18, 0.79], [0.28, 0.14, 0.10], 0.03, Iron);
    r.plate([0.04, -0.18, 0.82], [0.06, 0.11, 0.07], 0.02, Glass);

    // The bright barrel breaks into a dark brake with an inset bore.
    const Z: f32 = 0.68;
    r.plate([0.32, 0., Z], [0.25, 0.28, 0.23], 0.06, Iron);
    r.beam([0.37, 0., Z], [1.15, 0., Z], 0.10, Silver);
    r.beam([0.43, 0., Z], [0.65, 0., Z], 0.16, Steel);
    r.beam([0.64, 0., Z], [0.71, 0., Z], 0.14, Gold);
    r.plate([1.11, 0., Z], [0.21, 0.17, 0.17], 0.035, Iron);
    r.beam([1.20, 0., Z], [1.225, 0., Z], 0.09, Rubber);
    r.muzzle([1.225, 0., Z]);
}
