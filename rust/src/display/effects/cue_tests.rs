use super::{App, Canvas, Cues, PACKS, Pos, Result, gather};
use crate::display::tests::client;
use moon2510::{
    land::Land,
    mission::Layer,
    session::{Session, TICKS_PER_TURN},
    turns::Host,
    world::{Command, Player, World},
};

const FROM: Pos = Pos { x: 11, y: 4 };
const TO: Pos = Pos { x: 12, y: 4 };

fn battle(viewer: Player) -> Result<App> {
    let mut world = World::new(Land::flat(48, 16)?, 4);
    // The shot crosses a sight-cell boundary. P0 sees the whole exchange,
    // P3 sees only the shooter, and P4 sees only the target.
    world.spawn(Player(0), Pos { x: 4, y: 4 })?;
    let unit = world.spawn(Player(1), FROM)?;
    let target = world.spawn(Player(2), TO)?;
    world.spawn(Player(3), Pos { x: 1, y: 4 })?;
    world.spawn(Player(4), Pos { x: 22, y: 4 })?;
    world.issue(Player(1), Command::Attack { unit, target })?;
    let mut state = client().state.unwrap();
    state.game = Session::new(world, 5)?.with_fog()?;
    state.player = viewer;
    Ok(App::renderer(state))
}

fn sounds(app: &App, c: &Canvas) -> Vec<(usize, f32)> {
    let mut cues = Cues::default();
    gather(&mut cues, app, c);
    cues.events().collect()
}

#[test]
fn the_presented_shot_needs_both_endpoints_in_sight() -> Result<()> {
    let c = Canvas::new(1200, 740);
    for (viewer, sight) in [
        (Player(0), [true, true]),
        (Player(3), [true, false]),
        (Player(4), [false, true]),
    ] {
        let mut app = battle(viewer)?;
        let state = app.state.as_mut().unwrap();
        state.game.advance(Host::new(5)?.seal()?)?;
        app.show_frame(0);
        let w = app.visible_world(app.state.as_ref().unwrap());
        assert_eq!(w.shots(), &[(FROM, TO)]);
        assert_eq!([FROM, TO].map(|p| w.visible(viewer, p)), sight);
        let view = app.board_view(&c, w);
        assert!(
            [FROM, TO]
                .iter()
                .all(|&p| view.on_board(&c, view.center(p)))
        );
        if viewer == Player(0) {
            let pan = 2. * (view.center(FROM)[0] / c.w) - 1.;
            assert_eq!(sounds(&app, &c), [(0, pan)]);
            app.camera.layer = Layer::Tunnel;
            assert!(sounds(&app, &c).is_empty());
            app.camera.layer = Layer::Surface;
            app.camera.zoom = 3.;
            app.camera.focus = [41., 4.];
            let cropped = app.board_view(&c, w);
            assert!(!cropped.on_board(&c, cropped.center(FROM)));
            assert!(sounds(&app, &c).is_empty());
        } else {
            assert!(sounds(&app, &c).is_empty());
        }
    }
    Ok(())
}

#[test]
fn a_lingering_explosion_only_sounds_on_its_first_tick() -> Result<()> {
    let mut app = battle(Player(0))?;
    let c = Canvas::new(1200, 740);
    let mut host = Host::new(5)?;
    let mut ages = Vec::new();
    for _ in 0..8 {
        app.state.as_mut().unwrap().game.advance(host.seal()?)?;
        for index in 0..TICKS_PER_TURN {
            app.show_frame(index);
            let explosions = sounds(&app, &c)
                .into_iter()
                .filter(|&(kind, _)| kind == 4)
                .count();
            if let Some(burst) = app.headings.bursts().first() {
                assert_eq!(burst.tile, TO);
                ages.push(burst.age);
                assert_eq!(explosions, usize::from(burst.age == 0));
            } else {
                assert_eq!(explosions, 0);
            }
        }
    }
    assert!(ages.starts_with(&[0, 1, 2]));
    Ok(())
}

#[test]
fn each_sound_keeps_the_first_pan_per_quarter() {
    let mut cues = Cues::default();
    for x in [0.125, 0., 0.25, 0.375, 0.5, 0.75, 1.] {
        cues.insert(0, x);
    }
    cues.insert(1, 0.);
    assert_eq!(
        cues.events().collect::<Vec<_>>(),
        [(1, -1.), (0, -0.75), (0, -0.5), (0, 0.), (0, 0.5),]
    );
}

#[test]
fn a_full_screen_prioritizes_explosions_and_hits_within_twelve_cues() {
    let mut cues = Cues::default();
    for kind in 0..PACKS.len() {
        for x in [0., 0.25, 0.5, 1.] {
            cues.insert(kind, x);
        }
    }
    let kinds: Vec<_> = cues.events().map(|(kind, _)| kind).collect();
    assert_eq!(kinds, [4, 4, 4, 4, 3, 3, 3, 3, 2, 2, 2, 2]);
}
