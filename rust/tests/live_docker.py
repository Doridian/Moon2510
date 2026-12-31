"""Four or sixteen live peers on this host and Linux under Docker Desktop or WSL 1."""

import argparse
from contextlib import contextmanager
from dataclasses import dataclass
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
from tempfile import TemporaryDirectory
import time
from typing import Optional


ROOT = Path(__file__).resolve().parents[1]
BUILD = ["cargo", "build", "--locked", "--release", "--bin", "moon2510"]
PORT = 23911
# (host slot, turn budget). The last host plays through victory.
LEGS = [(0, 8), (3, 8), (2, 46)]
# A base-archive EDBST takes 500 ticks. Finish after both host changes.
FACTORY_LEGS = [*LEGS[:2], (2, 86)]
# Change hosts ten ticks before the LC and UCS products emerge. The
# final host also launches the slower ED tank at tick 1200.
TOWER_LEGS = [(0, 78), (3, 60), (2, 104)]
# Start at tick 5. ED and LC launch under the second host at tick 300.
# Host 2 restores power for the last 20 ticks of the UCS order. Host 1
# lands the courier and host 0 completes the last 15 loading ticks.
COURIER_LEGS = ((0, 57), (3, 2), (2, 4), (1, 20), (0, 3))


@dataclass(frozen=True)
class Opening:
    terrain: tuple = ("--arena",)
    options: tuple = ("--teams", "0,1,0,1", "--fog", "--seed", "12")
    host: tuple = ()
    # None means manual slots. An empty tuple still fetches the preview.
    guest: Optional[tuple] = None
    tick: int = 0
    # Manual slot 0 sends one line per turn, then passes any remaining turns.
    orders: tuple = ()
    legs: tuple = tuple(LEGS)
    slots: tuple = (0, 1, 2, 3)

    def script(self, leg):
        first = sum(turns for _, turns in self.legs[:leg])
        turns = self.legs[leg][1]
        lines = self.orders[first:first + turns]
        return b"".join(line + b"\n" for line in lines) + b"\n" * (turns - len(lines))


def terminal_trace(data):
    # Manual play shares stdout with the map and the prompt before each turn.
    return b"".join(re.findall(rb"(?m)^(?:P0 > )?(\d+ [0-9a-f]{16} [0-9a-f]{16}\n)", data))


def build_local(*options):
    # Respect Cargo config and CARGO_TARGET_DIR, including nonstandard layouts.
    messages = subprocess.check_output(
        [*BUILD, *options, "--message-format=json-render-diagnostics"], cwd=ROOT, timeout=900
    )
    for line in messages.splitlines():
        msg = json.loads(line)
        if msg.get("executable") and msg["target"]["name"] == "moon2510":
            return msg["executable"]
    raise RuntimeError("Cargo did not report the moon2510 executable")


@contextmanager
def linux_client(image):
    # The container host needs a fixed port inside the container. Docker chooses
    # an unused loopback port on the desktop. Never mount the working tree.
    container = subprocess.check_output(
        ["docker", "run", "--rm", "--detach", "--cpus=4", "--publish", f"127.0.0.1::{PORT}",
         "--workdir", "/game", image, "sleep", "1800"],
        timeout=300, text=True,
    ).strip()
    try:
        for item in ("Cargo.lock", "Cargo.toml", "src"):
            subprocess.run(
                ["docker", "cp", str(ROOT / item), f"{container}:/game/"],
                check=True, timeout=60,
            )
        prefix = ["docker", "exec", container]
        for side, command in [("Local", []), ("Container", prefix)]:
            info = subprocess.check_output([*command, "rustc", "-vV"], text=True, timeout=30)
            target = next(line for line in info.splitlines() if line.startswith("host:"))
            print(f"{side} {target}", flush=True)
        subprocess.run([*prefix, *BUILD], timeout=900, check=True)
        address = subprocess.check_output(
            ["docker", "port", container, str(PORT)], text=True, timeout=15
        ).strip()
        if not re.fullmatch(r"127\.0\.0\.1:\d+", address):
            raise RuntimeError(f"Unexpected published socket {address!r}")
        yield [*prefix, "/game/target/release/moon2510"], address, container
    finally:
        subprocess.run(["docker", "stop", "--timeout", "2", container],
                       stdout=subprocess.DEVNULL, timeout=30, check=True)


def copy_to_wsl(prefix, path):
    with path.open("rb") as source:
        subprocess.run([*prefix, "tee", path.name], stdin=source, stdout=subprocess.DEVNULL,
                       timeout=30, check=True)


@contextmanager
def wsl_client(distro):
    # WSL 1 shares Windows loopback. Keep Linux files on the distro filesystem
    # so both builds exercise their own native save/rename implementation.
    target = "x86_64-unknown-linux-musl"
    binary = Path(build_local("--target", target))
    wsl = ["wsl.exe", "--distribution", distro, "--cd"]
    work = subprocess.check_output(
        [*wsl, "/", "--exec", "mktemp", "-d", "/tmp/moon.XXXXXXXX"],
        text=True, timeout=60,
    ).strip()
    if not re.fullmatch(r"/tmp/moon\.[a-zA-Z0-9]{8}", work):
        raise RuntimeError(f"Unexpected WSL directory {work!r}")
    prefix = [*wsl, work, "--exec"]
    try:
        copy_to_wsl(prefix, binary)
        subprocess.run([*prefix, "chmod", "700", binary.name], check=True, timeout=30)
        yield [*prefix, "./" + binary.name], None, None
    finally:
        subprocess.run([*wsl, "/", "--exec", "rm", "-r", work], check=True, timeout=30)


def wait_for_host(process, log, guests):
    deadline = time.monotonic() + 30
    while time.monotonic() < deadline:
        text = log.read_text(errors="replace")
        match = re.search(rf"Waiting for {guests} peer\(s\) on [0-9.]+:(\d+)\s", text)
        if match:
            return int(match[1])
        if process.poll() is not None:
            break
        time.sleep(0.05)
    raise RuntimeError(f"{log.name} did not announce a listening socket\n{text}")


def play_leg(folder, clients, published, leg, host, turns, opening):
    auto_join = leg == 0 and opening.guest is not None
    # Even slots run natively. Odd slots run under Linux.
    jobs = []

    def launch(slot, address):
        stem = f"{leg}-{slot}"
        if auto_join and slot != host:
            # Launch every guest before waiting for any admission. The
            # filename identifies the process, not its assigned seat.
            args = ["join", address, "--from-host", *opening.guest]
        else:
            args = ["host", address] if slot == host else ["join", address, "--slot", str(slot)]
            if slot == host:
                args.extend(opening.host)
            args.extend(opening.terrain)
            if leg == 0:
                args.extend(opening.options)
            else:
                args.extend(["--recover", f"{leg - 1}-{slot}.resume"])
            args.extend(["--host-slot", str(host)])
            # A guest on the other OS requests longer. The remaining guests
            # inherit the host budget, including after switching authority.
            if slot == host:
                args.extend(["--turns", str(turns)])
            elif slot == opening.slots[(opening.slots.index(host) + 1) % len(opening.slots)]:
                args.extend(["--turns", str(turns + 1)])
        manual = slot == 0 and bool(opening.orders)
        if not manual:
            args.append("--auto")
        args.extend(["--trace", "--record", stem + ".rec",
                     "--save", stem + ".save", "--autosave", stem + ".resume"])
        log = folder / (stem + ".log")
        with log.open("xb") as err, (folder / (stem + ".trace")).open("xb") as out:
            child = subprocess.Popen([*clients[slot % 2], *args], cwd=folder,
                                     stdin=subprocess.PIPE if manual else subprocess.DEVNULL,
                                     stdout=out, stderr=err)
        jobs.append((child, log))
        if manual:
            child.stdin.write(opening.script(leg))
            child.stdin.close()
        return child, log

    try:
        bind = f"0.0.0.0:{PORT}" if host % 2 and published else "127.0.0.1:0"
        port = wait_for_host(*launch(host, bind), len(opening.slots) - 1)
        for slot in reversed(opening.slots):
            if slot == host:
                continue
            if not published or slot % 2 == host % 2:
                address = f"127.0.0.1:{port}"
            elif host % 2:
                address = published
            else:
                address = f"host.docker.internal:{port}"
            launch(slot, address)
        deadline = time.monotonic() + 90
        while any(job.poll() is None for job, _ in jobs):
            if time.monotonic() >= deadline or any(job.poll() for job, _ in jobs):
                break
            time.sleep(0.05)
        if any(job.poll() != 0 for job, _ in jobs):
            details = "\n".join(f"{p.name}: {p.read_text(errors='replace')}" for _, p in jobs)
            raise RuntimeError(f"Leg {leg} failed or timed out\n{details}")
        if opening.orders:
            trace = folder / f"{leg}-0.trace"
            trace.write_bytes(terminal_trace(trace.read_bytes()))
        if auto_join:
            seats = []
            for _, log in jobs[1:]:
                seats.extend(int(s) for s in re.findall(
                    r"(?m)^Joined slot (\d+)$", log.read_text(errors="replace")
                ))
            if sorted(seats) != sorted(set(opening.slots) - {host}):
                raise RuntimeError(f"Unexpected automatic assignments {seats}")
            print(f"Simultaneous guests took slots {seats}", flush=True)
    finally:
        for job, _ in jobs:
            if job.poll() is None:
                job.kill()
            job.wait()


def trace_for(client, folder, terrain, args, script=None):
    result = subprocess.run([*client, *args, *terrain, "--trace"], cwd=folder,
                            input=script, timeout=60, capture_output=True)
    if result.returncode:
        raise RuntimeError(result.stderr.decode(errors="replace"))
    return terminal_trace(result.stdout) if script is not None else result.stdout


def checkpoint_start(folder, container, remote, args):
    # Only generated state crosses into the container.
    if args.guard:
        test, output = ["--test", "guard_live"], "MOON_GUARD_OUTPUT"
        name, tick = "guard-0.save", 0
    elif args.linked:
        test, output = ["--lib", "linked_live_checkpoint"], "MOON_LINKED_OUTPUT"
        name, tick = "linked-1160.save", 1160
    elif args.belt:
        test, output = ["--lib", "belt_live_checkpoint"], "MOON_BELT_OUTPUT"
        name, tick = "belt-2120.save", 2120
    else:
        test, output = ["--lib", "timed_movement_interchange_repair"], "MOON_TEST_OUTPUT"
        name, tick = "repair-mid.save", 15
    subprocess.run(
        ["cargo", "test", "--locked", *test],
        cwd=ROOT, env={**os.environ, output: str(folder)},
        check=True, timeout=900,
    )
    start = folder / name
    if container is None:
        copy_to_wsl(remote[:-1], start)
    else:
        subprocess.run(["docker", "cp", str(start), f"{container}:/game/{start.name}"],
                       check=True, timeout=30)
    load = ("--load", start.name)
    if args.guard:
        return Opening(options=load, guest=load, legs=((0, 1), (3, 2), (2, 1)),
                       orders=(b"guard on", b"", b"guard off", b"guard on"))
    if args.linked:
        return Opening(options=load, guest=load, tick=tick,
                       legs=((0, 4), (3, 3), (2, 5)), orders=(b"",) * 12)
    return Opening(options=load, guest=load, tick=tick)


def solar_checkpoint(folder):
    subprocess.run(
        ["cargo", "test", "--locked", "--release", "--test", "solar_live", "--", "--ignored"],
        cwd=ROOT, env={**os.environ, "MOON_TEST_OUTPUT": str(folder)},
        check=True, timeout=900,
    )


def production_checkpoint(folder, test):
    subprocess.run(
        ["cargo", "test", "--locked", "--release", "--test", "production_live",
         "--", "--ignored", "--exact", test],
        cwd=ROOT, env={**os.environ, "MOON_TEST_OUTPUT": str(folder)},
        check=True, timeout=900,
    )


def installed_start(folder, container, wd, factory, towers, solar, courier, wide):
    # Builder checkpoints revalidate the occupied tiles from mesh headers.
    names = ["Levels.wd", "Parameters.wd"]
    if factory or wide:
        names.append("Meshes.wd")
    if solar:
        names.extend(["Update001.wd", "update002.wd", "Update21.wd"])
    for name in names:
        shutil.copyfile(wd / name, folder / name)
        subprocess.run(["docker", "cp", str(folder / name), f"{container}:/game/{name}"],
                       check=True, timeout=30)
    if factory:
        subprocess.run(
            ["cargo", "test", "--locked", "--release", "--test", "factory_live", "--", "--ignored"],
            cwd=ROOT, env={**os.environ, "MOON_TEST_OUTPUT": str(folder),
                           "MOON_FACTORY_TURNS": str(FACTORY_LEGS[0][1]),
                           "MOON_FACTORY_TOTAL": str(sum(n for _, n in FACTORY_LEGS))},
            check=True, timeout=900,
        )
        start = folder / "factory-start.save"
        subprocess.run(["docker", "cp", str(start), f"{container}:/game/{start.name}"],
                       check=True, timeout=30)
        # The preview confirms a checkpoint already present on each side.
        # Guests still identify the local mission and builder installation.
        terrain = ("--mission", ".", "marenectaris", "--builders")
        load = ("--load", start.name)
        return Opening(terrain=terrain, options=load, guest=(*load, *terrain),
                       tick=int((folder / "factory-start.tick").read_text()),
                       orders=((folder / "factory.order").read_bytes(),), legs=tuple(FACTORY_LEGS))
    if solar:
        solar_checkpoint(folder)
        subprocess.run(["docker", "cp", str(folder / "sunset.save"), f"{container}:/game/sunset.save"],
                       check=True, timeout=30)
        return Opening(terrain=("--mission", ".", "aegeansea"),
                       options=("--load", "sunset.save"), tick=7300)
    if courier:
        production_checkpoint(folder, "courier_handoff")
        start = folder / "courier-start.save"
        subprocess.run(["docker", "cp", str(start), f"{container}:/game/{start.name}"],
                       check=True, timeout=30)
        orders = [b""] * sum(n for _, n in COURIER_LEGS)
        orders[0] = b"courier 697"
        orders[56] = b"power 697 off"
        orders[59] = b"power 697 on"
        orders[63] = b"supply 703 691"
        return Opening(terrain=("--mission", "Levels.wd", "aegeansea"),
                       options=("--load", start.name), tick=5,
                       legs=COURIER_LEGS, orders=tuple(orders))
    if wide:
        return Opening(
            terrain=("--mission", ".", "marenectaris", "--builders"),
            options=("--players", "16", "--fog", "--seed", "2510",
                     "--factory-design", "EDUOH1", "EDWCH1", "--factory-slots", "0,15"),
            host=("--bots", ",".join(map(str, range(3, 15)))),
            guest=("--browse", ".", "--builders"),
            slots=(0, 1, 2, 15), legs=((0, 80), (15, 80), (2, 60)),
        )
    if towers:
        return Opening(
            terrain=("--mission", "Levels.wd", "aegeansea"), legs=tuple(TOWER_LEGS),
            options=("--placements", "Parameters.wd", "--players", "4", "--fog", "--seed", "12"),
            guest=("--browse", "Levels.wd", "--placements", "Parameters.wd"),
        )
    return Opening(
        terrain=("--mission", "Levels.wd", "marenectaris"),
        options=("--placements", "Parameters.wd", "--teams", "0,1,0,1,1", "--fog", "--seed", "12"),
        host=("--bots", "4"),
        guest=("--browse", "Levels.wd", "--placements", "Parameters.wd"),
    )


def verify(folder, clients, published_address, opening):
    end_tick = opening.tick
    native, linux = clients
    legs = opening.legs
    budget = sum(turns for _, turns in legs)
    script = b"".join(opening.script(i) for i in range(len(legs))) if opening.orders else None
    mode = ["demo"] if script is None else ["play", "--slot", "0"]
    reference = trace_for(native, folder, opening.terrain, [
        *mode, *opening.options, "--turns", str(budget), "--save", "whole.save",
    ], script)
    offset = 0
    for leg, (host, turns) in enumerate(legs):
        # Recovery explicitly assigns seats again from identical files.
        play_leg(folder, clients, published_address, leg, host, turns, opening)
        for ext in ("trace", "rec", "save", "resume"):
            expected = (folder / f"{leg}-0.{ext}").read_bytes()
            for slot in opening.slots[1:]:
                name = f"{leg}-{slot}.{ext}"
                if slot % 2 and ext != "trace":
                    # Both launchers stream stdout directly. Read binary artifacts
                    # without a pseudo-terminal or local text-mode conversion.
                    data = subprocess.check_output([*linux[:-1], "cat", name], timeout=30)
                else:
                    data = (folder / name).read_bytes()
                if not data or data != expected:
                    raise RuntimeError(f"{name} differs from slot 0 or is empty")
        trace = (folder / f"{leg}-0.trace").read_bytes()
        for slot, client in enumerate(clients):
            replay = trace_for(client, folder, opening.terrain, ["replay", f"{leg}-{slot}.rec"])
            if replay != trace:
                raise RuntimeError(f"Replay differs on leg {leg}, slot {slot}")
        if not reference.startswith(trace, offset):
            raise RuntimeError(f"Leg {leg} differs from the uninterrupted match")
        offset += len(trace)
        tick = int(trace.splitlines()[-1].split()[0])
        if tick <= end_tick or (leg + 1 < len(legs) and tick != end_tick + turns * 5):
            raise RuntimeError(f"Leg {leg} ended prematurely at tick {tick}")
        end_tick = tick
        print(f"Host {host} verified through tick {tick}", flush=True)
    final = folder / f"{len(legs) - 1}-0.save"
    if offset != len(reference) or final.read_bytes() != (folder / "whole.save").read_bytes():
        raise RuntimeError("The combined trace or final save differs from the uninterrupted match")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--image", default="rust:1-slim-trixie", help="Linux Rust build image")
    parser.add_argument("--wsl", metavar="DISTRO", help="use a local WSL 1 distro instead of Docker")
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--repair", action="store_true",
                      help="join the shared four-player repair checkpoint automatically at tick 15")
    mode.add_argument("--belt", action="store_true",
                      help="spend the last ED round between host changes and check the survivor")
    mode.add_argument("--linked", action="store_true",
                      help="hand off the final volley from four linked launchers in flight")
    mode.add_argument("--guard", action="store_true",
                      help="toggle idle guard across two host changes on a generated fogged arena")
    mode.add_argument("--roster", action="store_true",
                      help="play a generated arena with sixteen simultaneous clients")
    mode.add_argument("--auto-join", action="store_true",
                      help="open with three concurrent join --from-host guests")
    mode.add_argument("--mare", type=Path, metavar="WDFILES",
                      help="use local Levels.wd and Parameters.wd for five sides on Mare Nectaris")
    mode.add_argument("--towers", type=Path, metavar="WDFILES",
                      help="play four sides on Aegean Sea with 700 units and all three power networks")
    mode.add_argument("--courier", type=Path, metavar="WDFILES",
                      help="launch three couriers and load the UCS craft across four host changes "
                           "using Levels.wd and Parameters.wd")
    mode.add_argument("--solar", type=Path, metavar="WDFILES",
                      help="resume Aegean Sea after dark using Update 21, checking battery drain")
    mode.add_argument("--wide", type=Path, metavar="WDFILES",
                      help="run 16 builders with 12 bots and hand control to Linux slot 15")
    mode.add_argument("--factory", type=Path, metavar="WDFILES",
                      help="automatically join a shared factory save on Mare Nectaris and switch "
                           "designs using local Levels.wd, "
                           "Parameters.wd and Meshes.wd")
    args = parser.parse_args()
    wd = args.mare or args.factory or args.towers or args.solar or args.courier or args.wide
    if args.wsl and wd:
        parser.error("--wsl supports only the synthetic arena")
    if wd:
        endpoint = subprocess.check_output(
            ["docker", "context", "inspect", "--format", "{{.Endpoints.docker.Host}}"],
            text=True, timeout=15,
        ).strip()
        if not all(url.startswith(("unix://", "npipe://"))
                   for url in (endpoint, os.environ.get("DOCKER_HOST") or endpoint)):
            parser.error("installed matches require a local Docker socket")
    local = build_local()
    with TemporaryDirectory(prefix="moon-live-") as work:
        guest = wsl_client(args.wsl) if args.wsl else linux_client(args.image)
        with guest as (remote, published_address, container):
            if wd:
                opening = installed_start(Path(work), container, wd,
                                          args.factory is not None, args.towers is not None,
                                          args.solar is not None, args.courier is not None,
                                          args.wide is not None)
            elif args.roster:
                opening = Opening(
                    options=("--players", "16", "--fog", "--seed", "2510"),
                    guest=(), slots=tuple(range(16)), legs=((0, 8), (15, 8), (14, 46)),
                )
            elif args.repair or args.belt or args.linked or args.guard:
                opening = checkpoint_start(Path(work), container, remote, args)
            else:
                opening = Opening(guest=() if args.auto_join else None)
            verify(Path(work), ([local], remote), published_address, opening)
            if args.guard:
                for leg, tick in enumerate((5, 15, 20)):
                    expected = (Path(work) / f"guard-{tick}.save").read_bytes()
                    if (Path(work) / f"{leg}-0.save").read_bytes() != expected:
                        raise RuntimeError(f"Unexpected idle guard checkpoint at tick {tick}")
                print("Idle guard fired across the handoff, paused and resumed without pursuit.")
            if args.linked:
                for leg, tick in enumerate((1180, 1195, 1220)):
                    expected = (Path(work) / f"linked-{tick}.save").read_bytes()
                    if (Path(work) / f"{leg}-0.save").read_bytes() != expected:
                        raise RuntimeError(f"Unexpected linked rocket checkpoint at tick {tick}")
                print("Host 3 spent eight rockets. Host 2 resolved the final impact, leaving one HP.")
            if args.belt:
                for leg, tick in enumerate((2160, 2200, 2430)):
                    if (Path(work) / f"{leg}-0.save").read_bytes() != (Path(work) / f"belt-{tick}.save").read_bytes():
                        raise RuntimeError(f"Unexpected ED ammunition checkpoint at tick {tick}")
                print("The second host spent the last round. The target survived with one HP.")
            if args.towers:
                production_checkpoint(Path(work), "production_handoff")
                print("LC, UCS and ED vehicles emerged from the inherited production queues.")
            if args.courier:
                production_checkpoint(Path(work), "courier_handoff")
                print("ED and LC couriers launched at tick 300. UCS resumed its paid order "
                      "and launched at tick 320. Supply center 691 resumed loading at 25/40 ticks "
                      "and filled the courier with 500 rounds at tick 435.")
            if args.solar:
                solar_checkpoint(Path(work))
                print("Three batteries supplied 1,640 power per tick to 80 towers, "
                      "four factories and two supply centers through both host changes.")
            if args.factory:
                expected = (Path(work) / "factory-paid.save").read_bytes()
                if (Path(work) / "0-0.save").read_bytes() != expected:
                    raise RuntimeError("First host did not commit the expected factory switch and purchase")
                complete = (Path(work) / "factory-complete.save").read_bytes()
                if (Path(work) / "whole.save").read_bytes() != complete:
                    raise RuntimeError("Final tower and factory state differs from scripted orders")
                print("Slot 0 switched designs, paid for the alternate tank and completed its tower.")
    print(f"{len(opening.slots)} peers, {len(opening.legs) - 1} host changes, all replays, checkpoints and traces matched.")
