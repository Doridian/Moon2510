//! LC surface construction is ordered from orbit, even before the first
//! local unit exists. Only the owner can see the pending landing sites.
use super::{Canvas, GOLD, INK, KeyCode, MUTED, PAPER, View};
use crate::{Match, Result, display::App};
use moon2510::world::{Command, Orbital, Player, World};

const HUMAN: Player = Player(1);
const MENU: [(KeyCode, &str, Orbital); 6] = [
    (KeyCode::KeyF, "F FACTORY", Orbital::Factory),
    (KeyCode::KeyP, "P CONTROLLER", Orbital::Controller),
    (KeyCode::KeyV, "V PANEL", Orbital::Panel),
    (KeyCode::KeyA, "A BATTERY", Orbital::Battery),
    (KeyCode::KeyM, "M MINE", Orbital::Mine),
    (KeyCode::KeyT, "T TOWER", Orbital::Tower),
];

fn origin(c: &Canvas, i: usize) -> [f32; 2] {
    [24. + i as f32 * 141., c.h - 50.]
}

pub(in crate::display) fn button(c: &Canvas, [x, y]: [f32; 2]) -> Option<KeyCode> {
    MENU.iter().enumerate().find_map(|(i, &(key, _, _))| {
        let [a, b] = origin(c, i);
        ((a..a + 135.).contains(&x) && (b..b + 42.).contains(&y)).then_some(key)
    })
}

impl App {
    pub(in crate::display) fn orbital_menu(&self, state: &Match) -> bool {
        !state.auto
            && !self.displayed_finished(state)
            && state.player == HUMAN
            && self.visible_world(state).has_orbit()
            && (self.orbital.is_some()
                || self
                    .single()
                    .and_then(|id| self.visible_world(state).unit(id))
                    .is_none_or(|u| u.production().is_none()))
    }

    pub(in crate::display) fn orbital_key(&mut self, key: KeyCode) -> Result<bool> {
        let Some(state) = &self.state else {
            return Ok(false);
        };
        let world = state.game.world();
        if !world.has_orbit() || state.player != HUMAN || state.auto || state.finished() {
            return Ok(false);
        }
        let Some(&(_, _, kind)) = MENU.iter().find(|&&(k, _, _)| k == key) else {
            return Ok(false);
        };
        if !world.orbital_unlocked(kind) {
            return Err("Locked during this lesson".into());
        }
        if world
            .orbital_cost(kind)
            .is_none_or(|n| n > self.available(world, HUMAN))
        {
            return Err("Insufficient credits for orbital construction".into());
        }
        self.orbital = Some(kind);
        self.drag_start = None;
        Ok(true)
    }

    pub(super) fn orbital_sites(&self, c: &mut Canvas, view: &View, state: &Match) {
        let w = self.visible_world(state);
        if state.player != HUMAN || !w.has_orbit() {
            return;
        }
        for (kind, at, remaining) in w.orbiting() {
            view.reservation(c, HUMAN, w.orbital_tiles(kind, at));
            let [x, y] = view.center(at);
            if view.intersects(c, [x, y]) {
                let text = format!("{remaining}T");
                let width = text.len() as f32 * 9.;
                c.rect(x - width / 2. - 2., y - 8., width + 4., 16., INK);
                c.text(x - width / 2., y - 4., &text, 1., GOLD);
            }
        }
        for &order in &self.inputs {
            if let Command::Orbit { building, at } = order {
                view.reservation(c, HUMAN, w.orbital_tiles(building, at));
            }
        }
        if let Some(building) = self.orbital
            && let Some(at) = view.pick(c, w, self.cursor.map(|p| p / c.scale))
        {
            let ok = w.can_orbit(building, at)
                && self
                    .preview(state, &[Command::Orbit { building, at }])
                    .is_ok();
            let color = if ok { 0x75efff } else { 0xff7964 };
            for tile in w.orbital_tiles(building, at) {
                view.site_cell(c, tile, color);
            }
            if !ok {
                let ([x, y], size) =
                    view.project_at([f32::from(at.x) + 0.5, f32::from(at.y) + 0.5]);
                let r = size * 0.3;
                for dx in [-r, r] {
                    c.line([x - dx, y - r], [x + dx, y + r], 2., color);
                }
            }
        }
    }

    pub(super) fn orbital_panel(&self, c: &mut Canvas, world: &World) {
        let available = self.available(world, HUMAN);
        for (i, &(_, name, kind)) in MENU.iter().enumerate() {
            let [x, y] = origin(c, i);
            let price = world.orbital_cost(kind).unwrap_or_default();
            let time = world.orbital_ticks(kind).unwrap_or_default();
            let active = self.orbital == Some(kind);
            c.rect(x, y, 135., 42., if active { 0x304653 } else { 0x172833 });
            c.text(x + 7., y + 6., name, 1.1, if active { GOLD } else { PAPER });
            c.text(
                x + 7.,
                y + 25.,
                &if world.orbital_unlocked(kind) {
                    format!("{price} CR {time}T")
                } else {
                    "LOCKED".into()
                },
                1.,
                if price <= available { MUTED } else { 0xff7964 },
            );
        }
        let (first, second) = if self.orbital.is_some() {
            ("RMB LAND   BACKSPACE CANCEL", "CYAN VALID   RED BLOCKED")
        } else {
            ("2 ARMY   3 FACTORY   B BUILD", "4 TARGET   RMB ORDER")
        };
        let text = self.notice.as_deref().unwrap_or(first);
        c.text(
            880.,
            c.h - 43.,
            text,
            (292. / (text.len() as f32 * 9.)).min(1.13),
            GOLD,
        );
        c.text(880., c.h - 24., second, 1.13, PAPER);
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::display::{MouseButton, PhysicalSize, TICKS_PER_TURN, tests::client};
    use moon2510::world::Pos;

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_lc7_landing_without_selected_unit() -> Result<()> {
        let wd = std::path::PathBuf::from(std::env::var("MOON_WD")?);
        let data = crate::Archive::open(&wd)?;
        let (mission, land) = data.mission("!ds_lcmission7")?;
        let mut open = crate::Session::lc7(land.clone(), &mission, &data.parameters()?, &data, 12)?;
        open.advance(crate::Host::new(2)?.seal()?)?;
        assert_eq!(
            crate::terminal::lc7_artifact(open.world(), HUMAN),
            open.world().lc7_point(10)
        );
        assert_eq!(crate::terminal::lc7_artifact(open.world(), Player(0)), None);
        let mut state = client().state.unwrap();
        state.player = HUMAN;
        state.game =
            crate::Session::lc7(land, &mission, &data.parameters()?, &data, 12)?.with_fog()?;
        let mut app = App::new(state);
        let mut host = crate::Host::new(2)?;
        app.state.as_mut().unwrap().game.advance(host.seal()?)?;
        app.show_frame(TICKS_PER_TURN);
        let home = app
            .state
            .as_ref()
            .unwrap()
            .game
            .world()
            .lc7_point(11)
            .unwrap();
        let building = Orbital::Controller;
        assert!(app.queue(&[Command::Orbit { building, at: home }]).is_err());
        for _ in 1..7 {
            app.state.as_mut().unwrap().game.advance(host.seal()?)?;
        }
        app.show_frame(TICKS_PER_TURN);
        assert!(app.selected.is_empty());
        let mut c = Canvas::new(1200, 740);
        let size = PhysicalSize::new(1200, 740);
        for (i, &(key, _, kind)) in MENU.iter().enumerate() {
            app.key(key)?;
            assert_eq!(app.orbital, Some(kind));
            assert!(!app.escape_leaves_match());
            app.key(KeyCode::Escape)?;
            assert!(app.escape_leaves_match());
            assert!(app.orbital.is_none());
            let [x, y] = origin(&c, i);
            app.cursor = [x + 10., y + 10.];
            app.click(size, MouseButton::Left)?;
            assert_eq!(app.orbital, Some(kind));
            app.key(KeyCode::Backspace)?;
        }
        let state = app.state.as_ref().unwrap();
        let w = state.game.world();
        assert_eq!(crate::terminal::lc7_artifact(w, HUMAN), None);
        let site = (home.x - 5..=home.x + 5)
            .map(|x| Pos { x, y: home.y })
            .find(|&p| w.can_orbit(building, p))
            .unwrap();
        assert_eq!(app.mission_guide(state).unwrap().target, Some(home));
        let cost = w.orbital_cost(building).unwrap();
        let ticks = w.orbital_ticks(building).unwrap();
        app.cursor = app.camera.view(&c, w).center(site);
        app.key(KeyCode::KeyP)?;
        app.frame(&mut c, app.state.as_ref().unwrap());
        app.click(size, MouseButton::Right)?;
        assert_eq!(app.inputs, [Command::Orbit { building, at: site }]);
        assert_eq!(
            app.planned_cost(app.state.as_ref().unwrap().game.world()),
            cost
        );
        app.key(KeyCode::KeyP)?;
        assert!(app.click(size, MouseButton::Right).is_err());
        app.key(KeyCode::Backspace)?;
        assert_eq!(app.inputs.len(), 1);
        app.submit()?;
        app.show_frame(TICKS_PER_TURN);
        let state = app.state.as_ref().unwrap();
        let w = state.game.world();
        assert_eq!(crate::terminal::lc7_artifact(w, HUMAN), None);
        assert_eq!(
            w.orbiting().next(),
            Some((building, site, ticks - TICKS_PER_TURN as u16))
        );
        app.frame(&mut c, state);
        Ok(())
    }
}
