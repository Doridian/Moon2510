#!/usr/bin/env python3
"""A network game's turns played by the original's functions, by several machines
in an emulator: what tools/turns_check.py --original holds the port's beside.

Each machine is the whole executable in an emulator of its own, with a clock
that all share. The thread that receives (0x6aee30) and its sender (0x6af190)
run under the queue; Windows and the C runtime's heap are answered here, and
DirectPlay, slot by slot, by a network that loses, delays and reorders what
needn't arrive. Orders are given on all machines, games paused, and machines
leave, the one that decides too.
"""
from __future__ import annotations

import random
import struct
import sys
from pathlib import Path
from typing import TYPE_CHECKING

sys.path.insert(0, str(Path(__file__).resolve().parent))
import exe  # noqa: E402
import game  # noqa: E402

if TYPE_CHECKING:
    from unicorn import Uc

M32 = 0xFFFFFFFF
STACK, HEAP, STOP = 0x10000000, 0x40000000, 0x60000000
HEAP_SIZE = 0x8000000
WINDOWS = STOP + 0x1000         # an address for each import
MALLOC, CALLOC, FREE = 0x738039, 0x738CEE, 0x738E2B
LIMIT = 5_000_000               # instructions: a call of the queue's takes some thousands

QUEUE = ["FUN_006b1bf0", "FUN_006b23e0", "FUN_006b2af0", "FUN_006b2d30", "FUN_006b2f00", "FUN_006b14e0",
         "FUN_006b30e0", "FUN_006b38c0", "FUN_006b4290", "FUN_006b4980", "FUN_006b4c90", "FUN_006b4f10",
         "FUN_006b5160", "FUN_006b5600", "FUN_006b5b50", "FUN_006b6120"]
TURNS = ["FUN_006aec40", "FUN_006b0f80", "FUN_006b11f0", "FUN_006b12e0", "FUN_006b1390", "FUN_006b6510",
         "FUN_006b6610", "FUN_006b66d0"]
THREAD = ["FUN_006aee30", "FUN_006af190"]       # that receives, and what sends

# addresses
RECEIVE = 0x6AEE30              # the thread
STATE, TRANSPORT, OWN, DECIDER, ABSENT = 0xA61A38, 0xA61A28, 0xA61A3C, 0xA61A40, 0xA61A44
ORDER_SAVE = 4                  # the port's own (port/runtime/savedplay.h)
MACHINES, ORDERS, TURNS_KEPT = 0xA61A10, 0xA618BC, 0xA618D0
CALLBACKS = 0xA61928            # seven, the last first
FOLLOWS = [0x6B14E0, 0x6B1BF0, 0x6B23E0, 0x4EDE90, 0x6B2AF0, 0x6B2D30, 0x6B2F00]
DECIDES = [0x6B30E0, 0x6B38C0, 0x6B4290, 0x6B4980, 0x6B4C90, 0x6B4F10, 0x6B5160]
GO_ON, END, WAKE = 0x77AD24, 0xA619CC, 0xA619C8     # events: the ticks go on, the thread ends, is woken
LAST_SURE = 0xA61858
TICK_LENGTH, RATE, TICKS_A_SECOND = 0x77AD10, 0xA89D94, 0x75ED34
CLOCK = 0x70AA60
KHZ = 1_000_000                 # the clock's rate
EPOCH = 0x1C00000000000000 >> 4
SLOTS = STOP + 0x2000
TIMEOUT = 0x102
NO_MESSAGES, TOO_SMALL = 0x887700BE, 0x8877001E

# What the queue calls of the rest of the game: name, bytes of arguments, result
GAME = {0x4941D0: ("carried out", 12, 0), 0x487570: ("player gone", 4, 0), 0x491350: ("window", 4, 0),
        0x496440: ("decides now", 4, 0), 0x650B90: ("file", 12, 0), 0x668580: ("text", 4, 1),
        0x6AC2D0: ("lobby", 4, 1), 0x691130: ("left", 4, 1), 0x6A39D0: ("waited for", 0, 1),
        0x4EDEA0: ("nothing", 8, 0)}

Trace = list[tuple[object, ...]]


class Stuck(Exception):
    pass


class Machine:
    """The executable in memory."""

    def __init__(self, original: exe.Exe) -> None:
        import unicorn
        from unicorn import x86_const as x
        self.x = x
        self.uc = uc = unicorn.Uc(unicorn.UC_ARCH_X86, unicorn.UC_MODE_32)
        lo, hi = game.IMAGE
        uc.mem_map(lo, (hi - lo + 0xFFF) & ~0xFFF)
        for s in original.pe.sections:
            uc.mem_write(original.pe.OPTIONAL_HEADER.ImageBase + s.VirtualAddress, s.get_data())
        uc.mem_map(STACK, 0x200000)
        uc.mem_map(HEAP, HEAP_SIZE)
        uc.mem_map(STOP, 0x3000)
        self.names = sorted(original.imports)
        for i, n in enumerate(self.names):
            uc.mem_write(original.imports[n], struct.pack("<I", WINDOWS + i))
        self.next = HEAP + 16
        self.live: dict[int, int] = {}
        self.handle = 0x1000
        self.error: Exception | None = None
        self.entry: dict[str, int] = {}
        for name in (*QUEUE, *TURNS, *THREAD):
            at = game.named(name)
            assert at is not None, name
            self.entry[name] = at
        uc.hook_add(unicorn.UC_HOOK_CODE, self._windows, begin=WINDOWS, end=WINDOWS + len(self.names))
        for at in (MALLOC, CALLOC, FREE):
            uc.hook_add(unicorn.UC_HOOK_CODE, self._heap, begin=at, end=at)
        for at in self.entry.values():
            uc.hook_add(unicorn.UC_HOOK_CODE, self._enter, begin=at, end=at)
        # what the game's static constructors made: the empty string
        empty = self.alloc(16)
        uc.mem_write(empty, struct.pack("<IIII", 1000, 0, 0, 0))
        uc.mem_write(0x77ADD0, struct.pack("<I", empty))

    # --- memory ---

    def dword(self, at: int) -> int:
        return int(struct.unpack("<I", self.uc.mem_read(at, 4))[0])

    def text(self, at: int) -> str:
        out = bytearray()
        while (c := self.uc.mem_read(at + len(out), 1)[0]) and len(out) < 2000:
            out.append(c)
        return out.decode("latin-1")

    def alloc(self, size: int) -> int:
        at = self.next
        self.next = (at + size + 16 + 15) & ~15
        if self.next > HEAP + HEAP_SIZE:
            raise Stuck("out of memory")
        self.live[at] = size
        self.uc.mem_write(at, b"\xCD" * size)
        return at

    def give(self, data: bytes) -> int:
        at = self.alloc(len(data) + 1)
        self.uc.mem_write(at, data + b"\0")
        del self.live[at]
        return at

    # --- what's answered ---

    def _return(self, value: int, popped: int) -> None:
        esp = self.uc.reg_read(self.x.UC_X86_REG_ESP)
        self.uc.reg_write(self.x.UC_X86_REG_EIP, self.dword(esp))
        self.uc.reg_write(self.x.UC_X86_REG_ESP, esp + 4 + popped)
        self.uc.reg_write(self.x.UC_X86_REG_EAX, value & M32)
        for r in (self.x.UC_X86_REG_ECX, self.x.UC_X86_REG_EDX):
            self.uc.reg_write(r, 0xCCCCCCCC)

    def _args(self, n: int) -> list[int]:
        esp = self.uc.reg_read(self.x.UC_X86_REG_ESP)
        return [self.dword(esp + 4 + 4 * i) for i in range(n)]

    def _enter(self, uc: Uc, at: int, size: int, _: object) -> None:
        """What a function finds in its locals before it sets them is the
        same byte everywhere: the original reads some that it hasn't set (a
        file's stamp, when the index has the file already), and what it finds
        there is chance."""
        esp = uc.reg_read(self.x.UC_X86_REG_ESP)
        uc.mem_write(esp - 0x2000, bytes([self.unset]) * 0x2000)

    def _heap(self, uc: Uc, at: int, size: int, _: object) -> None:
        try:
            a, b = self._args(2)
            if at != FREE:
                got = self.alloc(a if at == MALLOC else a * b)
                if at == CALLOC:
                    uc.mem_write(got, bytes(a * b))
                self._return(got, 0)
                return
            if a:
                if a not in self.live:
                    raise Stuck(f"freed what isn't allocated: {a:08x}")
                n = self.live.pop(a)
                uc.mem_write(a, b"\xDD" * n)
            self._return(0, 0)
        except Exception as e:
            self.error = e
            uc.emu_stop()

    def _windows(self, uc: Uc, at: int, size: int, _: object) -> None:
        name = self.names[at - WINDOWS]
        try:
            fn = getattr(self, "win_" + name, None)
            if fn is None:
                raise Stuck(f"Windows' {name} isn't answered")
            n = fn.__code__.co_argcount - 1
            args = self._args(n)
            v = fn(*args)
            self._return(v, 4 * n)
        except Exception as e:
            self.error = e
            uc.emu_stop()

    def win_EnterCriticalSection(self, s: int) -> int:
        return 0

    def win_LeaveCriticalSection(self, s: int) -> int:
        return 0

    def win_InitializeCriticalSection(self, s: int) -> int:
        return 0

    # --- running ---

    unset = 0                           # what a function finds in its locals

    def call(self, name: str, this: int, *args: int) -> int:
        import unicorn
        esp = STACK + 0x1F0000
        self.uc.mem_write(esp, struct.pack(f"<{1 + len(args)}I", STOP, *args))
        self.uc.reg_write(self.x.UC_X86_REG_ESP, esp)
        self.uc.reg_write(self.x.UC_X86_REG_EBP, 0)
        self.uc.reg_write(self.x.UC_X86_REG_ECX, this)
        for r, v in ((self.x.UC_X86_REG_EBX, 0x11), (self.x.UC_X86_REG_ESI, 0x22), (self.x.UC_X86_REG_EDI, 0x33)):
            self.uc.reg_write(r, v)
        self.error = None
        try:
            self.uc.emu_start(self.entry[name], STOP, count=LIMIT)
        except unicorn.UcError as e:
            raise Stuck(f"{name}: {e} at {self.uc.reg_read(self.x.UC_X86_REG_EIP):08x}") from None
        if self.error is not None:
            raise Stuck(f"{name}: {self.error}")
        if self.uc.reg_read(self.x.UC_X86_REG_EIP) != STOP:
            raise Stuck(f"{name}: goes on")
        if self.uc.reg_read(self.x.UC_X86_REG_ESP) != esp + 4 + 4 * len(args):
            raise Stuck(f"{name}: the stack isn't as it was")
        if [self.uc.reg_read(r) for r in (self.x.UC_X86_REG_EBX, self.x.UC_X86_REG_ESI, self.x.UC_X86_REG_EDI)] \
                != [0x11, 0x22, 0x33]:
            raise Stuck(f"{name}: a register isn't as it was")
        return int(self.uc.reg_read(self.x.UC_X86_REG_EAX))


class Player(Machine):
    """One machine of the game."""

    def __init__(self, original: exe.Exe, net: Network, number: int, unset: int) -> None:
        import unicorn
        super().__init__(original)
        self.net, self.number, self.unset = net, number, unset
        self.id = 0x1000 + number * 7
        self.signalled: dict[int, bool] = {}
        self.trace: Trace = []
        self.orders: list[bytes] = []
        self.inbox: list[tuple[float, int, int, bytes]] = []    # when, its order, from, what
        self.gone = False
        self.next_tick = self.next_thread = 0.0
        self.stalled = 0.0
        self.waits = 0
        self.thread_result = 0
        self.last_sure = b"\0" * 8
        uc = self.uc
        uc.hook_add(unicorn.UC_HOOK_CODE, self._slot, begin=SLOTS, end=SLOTS + 0x1FF)
        for at in GAME:
            uc.hook_add(unicorn.UC_HOOK_CODE, self._game, begin=at, end=at)
        uc.hook_add(unicorn.UC_HOOK_CODE, self._clock, begin=CLOCK, end=CLOCK)
        self.entry["thread"] = RECEIVE
        self.start()

    def set(self, at: int, *values: int) -> None:
        self.uc.mem_write(at, struct.pack(f"<{len(values)}I", *(v & M32 for v in values)))

    def static(self, size: int) -> int:
        at = self.alloc(size)
        self.uc.mem_write(at, bytes(size))
        del self.live[at]
        return at

    def event(self, at: int, signalled: bool) -> None:
        self.handle += 4
        self.set(at, self.handle)
        self.signalled[self.handle] = signalled

    def start(self) -> None:
        """The state as the game's start leaves it (0x690ef0, 0x6ad4e0, 0x64c3a0)."""
        decides = self.number == 0
        empty = self.static(0x40)
        self.set(empty, 1000)
        self.set(0x77ADE0, empty)
        vtable = self.static(0x200)
        self.set(vtable, *(SLOTS + i for i in range(0, 0x200, 4)))
        transport = self.static(4)
        self.set(transport, vtable)
        for at, value in ((0xA61798, 2000000), (0xA61790, 2000000), (0xA61828, 300000000), (0xA61820, 300000000),
                          (0xA619F8, 5), (0xA619E0, 5), (0xA617FC, 5), (0xA61784, 5), (0xA617D4, 45000),
                          (0xA617D0, 45000), (0xA617C0, 5), (0xA619F4, 0x28), (0xA619E8, 20000000),
                          (0xA617A0, 100000000), (0xA61788, 1000000), (0xA61780, 2), (0xA61800, 10),
                          (0xA617F8, 200), (0xA617F4, 6000), (0xA61840, 450000000), (0xA61838, 1800000000),
                          (0xA61830, 900000000), (0xA617C8, 600000000), (0xA617EC, 1), (0xA61868, 0),
                          (0xA61878, 1), (0xA61874, 1), (0xA61870, 1), (0xA6186C, 2), (0xA6187C, 1),
                          (0xA61848, 0xFF), (RATE, KHZ), (TRANSPORT, transport), (OWN, self.id),
                          (DECIDER, self.net.id_of(0)), (STATE, 0x20C if decides else 0x20D)):
            self.set(at, value)
        if decides:
            self.set(0xA6187C, *[1] * 16)
        level = game.named("DAT_00788bd8")
        assert level is not None
        self.set(level, self.static(0x1000))
        self.set(CALLBACKS, *reversed(DECIDES if decides else FOLLOWS))
        n = self.net.count
        self.set(ABSENT, ~((1 << n) - 1) & 0xFFFF)
        machines = self.alloc(n * 0x28)
        self.uc.mem_write(machines, bytes(n * 0x28))
        for i in range(n):
            self.set(machines + i * 0x28, self.net.id_of(i), self.dword(0x77ADD0), 0, 0, 0, 0, i)
        self.set(MACHINES + 4, machines, n, n)
        turn = self.alloc(0x14)
        self.uc.mem_write(turn, struct.pack("<IIBxHII", 0, 0, 0, (1 << self.number | ~((1 << n) - 1)) & 0xFFFF, 0, 0))
        self.set(TURNS_KEPT + 4, turn, 1, 1)
        for at in (0xA619D4, 0xA618FC, 0xA619D8):
            self.event(at, True)
        self.event(GO_ON, self.net.ticking)
        self.event(END, False)
        self.event(WAKE, False)
        length = KHZ * 1000 // self.dword(TICKS_A_SECOND)
        self.set(TICK_LENGTH, length, 0)
        self.call("FUN_006b66d0", 0, length, 0)
        self.call("FUN_006aec40", 0, 2)

    # --- what's answered ---

    def stretch(self, at: int, size: int) -> bytes:
        return bytes(self.uc.mem_read(at, size)) if size else b""

    def _long(self, value: int) -> None:
        self._return(value, 0)
        self.uc.reg_write(self.x.UC_X86_REG_EDX, value >> 32 & M32)

    def _clock(self, uc: Uc, at: int, size: int, _: object) -> None:
        self._long(int(self.net.now * KHZ))

    def _game(self, uc: Uc, at: int, size: int, _: object) -> None:
        name, popped, result = GAME[at]
        a = self._args(popped // 4)
        if name == "carried out":
            data = self.stretch(a[0], a[1])
            self.trace.append((name, data, a[2]))
            self.orders.append(data)
        elif name == "text":
            self.trace.append((name, bool(a[0])))
        elif name == "player gone":
            self.trace.append((name, a[0] & 0xFF))
        else:
            self.trace.append((name, *a))
        self._return(result, popped)

    def _slot(self, uc: Uc, at: int, size: int, _: object) -> None:
        try:
            slot = at - SLOTS
            answer = {0x24: self.destroy, 0x50: self.data, 0x64: self.receive, 0x68: self.send, 0xC4: self.send_ex,
                      0xC8: self.queued}.get(slot)
            if answer is None:
                raise Stuck(f"DirectPlay's slot {slot:x} isn't answered")
            n = answer.__code__.co_argcount - 1
            self._return(answer(*self._args(n + 1)[1:]), 4 * n + 4)
        except Exception as e:
            self.error = e
            uc.emu_stop()

    def destroy(self, who: int) -> int:
        self.trace.append(("destroyed", who))
        self.net.dropped(who, self)
        return 0

    def data(self, who: int, data: int, size: int, flags: int) -> int:
        kind = self.net.now * 7 % 4
        if kind < 1 or self.dword(size) < 12:
            return 0x80004005
        what = struct.pack("<III", who & 0xFF, 0x80 if kind < 3 else 3, int(self.net.now))[:12 if kind < 3 else 8]
        self.uc.mem_write(data, what)
        self.set(size, len(what))
        return 0

    def receive(self, source: int, to: int, flags: int, data: int, size: int) -> int:
        due = [m for m in self.inbox if m[0] <= self.net.now]
        if not due:
            return NO_MESSAGES
        m = min(due)
        room = self.dword(size) if data else 0
        self.set(size, len(m[3]))
        if room < len(m[3]):
            return TOO_SMALL
        self.inbox.remove(m)
        self.uc.mem_write(data, m[3])
        self.set(source, m[2])
        self.set(to, self.id)
        return 0

    def send(self, source: int, to: int, flags: int, data: int, size: int) -> int:
        what = self.stretch(data, size)
        self.trace.append(("sent", source, to, flags, what))
        self.net.send(self, to, what, bool(flags & 1))
        return 0

    def send_ex(self, source: int, to: int, flags: int, data: int, size: int, priority: int, wait: int,
                context: int, number: int) -> int:
        what = self.stretch(data, size)
        self.trace.append(("sent by the thread's way", source, to, flags, wait, what))
        self.net.send(self, to, what, bool(flags & 1))
        return 0

    def queued(self, source: int, to: int, flags: int, messages: int, size: int) -> int:
        self.set(messages, self.net.queued)
        return 0

    def win_WideCharToMultiByte(self, page: int, flags: int, wide: int, n: int, out: int, room: int, default: int,
                                used: int) -> int:
        text = b""
        while (c := self.stretch(wide + 2 * len(text), 2)) != b"\0\0":
            text += c[:1]
        if room:
            self.uc.mem_write(out, text[:room - 1] + b"\0")
        return len(text) + 1

    def win_lstrlenW(self, at: int) -> int:
        n = 0
        while self.stretch(at + 2 * n, 2) != b"\0\0":
            n += 1
        return n

    def wide(self, text: str) -> int:
        at = self.static(2 * len(text) + 2)
        self.uc.mem_write(at, text.encode("utf-16-le"))
        return at

    def lines(self) -> None:
        """The others' lines taken, as the console does each frame."""
        if not self.console:
            self.console = self.static(0x18)
        self.call("FUN_006b6510", 0, self.console)
        n = self.dword(self.console + 8)
        self.trace.append(("lines", [self.line(self.dword(self.console + 4) + 4 * i) for i in range(n)]))

    console = 0

    def line(self, at: int) -> bytes:
        block = self.dword(at)
        return self.stretch(block + 12, self.dword(block + 8) * 2)

    def win_GetSystemTime(self, at: int) -> int:
        self.uc.mem_write(at, struct.pack("<QQ", int(self.net.now), 0))
        return 0

    def win_SystemTimeToFileTime(self, time: int, out: int) -> int:
        ms = struct.unpack("<Q", self.stretch(time, 8))[0]
        self.uc.mem_write(out, struct.pack("<Q", EPOCH + ms * 10000))
        return 1

    def win_CreateSemaphoreA(self, security: int, first: int, most: int, name: int) -> int:
        self.handle += 4
        self.signalled[self.handle] = True
        return self.handle

    def win_ReleaseSemaphore(self, h: int, n: int, was: int) -> int:
        return 1

    def win_CloseHandle(self, h: int) -> int:
        self.signalled.pop(h, None)
        return 1

    def win_SetEvent(self, h: int) -> int:
        self.signalled[h] = True
        self.trace.append(("event set", self._which(h)))
        return 1

    def win_ResetEvent(self, h: int) -> int:
        self.signalled[h] = False
        self.trace.append(("event reset", self._which(h)))
        return 1

    def _which(self, h: int) -> str:
        return next((n for n, a in (("go on", GO_ON), ("end", END), ("wake", WAKE)) if self.dword(a) == h), "other")

    def win_GetCurrentThreadId(self) -> int:
        return 1

    def win_WaitForSingleObject(self, h: int, wait: int) -> int:
        if wait == M32 or self.signalled.get(h):
            return 0
        if wait:
            self.trace.append(("waited", wait))
        return TIMEOUT

    def win_WaitForMultipleObjects(self, n: int, handles: int, every: int, wait: int) -> int:
        """The thread's: first why it's woken, then that it's to end, so that
        each call of it goes round once."""
        self.waits += 1
        if self.waits == 1:
            self.uc.mem_write(LAST_SURE, self.last_sure)    # (what the thread's start sets anew)
            return self.thread_result
        self.last_sure = self.stretch(LAST_SURE, 8)
        self.signalled[self.dword(END)] = True
        return 1

    # --- its time ---

    def thread(self, woken: bool) -> None:
        self.waits, self.thread_result = 0, 0 if woken else TIMEOUT
        self.signalled[self.dword(END)] = False
        self.call("thread", 0, 0)
        self.signalled[self.dword(END)] = False
        self.event(0xA619D4, True)
        self.event(0xA618FC, True)
        self.next_thread = self.net.now + self.dword(0xA619F8) * 1000 / self.dword(TICKS_A_SECOND)

    def tick(self) -> None:
        if not self.signalled[self.dword(GO_ON)]:
            self.next_tick = self.net.now + 1
            return
        self.call("FUN_006b1390", 0, 0)
        length = self.dword(TICK_LENGTH) | self.dword(TICK_LENGTH + 4) << 32
        self.next_tick = max(self.next_tick, self.net.now - 100) + max(1.0, length / KHZ)


class Network:
    """The machines and what's under way between them."""

    def __init__(self, original: exe.Exe, seed: int) -> None:
        r = self.r = random.Random(seed)
        self.now = 10000.0
        self.sequence = 0
        self.queued = 0
        self.done: dict[str, int] = {}
        self.ticking = True
        self.count = r.choice((2, 2, 3, 4))
        self.loss = r.choice((0.0, 0.0, 0.1, 0.4))
        self.delay = r.choice((5.0, 40.0, 200.0))
        self.last_sure: dict[tuple[int, int], float] = {}
        self.players = [Player(original, self, i, seed * 37 & 0xFF) for i in range(self.count)]
        self.plan = self.planned(r)

    def id_of(self, number: int) -> int:
        return 0x1000 + number * 7

    def planned(self, r: random.Random) -> list[tuple[float, str, int, int]]:
        """When what's done, by which, with what."""
        length = r.choice((3000, 8000, 20000))
        out: list[tuple[float, str, int, int]] = []
        for _ in range(r.choice((0, 5, 40, 120))):
            out.append((self.now + r.random() * length, "order", r.randrange(self.count), r.randrange(1 << 30)))
        if r.random() < .4:
            at, who = self.now + r.random() * length, r.randrange(self.count)
            out += [(at, "pause", who, 1), (at + r.choice((30, 700, 4000)), "pause", who, 0)]
        if r.random() < .2:
            out.append((self.now + r.random() * length, "length", 0, r.choice((1, 3, 8, 60))))
        if r.random() < .5:
            for who in r.sample(range(self.count), r.choice((1, 1, 2)) if self.count > 2 else 1):
                out.append((self.now + r.random() * length, "leave", who, 0))
        for what in ("chat", "data", "text", "lines"):
            for _ in range(r.choice((0, 0, 3))):
                out.append((self.now + r.random() * length, what, r.randrange(self.count), r.randrange(1 << 30)))
        for _ in range(r.choice((0, 0, 0, 1, 3))):
            out.append((self.now + r.random() * length, "stall", r.randrange(self.count), r.choice((300, 2000, 9000))))
        more = 3000
        if r.random() < .12:
            out.append((self.now + r.random() * length, "silent", r.randrange(self.count), 0))
            more = r.choice((3000, 60000, 200000))
        out.append((self.now + length + more, "end", 0, 0))
        if r.random() < .2:
            out.append((self.now + length + more - 20, "joined", 0, 0x7000 + r.randrange(9)))
        return sorted(out)

    def deliver(self, to: Player, source: int, what: bytes, sure: bool) -> None:
        if to.gone:
            return
        if not sure and self.r.random() < self.loss:
            return
        at = self.now + self.delay * (0.5 + self.r.random())
        if sure:                        # in order
            key = (source, to.number)
            at = self.last_sure[key] = max(at + self.delay * (self.r.random() < self.loss) * 2,
                                           self.last_sure.get(key, 0.0))
        self.sequence += 1
        to.inbox.append((at, self.sequence, source, what))

    def send(self, source: Player, to: int, what: bytes, sure: bool) -> None:
        for p in self.players:
            if p is not source and to in (0, p.id):
                self.deliver(p, source.id, what, sure)

    def dropped(self, who: int, by: Player | None) -> None:
        """A machine gone: DirectPlay tells the others, and one that it's the host."""
        for p in self.players:
            if p.id == who and not p.gone:
                p.gone = True
                left = [q for q in self.players if not q.gone]
                for q in left:
                    self.deliver(q, 0, struct.pack("<IIIIIIIIIIIII", 5, 1, who, *[0] * 9, 0), True)
                if left and self.host() is p:
                    self.hosts = left[0]
                    self.deliver(left[0], 0, struct.pack("<I", 0x101), True)

    hosts: Player | None = None

    def host(self) -> Player:
        return self.hosts or self.players[0]

    def do(self, what: str, who: Player, value: int) -> None:
        if who.gone:
            return
        self.done[what] = self.done.get(what, 0) + 1
        if what == "order":
            r = random.Random(value)
            data = bytes(r.randrange(256) for _ in range(r.choice((1, 4, 12, 30, 200))))
            if data[0] == ORDER_SAVE:   # as the port's games have it, where a guest may not give it
                data = bytes([ORDER_SAVE + 1]) + data[1:]
            who.call("FUN_006b0f80", 0, who.give(data), len(data))
        elif what == "pause":
            who.call("FUN_006b11f0", 0, value)
        elif what == "length":
            who.call("FUN_006b6610", 0, value)
        elif what == "leave":
            self.dropped(who.id, None)
        elif what == "stall":
            who.next_tick = max(who.next_tick, self.now) + value
            who.next_thread = max(who.next_thread, self.now) + value
            who.stalled = self.now + value
        elif what == "chat":
            text = who.wide(f"line {value & 0xFFF}")
            chat = who.static(12)
            who.set(chat, 12, 0, text)
            self.deliver(who, 0, struct.pack("<IIIIII", 0x109, 0, 0, 0, 0, chat), True)
        elif what == "data":
            whose = (1, *(p.id for p in self.players))[value % (self.count + 1)]
            self.deliver(who, 0, struct.pack("<III", 0x102, 1, whose), True)
        elif what == "text":
            who.call("FUN_006b12e0", 0, who.wide(f"text {value & 0xFFF}"))
        elif what == "lines":
            who.lines()
        elif what == "joined":
            self.deliver(who, 0, struct.pack("<IIIIIIIIIIII", 3, 1, value, *[0] * 5, who.wide("joined"), 0, 0, 0), True)
        elif what == "silent":
            who.gone = True             # and nobody is told

    def play(self) -> str:
        """The game to its end; why it stopped before, or nothing."""
        try:
            while True:
                left = [p for p in self.players if not p.gone]
                if not left:
                    return ""
                times = [(self.plan[0][0], 0, 0)]
                for p in left:
                    times.append((p.next_tick, 1, p.number))
                    times.append((p.next_thread, 2, p.number))
                    if p.inbox:
                        times.append((max(min(p.inbox)[0], p.stalled), 3, p.number))
                at, kind, number = min(times)
                self.now = max(self.now, at)
                p = self.players[number]
                if kind == 0:
                    _, what, who, value = self.plan.pop(0)
                    if what == "end":
                        return ""
                    self.do(what, self.players[who], value)
                elif kind == 1:
                    p.tick()
                else:
                    p.thread(kind == 3)
        except Stuck as e:
            return str(e).split(" at ")[0]
