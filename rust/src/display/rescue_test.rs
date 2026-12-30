//! A failed exchange leaves exactly one exportable recovery point. Exercise
//! the graphical client's worker without opening a window or starting a GPU.
use super::tests::client;
use crate::Result;
use moon2510::peer::{Peer, Recovery};
use moon2510::replay::{Recorder, Replay};
use moon2510::session::{Session, TICKS_PER_TURN};
use moon2510::turns::{MachineId, OrderNo};
use moon2510::world::{Command, Player};
use std::fs;
use std::io;
use std::net::{TcpListener, TcpStream};
use std::path::PathBuf;
use std::thread;
use std::time::Duration;

fn sockets() -> io::Result<(TcpStream, TcpStream)> {
    let timeout = Duration::from_secs(5);
    let listener = TcpListener::bind(("127.0.0.1", 0))?;
    let guest = TcpStream::connect_timeout(&listener.local_addr()?, timeout)?;
    let (host, _) = listener.accept()?;
    for stream in [&host, &guest] {
        stream.set_read_timeout(Some(timeout))?;
        stream.set_write_timeout(Some(timeout))?;
    }
    Ok((host, guest))
}

#[test]
fn disconnected_host_exports_only_confirmed_orders_and_rejoins_as_guest() -> Result<()> {
    let mut app = client();
    let state = app.state.as_mut().unwrap();
    let land = state.game.world().land().clone();
    let mut tape = Recorder::start(Vec::new(), &state.game)?;
    let [ours, theirs] = [Player(0), Player(1)].map(|player| {
        state
            .game
            .world()
            .units()
            .find(|u| u.player() == player && u.production().is_some())
            .unwrap()
            .id()
    });
    let buy = |unit| Command::Produce { unit };
    let mut remote = Session::restore(land.clone(), &state.game.save())?;
    let (server, link) = sockets()?;
    let mut guest = thread::scope(|scope| -> io::Result<_> {
        let joining = scope.spawn(|| Peer::join(link, MachineId(1), &remote));
        state.peer = Some(Peer::host(vec![server], &state.game)?);
        joining.join().unwrap()
    })?;

    app.running = true;
    app.queue(&[buy(ours)])?;
    app.submit()?;
    let first = guest.advance(&mut remote, &[buy(theirs)])?;
    app.finish_exchange()?;
    tape.record(guest.last_turn().unwrap(), &first)?;
    let confirmed = remote.save();
    assert_eq!(app.state.as_ref().unwrap().game.save(), confirmed);
    assert!(app.error.is_none() && app.rescue.is_none());
    assert_eq!(remote.world().tick(), TICKS_PER_TURN as u64);
    let backup = guest.recovery(&remote)?;

    // Trigger a real EOF while the host awaits the second proposal.
    // Neither the cancellation nor its sequence number may be committed.
    let dir = std::env::temp_dir().join(format!("moon-rescue-{}", std::process::id()));
    fs::create_dir(&dir)?;
    app.show_frame(TICKS_PER_TURN);
    let cancel = Command::CancelProduction { unit: ours };
    app.queue(&[cancel])?;
    assert_eq!(app.inputs, [cancel]);
    app.submit()?;
    assert!(app.state.is_none() && app.exchange.is_some());
    app.save_after_exchange = true;
    drop(guest);
    app.finish_exchange()?;
    assert!(app.error.is_some() && app.rescue.is_some());
    assert!(app.state.is_none() && app.exchange.is_none());
    assert!(!app.running && !app.save_after_exchange);
    assert!(app.inputs.is_empty() && app.undo.is_empty());
    app.queue(&[cancel])?;
    app.submit()?;
    assert!(app.inputs.is_empty() && app.undo.is_empty());
    assert!(app.state.is_none() && app.exchange.is_none());
    assert!(fs::read_dir(&dir)?.next().is_none());

    let rescue = app.rescue.as_mut().unwrap();
    rescue.save_in(&dir.join("missing"));
    assert!(fs::read_dir(&dir)?.next().is_none());
    rescue.save_in(&dir);
    let name = format!("moon-p0-t{}.resume", remote.world().tick());
    let bytes = fs::read(dir.join(&name))?;
    assert_eq!(bytes, backup.encode()?);
    rescue.save_in(&dir);
    assert_eq!(fs::read_dir(&dir)?.count(), 1);
    assert_eq!(fs::read(dir.join(name))?, bytes);
    fs::remove_dir_all(&dir)?;
    let exported = Recovery::decode(land.clone(), &bytes)?;
    assert_eq!(exported.latest().save(), confirmed);
    assert_eq!(exported.latest().next_sequences(), &[OrderNo(1); 2]);

    // The original guest now hosts. A fresh purchase uses the sequence
    // number previously proposed by the discarded cancellation.
    let (server, link) = sockets()?;
    let joining = thread::spawn(move || -> io::Result<_> {
        let (mut peer, mut game) = Peer::rejoin(link, MachineId(0), MachineId(1), exported)?;
        let ticks = peer.advance(&mut game, &[buy(ours)])?;
        Ok((ticks, game.save()))
    });
    let (mut host, mut game) = Peer::recover_as(vec![server], MachineId(1), backup)?;
    assert_eq!(game.save(), confirmed);
    let second = host.advance(&mut game, &[buy(theirs)])?;
    assert_eq!(joining.join().unwrap()?, (second, game.save()));
    tape.record(host.last_turn().unwrap(), &second)?;
    for factory in [ours, theirs] {
        assert_eq!(
            game.world().unit(factory).unwrap().production(),
            Some((2, 10))
        );
    }
    assert_eq!(game.next_sequences(), &[OrderNo(2); 2]);
    let recording = tape.finish()?;
    let (mut played, mut replay) = Replay::open(land, recording.as_slice())?;
    assert_eq!(replay.advance(&mut played)?, Some(first));
    assert_eq!(played.save(), confirmed);
    assert_eq!(replay.advance(&mut played)?, Some(second));
    assert!(replay.advance(&mut played)?.is_none());
    assert_eq!(played.save(), game.save());
    if let Some(out) = std::env::var_os("MOON_TEST_OUTPUT") {
        fs::write(PathBuf::from(out).join("rescue.resume"), bytes)?;
    }
    Ok(())
}
