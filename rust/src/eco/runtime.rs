//! The state and event boundary in src/script.cpp. Script state and the
//! effects of a host call are committed together, only after a valid return.
use super::{Script, machine, native_args};
use crate::session::{checksum, invalid, take};
use std::io;

/// A clone is a private transaction. Keep changes in the supplied value
/// until execution succeeds. Do not perform external I/O in a callback.
pub trait Natives: Clone {
    fn call(&mut self, index: u32, args: &[i32], variables: &mut [i32]) -> io::Result<i32>;
}

#[derive(Clone)]
pub struct Instance<'s> {
    script: &'s Script,
    owner: i32,
    wait: u32,
    words: Vec<i32>,
}

impl<'s> Instance<'s> {
    pub fn new(script: &'s Script, owner: i32) -> io::Result<Self> {
        if script.variables_size < 8
            || script.variables_size > 65536
            || !script.variables_size.is_multiple_of(4)
            || script.states.is_empty()
        {
            return Err(invalid("invalid script variables or states"));
        }
        let mut words = vec![0; (script.variables_size / 4) as usize];
        words[1] = if matches!(script.events.len(), 20 | 22) {
            65536
        } else {
            200
        };
        Ok(Self {
            script,
            owner,
            wait: 0,
            words,
        })
    }

    pub fn wait(&self) -> u32 {
        self.wait
    }
    pub fn variables(&self) -> &[i32] {
        &self.words
    }

    fn invoke(&mut self, entry: u32, args: &[i32], host: &mut impl Natives) -> io::Result<i32> {
        let mut effects = host.clone();
        let mut vars = self.words.clone();
        let answer = machine::run(
            self.script,
            entry,
            &mut vars,
            self.owner,
            args,
            &mut |index, stack, words| {
                let count = native_args(index).ok_or_else(|| invalid("unknown native"))?;
                let args = stack
                    .get(..count)
                    .ok_or_else(|| invalid("missing native arguments"))?;
                let value = effects.call(index, args, words)?;
                Ok((count, value))
            },
        )?;
        if self.script.states.get(vars[0] as usize).is_none() || vars[1] != self.words[1] {
            return Err(invalid("invalid next script state or loop budget"));
        }
        self.words = vars;
        *host = effects;
        Ok(answer)
    }

    /// A state that returns N sleeps through the next N ticks. Events run
    /// independently during that wait and can change which state wakes up.
    pub fn tick(&mut self, host: &mut impl Natives) -> io::Result<()> {
        if self.wait != 0 {
            self.wait -= 1;
        } else {
            let entry = self.script.states[self.words[0] as usize];
            self.wait = self.invoke(entry, &[], host)?.max(0) as u32;
        }
        Ok(())
    }

    /// Mission::tick (src/script.cpp) checks each timer after the state.
    /// Read the period afresh as an earlier event can cancel a later one.
    /// The caller stages the entire tick, including state and host effects.
    pub(super) fn mission_timers<H: Natives>(
        &mut self,
        host: &mut H,
        tick: u64,
        periods: fn(&H) -> &[u32],
    ) -> io::Result<()> {
        for i in 0..periods(host).len() {
            let period = u64::from(periods(host)[i]);
            if period != 0 && tick.is_multiple_of(period) {
                self.event(i, &[], host)?;
            }
        }
        Ok(())
    }

    pub fn event(
        &mut self,
        event: usize,
        args: &[i32],
        host: &mut impl Natives,
    ) -> io::Result<i32> {
        let &entry = self
            .script
            .events
            .get(event)
            .ok_or_else(|| invalid("unknown event"))?;
        let count = match self.script.events.len() {
            22 => [
                0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 1, 1, 0, 4, 4, 4, 4, 4, 4, 4, 4,
            ][event],
            20 => [1, 2, 2, 3, 0, 0, 0, 0, 0, 0, 0, 0, 4, 4, 4, 4, 4, 4, 4, 4][event],
            9 => [0, 1, 1, 2, 2, 1, 0, 0, 0][event],
            _ => return Err(invalid("unsupported script events")),
        };
        if args.len() != count {
            return Err(invalid("wrong event argument count"));
        }
        if entry == 0 {
            return Ok(0);
        }
        self.invoke(entry, args, host)
    }

    /// Script bytes stay on the player's machine. Check the identity and
    /// owning object against the caller's inputs before restoring any state.
    pub fn save(&self) -> Vec<u8> {
        let mut bytes = Vec::from(*b"M25E\x01");
        bytes.extend(self.script.id().to_le_bytes());
        bytes.extend(self.owner.to_le_bytes());
        bytes.extend(self.wait.to_le_bytes());
        for word in &self.words {
            bytes.extend(word.to_le_bytes());
        }
        bytes.extend(checksum(&bytes).to_le_bytes());
        bytes
    }

    pub fn restore(script: &'s Script, owner: i32, bytes: &[u8]) -> io::Result<Self> {
        let mut game = Self::new(script, owner)?;
        let (mut data, sum) = bytes
            .split_last_chunk::<8>()
            .ok_or_else(|| invalid("short ECO state"))?;
        if checksum(data) != u64::from_le_bytes(*sum)
            || &take(&mut data)? != b"M25E\x01"
            || u64::from_le_bytes(take(&mut data)?) != script.id()
            || i32::from_le_bytes(take(&mut data)?) != owner
        {
            return Err(invalid("damaged or mismatched ECO state"));
        }
        game.wait = u32::from_le_bytes(take(&mut data)?);
        let budget = game.words[1];
        for var in &mut game.words {
            *var = i32::from_le_bytes(take(&mut data)?);
        }
        if !data.is_empty()
            || game.wait > i32::MAX as u32
            || script.states.get(game.words[0] as usize).is_none()
            || game.words[1] != budget
        {
            return Err(invalid("invalid ECO state"));
        }
        Ok(game)
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[derive(Clone, Default)]
    struct Counter {
        calls: usize,
        fail: bool,
    }

    impl Natives for Counter {
        fn call(&mut self, index: u32, args: &[i32], vars: &mut [i32]) -> io::Result<i32> {
            assert_eq!(index, 542);
            assert_eq!(args, [7]);
            self.calls += 1;
            vars[2] += 1;
            if self.fail {
                return Err(invalid("unsupported callback"));
            }
            Ok(2)
        }
    }

    fn script() -> Script {
        // Push 7, call a one-word native, return its two-tick delay.
        let mut code = vec![0xb8, 7, 0, 0, 0, 0x50, 0xe8, 0, 0, 0, 0, 0xc3];
        let mut events = vec![0; 22];
        events[1] = code.len() as u32;
        code.extend_from_within(..);
        Script {
            code,
            variables_size: 12,
            states: vec![0],
            links: [(7, 542), (19, 542)].into(),
            events,
            id: 13,
            ..Script::default()
        }
    }

    #[test]
    fn event_during_wait_and_resume_keep_the_same_wake_tick() {
        let s = script();
        let mut host = Counter::default();
        let mut x = Instance::new(&s, 8).unwrap();
        x.tick(&mut host).unwrap();
        assert_eq!(x.wait(), 2);
        assert_eq!(x.event(1, &[], &mut host).unwrap(), 2);
        assert_eq!(x.wait(), 2);
        assert!(x.event(11, &[], &mut host).is_err());
        assert_eq!(x.event(11, &[1], &mut host).unwrap(), 0);
        let bytes = x.save();
        assert!(Instance::restore(&s, 9, &bytes).is_err());
        let mut changed = s.clone();
        changed.id += 1;
        assert!(Instance::restore(&changed, 8, &bytes).is_err());
        for n in 0..bytes.len() {
            assert!(Instance::restore(&s, 8, &bytes[..n]).is_err());
        }
        let mut x = Instance::restore(&s, 8, &bytes).unwrap();
        for wait in [1, 0, 2] {
            x.tick(&mut host).unwrap();
            assert_eq!(x.wait(), wait);
        }
        assert_eq!(host.calls, 3);
        assert_eq!(x.variables(), [0, 65536, 3]);
    }

    #[test]
    fn failed_native_or_invalid_next_instruction_rolls_back_both_sides() {
        for fail in [true, false] {
            let mut s = script();
            if !fail {
                s.code[11] = 0xff;
            }
            let mut x = Instance::new(&s, 8).unwrap();
            let before = x.save();
            let mut host = Counter { fail, calls: 0 };
            assert!(x.tick(&mut host).is_err());
            assert_eq!(x.save(), before);
            assert_eq!(host.calls, 0);
        }
    }
}
