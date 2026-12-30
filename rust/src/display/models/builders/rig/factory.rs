//! Basin assembly hall. Glazed roof teeth run across the production line.
use super::{Paint::*, Rig};

pub(super) fn build(r: &mut Rig) {
    r.plate([0., 0., 0.06], [1.68, 1.66, 0.12], 0.11, Iron);
    r.plate([-0.01, 0.08, 0.39], [1.36, 1.28, 0.58], 0.08, Bronze);
    r.plate([-0.01, 0.08, 0.17], [1.42, 1.34, 0.12], 0.09, Soot);
    shutter(r);
    roof(r);
    machine_room(r);
}

fn shutter(r: &mut Rig) {
    // An inset rolling door with a row of inspection windows.
    r.plate([0.69, 0.08, 0.39], [0.09, 1.02, 0.54], 0.02, Soot);
    r.plate([0.76, 0.08, 0.13], [0.18, 1.01, 0.06], 0.03, Steel);
    for z in [0.20, 0.28, 0.36, 0.44, 0.52] {
        r.plate([0.74, 0.08, z], [0.04, 0.90, 0.061], 0., Steel);
    }
    r.plate([0.74, 0.08, 0.59], [0.03, 0.89, 0.06], 0., Glass);
    for s in [-1., 1.] {
        let y = 0.08 + s * 0.56;
        r.plate([0.75, 0.08 + s * 0.15, 0.59], [0.03, 0.04, 0.076], 0., Iron);
        r.plate([0.71, y, 0.40], [0.18, 0.16, 0.56], 0.03, Sand);
        r.plate([0.72, y, 0.22], [0.22, 0.19, 0.19], 0.04, Iron);
        r.plate([0.80, y, 0.47], [0.03, 0.10, 0.27], 0., Team);
        r.plate([0.81, y, 0.69], [0.07, 0.12, 0.07], 0.015, Lamp);
    }

    // The lintel sits proud of the shutter and carries the warning band.
    r.plate([0.70, 0.08, 0.69], [0.19, 1.34, 0.15], 0.04, Bronze);
    r.plate([0.79, 0.08, 0.69], [0.04, 0.99, 0.12], 0., Soot);
    for y in [-0.32, -0.12, 0.08, 0.28, 0.48] {
        r.beam([0.81, y - 0.04, 0.65], [0.81, y + 0.04, 0.73], 0.065, Gold);
    }
}

fn roof(r: &mut Rig) {
    r.plate([-0.02, 0.08, 0.69], [1.42, 1.35, 0.09], 0.06, Soot);
    for x in [-0.63, -0.23, 0.17] {
        let high = x + 0.37;
        let section = |a, b| {
            [
                [x, -0.45, a],
                [high, -0.45, b],
                [high, 0.67, b],
                [x, 0.67, a],
            ]
        };
        r.shell(section(0.71, 0.71), section(0.76, 0.97), Copper);
        r.plate([high, 0.11, 0.86], [0.034, 1.04, 0.16], 0., Glass);
        r.plate([high, 0.11, 0.97], [0.07, 1.16, 0.05], 0.015, Sand);
        for y in [-0.08, 0.30] {
            r.plate([high + 0.01, y, 0.86], [0.038, 0.041, 0.18], 0., Bronze);
        }
        r.beam([x, -0.45, 0.76], [high, -0.45, 0.97], 0.05, Sand);
    }
}

fn machine_room(r: &mut Rig) {
    // The narrow side gallery houses the feed pipe and pump controls.
    r.plate([0.11, -0.62, 0.35], [1.09, 0.35, 0.48], 0.045, Bronze);
    r.plate([0.11, -0.79, 0.45], [0.96, 0.044, 0.16], 0., Glass);
    r.plate([0.11, -0.62, 0.60], [1.13, 0.38, 0.10], 0.04, Team);
    for x in [-0.14, 0.11, 0.36] {
        r.plate([x, -0.80, 0.45], [0.045, 0.06, 0.20], 0., Sand);
    }
    r.beam([-0.48, -0.81, 0.265], [0.53, -0.81, 0.265], 0.073, Copper);
    r.beam([0.51, -0.81, 0.265], [0.51, -0.73, 0.265], 0.08, Bronze);
    for x in [-0.19, 0.35] {
        r.plate([x, -0.799, 0.265], [0.06, 0.11, 0.12], 0.01, Steel);
    }

    // Fluted extractor at the rear corner, capped by an open grille.
    r.plate([-0.61, -0.57, 0.61], [0.39, 0.47, 1.02], 0.08, Bronze);
    for x in [-0.69, -0.53] {
        r.plate([x, -0.805, 0.70], [0.067, 0.07, 0.72], 0.015, Copper);
    }
    r.plate([-0.61, -0.57, 0.95], [0.42, 0.50, 0.10], 0.07, Shade);
    r.plate([-0.61, -0.57, 1.115], [0.45, 0.54, 0.13], 0.07, Sand);
    r.plate([-0.61, -0.57, 1.18], [0.34, 0.43, 0.05], 0.04, Soot);
    for y in [-0.70, -0.57, -0.44] {
        r.plate([-0.61, y, 1.21], [0.32, 0.047, 0.04], 0.01, Steel);
    }
}
