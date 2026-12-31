//! Choose the local controller against the accepted, unstarted opening.
//! Moving the highlight never rebuilds the map or updates a lobby.
use super::{Canvas, GOLD, KeyCode, MUTED, Map, Mode, PAPER, Player, Setup, map_label, terrain_id};
use crate::{
    Result,
    display::{art, interface},
};
use moon2510::parameters::Parameters;

#[derive(Clone, Copy, Debug, PartialEq)]
pub(in crate::display::browser) enum Input {
    Open,
    Back,
    Select(u8),
    Watch,
    Accept,
}

pub(super) struct List {
    human: Option<u8>,
    rows: Vec<Seat>,
}

struct Seat {
    slot: u8,
    team: String,
    faction: &'static str,
    start: String,
    product: String,
    terms: String,
}

// Mission race hints select artwork in stock skirmishes. Public placements
// compress away unusable owners, so use the deployment's original slot IDs.
fn map_races(setup: &Setup, params: Option<&Parameters>) -> Option<Vec<u8>> {
    let Map::Mission(dir, name) = &setup.opts.map else {
        return None;
    };
    let world = setup.game.world();
    if world.builder_skirmish()
        || world
            .players()
            .all(|owner| world.placed_faction(owner).is_some())
    {
        return None;
    }
    let (map, land) = crate::archive(dir).ok()?.mission(name).ok()?;
    if terrain_id(&land) != setup.terrain {
        return None;
    }
    if setup.opts.placements.is_some() {
        let deployment =
            crate::Deployment::read(land, &map, params?, setup.opts.seed.unwrap_or(2510)).ok()?;
        deployment
            .slots()
            .iter()
            .map(|slot| {
                map.starts()
                    .iter()
                    .find(|s| s.slot == *slot)
                    .map(|s| s.race)
            })
            .collect()
    } else {
        Some(map.starts().iter().map(|s| s.race).collect())
    }
}

impl List {
    fn new(setup: &Setup) -> Self {
        // Optional names are resolved once on open, never during drawing.
        let params = setup
            .opts
            .placements
            .as_ref()
            .and_then(|path| crate::archive(path).ok()?.parameters().ok());
        let hints = map_races(setup, params.as_ref()).unwrap_or_default();
        let world = setup.game.world();
        let rows = world
            .players()
            .map(|owner| {
                let slot = owner.0;
                let faction = match world
                    .placed_faction(owner)
                    .or_else(|| world.factory_race())
                    .or_else(|| hints.get(usize::from(slot)).copied())
                {
                    Some(1) => "UCS",
                    Some(2) => "ED",
                    Some(3) => "LC",
                    _ => "-",
                };
                let team = world
                    .team(owner)
                    .map_or_else(|| "SOLO".into(), |id| format!("T{id}"));
                let units = || world.units().filter(move |u| u.player() == owner);
                // Same anchor as the numbered pins in preview::draw. Installed
                // builders and crowded starts can move away from the map marker.
                let start = units()
                    .find(|u| u.is_factory() || u.is_builder())
                    .or_else(|| units().next())
                    .map_or_else(|| "-".into(), |u| format!("{}, {}", u.pos().x, u.pos().y));
                let terms = world.factory_terms_for(owner).or_else(|| {
                    let id = units()
                        .find(|u| u.is_factory() && !world.is_airfield(u.id()))?
                        .id();
                    Some((world.vehicle_cost(id), world.vehicle_ticks(id)))
                });
                let product = if world.factory_design_for(owner).is_some() {
                    setup
                        .opts
                        .factory_design
                        .as_ref()
                        .map_or_else(|| "CUSTOM".into(), |[hull, gun]| format!("{hull} + {gun}"))
                } else if let Some(ids) = world.placed_design(owner) {
                    params
                        .as_ref()
                        .and_then(|par| par.ground_names(ids).ok())
                        .map_or_else(
                            || "FACTION DEFAULT".into(),
                            |(hull, gun)| format!("{hull} + {gun}"),
                        )
                } else if world.builder_skirmish() || terms.is_some() {
                    "DEFAULT".into()
                } else {
                    "NO FACTORY".into()
                };
                let terms = terms.map_or_else(
                    || "-".into(),
                    |(price, ticks)| format!("{price} CR   {ticks} T"),
                );
                Seat {
                    slot,
                    team,
                    faction,
                    start,
                    product,
                    terms,
                }
            })
            .collect();
        let human =
            (!matches!(setup.opts.mode, Mode::Demo)).then_some(setup.opts.host_slot.unwrap_or(0));
        Self { human, rows }
    }

    fn row_height(&self) -> f32 {
        (480. / self.rows.len().max(1) as f32).min(48.)
    }

    fn bottom(&self) -> f32 {
        108. + self.row_height() * self.rows.len() as f32
    }

    fn origin(&self, c: &Canvas) -> [f32; 2] {
        [(c.w - 1160.) * 0.5, (c.h - self.bottom() - 106.) * 0.5]
    }

    fn row(&self, i: usize) -> [f32; 4] {
        let h = self.row_height();
        [16., 108. + i as f32 * h, 1128., h - 2.]
    }

    fn buttons(&self) -> [([f32; 4], Input, &'static str); 3] {
        let y = self.bottom() + 40.;
        [
            ([16., y, 264., 50.], Input::Back, "ESC  BACK"),
            ([292., y, 356., 50.], Input::Watch, "W  WATCH BOTS"),
            ([660., y, 484., 50.], Input::Accept, "ENTER  APPLY"),
        ]
    }
}

impl Setup {
    fn fresh_roster(&self) -> bool {
        self.local_seats()
            && self.opts.recover.is_none()
            && self.network.is_none()
            && self.game.world().tick() == 0
    }

    pub(super) fn edit_seats(&mut self, input: Input) -> Result<()> {
        if input == Input::Back || !self.fresh_roster() {
            self.seats = None;
            return Ok(());
        }
        if input == Input::Open {
            self.seats = Some(List::new(self));
            return Ok(());
        }
        let Some(list) = &mut self.seats else {
            return Ok(());
        };
        match input {
            Input::Select(slot) if list.rows.iter().any(|s| s.slot == slot) => {
                list.human = Some(slot)
            }
            Input::Watch => list.human = None,
            Input::Accept => {
                let slot = list.human;
                self.set_seat(slot)?;
                self.seats = None;
            }
            _ => {}
        }
        Ok(())
    }

    pub(super) fn seats_key(&self, key: KeyCode) -> Option<Input> {
        let list = self.seats.as_ref()?;
        let n = list.rows.len();
        let cursor = list
            .rows
            .iter()
            .position(|s| Some(s.slot) == list.human)
            .unwrap_or(n);
        let pick = |i: usize| {
            list.rows
                .get(i)
                .map_or(Input::Watch, |s| Input::Select(s.slot))
        };
        use KeyCode::*;
        Some(match key {
            Escape | KeyP => Input::Back,
            KeyW => Input::Watch,
            Home => pick(0),
            End => pick(n.saturating_sub(1)),
            ArrowUp | ArrowLeft => pick((cursor + n) % (n + 1)),
            ArrowDown | ArrowRight | Tab => pick((cursor + 1) % (n + 1)),
            Enter | NumpadEnter | Space => Input::Accept,
            _ => return None,
        })
    }

    pub(super) fn seats_click(&self, c: &Canvas, physical: [f32; 2]) -> Option<Input> {
        let list = self.seats.as_ref()?;
        let [x, y] = list.origin(c);
        let [u, v] = physical.map(|p| p / c.scale);
        let hit = |[l, t, w, h]: [f32; 4]| {
            (x + l..x + l + w).contains(&u) && (y + t..y + t + h).contains(&v)
        };
        list.rows
            .iter()
            .enumerate()
            .find_map(|(i, s)| hit(list.row(i)).then_some(Input::Select(s.slot)))
            .or_else(|| {
                list.buttons()
                    .into_iter()
                    .find_map(|(r, input, _)| hit(r).then_some(input))
            })
    }

    pub(super) fn draw_seats(&self, c: &mut Canvas) {
        let Some(list) = self.seats.as_ref().filter(|_| self.fresh_roster()) else {
            return;
        };
        let [x, y] = list.origin(c);
        let rect = |[l, t, w, h]: [f32; 4]| [x + l, y + t, w, h];
        interface::frame(c, 0, 0, [x, y, 1160., list.bottom() + 106.]);
        interface::frame(c, 35, 0, rect([16., 12., 1128., 52.]));
        interface::heading(c, rect([26., 12., 448., 52.]), "LOCAL PLAYERS", GOLD);
        let info = format!(
            "{}     {} PLAYERS     FOG {}",
            map_label(&self.opts),
            list.rows.len(),
            if self.opts.fog { "ON" } else { "OFF" }
        );
        interface::label(c, rect([480., 12., 650., 52.]), &info, PAPER);
        let columns = |top, height| {
            [
                (32., 96.),
                (132., 90.),
                (226., 142.),
                (372., 112.),
                (488., 120.),
                (612., 326.),
                (942., 192.),
            ]
            .map(|(l, w)| rect([l, top, w, height]))
        };
        interface::frame(c, 23, 0, rect([16., 70., 1128., 34.]));
        for (r, title) in columns(70., 34.).into_iter().zip([
            "PLAYER",
            "TEAM",
            "CONTROL",
            "FACTION",
            "START",
            "FACTORY PRODUCT",
            "COST / TICKS",
        ]) {
            interface::label(c, r, title, GOLD);
        }
        for (i, seat) in list.rows.iter().enumerate() {
            let [l, t, w, h] = list.row(i);
            let mine = Some(seat.slot) == list.human;
            interface::frame(c, 3, if mine { 4 } else { 0 }, rect([l, t, w, h]));
            let color = art::team(Player(seat.slot));
            c.rect(x + l + 6., y + t + 5., 5., h - 10., color);
            let cells = columns(t, h);
            interface::label(c, cells[0], &format!("P{}", seat.slot), color);
            interface::label(c, cells[1], &seat.team, PAPER);
            interface::label(
                c,
                cells[2],
                if mine { "HUMAN" } else { "BOT" },
                if mine { GOLD } else { MUTED },
            );
            for (r, text) in
                cells[3..]
                    .iter()
                    .zip([seat.faction, &seat.start, &seat.product, &seat.terms])
            {
                interface::label(c, *r, text, if mine { GOLD } else { PAPER });
            }
        }
        let hint = self.error.as_deref().unwrap_or(if list.human.is_none() {
            "All players are bots. Use Up/Down or click a player to take control."
        } else if !self.opts.builders
            && self.opts.placements.is_none()
            && matches!(self.opts.map, Map::Mission(..))
        {
            "Choose a player with Up/Down or a click. Map factions affect appearance only."
        } else {
            "Use Up/Down or click a player. Bots control the remaining slots."
        });
        interface::label(
            c,
            rect([18., list.bottom() + 2., 1124., 36.]),
            hint,
            if self.error.is_some() { GOLD } else { PAPER },
        );
        for (r, input, title) in list.buttons() {
            if input == Input::Accept {
                interface::frame(c, 3, 8, rect(r));
                interface::label(c, rect(r), title, GOLD);
            } else {
                interface::button(
                    c,
                    rect(r),
                    [f32::NAN; 2],
                    title,
                    input == Input::Watch && list.human.is_none(),
                );
            }
        }
    }
}

#[cfg(test)]
mod tests {
    use super::super::{Action, Picker};
    use super::*;

    fn setup(flags: &[&str]) -> Result<Setup> {
        Setup::new(crate::options::parse(
            "skirmish".into(),
            flags.iter().copied().map(String::from),
        )?)
    }

    fn press(menu: &mut Setup, key: KeyCode) {
        let input = menu.key(key).unwrap();
        assert!(matches!(input, Action::Seats(_)));
        assert!(menu.apply(input).is_none());
        assert!(menu.error.is_none(), "{:?}", menu.error);
    }

    #[test]
    fn seat_selection_is_modal_until_confirmed_and_keeps_the_opening() -> Result<()> {
        use KeyCode::*;
        let mut menu = setup(&["--arena", "--players", "16", "--fog"])?;
        menu.change(2, true)?;
        let before = menu.preview_save();
        press(&mut menu, KeyP);
        let list = menu.seats.as_ref().unwrap();
        assert_eq!(list.rows.len(), 16);
        assert_eq!(list.rows[15].team, "T1");
        assert_eq!(list.human, Some(0));
        for key in [KeyN, KeyT, KeyM, Digit1] {
            assert_eq!(menu.key(key), None);
        }
        press(&mut menu, End);
        assert_eq!(menu.seats.as_ref().unwrap().human, Some(15));
        press(&mut menu, Escape);
        assert!(menu.opts.host_slot.is_none());
        press(&mut menu, KeyP);
        press(&mut menu, KeyW);
        press(&mut menu, Enter);
        assert!(matches!(menu.opts.mode, Mode::Demo));
        press(&mut menu, KeyP);
        assert!(menu.seats.as_ref().unwrap().human.is_none());
        press(&mut menu, ArrowUp);
        press(&mut menu, Enter);
        assert_eq!(menu.opts.host_slot, Some(15));
        assert!(matches!(menu.opts.mode, Mode::Play));
        assert_eq!(menu.preview_save(), before);
        Ok(())
    }

    #[test]
    fn clicks_only_hit_visible_rows_and_actions_at_any_scale() -> Result<()> {
        for players in ["2", "16"] {
            let mut menu = setup(&["--arena", "--players", players])?;
            press(&mut menu, KeyCode::KeyP);
            let list = menu.seats.as_ref().unwrap();
            for (w, h) in [(600, 370), (900, 1400), (2560, 1080)] {
                let mut c = Canvas::new(w, h);
                menu.draw_seats(&mut c);
                assert!(!c.vertices.is_empty());
                assert!(
                    c.vertices
                        .iter()
                        .all(|v| v.pos.iter().all(|p| p.abs() <= 1.001))
                );
                let [x, y] = list.origin(&c);
                let click = |l, t| menu.click(&c, [(x + l) * c.scale, (y + t) * c.scale]);
                for (i, s) in list.rows.iter().enumerate() {
                    let [l, t, w, h] = list.row(i);
                    assert_eq!(
                        click(l + w * 0.5, t + h * 0.5),
                        Some(Action::Seats(Input::Select(s.slot)))
                    );
                    assert_eq!(click(l + 4., t + h + 1.), None);
                }
                for ([l, t, w, h], input, _) in list.buttons() {
                    assert_eq!(click(l + w * 0.5, t + h * 0.5), Some(Action::Seats(input)));
                }
            }
        }
        Ok(())
    }

    #[test]
    fn even_tick_zero_saves_cannot_open_the_position_list() -> Result<()> {
        let fresh = setup(&["--arena", "--fog"])?;
        let mut opts = fresh.opts;
        opts.load = Some("save".into());
        let mut menu = Setup::from_checkpoint(opts, fresh.game, None)?;
        assert_eq!(menu.key(KeyCode::KeyP), None);
        menu.edit_seats(Input::Open)?;
        assert!(menu.seats.is_none());
        let mut c = Canvas::new(1200, 740);
        menu.draw_seats(&mut c);
        assert!(c.vertices.is_empty());
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_seats_show_placed_factions_and_factory_products() -> Result<()> {
        let dir = std::env::var("MOON_WD")?;
        let mut menu = setup(&[
            "--mission",
            &dir,
            "aegeansea",
            "--placements",
            &dir,
            "--players",
            "4",
        ])?;
        press(&mut menu, KeyCode::KeyP);
        let rows = &menu.seats.as_ref().unwrap().rows;
        assert_eq!(rows.len(), 4);
        let data = crate::archive(&dir)?;
        let params = data.parameters()?;
        for (s, race) in rows.iter().zip(["UCS", "ED", "LC", "UCS"]) {
            assert_eq!(s.faction, race);
            let ids = menu.game.world().placed_design(Player(s.slot)).unwrap();
            let (hull, gun) = params.ground_names(ids)?;
            assert_eq!(s.product, format!("{hull} + {gun}"));
        }
        assert_eq!(rows[0].terms, "400 CR   700 T");
        let mut c = Canvas::new(1200, 740);
        c.attach_interface(&interface::Interface::load(&data, "EDsolid")?.into());
        menu.draw_seats(&mut c);
        assert!(c.vertices.iter().any(|v| v.uv[1] >= 2.));
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_seats_match_split_products_and_relocated_builders() -> Result<()> {
        let dir = std::env::var("MOON_WD")?;
        let mut menu = setup(&[
            "--builders",
            "--mission",
            &dir,
            "marenectaris",
            "--players",
            "16",
        ])?;
        menu.cycle_design()?;
        menu.toggle_design(15)?;
        press(&mut menu, KeyCode::KeyP);
        let rows = &menu.seats.as_ref().unwrap().rows;
        assert_eq!(rows[15].product, "DEFAULT");
        assert_ne!(rows[0].product, rows[15].product);
        for s in rows {
            let w = menu.game.world();
            let p = Player(s.slot);
            let at = w
                .units()
                .find(|u| u.player() == p && u.is_builder())
                .unwrap()
                .pos();
            assert_eq!(s.faction, "ED");
            assert_eq!(s.start, format!("{}, {}", at.x, at.y));
            let (price, ticks) = w.factory_terms_for(p).unwrap();
            assert_eq!(s.terms, format!("{price} CR   {ticks} T"));
        }
        Ok(())
    }
}
