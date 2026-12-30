"""Four live peers on this host and Linux under Docker Desktop, no game data."""

import argparse
from contextlib import contextmanager
import json
import os
from pathlib import Path
import re
import subprocess
from tempfile import TemporaryDirectory
import time


ROOT = Path(__file__).resolve().parents[1]
OPENING = ["--teams", "0,1,0,1", "--fog", "--seed", "12"]
BUILD = ["cargo", "build", "--locked", "--release", "--bin", "moon2510"]
PORT = 23911
# (host slot, turn budget). The last host plays through victory.
LEGS = [(0, 8), (3, 8), (2, 46)]


def build_local():
    # Respect Cargo config and CARGO_TARGET_DIR, including nonstandard layouts.
    messages = subprocess.check_output(
        [*BUILD, "--message-format=json-render-diagnostics"], cwd=ROOT, timeout=900
    )
    for line in messages.splitlines():
        msg = json.loads(line)
        if msg.get("executable") and msg["target"]["name"] == "moon2510":
            return msg["executable"]
    raise RuntimeError("Cargo did not report the moon2510 executable")


@contextmanager
def linux_client(image):
    # The Linux host needs a fixed port inside the container. Docker chooses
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


def wait_for_host(process, log):
    deadline = time.monotonic() + 30
    while time.monotonic() < deadline:
        text = log.read_text(errors="replace")
        match = re.search(r"Waiting for 3 peer\(s\) on [0-9.]+:(\d+)\s", text)
        if match:
            return int(match[1])
        if process.poll() is not None:
            break
        time.sleep(0.05)
    raise RuntimeError(f"{log.name} did not announce a listening socket\n{text}")


def play_leg(folder, clients, published, leg, host, turns, opening, auto_join):
    # Even slots run natively. Odd slots run inside the same Linux container.
    jobs = []

    def launch(slot, address):
        stem = f"{leg}-{slot}"
        if auto_join and slot != host:
            # Launch every guest before waiting for any admission. The
            # filename identifies the process, not its assigned seat.
            args = ["join", address, "--from-host"]
        else:
            args = ["host", address] if slot == host else ["join", address, "--slot", str(slot)]
            if leg == 0:
                args.extend(["--arena", *opening])
            else:
                args.extend(["--arena", "--recover", f"{leg - 1}-{slot}.resume"])
            args.extend(["--host-slot", str(host), "--turns", str(turns)])
        args.extend(["--auto", "--trace", "--record", stem + ".rec",
                     "--save", stem + ".save", "--autosave", stem + ".resume"])
        log = folder / (stem + ".log")
        with log.open("xb") as err, (folder / (stem + ".trace")).open("xb") as out:
            child = subprocess.Popen([*clients[slot % 2], *args], cwd=folder,
                                     stdin=subprocess.DEVNULL, stdout=out, stderr=err)
        jobs.append((child, log))
        return child, log

    try:
        bind = f"0.0.0.0:{PORT}" if host % 2 else "127.0.0.1:0"
        port = wait_for_host(*launch(host, bind))
        for slot in reversed(range(4)):
            if slot == host:
                continue
            if slot % 2 == host % 2:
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
        if auto_join:
            seats = []
            for _, log in jobs[1:]:
                seats.extend(int(s) for s in re.findall(
                    r"(?m)^Joined slot (\d+)$", log.read_text(errors="replace")
                ))
            if sorted(seats) != sorted(set(range(4)) - {host}):
                raise RuntimeError(f"Unexpected automatic assignments {seats}")
            print(f"Simultaneous guests took slots {seats}", flush=True)
    finally:
        for job, _ in jobs:
            if job.poll() is None:
                job.kill()
            job.wait()


def trace_for(client, folder, args):
    result = subprocess.run([*client, *args, "--arena", "--trace"], cwd=folder,
                            timeout=60, capture_output=True)
    if result.returncode:
        raise RuntimeError(result.stderr.decode(errors="replace"))
    return result.stdout


def repair_start(folder, container):
    # Use the same checkpoint as the native interchange job. Only generated
    # game state crosses into the container, never a local game installation.
    subprocess.run(
        ["cargo", "test", "--locked", "--lib", "timed_movement_interchange_repair"],
        cwd=ROOT, env={**os.environ, "MOON_TEST_OUTPUT": str(folder)},
        check=True, timeout=900,
    )
    start = folder / "repair-mid.save"
    subprocess.run(["docker", "cp", str(start), f"{container}:/game/{start.name}"],
                   check=True, timeout=30)
    return ["--load", start.name]


def verify(folder, clients, published_address, opening, end_tick, auto_join):
    native, linux = clients
    budget = sum(turns for _, turns in LEGS)
    reference = trace_for(native, folder, [
        "demo", *opening, "--turns", str(budget), "--save", "whole.save",
    ])
    offset = 0
    for leg, (host, turns) in enumerate(LEGS):
        # Recovery explicitly assigns seats again from identical files.
        play_leg(folder, clients, published_address, leg, host, turns, opening,
                 auto_join and leg == 0)
        for ext in ("trace", "rec", "save", "resume"):
            expected = (folder / f"{leg}-0.{ext}").read_bytes()
            for slot in (1, 2, 3):
                name = f"{leg}-{slot}.{ext}"
                if slot % 2 and ext != "trace":
                    # docker exec streams stdout directly. Read binary artifacts
                    # without a pseudo-terminal or local text-mode conversion.
                    data = subprocess.check_output([*linux[:-1], "cat", name], timeout=30)
                else:
                    data = (folder / name).read_bytes()
                if not data or data != expected:
                    raise RuntimeError(f"{name} differs from slot 0 or is empty")
        trace = (folder / f"{leg}-0.trace").read_bytes()
        for slot, client in enumerate(clients):
            replay = trace_for(client, folder, ["replay", f"{leg}-{slot}.rec"])
            if replay != trace:
                raise RuntimeError(f"Replay differs on leg {leg}, slot {slot}")
        if not reference.startswith(trace, offset):
            raise RuntimeError(f"Leg {leg} differs from the uninterrupted match")
        offset += len(trace)
        tick = int(trace.splitlines()[-1].split()[0])
        if tick <= end_tick or (leg + 1 < len(LEGS) and tick != end_tick + turns * 5):
            raise RuntimeError(f"Leg {leg} ended prematurely at tick {tick}")
        end_tick = tick
        print(f"Host {host} verified through tick {tick}", flush=True)
    final = folder / f"{len(LEGS) - 1}-0.save"
    if offset != len(reference) or final.read_bytes() != (folder / "whole.save").read_bytes():
        raise RuntimeError("The combined trace or final save differs from the uninterrupted match")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--image", default="rust:1-slim-trixie", help="Linux Rust build image")
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--repair", action="store_true",
                      help="start from the four-player repair checkpoint at tick 15")
    mode.add_argument("--auto-join", action="store_true",
                      help="open with three concurrent join --from-host guests")
    args = parser.parse_args()
    local = build_local()
    with TemporaryDirectory(prefix="moon-live-") as work:
        with linux_client(args.image) as (remote, published_address, container):
            opening, start = (repair_start(Path(work), container), 15) if args.repair else (OPENING, 0)
            verify(Path(work), ([local], remote), published_address, opening, start, args.auto_join)
    print("Four peers, two host changes, all replays, checkpoints and traces matched.")
