//! The visible defense tick drives both the countdown and scheduled waves.
use super::{Canvas, GOLD, INK, MUTED, PAPER, Pos, View};
use moon2510::objective::{DEADLINE, WAVE_INTERVAL};
use moon2510::world::{TICKS_PER_SECOND, Unit};

fn timer(ticks: u64) -> String {
    // The final fractional second should still read 00:01.
    let seconds = ticks.div_ceil(u64::from(TICKS_PER_SECOND));
    format!("{:02}:{:02}", seconds / 60, seconds % 60)
}

fn waves(tick: u64) -> (u64, Option<u64>) {
    // Reinforcements stop strictly before the deadline.
    let count = ((DEADLINE - 1) / WAVE_INTERVAL).saturating_sub(tick / WAVE_INTERVAL);
    (
        count,
        (count > 0).then_some(WAVE_INTERVAL - tick % WAVE_INTERVAL),
    )
}

impl Canvas {
    pub(super) fn defense_header(
        &mut self,
        tick: u64,
        command: Option<&Unit>,
        layer: super::Layer,
    ) {
        let Some(unit) = command else {
            self.text(
                45.,
                41.,
                "UCS 2   COMMAND VEHICLE LOST   WAITING FOR RESULT",
                1.5,
                GOLD,
            );
            return;
        };
        let protect = format!(
            "UCS 2  PROTECT #{}  HULL {}/{}",
            unit.id().get(),
            unit.hp(),
            unit.max_hp()
        );
        self.text(
            45.,
            41.,
            &protect,
            (338. / (9. * protect.len() as f32)).min(1.4),
            GOLD,
        );
        if let Some((charge, max)) = unit.shield() {
            let shield = format!("SHIELD {charge}/{max}");
            self.text(
                393.,
                41.,
                &shield,
                (182. / (9. * shield.len() as f32)).min(1.4),
                super::art::SHIELD,
            );
        }
        if tick >= DEADLINE {
            // Survival alone does not trigger victory. The mission polls
            // its loss and enemy conditions after the last timed wave.
            self.text(
                595.,
                41.,
                "TIME UP   CLEAR REMAINING ATTACKERS",
                1.45,
                PAPER,
            );
        } else {
            let (count, next) = waves(tick);
            self.text(
                595.,
                41.,
                &format!("HOLD {}", timer(DEADLINE - tick)),
                1.5,
                PAPER,
            );
            let label = if count == 1 { "WAVE" } else { "WAVES" };
            self.text(750., 41., &format!("{count} {label} LEFT"), 1.3, PAPER);
            if let Some(next) = next {
                self.text(910., 41., &format!("NEXT {}", timer(next)), 1.3, GOLD);
            }
        }
        let label = match layer {
            super::Layer::Surface => "SURFACE",
            super::Layer::Tunnel => "TUNNEL",
        };
        self.text(1050., 41., label, 1.3, MUTED);
    }
}

impl View {
    pub(super) fn command_marker(&self, c: &mut Canvas, at: Pos) {
        let [x, y] = self.center(at);
        if !self.on_board(c, [x, y]) {
            self.waypoint(c, at);
            return;
        }
        // Keep the hull and health bar visible under a double chevron.
        let radius = (self.size * 0.67).max(10.);
        c.waypoint_ring([x, y], radius);
        for offset in [5., 11.] {
            let tip = y - radius - offset;
            for (width, color) in [(5., INK), (2.5, GOLD)] {
                for dx in [-8., 8.] {
                    c.line([x + dx, tip - 4.], [x, tip], width, color);
                }
            }
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn countdown_uses_simulation_ticks_and_excludes_deadline_wave() {
        assert_eq!(timer(DEADLINE), "50:00");
        assert_eq!(timer(1), "00:01");
        assert_eq!(timer(0), "00:00");
        assert_eq!(waves(0), (9, Some(WAVE_INTERVAL)));
        assert_eq!(waves(WAVE_INTERVAL - 1), (9, Some(1)));
        assert_eq!(waves(WAVE_INTERVAL), (8, Some(WAVE_INTERVAL)));
        assert_eq!(waves(DEADLINE - WAVE_INTERVAL), (0, None));
        assert_eq!(waves(DEADLINE + 100), (0, None));
    }
}
