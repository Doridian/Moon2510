//! Installed builder starts can move away from the mission markers to
//! keep the constructors on connected dry ground with access to ore.
use super::*;
use moon2510::skirmish::installed_builders;
use std::path::Path;

const SEED: u64 = 812;

fn options(mode: &str, map: &[&str]) -> Result<Options> {
    let seed = SEED.to_string();
    let flags = ["--players", "2", "--seed", &seed, "--teams", "4,8", "--fog"];
    crate::options::parse(
        mode.into(),
        std::iter::once("--builders")
            .chain(map.iter().copied())
            .chain(flags)
            .map(String::from),
    )
}

fn check_preview(menu: &Setup, dir: &str, member: &str, reference: &Session) -> Result<()> {
    let Map::Mission(path, name) = &menu.opts.map else {
        panic!("expected an installed builder map");
    };
    assert_eq!(path, dir);
    assert_eq!(name, member);
    assert!(menu.opts.builders);
    assert_eq!(menu.game.objective(), Objective::None);
    let world = menu.game.world();
    assert!(world.builder_skirmish() && world.fog_enabled());
    assert_eq!(world.units().count(), 2);
    for (actual, expected) in world.units().zip(reference.world().units()) {
        assert!(actual.is_builder());
        assert_eq!(actual.player(), expected.player());
        assert_eq!(actual.pos(), expected.pos(), "builder start on {member}");
        assert_eq!(world.credits(actual.player()), 20_000);
        assert!(world.mine_deposit(actual.pos()).is_some());
    }
    let direct = options("play", &["--mission", dir, member, "--window"])?;
    let game = crate::prepare(direct)?.state.game;
    assert!(
        menu.game.save() == game.save(),
        "preview differs for {member}"
    );
    Ok(())
}

fn cycle(menu: &mut Setup, forward: bool) {
    assert!(menu.apply(Action::Change(0, forward)).is_none());
    assert!(menu.error.is_none(), "{:?}", menu.error);
}

#[test]
#[ignore = "requires MOON_WD pointing to the installed WDFiles directory"]
fn installed_builder_maps_cycle_between_playable_sites_and_launch_the_preview() -> Result<()> {
    let dir = std::env::var("MOON_WD")?;
    let data = crate::Archive::open(Path::new(&dir))?;
    let params = data.parameters()?;
    let mut names: Vec<_> = data
        .missions()
        .filter(|name| !name.rsplit(['/', '\\']).next().unwrap().starts_with('!'))
        .collect();
    names.sort_by_cached_key(|name| name.to_ascii_lowercase());

    // Probe only the ends of the list. Site placement flood-fills the
    // terrain, so avoid starting every installed map just to test wrapping.
    let mut playable = names.into_iter().filter_map(|name| {
        let (mission, land) = data.mission(name).unwrap();
        match installed_builders(land, &mission, &params, 2, SEED) {
            Ok(game) => Some((name, game)),
            Err(e) if e.kind() == std::io::ErrorKind::Unsupported => None,
            Err(e) => panic!("cannot initialize {name}: {e}"),
        }
    });
    let (first, first_game) = playable.next().unwrap();
    let (second, second_game) = playable.next().unwrap();
    let (last, last_game) = playable.next_back().unwrap();
    let mut menu = Setup::new(options("skirmish", &["--browse", &dir])?)?;
    check_preview(&menu, &dir, first, &first_game)?;
    let opening = menu.game.save();
    cycle(&mut menu, true);
    check_preview(&menu, &dir, second, &second_game)?;
    cycle(&mut menu, false);
    assert!(menu.game.save() == opening);
    cycle(&mut menu, false);
    check_preview(&menu, &dir, last, &last_game)?;
    let preview = menu.game.save();
    cycle(&mut menu, true);
    assert!(menu.game.save() == opening);

    let mut single = Setup::new(options("skirmish", &["--mission", &dir, last])?)?;
    assert!(single.game.save() == preview);
    let launch = single
        .apply(Action::Start)
        .expect("launch installed builders");
    assert!(launch.state.game.save() == preview);
    Ok(())
}
