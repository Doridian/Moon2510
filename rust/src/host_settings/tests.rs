//! Hold the previewed join socket until a competing guest has taken its
//! seat. No sleep or process start order decides who gets the first slot.
use crate::network_status::{Monitor, Progress};
use crate::{Match, options, prepare_observed};
use moon2510::land::Land;
use moon2510::peer::{Lobby, Peer, Recovery, SkirmishMap};
use moon2510::session::Session;
use moon2510::turns::{MachineId, OrderNo};
use moon2510::world::{Command, Player};
use std::fs;
use std::io;
use std::net::{TcpListener, TcpStream};
use std::path::PathBuf;
use std::sync::{Arc, Mutex};
use std::thread::{self, JoinHandle};
use std::time::{Duration, Instant};

const HOST: MachineId = MachineId(2);
const SEED: u64 = 11;
const TURNS: u32 = 7;

fn opening() -> Session {
    moon2510::skirmish::start_match(Land::arena(), 4, None, SEED)
        .unwrap()
        .with_teams(&[0, 1, 1, 0])
        .unwrap()
        .with_fog()
        .unwrap()
}

fn lobby(game: &Session, turns: u32) -> Lobby<'_> {
    Lobby::new(HOST, game)
        .unwrap()
        .with_settings(SkirmishMap::Arena, SEED, turns)
        .unwrap()
        .with_bots(&[MachineId(1)])
        .unwrap()
}

fn wait<T>(mut check: impl FnMut() -> Option<T>) -> T {
    for _ in 0..2000 {
        if let Some(result) = check() {
            return result;
        }
        thread::sleep(Duration::from_millis(3));
    }
    panic!("lobby did not make progress");
}

type Guest = JoinHandle<Result<Match, String>>;

struct Invite {
    dir: PathBuf,
    listener: TcpListener,
    monitor: Arc<Mutex<Monitor>>,
    now: Instant,
}

impl Drop for Invite {
    fn drop(&mut self) {
        let _ = fs::remove_dir_all(&self.dir);
    }
}

impl Invite {
    #[expect(clippy::disallowed_methods, reason = "Inject a fixed transport clock")]
    fn new(name: &str) -> Self {
        let dir = std::env::temp_dir().join(format!("moon-slot-{name}-{}", std::process::id()));
        fs::create_dir(&dir).unwrap();
        let listener = TcpListener::bind(("127.0.0.1", 0)).unwrap();
        listener.set_nonblocking(true).unwrap();
        Self {
            dir,
            listener,
            monitor: Arc::default(),
            now: Instant::now(),
        }
    }

    fn incoming(&self) -> Option<TcpStream> {
        match self.listener.accept() {
            Ok((stream, _)) => Some(stream),
            Err(e) if e.kind() == io::ErrorKind::WouldBlock => None,
            Err(e) => panic!("{e}"),
        }
    }

    fn query(&self, lobby: &mut Lobby<'_>, explicit: bool) -> Guest {
        let address = self.listener.local_addr().unwrap().to_string();
        let mut args = vec![address, "--from-host".into()];
        if explicit {
            args.extend(["--slot".into(), "0".into()]);
        }
        let mut opts = options::parse("join".into(), args.into_iter()).unwrap();
        opts.autosave = Some(self.dir.join("guest.resume"));
        opts.record = Some(self.dir.join("guest.rec").to_str().unwrap().into());
        opts.save = Some(self.dir.join("guest.save").to_str().unwrap().into());
        let progress = Progress(Some(Arc::downgrade(&self.monitor)));
        let job = thread::spawn(move || {
            prepare_observed(opts, None, &progress, None)
                .map(|ready| ready.state)
                .map_err(|e| e.to_string())
        });
        lobby.enqueue(wait(|| self.incoming()), self.now).unwrap();
        job
    }

    fn pending_join(&self, lobby: &mut Lobby<'_>, explicit: bool) -> (Guest, TcpStream) {
        let job = self.query(lobby, explicit);
        let stream = wait(|| {
            assert!(lobby.poll(self.now).is_empty());
            self.incoming()
        });
        (job, stream)
    }

    fn admit(&self, lobby: &mut Lobby<'_>, stream: TcpStream) -> io::Result<MachineId> {
        lobby.enqueue(stream, self.now).unwrap();
        wait(|| lobby.poll(self.now).pop())
    }

    fn rejected(&self, job: Guest, reason: &str) {
        wait(|| {
            assert!(self.incoming().is_none(), "unexpected additional attempt");
            job.is_finished().then_some(())
        });
        let message = job.join().unwrap().err().unwrap();
        assert!(message.contains(reason), "{message}");
        assert!(fs::read_dir(&self.dir).unwrap().next().is_none());
    }
}

fn occupy(lobby: &mut Lobby<'_>, slot: u8) -> JoinHandle<io::Result<Peer>> {
    let listener = TcpListener::bind(("127.0.0.1", 0)).unwrap();
    let stream = TcpStream::connect(listener.local_addr().unwrap()).unwrap();
    let job = thread::spawn(move || Peer::join_host(stream, MachineId(slot), HOST, &opening()));
    assert_eq!(
        lobby.admit(listener.accept().unwrap().0).unwrap(),
        MachineId(slot)
    );
    job
}

#[test]
fn simultaneous_implicit_join_uses_next_open_slot_for_orders_and_outputs() {
    let invite = Invite::new("implicit");
    let mut game = opening();
    let mut lobby = lobby(&game, TURNS);
    let (job, stream) = invite.pending_join(&mut lobby, false);
    let first = occupy(&mut lobby, 0);
    assert!(
        invite
            .admit(&mut lobby, stream)
            .unwrap_err()
            .to_string()
            .contains("duplicate guest slot 0")
    );
    let next = wait(|| invite.incoming());
    assert_eq!(invite.admit(&mut lobby, next).unwrap(), MachineId(3));
    assert!(fs::read_dir(&invite.dir).unwrap().next().is_none());
    let mut host = lobby.start().unwrap();
    let mut first = first.join().unwrap().unwrap();
    let mut guest = job.join().unwrap().unwrap();
    assert_eq!(invite.monitor.lock().unwrap().status.local, 3);
    assert_eq!(guest.player, Player(3));
    assert_eq!(guest.remaining, TURNS);
    let host_job = thread::spawn(move || {
        host.advance(&mut game, &[]).unwrap();
        game.save()
    });
    let first_job = thread::spawn(move || {
        let mut game = opening();
        first.advance(&mut game, &[]).unwrap();
        game.save()
    });
    guest
        .advance(vec![Command::Give {
            to: Player(0),
            amount: 100,
        }])
        .unwrap();
    assert_eq!(guest.game.next_sequences()[0], OrderNo(0));
    assert_eq!(guest.game.next_sequences()[3], OrderNo(1));
    assert_eq!(guest.game.world().credits(Player(0)), 600);
    assert_eq!(guest.game.world().credits(Player(3)), 400);
    let saved = guest.game.save();
    assert_eq!(host_job.join().unwrap(), saved);
    assert_eq!(first_job.join().unwrap(), saved);
    guest.recording.take().unwrap().finish().unwrap();
    let bytes = fs::read(invite.dir.join("guest.rec")).unwrap();
    let replay = moon2510::replay::play(Land::arena(), bytes.as_slice(), |_| {}).unwrap();
    assert_eq!(replay.save(), saved);
    let bytes = fs::read(invite.dir.join("guest.resume")).unwrap();
    assert_eq!(
        Recovery::decode(Land::arena(), &bytes)
            .unwrap()
            .latest()
            .save(),
        saved
    );
}

#[test]
fn explicit_slot_taken_after_preview_never_changes_side() {
    let invite = Invite::new("explicit");
    let game = opening();
    let mut lobby = lobby(&game, TURNS);
    let (job, stream) = invite.pending_join(&mut lobby, true);
    let first = occupy(&mut lobby, 0);
    assert!(invite.admit(&mut lobby, stream).is_err());
    invite.rejected(job, "guest slot 0 is already occupied");
    drop(lobby);
    assert!(first.join().unwrap().is_err());
}

#[test]
fn implicit_join_aborts_on_changed_preview_without_trying_another_slot() {
    let invite = Invite::new("changed");
    let game = opening();
    let (job, stream) = invite.pending_join(&mut lobby(&game, TURNS), false);
    assert!(invite.admit(&mut lobby(&game, TURNS + 1), stream).is_err());
    invite.rejected(job, "turn limit or bot slots changed");
}

#[test]
fn implicit_join_never_takes_a_slot_that_was_closed_at_preview() {
    let invite = Invite::new("bounded");
    let game = opening();
    let mut preview = lobby(&game, TURNS);
    let third = occupy(&mut preview, 3);
    let (job, stream) = invite.pending_join(&mut preview, false);
    drop(preview);
    assert!(third.join().unwrap().is_err());

    // Only P0 was available in the preview. P3 becoming available later
    // must not expand the guest's original set of permitted choices.
    let mut current = lobby(&game, TURNS);
    let first = occupy(&mut current, 0);
    assert!(invite.admit(&mut current, stream).is_err());
    invite.rejected(job, "guest slot 0 is already occupied");
    drop(current);
    assert!(first.join().unwrap().is_err());
}

#[test]
fn implicit_join_reports_no_open_slots_for_a_full_preview() {
    let invite = Invite::new("full");
    let game = opening();
    let mut lobby = lobby(&game, TURNS);
    let guests = [0, 3].map(|id| occupy(&mut lobby, id));
    let job = invite.query(&mut lobby, false);
    wait(|| {
        assert!(lobby.poll(invite.now).is_empty());
        assert!(invite.incoming().is_none());
        job.is_finished().then_some(())
    });
    invite.rejected(job, "No guest slots are currently available");
    drop(lobby);
    for guest in guests {
        assert!(guest.join().unwrap().is_err());
    }
}
