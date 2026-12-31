//! Browse owned units on the displayed layer. Rebuild the page from
//! the visible frame on every draw and click, including during LAN play.
use super::{App, Canvas, GOLD, TEXT, Unit, UnitId, button, frame, health, inside, label};
use crate::Result;
use moon2510::mission::Layer;

const ROWS: usize = 10;
const LEFT: f32 = 576.;
const WIDTH: f32 = 600.;
const ROW: f32 = 36.;

#[derive(Debug, Default, Clone, Copy, PartialEq, Eq)]
pub(in crate::display::interface) struct Page {
    buildings: bool,
    index: usize,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub(in crate::display::interface) enum Browse {
    Page(Page),
    Select(UnitId),
    Stay,
}

impl App {
    fn roster_units(&self, buildings: bool) -> impl Iterator<Item = &Unit> {
        self.selection_frame()
            .into_iter()
            .flat_map(move |(world, player)| {
                world.units().filter(move |u| {
                    u.player() == player
                        && u.layer() == self.camera.layer
                        && u.building().is_some() == buildings
                })
            })
    }

    pub(in crate::display) fn next_vehicle(&mut self) -> Result<()> {
        if self.selection_frame().is_none() {
            return Ok(());
        }
        let current = self.single();
        let units = self.roster_units(false).map(Unit::id);
        let id = if self.shift {
            units.max_by_key(|&id| (current.is_some_and(|n| id < n), id))
        } else {
            units.min_by_key(|&id| (current.is_some_and(|n| id <= n), id))
        }
        .ok_or("No vehicles on this layer")?;
        self.roster_select(id)
    }

    fn roster_select(&mut self, id: UnitId) -> Result<()> {
        let Some((world, player)) = self.selection_frame() else {
            return Ok(());
        };
        if !world
            .unit(id)
            .is_some_and(|u| u.player() == player && u.layer() == self.camera.layer)
        {
            return Ok(());
        }
        self.selected = [id].into();
        self.selection_page = None;
        self.placing = None;
        self.advance = None;
        self.orbital = None;
        self.center_selection()
    }

    pub(in crate::display::interface) fn roster_action(&mut self, action: Browse) -> Result<()> {
        match action {
            Browse::Page(page) => self.dock.roster = page,
            Browse::Select(id) => {
                self.roster_select(id)?;
                self.close_menu();
            }
            Browse::Stay => {}
        }
        Ok(())
    }

    pub(in crate::display::interface) fn roster_menu(
        &self,
        c: &mut Canvas,
        cursor: [f32; 2],
    ) -> Option<Browse> {
        let (world, _) = self.selection_frame()?;
        let Page { buildings, index } = self.dock.roster;
        let count = self.roster_units(buildings).count();
        let last = count.saturating_sub(1) / ROWS;
        let index = index.min(last);
        let h = 20. + (ROWS + 3) as f32 * ROW;
        let top = c.h - 32. - h;
        let area = [LEFT, top, WIDTH, h];
        let row = |i: usize| top + 10. + ROW * i as f32;
        let x = LEFT + 10.;
        let w = WIDTH - 20.;
        let mut hit = inside(area, cursor).then_some(Browse::Stay);
        frame(c, 0, 0, area);
        for (i, text) in ["VEHICLES", "BUILDINGS"].into_iter().enumerate() {
            let tab = i == 1;
            if button(
                c,
                [x + 180. * i as f32, row(0), 176., 32.],
                cursor,
                text,
                buildings == tab,
            ) {
                hit = Some(Browse::Page(Page {
                    buildings: tab,
                    index: 0,
                }));
            }
        }
        let layer = if self.camera.layer == Layer::Surface {
            "SURFACE"
        } else {
            "TUNNELS"
        };
        label(
            c,
            [x + 360., row(0), w - 360., 32.],
            &format!("{layer}   {count}"),
            GOLD,
        );
        let columns = [(4., 260.), (268., 150.), (422., 154.)];
        let column = |i: usize, y| [x + columns[i].0, y, columns[i].1, 28.];
        for (i, text) in ["SELECT AND CENTER", "POSITION", "HEALTH"]
            .into_iter()
            .enumerate()
        {
            label(c, column(i, row(1)), text, GOLD);
        }
        if count == 0 {
            label(c, [x, row(2), w, 32.], "NONE ON THIS LAYER", TEXT);
        }
        for (i, u) in self
            .roster_units(buildings)
            .skip(index * ROWS)
            .take(ROWS)
            .enumerate()
        {
            let y = row(i + 2);
            let id = u.id();
            let hover = button(c, [x, y, w, 33.], cursor, "", self.selected.contains(&id));
            if hover {
                hit = Some(Browse::Select(id));
            }
            let color = if hover { GOLD } else { TEXT };
            let pos = u.pos();
            label(
                c,
                column(0, y),
                &format!("{} #{}", self.selection_title(world, u), id.get()),
                color,
            );
            label(c, column(1, y), &format!("{}, {}", pos.x, pos.y), color);
            label(
                c,
                column(2, y),
                &format!("{} / {}", u.hp(), u.max_hp()),
                color,
            );
            health(c, [x + 432., y + 26., 134., 3.], u);
        }
        let bottom = row(ROWS + 2);
        if index > 0 && button(c, [x, bottom, 110., 32.], cursor, "PREV", false) {
            hit = Some(Browse::Page(Page {
                buildings,
                index: index - 1,
            }));
        }
        if index < last && button(c, [x + w - 110., bottom, 110., 32.], cursor, "NEXT", false) {
            hit = Some(Browse::Page(Page {
                buildings,
                index: index + 1,
            }));
        }
        let info = if last > 0 {
            format!("PAGE {} / {}", index + 1, last + 1)
        } else {
            "N   NEXT VEHICLE".into()
        };
        label(c, [x + 112., bottom, w - 224., 32.], &info, TEXT);
        hit
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::display::{KeyCode, MouseButton, tests::client};
    use moon2510::{
        land::Land,
        session::Session,
        world::{Command, Player, Pos, World},
    };

    fn army() -> Result<(App, Vec<UnitId>, UnitId, UnitId)> {
        let mut world = World::new(Land::flat(48, 16)?, 4);
        let enemy = world.spawn(Player(1), Pos { x: 5, y: 6 })?;
        let factory = world.spawn_factory(Player(0), Pos { x: 4, y: 6 })?;
        let mut units = Vec::new();
        for x in 3..26 {
            units.push(world.spawn(Player(0), Pos { x, y: 5 })?);
        }
        let mut state = client().state.unwrap();
        state.game = Session::new(world, 2)?.with_fog()?;
        let mut app = App::new(state);
        app.selected = [units[0]].into();
        app.queue(&[Command::Stop { unit: units[0] }])?;
        Ok((app, units, factory, enemy))
    }

    #[test]
    fn roster_pages_select_and_center_without_issuing_orders() -> Result<()> {
        for (w, h) in [(600, 370), (1200, 740), (1920, 1080), (1100, 1300)] {
            let (mut app, units, factory, _) = army()?;
            let before = app.state.as_ref().unwrap().game.save();
            let inputs = app.inputs.clone();
            let mut c = Canvas::new(w, h);
            let row = |i: usize| c.h - 32. - 20. - 13. * ROW + 26. + ROW * i as f32;
            let (first, tabs, controls) = (row(2), row(0), row(12));
            let mut click = |app: &mut App, x, y| -> Result<()> {
                assert!(app.dock_click(&mut c, [x, y], MouseButton::Left)?);
                Ok(())
            };
            app.dock.menu = true;
            click(&mut app, 1100., controls)?;
            click(&mut app, 1100., controls)?;
            click(&mut app, 700., first + 3. * ROW)?;
            assert!(app.dock.menu);
            click(&mut app, 700., first + 2. * ROW)?;
            assert!(!app.dock.menu);
            assert_eq!(app.single(), Some(units[22]));
            assert_eq!(app.camera.focus, [25.5, 5.5]);
            app.dock.menu = true;
            click(&mut app, 630., controls)?;
            click(&mut app, 700., first)?;
            assert_eq!(app.single(), Some(units[10]));
            app.dock.menu = true;
            click(&mut app, 850., tabs)?;
            assert!(app.dock.menu);
            click(&mut app, 700., first)?;
            assert_eq!(app.single(), Some(factory));
            assert!(!app.dock.menu);
            assert_eq!(app.inputs, inputs);
            assert_eq!(app.state.as_ref().unwrap().game.save(), before);
            app.key(KeyCode::Backspace)?;
            assert!(app.inputs.is_empty());
        }
        Ok(())
    }

    #[test]
    fn roster_skips_foreign_sites_and_cycles_only_current_layer_vehicles() -> Result<()> {
        let (mut app, units, factory, enemy) = army()?;
        assert_eq!(
            app.roster_units(true).map(Unit::id).collect::<Vec<_>>(),
            [factory]
        );
        assert_eq!(
            app.roster_units(false).map(Unit::id).collect::<Vec<_>>(),
            units
        );
        app.roster_select(enemy)?;
        assert_eq!(app.single(), Some(units[0]));
        app.shift = true;
        app.dock.menu = true;
        app.key(KeyCode::KeyN)?;
        assert!(!app.dock.menu);
        assert_eq!(app.single(), units.last().copied());
        app.shift = false;
        app.key(KeyCode::KeyN)?;
        assert_eq!(app.single(), Some(units[0]));
        app.camera.layer = Layer::Tunnel;
        app.roster_select(factory)?;
        assert_eq!(app.single(), Some(units[0]));
        assert!(app.next_vehicle().is_err());
        assert_eq!(app.roster_units(false).count(), 0);
        app.camera.layer = Layer::Surface;
        app.state.as_mut().unwrap().auto = true;
        let mut c = Canvas::new(1200, 740);
        assert_eq!(app.roster_menu(&mut c, [700., 300.]), None);
        app.next_vehicle()?;
        assert_eq!(app.single(), Some(units[0]));
        Ok(())
    }
}
