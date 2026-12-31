//! Instanced tactical models. Only the installed data identifies units.
//! Optional building art stays entirely on the presentation side.
mod replacements;
use super::facing::{COS, Facing, SIN};
use crate::{Archive, Result, geometry};
use moon2510::deployment::{Appearance, Deployment, Roster};
use moon2510::mission::Mission;
use moon2510::objective::Objective;
use moon2510::parameters::{
    ED_BUILDER, ED_LANDING, ED7_GUN, ED7_ROCKET, ED7_TANK, LC_DEFENDER, LC_DEFENDER_GUN,
    LC7_DEFENDER, LC7_GUN, LC8_DEFENDER, LC8_GUN, Parameters, Raider, UCS_BUILDER, UCS_FACTORY,
    UCS_LANDING, UCS_PLANT, UCS5_GUARD, UCS5_GUN, UCS7_BOMB, UCS7_BOMBER, UCS7_HARBOR,
    UCS7_MISSILE, UCS7_SHIP,
};
use moon2510::session::Session;
use moon2510::world::{Building, Orbital, Player, Unit, UnitId};
use replacements::Artwork;
use std::collections::BTreeMap;
use std::ops::Range;

const MODEL_BUDGET: usize = 64 * 1024 * 1024;

// Recover the center of the fitted hull along the map's south axis.
// Put that point on the ground at the anchor, cancelling the flat
// view's nine-percent status-bar offset in model_vertex.
pub(super) fn grounded_bounds(mut bounds: [f32; 4], ground: f32) -> [f32; 4] {
    let south = SIN * bounds[1] - COS * bounds[2];
    if bounds[3] > 0. {
        bounds[1] = SIN * south - COS * ground + 0.09 / bounds[3];
    }
    bounds
}

// Match model_position in the mesh shader. The anchor already includes
// terrain depth, but the gun and welding torch sit above the ground.
pub(super) fn model_point(
    c: &super::Canvas,
    center: [f32; 2],
    size: f32,
    [u, v, elevation]: [f32; 3],
) -> Option<[f32; 2]> {
    let point = [center[0] + u * size, center[1] + v * size];
    let Some([axis, focal, height]) = c.placements.perspective else {
        return Some(point);
    };
    let offset = -(COS * v + elevation) / SIN;
    let depth = 1. + offset * size * height / (focal * c.h);
    if !depth.is_finite() || depth <= 0. {
        return None;
    }
    let lens = [0.5 * c.w, 0.5 * (1. - axis) * c.h];
    Some(std::array::from_fn(|i| {
        lens[i] + (point[i] - lens[i]) / depth
    }))
}

pub(super) struct Model {
    // Hull coordinates, normal, UV, turret offset XY and part tag.
    // 0 hull, 1 gun, -1 factory shutter, -2 factory signal lamp.
    pub vertices: Vec<[f32; 11]>,
    pub bounds: [f32; 4],
    pub muzzles: Vec<[f32; 5]>,
    // Only damaged surfaces have alternates. Share them across owners.
    pub damage: BTreeMap<usize, std::sync::Arc<[Picture]>>,
    pub batches: Vec<(Range<u32>, Picture)>,
}

pub(super) struct Picture {
    pub size: [u32; 2],
    pub pixels: Vec<u8>,
    pub lamp: bool,
    source: Option<damage::Source>,
}

#[derive(Debug, Clone, Copy, PartialEq)]
pub(super) enum Stage {
    Complete,
    Foliage,
    Preview,
    Constructing(f32),
}

/// The mesh can move vertically while its footprint stays on the ground.
/// Both rectangles use clip coordinates. A zero rectangle has no area.
#[derive(Debug, Clone, Copy, PartialEq)]
pub(super) struct Instance {
    pub rect: [f32; 4],
    /// Camera depth of the anchor relative to the focus. Independent of
    /// the mesh's footprint, which is already included in the rectangle.
    pub depth_ratio: f32,
    pub angles: [f32; 4],
    pub bounds: [f32; 4],
    pub shadow: [f32; 4],
    pub stage: Stage,
    pub damage: u8,
    pub heat_glow: f32,
    // Normalized shutter travel and lamp RGB. Zero for a closed idle bay.
    pub signal: [f32; 4],
}

impl Instance {
    /// Apply clockwise camera yaw to the hull, its mounts and the fitted
    /// center together. The anchor and its camera depth stay in place.
    pub fn rotate(mut self, yaw: f32) -> Self {
        if yaw == 0. {
            return self;
        }
        let (sin, cos) = yaw.sin_cos();
        for angle in self.angles.as_chunks_mut::<2>().0 {
            let [s, c] = *angle;
            *angle = [s * cos + c * sin, c * cos - s * sin];
        }
        // Undo the pitch on the fitted center to recover its south
        // coordinate. A change along that axis affects both Y and depth.
        let [east, y, depth, scale] = self.bounds;
        let south = SIN * y - COS * depth;
        let delta = east * sin + south * cos - south;
        self.bounds = [
            east * cos - south * sin,
            y + SIN * delta,
            depth - COS * delta,
            scale,
        ];
        self
    }

    // C++ set_looks scales lost HP to four bits. Four-frame sheets
    // use the high two bits. The +1 keeps 0 HP inside the sheet.
    pub fn with_health(mut self, hp: u16, max: u16) -> Self {
        self.damage = (4 * u32::from(max.saturating_sub(hp)) / (u32::from(max) + 1)) as u8;
        self
    }

    pub fn preview(self) -> Self {
        Self {
            stage: Stage::Preview,
            damage: 0,
            heat_glow: 0.,
            signal: [0.; 4],
            shadow: [0.; 4],
            ..self
        }
    }

    pub fn constructing(self, progress: f32) -> Self {
        Self {
            stage: Stage::Constructing(progress.clamp(0., 1.)),
            damage: 0,
            heat_glow: 0.,
            signal: [0.; 4],
            shadow: [0.; 4],
            ..self
        }
    }

    pub fn with_shadow(self, shadow: [f32; 4]) -> Self {
        Self { shadow, ..self }
    }
}

pub(super) struct Portrait {
    pub index: usize,
    pub instance: Instance,
    /// Insert the model after the panel background and before later HUD triangles.
    pub split: usize,
    /// Top-left x, y, width and height as fractions of the full canvas.
    pub clip: [f32; 4],
}

#[derive(Default)]
pub(super) struct Placements {
    pub portrait: Option<Portrait>,
    pub interface: Option<std::sync::Arc<crate::display::interface::Sheet>>,
    pub light: super::light::Light,
    /// Board center Y in NDC, focal length and viewport height in pixels.
    pub perspective: Option<[f32; 3]>,
    /// Clockwise world rotation in radians, before the camera pitch.
    pub yaw: f32,
    /// Terrain vertices in the board pass, excluding the tactical overlay.
    pub surface: Range<usize>,
    pub split: usize,
    pub instances: BTreeMap<usize, Vec<Instance>>,
}

mod builders;
#[cfg(test)]
mod courier_test;
mod damage;
mod foliage;
#[cfg(test)]
mod preview_test;
pub(super) mod sheet;
#[cfg(test)]
mod tower_test;

#[derive(Clone, Copy, Eq, PartialEq)]
enum Product {
    Setup(usize),
    Skirmish(Player, builders::Kind),
    PlacedCourier(Player),
    Structure(Building),
    Raider(Raider),
    Escort(usize),
    Ucs5(usize),
    Ucs6(usize, Player),
    Ucs7(usize),
    Golan(usize, Player),
    Bomber,
    UcsShip,
    Lc4(usize),
    Lc5(usize),
    Lc6(usize),
    TutorialScout,
    Lc7(usize),
    Lc8(usize),
    Lc9(usize),
    Lc10(usize),
    Orbit(Orbital),
    CapturedHq,
    Ed5(usize),
    Ed6(usize),
    Ed7(usize),
    Ed8(usize),
    Ed9(usize),
    Ed10(usize),
    LcHeadquarters,
    Center,
    Builder,
    Carrier,
    Courier,
    Vehicle,
}

impl Product {
    fn for_unit(unit: &Unit) -> Self {
        if let Some(kind) = unit.building() {
            Self::Structure(kind)
        } else if unit.is_builder() {
            Self::Builder
        } else if unit.is_carrier() {
            Self::Carrier
        } else if unit.is_ship() {
            Self::UcsShip
        } else {
            Self::Vehicle
        }
    }
}

struct Foundation {
    hull: f32,
    bounds: [f32; 4],
    tower: bool,
}

impl Foundation {
    fn facing(&self, live: Facing) -> Facing {
        Facing {
            hull: self.hull,
            turret: if self.tower { live.turret } else { self.hull },
        }
    }
}

#[derive(Default)]
pub(super) struct Models {
    pub meshes: Vec<Model>,
    // Populated only for perspective fire, after all replacements and
    // generated models are in place. Avoid scanning a hull on every hit.
    armed_grounds: std::sync::OnceLock<Vec<Option<f32>>>,
    pub opening: BTreeMap<UnitId, u8>,
    foliage: Vec<(moon2510::world::Pos, u8, usize)>,
    foundations: BTreeMap<UnitId, Foundation>,
    initial: BTreeMap<UnitId, (Player, usize)>,
    last_initial: u32,
    products: Vec<(Product, usize)>,
}

impl Models {
    // The setup picker numbers designs before any sorting. A missing
    // mesh leaves a hole in that numbering, never a substitute vehicle.
    pub(in crate::display) fn setup_products(
        data: &Archive,
        choices: &[[String; 2]],
    ) -> Result<Self> {
        use moon2510::research::{Mode, Queue};

        if !(1..=6).contains(&choices.len()) {
            return Err("factory preview supports one to six designs".into());
        }
        let params = data.parameters()?;
        let queue = Queue::new(2, Mode::Skirmish)?;
        let products = choices
            .iter()
            .enumerate()
            .filter_map(|(i, [hull, gun])| {
                let choice = params.ground_design(&queue, hull, gun).ok()?;
                Some((
                    Product::Setup(i + 1),
                    design(choice.hull, Some(choice.weapon)),
                ))
            })
            .collect();
        let art = Artwork::discover();
        let load = |appearance: &Appearance, player, pack| -> Result<Model> {
            let model = Model::load(data, &params, appearance, player, pack)?;
            // Gameplay may show a hull alone when a mounted mesh is absent.
            // Here that could make two different choices look identical.
            if !model.vertices.iter().any(|v| v[10] == 1.) {
                return Err("missing factory preview weapon".into());
            }
            Ok(model)
        };
        let models = Self::catalog(
            Vec::new(),
            products,
            |appearance, player| load(appearance, player, None),
            |appearance, player| load(appearance, player, Some(&art)).ok(),
        );
        if models.meshes.is_empty() {
            return Err("no compatible factory preview artwork".into());
        }
        Ok(models)
    }

    pub(in crate::display) fn setup_index(&self, number: usize) -> Option<usize> {
        self.products
            .iter()
            .find_map(|&(kind, index)| (kind == Product::Setup(number)).then_some(index))
    }

    pub fn load(data: &Archive, game: &Session, mission: &Mission) -> Result<Self> {
        Self::with_art(data, game, mission, &Artwork::discover())
    }

    fn with_art(data: &Archive, game: &Session, mission: &Mission, art: &Artwork) -> Result<Self> {
        let params = data.parameters()?;
        let land = game.world().land().clone();
        let objective = game.objective();
        // Replay just the deployment, even when loading a later save. The
        // seed cannot change initial unit IDs. Existing damage and movement
        // must not participate in visual design resolution.
        let mut opening = BTreeMap::new();
        let roster = match objective {
            Objective::Lc6(_) => Session::lc6_with_roster(land, mission, &params, data, 0)?.1,
            Objective::TutorialLc(_) => {
                Session::tutorial_lc_with_roster(land, mission, &params, data, 0)?.1
            }
            Objective::Lc7(_) => Session::lc7_with_roster(land, mission, &params, data, 0)?.1,
            Objective::Lc8(_) => Session::lc8_with_roster(land, mission, &params, data, 0)?.1,
            Objective::Lc9(_) => Session::lc9_with_roster(land, mission, &params, data, 0)?.1,
            Objective::Lc10(_) => Session::lc10_with_roster(land, mission, &params, data, 0)?.1,
            Objective::Lc5(_) => Session::lc5_with_roster(land, mission, &params, data, 0)?.1,
            Objective::Lc4(_) => Session::lc4_with_roster(land, mission, &params, data, 0)?.1,
            Objective::Lc3(_) => Session::lc3_with_roster(land, mission, &params, data, 0)?.1,
            Objective::Lc2(_) => Session::lc2_with_roster(land, mission, &params, data, 0)?.1,
            Objective::Lc(_) => Session::lc_with_roster(land, mission, &params, data, 0)?.1,
            Objective::Ed4(_) => Session::ed4_with_roster(land, mission, &params, data, 0)?.1,
            Objective::Ed10(_) => Session::ed10_with_roster(land, mission, &params, data, 0)?.1,
            Objective::Salvage(_) => Session::salvage_roster(land, mission, &params, data, 0)?.1,
            Objective::Passage(_) => vec![
                (
                    UnitId::new(1).expect("constructor"),
                    Player(1),
                    design("EDUBU1", None),
                ),
                (
                    UnitId::new(2).expect("transport"),
                    Player(1),
                    design("EDUUT", Some("EDSUT")),
                ),
            ],
            Objective::Ed9(_) => Session::ed9_with_roster(land, mission, &params, data, 0)?.1,
            Objective::Ed8(_) => Session::ed8_with_roster(land, mission, &params, data, 0)?.1,
            Objective::Ed6(_) => Session::ed6_with_roster(land, mission, &params, data, 0)?.1,
            Objective::Ed7(_) => Session::ed7_with_roster(land, mission, &params, data, 0)?.1,
            Objective::Ed5(_) => Session::ed5_with_roster(land, mission, &params, data, 0)?.1,
            Objective::Ed3(_) => Session::ed3_with_roster(land, mission, &params, data, 0)?.1,
            Objective::Ed2(_) => Session::ed2_with_roster(land, mission, &params, data, 0)?.1,
            Objective::Ed1(_) => Session::ed1_with_roster(land, mission, &params, data, 0)?.1,
            Objective::Ucs(g) if g.tunnel().is_some() => {
                Session::ucs_tunnels_with_roster(land, mission, &params, 0)?.1
            }
            Objective::Ucs(_) => Deployment::ucs_with_roster(land, mission, &params, 0)?.1,
            Objective::Siege(_) => {
                Session::ucs_siege_with_roster(land, mission, &params, data, 0)?.1
            }
            Objective::Ucs5(_) => Session::ucs5_with_roster(land, mission, &params, data, 0)?.1,
            Objective::Ucs6(_) => Session::ucs6_with_roster(land, mission, &params, data, 0)?.1,
            Objective::Ucs7(_) => Session::ucs7_with_roster(land, mission, &params, data, 0)?.1,
            Objective::Ucs8(_) => Session::ucs8_with_roster(land, mission, &params, data, 0)?.1,
            Objective::Ucs9(_) => Session::ucs9_with_roster(land, mission, &params, data, 0)?.1,
            Objective::Ucs10(_) => Session::ucs10_with_roster(land, mission, &params, data, 0)?.1,
            Objective::TutorialUcs(_) => {
                Session::tutorial_ucs_with_roster(land, mission, &params, data, 0)?.1
            }
            Objective::TutorialEd3(_) => {
                Session::tutorial_ed3_with_roster(land, mission, &params, data, 0)?.1
            }
            Objective::Conquest(_) => {
                Session::ucs_conquest_with_roster(land, mission, &params, data, 0)?.1
            }
            Objective::Defense(_) => {
                let script = data.script("ls_ucs_m02")?;
                let setup = moon2510::eco::startup::audit(&script, mission)?;
                Deployment::campaign(land, mission, &params, &setup, &[3, 1], 0)?.roster
            }
            Objective::None if !game.world().builder_skirmish() => {
                let (roster, bearings) =
                    Deployment::read(land, mission, &params, 0)?.matching_placements(game)?;
                opening = bearings;
                roster
            }
            obj if obj.is_ed() => Deployment::read(land, mission, &params, 0)?.roster(2)?,
            _ => return Err("no visual roster for this scenario".into()),
        };
        let mut products = Vec::new();
        // Keep script arrivals and the starting roster separate. Only
        // subsequent factory vehicles use this product on the human side.
        let lc_vehicle = || -> Result<_> {
            let (hull, gun) = lc_product(&params, game.world())?;
            Ok((Product::Vehicle, design(hull, Some(gun))))
        };
        if game.world().lc10() {
            products.push(lc_vehicle()?);
            for i in 0..15 {
                let d = moon2510::deployment::lc10_design(i).ok_or("missing LC10 design")?;
                products.push((Product::Lc10(i), d));
            }
        } else if game.world().lc9() {
            products.push(lc_vehicle()?);
            for i in 0..10 {
                let d = moon2510::deployment::lc9_design(i).ok_or("missing UCS design")?;
                products.push((Product::Lc9(i), d));
            }
        } else if game.world().lc8() {
            products.push(lc_vehicle()?);
            for i in 0..14 {
                let d = moon2510::deployment::lc8_design(i).ok_or("missing UCS design")?;
                products.push((Product::Lc8(i), d));
            }
        } else if game.world().tutorial_lc() {
            for kind in Orbital::ALL.into_iter().filter(|&k| k != Orbital::Tower) {
                products.push((Product::Orbit(kind), params.orbital_appearance(kind)?));
            }
            products.push((Product::Vehicle, design(LC_DEFENDER, Some(LC_DEFENDER_GUN))));
            products.push((Product::TutorialScout, design("LCULU1", Some("LCWCH1"))));
        } else if game.world().lc7() {
            for kind in Orbital::ALL {
                products.push((Product::Orbit(kind), params.orbital_appearance(kind)?));
            }
            products.push(lc_vehicle()?);
            products.push((Product::Lc7(0), design("EDUA22", Some("EDWAR2"))));
            for (i, second) in ["EDBANNER", "EDWHC1"].into_iter().enumerate() {
                let mut vehicle = design("EDUBT2", Some("EDWHC1"));
                vehicle.parts[1] = Some(second.into());
                vehicle.parts[2] = Some("EDWSR3".into());
                vehicle.parts[3] = (i == 1).then(|| "EDSCREAMER3".into());
                products.push((Product::Lc7(i + 1), vehicle));
            }
        } else if game.world().lc6() {
            // First the guard, then the two possible UCS attack groups.
            for (i, (gun, turret)) in [
                ("UCSWBHP3", Some("UCSWSSP1")),
                ("UCSWBHC2", Some("UCSBANNER")),
                ("UCSWBHC2", Some("UCSWSH1")),
                ("UCSWBHG2", None),
                ("UCSWBHP3", Some("UCSBANNER")),
                ("UCSWBHP3", Some("UCSWSH1")),
                ("UCSWBHG2", None),
            ]
            .into_iter()
            .enumerate()
            {
                let mut vehicle = design("UCSUHL3", Some(gun));
                vehicle.parts[2] = turret.map(Into::into);
                products.push((Product::Lc6(i), vehicle));
            }
        } else if game.world().lc5() {
            // Script-created designs in the world's arrival profile order.
            for (i, (hull, gun, extra, turret)) in [
                ("LCUCR1", "LCWHL2", None, Some("LCWSL2")),
                ("LCUCR1", "LCWHL2", None, Some("LCBANNER")),
                ("UCSUHL3", "UCSWBHP3", None, Some("UCSWSSP1")),
                ("UCSUHL3", "UCSWBHP3", None, Some("UCSBANNER")),
                ("UCSUHL3", "UCSWBHP3", None, Some("UCSWSSP2")),
                ("UCSUA31", "UCSWAPB2", None, None),
                ("UCSUHL3", "UCSWBHP3", None, Some("UCSBANNER")),
                ("UCSUBL2", "UCSWBHP3", Some("UCSWSSP2"), Some("UCSWSSP2")),
                ("UCSUBL2", "UCSWBHP3", Some("UCSWSSP2"), Some("UCSBANNER")),
            ]
            .into_iter()
            .enumerate()
            {
                let mut vehicle = design(hull, Some(gun));
                vehicle.parts[1] = extra.map(Into::into);
                vehicle.parts[2] = turret.map(Into::into);
                products.push((Product::Lc5(i), vehicle));
            }
        } else if game.world().lc4() {
            // Arrival indices distinguish the two bomber profiles even
            // though their shields do not change the model.
            for (i, (hull, part)) in [
                ("UCSUA32", "UCSWAPB2"),
                ("UCSUA32", "UCSWAPB2"),
                ("UCSUHL3", "UCSWBHP3"),
                ("UCSUHL3", "UCSWBHP3"),
                ("UCSUHL3", "UCSWBHC2"),
                ("LCULU3", "LCWCH2"),
                ("LCULU3", "LCWSR3"),
                ("LCULU1", "LCSBC1"),
            ]
            .into_iter()
            .enumerate()
            {
                let mut vehicle = design(hull, Some(part));
                if matches!(i, 2 | 3) {
                    vehicle.parts[2] = Some(["UCSWSSP1", "UCSBANNER"][i - 2].into());
                }
                products.push((Product::Lc4(i), vehicle));
            }
            products.push((Product::CapturedHq, design("UCSBHQ", None)));
        } else if game.world().lc() && !game.world().lc3() {
            products.push(lc_vehicle()?);
            if !game.world().lc2() {
                for raider in params.lc_raiders()? {
                    // Repeated wave entries represent the same artwork.
                    if !products
                        .iter()
                        .any(|(kind, _)| *kind == Product::Raider(raider))
                    {
                        products.push((
                            Product::Raider(raider),
                            design(raider.hull, Some(raider.gun)),
                        ));
                    }
                }
            }
        } else if game.world().tutorial_ucs() {
            use moon2510::parameters::{UCS_BASE, UCS_HARVESTER, UCS_REFINERY};
            products.extend([
                (Product::Vehicle, design(UCS5_GUARD, Some(UCS5_GUN))),
                (Product::Carrier, design(UCS_HARVESTER, None)),
                (Product::Builder, design(UCS_BUILDER, None)),
                (
                    Product::Structure(Building::PowerPlant),
                    design(UCS_PLANT, None),
                ),
                (Product::Structure(Building::Base), design(UCS_BASE, None)),
                (
                    Product::Structure(Building::Factory),
                    design(UCS_FACTORY, None),
                ),
                (
                    Product::Structure(Building::Refinery),
                    design(UCS_REFINERY, None),
                ),
            ]);
        } else if game.world().tutorial_ed3() {
            products.push((Product::Structure(Building::Base), design("EDBLZ", None)));
        } else if game.world().ed3() {
            // ED3 tracks the exact design of every arrival across saves.
            products.extend([
                (Product::Escort(0), design("EDUOH1", Some("EDREPAIR2"))),
                (Product::Escort(1), design(ED_BUILDER, None)),
                (Product::Escort(2), design("EDUMM11", None)),
            ]);
            for (i, raider) in params.ed3_raiders()?.into_iter().enumerate() {
                let mut vehicle = design(raider.hull, Some(raider.gun));
                vehicle.parts[2] = Some(["LCBANNER", "LCWSR3"][i].into());
                products.push((Product::Escort(i + 3), vehicle));
            }
        } else if objective.is_ed() || game.world().ed_campaign() {
            let mut wave = |raider: Raider| {
                products.push((
                    Product::Raider(raider),
                    design(raider.hull, Some(raider.gun)),
                ));
            };
            if objective.is_ed1() {
                for raider in params.ed1_raiders()? {
                    wave(raider);
                }
                products.push((Product::Builder, design(ED_BUILDER, None)));
            } else if objective.is_ed2() {
                for raider in params.ed2_raiders()? {
                    wave(raider);
                }
            } else if game.world().ed4() {
                for (i, raider) in params.ed4_raiders()?.into_iter().enumerate() {
                    let mut unit = design(raider.hull, Some(raider.gun));
                    if i == 0 {
                        unit.parts[2] = Some("UCSBANNER".into());
                    }
                    products.push((Product::Raider(raider), unit));
                }
            } else if game.world().ed7() {
                // Keep all four slots, including holes, in script order.
                for (i, (hull, parts)) in [
                    ("EDUHT3", [Some("EDWHL3"), None, Some("EDWSR3"), None]),
                    (
                        "EDUBT2",
                        [
                            Some("EDWHL3"),
                            Some("EDWHL3"),
                            Some("EDWSI2"),
                            Some("EDBANNER"),
                        ],
                    ),
                    ("EDUA41", [Some("EDWAMR2"), None, None, None]),
                    (
                        "UCSUBL2",
                        [Some("UCSWBHP3"), Some("UCSBANNER"), Some("UCSBANNER"), None],
                    ),
                    (
                        "UCSUBL2",
                        [Some("UCSWBHP3"), Some("UCSBANNER"), Some("UCSWSH3"), None],
                    ),
                ]
                .into_iter()
                .enumerate()
                {
                    products.push((
                        Product::Ed7(i),
                        Appearance {
                            hull: hull.into(),
                            parts: parts.map(|p| p.map(Into::into)),
                        },
                    ));
                }
            } else if game.world().ed9() || game.world().ed10() {
                let mut tank = design("LCUCU3", Some("LCWHL2"));
                tank.parts[1] = Some("LCWHL2".into());
                tank.parts[2] = Some("LCWSL2".into());
                tank.parts[3] = Some("LCBANNER".into());
                if game.world().ed10() {
                    products.push((Product::Ed10(0), tank));
                    products.push((Product::Ed10(1), design("LCUHT1", Some("LCWHC1"))));
                    products.push((Product::Ed10(2), design("LCUBO2", Some("LCWAS2"))));
                } else {
                    products.push((Product::Ed9(0), tank));
                    products.push((Product::Ed9(1), design("LCUHT1", Some("LCWHC1"))));
                    products.push((Product::Ed9(2), design(ED_BUILDER, None)));
                    products.push((Product::LcHeadquarters, design("LCBHQ", None)));
                }
            } else if game.world().ed8() {
                let mut tank = design("EDUBT2", Some("EDWHL3"));
                tank.parts[1] = Some("EDWHL3".into());
                tank.parts[2] = Some("EDWSI2".into());
                tank.parts[3] = Some("EDBANNER".into());
                products.push((Product::Ed8(0), tank));
                products.push((Product::Ed8(1), design("EDUA41", Some("EDWAMR2"))));
                products.push((Product::Center, design("EDBBC", None)));
            } else if game.world().ed6() {
                for (i, (hull, gun, turret)) in [
                    ("EDUHT3", "EDWHC2", Some("EDBANNER")),
                    ("EDUHT3", "EDWHL3", Some("EDWSR3")),
                    ("EDUA41", "EDWAMR2", None),
                ]
                .into_iter()
                .enumerate()
                {
                    let mut unit = design(hull, Some(gun));
                    unit.parts[2] = turret.map(Into::into);
                    products.push((Product::Ed6(i), unit));
                }
            } else if game.world().ed5() {
                products.push((Product::Builder, design(ED_BUILDER, None)));
                for (i, raider) in params.ed5_raiders()?.into_iter().enumerate() {
                    let mut unit = design(raider.hull, Some(raider.gun));
                    unit.parts[2] = match i {
                        0 => Some("EDBANNER".into()),
                        2 => Some("EDWSR3".into()),
                        _ => None,
                    };
                    products.push((Product::Ed5(i), unit));
                }
            }
            for b in [
                Building::Factory,
                Building::Base,
                Building::PowerPlant,
                Building::Mine,
                Building::Refinery,
            ] {
                if let Ok(hull) = params.ed_building_design(b) {
                    products.push((Product::Structure(b), design(hull, None)));
                }
            }
            if game
                .world()
                .construction_cost(Building::LandingZone)
                .is_some()
            {
                products.push((
                    Product::Structure(Building::LandingZone),
                    design(ED_LANDING, None),
                ));
            }
            if let Ok(vehicle) = ed_product(&params, game.world()) {
                products.push((Product::Vehicle, vehicle));
            }
            if let Ok((hull, part)) = params.ed_vehicle_design(true) {
                products.push((Product::Carrier, design(hull, Some(part))));
            }
            if game.world().courier_cost().is_some() {
                products.push((
                    Product::Courier,
                    design(moon2510::parameters::ED_COURIER, None),
                ));
            }
        } else if matches!(objective, Objective::Ucs(g) if g.tunnel().is_some()) {
            let raider = params.ucs1_raider()?;
            let mut vehicle = design(raider.hull, Some(raider.gun));
            vehicle.parts[2] = Some("LCBANNER".into());
            products.push((Product::Raider(raider), vehicle));
        } else if objective.is_defense() || game.world().conquest() {
            // Only fresh ground production uses the launch design. Roster
            // IDs, script arrivals and UCS7's airfield retain their models.
            let (hull, gun) = ucs_product(&params, game.world())?;
            products.push((Product::Vehicle, design(hull, Some(gun))));
            if objective.is_conquest() || game.world().tunnels_enabled() {
                products.push((Product::Builder, design(UCS_BUILDER, None)));
            }
            if objective.is_defense() && game.world().tunnels_enabled() {
                for (i, raider) in params.ucs2_tunnel_raiders()?.into_iter().enumerate() {
                    let mut vehicle = design(raider.hull, Some(raider.gun));
                    if i == 1 {
                        vehicle.parts[2] = Some("LCBANNER".into());
                    }
                    products.push((Product::Raider(raider), vehicle));
                }
            }
            if game.world().siege() {
                for (i, part) in ["UCSBANNER", "UCSWSMR1"].into_iter().enumerate() {
                    let mut vehicle = design("UCSUHL3", Some("UCSWBHP3"));
                    vehicle.parts[2] = Some(part.into());
                    products.push((Product::Escort(i), vehicle));
                }
            }
            if game.world().ucs8() || game.world().ucs9() || game.world().ucs10() {
                for (slot, (hull, parts)) in [
                    ("LCUHERO", ["LCWHC1", "", "", ""]),
                    ("LCUCU3", ["LCWHL2", "LCWHS2", "LCBANNER", ""]),
                    ("UCSUHL3", ["UCSWBHC2", "", "UCSBANNER", ""]),
                    ("UCSUBL2", ["UCSWBHP3", "UCSBANNER", "UCSBANNER", ""]),
                    ("UCSUBL2", ["UCSWBHP3", "UCSBANNER", "UCSWSH3", ""]),
                    ("UCSUBL2", ["UCSWBHC2", "UCSWSSR3", "UCSBANNER", ""]),
                    ("UCSUBL2", ["UCSWBHG2", "UCSWSSR3", "UCSWSH3", ""]),
                ]
                .into_iter()
                .enumerate()
                {
                    if (game.world().ucs9() || game.world().ucs10()) && slot < 3 {
                        continue;
                    }
                    let owners: &[Player] = if slot < 2 {
                        &[Player(3), Player(1)]
                    } else {
                        &[Player(0)]
                    };
                    for &owner in owners {
                        products.push((
                            Product::Golan(slot, owner),
                            Appearance {
                                hull: hull.into(),
                                parts: parts.map(|p| (!p.is_empty()).then(|| p.to_owned())),
                            },
                        ));
                    }
                }
            }
            if game.world().ucs7() {
                products.push((Product::Bomber, design(UCS7_BOMBER, Some(UCS7_BOMB))));
                products.push((
                    Product::Structure(Building::Harbor),
                    design(UCS7_HARBOR, None),
                ));
                products.push((Product::UcsShip, design(UCS7_SHIP, Some(UCS7_MISSILE))));
                for (i, (hull, parts)) in [
                    ("LCUCU3", ["LCWHL2", "LCWHL2", "LCWSL2", "LCWSL2"]),
                    ("LCUCR3", ["LCWHL2", "", "LCWSL2", ""]),
                    ("LCUCR3", ["LCWMR3", "", "", ""]),
                    ("EDUBT2", ["EDWHC2", "EDWHC2", "EDWCA2", "EDWCA2"]),
                    ("EDUHT3", ["EDWHC2", "", "EDWCA2", ""]),
                    ("EDUHT3", ["EDWMR3", "", "", ""]),
                    ("EDUSS3", ["EDWSR3", "", "", ""]),
                ]
                .into_iter()
                .enumerate()
                {
                    let unit = Appearance {
                        hull: hull.into(),
                        parts: parts.map(|name| (!name.is_empty()).then(|| name.to_owned())),
                    };
                    products.push((Product::Ucs7(i), unit));
                }
            }
            if game.world().ucs6() {
                // The same truck keeps its ID and changes livery on transfer.
                for owner in [Player(3), Player(1)] {
                    products.push((Product::Ucs6(0, owner), design("EDUMM11", None)));
                }
                for (index, owner, hull, gun, mount) in [
                    (1, Player(0), "EDUHT3", "EDWHC2", "EDWSR3"),
                    (2, Player(0), "EDUHT3", "EDWHC2", "EDBANNER"),
                    (3, Player(2), "LCUCR3", "LCWHL2", "LCBANNER"),
                ] {
                    let mut vehicle = design(hull, Some(gun));
                    vehicle.parts[2] = Some(mount.into());
                    products.push((Product::Ucs6(index, owner), vehicle));
                }
            }
            if game.world().ucs5() {
                for (i, raider) in params.ucs5_raiders()?.into_iter().enumerate() {
                    let mut vehicle = design(raider.hull, Some(raider.gun));
                    if i < 2 {
                        vehicle.parts[1] = Some("UCSWSSP2".into());
                    }
                    vehicle.parts[2] = match i {
                        0 => Some("UCSBANNER".into()),
                        1 => Some("UCSWSMR1".into()),
                        2 => Some("LCBANNER".into()),
                        _ => None,
                    };
                    products.push((Product::Ucs5(i), vehicle));
                }
            }
            if game
                .world()
                .construction_cost(Building::LandingZone)
                .is_some()
            {
                products.push((
                    Product::Structure(Building::LandingZone),
                    design(UCS_LANDING, None),
                ));
            }
            if game.world().conquest() {
                products.push((
                    Product::Structure(Building::PowerPlant),
                    design(UCS_PLANT, None),
                ));
                products.push((
                    Product::Structure(Building::Factory),
                    design(UCS_FACTORY, None),
                ));
            }
        }
        if objective == Objective::None {
            products.extend(builders::placed_products(&params, game.world(), &roster));
        }
        let trees = (objective == Objective::None && !mission.is_hidden())
            .then(|| foliage::placements(&params, mission));
        let mut models = Self::load_scene(
            data,
            params,
            roster,
            products,
            art,
            trees.unwrap_or_default(),
        )?;
        models.place_bearings(game.world(), opening);
        Ok(models)
    }

    fn place_bearings(&mut self, world: &moon2510::world::World, bearings: BTreeMap<UnitId, u8>) {
        let mut fitted = BTreeMap::new();
        for (id, angle) in bearings {
            let Some(unit) = world.unit(id) else { continue };
            let tower =
                unit.building() == Some(Building::Tower) || crate::terminal::fixed_defense(unit);
            if !unit.is_factory() {
                self.opening.insert(id, angle);
            }
            if unit.building().is_none() {
                continue;
            }
            let Some(index) = self.index(unit) else {
                continue;
            };
            let hull = crate::display::facing::placed_angle(angle);
            let facing = Facing { hull, turret: hull };
            // The editor writes quarter turns (objectfiles.cpp). Fit each
            // once per mesh. Other valid byte angles share the full rotation
            // envelope so arbitrary maps can't force 256 scans per mesh.
            let fixed = angle.is_multiple_of(64).then_some(angle);
            let bounds = fitted.entry((index, fixed)).or_insert_with(|| {
                Model::fit(&self.meshes[index].vertices, fixed.map(|_| facing)).ok()
            });
            if let Some(bounds) = *bounds {
                self.foundations.insert(
                    id,
                    Foundation {
                        hull,
                        bounds,
                        tower,
                    },
                );
            }
        }
    }

    // Called after visibility and roster resolution. A fixed orientation
    // survives gaps in sight without storing a previously observed pose.
    pub(super) fn board_instance(
        &self,
        index: usize,
        id: UnitId,
        rect: [f32; 4],
        facing: Facing,
    ) -> Instance {
        let mesh = &self.meshes[index];
        if let Some(base) = self.foundations.get(&id) {
            Instance {
                bounds: base.bounds,
                ..mesh.instance(rect, base.facing(facing))
            }
        } else {
            mesh.instance(rect, facing)
        }
    }

    // Project the muzzle in the same frame as the individual placement.
    // Its mount rotates with the base, while its barrel follows live fire.
    pub(super) fn board_muzzle(
        &self,
        index: usize,
        id: UnitId,
        facing: Facing,
        number: usize,
    ) -> Option<[f32; 2]> {
        let mesh = &self.meshes[index];
        if let Some(base) = self.foundations.get(&id) {
            mesh.muzzle_in(base.facing(facing), number, base.bounds)
        } else {
            mesh.muzzle(facing, number)
        }
    }

    pub(super) fn projected_muzzle(
        &self,
        c: &super::Canvas,
        (center, size): ([f32; 2], f32),
        index: usize,
        id: UnitId,
        facing: Facing,
        number: usize,
    ) -> Option<[f32; 2]> {
        // Validate the socket in its original fitted frame first. A tall
        // grounded tower can legitimately rise past the flat model box.
        let [mut u, mut v] = self.board_muzzle(index, id, facing, number)?;
        let mut elevation = 0.;
        if c.placements.perspective.is_some() {
            let grounds = self.armed_grounds.get_or_init(|| {
                self.meshes
                    .iter()
                    .map(|mesh| {
                        if mesh.muzzles.is_empty() {
                            return None;
                        }
                        mesh.vertices.iter().map(|p| p[2]).reduce(f32::min)
                    })
                    .collect()
            });
            let ground = grounds.get(index).copied().flatten()?;
            let mesh = &self.meshes[index];
            let pose = self
                .board_instance(index, id, [0.; 4], facing)
                .rotate(c.placements.yaw);
            let [cx, cy, _, scale] = grounded_bounds(pose.bounds, ground);
            let muzzle = mesh.muzzles[number % mesh.muzzles.len()];
            let [x, y, _] = project_angles(muzzle, pose.angles);
            u = (x - cx) * scale;
            v = (y - cy) * scale + 0.09;
            elevation = (muzzle[2] - ground) * scale;
        }
        model_point(c, center, size, [u, v, elevation])
    }

    fn load_catalog(
        data: &Archive,
        params: Parameters,
        roster: Roster,
        products: Vec<(Product, Appearance)>,
        art: &Artwork,
    ) -> Result<Self> {
        Self::load_scene(data, params, roster, products, art, foliage::Trees::new())
    }

    fn load_scene(
        data: &Archive,
        params: Parameters,
        roster: Roster,
        products: Vec<(Product, Appearance)>,
        art: &Artwork,
        trees: foliage::Trees,
    ) -> Result<Self> {
        let mut models = Self::catalog_with_scenery(
            roster,
            products,
            |models, remaining| models.add_foliage(data, trees, remaining),
            |design, player| Model::load(data, &params, design, player, None),
            |design, player| Model::load(data, &params, design, player, Some(art)).ok(),
        );
        if models.meshes.is_empty() {
            return Err("no compatible installed unit artwork".into());
        }
        models.add_damage(Some(data), art);
        Ok(models)
    }

    fn catalog(
        roster: Roster,
        products: Vec<(Product, Appearance)>,
        load: impl FnMut(&Appearance, Player) -> Result<Model>,
        upgrade: impl FnMut(&Appearance, Player) -> Option<Model>,
    ) -> Self {
        Self::catalog_with_scenery(roster, products, |_, _| {}, load, upgrade)
    }

    fn catalog_with_scenery(
        roster: Roster,
        products: Vec<(Product, Appearance)>,
        scenery: impl FnOnce(&mut Self, &mut usize),
        mut load: impl FnMut(&Appearance, Player) -> Result<Model>,
        mut upgrade: impl FnMut(&Appearance, Player) -> Option<Model>,
    ) -> Self {
        let mut models = Self::default();
        let mut cached = BTreeMap::new();
        let mut remaining = MODEL_BUDGET;
        // A split builder match can need four mobile and six structure
        // designs per owner. Keep the smaller lookup limit on map rosters
        // and the same byte budget for all artwork.
        let lookup_limit = if roster.is_empty()
            && products
                .iter()
                .all(|(key, _)| matches!(key, Product::Skirmish(..)))
        {
            16 * 10
        } else {
            64
        };
        let mut resolve = |design: Appearance, owner: Player| {
            let key = (design, owner.0);
            if let Some(&cached) = cached.get(&key) {
                return cached;
            }
            // Bound both successful and failed lookups of local resources.
            if cached.len() >= lookup_limit {
                return None;
            }
            let index = load(&key.0, owner).ok().and_then(|model| {
                let bytes = model.bytes();
                if bytes > remaining {
                    return None;
                }
                remaining -= bytes;
                let index = models.meshes.len();
                models.meshes.push(model);
                Some(index)
            });
            cached.insert(key, index);
            index
        };
        for (id, owner, design) in roster {
            models.last_initial = models.last_initial.max(id.get());
            if let Some(index) = resolve(design, owner) {
                models.initial.insert(id, (owner, index));
            }
        }
        for (product, design) in products {
            let owner = match product {
                Product::Skirmish(owner, _)
                | Product::PlacedCourier(owner)
                | Product::Ucs6(_, owner)
                | Product::Golan(_, owner) => owner,
                Product::Ucs7(0..=2) | Product::Ed6(2) | Product::Ed7(3..) | Product::Ucs5(2..) => {
                    Player(2)
                }
                Product::Setup(_)
                | Product::Lc4(0..=4)
                | Product::Lc5(2..)
                | Product::Lc6(_)
                | Product::Lc7(_)
                | Product::Lc9(0..=7)
                | Product::Lc10(0..=9)
                | Product::Lc8(_) => Player(0),
                Product::Raider(_)
                | Product::Escort(3..)
                | Product::Ucs5(_)
                | Product::Ed5(_)
                | Product::Ed6(_)
                | Product::Ed7(_)
                | Product::Ed8(_)
                | Product::Ed9(0 | 1)
                | Product::Ed10(_)
                | Product::Ucs7(_) => Player(0),
                _ => Player(1),
            };
            if let Some(index) = resolve(design, owner) {
                models.products.push((product, index));
            }
        }
        if !models.meshes.is_empty() {
            scenery(&mut models, &mut remaining);
        }
        // Reserve the original catalog first. Large optional textures must
        // never crowd a later unit or a reinforcement out of the budget.
        for ((design, owner), index) in cached {
            let Some(index) = index else { continue };
            if let Some(model) = upgrade(&design, Player(owner)) {
                let available = remaining + models.meshes[index].bytes();
                if model.bytes() <= available {
                    remaining = available - model.bytes();
                    models.meshes[index] = model;
                }
            }
        }
        models
    }

    pub fn resolve(&self, unit: &Unit, world: &moon2510::world::World) -> Option<usize> {
        if let Some(product) = world
            .ed3_arrival(unit)
            .or_else(|| world.siege_escort(unit.id()).map(|n| (n % 4) / 2))
            .map(Product::Escort)
            .or_else(|| {
                world
                    .placed_courier(unit.id())
                    .then_some(Product::PlacedCourier(unit.player()))
            })
            .or_else(|| {
                // Read the launch design from the frame being displayed.
                // The factory may already be producing a different tank.
                world
                    .alternate_vehicle(unit.id())
                    .then_some(Product::Skirmish(
                        unit.player(),
                        builders::Kind::AlternateVehicle,
                    ))
            })
            .or_else(|| {
                world
                    .ucs6_arrival(unit)
                    .map(|i| Product::Ucs6(i, unit.player()))
            })
            .or_else(|| {
                world
                    .ucs8_arrival(unit)
                    .or_else(|| world.ucs9_arrival(unit).map(|n| n + 3))
                    .map(|i| Product::Golan(i, unit.player()))
            })
            .or_else(|| world.ucs7_arrival(unit).map(Product::Ucs7))
            .or_else(|| {
                (world.ucs7()
                    && unit.player() == Player(1)
                    && unit.id().get() > self.last_initial
                    && unit.is_aircraft())
                .then_some(Product::Bomber)
            })
            .or_else(|| world.ucs5_arrival(unit).map(Product::Ucs5))
            .or_else(|| {
                (world.training_helper() == Some(unit.id())).then_some(Product::TutorialScout)
            })
            .or_else(|| world.lc7_arrival(unit).map(Product::Lc7))
            .or_else(|| world.lc8_arrival(unit).map(Product::Lc8))
            .or_else(|| world.lc9_arrival(unit).map(Product::Lc9))
            .or_else(|| world.lc10_arrival(unit).map(Product::Lc10))
            .or_else(|| {
                if world.has_orbit() && unit.player() == Player(1) {
                    Orbital::ALL
                        .into_iter()
                        .find(|k| Some(k.kind()) == unit.lc_kind())
                        .map(Product::Orbit)
                } else {
                    None
                }
            })
            .or_else(|| world.lc6_arrival(unit).map(Product::Lc6))
            .or_else(|| world.lc5_arrival(unit).map(Product::Lc5))
            .or_else(|| world.lc4_arrival(unit).map(Product::Lc4))
            .or_else(|| {
                (world.lc4_hq() == Some(unit.id()) && unit.player() == Player(1))
                    .then_some(Product::CapturedHq)
            })
            .or_else(|| world.ed10_arrival(unit).map(Product::Ed10))
            .or_else(|| world.ed9_arrival(unit).map(Product::Ed9))
            .or_else(|| {
                (world.ed9_hq() == Some(unit.id()) && unit.player() == Player(1))
                    .then_some(Product::LcHeadquarters)
            })
            .or_else(|| world.ed8_arrival(unit).map(Product::Ed8))
            .or_else(|| {
                (world.ed8() && unit.player() == Player(1) && unit.is_outpost())
                    .then_some(Product::Center)
            })
            .or_else(|| world.ed5_arrival(unit).map(Product::Ed5))
            .or_else(|| {
                (unit.id().get() > self.last_initial && world.supply_payload(unit.id()).is_some())
                    .then_some(Product::Courier)
            })
            .or_else(|| world.ed7_arrival(unit).map(Product::Ed7))
            // The three mission trucks are in the original roster.
            .or_else(|| world.ed6_arrival(unit).filter(|&i| i < 3).map(Product::Ed6))
        {
            return self
                .products
                .iter()
                .find(|(kind, _)| *kind == product)
                .map(|p| p.1);
        }
        // The rescued vehicle keeps its original equipment when it joins LC.
        if world.tutorial_ed2() || world.lc6_target() == Some(unit.id()) {
            return self.initial.get(&unit.id()).map(|&(_, index)| index);
        }
        self.index(unit)
    }

    pub fn index(&self, unit: &Unit) -> Option<usize> {
        if unit.id().get() <= self.last_initial {
            let (owner, index) = self.initial.get(&unit.id())?;
            return (*owner == unit.player()).then_some(*index);
        }
        // Skirmish catalogs contain only per-slot products. Slot zero is
        // a regular owner there, not a scripted reinforcement.
        let product = if matches!(self.products.first(), Some((Product::Skirmish(..), _))) {
            Product::Skirmish(unit.player(), builders::Kind::for_unit(unit))
        } else if unit.player() == Player(0) {
            // Never guess a wave's weapon from unit ID or arrival order.
            let mut matches = self.products.iter().filter_map(|(kind, index)| match kind {
                Product::Raider(raider) if raider.matches(unit) => Some(*index),
                _ => None,
            });
            let first = matches.next()?;
            return matches.next().is_none().then_some(first);
        } else if unit.player() != Player(1) {
            return None;
        } else {
            Product::for_unit(unit)
        };
        self.products
            .iter()
            .find(|(kind, _)| *kind == product)
            .map(|p| p.1)
    }
}

// Both the factory HUD and model catalog resolve the saved design.
// Only the mission default retains the second weapon mount.
pub(super) fn ed_product(
    params: &Parameters,
    w: &moon2510::world::World,
) -> std::io::Result<Appearance> {
    if let Some(ids) = w.factory_design() {
        let (hull, gun) = params.ground_names(ids)?;
        return Ok(design(hull, Some(gun)));
    }
    if w.ed7() || w.ed8() || w.ed9() || w.ed10() {
        let mut heavy = design(ED7_TANK, Some(ED7_GUN));
        heavy.parts[2] = Some(ED7_ROCKET.into());
        return Ok(heavy);
    }
    let (hull, gun) = params.ed_vehicle_design(false)?;
    Ok(design(hull, Some(gun)))
}

pub(super) fn lc_product<'a>(
    params: &'a Parameters,
    w: &moon2510::world::World,
) -> std::io::Result<(&'a str, &'a str)> {
    if let Some(ids) = w.factory_design() {
        return params.ground_names(ids);
    }
    Ok(if w.lc7() {
        (LC7_DEFENDER, LC7_GUN)
    } else if w.lc8() || w.lc9() || w.lc10() {
        (LC8_DEFENDER, LC8_GUN)
    } else {
        (LC_DEFENDER, LC_DEFENDER_GUN)
    })
}

pub(super) fn ucs_product<'a>(
    params: &'a Parameters,
    w: &moon2510::world::World,
) -> std::io::Result<(&'a str, &'a str)> {
    if let Some(ids) = w.factory_design() {
        return params.ground_names(ids);
    }
    if w.ucs3() {
        use moon2510::parameters::{UCS3_GUARD, UCS3_GUN};
        return Ok((UCS3_GUARD, UCS3_GUN));
    }
    let guard = w.ucs5() || w.ucs6() || w.ucs7() || w.ucs8() || w.ucs9() || w.ucs10();
    Ok(params.ucs_vehicle_design(guard))
}

fn design(hull: &str, part: Option<&str>) -> Appearance {
    Appearance {
        hull: hull.into(),
        parts: [part.map(str::to_owned), None, None, None],
    }
}

impl Model {
    fn bytes(&self) -> usize {
        std::mem::size_of_val(self.vertices.as_slice())
            + std::mem::size_of_val(self.muzzles.as_slice())
            + self
                .batches
                .iter()
                .map(|(_, p)| p.pixels.len())
                .sum::<usize>()
    }

    fn load(
        data: &Archive,
        params: &Parameters,
        design: &Appearance,
        player: Player,
        art: Option<&Artwork>,
    ) -> Result<Self> {
        let read = |key: &str| -> Result<_> {
            let name = params.mesh_name(key).ok_or("missing unit mesh name")?;
            Ok(geometry::read(data, name)?)
        };
        let mut hull = match art {
            Some(art) => art.hull(data, params.mesh_name(&design.hull).ok_or("missing hull")?)?,
            None => read(&design.hull)?,
        };
        let hull_textures: Vec<_> = hull
            .nodes
            .iter()
            .map(|node| node.texture.to_ascii_lowercase())
            .collect();
        for (name, slot) in design.parts.iter().zip(hull.mounts) {
            let (Some(name), Some(offset)) = (name, slot) else {
                continue;
            };
            let key = name.split_once('@').map_or(name.as_str(), |s| s.0);
            if let Ok(part) = read(key) {
                hull.attach(part, offset, params.kind(key) == Some(0x102))?;
            }
        }
        // Same inherited VEHICLE mask as Parameters, including aircraft.
        let mobile = params
            .kind(&design.hull)
            .is_some_and(|kind| kind & 0x00c0_0101 == 0x00c0_0101);
        Self::build(&hull.nodes, mobile, |name| {
            if let Some(art) = art
                && hull_textures.iter().any(|n| n == name)
                && let Some(image) = art.picture(name, player)
            {
                return image;
            }
            // The native renderer creates Banner.tex at runtime from player
            // emblems (screendraw.cpp). Use the team's color on that fabric.
            let texture = match name.rsplit(['/', '\\']).next() {
                Some("banner.tex") => "sidecolor.tex",
                _ => name,
            };
            Picture::installed(texture, &data.texture(texture)?, player)
        })
    }

    fn build(
        nodes: &[geometry::Node],
        mobile: bool,
        mut texture: impl FnMut(&str) -> Result<Picture>,
    ) -> Result<Self> {
        let mut muzzles = Vec::new();
        for node in nodes {
            if let Some(pivot) = node.turret {
                for &p in node.muzzles.iter().flatten() {
                    muzzles.push(split(p, Some(pivot)));
                }
            }
        }
        let mut groups = BTreeMap::new();
        let mut count = 0;
        for node in nodes.iter().filter(|n| !n.faces.is_empty()) {
            count += node.faces.len();
            if count > 100_000 || node.texture.len() > 255 {
                return Err("unit geometry exceeds display limits".into());
            }
            groups
                .entry(node.texture.to_ascii_lowercase())
                .or_insert_with(Vec::new)
                .push(node);
        }
        if count == 0 || groups.len() > 16 {
            return Err("invalid unit geometry or texture count".into());
        }
        let mut vertices = Vec::with_capacity(count * 3);
        let mut batches = Vec::new();
        for (name, nodes) in groups {
            let start = vertices.len() as u32;
            for node in nodes {
                for &index in node.faces.iter().flatten() {
                    let v = node
                        .vertices
                        .get(usize::from(index))
                        .ok_or("invalid unit face")?;
                    let [x, y, z, gx, gy] = split(v.position, node.turret);
                    let [nx, ny, nz] = v.normal;
                    let [u, v] = v.uv;
                    let out = [
                        x,
                        y,
                        z,
                        nx,
                        ny,
                        nz,
                        u,
                        v,
                        gx,
                        gy,
                        f32::from(node.turret.is_some()),
                    ];
                    if !out.iter().all(|x| x.is_finite()) {
                        return Err("invalid model vertex".into());
                    }
                    vertices.push(out);
                }
            }
            batches.push((start..vertices.len() as u32, texture(&name)?));
        }
        let bounds = Self::fit(&vertices, (!mobile).then(Facing::default))?;
        Ok(Self {
            vertices,
            damage: Default::default(),
            batches,
            bounds,
            muzzles,
        })
    }

    // Fit a fixed foundation or the entire envelope of a rotating hull.
    // Either can have parts that turn independently around their sockets.
    fn fit(vertices: &[[f32; 11]], fixed: Option<Facing>) -> Result<[f32; 4]> {
        let mut lo = [f32::INFINITY; 3];
        let mut hi = [f32::NEG_INFINITY; 3];
        for &[x, y, z, _, _, _, _, _, gx, gy, _] in vertices {
            let (center, r) = if let Some(facing) = fixed {
                (project([x, y, z, 0., 0.], facing), gx.hypot(gy))
            } else {
                ([0., -COS * z, -SIN * z], x.hypot(y) + gx.hypot(gy))
            };
            let radius = [r, r * SIN, r * COS];
            for i in 0..3 {
                lo[i] = lo[i].min(center[i] - radius[i]);
                hi[i] = hi[i].max(center[i] + radius[i]);
            }
        }
        // Leave space above the model for status bars and keep the whole
        // depth range inside the clip volume.
        let span = ((hi[0] - lo[0]) / 0.98)
            .max((hi[1] - lo[1]) / 0.77)
            .max((hi[2] - lo[2]) / 0.98);
        if !span.is_finite() || span < 0.0001 {
            return Err("degenerate unit mesh".into());
        }
        Ok([
            (lo[0] + hi[0]) * 0.5,
            (lo[1] + hi[1]) * 0.5,
            (lo[2] + hi[2]) * 0.5,
            span.recip(),
        ])
    }

    pub fn instance(&self, rect: [f32; 4], f: Facing) -> Instance {
        let (hs, hc) = f.hull.sin_cos();
        let (ts, tc) = f.turret.sin_cos();
        Instance {
            rect,
            depth_ratio: 1.,
            angles: [hs, hc, ts, tc],
            bounds: self.bounds,
            shadow: rect,
            stage: Stage::Complete,
            damage: 0,
            heat_glow: 0.,
            signal: [0.; 4],
        }
    }

    pub fn muzzle(&self, f: Facing, number: usize) -> Option<[f32; 2]> {
        self.muzzle_in(f, number, self.bounds)
    }

    fn muzzle_in(&self, f: Facing, number: usize, bounds: [f32; 4]) -> Option<[f32; 2]> {
        let &p = self.muzzles.get(number % self.muzzles.len().max(1))?;
        let [x, y, _] = project(p, f);
        let [cx, cy, _, scale] = bounds;
        let offset = [(x - cx) * scale, (y - cy) * scale + 0.09];
        // A bad muzzle in a local mesh must not stretch an overlay across the map.
        offset.iter().all(|x| x.abs() <= 0.5).then_some(offset)
    }
}

fn split([x, y, z]: [f32; 3], pivot: Option<[f32; 2]>) -> [f32; 5] {
    let [px, py] = pivot.unwrap_or([x, y]);
    [px, py, z, x - px, y - py]
}

// Same transformation as model_vertex. The hull rotates the attachment
// socket; only the part relative to that socket rotates with the turret.
fn project(point: [f32; 5], f: Facing) -> [f32; 3] {
    let (hs, hc) = f.hull.sin_cos();
    let (ts, tc) = f.turret.sin_cos();
    project_angles(point, [hs, hc, ts, tc])
}

fn project_angles([x, y, z, gx, gy]: [f32; 5], [hs, hc, ts, tc]: [f32; 4]) -> [f32; 3] {
    let dx = x * hs + y * hc + gx * ts + gy * tc;
    let dy = -x * hc + y * hs - gx * tc + gy * ts;
    [dx, SIN * dy - COS * z, -COS * dy - SIN * z]
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::geometry::{Node, Vertex};

    #[test]
    fn clockwise_yaw_turns_both_headings_and_the_offset_center_before_pitch() {
        let (east, south, z) = (-1., 2.25, 3.5);
        let mesh = Model {
            vertices: Vec::new(),
            bounds: [east, SIN * south - COS * z, -COS * south - SIN * z, 0.2],
            muzzles: Vec::new(),
            damage: Default::default(),
            batches: Vec::new(),
        };
        let facing = Facing {
            hull: 0.3,
            turret: -1.2,
        };
        let pose = mesh.instance([0.1, 0.2, 0.3, -0.4], facing);
        assert_eq!(pose.rotate(0.), pose);
        let yaw = std::f32::consts::FRAC_PI_2;
        let turned = pose.rotate(yaw);
        let expected = mesh.instance(
            pose.rect,
            Facing {
                hull: facing.hull + yaw,
                turret: facing.turret + yaw,
            },
        );
        let center = [-south, SIN * east - COS * z, -COS * east - SIN * z, 0.2];
        for (a, b) in turned
            .bounds
            .into_iter()
            .zip(center)
            .chain(turned.angles.into_iter().zip(expected.angles))
        {
            assert!((a - b).abs() < 1e-6);
        }
        assert_eq!(turned.rect, pose.rect);
        assert_eq!(turned.shadow, pose.shadow);
    }

    #[test]
    fn grounded_bounds_anchor_the_fitted_center_at_the_base_of_an_offset_mesh() {
        let (south, z, ground) = (2.25, 3.5, -0.75);
        let bounds = [-1., SIN * south - COS * z, -COS * south - SIN * z, 0.2];
        let fitted = grounded_bounds(bounds, ground);
        assert_eq!(
            [fitted[0], fitted[2], fitted[3]],
            [bounds[0], bounds[2], bounds[3]]
        );
        let local_y = (SIN * south - COS * ground - fitted[1]) * fitted[3] + 0.09;
        assert!(local_y.abs() < 1e-6);
    }

    #[test]
    fn shared_mesh_uses_each_placed_units_opening_bearing() -> Result<()> {
        use crate::display::facing::Headings;
        use moon2510::{
            land::Land,
            mission::Layer,
            world::{Pos, World},
        };

        let mut world = World::new(Land::flat(16, 16)?, 1);
        let owner = Player(0);
        let mut roster = Vec::new();
        let mut bearings = BTreeMap::new();
        for (x, angle) in [(3, 0), (4, 64), (5, 128), (6, 192), (7, 32)] {
            let id = world.spawn(owner, Pos { x, y: 4 })?;
            roster.push((id, owner, design("tank", None)));
            bearings.insert(id, angle);
        }
        let mut models = Models::catalog(
            roster,
            Vec::new(),
            |_, _| {
                Ok(Model {
                    vertices: Vec::new(),
                    bounds: [0.; 4],
                    muzzles: Vec::new(),
                    damage: Default::default(),
                    batches: Vec::new(),
                })
            },
            |_, _| None,
        );
        models.opening = bearings;
        assert_eq!(models.meshes.len(), 1);
        let mut headings = Headings::default();
        headings.observe_placed(&world, owner, Layer::Surface, Some(&models));
        let d = std::f32::consts::FRAC_1_SQRT_2;
        for (unit, [sin, cos]) in
            world
                .units()
                .zip([[0., 1.], [1., 0.], [0., -1.], [-1., 0.], [d, d]])
        {
            let index = models.visible_index(unit, &world, owner).unwrap();
            let instance = models.meshes[index].instance([0.; 4], headings.sample(unit.id(), 0.5));
            for (actual, expected) in instance.angles.into_iter().zip([sin, cos, sin, cos]) {
                assert!((actual - expected).abs() < 1e-6);
            }
        }
        Ok(())
    }

    #[test]
    fn setup_numbers_survive_missing_art_and_shared_meshes() {
        let models = Models::catalog(
            Vec::new(),
            ["A", "missing", "B", "A"]
                .into_iter()
                .enumerate()
                .map(|(i, gun)| (Product::Setup(i + 1), design("hull", Some(gun))))
                .collect(),
            |appearance, owner| {
                assert_eq!(owner, Player(0));
                if appearance.parts[0].as_deref() == Some("missing") {
                    return Err("no mesh".into());
                }
                Ok(Model {
                    vertices: Vec::new(),
                    bounds: [0.; 4],
                    muzzles: Vec::new(),
                    damage: Default::default(),
                    batches: Vec::new(),
                })
            },
            |_, _| None,
        );
        assert_eq!(models.meshes.len(), 2);
        assert_eq!(
            [4, 3, 2, 1, 0, 5].map(|n| models.setup_index(n)),
            [Some(0), Some(1), None, Some(0), None, None]
        );
    }

    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_setup_products_keep_only_complete_designs() -> Result<()> {
        let wd = std::path::PathBuf::from(std::env::var("MOON_WD")?);
        let data = Archive::open(&wd)?;
        let params = data.parameters()?;
        let (hull, gun) = params.ed_vehicle_design(false)?;
        let valid = [hull.to_owned(), gun.to_owned()];
        let mut choices = vec![valid.clone(); 6];
        choices[0][0] = "missing hull".into();
        choices[2][1] = "missing gun".into();
        let models = Models::setup_products(&data, &choices)?;
        assert_eq!(
            [1, 2, 3, 4, 5, 6].map(|n| models.setup_index(n)),
            [None, Some(0), None, Some(0), Some(0), Some(0)]
        );
        assert_eq!(models.meshes.len(), 1);
        assert!(models.meshes[0].vertices.iter().any(|v| v[10] == 1.));
        assert!(Models::setup_products(&data, &[]).is_err());
        assert!(Models::setup_products(&data, &choices[..1]).is_err());
        choices.push(valid);
        assert!(Models::setup_products(&data, &choices).is_err());
        Ok(())
    }

    #[test]
    fn malformed_texture_or_mip_is_rejected_and_team_image_is_selected() -> Result<()> {
        let mut data = Vec::<u8>::new();
        for word in [0x584554u32, 1, 0x10000000, 16] {
            data.extend(word.to_le_bytes());
        }
        for i in 0..16 {
            for word in [0x584554u32, 1, 0x03000006, 0x8888, 2, 2, 2] {
                data.extend(word.to_le_bytes());
            }
            data.extend([i; 20]);
        }
        let picture = Picture::installed("test.tex", &data, Player(2))?;
        assert_eq!(picture.size, [2, 2]);
        assert_eq!(picture.pixels, [2; 16]);
        for n in 0..data.len() {
            assert!(Picture::installed("test.tex", &data[..n], Player(2)).is_err());
        }
        data[12] = 255;
        assert!(Picture::installed("test.tex", &data, Player(2)).is_err());
        Ok(())
    }

    fn asymmetric_node() -> Node {
        Node {
            texture: "test".into(),
            vertices: [[1., 2., 0.], [-3., 0., 1.], [2., 20., 3.]]
                .map(|position| Vertex {
                    position,
                    normal: [0., 0., 1.],
                    uv: [0., 0.],
                })
                .into(),
            faces: vec![[0, 1, 2]],
            turret: None,
            muzzles: [None; 4],
        }
    }

    fn assert_fit(model: &Model, facing: Facing, bounds: [f32; 4]) {
        for point in &model.vertices {
            let [x, y, z] = project([point[0], point[1], point[2], point[8], point[9]], facing);
            let [cx, cy, cz, s] = bounds;
            let v = [(x - cx) * s, (y - cy) * s + 0.09, (z - cz) * s + 0.5];
            assert!(v[0].abs() <= 0.5);
            assert!((-0.3..=0.48).contains(&v[1]));
            assert!((0.0..1.0).contains(&v[2]));
        }
    }

    #[test]
    fn projection_fits_one_tile_and_leaves_status_bars_clear() -> Result<()> {
        let mut node = asymmetric_node();
        let build = |node: &Node| {
            Model::build(std::slice::from_ref(node), false, |_| {
                Ok(Picture::new([1, 1], vec![255; 4]))
            })
        };
        let model = build(&node)?;
        assert_eq!(model.vertices.len(), 3);
        assert_fit(&model, Facing::default(), model.bounds);
        node.faces[0][1] = u16::MAX;
        assert!(build(&node).is_err());
        node.faces[0] = [0; 3];
        assert!(build(&node).is_err());
        Ok(())
    }

    #[test]
    fn placed_factory_bounds_follow_each_bearing_without_rotating_unplaced_buildings() -> Result<()>
    {
        use moon2510::{
            land::Land,
            world::{Pos, World},
        };
        let mut world = World::new(Land::flat(16, 16)?, 1);
        let owner = Player(0);
        let mut bearings = BTreeMap::new();
        for (x, angle) in [(2, 0), (3, 64), (4, 128), (5, 192), (6, 37), (7, 255)] {
            bearings.insert(world.spawn_factory(owner, Pos { x, y: 4 })?, angle);
        }
        let unplaced = world.spawn_factory(owner, Pos { x: 8, y: 4 })?;
        let roster = world
            .units()
            .map(|u| (u.id(), owner, design("factory", None)))
            .collect();
        let mut models = Models::catalog(
            roster,
            Vec::new(),
            |_, _| {
                Model::build(&[asymmetric_node()], false, |_| {
                    Ok(Picture::new([1, 1], vec![255; 4]))
                })
            },
            |_, _| None,
        );
        assert_eq!(models.meshes.len(), 1);
        let rect = [0., 0., 1., 1.];
        let default = models.meshes[0].instance(rect, Facing::default());
        models.place_bearings(&world, bearings.clone());
        for (id, angle) in bearings {
            let hull = crate::display::facing::placed_angle(angle);
            let facing = Facing { hull, turret: hull };
            let instance = models.board_instance(0, id, rect, Facing::default());
            assert_eq!(
                instance.angles,
                models.meshes[0].instance(rect, facing).angles
            );
            assert_fit(&models.meshes[0], facing, instance.bounds);
        }
        assert_eq!(
            models.board_instance(0, unplaced, rect, Facing::default()),
            default
        );
        Ok(())
    }
    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_mounts_add_all_equipment_to_draw_batches() -> Result<()> {
        use moon2510::parameters::{ED_TOWER, ED_TOWER_GUN, UCS_TOWER, UCS_TOWER_GUN};

        let wd = std::path::PathBuf::from(std::env::var("MOON_WD")?);
        let data = Archive::open(&wd)?;
        let params = data.parameters()?;
        let triangles = |key: &str| -> Result<usize> {
            let mesh = geometry::read(&data, params.mesh_name(key).ok_or("missing mesh")?)?;
            Ok(mesh.nodes.iter().map(|n| n.faces.len()).sum())
        };
        for (hull, gun, second) in [
            ("EDUST3", "EDWCA2", None),
            ("UCSU4L1", "UCSWDHP2", Some("UCSBANNER")),
            (ED_TOWER, ED_TOWER_GUN, None),
            (UCS_TOWER, UCS_TOWER_GUN, None),
            ("LCBDE", "LCCCH1", Some("LCCCH1")),
        ] {
            let mut appearance = design(hull, Some(gun));
            appearance.parts[1] = second.map(str::to_owned);
            let model = Model::load(&data, &params, &appearance, Player(1), None)?;
            let mut expected = triangles(hull)?;
            for part in appearance.parts.iter().flatten() {
                let n = triangles(part)?;
                assert!(n > 0);
                expected += n;
            }
            assert_eq!(model.vertices.len(), 3 * expected, "{hull}");
            assert!(model.vertices.iter().any(|v| v[10] == 1.));
            assert!(model.muzzle(Facing::default(), 0).is_some(), "{hull}");
            assert_eq!(
                model
                    .batches
                    .iter()
                    .map(|(range, _)| range.len())
                    .sum::<usize>(),
                model.vertices.len()
            );
        }
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_ucs2_custom_ground_product_preserves_tunnel_units() -> Result<()> {
        use moon2510::research::{Mode, Queue};
        let wd = std::path::PathBuf::from(std::env::var("MOON_WD")?);
        let data = Archive::open(&wd)?;
        let (mission, land) = data.mission("!ds_ucsmission2")?;
        let params = data.parameters()?;
        let queue = Queue::new(1, Mode::Campaign)?;
        let game = Session::ucs_defense(land, &mission, &params, &data.script("ls_ucs_m02")?, 12)?;
        check_product(data, mission, game, queue, params.ucs_vehicle_design(false))
    }

    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_ucs7_custom_ground_product_keeps_aircraft_and_waves() -> Result<()> {
        use moon2510::research::{Mode, Queue};
        let wd = std::path::PathBuf::from(std::env::var("MOON_WD")?);
        let data = Archive::open(&wd)?;
        let (mission, land) = data.mission("!ds_ucsmission7")?;
        let params = data.parameters()?;
        let queue = Queue::new(1, Mode::Campaign)?;
        let game = Session::ucs7(land, &mission, &params, &data, 12)?;
        check_product(data, mission, game, queue, params.ucs_vehicle_design(true))
    }

    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_lc10_custom_product_keeps_relief_and_attack_models() -> Result<()> {
        let wd = std::path::PathBuf::from(std::env::var("MOON_WD")?);
        let data = Archive::open(&wd)?;
        let (mission, land) = data.mission("!ds_lcmission10")?;
        let queue = crate::journal::Journal::default()
            .factory_research(&data, "campaignlc_ds", Some(0))?
            .queue;
        let game = Session::lc10(land, &mission, &data.parameters()?, &data, 12)?;
        check_product(data, mission, game, queue, (LC8_DEFENDER, LC8_GUN))
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_late_ed_custom_product_preserves_roster_and_waves() -> Result<()> {
        use moon2510::research::{Mode, Queue};
        let wd = std::path::PathBuf::from(std::env::var("MOON_WD")?);
        for (n, start) in (7..=10).zip([Session::ed7, Session::ed8, Session::ed9, Session::ed10]) {
            let data = Archive::open(&wd)?;
            let (mission, land) = data.mission(&format!("!ds_edmission{n}"))?;
            let params = data.parameters()?;
            let game = start(land, &mission, &params, &data, 12)?;
            let default = ed_product(&params, game.world())?;
            assert_eq!(default.hull, ED7_TANK);
            assert_eq!(default.parts[0].as_deref(), Some(ED7_GUN));
            assert_eq!(default.parts[2].as_deref(), Some(ED7_ROCKET));
            check_product(
                data,
                mission,
                game,
                Queue::new(2, Mode::Campaign)?,
                (ED7_TANK, ED7_GUN),
            )?;
        }
        Ok(())
    }

    fn check_product(
        data: Archive,
        mission: Mission,
        game: Session,
        queue: moon2510::research::Queue,
        default: (&str, &str),
    ) -> Result<()> {
        let params = data.parameters()?;
        let product = params
            .ground_designs(&queue)?
            .find(|d| (d.hull, d.weapon) != default)
            .expect("alternative design");
        let land = game.world().land().clone();
        let art = Artwork::default();
        let initial = Models::with_art(&data, &game, &mission, &art)?;
        let chosen = game.with_factory_design(&params, &queue, product.ids)?;
        let restored = Session::restore(land, &chosen.save())?;
        let models = Models::with_art(&data, &restored, &mission, &art)?;
        assert_eq!(models.initial, initial.initial);
        assert!(initial.products.iter().any(|(k, _)| *k == Product::Vehicle));
        let expected = Model::load(
            &data,
            &params,
            &design(product.hull, Some(product.weapon)),
            Player(1),
            None,
        )?;
        for (kind, original) in &initial.products {
            let (_, index) = models.products.iter().find(|(k, _)| k == kind).unwrap();
            let expected = if *kind == Product::Vehicle {
                &expected
            } else {
                &initial.meshes[*original]
            };
            assert!(models.meshes[*index].vertices == expected.vertices);
        }
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_initial_models() -> Result<()> {
        let wd = std::path::PathBuf::from(std::env::var("MOON_WD")?);
        let data = crate::Archive::open(&wd)?;
        let params = data.parameters()?;
        for (name, expected) in [
            ("!TutorialED", 8),
            ("!TutorialLC", 15),
            ("!ds_edmission1", 130),
            ("!ds_edmission2", 143),
            ("!ds_edmission3", 261),
            ("!ds_edmission4", 368),
            ("!ds_edmission5", 376),
            ("!ds_edmission6", 417),
            ("!ds_edmission7", 131),
            ("!ds_lcmission1", 92),
            ("!ds_lcmission2", 251),
            ("!ds_lcmission3", 180),
            ("!ds_lcmission4", 216),
            ("!ds_lcmission5", 169),
            ("!ds_lcmission6", 359),
            ("!ds_lcmission7", 256),
            ("!ds_lcmission8", 153),
            ("!ds_lcmission9", 564),
            ("!ds_lcmission10", 782),
            ("!ds_ucsmission1", 65),
            ("!ds_ucsmission2", 31),
            ("!ds_ucsmission3", 144),
            ("!ds_ucsmission5", 164),
            ("!ds_ucsmission6", 452),
            ("!ds_ucsmission7", 554),
            ("!ds_ucsmission8", 471),
            ("!ds_ucsmission9", 362),
            ("!ds_ucsmission10", 1044),
        ] {
            let (mission, land) = data.mission(name)?;
            let game = match name {
                "!TutorialLC" => Session::tutorial_lc(land, &mission, &params, &data, 2510)?,
                "!TutorialED" => {
                    Deployment::read(land, &mission, &params, 2510)?.start_ed_tutorial(&params)?
                }
                "!ds_edmission3" => {
                    Session::ed3_with_roster(land, &mission, &params, &data, 2510)?.0
                }
                "!ds_edmission2" => Session::ed2(land, &mission, &params, &data, 2510)?,
                "!ds_edmission4" => Session::ed4(land, &mission, &params, &data, 2510)?,
                "!ds_edmission6" => Session::ed6(land, &mission, &params, &data, 2510)?,
                "!ds_edmission7" => Session::ed7(land, &mission, &params, &data, 2510)?,
                "!ds_edmission5" => Session::ed5(land, &mission, &params, &data, 2510)?,
                "!ds_lcmission7" => Session::lc7(land, &mission, &params, &data, 2510)?,
                "!ds_lcmission8" => Session::lc8(land, &mission, &params, &data, 2510)?,
                "!ds_lcmission9" => Session::lc9(land, &mission, &params, &data, 2510)?,
                "!ds_lcmission10" => Session::lc10(land, &mission, &params, &data, 2510)?,
                "!ds_lcmission6" => {
                    Session::lc6_with_roster(land, &mission, &params, &data, 2510)?.0
                }
                "!ds_lcmission5" => {
                    Session::lc5_with_roster(land, &mission, &params, &data, 2510)?.0
                }
                "!ds_lcmission4" => {
                    Session::lc4_with_roster(land, &mission, &params, &data, 2510)?.0
                }
                "!ds_lcmission3" => {
                    Session::lc3_with_roster(land, &mission, &params, &data, 2510)?.0
                }
                "!ds_lcmission2" => {
                    Session::lc2_with_roster(land, &mission, &params, &data, 2510)?.0
                }
                "!ds_lcmission1" => Session::lc(land, &mission, &params, &data, 2510)?,
                "!ds_edmission1" => Session::ed1(land, &mission, &params, &data, 2510)?,
                "!ds_ucsmission1" => Deployment::ucs(land, &mission, &params, 2510)?,
                "!ds_ucsmission3" => Session::ucs_conquest(land, &mission, &params, &data, 2510)?,
                "!ds_ucsmission5" => Session::ucs5(land, &mission, &params, &data, 2510)?,
                "!ds_ucsmission7" => Session::ucs7(land, &mission, &params, &data, 2510)?,
                "!ds_ucsmission8" => Session::ucs8(land, &mission, &params, &data, 2510)?,
                "!ds_ucsmission9" => Session::ucs9(land, &mission, &params, &data, 2510)?,
                "!ds_ucsmission10" => Session::ucs10(land, &mission, &params, &data, 2510)?,
                "!ds_ucsmission6" => Session::ucs6(land, &mission, &params, &data, 2510)?,
                _ => Session::ucs_defense(
                    land,
                    &mission,
                    &params,
                    &data.script("ls_ucs_m02")?,
                    2510,
                )?,
            };
            let models = Models::load(&data, &game, &mission)?;
            let count = game.world().units().count();
            let known = game
                .world()
                .units()
                .filter(|u| models.resolve(u, game.world()).is_some())
                .count();
            if game.world().ed_campaign() {
                let w = game.world();
                let enabled = w.ed2() || w.ed5() || w.ed6() || w.ed8() || w.ed9() || w.ed10();
                let pads = models
                    .products
                    .iter()
                    .filter(|(kind, _)| *kind == Product::Structure(Building::LandingZone))
                    .count();
                assert_eq!(pads, usize::from(enabled), "{name}");
                let couriers = models
                    .products
                    .iter()
                    .filter(|(kind, _)| *kind == Product::Courier)
                    .count();
                assert_eq!(couriers, usize::from(w.ed7() || w.ed10()), "{name}");
                assert_eq!(
                    models.products.len() - pads - couriers,
                    if w.ed3() {
                        5
                    } else if w.ed4() {
                        9
                    } else if w.ed5() || w.ed7() {
                        12
                    } else {
                        10
                    },
                    "{name}"
                );
            }
            if game.world().lc() {
                assert_eq!(
                    models.products.len(),
                    if game.world().lc10() {
                        16
                    } else if game.world().lc9() {
                        11
                    } else if game.world().lc8() {
                        15
                    } else if game.world().tutorial_lc() {
                        7
                    } else if game.world().lc7() {
                        10
                    } else if game.world().lc6() {
                        7
                    } else if game.world().lc4() || game.world().lc5() {
                        9
                    } else if game.world().lc3() {
                        0
                    } else if game.world().lc2() {
                        1
                    } else {
                        6
                    },
                    "{name}"
                );
            }
            if game.objective().is_conquest() {
                assert_eq!(ucs_product(&params, game.world())?, ("UCSUHL3", "UCSWBMR3"));
                assert!(models.meshes.len() < count / 2);
                assert_eq!(game.world().units().filter(|u| u.is_dormant()).count(), 3);
                assert_eq!(models.products.len(), 5);
            }
            if game.world().conquest() {
                let pads = models
                    .products
                    .iter()
                    .filter(|(kind, _)| *kind == Product::Structure(Building::LandingZone))
                    .count();
                let allowed =
                    game.objective().is_conquest() || game.world().siege() || game.world().ucs6();
                assert_eq!(pads, usize::from(allowed), "{name}");
            }
            if game.world().ucs5() {
                assert_eq!(models.products.len(), 8);
            }
            if game.world().ucs7() {
                assert_eq!(models.products.len(), 13);
                let mesh = |kind| models.products.iter().find(|p| p.0 == kind).unwrap().1;
                assert_ne!(mesh(Product::UcsShip), mesh(Product::Ucs7(6)));
                assert_ne!(
                    mesh(Product::Structure(Building::Harbor)),
                    mesh(Product::Structure(Building::Factory))
                );
            }
            if game.world().ucs6() {
                assert_eq!(models.products.len(), 9);
                let trucks: Vec<_> = models
                    .products
                    .iter()
                    .filter_map(|(kind, mesh)| matches!(kind, Product::Ucs6(0, _)).then_some(mesh))
                    .collect();
                assert_eq!(trucks.len(), 2);
                assert_ne!(trucks[0], trucks[1]);
            }
            assert_eq!(count, expected, "{name}");
            assert_eq!(known, count, "{name}");
            assert!(models.meshes.len() > 1);
            if game.objective().is_defense() {
                assert_eq!(models.products.len(), 4);
                assert!(
                    models
                        .products
                        .iter()
                        .any(|(kind, _)| *kind == Product::Vehicle)
                );
            }
        }
        Ok(())
    }

    #[test]
    fn missing_initial_art_does_not_fall_through_to_production() {
        use moon2510::{
            land::Land,
            world::{Pos, World},
        };
        let mut w = World::new(Land::flat(16, 16).unwrap(), 0);
        let ids = (0..6)
            .map(|x| {
                w.spawn(if x == 5 { Player(0) } else { Player(1) }, Pos { x, y: 1 })
                    .unwrap()
            })
            .collect::<Vec<_>>();
        let mut reads = 0;
        let models = Models::catalog(
            vec![
                (ids[0], Player(1), design("same", None)),
                (ids[1], Player(1), design("same", None)),
                (ids[2], Player(1), design("missing", None)),
                (ids[3], Player(0), design("wrong side", None)),
            ],
            vec![(Product::Vehicle, design("built", None))],
            |model, _| {
                reads += 1;
                if model.hull == "missing" {
                    return Err("missing artwork".into());
                }
                Ok(Model {
                    vertices: Vec::new(),
                    bounds: [0.; 4],
                    muzzles: Vec::new(),
                    damage: Default::default(),
                    batches: Vec::new(),
                })
            },
            |_, _| None,
        );
        assert_eq!(reads, 4);
        let index = |i: usize| models.index(w.unit(ids[i]).unwrap());
        assert_eq!(index(0), Some(0));
        assert_eq!(index(1), index(0));
        assert_eq!(index(2), None);
        assert_eq!(index(3), None);
        assert_eq!(index(4), Some(2));
        assert_eq!(index(5), None);
    }
}
