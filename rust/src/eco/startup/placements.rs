//! First-state observations only. Restrict GetUnit to placed vehicles and
//! buildings. No mobile object has taken a step, so their anchors are fixed.
use super::{Archive, Layer, Location, Mission, PLACED, Parameters, Spawn, invalid};
use crate::mesh::Mesh;
use crate::mission::PlacementKind;
use std::collections::BTreeMap;
use std::io;

type Tile = (u16, u16, bool);

pub(super) struct Placements<'a> {
    params: &'a Parameters,
    archive: Option<&'a Archive>,
    counts: [i32; 16],
    // None means multiple placements share this anchor.
    anchors: BTreeMap<Tile, Option<usize>>,
    meshes: BTreeMap<String, Mesh>,
}

impl<'a> Placements<'a> {
    pub(super) fn new(
        mission: &Mission,
        params: &'a Parameters,
        archive: Option<&'a Archive>,
    ) -> Self {
        let mut counts = [0; 16];
        let mut anchors = BTreeMap::new();
        for (i, p) in mission.placements().iter().enumerate() {
            if p.hp == 0 {
                continue;
            }
            let kind = params
                .kind(&p.entry)
                .and_then(PlacementKind::from_parameter_kind);
            if kind == Some(PlacementKind::Vehicle) {
                counts[usize::from(p.player)] += 1;
            }
            if kind.is_some() {
                let key = (p.at.x, p.at.y, p.at.layer == Layer::Tunnel);
                anchors
                    .entry(key)
                    .and_modify(|v| *v = None)
                    .or_insert(Some(i));
            }
        }
        Self {
            params,
            archive,
            counts,
            anchors,
            meshes: BTreeMap::new(),
        }
    }

    // GetNumberOfUnits_542 counts vehicles on both layers, regardless of
    // weapon or movement class. The startup host assumes creation succeeds.
    pub(super) fn count(&self, player: u8, spawns: &[Spawn]) -> Option<i32> {
        let mut n = self.counts[usize::from(player)];
        for spawn in spawns.iter().filter(|s| s.player == player) {
            if PlacementKind::from_parameter_kind(self.params.kind(&spawn.hull)?)?
                == PlacementKind::Vehicle
            {
                n += 1;
            }
        }
        Some(n)
    }

    // src/mapfind.cpp::find_object_at and PlacedObject::footprint_bits_at.
    // A rotated 4x4 footprint cannot extend beyond three tiles from its
    // anchor. Do not load meshes for every object in a campaign just to
    // inspect a few points.
    pub(super) fn lookup(
        &mut self,
        mission: &Mission,
        at: Location,
        spawns: &[Spawn],
    ) -> io::Result<Option<i32>> {
        if spawns.iter().any(|s| s.at == at) {
            // A request is not proof of the tile selected by placement.
            return Ok(None);
        }
        let tunnel = at.layer == Layer::Tunnel;
        let mut found = 0;
        let mut uncertain = false;
        for y in at.y.saturating_sub(3)..=at.y.saturating_add(3) {
            for x in at.x.saturating_sub(3)..=at.x.saturating_add(3) {
                let Some(index) = self.anchors.get(&(x, y, tunnel)) else {
                    continue;
                };
                let Some(i) = *index else { return Ok(None) };
                let p = &mission.placements()[i];
                if let Some(archive) = self.archive {
                    let key = self
                        .params
                        .mesh_name(&p.entry)
                        .ok_or_else(|| invalid("missing mission unit mesh name"))?;
                    if !self.meshes.contains_key(key) {
                        if self.meshes.len() >= 128 {
                            return Err(invalid("too many mission startup meshes"));
                        }
                        self.meshes.insert(key.to_owned(), archive.mesh(key)?);
                    }
                    if !self.meshes[key].occupies(
                        p.facing,
                        i32::from(at.x) - i32::from(x),
                        i32::from(at.y) - i32::from(y),
                    ) {
                        continue;
                    }
                } else if p.at != at {
                    uncertain |= self
                        .params
                        .kind(&p.entry)
                        .and_then(PlacementKind::from_parameter_kind)
                        == Some(PlacementKind::Building);
                    continue;
                }
                if found != 0 {
                    return Ok(None);
                }
                found = PLACED + i as i32;
            }
        }
        Ok((found != 0 || !uncertain).then_some(found))
    }
}
