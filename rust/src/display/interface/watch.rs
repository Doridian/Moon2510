//! Spectator controls dispatch the same local keys as the keyboard. Only
//! verified replay history supports stepping or a change of perspective.
use super::{App, Canvas, GOLD, KeyCode, Match, TEXT, button, frame, heading, label};
use crate::display::{
    TICKS_PER_TURN,
    scene::{INK, MUTED},
};
use moon2510::mission::Layer;

fn row<const N: usize>(
    c: &mut Canvas,
    cursor: [f32; 2],
    [x, y, w]: [f32; 3],
    items: [(&str, Option<KeyCode>); N],
    hit: &mut Option<KeyCode>,
) {
    let step = (w + 4.) / N as f32;
    for (i, (title, key)) in items.into_iter().enumerate() {
        let rect = [x + step * i as f32, y, step - 4., 38.];
        if let Some(key) = key {
            if button(c, rect, cursor, title, false) {
                *hit = Some(key);
            }
        } else {
            label(c, rect, title, MUTED);
        }
    }
}

impl App {
    pub(super) fn watch_panel(
        &self,
        c: &mut Canvas,
        state: &Match,
        cursor: [f32; 2],
    ) -> Option<KeyCode> {
        use KeyCode::*;
        let x = if self.dock.map { 168. } else { 0. };
        let y = c.h - 200.;
        let width = (c.w - x) / 3.;
        let w = width - 24.;
        let [viewer, time, camera] = [0., 1., 2.].map(|i| {
            let left = x + width * i;
            frame(c, 35, 0, [left, y, width, 168.]);
            left + 12.
        });
        let world = self.visible_world(state);
        let tick = world.tick();
        let replay = state.playback.is_some();
        let mode = if replay { "REPLAY" } else { "WATCH BOTS" };
        let status = if self.displayed_finished(state) || replay && !self.watching() {
            "FINISHED".to_owned()
        } else if self.running {
            format!("{}X", self.speed as u32)
        } else {
            "PAUSED".to_owned()
        };
        let vision = if !world.fog_enabled() {
            "FULL VISION".to_owned()
        } else if let Some(team) = world.team(state.player) {
            format!("TEAM {team} VISION")
        } else {
            "FOG OF WAR".to_owned()
        };
        let turn = tick.div_ceil(TICKS_PER_TURN as u64);
        let surface = self.camera.layer == Layer::Surface;
        let angle = if !surface {
            "TUNNEL".to_owned()
        } else if self.camera.perspective {
            format!("{:.0} DEG", self.camera.yaw.to_degrees())
        } else {
            "OVERHEAD".to_owned()
        };
        for (left, title, detail) in [
            (
                viewer,
                format!("{mode}   {status}"),
                format!("P{}   {vision}", state.player.0),
            ),
            (time, format!("TURN {turn}   TICK {tick}"), String::new()),
            (
                camera,
                format!("CAMERA   {angle}"),
                format!("ZOOM {:.2}X", self.camera.zoom),
            ),
        ] {
            heading(c, [left, y + 10., w, 29.], &title, GOLD);
            label(c, [left, y + 39., w, 23.], &detail, TEXT);
        }
        let filled = tick.saturating_sub(turn.saturating_sub(1) * TICKS_PER_TURN as u64);
        let step = (w + 4.) / TICKS_PER_TURN as f32;
        for i in 0..TICKS_PER_TURN {
            let color = if (i as u64) < filled { 0x67d6c2 } else { INK };
            c.rect(time + step * i as f32, y + 46., step - 4., 10., color);
        }

        let mut hit = None;
        let top = |left| [left, y + 70., w];
        let bottom = |left| [left, y + 114., w];
        if self.watching() {
            row(
                c,
                cursor,
                top(viewer),
                [
                    ("< PLAYER", Some(BracketLeft)),
                    ("PLAYER >", Some(BracketRight)),
                ],
                &mut hit,
            );
            row(
                c,
                cursor,
                bottom(viewer),
                [("H  HIDE HUD", Some(KeyH)), ("F1  HELP", Some(F1))],
                &mut hit,
            );
            let game = self.review_game(state);
            let previous = state
                .playback
                .as_ref()
                .and_then(|r| r.previous(self.review_back + 1))
                .is_some();
            let earlier = previous || tick > game.frame(0).tick();
            let later = self.review_back > 0 || tick < game.world().tick();
            row(
                c,
                cursor,
                top(time),
                [
                    ("< TICK", earlier.then_some(Comma)),
                    ("TICK >", later.then_some(Period)),
                ],
                &mut hit,
            );
            row(
                c,
                cursor,
                bottom(time),
                [
                    ("< TURN", previous.then_some(PageUp)),
                    ("TURN >", later.then_some(PageDown)),
                ],
                &mut hit,
            );
        } else {
            // Watching bots runs a live simulation with a fixed viewer.
            // Never send bracket keys (saved cameras) or history actions.
            let following = self.camera.following.and(self.camera.subject);
            let follow = self
                .single()
                .and_then(|id| world.unit(id))
                .is_some_and(|u| {
                    u.player() == state.player
                        && u.layer() == self.camera.layer
                        && u.building().is_none()
                });
            let combat = self
                .headings
                .combat(world, state.player, self.camera.layer)
                .is_some();
            let stop =
                following.is_some() && (self.single().is_none() || self.single() == following);
            row(
                c,
                cursor,
                top(viewer),
                [
                    (
                        if stop { "UNFOLLOW" } else { "FOLLOW" },
                        (follow || stop).then_some(F2),
                    ),
                    ("LAST SHOT", combat.then_some(F3)),
                ],
                &mut hit,
            );
            row(
                c,
                cursor,
                bottom(viewer),
                [
                    ("CENTER", Some(Home)),
                    (
                        if self.symbols_only {
                            "MODELS"
                        } else {
                            "SYMBOLS"
                        },
                        self.model.is_some().then_some(F10),
                    ),
                ],
                &mut hit,
            );
            let hints = if self.displayed_finished(state) || replay {
                ["END OF PLAYBACK", "CAMERA CONTROLS AVAILABLE"]
            } else {
                [
                    if self.running {
                        "ENTER   PAUSE"
                    } else {
                        "ENTER   RUN"
                    },
                    "SPACE   STEP ONE TURN",
                ]
            };
            for (i, hint) in hints.into_iter().enumerate() {
                label(c, [time, y + 70. + 44. * i as f32, w, 38.], hint, TEXT);
            }
        }
        row(
            c,
            cursor,
            top(camera),
            [
                ("< 15 DEG", surface.then_some(Semicolon)),
                ("NORTH", surface.then_some(Backslash)),
                ("15 DEG >", surface.then_some(Quote)),
            ],
            &mut hit,
        );
        row(
            c,
            cursor,
            bottom(camera),
            [
                ("ZOOM -", Some(Minus)),
                (
                    if self.camera.perspective {
                        "FLAT"
                    } else {
                        "3D"
                    },
                    surface.then_some(Backquote),
                ),
                ("ZOOM +", Some(Equal)),
            ],
            &mut hit,
        );
        hit
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::display::{MouseButton, tests::client, watch_test::replay};
    use moon2510::world::Player;

    fn hit(app: &App, x: f32, y: f32) -> Option<KeyCode> {
        let mut canvas = Canvas::new(1200, 740);
        let key = app.watch_panel(&mut canvas, app.state.as_ref().unwrap(), [x, y]);
        assert!(canvas.placements.portrait.is_none());
        assert!(
            canvas
                .vertices
                .iter()
                .all(|v| v.pos.iter().all(|n| n.abs() <= 1.))
        );
        key
    }

    fn click(app: &mut App, x: f32, y: f32) -> crate::Result<()> {
        let mut canvas = Canvas::new(1200, 740);
        assert!(app.dock_click(&mut canvas, [x, y], MouseButton::Left)?);
        assert!(app.inputs.is_empty());
        Ok(())
    }

    #[test]
    fn replay_dock_reviews_visible_ticks_and_switches_fog_without_advancing() -> crate::Result<()> {
        replay("dock", |mut app, saves| {
            for x in [600., 760.] {
                for y in [630., 674.] {
                    assert_eq!(hit(&app, x, y), None);
                }
            }
            app.submit()?;
            assert_eq!(hit(&app, 250., 674.), Some(KeyCode::KeyH));
            assert_eq!(hit(&app, 420., 674.), Some(KeyCode::F1));
            click(&mut app, 420., 630.)?;
            let state = app.state.as_ref().unwrap();
            let world = app.visible_world(state);
            assert_eq!((state.player, world.tick()), (Player(1), 1));
            let old = world.units().find(|u| u.player() == Player(0)).unwrap();
            assert!(!world.explored(state.player, old.pos()));
            for (x, y, tick) in [
                (760., 630., 2),
                (600., 630., 1),
                (600., 674., 0),
                (760., 674., 5),
            ] {
                click(&mut app, x, y)?;
                let state = app.state.as_ref().unwrap();
                assert_eq!(app.visible_world(state).tick(), tick);
                assert_eq!(state.game.save(), saves[0]);
            }
            assert_eq!(hit(&app, 760., 630.), None);
            assert_eq!(hit(&app, 760., 674.), None);
            Ok(())
        })
    }

    #[test]
    fn bots_leave_the_clock_and_viewer_fixed_during_camera_actions() -> crate::Result<()> {
        let mut state = client().state.unwrap();
        state.auto = true;
        let before = state.game.save();
        let mut app = App::new(state);
        for x in [600., 760.] {
            for y in [630., 674.] {
                assert_eq!(hit(&app, x, y), None);
            }
        }
        assert_eq!(hit(&app, 420., 630.), None);
        assert_eq!(hit(&app, 100., 674.), None);
        click(&mut app, 1130., 630.)?;
        assert_eq!(app.camera.yaw.to_degrees().round(), 15.);
        assert!(app.camera.perspective);
        app.dock.map = false;
        assert_eq!(hit(&app, 100., 674.), Some(KeyCode::Home));
        click(&mut app, 1000., 674.)?;
        assert!(!app.camera.perspective);
        app.camera.layer = Layer::Tunnel;
        assert_eq!(hit(&app, 1000., 674.), None);
        let state = app.state.as_ref().unwrap();
        assert_eq!(state.player, Player(0));
        assert_eq!(state.game.save(), before);
        Ok(())
    }
}
