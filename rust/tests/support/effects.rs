//! Self-contained sound packs and a replay with a known first shot.
use moon2510::land::Land;
use moon2510::replay::Recorder;
use moon2510::session::Session;
use moon2510::turns::{Host, MachineId, OrderSource};
use moon2510::world::{Command, Player, Pos, World};

fn header(rate: u32, channels: u16, size: u32) -> Vec<u8> {
    let stride = channels * 2;
    let mut bytes = b"RIFF".to_vec();
    bytes.extend((size + 36).to_le_bytes());
    bytes.extend(b"WAVEfmt ");
    bytes.extend(16u32.to_le_bytes());
    bytes.extend(1u16.to_le_bytes()); // PCM
    bytes.extend(channels.to_le_bytes());
    bytes.extend(rate.to_le_bytes());
    bytes.extend((rate * u32::from(stride)).to_le_bytes());
    bytes.extend(stride.to_le_bytes());
    bytes.extend(16u16.to_le_bytes());
    bytes.extend(b"data");
    bytes.extend(size.to_le_bytes());
    bytes
}

pub fn samples(wav: &[u8], ticks: u32) -> &[u8] {
    let size = ticks * 2205 * 4;
    assert_eq!(wav.len(), 44 + size as usize);
    assert_eq!(&wav[..44], header(44100, 2, size));
    &wav[44..]
}

pub fn archive() -> Vec<u8> {
    let mut data = b"\xff\xa1\xd0\x10WD\0\x02".to_vec();
    let mut directory = vec![0; 8]; // timestamp
    directory.extend(7u16.to_le_bytes());
    let mut add = |path: &str, bytes: &[u8]| {
        directory.push(path.len() as u8);
        directory.extend(path.as_bytes());
        directory.push(0); // uncompressed
        let size = bytes.len() as u32;
        for word in [data.len() as u32, size, size] {
            directory.extend(word.to_le_bytes());
        }
        data.extend(bytes);
    };
    // A short synthetic click with no DC offset.
    let mut click = header(22050, 1, 512);
    for i in 0..256 {
        let sample: i16 = if i % 16 < 8 { 12000 } else { -12000 };
        click.extend(sample.to_le_bytes());
    }
    for (folder, packs) in [
        ("SHT", &["SHT_SC", "SHT_HE", "SHT_HL"][..]),
        ("EXPL", &["EXP_FS_G", "EXP_FM_G"][..]),
    ] {
        let path = format!("{folder}\\tone.wav");
        add(&format!("Wave22kH\\{path}"), &click);
        let mut pack = b"WPK\0".to_vec();
        // Version zero, one entry in the first lot, volume 100.
        for word in [0, 1, 0, 0, path.len() as u32 + 5, 100] {
            pack.extend(word.to_le_bytes());
        }
        pack.extend(path.as_bytes());
        pack.push(0);
        for name in packs {
            add(&format!("Sounds\\{name}.wpk"), &pack);
        }
    }
    directory.extend((directory.len() as u32 + 4).to_le_bytes());
    data.extend(directory);
    data
}

pub fn duel() -> (Vec<u8>, Vec<u8>) {
    let mut world = World::new(Land::arena(), 12);
    let from = Pos { x: 16, y: 7 };
    let to = Pos { x: 17, y: 7 };
    let unit = world.spawn(Player(0), from).unwrap();
    let target = world.spawn(Player(1), to).unwrap();
    let mut game = Session::new(world, 2).unwrap().with_fog().unwrap();
    let mut tape = Recorder::start(Vec::new(), &game).unwrap();
    game.capture_frames();
    for n in 0..3 {
        let mut host = Host::resume(game.next_turn(), game.next_sequences()).unwrap();
        if n == 1 {
            let mut source = OrderSource::new(MachineId(0), game.next_sequences()[0]).unwrap();
            let order = source.issue(Command::Attack { unit, target }).unwrap();
            assert!(host.submit(order).unwrap());
        }
        let turn = host.seal().unwrap();
        let ticks = game.advance(turn.clone()).unwrap();
        tape.record(&turn, &ticks).unwrap();
        if n == 1 {
            let shot = game.frame(0);
            assert_eq!(shot.tick(), 6);
            assert!(shot.visible(Player(0), to));
            assert_eq!(shot.shots(), &[(from, to)]);
        }
    }
    (tape.finish().unwrap(), game.save())
}
