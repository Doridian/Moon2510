//! The boundary between turn delivery and the game. A checkpoint contains
//! only committed inputs. Peers re-send any uncommitted inputs after resume.
use crate::land::Land;
use crate::objective::Objective;
use crate::turns::{MachineId, OrderNo, Replica, Turn, TurnNo};
use crate::world::{Command, Player, Pos, UnitId, World};
use std::io::{self, ErrorKind};

pub const TICKS_PER_TURN: usize = 5;
pub const RULES: u32 = 156;
const SAVE: &[u8; 4] = b"M25S";
const SAVE_VERSION: u16 = 3;

pub(crate) fn invalid(reason: impl Into<String>) -> io::Error {
    io::Error::new(ErrorKind::InvalidData, reason.into())
}

// FNV-1a over explicit bytes. A desync diagnostic, never an authenticator.
pub fn checksum(bytes: &[u8]) -> u64 {
    bytes.iter().fold(0xcbf29ce484222325, |h, &b| {
        (h ^ u64::from(b)).wrapping_mul(0x100000001b3)
    })
}

/// Simulation rules and terrain identity recorded in a checkpoint.
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub struct SaveHeader {
    pub rules: u32,
    pub terrain: u64,
}

impl SaveHeader {
    /// Verify the checksum of the complete save and read the supported header
    /// layout. This reports other rules versions for diagnostics. It does not
    /// validate the map, turn state, objective or world. Use [`Session::restore`]
    /// to check that the save can be played.
    pub fn read(bytes: &[u8]) -> io::Result<Self> {
        Self::split(bytes, None).map(|(header, _)| header)
    }

    fn split(bytes: &[u8], expected_rules: Option<u32>) -> io::Result<(Self, &[u8])> {
        let (mut data, sum) = bytes
            .split_last_chunk::<8>()
            .ok_or_else(|| invalid("short save"))?;
        if checksum(data) != u64::from_le_bytes(*sum) {
            return Err(invalid("damaged save"));
        }
        if &take(&mut data)? != SAVE || u16::from_le_bytes(take(&mut data)?) != SAVE_VERSION {
            return Err(invalid("unsupported save format"));
        }
        let rules = u32::from_le_bytes(take(&mut data)?);
        if expected_rules.is_some_and(|expected| rules != expected) {
            return Err(invalid("incompatible simulation rules"));
        }
        let terrain = u64::from_le_bytes(take(&mut data)?);
        Ok((Self { rules, terrain }, data))
    }
}

/// The terrain is immutable. Hash it once when setting up a match.
pub fn terrain_id(land: &Land) -> u64 {
    let mut bytes = Vec::with_capacity(7 + 7 * land.points().len());
    for n in [land.width(), land.height(), land.border()] {
        bytes.extend(n.to_le_bytes());
    }
    bytes.push(u8::from(land.has_relief()) | u8::from(land.screens_fire()) << 1);
    for p in land.points() {
        bytes.extend(p.height.to_le_bytes());
        bytes.extend(p.water.to_le_bytes());
        bytes.extend([p.tunnel, p.terrain, p.resources]);
    }
    // Ground movement uses deck locations and traced weapons use deck
    // elevations. Model names and graphical orientation stay local.
    for b in land.bridges() {
        bytes.extend(b.x.to_le_bytes());
        bytes.extend(b.y.to_le_bytes());
        bytes.extend(b.height.to_le_bytes());
    }
    // These suffixes total at most three bytes, distinct from a six-byte
    // bridge record. Bind climate without including tile names or artwork.
    if land.is_lava() {
        bytes.push(1);
    }
    if let Some(climate) = land.climate() {
        bytes.extend([2, climate]);
    }
    checksum(&bytes)
}

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub struct Tick {
    pub number: u64,
    pub world: u64,
    pub orders: u64,
}

impl std::fmt::Display for Tick {
    fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        write!(
            f,
            "{} {:016x} {:016x}",
            self.number, self.world, self.orders
        )
    }
}

pub struct Session {
    // Recovery and replay can hold several sessions on the main thread.
    // Mission-specific world data must not grow every caller's stack frame.
    world: Box<World>,
    terrain: u64,
    replica: Replica<Command>,
    objective: Objective,
    // Optional presentation history. The last tick lives in world itself.
    frames: Option<Vec<(World, Objective)>>,
}

// Keep moving a session inexpensive even as new scenarios are added.
const _: () = assert!(std::mem::size_of::<Session>() <= 1024);

impl Session {
    pub fn new(world: World, machines: u8) -> io::Result<Self> {
        if world.unbound_script() {
            return Err(invalid("campaign deployment requires a scripted session"));
        }
        Self::opening(world, machines, machines)
    }

    fn opening(world: World, machines: u8, players: u8) -> io::Result<Self> {
        if world.tick() != 0
            || world.players().any(|p| p.0 >= players)
            || (world.builder_skirmish() || world.has_teams())
                && world.players().count() != usize::from(machines)
            || world.ed_campaign()
            || world.lc()
            || world.is_ucs()
            || world.tutorial_ed3()
            || world.tutorial_credits()
            || world.tutorial_ed1()
            || world.tutorial_ed2()
        {
            return Err(invalid("invalid initial tick or player"));
        }
        Ok(Self {
            terrain: terrain_id(world.land()),
            world: Box::new(world),
            replica: Replica::new(machines).map_err(invalid_queue)?,
            objective: Objective::None,
            frames: None,
        })
    }

    /// Start a tentative network turn from the committed frontier.
    /// The immutable map is shared. Transport history belongs to the peer.
    pub(crate) fn fork(&self) -> Self {
        Self {
            world: self.world.clone(),
            terrain: self.terrain,
            objective: self.objective,
            frames: self
                .frames
                .as_ref()
                .map(|_| Vec::with_capacity(TICKS_PER_TURN - 1)),
            replica: Replica::resume(self.next_turn(), self.next_sequences())
                .expect("validated replica cursors"),
        }
    }

    pub fn world(&self) -> &World {
        &self.world
    }

    pub fn with_ed_tutorial(mut self, slots: &[u8]) -> io::Result<Self> {
        if self.next_sequences().len() != 2
            || self.objective != Objective::None
            || self.world.has_teams()
            || self.world.tunnels_enabled()
        {
            return Err(invalid("the ED tutorial requires two slots"));
        }
        self.objective = Objective::tutorial_ed(slots, &self.world)?;
        self.world
            .set_tutorial_credits()
            .map_err(|e| invalid(e.to_string()))?;
        Ok(self)
    }

    pub fn with_ed_scout(self, slots: &[u8], enemy_start: Pos) -> io::Result<Self> {
        let mut game = self.with_ed_tutorial(slots)?;
        game.world
            .start_exploration(false)
            .map_err(|e| invalid(e.to_string()))?;
        game.objective = Objective::ed_scout(slots, &game.world, enemy_start)?;
        Ok(game)
    }

    /// Reserve one shipment for a player-built landing zone. The
    /// campaign journal validates the route and debits the home account.
    pub fn with_pad_cargo(self, credits: u32) -> io::Result<Self> {
        self.with_pad_manifest(credits, 0)
    }

    /// ED shipments may also load the first one or two home carriers.
    /// The last carrier loaded leaves the transport first.
    pub fn with_pad_manifest(mut self, credits: u32, carriers: u8) -> io::Result<Self> {
        if self.objective == Objective::None || !self.world.load_pad_manifest(credits, carriers) {
            return Err(invalid(
                "reserve one nonempty load at launch for an enabled pad (up to 5000 credits and 2 ED carriers)",
            ));
        }
        Ok(self)
    }

    /// Reserve cash for the preplaced UCS7 landing zone. The campaign
    /// journal validates the route and debits the home balance.
    pub fn with_ucs7_cargo(mut self, credits: u32) -> io::Result<Self> {
        if !matches!(self.objective, Objective::Ucs7(_)) || !self.world.load_ucs7_cargo(credits) {
            return Err(invalid("load 1..=5000 credits once at UCS7 launch"));
        }
        Ok(self)
    }

    /// Reserve one home shipment at launch. The campaign journal owns the
    /// matching home debit. The session owns delivery to the ED4 wallet.
    pub fn with_ed4_cargo(self, credits: u32) -> io::Result<Self> {
        self.with_ed4_manifest(credits, 0)
    }

    /// Include the first zero, one or two home carriers in loading order.
    pub fn with_ed4_manifest(mut self, credits: u32, carriers: u8) -> io::Result<Self> {
        if !self.objective.is_ed4() || !self.world.load_ed4_manifest(credits, carriers) {
            return Err(invalid(
                "load one nonempty shipment at ED4 launch (up to 5000 credits and 2 carriers)",
            ));
        }
        Ok(self)
    }

    /// Choose the human factory product once at launch. The committed
    /// session contains its complete profile, independent of later research.
    pub fn with_factory_design(
        mut self,
        params: &crate::parameters::Parameters,
        queue: &crate::research::Queue,
        ids: [u32; 2],
    ) -> io::Result<Self> {
        if self.world.builder_skirmish()
            || Some(queue.race()) != self.world.factory_race()
            || queue.mode() != crate::research::Mode::Campaign
        {
            return Err(invalid("expected campaign research for this faction"));
        }
        if !self.world.matches_default_factory_design(params)? {
            return Err(invalid("expected the original factory recipe"));
        }
        let design = params.ground_design_by_id(queue, ids)?;
        if self.world.ed7() || self.world.ed10() {
            self.world
                .set_supply_product(params.ground_supply(&design)?)?;
        }
        self.world
            .select_factory_design(design.ids, design.product, design.can_attack_air())?;
        Ok(self)
    }

    /// Choose one opening ED ground product for all players in an installed
    /// builder skirmish. Each factory uses the same price and build time.
    pub fn with_builder_design(
        self,
        params: &crate::parameters::Parameters,
        ids: [u32; 2],
    ) -> io::Result<Self> {
        self.with_builder_design_slots(params, ids, 0)
    }

    /// Start every side of an installed builder match with this balance, one
    /// of world::BUILDER_FUNDS.
    pub fn with_builder_funds(mut self, credits: u32) -> io::Result<Self> {
        if self.objective != Objective::None {
            return Err(invalid("expected a builder skirmish"));
        }
        self.world
            .set_builder_funds(credits)
            .map_err(|_| invalid("starting credits need a new installed builder skirmish"))?;
        Ok(self)
    }

    /// Assign an opening ED vehicle to the indicated player slots. A zero
    /// mask selects every player. Other slots keep the installed default.
    pub fn with_builder_design_slots(
        mut self,
        params: &crate::parameters::Parameters,
        ids: [u32; 2],
        slots: u16,
    ) -> io::Result<Self> {
        if self.objective != Objective::None {
            return Err(invalid("expected a builder skirmish"));
        }
        self.world.select_builder_design(params, ids, slots)?;
        Ok(self)
    }

    #[cfg(test)]
    pub(crate) fn with_test_factory(
        mut self,
        ids: [u32; 2],
        product: crate::world::Product,
        dual: bool,
    ) -> Self {
        self.world
            .select_factory_design(ids, product, dual)
            .unwrap();
        self
    }

    /// Assign fixed skirmish teams in player slot order. Machine slots
    /// remain independent for commands, credits and recovery.
    pub fn with_teams(mut self, teams: &[u8]) -> io::Result<Self> {
        if self.objective != Objective::None || teams.len() != self.next_sequences().len() {
            return Err(invalid("expected one team per skirmish slot"));
        }
        self.world
            .set_teams(teams)
            .map_err(|e| invalid(e.to_string()))?;
        Ok(self)
    }

    pub fn with_fog(mut self) -> io::Result<Self> {
        self.world
            .enable_fog()
            .map_err(|e| invalid(e.to_string()))?;
        Ok(self)
    }

    pub fn with_ucs(mut self, tracked: UnitId, first: Pos, exit: Pos) -> io::Result<Self> {
        if self.next_sequences().len() != 2
            || self.objective != Objective::None
            || self.world.has_teams()
        {
            return Err(invalid(
                "UCS mission 1 requires a new two-player deployment",
            ));
        }
        self.objective = Objective::ucs(&self.world, tracked, first, exit)?;
        self.world.set_ucs().map_err(|e| invalid(e.to_string()))?;
        Ok(self)
    }

    pub(crate) fn start_scout(
        world: World,
        tracked: UnitId,
        first: Pos,
        tunnel: Pos,
        exit: Pos,
    ) -> io::Result<Self> {
        let mut game = Self::opening(world, 2, 2)?;
        game.objective = Objective::ucs_with_tunnels(&game.world, tracked, first, tunnel, exit)?;
        game.world.set_ucs().map_err(|e| invalid(e.to_string()))?;
        Ok(game)
    }

    pub(crate) fn start_lc9(
        world: World,
        kit: crate::world::Golan,
        defender: crate::world::Product,
    ) -> io::Result<Self> {
        let mut game = Self::opening(world, 2, 2)?;
        game.world
            .set_lc9(kit, defender)
            .map_err(|e| invalid(e.to_string()))?;
        game.objective = Objective::Lc9(crate::objective::Lc9::new(&game.world)?);
        Ok(game)
    }
    pub(crate) fn start_lc10(
        world: World,
        kit: crate::world::Relief,
        defender: crate::world::Product,
    ) -> io::Result<Self> {
        let mut game = Self::opening(world, 2, 2)?;
        game.world
            .set_lc10(kit, defender)
            .map_err(|e| invalid(e.to_string()))?;
        game.objective = Objective::Lc10(crate::objective::Lc10::new(&game.world)?);
        Ok(game)
    }
    pub(crate) fn start_lc8(
        world: World,
        points: [Pos; 12],
        profiles: [crate::world::Combat; 14],
        defender: crate::world::Product,
    ) -> io::Result<Self> {
        let mut game = Self::opening(world, 2, 2)?;
        game.world
            .set_lc8(points, profiles, defender)
            .map_err(|e| invalid(e.to_string()))?;
        game.objective = Objective::Lc8(crate::objective::Lc8::new(&game.world)?);
        Ok(game)
    }

    pub(crate) fn start_tutorial_lc(
        world: World,
        starts: [Pos; 2],
        spare: crate::world::Combat,
        plans: [crate::world::OrbitPlan; 6],
        product: crate::world::Product,
    ) -> io::Result<Self> {
        let mut game = Self::opening(world, 2, 2)?;
        game.world
            .set_lc_tutorial(starts, spare, plans, product)
            .map_err(|e| invalid(e.to_string()))?;
        game.objective = Objective::TutorialLc(crate::objective::TutorialLc::default());
        Ok(game)
    }
    pub(crate) fn start_lc7(
        world: World,
        points: [Pos; 12],
        profiles: [crate::world::Combat; 3],
        plans: [crate::world::OrbitPlan; 6],
        defender: crate::world::Product,
    ) -> io::Result<Self> {
        // Two command streams. The research facilities remain neutral.
        let mut game = Self::opening(world, 2, 3)?;
        game.world
            .set_lc7(points, profiles, plans, defender)
            .map_err(|e| invalid(e.to_string()))?;
        game.objective = Objective::Lc7(crate::objective::Lc7::new(&game.world)?);
        Ok(game)
    }

    pub(crate) fn start_lc6(
        world: World,
        points: [Pos; 8],
        profiles: [crate::world::Combat; 7],
        target: UnitId,
        hq: UnitId,
    ) -> io::Result<Self> {
        // The radar vehicle starts under script control. Its original side
        // never has a command stream, even after the handover to LC.
        let mut game = Self::opening(world, 2, 3)?;
        game.world
            .set_lc6(points, profiles, target, hq)
            .map_err(|e| invalid(e.to_string()))?;
        game.objective = Objective::Lc6(crate::objective::Lc6::new(&game.world)?);
        Ok(game)
    }

    pub(crate) fn start_lc5(
        world: World,
        points: [Pos; 12],
        profiles: [crate::world::Combat; 9],
    ) -> io::Result<Self> {
        // The colony belongs to the script. Only UCS and LC have command streams.
        let mut game = Self::opening(world, 2, 3)?;
        game.world
            .set_lc5(points, profiles)
            .map_err(|e| invalid(e.to_string()))?;
        game.objective = Objective::Lc5(crate::objective::Lc5::new(&game.world)?);
        Ok(game)
    }

    pub(crate) fn start_lc4(
        world: World,
        points: [Pos; 14],
        profiles: [crate::world::Combat; 8],
    ) -> io::Result<Self> {
        // The ED opening force belongs to the script. Only UCS and LC
        // have command streams, including while the ED still exists.
        let mut game = Self::opening(world, 2, 3)?;
        game.world
            .set_lc4(points, profiles)
            .map_err(|e| invalid(e.to_string()))?;
        game.objective = Objective::Lc4(crate::objective::Lc4::new(&game.world)?);
        Ok(game)
    }

    pub(crate) fn start_lc3(
        world: World,
        anchors: [Pos; 16],
        reveals: [Pos; 4],
    ) -> io::Result<Self> {
        let mut game = Self::opening(world, 2, 2)?;
        game.world.set_lc3().map_err(|e| invalid(e.to_string()))?;
        game.objective = Objective::Lc3(crate::objective::Lc3::new(&game.world, anchors, reveals)?);
        Ok(game)
    }

    pub(crate) fn start_lc2(
        world: World,
        defender: crate::world::Product,
        points: [Pos; 2],
    ) -> io::Result<Self> {
        let mut game = Self::opening(world, 2, 2)?;
        game.world
            .set_lc(defender, None)
            .map_err(|e| invalid(e.to_string()))?;
        game.objective = Objective::Lc2(crate::objective::Lc2::new(&game.world, points)?);
        Ok(game)
    }

    pub(crate) fn start_lc(
        world: World,
        defender: crate::world::Product,
        profiles: [crate::world::Combat; 6],
        points: [Pos; 5],
    ) -> io::Result<Self> {
        let mut game = Self::opening(world, 2, 2)?;
        game.world
            .set_lc(defender, Some(profiles))
            .map_err(|e| invalid(e.to_string()))?;
        game.objective = Objective::Lc(crate::objective::Lc::new(&game.world, points)?);
        Ok(game)
    }

    pub(crate) fn start_ed3(
        world: World,
        kit: crate::world::Ed3Kit,
        points: [Pos; 12],
    ) -> io::Result<Self> {
        let mut game = Self::opening(world, 2, 2)?;
        game.world
            .set_ed3(kit)
            .map_err(|e| invalid(e.to_string()))?;
        game.objective = Objective::Ed3(crate::objective::Ed3::new(&game.world, points)?);
        Ok(game)
    }

    pub(crate) fn start_ed7(
        world: World,
        recipe: crate::world::Recipe,
        points: [Pos; 22],
        profiles: [crate::world::Combat; 5],
        aa: crate::world::Weapon,
        carriers: [UnitId; 6],
        support: [UnitId; 3],
    ) -> io::Result<Self> {
        let mut game = Self::opening(world, 3, 3)?;
        game.world
            .set_ed7(recipe, points, profiles, aa, carriers, support)
            .map_err(|e| invalid(e.to_string()))?;
        game.objective = Objective::Ed7(crate::objective::Ed7::new(&game.world)?);
        Ok(game)
    }

    pub(crate) fn start_salvage(w: World) -> io::Result<Self> {
        let mut game = Self::opening(w, 3, 3)?;
        game.world
            .set_salvage()
            .map_err(|e| invalid(e.to_string()))?;
        game.objective = Objective::Salvage(Default::default());
        Ok(game)
    }

    pub fn tutorial_ed1(
        land: Land,
        mission: &crate::mission::Mission,
        params: &crate::parameters::Parameters,
        seed: u64,
    ) -> io::Result<Self> {
        use crate::{mission::Layer, world::Pos};
        let mut units = mission.units_by_kind(|name| params.kind(name));
        let Some((_, builder)) = units.next() else {
            return Err(invalid("expected ED constructor"));
        };
        if units.next().is_some() {
            return Err(invalid("unexpected ED company"));
        }
        if builder.player != 2
            || builder.entry != "EDUBU1"
            || builder.at.layer != Layer::Surface
            || builder.hp != 100
        {
            return Err(invalid("invalid ED constructor"));
        }
        let mut points = [Pos { x: 0, y: 0 }; 5];
        for (i, p) in points.iter_mut().enumerate() {
            let v = mission
                .point(i as u32)
                .filter(|p| p.layer == Layer::Surface)
                .ok_or_else(|| invalid("missing route point"))?;
            *p = Pos { x: v.x, y: v.y };
        }
        let profiles = [
            params.placed_combat(builder)?,
            params.combat("EDUUT", &["EDSUT".into()])?,
        ];
        Self::start_passage(
            land,
            seed,
            Pos {
                x: builder.at.x,
                y: builder.at.y,
            },
            points,
            profiles,
        )
    }
    pub(crate) fn start_passage(
        land: Land,
        seed: u64,
        at: crate::world::Pos,
        points: [crate::world::Pos; 5],
        profiles: [crate::world::Combat; 2],
    ) -> io::Result<Self> {
        let mut w = World::new(land, seed);
        w.spawn_profile(Player(1), at, profiles[0], 100)
            .map_err(|e| invalid(e.to_string()))?;
        let mut game = Self::opening(w, 2, 2)?;
        game.world
            .set_passage(points, profiles)
            .map_err(|e| invalid(e.to_string()))?;
        game.objective = Objective::Passage(Default::default());
        Ok(game)
    }

    pub(crate) fn start_ed9(
        world: World,
        recipe: crate::world::Recipe,
        points: [Pos; 22],
        profiles: [crate::world::Combat; 6],
    ) -> io::Result<Self> {
        let mut game = Self::opening(world, 3, 3)?;
        game.world
            .set_ed9(recipe, points, profiles)
            .map_err(|e| invalid(e.to_string()))?;
        game.objective = Objective::Ed9(crate::objective::Ed9::new(&game.world)?);
        Ok(game)
    }

    pub(crate) fn start_ed10(
        world: World,
        recipe: crate::world::Recipe,
        points: [Pos; 20],
        profiles: [crate::world::Combat; 3],
        aa: crate::world::Weapon,
        battery: crate::world::Weapon,
    ) -> io::Result<Self> {
        let mut game = Self::opening(world, 2, 2)?;
        game.world
            .set_ed10(recipe, points, profiles, aa, battery)
            .map_err(|e| invalid(e.to_string()))?;
        game.objective = Objective::Ed10(crate::objective::Ed10::new(&game.world)?);
        Ok(game)
    }

    pub(crate) fn start_ed8(
        world: World,
        recipe: crate::world::Recipe,
        points: [Pos; 19],
        profiles: [crate::world::Combat; 2],
        aa: crate::world::Weapon,
    ) -> io::Result<Self> {
        let mut game = Self::opening(world, 3, 3)?;
        game.world
            .set_ed8(recipe, points, profiles, aa)
            .map_err(|e| invalid(e.to_string()))?;
        game.objective = Objective::Ed8(crate::objective::Ed8::new(&game.world)?);
        Ok(game)
    }

    pub(crate) fn start_ed6(
        world: World,
        recipe: crate::world::Recipe,
        points: [Pos; 18],
        profiles: [crate::world::Combat; 3],
        launcher: crate::world::Weapon,
        trucks: [UnitId; 3],
    ) -> io::Result<Self> {
        let mut game = Self::opening(world, 3, 3)?;
        game.world
            .set_ed6(recipe, points, profiles, launcher, trucks)
            .map_err(|e| invalid(e.to_string()))?;
        game.objective = Objective::Ed6(crate::objective::Ed6::new(&game.world)?);
        Ok(game)
    }

    pub(crate) fn start_ed5(
        world: World,
        recipe: crate::world::Recipe,
        profiles: [crate::world::Combat; 4],
        launcher: crate::world::Weapon,
        builder: crate::world::Combat,
        hq: [UnitId; 2],
        points: [Pos; 25],
    ) -> io::Result<Self> {
        let mut game = Self::opening(world, 3, 3)?;
        game.world
            .set_ed5(recipe, profiles, launcher, builder, hq)
            .map_err(|e| invalid(e.to_string()))?;
        game.objective = Objective::Ed5(crate::objective::Ed5::new(&game.world, points)?);
        Ok(game)
    }

    pub(crate) fn start_ed4(
        world: World,
        recipe: crate::world::Recipe,
        profiles: [crate::world::Combat; 2],
        builder: UnitId,
        points: [Pos; 10],
    ) -> io::Result<Self> {
        let mut game = Self::opening(world, 2, 2)?;
        game.world
            .set_ed4(recipe, profiles, builder)
            .map_err(|e| invalid(e.to_string()))?;
        game.objective = Objective::Ed4(crate::objective::Ed4::new(&game.world, points)?);
        Ok(game)
    }

    pub(crate) fn start_ed2(
        world: World,
        recipe: crate::world::Recipe,
        profiles: [crate::world::Combat; 3],
        points: [Pos; 9],
        builder: UnitId,
    ) -> io::Result<Self> {
        let mut game = Self::opening(world, 2, 2)?;
        game.world
            .set_ed2(recipe, profiles, builder)
            .map_err(|e| invalid(e.to_string()))?;
        game.objective = Objective::Ed2(crate::objective::Ed2::new(&game.world, points)?);
        Ok(game)
    }

    pub(crate) fn start_ed1(
        world: World,
        recipe: crate::world::Recipe,
        profiles: [crate::world::Combat; 3],
        points: [Pos; 4],
    ) -> io::Result<Self> {
        let mut game = Self::opening(world, 2, 2)?;
        game.world
            .set_ed1(recipe, profiles)
            .map_err(|e| invalid(e.to_string()))?;
        game.objective = Objective::Ed1(crate::objective::Ed1::new(&game.world, points)?);
        Ok(game)
    }

    pub(crate) fn start_ucs10(
        world: World,
        kit: crate::world::ConquestKit,
        profiles: [crate::world::Combat; 4],
        points: [Pos; 5],
        launcher: crate::world::Weapon,
    ) -> io::Result<Self> {
        let mut game = Self::opening(world, 4, 4)?;
        game.world
            .set_ucs10(kit, profiles, points, launcher)
            .map_err(|e| invalid(e.to_string()))?;
        game.objective = Objective::Ucs10(crate::objective::Ucs10::new(&game.world)?);
        Ok(game)
    }

    pub(crate) fn start_tutorial_ucs(
        world: World,
        builder: crate::world::UnitId,
        recipe: crate::world::Recipe,
        home: crate::world::Pos,
        target: crate::world::Pos,
    ) -> io::Result<Self> {
        let mut game = Self::opening(world, 2, 2)?;
        game.world
            .set_tutorial_ucs(builder, recipe, home, target)
            .map_err(|e| invalid(e.to_string()))?;
        game.objective = Objective::TutorialUcs(crate::objective::TutorialUcs::new());
        Ok(game)
    }

    pub(crate) fn start_tutorial_ed3(
        world: World,
        plan: crate::world::Plan,
        drop: crate::world::Pos,
    ) -> io::Result<Self> {
        let mut game = Self::opening(world, 2, 2)?;
        game.world
            .set_tutorial_ed3(plan, drop)
            .map_err(|e| invalid(e.to_string()))?;
        game.objective = Objective::TutorialEd3(crate::objective::TutorialEd3::default());
        Ok(game)
    }

    pub(crate) fn start_ucs9(
        world: World,
        kit: crate::world::ConquestKit,
        profiles: [crate::world::Combat; 4],
        points: [Pos; 5],
        launcher: crate::world::Weapon,
    ) -> io::Result<Self> {
        let mut game = Self::opening(world, 3, 3)?;
        game.world
            .set_ucs9(kit, profiles, points, launcher)
            .map_err(|e| invalid(e.to_string()))?;
        game.objective = Objective::Ucs9(crate::objective::Ucs9::new(&game.world)?);
        Ok(game)
    }

    pub(crate) fn start_ucs8(
        world: World,
        kit: crate::world::ConquestKit,
        profiles: [crate::world::Combat; 7],
        points: [Pos; 20],
        launcher: crate::world::Weapon,
    ) -> io::Result<Self> {
        let mut game = Self::opening(world, 3, 3)?;
        game.world
            .set_ucs8(kit, profiles, points, launcher)
            .map_err(|e| invalid(e.to_string()))?;
        game.objective = Objective::Ucs8(crate::objective::Ucs8::new(&game.world)?);
        Ok(game)
    }

    pub(crate) fn start_ucs7(
        world: World,
        kit: crate::world::ConquestKit,
        bomber: crate::world::Product,
        harbor: (crate::world::Plan, crate::world::Product),
        profiles: [crate::world::Combat; 7],
        points: [Pos; 8],
        starts: [Pos; 3],
    ) -> io::Result<Self> {
        let mut game = Self::opening(world, 3, 3)?;
        game.world
            .set_ucs7(kit, bomber, harbor, profiles, points, starts)
            .map_err(|e| invalid(e.to_string()))?;
        game.objective = Objective::Ucs7(crate::objective::Ucs7::new(&game.world)?);
        Ok(game)
    }

    pub(crate) fn start_ucs6(
        world: World,
        kit: crate::world::ConquestKit,
        profiles: [crate::world::Combat; 4],
        points: [Pos; 50],
        builder: Pos,
    ) -> io::Result<Self> {
        let mut game = Self::opening(world, 3, 3)?;
        game.world
            .set_ucs6(kit, profiles, points, builder)
            .map_err(|e| invalid(e.to_string()))?;
        game.objective = Objective::Ucs6(crate::objective::Ucs6::new(&game.world)?);
        Ok(game)
    }

    pub(crate) fn start_ucs5(
        world: World,
        kit: crate::world::ConquestKit,
        profiles: [crate::world::Combat; 4],
        points: [Pos; 20],
    ) -> io::Result<Self> {
        let mut game = Self::opening(world, 3, 3)?;
        game.world
            .set_ucs5(kit, profiles, points[0], points[2], points[4])
            .map_err(|e| invalid(e.to_string()))?;
        game.objective = Objective::Ucs5(crate::objective::Ucs5::new(&game.world, points)?);
        Ok(game)
    }

    pub(crate) fn start_siege(
        world: World,
        kit: crate::world::ConquestKit,
        escorts: [crate::world::Combat; 2],
        launcher: crate::world::Weapon,
        builder: Pos,
        points: [Pos; 6],
    ) -> io::Result<Self> {
        let mut game = Self::opening(world, 2, 2)?;
        game.world
            .set_siege(kit, escorts, launcher, builder)
            .map_err(|e| invalid(format!("UCS4: {e}")))?;
        game.objective = Objective::Siege(crate::objective::Siege::new(&game.world, points)?);
        Ok(game)
    }

    pub(crate) fn start_conquest(
        world: World,
        kit: crate::world::ConquestKit,
        profiles: [crate::world::Combat; 3],
        [start, base, entry, contact]: [Pos; 4],
        dormant: [UnitId; 3],
    ) -> io::Result<Self> {
        let mut game = Self::opening(world, 2, 2)?;
        game.world
            .set_conquest(kit, profiles)
            .map_err(|e| invalid(e.to_string()))?;
        game.objective = Objective::Conquest(crate::objective::Conquest::new(
            &game.world,
            start,
            base,
            entry,
            contact,
            dormant,
        )?);
        Ok(game)
    }

    pub(crate) fn start_defense(
        world: World,
        tracked: UnitId,
        entry: Pos,
        target: Pos,
        profiles: [crate::world::Combat; 3],
        defender: crate::world::Product,
    ) -> io::Result<Self> {
        let mut game = Self::opening(world, 2, 2)?;
        let defense = crate::objective::Defense::new(&game.world, tracked, entry, target)?;
        game.world
            .set_defense(profiles, defender)
            .map_err(|e| invalid(e.to_string()))?;
        game.objective = Objective::Defense(defense);
        Ok(game)
    }

    pub(crate) fn setup_quake(
        &mut self,
        entry: Pos,
        target: Pos,
        profiles: [crate::world::Combat; 2],
    ) -> io::Result<()> {
        self.world
            .setup_quake(entry, target, profiles)
            .map_err(|e| invalid(format!("UCS2 quake: {e}")))
    }

    pub(crate) fn initial_move(&mut self, player: Player, unit: UnitId, to: Pos) -> io::Result<()> {
        self.world
            .issue(player, Command::Move { unit, to })
            .map_err(|e| invalid(e.to_string()))
    }

    pub fn objective(&self) -> Objective {
        self.objective
    }

    pub fn finished(&self) -> bool {
        self.objective.finished(&self.world)
    }

    pub fn objective_text(&self) -> Option<String> {
        self.objective.description()
    }

    /// Request the intermediate ticks of subsequent turns for presentation.
    pub fn capture_frames(&mut self) {
        self.frames
            .get_or_insert_with(|| Vec::with_capacity(TICKS_PER_TURN - 1));
    }

    /// Return the visible tick, falling back to the committed world at rest.
    pub fn frame(&self, index: usize) -> &World {
        self.presentation(index).0
    }

    fn presentation(&self, index: usize) -> (&World, Objective) {
        self.frames
            .as_ref()
            .and_then(|f| f.get(index))
            .map_or((&self.world, self.objective), |(w, o)| (w, *o))
    }

    pub fn frame_objective_text(&self, index: usize) -> Option<String> {
        self.presentation(index).1.description()
    }

    pub fn frame_destination(&self, index: usize) -> Option<(UnitId, Pos)> {
        self.presentation(index).1.destination()
    }

    pub fn frame_scout_target(&self, index: usize) -> Option<Pos> {
        let (w, obj) = self.presentation(index);
        if let Objective::TutorialUcs(t) = obj
            && matches!(t.active(), Some(8 | 9))
        {
            return w.tutorial_ucs_target();
        }
        obj.scout_target()
    }

    pub fn frame_complete(&self, index: usize) -> bool {
        self.presentation(index).1.complete()
    }

    pub fn frame_objective(&self, index: usize) -> Objective {
        self.presentation(index).1
    }

    pub fn frame_finished(&self, index: usize) -> bool {
        let (world, objective) = self.presentation(index);
        objective.finished(world)
    }

    pub fn next_turn(&self) -> TurnNo {
        self.replica.next_turn()
    }

    pub fn next_sequences(&self) -> &[OrderNo] {
        self.replica.next_sequences()
    }

    /// The caller buffers late packets. Enter here once for each committed
    /// turn. Player identity comes from the machine that submitted the order.
    pub fn advance(&mut self, turn: Turn<Command>) -> io::Result<[Tick; TICKS_PER_TURN]> {
        if self.objective != Objective::None && self.finished() {
            return Err(invalid("mission has ended"));
        }
        if turn.number != self.next_turn() {
            return Err(invalid(format!(
                "expected turn {}, got {}",
                self.next_turn().0,
                turn.number.0
            )));
        }
        self.replica.receive(turn).map_err(invalid_queue)?;
        let turn = self
            .replica
            .pop()
            .map_err(invalid_queue)?
            .ok_or_else(|| invalid("missing committed turn"))?;
        // Include the commands themselves. Two different stale orders can
        // consume the same sequence and leave the same world behind.
        let mut report = self.header();
        report.extend(crate::wire::encode(&turn)?);
        for order in turn.orders {
            let MachineId(id) = order.key.machine;
            // A unit can die between command submission and execution.
            // All peers consume the sequence even when the action is a no-op.
            if !matches!(self.objective,Objective::Ucs5(m) if !m.controls())
                && !matches!(self.objective, Objective::Ucs6(m) if !m.may_order(Player(id)))
                && !matches!(self.objective, Objective::Ucs7(m) if !m.may_order(Player(id)))
                && !matches!(self.objective, Objective::Ucs8(m) if !m.may_order(Player(id)))
                && !matches!(self.objective, Objective::Ucs9(m) if !m.may_order(Player(id)))
                && !matches!(self.objective, Objective::Ucs10(m) if !m.may_order(Player(id)))
                && !matches!(self.objective, Objective::Ed5(m) if !m.may_order(Player(id)))
                && !matches!(self.objective,Objective::Ed9(m) if !m.may_order(Player(id)))
                && !matches!(self.objective,Objective::Ed10(m) if !m.may_order(Player(id)))
                && !matches!(self.objective, Objective::Ed8(m) if !m.may_order(Player(id)))
                && !matches!(self.objective, Objective::Ed6(m) if !m.may_order(Player(id)))
                && !matches!(self.objective, Objective::Ed7(m) if !m.may_order(Player(id)))
                && !matches!(self.objective, Objective::Lc4(m) if !m.may_order(Player(id)))
                && !matches!(self.objective, Objective::Lc5(m) if !m.may_order(Player(id)))
                && !matches!(self.objective, Objective::Lc6(m) if !m.may_order(Player(id)))
                && !matches!(self.objective, Objective::TutorialLc(m) if !m.may_order(Player(id)))
                && !matches!(self.objective, Objective::Lc7(m) if !m.may_order(Player(id)))
                && !matches!(self.objective, Objective::Lc8(m) if !m.may_order(Player(id)))
                && !matches!(self.objective, Objective::Lc9(m) if !m.may_order(Player(id)))
                && !matches!(self.objective, Objective::Lc10(m) if !m.may_order(Player(id)))
            {
                let _ = self.world.issue(Player(id), order.command);
            }
        }
        let orders = checksum(&report);
        let mut ticks = [Tick {
            number: 0,
            world: 0,
            orders,
        }; TICKS_PER_TURN];
        if let Some(frames) = &mut self.frames {
            frames.clear();
        }
        for (i, tick) in ticks.iter_mut().enumerate() {
            self.objective.step(&self.world);
            let lost = self.objective.before_battle(&mut self.world);
            let before = self.objective.reinforce(&mut self.world);
            if (self.world.tutorial_ed2()
                || self.world.tutorial_ed1()
                || self.objective.is_ucs()
                || self.world.ed_campaign()
                || self.world.lc())
                && self.finished()
            {
                self.world.advance_clock()
            } else {
                self.world.step()
            }
            .map_err(|e| invalid(e.to_string()))?;
            self.objective.after_step(&self.world);
            self.objective.after_battle(&self.world, lost);
            self.objective.casualties(&self.world, before);
            tick.number = self.world.tick();
            let mut state = self.world.snapshot();
            if self.objective != Objective::None {
                state.extend(self.objective.encode());
            }
            tick.world = checksum(&state);
            if i + 1 < TICKS_PER_TURN
                && let Some(frames) = &mut self.frames
            {
                frames.push((self.world.as_ref().clone(), self.objective));
            }
        }
        Ok(ticks)
    }

    fn header(&self) -> Vec<u8> {
        let mut bytes = Vec::new();
        bytes.extend(SAVE);
        bytes.extend(SAVE_VERSION.to_le_bytes());
        bytes.extend(RULES.to_le_bytes());
        bytes.extend(self.terrain.to_le_bytes());
        bytes.extend(self.next_turn().0.to_le_bytes());
        bytes.push(self.next_sequences().len() as u8);
        for seq in self.next_sequences() {
            bytes.extend(seq.0.to_le_bytes());
        }
        let objective = self.objective.encode();
        bytes.extend((objective.len() as u32).to_le_bytes());
        bytes.extend(objective);
        bytes
    }

    /// Save at a turn boundary. No transport queues or native layouts.
    pub fn save(&self) -> Vec<u8> {
        let mut bytes = self.header();
        bytes.extend(self.world.snapshot());
        bytes.extend(checksum(&bytes).to_le_bytes());
        bytes
    }

    pub fn restore(land: Land, bytes: &[u8]) -> io::Result<Self> {
        let (SaveHeader { terrain, .. }, mut data) = SaveHeader::split(bytes, Some(RULES))?;
        if terrain != terrain_id(&land) {
            return Err(invalid("save belongs to a different map"));
        }
        let next = TurnNo(u32::from_le_bytes(take(&mut data)?));
        let [machines] = take(&mut data)?;
        let mut sequences = Vec::new();
        for _ in 0..machines {
            sequences.push(OrderNo(u32::from_le_bytes(take(&mut data)?)));
        }
        let replica = Replica::resume(next, &sequences).map_err(invalid_queue)?;
        let length = u32::from_le_bytes(take(&mut data)?) as usize;
        let (state, snapshot) = data
            .split_at_checked(length)
            .ok_or_else(|| invalid("truncated objective"))?;
        let world = World::restore(land, snapshot).map_err(|e| invalid(e.to_string()))?;
        if world.unbound_script()
            || world.tick() != u64::from(next.0) * TICKS_PER_TURN as u64
            || world.players().any(|p| {
                p.0 >= machines
                    && !((world.ucs6() || world.ucs8()) && p == Player(3)
                        || (world.lc_scripted_side() || world.lc7()) && p == Player(2))
            })
            || (world.builder_skirmish() || world.has_teams())
                && world.players().count() != usize::from(machines)
        {
            return Err(invalid("inconsistent world and turn state"));
        }
        let objective = Objective::decode(state, &world)?;
        if world.has_teams() && objective != Objective::None
            || (world.missed_pad_unload() || world.missed_ed4_unload())
                && !objective.finished(&world)
            || matches!(objective, Objective::TutorialUcs(_)) != world.tutorial_ucs()
            || matches!(objective, Objective::TutorialEd3(_)) != world.tutorial_ed3()
            || objective.is_ed() != world.tutorial_credits()
            || objective.is_ucs() != world.is_ucs()
            || objective.is_ed1() != world.ed1()
            || objective.is_ed2() != world.ed2()
            || objective.is_ed4() != world.ed4()
            || objective.is_ed5() != world.ed5()
            || matches!(objective, Objective::Salvage(_)) != world.tutorial_ed2()
            || matches!(objective, Objective::Passage(_)) != world.tutorial_ed1()
            || matches!(objective, Objective::Ed9(_)) != world.ed9()
            || matches!(objective, Objective::Ed10(_)) != world.ed10()
            || matches!(objective, Objective::Ed8(_)) != world.ed8()
            || matches!(objective, Objective::Ed6(_)) != world.ed6()
            || matches!(objective, Objective::Ed7(_)) != world.ed7()
            || objective.is_ed3() != world.ed3()
            || objective.is_lc() != world.lc()
            || matches!(objective, Objective::Lc2(_)) != world.lc2()
            || matches!(objective, Objective::Lc3(_)) != world.lc3()
            || matches!(objective, Objective::Lc4(_)) != world.lc4()
            || matches!(objective, Objective::Lc5(_)) != world.lc5()
            || matches!(objective, Objective::Lc6(_)) != world.lc6()
            || matches!(objective, Objective::TutorialLc(_)) != world.tutorial_lc()
            || matches!(objective, Objective::Lc7(_)) != world.lc7()
            || matches!(objective, Objective::Lc8(_)) != world.lc8()
            || matches!(objective, Objective::Lc9(_)) != world.lc9()
            || matches!(objective, Objective::Lc10(_)) != world.lc10()
            || objective.is_defense() != world.is_defense()
            || objective.is_conquest()
                != (world.conquest()
                    && !world.siege()
                    && !world.ucs5()
                    && !world.ucs6()
                    && !world.ucs7()
                    && !world.ucs8()
                    && !world.ucs9()
                    && !world.ucs10())
            || matches!(objective, Objective::Ucs6(_)) != world.ucs6()
            || matches!(objective, Objective::Ucs7(_)) != world.ucs7()
            || matches!(objective, Objective::Ucs8(_)) != world.ucs8()
            || matches!(objective, Objective::Ucs9(_)) != world.ucs9()
            || matches!(objective, Objective::Ucs10(_)) != world.ucs10()
            || matches!(objective, Objective::Ucs5(_)) != world.ucs5()
            || matches!(objective, Objective::Siege(_)) != world.siege()
            || world.tracks_exploration()
                != (world.tutorial_ucs()
                    || objective.is_scout()
                    || objective.is_conquest()
                    || world.ucs6()
                    || world.ucs7()
                    || world.ucs8()
                    || world.ucs9()
                    || world.ucs10()
                    || world.tunnels_enabled()
                    || world.ed_campaign()
                    || world.lc_outposts()
                    || world.has_orbit()
                    || world.fog_enabled())
            || (objective != Objective::None
                && machines
                    != if world.ucs10() {
                        4
                    } else if world.tutorial_ed2()
                        || world.ucs5()
                        || world.ucs6()
                        || world.ucs7()
                        || world.ucs8()
                        || world.ucs9()
                        || world.ed5()
                        || world.ed6()
                        || world.ed7()
                        || world.ed8()
                        || world.ed9()
                    {
                        3
                    } else {
                        2
                    })
        {
            return Err(invalid("inconsistent mission setup"));
        }
        Ok(Self {
            world: Box::new(world),
            terrain,
            replica,
            objective,
            frames: None,
        })
    }
}

fn invalid_queue(e: impl std::fmt::Display) -> io::Error {
    invalid(format!("invalid turn queue: {e}"))
}

pub(crate) fn take<const N: usize>(data: &mut &[u8]) -> io::Result<[u8; N]> {
    let (value, rest) = data
        .split_first_chunk()
        .ok_or_else(|| invalid("truncated data"))?;
    *data = rest;
    Ok(*value)
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::{archive::Archive, turns::OrderSource};

    fn sealed(payload: &[u8]) -> Vec<u8> {
        let mut bytes = payload.to_vec();
        bytes.extend(checksum(payload).to_le_bytes());
        bytes
    }

    #[test]
    fn save_header_reports_other_rules_without_allowing_restore() -> io::Result<()> {
        let land = Land::flat(32, 16).unwrap();
        let game = crate::skirmish::start_match(land.clone(), 2, None, 42)?;
        let bytes = game.save();
        let terrain = terrain_id(&land);
        assert_eq!(
            SaveHeader::read(&bytes)?,
            SaveHeader {
                rules: RULES,
                terrain
            }
        );
        assert_eq!(Session::restore(land.clone(), &bytes)?.save(), bytes);

        let mut payload = bytes[..bytes.len() - 8].to_vec();
        let rules = RULES + 1;
        payload[6..10].copy_from_slice(&rules.to_le_bytes());
        let other = sealed(&payload);
        assert_eq!(SaveHeader::read(&other)?, SaveHeader { rules, terrain });
        // Restore checks rules before reading any rules-dependent data.
        for save in [other, sealed(&payload[..10])] {
            let error = Session::restore(land.clone(), &save).err().unwrap();
            assert_eq!(error.to_string(), "incompatible simulation rules");
        }
        Ok(())
    }

    #[test]
    fn save_header_checks_layout_and_checksum_but_does_not_decode_the_world() -> io::Result<()> {
        let land = Land::flat(32, 16).unwrap();
        let game = crate::skirmish::start_match(land.clone(), 2, None, 42)?;
        let mut bytes = game.save();
        let header = SaveHeader::read(&bytes)?;
        let end = bytes.len() - 8;
        bytes[end - 1] ^= 1;
        assert_eq!(
            SaveHeader::read(&bytes).unwrap_err().to_string(),
            "damaged save"
        );
        assert!(SaveHeader::read(&[]).is_err());
        for len in 0..18 {
            assert!(SaveHeader::read(&sealed(&bytes[..len])).is_err());
        }
        for offset in [0, 4] {
            // marker and layout version
            let mut payload = bytes[..end].to_vec();
            payload[offset] ^= 1;
            let error = SaveHeader::read(&sealed(&payload)).unwrap_err();
            assert_eq!(error.to_string(), "unsupported save format");
        }
        let missing_world = sealed(&game.header());
        assert_eq!(SaveHeader::read(&missing_world)?, header);
        assert!(Session::restore(land, &missing_world).is_err());
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_ed6_three_peers_consume_orders_during_briefing() -> io::Result<()> {
        let archive = Archive::open(std::path::Path::new(&std::env::var_os("MOON_WD").unwrap()))?;
        let (mission, land) = archive.mission("!ds_edmission6")?;
        let game =
            Session::ed6(land, &mission, &archive.parameters()?, &archive, 12)?.with_fog()?;
        check_ed_briefing(game, 65)
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_ed7_three_peers_consume_orders_during_briefing() -> io::Result<()> {
        let archive = Archive::open(std::path::Path::new(&std::env::var_os("MOON_WD").unwrap()))?;
        let (mission, land) = archive.mission("!ds_edmission7")?;
        let game =
            Session::ed7(land, &mission, &archive.parameters()?, &archive, 12)?.with_fog()?;
        check_ed_briefing(game, 880)
    }

    fn check_ed_briefing(mut game: Session, control_turn: u64) -> io::Result<()> {
        let land = game.world().land().clone();
        assert_eq!(game.next_sequences().len(), 3);
        for n in [2, 4] {
            let mut forged = game.fork();
            forged.replica = Replica::new(n).unwrap();
            assert!(Session::restore(land.clone(), &forged.save()).is_err());
        }
        let factory = game
            .world()
            .units()
            .find(|u| u.player() == Player(1) && u.is_factory())
            .unwrap()
            .id();
        let produce = Command::Produce { unit: factory };
        let mut human = OrderSource::new(MachineId(1), OrderNo(0)).unwrap();
        game.advance(Turn {
            number: game.next_turn(),
            orders: vec![human.issue(produce).unwrap()],
        })?;
        assert_eq!(game.next_sequences(), [OrderNo(0), OrderNo(1), OrderNo(0)]);
        assert_eq!(
            game.world().unit(factory).unwrap().production(),
            Some((0, 0))
        );
        while game.world().tick() < control_turn {
            game.advance(Turn {
                number: game.next_turn(),
                orders: vec![],
            })?;
        }
        let mut restored = Session::restore(land, &game.save())?;
        let turn = Turn {
            number: game.next_turn(),
            orders: vec![human.issue(produce).unwrap()],
        };
        assert_eq!(game.advance(turn.clone())?, restored.advance(turn)?);
        assert_ne!(
            game.world().unit(factory).unwrap().production(),
            Some((0, 0))
        );
        assert!(game.save() == restored.save());
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_lc4_two_peers_and_one_scripted_side() -> io::Result<()> {
        let archive = Archive::open(std::path::Path::new(&std::env::var_os("MOON_WD").unwrap()))?;
        let (mission, land) = archive.mission("!ds_lcmission4")?;
        let params = archive.parameters()?;
        let game = Session::lc4(land, &mission, &params, &archive, 12)?.with_fog()?;
        let dest = game.world().lc4_point(0).unwrap();
        check_scripted_side(game, dest)
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_lc5_two_peers_and_one_scripted_side() -> io::Result<()> {
        let archive = Archive::open(std::path::Path::new(&std::env::var_os("MOON_WD").unwrap()))?;
        let (mission, land) = archive.mission("!ds_lcmission5")?;
        let params = archive.parameters()?;
        let game = Session::lc5_with_roster(land, &mission, &params, &archive, 12)?
            .0
            .with_fog()?;
        let dest = game.world().lc5_point(0).unwrap();
        check_scripted_side(game, dest)
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_lc6_two_peers_and_one_scripted_side() -> io::Result<()> {
        let archive = Archive::open(std::path::Path::new(&std::env::var_os("MOON_WD").unwrap()))?;
        let (mission, land) = archive.mission("!ds_lcmission6")?;
        let params = archive.parameters()?;
        let game = Session::lc6_with_roster(land, &mission, &params, &archive, 12)?
            .0
            .with_fog()?;
        let dest = game.world().lc6_point(0).unwrap();
        check_scripted_side(game, dest)
    }

    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_lc7_two_peers_and_one_scripted_side() -> io::Result<()> {
        let archive = Archive::open(std::path::Path::new(&std::env::var_os("MOON_WD").unwrap()))?;
        let (mission, land) = archive.mission("!ds_lcmission7")?;
        let params = archive.parameters()?;
        let game = Session::lc7_with_roster(land, &mission, &params, &archive, 12)?
            .0
            .with_fog()?;
        let dest = game.world().lc7_point(0).unwrap();
        check_scripted_side(game, dest)
    }

    fn check_scripted_side(mut game: Session, dest: Pos) -> io::Result<()> {
        let land = game.world().land().clone();
        assert_eq!(game.world().players().count(), 3);
        assert_eq!(game.next_sequences().len(), 2);
        let mut forged = game.fork();
        forged.replica = Replica::new(3).unwrap();
        assert!(Session::restore(land.clone(), &forged.save()).is_err());
        let initial = game.save();
        let mut idle = Session::restore(land.clone(), &initial)?;
        let command = Command::Move {
            unit: game
                .world()
                .units()
                .find(|u| u.player() == Player(0) && u.building().is_none())
                .unwrap()
                .id(),
            to: dest,
        };
        // Side 2 has no input slot. An early enemy order consumes its real
        // sequence but cannot move a unit during the scripted opening.
        let turn = |slot| Turn {
            number: TurnNo(0),
            orders: vec![
                OrderSource::new(MachineId(slot), OrderNo(0))
                    .unwrap()
                    .issue(command)
                    .unwrap(),
            ],
        };
        assert!(game.advance(turn(2)).is_err());
        assert!(game.save() == initial);
        idle.advance(Turn {
            number: TurnNo(0),
            orders: Vec::new(),
        })?;
        game.advance(turn(0))?;
        assert!(game.world().snapshot() == idle.world().snapshot());
        assert_eq!(game.next_sequences(), [OrderNo(1), OrderNo(0)]);
        let saved = game.save();
        assert!(Session::restore(land, &saved)?.save() == saved);
        Ok(())
    }
}

#[test]
fn factory_design_interchange() {
    use crate::{
        land::Land,
        mesh::Footprint,
        turns::{Host, OrderSource},
        world::{Building, Travel},
    };
    let mut w = World::new(Land::flat(16, 16).unwrap(), 12);
    let r = crate::world::tests::builder_recipe();
    w.outpost(Pos { x: 1, y: 1 }, false, Footprint::SINGLE)
        .unwrap();
    let human = Player(1);
    let builder = w.spawn(human, Pos { x: 6, y: 6 }).unwrap();
    let mut s = Session::start_ed2(
        w,
        r,
        [r.vehicle.combat; 3],
        [Pos { x: 12, y: 12 }; 9],
        builder,
    )
    .unwrap();
    let mut selected = r.vehicle;
    selected.price = 721;
    selected.ticks = 8;
    selected.combat.max_hp = 303;
    selected.combat.travel = Travel::vehicle(7);
    let ids = [9 << 16, 13 << 16];
    s.world.select_factory_design(ids, selected, false).unwrap();
    let end = crate::interchange::mission_with_orders(s, "factorychoice", 15, |g| {
        let mut h = Host::resume(g.next_turn(), g.next_sequences()).unwrap();
        let mut orders = OrderSource::new(MachineId(1), g.next_sequences()[1]).unwrap();
        let command = match g.world.tick() {
            t @ (0 | 5) => Some(Command::Construct {
                unit: builder,
                building: if t == 0 {
                    Building::PowerPlant
                } else {
                    Building::Factory
                },
                at: Pos {
                    x: if t == 0 { 5 } else { 7 },
                    y: 6,
                },
            }),
            10 => Some(Command::Produce {
                unit: g.world.units().find(|u| u.is_factory()).unwrap().id(),
            }),
            15 => {
                assert_eq!(
                    g.world
                        .units()
                        .find(|u| u.is_factory())
                        .unwrap()
                        .production(),
                    Some((1, 3))
                );
                None
            }
            _ => None,
        };
        if let Some(cmd) = command {
            h.submit(orders.issue(cmd).unwrap()).unwrap();
        }
        h.seal().unwrap()
    });
    assert_eq!(end.world.factory_design(), Some(ids));
    assert_eq!(end.world.units().last().unwrap().max_hp(), 303);
}
