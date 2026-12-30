//! Read a single local combat effect. WPK counts and entry words follow
//! docs/FORMATS.md. Their playback semantics are unknown, so use entry zero.
use crate::Result;
use moon2510::archive::Archive;

pub(super) fn load(archive: &Archive, stem: &str) -> Result<Vec<i16>> {
    let pack = archive.effect_pack(stem)?;
    let path = first_effect(&pack)?;
    decode(&archive.effect_wave(path)?)
}

fn take<'a>(bytes: &mut &'a [u8], n: usize) -> Result<&'a [u8]> {
    bytes
        .split_off(..n)
        .ok_or_else(|| "truncated sound effect".into())
}

fn word(bytes: &mut &[u8]) -> Result<u32> {
    Ok(u32::from_le_bytes(take(bytes, 4)?.try_into()?))
}

fn first_effect(mut bytes: &[u8]) -> Result<&str> {
    if take(&mut bytes, 4)? != b"WPK\0" || word(&mut bytes)? != 0 {
        return Err("unsupported sound pack".into());
    }
    let mut count = 0u64;
    for _ in 0..3 {
        count += u64::from(word(&mut bytes)?);
    }
    let size = word(&mut bytes)? as usize;
    if size != bytes.len() || count == 0 || count > (size / 6) as u64 {
        return Err("invalid sound pack size or count".into());
    }
    let mut first: &[u8] = &[];
    for i in 0..count {
        let _ = word(&mut bytes)?;
        let end = bytes
            .iter()
            .position(|&b| b == 0)
            .ok_or("unterminated sound path")?;
        if end == 0 {
            return Err("empty sound path".into());
        }
        if i == 0 {
            first = &bytes[..end];
        }
        bytes = &bytes[end + 1..];
    }
    if !bytes.is_empty() {
        return Err("extra sound pack entries".into());
    }
    let path = std::str::from_utf8(first)?;
    let (folder, file) = path
        .split_once(['\\', '/'])
        .ok_or("missing effect folder")?;
    let (name, ext) = file.split_once('.').ok_or("missing effect extension")?;
    if !(folder.eq_ignore_ascii_case("SHT") || folder.eq_ignore_ascii_case("EXPL"))
        || name.is_empty()
        || !name
            .bytes()
            .all(|b| b.is_ascii_alphanumeric() || matches!(b, b'_' | b'-'))
        || !ext.eq_ignore_ascii_case("wav")
    {
        return Err("invalid combat effect path".into());
    }
    Ok(path)
}

fn pcm_format(mut fmt: &[u8]) -> Result<()> {
    // PCM tag, channels, samples/s, bytes/s, block alignment and sample bits.
    let short =
        |buf: &mut &[u8]| -> Result<u16> { Ok(u16::from_le_bytes(take(buf, 2)?.try_into()?)) };
    let format = (
        short(&mut fmt)?,
        short(&mut fmt)?,
        word(&mut fmt)?,
        word(&mut fmt)?,
        short(&mut fmt)?,
        short(&mut fmt)?,
    );
    if format != (1, 1, 22_050, 44_100, 2, 16) || !matches!(fmt, [] | [0, 0]) {
        return Err("expected mono PCM16 at 22050 Hz".into());
    }
    Ok(())
}

fn decode(mut bytes: &[u8]) -> Result<Vec<i16>> {
    if take(&mut bytes, 4)? != b"RIFF" {
        return Err("expected RIFF sound".into());
    }
    let size = word(&mut bytes)? as usize;
    if size != bytes.len() || take(&mut bytes, 4)? != b"WAVE" {
        return Err("invalid WAVE header".into());
    }
    let mut formatted = false;
    let mut samples = None;
    while !bytes.is_empty() {
        let id = take(&mut bytes, 4)?;
        let len = word(&mut bytes)? as usize;
        let chunk = take(&mut bytes, len)?;
        if !len.is_multiple_of(2) {
            take(&mut bytes, 1)?;
        }
        match id {
            b"fmt " if !formatted => {
                pcm_format(chunk)?;
                formatted = true;
            }
            b"data" if formatted && samples.is_none() => {
                // Bound decoded storage even if the archive limit changes.
                if !(2..=2 * 1024 * 1024).contains(&len) || !len.is_multiple_of(2) {
                    return Err("invalid PCM sample length".into());
                }
                samples = Some(chunk);
            }
            b"fmt " | b"data" => return Err("duplicate or misplaced WAVE chunk".into()),
            _ => {}
        }
    }
    let data = samples.ok_or("missing WAVE samples")?;
    Ok(data
        .as_chunks::<2>()
        .0
        .iter()
        .copied()
        .map(i16::from_le_bytes)
        .collect())
}

#[cfg(test)]
mod tests {
    use super::*;

    fn pack(counts: [u32; 3], paths: &[&str]) -> Vec<u8> {
        let mut bytes = b"WPK\0\0\0\0\0".to_vec();
        for n in counts {
            bytes.extend(n.to_le_bytes());
        }
        bytes.extend([0; 4]);
        for path in paths {
            bytes.extend(100u32.to_le_bytes());
            bytes.extend(path.as_bytes());
            bytes.push(0);
        }
        let size = (bytes.len() - 24) as u32;
        bytes[20..24].copy_from_slice(&size.to_le_bytes());
        bytes
    }

    #[test]
    fn validate_the_entire_pack_before_selecting_the_first_entry() -> Result<()> {
        let paths = [r"SHT\Laser_1.WAV", "EXPL/pop.wav", r"SHT\shot2.wav"];
        let valid = pack([1, 1, 1], &paths);
        assert_eq!(first_effect(&valid)?, paths[0]);
        assert_eq!(first_effect(&pack([0, 1, 0], &paths[1..2]))?, paths[1]);
        for offset in [0, 4, 20, valid.len() - 1] {
            let mut invalid = valid.clone();
            invalid[offset] ^= 1;
            assert!(first_effect(&invalid).is_err());
        }
        for counts in [[0; 3], [1, 0, 1], [2, 1, 1], [u32::MAX, 3, 1]] {
            assert!(first_effect(&pack(counts, &paths)).is_err());
        }
        for end in 0..valid.len() {
            assert!(first_effect(&valid[..end]).is_err());
        }
        Ok(())
    }

    #[test]
    fn first_sound_must_be_a_simple_local_combat_effect() {
        for path in [
            "",
            "song.wav",
            "Music/song.wav",
            "../SHT/fire.wav",
            "SHT/../song.wav",
            r"\EXPL\boom.wav",
            "EXPL/a/b.wav",
            "SHT/.wav",
            "SHT/file.wav.bak",
            "SHT/file.mp3",
            "EXPL/c:foo.wav",
            "SHT/name\n.wav",
        ] {
            assert!(first_effect(&pack([1, 0, 0], &[path])).is_err(), "{path:?}");
        }
    }

    const PCM: &[u8] = &[1, 0, 1, 0, 0x22, 0x56, 0, 0, 0x44, 0xac, 0, 0, 2, 0, 16, 0];
    const DATA: &[u8] = &[0, 128, 255, 255, 0, 0, 255, 127];

    fn wave(chunks: &[(&[u8; 4], &[u8])]) -> Vec<u8> {
        let mut bytes = b"RIFF\0\0\0\0WAVE".to_vec();
        for &(id, data) in chunks {
            bytes.extend(id);
            bytes.extend((data.len() as u32).to_le_bytes());
            bytes.extend(data);
            if !data.len().is_multiple_of(2) {
                bytes.push(0);
            }
        }
        set_riff_size(&mut bytes);
        bytes
    }

    fn set_riff_size(bytes: &mut [u8]) {
        let size = (bytes.len() - 8) as u32;
        bytes[4..8].copy_from_slice(&size.to_le_bytes());
    }

    #[test]
    fn pcm_samples_are_signed_little_endian_and_metadata_is_padded() -> Result<()> {
        let extended = [PCM, &[0, 0]].concat();
        for fmt in [PCM, &extended] {
            let valid = wave(&[
                (b"JUNK", &[1]),
                (b"fmt ", fmt),
                (b"data", DATA),
                (b"LIST", &[1, 2, 3]),
            ]);
            assert_eq!(decode(&valid)?, [i16::MIN, -1, 0, i16::MAX]);
            let mut truncated = valid;
            truncated.pop();
            set_riff_size(&mut truncated);
            assert!(decode(&truncated).is_err());
        }
        Ok(())
    }

    #[test]
    fn reject_wrong_audio_format_incomplete_chunks_and_duplicate_data() {
        let fmt = (b"fmt ", PCM);
        let data = (b"data", DATA);
        let valid = wave(&[fmt, data]);
        for offset in [0, 4, 8, 16, 20, 22, 24, 28, 32, 34, 40] {
            let mut invalid = valid.clone();
            invalid[offset] ^= 0xff;
            assert!(decode(&invalid).is_err(), "offset {offset}");
        }
        for end in 0..valid.len() {
            assert!(decode(&valid[..end]).is_err());
        }
        for invalid in [
            wave(&[fmt]),
            wave(&[data, fmt]),
            wave(&[fmt, fmt, data]),
            wave(&[fmt, data, data]),
            wave(&[fmt, (b"data", &[])]),
            wave(&[fmt, (b"data", &[1])]),
            wave(&[(b"fmt ", &PCM[..15]), data]),
        ] {
            assert!(decode(&invalid).is_err());
        }
    }

    #[test]
    #[ignore = "requires MOON_WD pointing to the installed WDFiles directory"]
    fn installed_first_shot_and_explosion_effects_decode() -> Result<()> {
        let data = crate::archive(std::env::var("MOON_WD")?)?;
        for stem in ["SHT_CH", "SHT_HL", "SHT_ARTILLERY", "EXP_BB", "EXP_FS_G"] {
            assert!(!load(&data, stem)?.is_empty(), "{stem}");
        }
        Ok(())
    }
}
