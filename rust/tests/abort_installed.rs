//! Abort a paid site on the last available turn and rebuild from the refund.
use moon2510::archive::Archive;
use moon2510::parameters::Parameters;
use moon2510::replay::{self, Recorder};
use moon2510::session::{Session, TICKS_PER_TURN};
use moon2510::skirmish::installed_builders;
use moon2510::turns::{MachineId, OrderSource, Turn};
use moon2510::world::{Building, Command, Player, Pos};
use std::io;
use std::path::Path;

const OWNER: Player = Player(0);
const ALLY: Player = Player(2);

fn opening<'a>(data: &'a Archive, params: &Parameters) -> io::Result<(&'a str, Session)> {
    for name in data.missions().filter(|n| !n.contains('!')) {
        let (mission, land) = data.mission(name)?;
        if mission.starts().len() < 3 {
            continue;
        }
        match installed_builders(land, &mission, params, 3, 12) {
            Ok(game) => return Ok((name, game.with_teams(&[7, 3, 7])?.with_fog()?)),
            Err(e) if e.kind() == io::ErrorKind::Unsupported => continue,
            Err(e) => return Err(e),
        }
    }
    panic!("expected a three-player installed builder map");
}

fn advance(
    game: &mut Session,
    tape: &mut Recorder<Vec<u8>>,
    commands: &[Command],
) -> io::Result<()> {
    let mut source = OrderSource::new(MachineId(0), game.next_sequences()[0]).unwrap();
    let turn = Turn {
        number: game.next_turn(),
        orders: commands
            .iter()
            .map(|&cmd| source.issue(cmd).unwrap())
            .collect(),
    };
    let ticks = game.advance(turn.clone())?;
    tape.record(&turn, &ticks)
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_builders_recover_abort_and_respend_the_entire_site_price() -> io::Result<()> {
    let dir = std::env::var_os("MOON_WD").expect("set MOON_WD");
    let data = Archive::open(Path::new(&dir))?;
    let params = data.parameters()?;
    let (name, mut game) = opening(&data, &params)?;
    let mut tape = Recorder::start(Vec::new(), &game)?;
    let w = game.world();
    let builder = w
        .units()
        .find(|u| u.player() == OWNER && u.is_builder())
        .unwrap();
    let unit = builder.id();
    let p = builder.pos();
    let (building, at) = [Building::Factory, Building::Base, Building::PowerPlant]
        .into_iter()
        .find_map(|kind| {
            if w.construction_footprint(kind)?.offsets().count() < 2 {
                return None;
            }
            (p.y.saturating_sub(4)..=p.y + 4)
                .flat_map(|y| (p.x.saturating_sub(4)..=p.x + 4).map(move |x| Pos { x, y }))
                .find(|&at| w.can_place(unit, kind, at))
                .map(|at| (kind, at))
        })
        .expect("expected a multi-tile ED plan beside the starting builder");
    let mesh = params
        .mesh_name(params.ed_building_design(building)?)
        .unwrap();
    let mask = data.mesh(mesh)?.footprint(0)?;
    let site: Vec<_> = w.site_tiles(building, at).unwrap().collect();
    assert!(site.len() > 1);
    assert_eq!(site.len(), mask.offsets().count());
    assert!(site.iter().all(|&tile| mask.contains(at, tile)));
    let price = w.construction_cost(building).unwrap();
    let ticks = usize::from(w.construction_ticks(building).unwrap());
    let turns = ticks.div_ceil(TICKS_PER_TURN);
    assert!(turns > 2);
    assert_eq!(w.credits(OWNER), 20_000);
    assert!((1..20_000).contains(&price));
    assert_eq!(w.construction_refund(unit), None);

    // Leave the owner unable to buy a second site without the exact refund.
    let build = Command::Construct { unit, building, at };
    let gift = Command::Give {
        to: ALLY,
        amount: 20_000 - price,
    };
    advance(&mut game, &mut tape, &[build, gift])?;
    for _ in 1..turns - 1 {
        advance(&mut game, &mut tape, &[])?;
    }
    let (_, land) = data.mission(name)?;
    game = Session::restore(land.clone(), &game.save())?;
    let w = game.world();
    assert!(w.matches_factory_economy(&params)?);
    assert_eq!((w.credits(OWNER), w.credits(ALLY)), (0, 40_000 - price));
    let left = ticks - (turns - 1) * TICKS_PER_TURN;
    let builder = w.unit(unit).unwrap();
    assert_eq!(builder.construction(), Some((building, at, left as u16)));
    assert!(builder.construction_tiles().eq(site.iter().copied()));
    assert_eq!(w.construction_refund(unit), Some(price));

    advance(
        &mut game,
        &mut tape,
        &[Command::CancelConstruction { unit }],
    )?;
    game = Session::restore(land.clone(), &game.save())?;
    let w = game.world();
    assert_eq!((w.credits(OWNER), w.credits(ALLY)), (price, 40_000 - price));
    assert_eq!(w.income(OWNER), 0);
    assert_eq!(w.construction_refund(unit), None);
    assert!(
        w.units()
            .flat_map(|u| u.reserved_tiles())
            .all(|p| !site.contains(&p))
    );
    assert!(w.can_place(unit, building, at));

    advance(&mut game, &mut tape, &[build])?;
    assert_eq!(game.world().credits(OWNER), 0);
    assert_eq!(
        game.world().unit(unit).unwrap().construction(),
        Some((building, at, (ticks - TICKS_PER_TURN) as u16))
    );
    for _ in 1..turns {
        advance(&mut game, &mut tape, &[])?;
    }
    let w = game.world();
    let built = w.unit_at(at).unwrap();
    assert_eq!(built.building(), Some(building));
    assert_eq!(built.footprint(), mask);
    assert!(built.tiles().eq(site));
    assert_eq!(w.construction_refund(unit), None);
    assert_eq!((w.credits(OWNER), w.income(OWNER)), (0, 0));
    let replayed = replay::play(land, tape.finish()?.as_slice(), |_| {})?;
    assert_eq!(replayed.save(), game.save());
    Ok(())
}
