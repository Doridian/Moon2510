use super::{Paint::*, Rig};

pub(super) fn build(r: &mut Rig) {
    // The deck spans both track frames, with a step along either side.
    r.plate([-0.04, 0., 0.27], [1.46, 0.88, 0.18], 0.06, Iron);
    r.plate([-0.04, 0., 0.39], [1.42, 0.92, 0.17], 0.07, Team);
    for side in [-1., 1.] {
        r.plate([-0.1, side * 0.51, 0.35], [1.3, 0.2, 0.08], 0.035, Shade);
        r.plate([-0.75, side * 0.33, 0.39], [0.07, 0.14, 0.08], 0.02, Tail);
    }
    r.plate([0.67, 0., 0.37], [0.1, 0.84, 0.14], 0.04, Iron);
    r.plate([0.71, -0.26, 0.43], [0.08, 0.18, 0.08], 0.02, Lamp);

    // Offset cab with a broad visor, corner posts and a vented engine cover.
    r.plate([0.11, -0.21, 0.6], [0.66, 0.45, 0.28], 0.075, Glass);
    for x in [-0.17, 0.39] {
        r.plate([x, -0.41, 0.6], [0.075, 0.08, 0.28], 0.02, Team);
    }
    r.plate([0.11, -0.21, 0.76], [0.73, 0.51, 0.08], 0.03, Team);
    r.plate([0.46, -0.21, 0.72], [0.06, 0.29, 0.06], 0.015, Lamp);
    r.plate([-0.12, -0.34, 0.83], [0.1, 0.1, 0.08], 0.025, Gold);
    r.plate([-0.5, -0.21, 0.53], [0.44, 0.45, 0.15], 0.05, Steel);
    for x in [-0.61, -0.5, -0.39] {
        r.plate([x, -0.21, 0.61], [0.06, 0.32, 0.04], 0.015, Rubber);
    }

    // Striped counterweight directly behind the boom pivot.
    r.plate([-0.53, 0.25, 0.54], [0.4, 0.4, 0.18], 0.05, Shade);
    for x in [-0.66, -0.5] {
        r.beam([x, 0.11, 0.63], [x + 0.11, 0.39, 0.63], 0.06, Gold);
    }
    let pivot = [-0.27, 0.26, 0.56];
    let elbow = [0.22, 0.26, 0.83];
    let hinge = [0.82, 0.26, 0.37];
    r.plate([-0.27, 0.26, 0.51], [0.22, 0.3, 0.23], 0.045, Iron);
    r.beam(pivot, elbow, 0.19, Gold);
    r.beam(elbow, hinge, 0.155, Gold);
    r.plate(pivot, [0.13, 0.36, 0.13], 0.035, Steel);
    r.plate(elbow, [0.18, 0.25, 0.18], 0.045, Iron);
    r.plate(elbow, [0.1, 0.29, 0.1], 0.03, Silver);
    let ram = [0.18, 0.17, 0.59];
    r.beam([-0.05, 0.17, 0.47], ram, 0.085, Steel);
    r.beam(ram, [0.42, 0.17, 0.68], 0.05, Silver);
    r.beam([0.35, 0.26, 0.8], [0.86, 0.26, 0.4], 0.05, Steel);

    // An open scoop with side cheeks, dark wear plate and three bright teeth.
    r.plate([0.82, 0.17, 0.37], [0.11, 0.36, 0.11], 0.03, Iron);
    r.plate([0.82, 0.07, 0.24], [0.12, 0.56, 0.28], 0.035, Gold);
    r.plate([0.89, 0.07, 0.12], [0.26, 0.56, 0.07], 0.025, Iron);
    for y in [-0.17, 0.31] {
        r.plate([0.89, y, 0.21], [0.23, 0.07, 0.19], 0.025, Gold);
    }
    for y in [-0.1, 0.07, 0.24] {
        r.plate([1.015, y, 0.12], [0.105, 0.085, 0.06], 0.015, Silver);
    }
}
