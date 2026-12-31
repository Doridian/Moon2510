//! Optional device output. The callback only sees local sound cues and PCM.
//! A busy device drops cues instead of holding up a turn or a redraw.
use super::{Cues, Result, load_mixer, mix::Mixer};
use crate::display::presentation_time;
use cpal::{
    Device, FromSample, SampleFormat, SizedSample, Stream, StreamConfig,
    traits::{DeviceTrait, HostTrait, StreamTrait},
};
use std::{
    path::Path,
    sync::{
        Arc,
        atomic::{AtomicBool, AtomicU8, Ordering},
        mpsc::{Receiver, SyncSender, sync_channel},
    },
    time::{Duration, Instant},
};

type Batch = (Instant, Cues);

pub(in crate::display) struct Live {
    _stream: Stream,
    queue: SyncSender<Batch>,
    error: Arc<AtomicBool>,
    lost: Arc<AtomicBool>,
    requested: Arc<AtomicBool>,
    volume: Arc<AtomicU8>,
    startup: Option<Instant>,
}

impl Live {
    pub(in crate::display) fn open(dir: &Path) -> Result<Self> {
        Self::connect(load_mixer(dir)?)
    }

    pub(in crate::display) fn volume(&self) -> u8 {
        self.volume.load(Ordering::Relaxed)
    }

    pub(in crate::display) fn set_volume(&self, percent: u8) {
        self.volume.store(percent.min(100), Ordering::Relaxed);
    }

    fn connect(mixer: Mixer) -> Result<Self> {
        let device = cpal::default_host()
            .default_output_device()
            .ok_or("no output device")?;
        let default = device.default_output_config()?;
        #[cfg(test)]
        eprintln!("Selected audio output: {default:?}");
        let config = default.config();
        if config.channels == 0 || !(8_000..=192_000).contains(&config.sample_rate) {
            return Err("unsupported device channel count or sample rate".into());
        }
        match default.sample_format() {
            SampleFormat::F32 => Self::start::<f32>(&device, config, mixer),
            SampleFormat::F64 => Self::start::<f64>(&device, config, mixer),
            SampleFormat::I16 => Self::start::<i16>(&device, config, mixer),
            SampleFormat::I24 => Self::start::<cpal::I24>(&device, config, mixer),
            SampleFormat::U16 => Self::start::<u16>(&device, config, mixer),
            SampleFormat::I32 => Self::start::<i32>(&device, config, mixer),
            format => Err(format!("unsupported output format {format:?}").into()),
        }
    }

    fn start<T: SizedSample + FromSample<i16>>(
        device: &Device,
        config: StreamConfig,
        mut mixer: Mixer,
    ) -> Result<Self> {
        // At most one displayed tick can be waiting for the next callback.
        let (queue, incoming) = sync_channel(1);
        let error = Arc::new(AtomicBool::new(false));
        let report = Arc::clone(&error);
        let lost = Arc::new(AtomicBool::new(false));
        let gone = Arc::clone(&lost);
        let requested = Arc::new(AtomicBool::new(false));
        let started = Arc::clone(&requested);
        let volume = Arc::new(AtomicU8::new(100));
        let level = Arc::clone(&volume);
        let channels = usize::from(config.channels);
        let hz = config.sample_rate;
        let stream = device.build_output_stream(
            config,
            move |output: &mut [T], _| {
                started.store(true, Ordering::Relaxed);
                render(
                    &mut mixer,
                    &incoming,
                    output,
                    channels,
                    hz,
                    presentation_time(),
                    level.load(Ordering::Relaxed),
                );
            },
            move |error: cpal::Error| {
                if needs_new_stream(error.kind()) {
                    gone.store(true, Ordering::Relaxed);
                } else {
                    report.store(true, Ordering::Relaxed);
                }
            },
            None,
        )?;
        stream.play()?;
        Ok(Self {
            _stream: stream,
            queue,
            error,
            lost,
            requested,
            volume,
            startup: Some(presentation_time()),
        })
    }

    /// The device was unplugged or changed its format. This stream stays
    /// silent, so replace it with a new one on the current default device.
    pub(super) fn lost(&self) -> bool {
        self.lost.load(Ordering::Relaxed)
    }

    pub(super) fn send(&mut self, cues: Cues) {
        // Some drivers accept play() and then never request a buffer.
        // Check from the window without waiting for the device to wake.
        if let Some(start) = self.startup {
            if self.requested.load(Ordering::Relaxed) {
                self.startup = None;
            } else if start.elapsed() >= Duration::from_secs(3) {
                eprintln!("Sound device has not started requesting samples");
                self.startup = None;
            }
        }
        if self.error.swap(false, Ordering::Relaxed) {
            eprintln!("Sound device reported a playback error");
        }
        if cues.events().next().is_some() {
            let _ = self.queue.try_send((presentation_time(), cues));
        }
    }
}

// Dropouts and rerouted streams go on playing. Replacing the stream for
// each of them would only add more gaps.
fn needs_new_stream(kind: cpal::ErrorKind) -> bool {
    matches!(
        kind,
        cpal::ErrorKind::DeviceNotAvailable
            | cpal::ErrorKind::HostUnavailable
            | cpal::ErrorKind::StreamInvalidated
    )
}

fn render<T: SizedSample + FromSample<i16>>(
    mixer: &mut Mixer,
    incoming: &Receiver<Batch>,
    output: &mut [T],
    channels: usize,
    hz: u32,
    now: Instant,
    percent: u8,
) {
    if let Ok((sent, cues)) = incoming.try_recv()
        && now.saturating_duration_since(sent) < Duration::from_millis(150)
    {
        for (sound, pan) in cues.events() {
            mixer.play(sound, pan);
        }
    }
    // One level per callback. Scale signed PCM before device conversion
    // so unsigned silence stays centered. Muting still advances every voice.
    let sample = |value: i32| T::from_sample((value * i32::from(percent) / 100) as i16);
    let mut frames = output.chunks_exact_mut(channels);
    for frame in &mut frames {
        let [left, right] = mixer.next_frame(hz);
        if channels == 1 {
            frame[0] = sample((i32::from(left) + i32::from(right)) / 2);
        } else {
            frame[0] = sample(i32::from(left));
            frame[1] = sample(i32::from(right));
            frame[2..].fill(T::EQUILIBRIUM);
        }
    }
    frames.into_remainder().fill(T::EQUILIBRIUM);
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    #[ignore = "requires a working local output device or ALSA null sink"]
    fn silent_output_device_consumes_cues() -> Result<()> {
        let live = Live::connect(Mixer::new(std::array::from_fn(|_| vec![0; 16])))?;
        assert_eq!(live.volume(), 100);
        live.set_volume(30);
        assert_eq!(live.volume(), 30);
        live.set_volume(u8::MAX);
        assert_eq!(live.volume(), 100);
        live.set_volume(0);
        let queued = || live.queue.try_send(batch(presentation_time())).is_ok();
        assert!(queued());
        // Only a real callback can free the single slot. No audible samples.
        for _ in 0..250 {
            std::thread::sleep(Duration::from_millis(20));
            if queued() {
                return Ok(());
            }
        }
        Err("audio callback never consumed the silent cue".into())
    }

    #[test]
    fn only_a_dead_stream_is_replaced() {
        use cpal::ErrorKind::*;
        for kind in [DeviceNotAvailable, HostUnavailable, StreamInvalidated] {
            assert!(needs_new_stream(kind), "{kind:?}");
        }
        for kind in [DeviceBusy, DeviceChanged, RealtimeDenied, Xrun] {
            assert!(!needs_new_stream(kind), "{kind:?}");
        }
    }

    fn sample() -> Mixer {
        Mixer::new(std::array::from_fn(|_| vec![8192; 4]))
    }

    fn batch(when: Instant) -> Batch {
        let mut cues = Cues::default();
        cues.insert(0, 0.);
        (when, cues)
    }

    #[test]
    fn callbacks_preserve_pan_and_silence_across_buffers() {
        let mut mixer = sample();
        let (tx, rx) = sync_channel(1);
        let now = presentation_time();
        tx.try_send(batch(now)).unwrap();
        assert!(tx.try_send(batch(now)).is_err());
        let mut first = [1i16; 13];
        render(&mut mixer, &rx, &mut first, 6, 44_100, now, 100);
        assert_eq!(first, [4096, 0, 0, 0, 0, 0, 4096, 0, 0, 0, 0, 0, 0]);
        let mut tail = [1f32; 7];
        render(&mut mixer, &rx, &mut tail, 1, 44_100, now, 100);
        assert_eq!(tail, [0.0625, 0.0625, 0.0625, 0.0625, 0.0625, 0.03125, 0.]);
    }

    #[test]
    fn changing_volume_preserves_pan_and_scales_the_mono_downmix() {
        let mut mixer = Mixer::new(std::array::from_fn(|_| vec![8192, -8192, -8192, 8192]));
        mixer.play(0, 0.5);
        let (_tx, rx) = sync_channel(1);
        let now = presentation_time();
        let mut stereo = [0i16; 4];
        render(&mut mixer, &rx, &mut stereo, 2, 22_050, now, 50);
        assert_eq!(stereo, [512, 1536, -512, -1536]);
        let mut mono = [0i16; 2];
        render(&mut mixer, &rx, &mut mono, 1, 22_050, now, 25);
        assert_eq!(mono, [-512, 512]);
    }

    #[test]
    fn muted_unsigned_output_consumes_the_cue_before_unmute() {
        let mut mixer = sample();
        let (tx, rx) = sync_channel(1);
        let now = presentation_time();
        tx.try_send(batch(now)).unwrap();
        let mut stereo = [0u16; 9];
        render(&mut mixer, &rx, &mut stereo, 2, 22_050, now, 0);
        assert_eq!(stereo, [32768; 9]);
        tx.try_send(batch(now)).unwrap();
        render(&mut mixer, &rx, &mut stereo, 2, 22_050, now, 100);
        assert_eq!(
            stereo,
            [
                36864, 32768, 36864, 32768, 36864, 32768, 36864, 32768, 32768
            ]
        );
    }

    #[test]
    fn full_volume_preserves_signed_extremes() {
        let mut mixer = Mixer::new(std::array::from_fn(|_| vec![i16::MIN, i16::MAX]));
        for _ in 0..4 {
            mixer.play(0, 0.);
        }
        let (_tx, rx) = sync_channel(1);
        let mut stereo = [0i16; 4];
        render(
            &mut mixer,
            &rx,
            &mut stereo,
            2,
            22_050,
            presentation_time(),
            100,
        );
        assert_eq!(stereo, [i16::MIN, i16::MIN, i16::MAX, i16::MAX]);
    }

    #[test]
    fn device_stall_and_disconnected_sender_leave_unsigned_silence() {
        let mut mixer = sample();
        let (tx, rx) = sync_channel(1);
        let now = presentation_time();
        tx.try_send(batch(now)).unwrap();
        drop(tx);
        for _ in 0..2 {
            let mut buffer = [0u16; 11];
            render(
                &mut mixer,
                &rx,
                &mut buffer,
                2,
                48_000,
                now + Duration::from_millis(150),
                100,
            );
            assert_eq!(buffer, [32768; 11]);
        }
    }
}
