//! A dry run of the first mission state. Like Mission::find_parts, use
//! campaign slots, independent of whether a slot has a start on this map.
//! Assume requested players exist and unit creation returns a distinct
//! handle. Do not place objects, run commands, or advance timers. Positions
//! are relative to the level origin, including camera and spawn requests.
use super::{Instance, Script, TEXTS_AT, machine, native_args};
use crate::archive::Archive;
use crate::mission::{Layer, Location, Mission};
use crate::parameters::Parameters;
use crate::session::invalid;
use placements::Placements;
use std::collections::BTreeMap;
use std::io;

mod placements;

const OWNER: i32 = 17;
const PLAYER: i32 = 0x100;
const UNIT: i32 = 0x1000;
const MAX_CALLS: usize = 2048;
const PLACED: i32 = UNIT + MAX_CALLS as i32;

#[derive(Debug, PartialEq, Eq)]
pub struct Call {
    pub native: u32,
    /// Raw ECO words. Owner 17 is the mission, 0x100 + slot a player,
    /// 0x1000 + index a requested unit, 0x1800 + index a .mis placement.
    /// No word is a host address.
    pub args: Vec<i32>,
    /// Return word, zero for a void call and absent at an unsupported call.
    pub result: Option<i32>,
}

#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Spawn {
    pub player: u8,
    /// Requested tile, before the game's search for an unoccupied site.
    pub at: Location,
    pub hull: String,
    pub parts: [Option<String>; 4],
    pub script: Option<String>,
    /// Both creation variants pass -1 for an unspecified shield.
    pub shield: i32,
}

#[derive(Debug, Default, PartialEq, Eq)]
pub struct Report {
    /// Execution order, including a final unsupported call if any.
    pub calls: Vec<Call>,
    /// RegisterGoal text keys copied from the script, before localization.
    pub goals: BTreeMap<u32, String>,
    /// Last requested periods. Zero means disabled.
    pub timers: [u32; 8],
    pub spawns: Vec<Spawn>,
    /// Numbered positions and player starts actually queried by the state.
    pub positions: BTreeMap<u32, Location>,
    pub starts: BTreeMap<u8, Location>,
    /// Last SetMoney requests. These are not balances after spending.
    pub funding: BTreeMap<u8, i32>,
    pub unsupported: Option<u32>,
    /// Sleep ticks requested by a state that returned normally.
    pub wait: Option<u32>,
}

pub(super) fn text(script: &Script, address: i32) -> io::Result<String> {
    let offset = address
        .checked_sub(TEXTS_AT)
        .and_then(|n| u32::try_from(n).ok())
        .ok_or_else(|| invalid("invalid mission string address"))?;
    let bytes = script.string(offset)?;
    if bytes.len() > 255 || bytes.iter().any(u8::is_ascii_control) {
        return Err(invalid("invalid mission resource key"));
    }
    Ok(bytes.iter().copied().map(char::from).collect())
}

fn slot(handle: i32) -> io::Result<u8> {
    if !(PLAYER..PLAYER + 16).contains(&handle) {
        return Err(invalid("invalid startup player"));
    }
    Ok((handle - PLAYER) as u8)
}

fn location(mission: &Mission, x: i32, y: i32, layer: Layer) -> io::Result<Location> {
    let (x, y) = (u16::try_from(x), u16::try_from(y));
    let (Ok(x), Ok(y)) = (x, y) else {
        return Err(invalid("invalid startup position"));
    };
    if x >= mission.width() || y >= mission.height() {
        return Err(invalid("startup position outside mission"));
    }
    Ok(Location { x, y, layer })
}

/// Both creation variants share the same parameter keys and coordinates.
/// Decoding is independent of occupancy and the caller's handle allocation.
pub(super) fn decode_spawn(script: &Script, mission: &Mission, args: &[i32]) -> io::Result<Spawn> {
    let [player, x, y, z, ai, hull, a, b, c, d, shield @ ..] = args else {
        return Err(invalid("short unit creation request"));
    };
    let layer = match z {
        0 => Layer::Surface,
        1 => Layer::Tunnel,
        _ => return Err(invalid("invalid unit creation layer")),
    };
    let part = |address: &i32| (*address != 0).then(|| text(script, *address)).transpose();
    Ok(Spawn {
        player: slot(*player)?,
        at: location(mission, *x, *y, layer)?,
        hull: text(script, *hull)?,
        parts: [part(a)?, part(b)?, part(c)?, part(d)?],
        script: part(ai)?,
        shield: shield.first().copied().unwrap_or(-1),
    })
}

impl Report {
    fn stop(&mut self, native: u32) -> io::Result<i32> {
        self.unsupported = Some(native);
        Err(io::ErrorKind::Unsupported.into())
    }

    fn call(
        &mut self,
        script: &Script,
        mission: &Mission,
        placements: &mut Option<Placements>,
        native: u32,
        args: &[i32],
    ) -> io::Result<i32> {
        match (native, args) {
            // start_campaign in src/campaignscript.cpp initializes difficulty.
            (404, []) => return Ok(1),
            (1110, [OWNER, n @ 0..=15]) => return Ok(PLAYER + n),
            (512, [player]) => return Ok(1 << slot(*player)?),
            (542, [player]) => {
                let id = slot(*player)?;
                if let Some(index) = placements
                    && let Some(n) = index.count(id, &self.spawns)
                {
                    return Ok(n);
                }
                return self.stop(native);
            }
            (1093 | 1094, [OWNER, x, y, z @ ..]) => {
                let layer = match z {
                    [] | [0] => Layer::Surface,
                    [1] => Layer::Tunnel,
                    _ => return Err(invalid("invalid startup layer")),
                };
                let at = location(mission, *x, *y, layer)?;
                if let Some(index) = placements
                    && let Some(handle) = index.lookup(mission, at, &self.spawns)?
                {
                    return Ok(handle);
                }
                return self.stop(native);
            }
            (557, [player, amount]) => {
                self.funding.insert(slot(*player)?, *amount);
            }
            (532 | 533, [player]) => {
                let id = slot(*player)?;
                let Some(start) = mission.starts().iter().find(|s| s.slot == id) else {
                    // GetStartingPointX/Y return -1 for an inactive start.
                    return Ok(-1);
                };
                self.starts.insert(
                    id,
                    Location {
                        x: start.x,
                        y: start.y,
                        layer: Layer::Surface,
                    },
                );
                return Ok(if native == 532 { start.y } else { start.x }.into());
            }
            (1079..=1081, [OWNER, n]) => {
                let id = *n as u32;
                let at = mission
                    .point(id)
                    .ok_or_else(|| invalid(format!("missing mission point {id}")))?;
                self.positions.insert(id, at);
                return Ok(match native {
                    1079 => i32::from(at.layer == Layer::Tunnel),
                    1080 => at.y.into(),
                    _ => at.x.into(),
                });
            }
            (1089, [OWNER]) => return Ok(mission.height().into()),
            (1091, [OWNER]) => return Ok(mission.width().into()),
            (1090 | 1092, [OWNER]) => return Ok(0),
            (1072, [OWNER, goal, address]) if *goal >= 0 => {
                self.goals.insert(*goal as u32, text(script, *address)?);
            }
            (1113, [OWNER, timer @ 0..=7, period]) if *period >= 0 => {
                self.timers[*timer as usize] = *period as u32;
            }
            (462 | 463, _) => {
                let handle = UNIT + self.spawns.len() as i32;
                self.spawns.push(decode_spawn(script, mission, args)?);
                return Ok(handle);
            }
            // CreateDefaultUnit and KillArea change occupancy. A later query
            // needs live state rather than the initial placement index.
            (495 | 1099, _) => *placements = None,
            // Void calls. Presentation, commands and AI,
            // player options, mission settings and reference bookkeeping.
            (12 | 88 | 399 | 411 | 412 | 416 | 459 | 461 | 471 | 473 | 478..=489, _)
            | (498 | 505..=508 | 518 | 519 | 526 | 527 | 534..=536, _)
            | (549 | 550 | 552..=554 | 558 | 560 | 561 | 811 | 938, _)
            | (1070 | 1071 | 1073 | 1076 | 1077 | 1083 | 1084 | 1097, _)
            | (1102..=1106 | 1108 | 1109 | 1198 | 1199 | 1201 | 1212 | 1236 | 1243 | 1244, _) => {}
            (1072 | 1079..=1081 | 1089..=1094 | 1110 | 1113, _) => {
                return Err(invalid(format!("invalid startup arguments to #{native}")));
            }
            _ => return self.stop(native),
        }
        Ok(0)
    }
}

/// Observe exactly one state. Unlike running a gameplay tick, preserve the
/// prefix if a query would require unavailable runtime or campaign state.
pub fn audit(script: &Script, mission: &Mission) -> io::Result<Report> {
    run(script, mission, None)
}

/// Also resolve vehicle counts and placement anchors. A possible off-anchor
/// building hit requires the corresponding mesh, so stop at that query.
pub fn audit_with_parameters(
    script: &Script,
    mission: &Mission,
    params: &Parameters,
) -> io::Result<Report> {
    run(
        script,
        mission,
        Some(Placements::new(mission, params, None)),
    )
}

/// Use the installed meshes for rotated multi-tile footprints. This is
/// still a dry run. It assumes valid placed units, ignores scenery, and
/// stops on ambiguous occupancies or queries requiring live object state.
pub fn audit_with_assets(
    script: &Script,
    mission: &Mission,
    params: &Parameters,
    archive: &Archive,
) -> io::Result<Report> {
    run(
        script,
        mission,
        Some(Placements::new(mission, params, Some(archive))),
    )
}

fn run(
    script: &Script,
    mission: &Mission,
    mut placements: Option<Placements>,
) -> io::Result<Report> {
    if script.events().len() != 22 {
        return Err(invalid("expected a mission script"));
    }
    let mut vars = Instance::new(script, OWNER)?.variables().to_vec();
    let budget = vars[1];
    let mut report = Report::default();
    let result = machine::run(
        script,
        script.states()[0],
        &mut vars,
        OWNER,
        &[],
        &mut |index, stack, _| {
            if report.calls.len() >= MAX_CALLS {
                return Err(invalid("too many mission startup calls"));
            }
            let count = native_args(index).ok_or_else(|| invalid("unknown startup native"))?;
            let args = stack
                .get(..count)
                .ok_or_else(|| invalid("missing startup arguments"))?;
            let result = report.call(script, mission, &mut placements, index, args);
            report.calls.push(Call {
                native: index,
                args: args.to_vec(),
                result: result.as_ref().ok().copied(),
            });
            Ok((count, result?))
        },
    );
    if report.unsupported.is_none() {
        let wait = result?;
        if script.states().get(vars[0] as usize).is_none() || vars[1] != budget {
            return Err(invalid("invalid state after mission startup"));
        }
        report.wait = Some(wait.max(0) as u32);
    }
    Ok(report)
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::eco::campaign::Campaign;
    use crate::mission::tests::fixture_with_body;

    fn map() -> Mission {
        Mission::parse(&fixture_with_body(true, &[(8, 0x1_0402)], &[]), None).unwrap()
    }

    fn state(calls: &[(u32, &[i32])]) -> Script {
        let mut s = Script {
            variables_size: 8,
            states: vec![0],
            events: vec![0; 22],
            strings: b"A\0Hull\0Part\0b\0".to_vec(),
            ..Script::default()
        };
        for &(index, args) in calls {
            assert_eq!(native_args(index), Some(args.len()));
            for word in args.iter().rev() {
                s.code.push(0xb8);
                s.code.extend(word.to_le_bytes());
                s.code.push(0x50);
            }
            s.code.push(0xe8);
            s.links.insert(s.code.len() as u32, index);
            s.code.extend([0; 4]);
        }
        s.code.extend([0xb8, 7, 0, 0, 0, 0xc3]);
        s
    }

    #[test]
    fn copies_resource_keys_and_tracks_requested_positions() {
        let map = map();
        let player = PLAYER + 2;
        let request = [player, 2, 4, 1, 0, TEXTS_AT + 2, 0, TEXTS_AT + 7, 0, 0];
        let s = state(&[
            (1110, &[OWNER, 2]),
            (533, &[player]),
            (557, &[player, 150]),
            (1072, &[OWNER, 3, TEXTS_AT]),
            (1079, &[OWNER, 8]),
            (463, &request),
            (1113, &[OWNER, 2, 100]),
            (1113, &[OWNER, 2, 0]),
            (1113, &[OWNER, 5, 25]),
        ]);
        let report = audit(&s, &map).unwrap();
        assert_eq!(report, audit(&s, &map).unwrap());
        assert_eq!(report.wait, Some(7));
        assert_eq!(report.unsupported, None);
        assert_eq!(report.funding[&2], 150);
        assert_eq!(report.timers, [0, 0, 0, 0, 0, 25, 0, 0]);
        assert_eq!(report.starts[&2].x, 3);
        assert_eq!(report.goals[&3], "A");
        let spawn = &report.spawns[0];
        assert_eq!(spawn.at, report.positions[&8]);
        assert_eq!(spawn.hull, "Hull");
        assert_eq!(spawn.parts[1].as_deref(), Some("Part"));
        assert_eq!(spawn.shield, -1);
    }

    #[test]
    fn stops_on_first_live_query_before_any_later_effects() {
        let s = state(&[
            (1113, &[OWNER, 0, 8]),
            (542, &[PLAYER + 2]),
            (1113, &[OWNER, 0, 9]),
            (5, &[4]),
        ]);
        let report = audit(&s, &map()).unwrap();
        assert_eq!(report.unsupported, Some(542));
        assert_eq!(report.calls.len(), 2);
        assert_eq!(report.timers[0], 8);
        assert_eq!(report.wait, None);
    }

    #[test]
    fn counts_live_vehicles_and_resolves_stable_handles_across_layers() {
        let params = Parameters::parse(&crate::parameters::tests::fixture()).unwrap();
        let m = Mission::parse(
            &fixture_with_body(
                true,
                &[],
                &[
                    b"6,7,0,0,2,100,0,100,-1 a",
                    b"6,7,1,0,2,100,0,100,-1 b",
                    b"8,9,0,0,2,100,0,100,-1 c",
                    b"10,11,0,0,2,0,0,100,-1 b",
                    b"12,13,0,0,4,100,0,100,-1 b",
                ],
            ),
            None,
        )
        .unwrap();
        let player = PLAYER + 2;
        let s = state(&[
            (542, &[player]),
            (1094, &[OWNER, 6, 7]),
            (1093, &[OWNER, 6, 7, 1]),
            (1093, &[OWNER, 6, 7, 0]),
            (1093, &[OWNER, 21, 21, 0]),
            (463, &[player, 20, 21, 0, 0, TEXTS_AT + 12, 0, 0, 0, 0]),
            (542, &[player]),
            (542, &[PLAYER + 4]),
            (1094, &[OWNER, 20, 21]),
        ]);
        let report = audit_with_parameters(&s, &m, &params).unwrap();
        assert_eq!(report.unsupported, Some(1094));
        let values: Vec<_> = report.calls.iter().map(|c| c.result).collect();
        assert_eq!(
            values,
            [
                Some(2),
                Some(PLACED),
                Some(PLACED + 1),
                Some(PLACED),
                Some(0),
                Some(UNIT),
                Some(3),
                Some(1),
                None
            ]
        );
        // A neighboring building may extend beyond its anchor.
        let s = state(&[(1094, &[OWNER, 7, 7])]);
        assert_eq!(
            audit_with_parameters(&s, &m, &params).unwrap().unsupported,
            Some(1094)
        );
    }

    #[test]
    fn occupancy_effects_and_overlapping_anchors_stop_queries() {
        let params = Parameters::parse(&crate::parameters::tests::fixture()).unwrap();
        let m = Mission::parse(
            &fixture_with_body(
                true,
                &[],
                &[b"6,7,0,0,2,100,0,100,-1 b", b"6,7,0,0,2,100,0,100,-1 c"],
            ),
            None,
        )
        .unwrap();
        let s = state(&[(1093, &[OWNER, 6, 7, 0])]);
        assert_eq!(
            audit_with_parameters(&s, &m, &params).unwrap().unsupported,
            Some(1093)
        );
        let s = state(&[(495, &[PLAYER + 2, 10, 10, 0]), (542, &[PLAYER + 2])]);
        assert_eq!(
            audit_with_parameters(&s, &m, &params).unwrap().unsupported,
            Some(542)
        );
    }

    #[test]
    fn rejects_malformed_requests_and_excessive_traces() {
        for request in [
            (1110, &[OWNER, 16][..]),
            (1113, &[OWNER, -1, 100]),
            (1113, &[OWNER, 8, 50]),
            (1072, &[OWNER, 0, i32::MIN]),
            (1080, &[OWNER, 9]),
            (1093, &[OWNER, 1, 1, -1]),
            (1093, &[OWNER, 1, 1, 2]),
            (1094, &[OWNER, -1, 1]),
            (1094, &[OWNER, 31, 64]),
            (1094, &[PLAYER, 1, 1]),
            (542, &[PLAYER + 16]),
            (462, &[PLAYER, 32, 4, 0, 0, TEXTS_AT, 0, 0, 0, 0, 0]),
        ] {
            assert!(audit(&state(&[request]), &map()).is_err());
        }
        let requests = vec![(404, &[][..]); MAX_CALLS + 1];
        assert!(audit(&state(&requests), &map()).is_err());
    }

    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_mission_startups() -> io::Result<()> {
        let path = std::env::var_os("MOON_WD").expect("set MOON_WD");
        let archive = Archive::open(std::path::Path::new(&path))?;
        let params = archive.parameters()?;
        let mut outcomes = BTreeMap::new();
        let mut lookups = 0;
        let mut counts = Vec::new();
        for name in archive.scripts() {
            let script = archive.script(name)?;
            if script.events().len() != 20 {
                continue;
            }
            for entry in Campaign::discover(&script)?.missions() {
                let (map, _) = archive.mission(&format!("Levels/{}", entry.mission_name))?;
                let logic = archive.script(&format!("Scripts/Campaigns/{}", entry.script_name))?;
                let report = audit(&logic, &map)?;
                let resolved = audit_with_assets(&logic, &map, &params, &archive)?;
                assert_eq!(resolved.unsupported, None, "{}", entry.mission_name);
                assert!(resolved.wait.is_some());
                if report.unsupported.is_none() {
                    assert_eq!(report, resolved);
                }
                for call in &resolved.calls {
                    match call.native {
                        542 => counts.push(call.result.unwrap()),
                        1093 | 1094 => {
                            let id = call.result.unwrap();
                            assert!(id >= PLACED);
                            let p = &map.placements()[(id - PLACED) as usize];
                            assert_eq!(
                                i32::from(p.at.layer == Layer::Tunnel),
                                call.args.get(3).copied().unwrap_or(0)
                            );
                            lookups += 1;
                        }
                        _ => {}
                    }
                }
                assert_eq!(report.wait.is_none(), report.unsupported.is_some());
                *outcomes.entry(report.unsupported).or_insert(0) += 1;
            }
        }
        assert_eq!(counts, [11]);
        assert_eq!(lookups, 234);
        assert_eq!(
            outcomes,
            BTreeMap::from([(None, 41), (Some(542), 1), (Some(1093), 3), (Some(1094), 3)])
        );
        Ok(())
    }
}
