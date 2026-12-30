//! Observe actual fire and movement through the same history as the window.
use super::facing::Headings;
use crate::Result;
use moon2510::{
    deployment::Deployment,
    land::Land,
    mission::{Layer, Mission},
    parameters::Parameters,
    world::{Command, Player, Pos, UnitId, World},
};

const GUNNER: Player = Player(0);
const DEFENDER: Player = Player(1);
const AT: Pos = Pos { x: 7, y: 6 };

fn entry(bytes: &mut Vec<u8>, name: &[u8], fields: &[u32], reference: Option<&[u8]>) {
    bytes.extend((name.len() as u32).to_le_bytes());
    bytes.extend(name);
    bytes.extend(0u32.to_le_bytes());
    bytes.extend((fields.len() as u32).to_le_bytes());
    bytes.extend((0..fields.len()).map(|i| u8::from(i == 24 && reference.is_some())));
    for (i, field) in fields.iter().enumerate() {
        if i == 24
            && let Some(key) = reference
        {
            bytes.extend((key.len() as u32).to_le_bytes());
            bytes.extend(key);
        } else {
            bytes.extend(field.to_le_bytes());
        }
    }
}

fn engagement() -> Result<(World, [UnitId; 3], UnitId)> {
    let mut bytes = b"PAR\0".to_vec();
    for n in [0u32, 2, u32::MAX, 0, 1, 3] {
        bytes.extend(n.to_le_bytes());
    }
    let mut hull = [0; 49];
    hull[0] = 0x00c0_0101;
    hull[14] = 100;
    hull[25] = u32::MAX;
    hull[26] = 1;
    hull[31] = 1;
    entry(&mut bytes, b"hull", &hull, Some(b"screen"));
    let mut gun = [0; 37];
    gun[0] = 0x102;
    gun[25..33].copy_from_slice(&[u32::MAX, 6, 1, 3, 0, 0, 12, 1]);
    entry(&mut bytes, b"gun", &gun, Some(b"round"));
    let mut round = [0; 36];
    round[0] = 0x10401;
    round[32..34].copy_from_slice(&[4, 10]); // Drain the shield first.
    entry(&mut bytes, b"round", &round, None);
    for n in [1u32, 7, 1] {
        bytes.extend(n.to_le_bytes());
    }
    entry(&mut bytes, b"screen", &[100, 15, 4], None);
    bytes.extend([0; 8]);
    let params = Parameters::parse(&bytes)?;

    // Sight radius zero covers the current four-by-four cell. Only one
    // step separates the target from fog on the far side of the boundary.
    let mut map = b"MD\0\x06".to_vec();
    map.extend(0u32.to_le_bytes());
    map.extend(1u32.to_le_bytes());
    map.extend(b"a\0");
    map.extend(0u32.to_le_bytes());
    map.extend(16u16.to_le_bytes());
    map.extend(16u16.to_le_bytes());
    map.extend(0u32.to_le_bytes());
    for x in [6, 7] {
        map.extend(1u32.to_le_bytes());
        map.extend([x, 6]);
    }
    map.extend([0; 14 * 6 + 4]);
    for line in [
        "6,5,0,0,0,100,0,0,-1 hull # gun",
        "6,6,0,0,0,100,0,0,-1 hull # gun",
        "6,7,0,0,0,100,0,0,-1 hull # gun",
        "7,6,0,0,1,100,0,0,0 hull",
    ] {
        map.extend((line.len() as u32).to_le_bytes());
        map.extend(line.as_bytes());
    }
    map.extend(0u32.to_le_bytes());
    let mission = Mission::parse(&map, None)?;
    let game = Deployment::read(Land::flat(16, 16)?, &mission, &params, 12)?
        .start(2)?
        .with_fog()?;
    let w = game.world();
    let guns = [5, 6, 7].map(|y| w.unit_at(Pos { x: 6, y }).unwrap().id());
    let target = w.unit_at(AT).unwrap();
    assert_eq!(target.shield(), Some((15, 15)));
    Ok((w.clone(), guns, target.id()))
}

#[test]
fn shield_flash_refreshes_on_loss_and_keeps_break_age_through_recharge() -> Result<()> {
    let (mut w, guns, target) = engagement()?;
    let mut history = Headings::default();
    history.observe(&w, GUNNER, Layer::Surface);
    assert_eq!(history.shield_flash(target), None);
    // The first two hits spend 10 then 5 charge. The third only hits
    // the hull. Recharge begins four ticks after the first shot.
    for (index, (charge, hp, expected)) in [
        (5, 100, Some((0, false))),
        (0, 95, Some((0, true))),
        (0, 85, Some((1, true))),
        (0, 85, Some((2, true))),
        (1, 85, Some((3, true))),
        (1, 85, Some((4, true))),
        (1, 85, Some((5, true))),
        (1, 85, None),
    ]
    .into_iter()
    .enumerate()
    {
        if let Some(&unit) = guns.get(index) {
            w.issue(GUNNER, Command::Attack { unit, target })?;
        }
        w.step()?;
        let hit = w.unit(target).unwrap();
        assert_eq!((hit.shield(), hit.hp()), (Some((charge, 15)), hp));
        for _ in 0..2 {
            history.observe(&w, GUNNER, Layer::Surface);
            assert_eq!(history.shield_flash(target), expected, "tick {}", w.tick());
            assert!(history.recently_hit(target));
        }
    }
    Ok(())
}

#[test]
fn shield_flash_does_not_cross_fog_perspectives_or_skipped_ticks() -> Result<()> {
    let (mut w, [unit, ..], target) = engagement()?;
    let mut history = Headings::default();
    history.observe(&w, GUNNER, Layer::Surface);
    w.issue(GUNNER, Command::Attack { unit, target })?;
    w.step()?;
    history.observe(&w, GUNNER, Layer::Surface);
    assert_eq!(history.shield_flash(target), Some((0, false)));
    let mut skipped = history.clone();
    let mut switched = history.clone();
    for viewer in [DEFENDER, GUNNER] {
        switched.observe(&w, viewer, Layer::Surface);
        assert_eq!(switched.shield_flash(target), None);
    }

    for to in [Pos { x: 8, y: 6 }, AT] {
        w.issue(DEFENDER, Command::Move { unit: target, to })?;
        w.step()?;
        assert_eq!(w.unit(target).unwrap().pos(), to);
        assert_eq!(w.visible(GUNNER, to), to == AT);
        history.observe(&w, GUNNER, Layer::Surface);
        assert_eq!(history.shield_flash(target), None);
    }
    skipped.observe(&w, GUNNER, Layer::Surface);
    assert_eq!(skipped.shield_flash(target), None);
    Ok(())
}

#[test]
#[ignore = "requires a working GPU adapter or software Vulkan"]
fn offscreen_triangle_shield_contacts_follow_presented_ticks() -> Result<()> {
    use super::{App, gpu};
    use moon2510::turns::{Host, MachineId, OrderNo, OrderSource};
    let (world, guns, target) = engagement()?;
    let mut state = super::tests::client().state.unwrap();
    state.game = crate::Session::new(world, 2)?;
    let mut app = App::new(state);
    app.camera.following = None;
    app.camera.focus = [6., 6.5];
    app.camera.zoom = 4.25;
    let mut board = gpu::BoardRenderer::new(&app)?;
    let mut host = Host::new(2)?;
    let mut source = OrderSource::new(MachineId(0), OrderNo(0))?;
    for (i, unit) in guns[..2].iter().copied().enumerate() {
        host.submit(source.issue(Command::Attack { unit, target })?)?;
        app.state.as_mut().unwrap().game.advance(host.seal()?)?;
        let save = app.state.as_ref().unwrap().game.save();
        for index in 0..5 {
            app.show_frame(index);
            let state = app.state.as_ref().unwrap();
            let w = app.visible_world(state);
            assert_eq!(
                app.headings.shield_flash(target),
                Some((index as u8, i == 1)),
                "tick {}",
                w.tick()
            );
            if index != 1 {
                continue;
            }
            let mut c = gpu::board_canvas();
            c.no_hud = true;
            app.frame(&mut c, state);
            let [x, y] = app.board_view(&c, w).center(AT);
            let first = board.rgba(&c)?;
            // A player arriving on this tick sees the same damaged hull
            // but lacks the observation that triggers the blue rim.
            let mut fresh = Headings::default();
            fresh.observe(w, GUNNER, Layer::Surface);
            let previous = std::mem::replace(&mut app.headings, fresh);
            let mut plain = gpu::board_canvas();
            plain.no_hud = true;
            app.frame(&mut plain, state);
            let baseline = board.rgba(&plain)?;
            app.headings = previous;
            let mut brighter = 0;
            for row in y as usize - 90..y as usize + 90 {
                for col in x as usize - 100..x as usize + 100 {
                    let blue = (row * 1280 + col) * 4 + 2;
                    if first[blue].saturating_sub(baseline[blue]) > 45 {
                        brighter += 1;
                    }
                }
            }
            assert!(brighter > 80, "only {brighter} brighter blue pixels");
            assert!(board.rgba(&c)? == first);
            assert_eq!(state.game.save(), save);
        }
    }
    Ok(())
}
