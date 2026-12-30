//! Replay audio uses the simulation clock. One tick is 2,205 stereo
//! frames, so the next tick can start between two mono input samples.
use moon2510::world::TICKS_PER_SECOND;
use std::io::{self, Write};

const RATE: u32 = 44_100;
const FRAMES: usize = (RATE / TICKS_PER_SECOND) as usize;
const BLOCK: u16 = 4;
const BYTES: usize = FRAMES * BLOCK as usize;
const LIMIT: usize = 32;
const CENTER: i32 = 256;

pub(super) fn header(out: &mut impl Write, ticks: u64) -> io::Result<()> {
    // Both chunk sizes must fit before anything reaches the output stream.
    let bytes = u32::try_from(ticks)
        .ok()
        .and_then(|n| n.checked_mul(BYTES as u32))
        .filter(|&n| n <= u32::MAX - 36)
        .ok_or_else(|| {
            io::Error::new(
                io::ErrorKind::InvalidInput,
                "replay audio exceeds RIFF size limit",
            )
        })?;
    out.write_all(b"RIFF")?;
    out.write_all(&(36 + bytes).to_le_bytes())?;
    out.write_all(b"WAVEfmt ")?;
    out.write_all(&16u32.to_le_bytes())?;
    out.write_all(&1u16.to_le_bytes())?; // PCM
    out.write_all(&2u16.to_le_bytes())?;
    out.write_all(&RATE.to_le_bytes())?;
    out.write_all(&(RATE * u32::from(BLOCK)).to_le_bytes())?;
    out.write_all(&BLOCK.to_le_bytes())?;
    out.write_all(&16u16.to_le_bytes())?;
    out.write_all(b"data")?;
    out.write_all(&bytes.to_le_bytes())
}

struct Voice {
    sound: usize,
    frame: usize,
    gain: [i32; 2],
}

pub(super) struct Mixer {
    sounds: [Vec<i16>; 5],
    voices: Vec<Voice>,
}

impl Mixer {
    pub(super) fn new(sounds: [Vec<i16>; 5]) -> Self {
        Self {
            sounds,
            voices: Vec::with_capacity(LIMIT),
        }
    }

    pub(super) fn play(&mut self, sound: usize, pan: f32) {
        if self.voices.len() == LIMIT || self.sounds.get(sound).is_none_or(Vec::is_empty) {
            return;
        }
        let pan = (pan.clamp(-1., 1.) * CENTER as f32).round() as i32;
        self.voices.push(Voice {
            sound,
            frame: 0,
            gain: [CENTER - pan, CENTER + pan],
        });
    }

    pub(super) fn tick(&mut self, out: &mut impl Write) -> io::Result<()> {
        let mut mix = [[0i32; 2]; FRAMES];
        self.voices.retain_mut(|voice| {
            let mono = &self.sounds[voice.sound];
            for frame in &mut mix {
                let i = voice.frame / 2;
                let Some(&sample) = mono.get(i) else {
                    return false;
                };
                // Keep twice the amplitude until the final division. The
                // last half-step interpolates toward silence.
                let next = if voice.frame.is_multiple_of(2) {
                    sample
                } else {
                    mono.get(i + 1).copied().unwrap_or_default()
                };
                let value = i32::from(sample) + i32::from(next);
                frame[0] += value * voice.gain[0];
                frame[1] += value * voice.gain[1];
                voice.frame += 1;
            }
            voice.frame / 2 < mono.len()
        });
        // Even 32 full-scale voices at maximum pan fit in i32. Leave 6 dB
        // of headroom per voice and saturate only after summing all voices.
        let mut pcm = [0u8; BYTES];
        for (sample, dst) in mix.iter().flatten().zip(pcm.as_chunks_mut::<2>().0) {
            let sample = (sample / (8 * CENTER)).clamp(i16::MIN.into(), i16::MAX.into());
            dst.copy_from_slice(&(sample as i16).to_le_bytes());
        }
        out.write_all(&pcm)
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn frame(data: &[u8], n: usize) -> [i16; 2] {
        [4 * n, 4 * n + 2].map(|i| i16::from_le_bytes([data[i], data[i + 1]]))
    }

    #[test]
    fn one_second_of_silence_matches_the_riff_header() -> io::Result<()> {
        let mut out = Vec::new();
        header(&mut out, 20)?;
        assert_eq!(out.len(), 44);
        assert_eq!(&out[..4], b"RIFF");
        assert_eq!(&out[4..8], &176_436u32.to_le_bytes());
        assert_eq!(&out[8..16], b"WAVEfmt ");
        assert_eq!(&out[16..24], &[16, 0, 0, 0, 1, 0, 2, 0]);
        assert_eq!(&out[24..28], &44_100u32.to_le_bytes());
        assert_eq!(&out[28..32], &176_400u32.to_le_bytes());
        assert_eq!(&out[32..36], &[4, 0, 16, 0]);
        assert_eq!(&out[36..40], b"data");
        assert_eq!(&out[40..44], &176_400u32.to_le_bytes());
        let mut mixer = Mixer::new(Default::default());
        for _ in 0..20 {
            mixer.tick(&mut out)?;
        }
        assert_eq!(out.len(), 44 + 176_400);
        assert!(out[44..].iter().all(|&b| b == 0));
        Ok(())
    }

    #[test]
    fn oversized_audio_writes_no_header() -> io::Result<()> {
        let limit = u64::from(u32::MAX - 36) / 8_820;
        header(&mut io::sink(), limit)?;
        for ticks in [limit + 1, u64::MAX] {
            let mut out = Vec::new();
            let err = header(&mut out, ticks).expect_err("RIFF length overflow");
            assert_eq!(err.kind(), io::ErrorKind::InvalidInput);
            assert!(out.is_empty());
        }
        Ok(())
    }

    #[test]
    fn half_sample_phase_survives_tick_boundary_and_new_voice() -> io::Result<()> {
        let mut sounds: [Vec<i16>; 5] = Default::default();
        sounds[0] = vec![0; 1_102];
        sounds[0].extend([4000, 8000]);
        sounds[4] = vec![-2000];
        let mut mixer = Mixer::new(sounds);
        let mut out = Vec::new();
        mixer.play(0, -1.);
        mixer.tick(&mut out)?;
        assert_eq!(out.len(), 8_820);
        assert_eq!(frame(&out, 2203), [1000, 0]);
        assert_eq!(frame(&out, 2204), [2000, 0]);
        mixer.play(4, 1.);
        mixer.tick(&mut out)?;
        assert_eq!(frame(&out, 2205), [3000, -1000]);
        assert_eq!(frame(&out, 2206), [4000, -500]);
        assert_eq!(frame(&out, 2207), [2000, 0]);
        assert_eq!(frame(&out, 2208), [0, 0]);
        assert!(mixer.voices.is_empty());
        Ok(())
    }

    #[test]
    fn voices_mix_before_clipping_and_reuse_slots_after_playback() -> io::Result<()> {
        let mut sounds: [Vec<i16>; 5] = Default::default();
        sounds[0] = vec![i16::MAX, i16::MIN];
        sounds[1] = vec![-i16::MAX, 12000];
        let mut mixer = Mixer::new(sounds);
        let mut out = Vec::new();
        mixer.play(2, 0.);
        mixer.play(usize::MAX, 0.);
        assert!(mixer.voices.is_empty());
        for _ in 0..40 {
            mixer.play(0, -2.);
        }
        assert_eq!(mixer.voices.len(), 32);
        mixer.tick(&mut out)?;
        assert_eq!(frame(&out, 0), [i16::MAX, 0]);
        assert_eq!(frame(&out, 2), [i16::MIN, 0]);
        out.clear();
        for sound in [0, 1] {
            for _ in 0..12 {
                mixer.play(sound, 0.);
            }
        }
        mixer.tick(&mut out)?;
        assert_eq!(frame(&out, 0), [0, 0]);
        out.clear();
        mixer.play(1, 0.5);
        mixer.tick(&mut out)?;
        assert_eq!(frame(&out, 2), [1500, 4500]);
        Ok(())
    }
}
