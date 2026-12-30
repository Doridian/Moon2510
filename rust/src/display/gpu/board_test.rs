//! Present a real turn on the same surface and GPU buffers. A site
//! completes on the last tick. A second, identical site stays under fog.
use super::*;
use crate::display::{App, art, tests::client};
use moon2510::{
    session::TICKS_PER_TURN,
    skirmish,
    turns::{Host, MachineId, OrderNo, OrderSource},
    world::{Building, Command, Player, Pos},
};

#[test]
#[ignore = "requires a GPU adapter"]
fn offscreen_triangle_basin_construction_and_fog() -> Result<()> {
    let mut state = client().state.unwrap();
    state.game = skirmish::builders(2, 12)?.with_fog()?;
    let mut control = skirmish::builders(2, 12)?.with_fog()?;
    let mut host = Host::new(2)?;
    let near = Pos { x: 9, y: 8 };
    let far = Pos { x: 54, y: 53 };
    for (slot, at) in [(0, near), (1, far)] {
        let mut source = OrderSource::new(MachineId(slot), OrderNo(0))?;
        let builder = state
            .game
            .world()
            .units()
            .find(|u| u.player() == Player(slot) && u.is_builder())
            .unwrap();
        host.submit(source.issue(Command::Construct {
            unit: builder.id(),
            building: Building::PowerPlant,
            at,
        })?)?;
    }
    let mut app = App::new(state);
    app.camera.following = None;
    app.camera.zoom = 3.;
    let (mut renderer, target) = board_target(&app)?;
    for _ in 0..4 {
        let turn = host.seal()?;
        let expected = control.advance(turn.clone())?;
        let actual = app.state.as_mut().unwrap().game.advance(turn)?;
        assert_eq!(actual, expected);
    }
    for (index, at) in [
        (TICKS_PER_TURN - 2, near),
        (TICKS_PER_TURN - 1, near),
        (TICKS_PER_TURN - 1, far),
    ] {
        app.show_frame(index);
        app.camera.focus = [f32::from(at.x) + 0.5, f32::from(at.y) + 0.5];
        let state = app.state.as_ref().unwrap();
        let world = app.visible_world(state);
        let complete = index == TICKS_PER_TURN - 1;
        assert_eq!(world.unit_at(at).is_some(), complete);
        assert_eq!(world.visible(state.player, at), at == near);
        let mut c = Canvas::new(target.width(), target.height());
        app.frame(&mut c, state);
        renderer.draw(&target, &c.vertices, Some(&c.placements))?;
        let frame = read_frame(&renderer, &target)?;
        let [x, y] = app
            .board_view(&c, world)
            .center(at)
            .map(|v| (v * c.scale).round() as usize);
        let row = target.width() as usize * 4;
        // Sample only the interior of the cell to ignore edge coverage.
        // Count solid colors instead of comparing driver-specific images.
        let count = |rgb: u32| {
            let [_, r, g, b] = rgb.to_be_bytes();
            frame
                .chunks_exact(row)
                .skip(y - 28)
                .take(56)
                .flat_map(|line| line[(x - 28) * 4..(x + 28) * 4].as_chunks::<4>().0)
                .filter(|p| p[..3] == [r, g, b])
                .count()
        };
        if at == far {
            assert_eq!(count(0x0f1b27), 56 * 56);
        } else {
            assert!(count(art::team(state.player)) > 24);
            assert_eq!(
                count(0x936423) > 24,
                !complete,
                "scaffold at tick {}",
                world.tick()
            );
            assert_eq!(
                count(0x53697a) > 24,
                complete,
                "plant at tick {}",
                world.tick()
            );
        }
        assert!(state.game.save() == control.save());
    }
    Ok(())
}
