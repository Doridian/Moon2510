//! Interpreter for the instruction forms emitted by the ECO compiler
//! (port/runtime/eco_machine.h). Every address is a 32-bit script value.
//! Only a relocation in the parsed link table can invoke the host callback.
#[cfg(test)]
mod tests;

use super::Script;
use crate::session::invalid;
use std::io;

pub const VARIABLES_AT: i32 = 0x7f00_0000;
const STACK_BYTES: i32 = 8192;
const MAX_STEPS: usize = 100_000;
const RETURN: i32 = -1;
const AX: usize = 0;
const DX: usize = 2;
const SP: usize = 4;
const BP: usize = 5;
const SI: usize = 6;

/// Invoke one state or event. The callback receives the available stack
/// words, first argument first, and returns (words consumed, result).
/// A failing call may have written variables or invoked earlier callbacks.
pub fn run(
    script: &Script,
    entry: u32,
    vars: &mut [i32],
    owner: i32,
    args: &[i32],
    native: &mut impl FnMut(u32, &[i32], &mut [i32]) -> io::Result<(usize, i32)>,
) -> io::Result<i32> {
    if args.len() > 16 || script.variables_size as usize != std::mem::size_of_val(vars) {
        return Err(invalid(format!(
            "ECO at {entry:#x}: invalid argument count or variable size"
        )));
    }
    let mut vm = Machine {
        script,
        vars,
        owner,
        pc: entry,
        reg: [0; 8],
        stack: [0; STACK_BYTES as usize / 4],
        less: false,
        equal: false,
    };
    vm.reg[SP] = STACK_BYTES;
    for &arg in args.iter().rev() {
        vm.push(arg)?;
    }
    vm.push(VARIABLES_AT)?;
    vm.push(RETURN)?;
    for _ in 0..MAX_STEPS {
        let at = vm.pc;
        match vm.step(native) {
            Ok(Some(answer)) => return Ok(answer),
            Ok(None) => {}
            Err(e) => return Err(invalid(format!("ECO at {at:#x}: {e}"))),
        }
    }
    Err(invalid(format!(
        "ECO at {:#x}: instruction limit reached",
        vm.pc
    )))
}

struct Machine<'a> {
    script: &'a Script,
    vars: &'a mut [i32],
    owner: i32,
    pc: u32,
    reg: [i32; 8],
    stack: [i32; STACK_BYTES as usize / 4],
    less: bool,
    equal: bool,
}

#[derive(Clone, Copy, Eq, PartialEq)]
enum Place {
    Reg(usize),
    Var(usize),
    Frame(usize),
    Owner,
}

impl Machine<'_> {
    fn read<const N: usize>(&mut self) -> io::Result<[u8; N]> {
        let bytes = self
            .script
            .code
            .get(self.pc as usize..)
            .and_then(|tail| tail.first_chunk::<N>())
            .ok_or_else(|| invalid("outside script code"))?;
        self.pc = self
            .pc
            .checked_add(N as u32)
            .ok_or_else(|| invalid("code offset overflow"))?;
        Ok(*bytes)
    }

    fn byte(&mut self) -> io::Result<u8> {
        Ok(self.read::<1>()?[0])
    }

    fn word(&mut self) -> io::Result<i32> {
        Ok(i32::from_le_bytes(self.read()?))
    }

    // SP is always aligned and within 0..=STACK_BYTES. Only push, pop,
    // argument cleanup, local allocation and frame teardown can change it.
    fn push(&mut self, value: i32) -> io::Result<()> {
        if self.reg[SP] < 4 {
            return Err(invalid("stack overflow"));
        }
        self.reg[SP] -= 4;
        self.stack[self.reg[SP] as usize / 4] = value;
        Ok(())
    }

    fn pop(&mut self) -> io::Result<i32> {
        let value = self
            .stack
            .get(self.reg[SP] as usize / 4)
            .ok_or_else(|| invalid("stack underflow"))?;
        self.reg[SP] += 4;
        Ok(*value)
    }

    fn discard(&mut self, words: usize) -> io::Result<()> {
        if words > (STACK_BYTES - self.reg[SP]) as usize / 4 {
            return Err(invalid("argument cleanup exceeds stack"));
        }
        self.reg[SP] += words as i32 * 4;
        Ok(())
    }

    // Decode only register, [esi + offset] and [ebp + offset] operands.
    fn operand(&mut self) -> io::Result<(usize, Place)> {
        let byte = self.byte()?;
        let field = usize::from(byte >> 3 & 7);
        let base = usize::from(byte & 7);
        let displacement = match byte >> 6 {
            3 => return Ok((field, Place::Reg(base))),
            0 if base == SI => 0,
            1 => i32::from(self.byte()? as i8),
            2 => self.word()?,
            _ => return Err(invalid("invalid memory operand")),
        };
        let address = self.reg[base].wrapping_add(displacement);
        if address & 3 != 0 {
            return Err(invalid("unaligned operand"));
        }
        let place = match base {
            SI => {
                let offset = address.wrapping_sub(VARIABLES_AT);
                let index = offset as u32 as usize / 4;
                if offset == -12 {
                    Place::Owner
                } else if index < self.vars.len() {
                    Place::Var(index)
                } else {
                    return Err(invalid("outside script variables"));
                }
            }
            BP if (self.reg[SP]..STACK_BYTES).contains(&address) => {
                Place::Frame(address as usize / 4)
            }
            _ => return Err(invalid("outside script frame")),
        };
        Ok((field, place))
    }

    fn value(&self, place: Place) -> i32 {
        match place {
            Place::Reg(r) => self.reg[r],
            Place::Var(i) => self.vars[i],
            Place::Frame(i) => self.stack[i],
            Place::Owner => self.owner,
        }
    }

    fn copy(&mut self, to: Place, from: Place) -> io::Result<()> {
        let value = self.value(from);
        if to == Place::Reg(SP)
            && (from != Place::Reg(BP)
                || value & 3 != 0
                || !(self.reg[SP]..=STACK_BYTES).contains(&value))
        {
            return Err(invalid("invalid stack restoration"));
        }
        match to {
            Place::Reg(r) => self.reg[r] = value,
            Place::Var(i) => self.vars[i] = value,
            Place::Frame(i) => self.stack[i] = value,
            Place::Owner => return Err(invalid("the owner is read-only")),
        }
        Ok(())
    }

    fn arithmetic(&mut self, which: usize, dest: usize, b: i32) -> io::Result<()> {
        let a = self.reg[dest];
        if dest == SP {
            if which != 5 || b & 3 != 0 || !(0..=a).contains(&b) {
                return Err(invalid("invalid stack allocation"));
            }
            self.stack[(a - b) as usize / 4..a as usize / 4].fill(0);
        }
        let result = match which {
            0 => a.wrapping_add(b),
            1 => a | b,
            4 => a & b,
            5 | 7 => a.wrapping_sub(b),
            6 => a ^ b,
            _ => return Err(invalid("unsupported arithmetic")),
        };
        // Signed branches use the mathematical sign even if the stored
        // sum or difference wrapped. Equality tests the low 32 bits.
        self.less = match which {
            0 => i64::from(a) + i64::from(b) < 0,
            5 | 7 => a < b,
            _ => result < 0,
        };
        self.equal = result == 0;
        if which != 7 {
            self.reg[dest] = result;
        }
        Ok(())
    }

    fn unary(&mut self, field: usize, place: Place) -> io::Result<()> {
        let value = self.value(place);
        match field {
            3 => {
                let Place::Reg(r) = place else {
                    return Err(invalid("invalid negation"));
                };
                if r == SP {
                    return Err(invalid("cannot negate stack pointer"));
                }
                self.reg[r] = value.wrapping_neg();
                self.less = value > 0;
                self.equal = value == 0;
            }
            5 => {
                let product = i64::from(self.reg[AX]) * i64::from(value);
                self.reg[AX] = product as i32;
                self.reg[DX] = (product >> 32) as i32;
            }
            7 => {
                let dividend = (i64::from(self.reg[DX]) << 32) | i64::from(self.reg[AX] as u32);
                let divisor = i64::from(value);
                self.reg[AX] = dividend
                    .checked_div(divisor)
                    .and_then(|n| i32::try_from(n).ok())
                    .ok_or_else(|| invalid("division by zero or quotient overflow"))?;
                self.reg[DX] = (dividend % divisor) as i32;
            }
            _ => return Err(invalid("unsupported unary operation")),
        }
        Ok(())
    }

    fn step(
        &mut self,
        native: &mut impl FnMut(u32, &[i32], &mut [i32]) -> io::Result<(usize, i32)>,
    ) -> io::Result<Option<i32>> {
        let op = self.byte()?;
        let r = usize::from(op & 7);
        match op {
            0x50..=0x57 if r != SP => self.push(self.reg[r])?,
            0x58..=0x5f if r != SP => self.reg[r] = self.pop()?,
            0xb8..=0xbb | 0xbe | 0xbf => self.reg[r] = self.word()?,
            0x8b | 0x89 | 0x8d => {
                let (field, place) = self.operand()?;
                match op {
                    0x8b => self.copy(Place::Reg(field), place)?,
                    0x89 => self.copy(place, Place::Reg(field))?,
                    _ => {
                        let Place::Var(i) = place else {
                            return Err(invalid("invalid variable address"));
                        };
                        if field == SP {
                            return Err(invalid("cannot set stack pointer"));
                        }
                        self.reg[field] = VARIABLES_AT.wrapping_add((i as u32 * 4) as i32);
                    }
                }
            }
            0x05 | 0x0d | 0x25 | 0x2d | 0x35 | 0x3d => {
                let value = self.word()?;
                self.arithmetic(usize::from(op >> 3), AX, value)?;
            }
            0x03 | 0x0b | 0x23 | 0x2b | 0x3b => {
                let (field, place) = self.operand()?;
                if field == SP {
                    return Err(invalid("cannot modify stack pointer"));
                }
                self.arithmetic(usize::from(op >> 3), field, self.value(place))?;
            }
            0x21 | 0x31 | 0x83 => {
                let (field, Place::Reg(dest)) = self.operand()? else {
                    return Err(invalid("expected register destination"));
                };
                if op == 0x83 {
                    let value = i32::from(self.byte()? as i8);
                    self.arithmetic(field, dest, value)?;
                } else {
                    self.arithmetic(usize::from(op >> 3), dest, self.reg[field])?;
                }
            }
            0x40 | 0x48 => self.arithmetic(0, AX, if op == 0x40 { 1 } else { -1 })?,
            0x99 => self.reg[DX] = self.reg[AX] >> 31,
            0xf7 => {
                let (field, place) = self.operand()?;
                self.unary(field, place)?;
            }
            0x0f | 0xe9 => {
                let taken = op == 0xe9
                    || match self.byte()? {
                        0x84 => self.equal,
                        0x85 => !self.equal,
                        0x8c => self.less,
                        0x8d => !self.less,
                        0x8e => self.less || self.equal,
                        0x8f => !self.less && !self.equal,
                        _ => return Err(invalid("unsupported branch")),
                    };
                let delta = self.word()?;
                if taken {
                    self.pc = self.pc.wrapping_add_signed(delta);
                }
            }
            0xe8 => {
                let site = self.pc;
                let delta = self.word()?;
                if let Some(&id) = self.script.links.get(&site) {
                    let available = &self.stack[self.reg[SP] as usize / 4..];
                    let (taken, answer) = native(id, available, self.vars)?;
                    self.discard(taken)?;
                    self.reg[AX] = answer;
                } else {
                    self.push(self.pc as i32)?;
                    self.pc = self.pc.wrapping_add_signed(delta);
                }
            }
            0xc2 | 0xc3 => {
                let cleanup = if op == 0xc2 {
                    u16::from_le_bytes(self.read()?)
                } else {
                    0
                };
                let back = self.pop()?;
                if back == RETURN {
                    return Ok(Some(self.reg[AX]));
                }
                if cleanup & 3 != 0 {
                    return Err(invalid("unaligned argument cleanup"));
                }
                self.discard(usize::from(cleanup / 4))?;
                self.pc = back as u32;
            }
            _ => return Err(invalid(format!("unsupported opcode {op:#04x}"))),
        }
        Ok(None)
    }
}
