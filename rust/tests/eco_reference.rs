//! Local differential check against port/runtime/eco_machine.h. The same
//! deterministic stand-ins answer game calls on both sides. The C process
//! only receives parsed inputs from the user's local installation.
use moon2510::archive::Archive;
use moon2510::eco::{Script, machine, native_args};
use std::fmt::Write as _;
use std::io::Write;
use std::process::{Command, Stdio};
use std::{env, fs, thread};

fn run(script: &Script, entry: u32, seed: u32) -> String {
    let mut vars: Vec<_> = (0..script.variables_size() / 4)
        .map(|i| ((seed + 3 * i) % 5) as i32 - 1)
        .collect();
    let args: [i32; 16] = std::array::from_fn(|i| ((seed + 5 * i as u32) % 6) as i32 - 1);
    let mut calls = 0u32;
    let mut trace = 0u32;
    let result = machine::run(
        script,
        entry,
        &mut vars,
        0xbeef0,
        &args,
        &mut |id, stack, _| {
            let count = native_args(id).unwrap();
            for value in std::iter::once(id).chain(stack[..count].iter().map(|n| *n as u32)) {
                trace = (trace ^ value).wrapping_mul(16777619);
            }
            calls += 1;
            Ok((count, ((seed + calls * 3 + id) % 7) as i32 - 2))
        },
    );
    let mut line = format!(
        "{} {} {calls} {trace}",
        u8::from(result.is_err()),
        result.unwrap_or(0)
    );
    for word in vars {
        write!(line, " {word}").unwrap();
    }
    line
}

#[test]
#[ignore = "set MOON_ECO to the local WDFiles directory, needs a C compiler"]
fn compare_installed_scripts() {
    let root = std::path::PathBuf::from(env::var_os("MOON_ECO").unwrap());
    let dir = env::temp_dir().join(format!("moon-eco-{}", std::process::id()));
    fs::create_dir(&dir).unwrap();
    let exe = dir.join("reference");
    let compiled = Command::new(env::var_os("CC").unwrap_or_else(|| "cc".into()))
        .args([
            "-std=c11",
            "-O1",
            "-Wall",
            "-Wextra",
            "-Werror",
            "tests/support/eco_reference.c",
            "-o",
        ])
        .arg(&exe)
        .status()
        .unwrap();
    assert!(compiled.success());
    let mut request: Vec<u8> = (0..1346).map(|i| native_args(i).unwrap() as u8).collect();
    let mut expected = Vec::new();
    let mut scripts = 0;
    for path in ["Scripts.wd", "Update001.wd", "update002.wd", "Update21.wd"] {
        let archive = Archive::parse(fs::read(root.join(path)).unwrap()).unwrap();
        for name in archive.scripts() {
            let s = archive.script(name).unwrap();
            scripts += 1;
            request.extend((s.code().len() as u32).to_le_bytes());
            request.extend(s.code());
            request.extend(s.variables_size().to_le_bytes());
            request.extend((s.links().len() as u32).to_le_bytes());
            for (&at, &id) in s.links() {
                request.extend(at.to_le_bytes());
                request.extend(id.to_le_bytes());
            }
            let entries: Vec<_> = s
                .states()
                .iter()
                .chain(s.events().iter().chain(s.handlers()).filter(|&&pc| pc != 0))
                .copied()
                .collect();
            request.extend((entries.len() as u32 * 4).to_le_bytes());
            for pc in entries {
                for seed in 1u32..=4 {
                    request.extend(pc.to_le_bytes());
                    request.extend(seed.to_le_bytes());
                    expected.push((
                        format!("{path}/{name} at {pc} seed {seed}"),
                        run(&s, pc, seed),
                    ));
                }
            }
        }
    }
    request.extend(0u32.to_le_bytes());
    let mut child = Command::new(&exe)
        .stdin(Stdio::piped())
        .stdout(Stdio::piped())
        .spawn()
        .unwrap();
    let mut input = child.stdin.take().unwrap();
    let writer = thread::spawn(move || input.write_all(&request));
    let output = child.wait_with_output().unwrap();
    writer.join().unwrap().unwrap();
    fs::remove_file(exe).unwrap();
    fs::remove_dir(dir).unwrap();
    assert!(output.status.success());
    let response = String::from_utf8(output.stdout).unwrap();
    assert!(scripts > 0 && !expected.is_empty());
    assert_eq!(response.lines().count(), expected.len());
    let mut faults = 0;
    for ((label, rust), reference) in expected.iter().zip(response.lines()) {
        assert_eq!(rust, reference, "{label}");
        faults += usize::from(rust.starts_with("1 "));
    }
    eprintln!(
        "Compared {scripts} script images and {} invocations, including {faults} matching errors",
        expected.len()
    );
}
