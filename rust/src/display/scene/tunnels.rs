//! Local layer view. Gates require an explicit order so a move to the
//! surface exit can never accidentally send the command vehicle below.
use super::{Canvas, INK, KeyCode, Layer, Player, Pos, Visibility, World};
use crate::Result;
use crate::display::App;
use moon2510::{
    objective::Ucs,
    world::{Command, Unit},
};

pub(super) const ACCESS: u32 = 0x68e4da;
const FLOOR: u32 = 0x59626c;
const ROCK: u32 = 0x161a23;

fn known(w: &World, p: Player, layer: Layer, at: Pos) -> bool {
    Visibility::on(w, p, layer, at) != Visibility::Unseen
}

pub(super) fn ground(w: &World, at: Pos) -> u32 {
    if w.standable_on(Layer::Tunnel, at) {
        FLOOR
    } else {
        ROCK
    }
}

pub(super) fn tile(c: &mut Canvas, w: &World, p: Player, at: Pos, [x, y]: [f32; 2], s: f32) {
    let color = ground(w, at);
    c.rect(x, y, s, s, color);
    if color == ROCK || s < 10. {
        return;
    }
    let wall = |dx, dy| {
        let Some(x) = at.x.checked_add_signed(dx) else {
            return true;
        };
        let Some(y) = at.y.checked_add_signed(dy) else {
            return true;
        };
        let q = Pos { x, y };
        known(w, p, Layer::Tunnel, q) && ground(w, q) == ROCK
    };
    // Cut stone walls and isolated guide lamps, independent of the
    // surface water, ore, bridges, ground atlas and time of day.
    let edge = (s * 0.13).min(6.);
    c.rect(x, y, s, 1., 0x4d5560);
    c.rect(x, y, 1., s, 0x4d5560);
    for (dx, dy) in [(0, -1), (0, 1), (-1, 0), (1, 0)] {
        if !wall(dx, dy) {
            continue;
        }
        let x = x + if dx == 1 { s - edge } else { 0. };
        let y = y + if dy == 1 { s - edge } else { 0. };
        let (a, b) = if dx != 0 { (edge, s) } else { (s, edge) };
        c.rect(x, y, a, b, if dx + dy < 0 { 0x90a2ae } else { 0x2b3542 });
        if (at.x + at.y).is_multiple_of(4) {
            c.rect(x + a * 0.25, y + b * 0.25, a * 0.5, b * 0.5, 0xf6b664);
        }
    }
}

pub(super) fn gate(c: &mut Canvas, [x, y]: [f32; 2], s: f32, layer: Layer) {
    let d = s * 0.43;
    c.rect(x - d, y - d, 2. * d, 2. * d, INK);
    let dir = if layer == Layer::Tunnel { -1. } else { 1. };
    for side in [-1., 1.] {
        c.line(
            [x + side * d * 0.8, y - d],
            [x + side * d * 0.8, y + d],
            s * 0.09,
            0x81a1b4,
        );
        for off in [-0.6, 0.05] {
            c.line(
                [x + side * d * 0.5, y + dir * d * off],
                [x, y + dir * d * (off + 0.45)],
                s * 0.09,
                ACCESS,
            );
        }
    }
}

/// The lower network at the exit is disconnected from the entrance.
pub(super) fn landmark(goal: Ucs, layer: Layer, at: Pos) -> Pos {
    if layer == Layer::Surface {
        if goal.goals()[0] {
            goal.exit()
        } else {
            goal.first()
        }
    } else if distance(at, goal.exit()) < distance(at, goal.first()) {
        goal.exit()
    } else if !goal.discovered() {
        goal.tunnel().unwrap_or(goal.first())
    } else {
        goal.first()
    }
}

pub(super) fn hint(goal: Ucs, layer: Layer, at: Pos) -> String {
    let task = match layer {
        Layer::Tunnel if goal.tunnel() == Some(at) => "TUNNEL   SCOUT SITE",
        Layer::Tunnel => "TUNNEL   E TO RETURN VIA GATE",
        Layer::Surface if !goal.goals()[0] => "SURFACE   FIRST GATE",
        Layer::Surface => "SURFACE   MOVE TO EXIT",
    };
    let detour = if layer == Layer::Surface && !goal.discovered() {
        "   E AT FIRST GATE FOR OPTIONAL DETOUR"
    } else {
        ""
    };
    format!(
        "#{}   {task} {},{}{detour}",
        goal.tracked().get(),
        at.x,
        at.y
    )
}

fn distance(a: Pos, b: Pos) -> u16 {
    let dx = a.x.abs_diff(b.x);
    let dy = a.y.abs_diff(b.y);
    dx.max(dy) + dx.min(dy) / 2
}

pub(super) fn defense_hint(w: &World, player: Player, selected: Option<&Unit>) -> String {
    if let Some(f) = selected.filter(|u| u.is_factory()) {
        return format!(
            "B ADD DEFENDER   {} CREDITS   {} TICKS   HOME COMMANDER",
            w.vehicle_cost(f.id()),
            w.vehicle_ticks(f.id())
        );
    }
    if player == Player(1) && w.gates().next().is_none() {
        if let Some((at, left)) = w.shaft_progress() {
            return format!(
                "SHAFT {},{}   READY IN {left} TICKS   L VIEW   HOME COMMANDER",
                at.x, at.y
            );
        }
        if let Some(id) = w.shaft_builder() {
            if selected.is_some_and(|u| u.id() == id) {
                return format!(
                    "G OVER CYAN TILE TO BUILD SHAFT   {} CREDITS   {} TICKS   RMB MOVE",
                    World::SHAFT_PRICE,
                    World::SHAFT_TICKS
                );
            }
            return "1 FIND SHAFT BUILDER   B PRODUCE   L SWITCH VIEW   HOME COMMANDER".into();
        }
    }
    "E ENTER NEAREST KNOWN GATE   L SWITCH VIEW   HOME COMMANDER".into()
}

impl App {
    pub(in crate::display) fn layer_key(&mut self, key: KeyCode) -> Result<bool> {
        let Some(state) = &self.state else {
            return Ok(false);
        };
        let w = self.visible_world(state);
        if !w.tunnels_enabled() {
            return Ok(false);
        }
        let layer = self.camera.layer;
        match key {
            KeyCode::Digit1
                if (state.game.objective().is_defense() || w.tutorial_ed1())
                    && state.player == Player(1) =>
            {
                let builder = w
                    .shaft_builder()
                    .and_then(|id| w.unit(id))
                    .ok_or("Constructor lost")?;
                self.camera.layer = builder.layer();
                self.camera.following = None;
                self.camera.focus = super::symbol(builder).0;
                self.selected = [builder.id()].into();
                self.drag_start = None;
                self.placing = None;
                self.headings.observe(w, state.player, self.camera.layer);
            }
            KeyCode::KeyG
                if (state.game.objective().is_defense() || w.tutorial_ed1())
                    && state.player == Player(1) =>
            {
                let unit = self
                    .single()
                    .filter(|&id| Some(id) == w.shaft_builder())
                    .ok_or("Press 1 to select the constructor")?;
                if w.shaft_busy(unit) || !w.tutorial_ed1() && w.gates().next().is_some() {
                    return Err("Shaft already ordered".into());
                }
                if w.tutorial_ed1() {
                    let at = w
                        .shaft_tiles(unit)
                        .next()
                        .ok_or("Move Gruz to the construction marker first")?;
                    self.queue(&[Command::Shaft { unit, at }])?;
                    return Ok(true);
                }
                let size = self
                    .window
                    .as_ref()
                    .map_or(winit::dpi::PhysicalSize::new(1200, 740), |win| {
                        win.inner_size()
                    });
                let (c, view, cursor) = self.pointer(size, w);
                let at = view
                    .pick(&c, w, cursor)
                    .filter(|&p| w.can_start_shaft(unit, p))
                    .ok_or("Hover a cyan tile beside the constructor")?;
                self.queue(&[Command::Shaft { unit, at }])?;
            }
            KeyCode::KeyL => {
                self.camera.focus = self.camera.position(w);
                self.camera.following = None;
                self.camera.layer = if layer == Layer::Surface {
                    Layer::Tunnel
                } else {
                    Layer::Surface
                };
                self.drag_start = None;
                self.placing = None;
                self.selected.clear();
                self.headings.observe(w, state.player, self.camera.layer);
            }
            KeyCode::KeyE => {
                let u = self
                    .single()
                    .and_then(|id| w.unit(id))
                    .filter(|u| {
                        u.layer() == layer
                            && u.player() == state.player
                            && u.building().is_none()
                            && !u.is_builder()
                            && !u.is_carrier()
                    })
                    .ok_or("Select one vehicle on this layer")?;
                if u.cargo() != 0 {
                    return Err("Unload the vehicle before entering a gate".into());
                }
                let to = w
                    .gates()
                    .filter(|&at| known(w, state.player, layer, at))
                    .min_by_key(|&at| (distance(u.pos(), at), at.y, at.x))
                    .ok_or("Scout a gate first")?;
                self.queue(&[Command::Enter { unit: u.id(), to }])?;
            }
            _ => return Ok(false),
        }
        Ok(true)
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::display::tests::client;
    use moon2510::{objective::Objective, session::TICKS_PER_TURN, world::UnitId};
    use winit::{dpi::PhysicalSize, event::MouseButton};

    #[test]
    fn gate_is_explicit_and_selection_follows_the_crossing() -> Result<()> {
        let mut state = client().state.unwrap();
        state.game = crate::Session::new(crate::terminal::tunnel_fixture(), 2)?;
        let mut app = App::new(state);
        let gate = Pos { x: 6, y: 6 };
        let surface = UnitId::new(1).unwrap();
        let tunnel = UnitId::new(2).unwrap();
        assert_eq!(app.single(), Some(surface));
        app.key(KeyCode::KeyE)?;
        assert_eq!(
            app.inputs,
            [Command::Enter {
                unit: surface,
                to: gate
            }]
        );
        app.key(KeyCode::Backspace)?;
        app.key(KeyCode::KeyL)?;
        assert!(app.selected.is_empty());
        let size = PhysicalSize::new(1200, 740);
        let v = app.camera.view(
            &Canvas::new(size.width, size.height),
            app.state.as_ref().unwrap().game.world(),
        );
        app.cursor = v.center(Pos { x: 5, y: 6 });
        app.click(size, MouseButton::Left)?;
        assert_eq!(app.single(), Some(tunnel));
        app.cursor = v.center(gate);
        app.click(size, MouseButton::Right)?;
        assert_eq!(
            app.inputs,
            [Command::Move {
                unit: tunnel,
                to: gate
            }]
        );
        app.key(KeyCode::Backspace)?;
        app.key(KeyCode::KeyE)?;
        assert_eq!(
            app.inputs,
            [Command::Enter {
                unit: tunnel,
                to: gate
            }]
        );
        app.submit()?;
        app.show_frame(TICKS_PER_TURN);
        assert_eq!(app.camera.layer, Layer::Surface);
        assert_eq!(app.single(), Some(tunnel));
        assert_eq!(
            app.state
                .as_ref()
                .unwrap()
                .game
                .world()
                .unit_at_on(Layer::Surface, gate)
                .unwrap()
                .id(),
            tunnel
        );
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_ucs2_shaft_uses_the_map_constructor_and_a_paid_order() -> Result<()> {
        let mut app = crate::display::tests::installed_defense()?;
        app.key(KeyCode::KeyL)?;
        assert_eq!(app.camera.layer, Layer::Tunnel);
        let mut c = Canvas::new(1200, 740);
        let state = app.state.as_ref().unwrap();
        app.frame(&mut c, state);
        app.key(KeyCode::Digit1)?;
        assert_eq!(app.camera.layer, Layer::Surface);
        let unit = app.single().unwrap();
        let state = app.state.as_ref().unwrap();
        let w = state.game.world();
        assert_eq!(w.shaft_builder(), Some(unit));
        let u = w.unit(unit).unwrap();
        assert!(app.model.as_ref().unwrap().resolve(u, w).is_some());
        assert_eq!(u.pos(), Pos { x: 80, y: 59 });
        let at = Pos { x: 81, y: 60 };
        assert!(w.shaft_tiles(unit).any(|p| p == at));
        let v = app.camera.view(&c, w);
        app.cursor = v.center(u.pos());
        assert!(app.key(KeyCode::KeyG).is_err());
        app.cursor = v.center(at);
        app.key(KeyCode::KeyG)?;
        assert_eq!(app.inputs, [Command::Shaft { unit, at }]);
        app.key(KeyCode::Backspace)?;
        app.key(KeyCode::KeyG)?;
        app.submit()?;
        app.show_frame(TICKS_PER_TURN);
        let state = app.state.as_ref().unwrap();
        let w = state.game.world();
        assert_eq!(w.credits(Player(1)), 3500);
        assert_eq!(w.shaft_progress(), Some((at, 500 - TICKS_PER_TURN as u16)));
        app.frame(&mut c, state);
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_ucs_gates_do_not_reveal_the_other_layer() -> Result<()> {
        let data = crate::Archive::open(std::path::Path::new(&std::env::var("MOON_WD")?))?;
        let (mission, land) = data.mission("!ds_ucsmission1")?;
        let (game, _) =
            crate::Session::ucs_tunnels_with_roster(land, &mission, &data.parameters()?, 12)?;
        let Objective::Ucs(goal) = game.objective() else {
            panic!("missing UCS route")
        };
        let mut state = client().state.unwrap();
        state.game = game.with_fog()?;
        state.player = Player(1);
        let mut app = App::new(state);
        assert_eq!(app.camera.layer, Layer::Surface);
        assert_eq!(app.single(), Some(goal.tracked()));
        // The commander's escorts can see the entrance on the surface.
        // Their sight must never reveal the chamber under the entrance.
        app.key(KeyCode::KeyE)?;
        assert_eq!(
            app.inputs,
            [Command::Enter {
                unit: goal.tracked(),
                to: goal.first()
            }]
        );
        app.key(KeyCode::Backspace)?;
        app.key(KeyCode::KeyL)?;
        let state = app.state.as_ref().unwrap();
        let w = state.game.world();
        assert_eq!(app.camera.layer, Layer::Tunnel);
        assert!(w.units().any(|u| u.layer() == Layer::Tunnel));
        assert_eq!(w.visible_units_on(state.player, Layer::Tunnel).count(), 0);
        let mut c = Canvas::new(1200, 740);
        let v = app.camera.view(&c, w);
        v.terrain(&mut c, w, state.player, None);
        assert!(!c.vertices.is_empty());
        assert!(c.vertices.iter().all(|p| p.color == c.vertices[0].color));
        app.frame(&mut c, state);
        assert_eq!(
            landmark(goal, Layer::Tunnel, goal.first()),
            goal.tunnel().unwrap()
        );
        assert_eq!(landmark(goal, Layer::Tunnel, goal.exit()), goal.exit());
        app.key(KeyCode::Home)?;
        assert_eq!(app.single(), Some(goal.tracked()));
        assert_eq!(app.camera.layer, Layer::Surface);
        Ok(())
    }
}
