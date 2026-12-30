//! Basin ore hauler. The cab roof and hatch set the same silhouette
//! bounds with either an empty or a full skip.
use super::{Paint::*, Rig};

pub(super) fn build(r: &mut Rig, loaded: bool) {
    r.plate([-0.01, 0., 0.29], [1.67, 0.94, 0.19], 0.10, Iron);

    // Forward cab with a wraparound windscreen under a projecting visor.
    r.plate([0.56, 0., 0.45], [0.61, 0.93, 0.20], 0.10, Team);
    r.plate([0.55, 0., 0.645], [0.49, 0.81, 0.22], 0.09, Glass);
    r.plate([0.54, 0., 0.79], [0.55, 0.88, 0.10], 0.10, Team);
    r.plate([0.49, -0.09, 0.86], [0.23, 0.33, 0.055], 0.06, Shade);
    r.plate([0.797, 0., 0.645], [0.04, 0.05, 0.21], 0.01, Steel);
    r.plate([0.85, 0., 0.335], [0.14, 0.94, 0.12], 0.055, Steel);
    r.plate([0.865, 0., 0.462], [0.04, 0.36, 0.12], 0.015, Rubber);

    // Recessed floor, cab guard and hinged tailgate. Leave the dark floor
    // exposed between the bright side rails when the skip is empty.
    r.plate([-0.34, 0., 0.42], [1.04, 1.08, 0.14], 0.06, Iron);
    r.plate([0.19, 0., 0.59], [0.11, 1.13, 0.38], 0.04, Steel);
    r.plate([-0.82, 0., 0.57], [0.12, 0.94, 0.31], 0.045, Shade);
    for side in [-1., 1.] {
        r.plate([0.53, side * 0.51, 0.40], [0.55, 0.16, 0.15], 0.05, Shade);
        r.plate([0.87, side * 0.29, 0.47], [0.07, 0.14, 0.09], 0.025, Lamp);
        r.plate([-0.89, side * 0.40, 0.435], [0.05, 0.11, 0.09], 0.015, Tail);

        r.plate([-0.35, side * 0.50, 0.57], [1.045, 0.13, 0.32], 0.05, Team);
        r.plate([-0.35, side * 0.50, 0.74], [1.07, 0.14, 0.05], 0.05, Silver);
        for x in [-0.61, -0.18] {
            r.beam(
                [x, side * 0.56, 0.43],
                [x + 0.13, side * 0.56, 0.72],
                0.065,
                Shade,
            );
        }
        r.beam(
            [0.79, side * 0.32, 0.53],
            [0.72, side * 0.39, 0.75],
            0.055,
            Silver,
        );
    }

    if loaded {
        // Overlapping chunks rise above the rim. Cant the top layer across
        // the seams so the load reads as a pile even from directly above.
        r.plate([-0.55, -0.21, 0.60], [0.42, 0.43, 0.27], 0.13, Ore);
        r.plate([-0.54, 0.17, 0.615], [0.43, 0.49, 0.29], 0.15, Gold);
        r.plate([-0.14, -0.20, 0.625], [0.48, 0.45, 0.30], 0.16, Ore);
        r.plate([-0.10, 0.22, 0.59], [0.43, 0.40, 0.25], 0.12, Ore);
        r.beam([-0.54, -0.30, 0.70], [-0.42, -0.06, 0.75], 0.17, Gold);
        r.beam([-0.43, 0.08, 0.75], [-0.23, 0.21, 0.69], 0.19, Ore);
        r.beam([-0.15, 0.12, 0.71], [-0.04, -0.10, 0.74], 0.15, Gold);
    }
}
