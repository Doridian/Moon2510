//! Recover the ED6 carriers across a lost confirmation on each of
//! pickup, delivery and payment. Everyone compares against a recording
//! made without a disconnect, including the three replayed turns.
use super::{Replay, Session, dam_land, native, native_outputs};
use crate::peer::{Peer, Recovery};
use crate::turns::MachineId;
use std::fs;
use std::net::{TcpListener, TcpStream};
use std::path::Path;

fn play(slot: u8, ports: [u16; 3], listener: TcpListener, checkpoint: &Path, recording: &Path) {
    let bytes = fs::read(checkpoint.join("dam-mid.save")).unwrap();
    let tape = fs::read(recording.join("dam.rec")).unwrap();
    let mut resume = Recovery::new(&Session::restore(dam_land(), &bytes).unwrap());
    for (host, start, end) in [(0, 200, 220), (1, 215, 270), (2, 265, 305), (0, 300, 355)] {
        let (mut peer, mut game) = if slot == host {
            let links = (0..2).map(|_| listener.accept().unwrap().0).collect();
            Peer::recover_as(links, MachineId(host), resume)
        } else {
            let link = TcpStream::connect(("127.0.0.1", ports[usize::from(host)])).unwrap();
            Peer::rejoin(link, MachineId(slot), MachineId(host), resume)
        }
        .unwrap();
        assert_eq!(game.world().tick(), start);
        let (mut reference, mut playback) = Replay::open(dam_land(), tape.as_slice()).unwrap();
        while reference.world().tick() < start {
            playback.advance(&mut reference).unwrap().unwrap();
        }
        assert!(game.save() == reference.save());
        // From tick 200 to 355 the recording contains only empty turns.
        // Keep one seat's autosave a turn behind the other two.
        let mut saved = None;
        while game.world().tick() < end {
            let ticks = peer.advance(&mut game, &[]).unwrap();
            assert_eq!(ticks, playback.advance(&mut reference).unwrap().unwrap());
            if game.world().tick() == end && slot == (host + 1) % 3 && end != 355 {
                continue;
            }
            saved = Some(peer.encode_recovery(&game).unwrap());
        }
        assert!(game.save() == reference.save());
        resume = Recovery::decode(dam_land(), &saved.unwrap()).unwrap();
    }
}

#[test]
#[ignore = "requires native replay artifacts and loopback TCP"]
fn interchange_dam_handoff() {
    let Some(builds) = native_outputs() else {
        return live_dam_peer();
    };
    let roots = native::roles(&builds);
    let listeners = roots.map(|_| TcpListener::bind(("127.0.0.1", 0)).unwrap());
    let ports = listeners.each_ref().map(|l| l.local_addr().unwrap().port());
    std::thread::scope(|scope| {
        for (slot, listener) in listeners.into_iter().enumerate() {
            scope.spawn(move || {
                play(
                    slot as u8,
                    ports,
                    listener,
                    roots[slot],
                    roots[(slot + 1) % 3],
                );
            });
        }
    });
}

// Run one role per process over three forwarded loopback ports. Launch
// slots 0, 1 then 2. Each process reads only its own native files.
fn live_dam_peer() {
    let slot: u8 = std::env::var("MOON_DAM_SLOT").unwrap().parse().unwrap();
    let base: u16 = std::env::var("MOON_DAM_PORT").unwrap().parse().unwrap();
    let dir = std::path::PathBuf::from(std::env::var_os("MOON_TEST_OUTPUT").unwrap());
    let ports = [base, base + 1, base + 2];
    let listener = TcpListener::bind(("127.0.0.1", ports[usize::from(slot)])).unwrap();
    eprintln!("ED6 slot {slot} ready");
    play(slot, ports, listener, &dir, &dir);
}
