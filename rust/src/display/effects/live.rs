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
        atomic::{AtomicBool, Ordering},
        mpsc::{Receiver, SyncSender, sync_channel},
    },
    time::{Duration, Instant},
};

type Batch = (Instant, Cues);

pub(in crate::display) struct Live {
    _stream: Stream,
    queue: SyncSender<Batch>,
    error: Arc<AtomicBool>,
    requested: Arc<AtomicBool>,
    startup: Option<Instant>,
}

impl Live {
    pub(in crate::display) fn open(dir: &Path) -> Result<Self> {
        Self::connect(load_mixer(dir)?)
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
        let requested = Arc::new(AtomicBool::new(false));
        let started = Arc::clone(&requested);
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
                );
            },
            move |_| report.store(true, Ordering::Relaxed),
            None,
        )?;
        stream.play()?;
        Ok(Self {
            _stream: stream,
            queue,
            error,
            requested,
            startup: Some(presentation_time()),
        })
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

fn render<T: SizedSample + FromSample<i16>>(
    mixer: &mut Mixer,
    incoming: &Receiver<Batch>,
    output: &mut [T],
    channels: usize,
    hz: u32,
    now: Instant,
) {
    if let Ok((sent, cues)) = incoming.try_recv()
        && now.saturating_duration_since(sent) < Duration::from_millis(150)
    {
        for (sound, pan) in cues.events() {
            mixer.play(sound, pan);
        }
    }
    let mut frames = output.chunks_exact_mut(channels);
    for frame in &mut frames {
        let [left, right] = mixer.next_frame(hz);
        if channels == 1 {
            frame[0] = T::from_sample(((i32::from(left) + i32::from(right)) / 2) as i16);
        } else {
            frame[0] = T::from_sample(left);
            frame[1] = T::from_sample(right);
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
        render(&mut mixer, &rx, &mut first, 6, 44_100, now);
        assert_eq!(first, [4096, 0, 0, 0, 0, 0, 4096, 0, 0, 0, 0, 0, 0]);
        let mut tail = [1f32; 7];
        render(&mut mixer, &rx, &mut tail, 1, 44_100, now);
        assert_eq!(tail, [0.0625, 0.0625, 0.0625, 0.0625, 0.0625, 0.03125, 0.]);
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
            );
            assert_eq!(buffer, [32768; 11]);
        }
    }
}
