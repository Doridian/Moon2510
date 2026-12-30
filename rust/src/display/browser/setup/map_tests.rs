//! Compare the setup preview with a direct skirmish on the installed terrain.
use super::*;
use std::collections::BTreeSet;
use std::path::Path;

fn options(mode: &str, map: &[&str]) -> Result<Options> {
    // Pass the WD path and member as individual arguments, including spaces.
    let flags = [
        "--players",
        "2",
        "--seed",
        "712",
        "--teams",
        "15,3",
        "--fog",
    ];
    crate::options::parse(
        mode.into(),
        map.iter().copied().chain(flags).map(String::from),
    )
}

fn stem(member: &str) -> &str {
    let file = member.rsplit(['/', '\\']).next().unwrap();
    file.rsplit_once('.')
        .filter(|(_, ext)| ext.eq_ignore_ascii_case("mis"))
        .map_or(file, |(name, _)| name)
}

fn selected<'a>(opts: &'a Options, dir: &str) -> &'a str {
    let Map::Mission(path, name) = &opts.map else {
        panic!("skirmish did not resolve to a mission map");
    };
    assert_eq!(path, dir);
    assert_eq!(opts.seed, Some(712));
    assert_eq!(opts.players, Some(2));
    assert_eq!(opts.teams.as_deref(), Some(&[15, 3][..]));
    assert!(opts.fog && !opts.builders);
    name
}

fn cycle(menu: &mut Setup, next: bool) {
    assert!(menu.apply(Action::Change(0, next)).is_none());
    assert!(menu.error.is_none(), "{:?}", menu.error);
}

#[test]
#[ignore = "requires MOON_WD pointing to the installed WDFiles directory"]
fn installed_skirmish_maps_cycle_once_and_match_direct_launches() -> Result<()> {
    let dir = std::env::var("MOON_WD")?;
    let data = crate::Archive::open(Path::new(&dir))?;
    let mut expected = Vec::new();
    for member in data.missions() {
        if !stem(member).starts_with('!') && data.mission(member)?.0.starts().len() >= 2 {
            expected.push(member);
        }
    }
    expected.sort_by_cached_key(|member| stem(member).to_lowercase());
    assert!(expected.len() > 1);

    let mut first = 0;
    for (index, &member) in expected.iter().enumerate() {
        let direct = options("play", &["--mission", &dir, member, "--window"])?;
        if !crate::prepare(direct)?.state.game.finished() {
            first = index;
            break;
        }
    }
    expected.rotate_left(first);
    let mut menu = Setup::new(options("skirmish", &["--browse", &dir])?)?;
    assert!(!menu.game.finished());
    let opening = menu.game.save();
    let mut seen = BTreeSet::new();
    for &member in &expected {
        let name = stem(selected(&menu.opts, &dir));
        assert_eq!(name, stem(member));
        assert!(seen.insert(name.to_owned()), "repeated map {name}");
        let direct = options("play", &["--mission", &dir, member, "--window"])?;
        let game = crate::prepare(direct)?.state.game;
        assert_eq!(menu.game.objective(), Objective::None);
        assert!(
            menu.game.save() == game.save(),
            "preview differs for {member}"
        );
        cycle(&mut menu, true);
    }
    assert_eq!(seen.len(), expected.len());
    assert!(seen.iter().any(|name| name.contains(' ')));
    assert!(seen.iter().any(|name| !name.is_ascii()));
    assert_eq!(stem(selected(&menu.opts, &dir)), stem(expected[0]));
    assert!(menu.game.save() == opening);
    cycle(&mut menu, false);
    assert_eq!(
        stem(selected(&menu.opts, &dir)),
        stem(expected.last().unwrap())
    );
    cycle(&mut menu, true);
    assert!(menu.game.save() == opening);

    // A direct choice keeps the same map for local play and for both
    // network roles. Inspect the connection options without opening sockets.
    let explicit = expected.iter().copied().find(|m| !m.is_ascii()).unwrap();
    let mut single = Setup::new(options("skirmish", &["--mission", &dir, explicit])?)?;
    let direct = options("play", &["--mission", &dir, explicit, "--window"])?;
    let save = crate::prepare(direct)?.state.game.save();
    assert!(single.game.save() == save);
    cycle(&mut single, true);
    assert!(!single.catalog.can_cycle(2));
    assert_eq!(selected(&single.opts, &dir), explicit);
    single.apply(Action::Network);
    for host in [true, false] {
        let opts = single.network.as_ref().unwrap().options(&single.opts)?;
        assert!(!opts.setup && opts.window);
        assert!(matches!(
            (&opts.mode, host),
            (Mode::Host(_), true) | (Mode::Join(_), false)
        ));
        assert_eq!(selected(&opts, &dir), explicit);
        if host {
            single.apply(Action::Edit(network::Input::Change(0, true)));
        }
    }
    single.apply(Action::Edit(network::Input::Back));
    assert!(single.apply(Action::Start).unwrap().state.game.save() == save);
    Ok(())
}
