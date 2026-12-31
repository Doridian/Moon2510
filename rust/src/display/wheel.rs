//! Wheel deltas are positive towards earlier rows. Accumulate the fractional
//! distance reported by touchpads and use one action per event so the map
//! picker reads at most one terrain preview during a fast fling.
use winit::event::{MouseScrollDelta, TouchPhase};

#[derive(Default)]
pub(super) struct Wheel {
    remainder: f64,
}

impl Wheel {
    pub(super) fn rows(
        &mut self,
        delta: MouseScrollDelta,
        phase: TouchPhase,
        scale: f32,
    ) -> Option<isize> {
        if phase == TouchPhase::Started || phase == TouchPhase::Cancelled {
            self.remainder = 0.;
        }
        if phase == TouchPhase::Cancelled {
            return None;
        }
        let rows = match delta {
            MouseScrollDelta::LineDelta(_, y) => -f64::from(y),
            MouseScrollDelta::PixelDelta(p) => -p.y / (40. * f64::from(scale)),
        };
        if !rows.is_finite() || !scale.is_finite() || scale <= 0. {
            self.remainder = 0.;
            return None;
        }
        let total = self.remainder + rows;
        self.remainder = if phase == TouchPhase::Ended {
            0.
        } else {
            total.fract()
        };
        let whole = total.trunc().clamp(-10., 10.) as isize;
        (whole != 0).then_some(whole)
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use winit::event::{MouseScrollDelta::*, TouchPhase::*};
    #[test]
    fn wheel_uses_logical_rows_and_discards_cancelled_gestures() {
        let mut wheel = Wheel::default();
        let pixels = |y| PixelDelta(winit::dpi::PhysicalPosition::new(80., y));
        assert_eq!(wheel.rows(LineDelta(0., -1.), Moved, 2.), Some(1));
        assert_eq!(wheel.rows(pixels(60.), Started, 2.), None);
        assert_eq!(wheel.rows(pixels(20.), Moved, 2.), Some(-1));
        assert_eq!(wheel.rows(pixels(-35.), Moved, 1.), None);
        assert_eq!(wheel.rows(pixels(-20.), Cancelled, 1.), None);
        assert_eq!(wheel.rows(pixels(-30.), Moved, 1.), None);
        assert_eq!(wheel.rows(pixels(-10.), Ended, 1.), Some(1));
        assert_eq!(wheel.rows(pixels(f64::NAN), Moved, 1.), None);
        assert_eq!(wheel.rows(pixels(0.), Moved, 1.), None);
        assert_eq!(wheel.rows(pixels(4e8), Moved, 1.), Some(-10));
        assert_eq!(wheel.rows(LineDelta(0., -0.5), Moved, 1.), None);
        assert_eq!(wheel.rows(LineDelta(0., -0.5), Moved, 1.), Some(1));
    }
}
