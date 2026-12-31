//! Local guidance for the selected public courier. Service timing and
//! target choice come from the displayed world, including during replay.
use super::{
    BLOCKED_ORDER, Canvas, Command, GOLD, INK, MOVE, MUTED, Minimap, Player, Pos, Unit, UnitId,
    View, World,
};
use moon2510::world::FlightPhase;

pub(super) const CENTER_HELP: &str =
    "O TOGGLE POWER   SELECT A COURIER AND RMB THIS CENTER TO LOAD";

pub(super) fn needs_ammo(unit: &Unit) -> bool {
    unit.can_receive_ammo(World::COURIER_ROOM)
}

// A courier can still deliver its remaining stock after its center is lost.
pub(in crate::display) fn resupply_help(world: &World, site: &Unit) -> String {
    let player = site.player();
    let mobile = site.building().is_none();
    let empty = crate::terminal::empty_defense(site, player);
    let need = if empty {
        "OUT OF AMMO"
    } else if mobile {
        "RMB MOVE / ATTACK"
    } else {
        "TOP UP AMMO"
    };
    let mut center = false;
    let mut factory = false;
    let mut courier = false;
    let mut available = None;
    for unit in world.units().filter(|u| u.player() == player) {
        center |= unit.is_supply_center();
        factory |= unit.is_factory() && world.courier_terms(unit.id()).is_some();
        if let Some(load) = world.courier_load(unit.id()) {
            courier = true;
            if let Some((target, elapsed, duration)) = world.courier_service(unit.id())
                && target == site.id()
            {
                return format!(
                    "{need}   RECEIVING FROM #{}   {elapsed}/{duration}T   KEEP BOTH STILL",
                    unit.id().get()
                );
            }
            if available.is_none() && site.can_receive_ammo(load) {
                available = Some(unit.id());
            }
        }
    }
    if let Some(id) = available {
        let instruction = if mobile {
            "KEEP BOTH STILL"
        } else {
            "ALT RANGE"
        };
        return format!(
            "{need}   SELECT COURIER #{} AND RMB HERE   {}T   {instruction}",
            id.get(),
            World::COURIER_DELIVERY_TICKS
        );
    }
    let action = if !center {
        "NO SUPPLY CENTER"
    } else if courier {
        "SELECT COURIER AND RMB POWERED CENTER TO LOAD"
    } else if factory {
        "C AT AIRFIELD OR LC FACTORY   LOAD AT POWERED CENTER"
    } else {
        "NO COURIER OR PRODUCER"
    };
    let control = if mobile && empty {
        "RMB MOVE   S STOP"
    } else {
        "ALT RANGE"
    };
    format!("{need}   {action}   {control}")
}

#[derive(Clone, Copy, Eq, PartialEq)]
enum Site {
    Powered,
    Offline,
    Dry,
    TopUp,
}

impl Site {
    fn symbol(self) -> (&'static str, u32) {
        match self {
            Self::Powered => ("D", MOVE),
            Self::Offline => ("D", MUTED),
            Self::Dry => ("!", BLOCKED_ORDER),
            Self::TopUp => ("+", GOLD),
        }
    }
}

pub(super) struct Guide<'a> {
    unit: &'a Unit,
    sites: Vec<(&'a Unit, Site)>,
    load: u16,
    service: Option<(UnitId, u8, u8)>,
    status: String,
}

impl<'a> Guide<'a> {
    pub(super) fn new(world: &'a World, player: Player, selected: Option<UnitId>) -> Option<Self> {
        let unit = world.unit(selected?).filter(|u| u.player() == player)?;
        let load = world.courier_load(unit.id())?;
        let sites = world
            .units()
            .filter(|u| u.player() == player && u.layer() == unit.layer())
            .filter_map(|site| {
                let kind = if site.is_supply_center() {
                    if world.powered(site.id()) {
                        Site::Powered
                    } else {
                        Site::Offline
                    }
                } else if crate::terminal::empty_defense(site, player) {
                    Site::Dry
                } else if needs_ammo(site) {
                    Site::TopUp
                } else {
                    return None;
                };
                Some((site, kind))
            })
            .collect();
        Some(Self {
            unit,
            sites,
            load,
            service: world.courier_service(unit.id()),
            status: crate::terminal::supply_status(world, unit, player)?,
        })
    }

    pub(super) fn active(&self) -> bool {
        self.service.is_some()
    }

    pub(super) fn progress(&self, c: &mut Canvas, y: f32) {
        let scale = (455. / (9. * self.status.len() as f32)).min(1.18);
        c.text(24., y, &self.status, scale, GOLD);
        let fraction = match self.service {
            Some((_, elapsed, duration)) => f32::from(elapsed) / f32::from(duration),
            None => f32::from(self.load) / f32::from(World::COURIER_ROOM),
        };
        c.rect(490., y + 2., 132., 5., 0x304653);
        c.rect(490., y + 2., 132. * fraction, 5., GOLD);
    }

    pub(super) fn board(&self, c: &mut Canvas, view: &View) {
        if view.layer != self.unit.layer() {
            return;
        }
        for &(site, kind) in &self.sites {
            let ([x, y], size) = view.unit_symbol(site);
            let scale = (view.size * 0.05).clamp(0.8, 1.4);
            let offset = size * 0.28;
            let [x, y] = [x + offset, y - offset];
            if !view.on_board(c, [x, y]) {
                continue;
            }
            let (label, color) = kind.symbol();
            if self.service.is_some_and(|(target, ..)| target == site.id()) {
                c.waypoint_ring([x, y], 10. * scale);
            }
            c.rect(
                x - 5.5 * scale,
                y - 5.5 * scale,
                11. * scale,
                11. * scale,
                INK,
            );
            c.text(x - 4. * scale, y - 4. * scale, label, scale, color);
        }
    }

    pub(super) fn minimap(&self, c: &mut Canvas, map: &Minimap) {
        // Keep nearby vehicles and defenses distinct on crowded maps.
        for &(site, kind) in &self.sites {
            let [x, y] = map.center(site.pos());
            let r = if site.is_supply_center() { 3. } else { 1.5 };
            c.rect(x - r, y - r, 2. * r, 2. * r, kind.symbol().1);
        }
    }

    pub(super) fn hint(&self, action: Option<Command>) -> String {
        if self.unit.electronics_offline() {
            return "ELECTRONICS OFFLINE   SERVICE UNAVAILABLE".into();
        }
        if let Some(Command::Move { to, .. }) = action {
            if self.active() {
                return "MOVE QUEUED   LEAVING RESETS SERVICE".into();
            }
            if self.sites.iter().any(|(site, _)| site.occupies(to)) {
                return "LANDING BLOCKED   RMB TARGET FOR A CLEAR TILE".into();
            }
            // Where a center overlaps a recipient, a complete delivery
            // takes precedence. Do not promise a specific target in flight.
            if self.load > 0 && (self.near(to, Site::Dry) || self.near(to, Site::TopUp)) {
                return format!(
                    "LAND BY UNIT   KEEP BOTH STILL FOR {}T TO DELIVER",
                    World::COURIER_DELIVERY_TICKS
                );
            }
            if self.near(to, Site::Powered) && self.load < World::COURIER_ROOM {
                return format!(
                    "LAND NEAR BLUE D   LOAD IN {} POWERED TICKS",
                    World::COURIER_LOAD_TICKS
                );
            }
        }
        if let Some((target, ..)) = self.service {
            let loading = self
                .sites
                .iter()
                .any(|(site, _)| site.id() == target && site.is_supply_center());
            return if loading {
                "LOADING   STAY LANDED AND KEEP CENTER POWERED"
            } else {
                "DELIVERING AMMO   KEEP BOTH STILL"
            }
            .into();
        }
        if self.unit.flight_phase() == Some(FlightPhase::Landing) {
            return "LANDING   STAY IDLE TO START SERVICE".into();
        }
        if self.unit.in_flight() && self.unit.command().is_none() {
            return "WAITING TO LAND   RMB TARGET FOR A CLEAR TILE".into();
        }
        let too_little = self.sites.iter().any(|(site, _)| !site.is_supply_center())
            && !self
                .sites
                .iter()
                .any(|(site, _)| site.can_receive_ammo(self.load));
        if self.load == 0 || too_little {
            if self.sites.iter().any(|(_, kind)| *kind == Site::Powered) {
                if self.load > 0 {
                    return "NO COMPLETE AMMO SET   RMB BLUE D TO REFILL".into();
                }
                return format!("RMB BLUE D TO LOAD   WAIT {}T", World::COURIER_LOAD_TICKS);
            }
            if self.sites.iter().any(|(_, kind)| *kind == Site::Offline) {
                return "GRAY D OFFLINE   POWER YOUR SUPPLY CENTER".into();
            }
            return "NO SUPPLY CENTER TO LOAD FROM".into();
        }
        if self.sites.iter().all(|(site, _)| site.is_supply_center()) {
            return "NO UNIT NEEDS AMMO   WAIT OR MOVE".into();
        }
        format!(
            "RMB ! DRY OR + LOW   KEEP BOTH STILL {}T",
            World::COURIER_DELIVERY_TICKS
        )
    }

    fn near(&self, at: Pos, kind: Site) -> bool {
        self.sites.iter().any(|(unit, site)| {
            *site == kind
                && (unit.is_supply_center() || unit.can_receive_ammo(self.load))
                && unit
                    .tiles()
                    .any(|tile| at.x.abs_diff(tile.x).max(at.y.abs_diff(tile.y)) <= 2)
        })
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::display::{
        App, KeyCode, MouseButton, PhysicalSize,
        scene::{Camera, selected_text},
        tests::client,
    };

    fn right_click(app: &mut App, at: Pos) -> crate::Result<()> {
        let size = PhysicalSize::new(1200, 740);
        let c = Canvas::new(size.width, size.height);
        let world = app.visible_world(app.state.as_ref().unwrap());
        let pos = [f32::from(at.x) + 0.5, f32::from(at.y) + 0.5];
        let view = app.camera.focused(&c, world, pos);
        let cursor = view.center(at);
        assert!(view.on_board(&c, cursor));
        app.camera.focus = pos;
        app.cursor = cursor;
        app.click(size, MouseButton::Right)
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_courier_right_click_picks_a_landing_and_shift_keeps_the_tile() -> crate::Result<()>
    {
        let (game, unit) = crate::terminal::empty_courier()?;
        let w = game.world();
        let player = w.unit(unit).unwrap().player();
        let (center, to) = w
            .units()
            .filter(|u| u.player() == player && u.is_supply_center())
            .find_map(|u| Some((u, w.supply_landing(player, unit, u.id())?)))
            .unwrap();
        let target = center.tiles().last().unwrap();
        assert!(!center.occupies(to));
        let defense = w
            .units()
            .find(|u| u.player() == player && u.placed_ammo().is_some())
            .unwrap()
            .pos();
        let ally = w
            .units()
            .find(|u| crate::terminal::teammate(w, player, u.player()) && u.is_supply_center())
            .unwrap()
            .pos();
        let before = game.save();
        let mut state = client().state.unwrap();
        state.game = game;
        state.player = player;
        let mut app = App::new(state);
        app.selected = [unit].into();
        assert!(right_click(&mut app, defense).is_err());
        assert!(right_click(&mut app, ally).is_err());
        assert!(app.inputs.is_empty());
        right_click(&mut app, target)?;
        assert_eq!(app.inputs, [Command::Move { unit, to }]);
        app.key(KeyCode::Backspace)?;
        app.shift = true;
        right_click(&mut app, target)?;
        assert_eq!(app.inputs, [Command::Move { unit, to: target }]);
        app.key(KeyCode::Backspace)?;
        app.shift = false;
        right_click(&mut app, to)?;
        assert_eq!(app.inputs, [Command::Move { unit, to }]);
        assert_eq!(app.state.as_ref().unwrap().game.save(), before);
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_public_courier_progress_and_markers_are_private() -> crate::Result<()> {
        let (mut world, id) = crate::terminal::loading_courier()?;
        let owner = world.unit(id).unwrap().player();
        assert!(!world.fog_enabled());
        for viewer in world.players() {
            assert_eq!(
                Guide::new(&world, viewer, Some(id)).is_some(),
                viewer == owner
            );
        }
        assert!(Guide::new(&world, owner, None).is_none());
        let guide = Guide::new(&world, owner, Some(id)).unwrap();
        let (target, elapsed, required) = guide.service.unwrap();
        assert_eq!(required, World::COURIER_LOAD_TICKS);
        let center = world.unit(target).unwrap();
        assert!(guide.sites.iter().all(|(u, _)| u.player() == owner));
        assert!(guide.near(guide.unit.pos(), Site::Powered));
        assert!(guide.hint(None).contains("LOADING"));
        assert!(!selected_text(&world, Some(id), None).contains("IDLE"));
        assert!(
            guide
                .status
                .contains(&format!("LOAD #{} {elapsed}/{required}T", target.get()))
        );
        let leaving = Command::Move {
            unit: id,
            to: center.pos(),
        };
        assert!(guide.hint(Some(leaving)).contains("RESETS SERVICE"));
        let mut canvas = Canvas::new(800, 500);
        let view =
            Camera::new(&world, owner).focused(&canvas, &world, super::super::symbol(center).0);
        guide.board(&mut canvas, &view);
        assert!(!canvas.vertices.is_empty());
        canvas.vertices.clear();
        guide.minimap(&mut canvas, view.minimap.as_ref().unwrap());
        assert_eq!(canvas.vertices.len(), 6 * guide.sites.len());
        canvas.vertices.clear();
        guide.progress(&mut canvas, 24.);
        assert!(!canvas.vertices.is_empty());
        for _ in elapsed..required {
            world.step()?;
        }
        let full = Guide::new(&world, owner, Some(id)).unwrap();
        assert_eq!(full.load, World::COURIER_ROOM);
        assert!(!full.active());
        assert!(full.hint(Some(leaving)).contains("LANDING BLOCKED"));
        Ok(())
    }
}
