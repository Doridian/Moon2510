//! Lost Souls .ecoMP images (src/scriptload.cpp and docs/FORMATS.md).
//! Offsets are little-endian and relative to the code or text block. Native
//! calls retain their registration indices and never become host pointers.

use crate::session::{checksum, invalid, take};
use std::collections::BTreeMap;
use std::io::Result;

mod arity;
pub use arity::native_args;
pub mod base;
pub mod campaign;
pub mod ed;
pub mod ed1;
pub mod ed2;
pub mod ed3;
pub mod ed4;
pub mod ed5;
pub mod ed6;
pub mod ed7;
pub mod ed_mission;
pub mod lc;
pub mod lc10;
pub mod lc2;
pub mod lc3;
pub mod lc4;
pub mod lc5;
pub mod lc6;
pub mod lc7;
pub mod lc8;
pub mod lc9;
pub mod machine;
mod runtime;
pub mod startup;
pub mod tutorial_ed3;
pub mod tutorial_lc;
pub mod ucs;
pub mod ucs10;
pub mod ucs2;
pub mod ucs3;
pub mod ucs4;
pub mod ucs5;
pub mod ucs6;
pub mod ucs7;
pub mod ucs8;
pub mod ucs9;
pub use runtime::{Instance, Natives};

pub const TEXTS_AT: i32 = 0x7e00_0000;
// Bound inflated WD members and loose input alike. The largest installed
// image is under 20 KiB, leaving room here for larger custom missions.
pub(crate) const MAX_IMAGE: usize = 1024 * 1024;

#[derive(Clone, Debug)]
#[cfg_attr(test, derive(Default))]
pub struct Script {
    variables_size: u32,
    code: Vec<u8>,
    /// Immediate byte offset of each call, indexed from the start of code.
    links: BTreeMap<u32, u32>,
    string_sites: Vec<u32>,
    states: Vec<u32>,
    events: Vec<u32>,
    handlers: Vec<u32>,
    strings: Vec<u8>,
    id: u64,
}

fn word(input: &mut &[u8]) -> Result<u32> {
    Ok(u32::from_le_bytes(take(input)?))
}

fn block<'a>(input: &mut &'a [u8], stride: usize) -> Result<&'a [u8]> {
    let length = (word(input)? as usize)
        .checked_mul(stride)
        .ok_or_else(|| invalid("ECO block size overflow"))?;
    let (data, rest) = input
        .split_at_checked(length)
        .ok_or_else(|| invalid("truncated ECO block"))?;
    *input = rest;
    Ok(data)
}

fn offsets(input: &mut &[u8]) -> Result<Vec<u32>> {
    Ok(block(input, 4)?
        .as_chunks::<4>()
        .0
        .iter()
        .copied()
        .map(u32::from_le_bytes)
        .collect())
}

impl Script {
    pub fn variables_size(&self) -> u32 {
        self.variables_size
    }
    pub fn code(&self) -> &[u8] {
        &self.code
    }
    pub fn links(&self) -> &BTreeMap<u32, u32> {
        &self.links
    }
    pub fn string_sites(&self) -> &[u32] {
        &self.string_sites
    }
    pub fn states(&self) -> &[u32] {
        &self.states
    }
    pub fn events(&self) -> &[u32] {
        &self.events
    }
    pub fn handlers(&self) -> &[u32] {
        &self.handlers
    }

    /// Checkpoint identity uses the unlinked image.
    pub fn id(&self) -> u64 {
        self.id
    }

    /// Original byte offset within the text block. Preserve the game's
    /// string encoding. The returned slice excludes the terminating NUL.
    pub fn string(&self, offset: u32) -> Result<&[u8]> {
        let bytes = self
            .strings
            .get(offset as usize..)
            .ok_or_else(|| invalid("ECO string outside text block"))?;
        let n = bytes
            .iter()
            .position(|&b| b == 0)
            .ok_or_else(|| invalid("unterminated ECO string"))?;
        Ok(&bytes[..n])
    }

    pub fn parse(bytes: &[u8]) -> Result<Self> {
        let mut input = bytes;
        if bytes.len() > MAX_IMAGE || &take(&mut input)? != b"ECO\0" || word(&mut input)? != 2 {
            return Err(invalid("invalid or unsupported ECO image"));
        }
        let variables_size = word(&mut input)?;
        // The first two words are the current state and the loop budget.
        if !(8..=65536).contains(&variables_size) || !variables_size.is_multiple_of(4) {
            return Err(invalid("invalid ECO variable size"));
        }
        let strings = block(&mut input, 1)?;
        let string_sites = offsets(&mut input)?;
        let mut calls = block(&mut input, 8)?;
        let states = offsets(&mut input)?;
        let mut slots = block(&mut input, 20)?;
        let events = offsets(&mut input)?;
        let mut code = block(&mut input, 1)?.to_vec();
        if states.is_empty() || !input.is_empty() {
            return Err(invalid("missing ECO states or trailing bytes"));
        }

        // Unit scripts have the largest handler table, missions the most events.
        if slots.len() / 20 > 139 || events.len() > 22 {
            return Err(invalid("oversized ECO dispatch table"));
        }
        let mut handlers = Vec::new();
        while !slots.is_empty() {
            handlers.push(word(&mut slots)?);
            let descriptor = word(&mut slots)?;
            if descriptor != 0 {
                validate_descriptor(strings, descriptor, variables_size)?;
            }
            if take::<12>(&mut slots)? != [0; 12] {
                return Err(invalid("nonzero reserved ECO handler words"));
            }
        }
        for &start in states.iter().chain(&handlers).chain(&events) {
            if start as usize >= code.len() {
                return Err(invalid("ECO entry outside code"));
            }
        }

        // Validate each instruction before patching. Sites from either table
        // must never overwrite each other or a call's opcode.
        let mut occupied = vec![false; code.len()];
        let mut claim = |site: u32| -> Result<usize> {
            let i = site as usize;
            if i == 0
                || i > occupied.len().saturating_sub(4)
                || occupied[i - 1..i + 4].contains(&true)
            {
                return Err(invalid("invalid or overlapping ECO relocation"));
            }
            occupied[i - 1..i + 4].fill(true);
            Ok(i)
        };
        let mut links = BTreeMap::new();
        while !calls.is_empty() {
            let site = word(&mut calls)?;
            let index = word(&mut calls)?;
            let i = claim(site)?;
            if code[i - 1] != 0xe8 || native_args(index).is_none() {
                return Err(invalid("invalid ECO native call"));
            }
            links.insert(site, index);
        }

        // Descriptors also live in the text block. Only bound string data by
        // the final terminator, without rescanning it for every reference.
        let end = strings.iter().rposition(|&b| b == 0);
        for &site in &string_sites {
            let i = claim(site)?;
            if !matches!(code[i - 1], 0xb8..=0xbf | 0x68) {
                return Err(invalid("invalid ECO string instruction"));
            }
            let offset = word(&mut &code[i..])?;
            if end.is_none_or(|last| offset as usize > last) {
                return Err(invalid("invalid ECO string offset"));
            }
            code[i..i + 4].copy_from_slice(&(TEXTS_AT + offset as i32).to_le_bytes());
        }

        Ok(Self {
            variables_size,
            code,
            links,
            string_sites,
            states,
            events,
            handlers,
            strings: strings.to_vec(),
            id: checksum(bytes),
        })
    }
}

fn validate_descriptor(strings: &[u8], offset: u32, variables_size: u32) -> Result<()> {
    let mut data = strings
        .get(offset as usize..)
        .ok_or_else(|| invalid("ECO descriptor outside text block"))?;
    let count = word(&mut data)?;
    let slot = word(&mut data)?;
    if !slot.is_multiple_of(4) || slot >= variables_size {
        return Err(invalid("ECO option outside variables"));
    }
    let _flags = take::<8>(&mut data)?;
    // A name key and one key for every option. Each key points four
    // bytes before its NUL-terminated string.
    for _ in 0..=count {
        let key = word(&mut data)?;
        if key as usize >= strings.len().saturating_sub(4) {
            return Err(invalid("invalid ECO descriptor key"));
        }
    }
    Ok(())
}

#[cfg(test)]
pub(crate) mod tests {
    use super::*;

    pub(crate) fn fixture() -> Vec<u8> {
        let mut data = b"ECO\0".to_vec();
        for value in [
            2u32,
            8,
            4,
            u32::from_le_bytes(*b"a\0\xff\0"),
            1,
            1, // one text reference
            1,
            6,
            7, // one native site and index
            1,
            0, // first state starts at offset zero
            1,
            10,
            0,
            0,
            0,
            0, // one handler
            1,
            10, // one event
            11, // code size
        ] {
            data.extend(value.to_le_bytes());
        }
        data.extend([0xb8, 2, 0, 0, 0, 0xe8, 0, 0, 0, 0, 0xc3]);
        data
    }

    #[test]
    fn links_text_and_preserves_unlinked_identity_and_dispatch_offsets() {
        let data = fixture();
        let script = Script::parse(&data).unwrap();
        assert_eq!(script.id(), checksum(&data));
        assert_eq!(script.variables_size(), 8);
        assert_eq!(script.states(), [0]);
        assert_eq!(script.handlers(), [10]);
        assert_eq!(script.events(), [10]);
        assert_eq!(script.links().get(&6), Some(&7));
        assert_eq!(script.string_sites(), [1]);
        assert_eq!(script.code()[1..5], (TEXTS_AT + 2).to_le_bytes());
        assert_eq!(script.string(0).unwrap(), b"a");
        assert_eq!(script.string(2).unwrap(), b"\xff");
        assert!(script.string(4).is_err());
        assert!(script.string(u32::MAX).is_err());
    }

    #[test]
    fn rejects_bad_boundaries_and_relocations() {
        let data = fixture();
        for n in 0..data.len() {
            assert!(Script::parse(&data[..n]).is_err());
        }
        for (at, value) in [
            (0, 0),
            (4, 3),
            (8, 4),
            (8, 11),
            (8, 65540),
            (12, u32::MAX),
            (20, u32::MAX),
            (28, u32::MAX),
            (40, u32::MAX),
            (48, u32::MAX),
            (72, u32::MAX),
            (80, u32::MAX),
            (24, 6),
            (24, 11),
            (32, 0),
            (32, 7),
            (36, 1346),
            (44, 11),
            (52, 11),
            (56, 3),
            (60, 1),
            (76, 11),
            (85, 4),
            (85, u32::MAX),
        ] {
            let mut bad = data.clone();
            bad[at..at + 4].copy_from_slice(&value.to_le_bytes());
            assert!(Script::parse(&bad).is_err(), "at {at} with {value}");
        }
        let mut bad = data.clone();
        bad[19] = b'!';
        assert!(Script::parse(&bad).is_err());
        let mut bad = data.clone();
        bad[28] = 2;
        bad.splice(40..40, data[32..40].iter().copied());
        assert!(Script::parse(&bad).is_err());
        let mut extra = data;
        extra.push(0);
        assert!(Script::parse(&extra).is_err());
    }
}
