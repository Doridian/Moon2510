//! Live effects and replay export share a mono-to-stereo resampler.
//! Replay uses 2,205 frames per tick, so a tick can begin halfway
//! between two source samples.
use moon2510::world::TICKS_PER_SECOND;
use std::io::{self, Write};

const SOURCE_RATE: u32 = 22_050;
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
    // Source position is index + phase / output rate. Each cue starts
    // at phase zero regardless of other voices or callback boundaries.
    index: usize,
    phase: u32,
    gain: [i32; 2],
}

// Keep interpolation and pan at full precision until all voices have
// contributed. At 44.1 kHz the weights are whole or half samples, exactly
// reproducing the replay mix. Even 32 voices at 192 kHz fit in i64.
fn pcm(sample: i64, hz: u32) -> i16 {
    let divisor = i64::from(hz) * i64::from(4 * CENTER);
    (sample / divisor).clamp(i16::MIN.into(), i16::MAX.into()) as i16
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
            index: 0,
            phase: 0,
            gain: [CENTER - pan, CENTER + pan],
        });
    }

    fn mix(&mut self, hz: u32, frames: &mut [[i64; 2]]) {
        self.voices.retain_mut(|voice| {
            let mono = &self.sounds[voice.sound];
            for frame in &mut *frames {
                // Fade the last sample toward silence over its full period.
                let a = i64::from(mono[voice.index]);
                let b = i64::from(mono.get(voice.index + 1).copied().unwrap_or_default());
                let value = a * i64::from(hz) + (b - a) * i64::from(voice.phase);
                frame[0] += value * i64::from(voice.gain[0]);
                frame[1] += value * i64::from(voice.gain[1]);
                voice.phase += SOURCE_RATE;
                voice.index += (voice.phase / hz) as usize;
                voice.phase %= hz;
                if voice.index >= mono.len() {
                    return false;
                }
            }
            true
        });
    }

    /// Use a dedicated mixer at one device rate for the life of the stream.
    #[cfg(feature = "sound")]
    pub(super) fn next_frame(&mut self, hz: u32) -> [i16; 2] {
        if !(8_000..=192_000).contains(&hz) || self.voices.is_empty() {
            return [0; 2];
        }
        let mut frame = [0; 2];
        self.mix(hz, std::slice::from_mut(&mut frame));
        frame.map(|sample| pcm(sample, hz))
    }

    pub(super) fn tick(&mut self, out: &mut impl Write) -> io::Result<()> {
        let mut mix = [[0i64; 2]; FRAMES];
        self.mix(RATE, &mut mix);
        let mut bytes = [0u8; BYTES];
        for (&sample, dst) in mix.iter().flatten().zip(bytes.as_chunks_mut::<2>().0) {
            *dst = pcm(sample, RATE).to_le_bytes();
        }
        out.write_all(&bytes)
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

    #[cfg(feature = "sound")]
    #[test]
    fn live_frames_match_replay_bytes_across_staggered_starts() -> io::Result<()> {
        let mut sounds: [Vec<i16>; 5] = Default::default();
        sounds[0] = [i16::MAX, i16::MIN, 127, -9].repeat(600);
        sounds[1] = vec![-9001, 8500, -2401];
        let mut export = Mixer::new(sounds.clone());
        let mut live = Mixer::new(sounds);
        let mut out = Vec::new();
        for (sound, pan) in [(0, -0.25), (1, 1.), (1, 0.)] {
            out.clear();
            export.play(sound, pan);
            live.play(sound, pan);
            export.tick(&mut out)?;
            for i in 0..FRAMES {
                assert_eq!(live.next_frame(RATE), frame(&out, i));
            }
            if sound == 0 {
                // Original half-sample PCM rounds signed sums toward zero.
                let expected = [
                    [10239, 6143],
                    [0, 0],
                    [-10240, -6144],
                    [-5100, -3060],
                    [39, 23],
                    [18, 11],
                    [-2, -1],
                    [5118, 3071],
                ];
                for (i, sample) in expected.into_iter().enumerate() {
                    assert_eq!(frame(&out, i), sample);
                }
            }
        }
        assert!(live.voices.is_empty() && export.voices.is_empty());
        Ok(())
    }

    #[cfg(feature = "sound")]
    #[test]
    fn live_48k_interpolates_to_silence_at_the_exact_end() {
        // 147 mono samples span exactly 320 device frames.
        let mut sounds: [Vec<i16>; 5] = Default::default();
        sounds[0] = vec![16_000; 147];
        sounds[0][0] = 0;
        let mut mixer = Mixer::new(sounds);
        mixer.play(0, 1.);
        for n in 0..320 {
            let right = match n {
                0 => 0,
                1 | 319 => 3675,
                2 | 318 => 7350,
                _ => 8000,
            };
            assert_eq!(mixer.voices.len(), 1);
            assert_eq!(mixer.next_frame(48_000), [0, right]);
        }
        assert!(mixer.voices.is_empty());
        assert_eq!(mixer.next_frame(48_000), [0, 0]);
    }

    #[cfg(feature = "sound")]
    #[test]
    fn live_mixer_reuses_bounded_slots_at_low_and_high_rates() {
        for hz in [8_000, 22_050, 44_101, 192_000] {
            let mut sounds: [Vec<i16>; 5] = Default::default();
            sounds[0] = vec![i16::MIN; 7];
            sounds[1] = vec![12_000];
            let mut mixer = Mixer::new(sounds);
            let storage = mixer.voices.as_ptr();
            for _ in 0..LIMIT {
                mixer.play(0, -1.);
            }
            mixer.play(1, 1.);
            assert_eq!(mixer.voices.len(), LIMIT);
            assert_eq!(mixer.next_frame(hz), [i16::MIN, 0]);
            for _ in 1..(7 * hz).div_ceil(SOURCE_RATE) {
                assert_eq!(mixer.voices.len(), LIMIT);
                assert_eq!(mixer.next_frame(hz)[1], 0);
            }
            assert!(mixer.voices.is_empty());
            mixer.play(1, 0.5);
            assert_eq!(mixer.next_frame(hz), [1500, 4500]);
            assert_eq!(mixer.voices.as_ptr(), storage);
        }
    }
}
