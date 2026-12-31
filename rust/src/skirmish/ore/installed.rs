use crate::archive::Archive;
use crate::deployment::Deployment;
use crate::land::Land;
use crate::mission::Layer;
use crate::session::TICKS_PER_TURN;
use crate::skirmish::bot;
use crate::world::{Command, Player, Pos, World};
use std::path::PathBuf;

type Result<T> = std::result::Result<T, Box<dyn std::error::Error>>;

fn installed(name: &str) -> Result<Archive> {
    let wd = PathBuf::from(std::env::var_os("MOON_WD").unwrap());
    Ok(Archive::parse(std::fs::read(wd.join(name))?)?)
}

fn restore(w: &World) -> Result<World> {
    let bytes = w.snapshot();
    let copy = World::restore(w.land().clone(), &bytes)?;
    assert_eq!(copy.snapshot(), bytes);
    Ok(copy)
}

#[test]
#[ignore = "set MOON_WD to local WDFiles and run in release"]
fn installed_aegeansea_ore_first_deliveries() -> Result<()> {
    let (mission, land) = installed("Levels.wd")?.mission("aegeansea")?;
    let owners = [Player(0), Player(1), Player(2), Player(3)];
    for catalog in ["Parameters.wd", "Update21.wd"] {
        let params = installed(catalog)?.parameters()?;
        let game = Deployment::read(land.clone(), &mission, &params, 12)?
            .start(4)?
            .with_fog()?;
        let mut w = game.world().clone();
        let mut routes = [None; 4];
        let mut loaded = [false; 4];
        let mut paid = [false; 4];
        for _ in 0..700 {
            if w.tick().is_multiple_of(TICKS_PER_TURN as u64) {
                // Every seat plans against the same frame. Issue directly
                // so an invalid command cannot silently become a no-op.
                let batches = owners.map(|p| bot(&w, p));
                for (slot, batch) in batches.into_iter().enumerate() {
                    let owner = owners[slot];
                    for cmd in batch {
                        if !paid[slot]
                            && let Command::Harvest { unit, at } = cmd
                        {
                            let worker = w.unit(unit).unwrap();
                            assert_eq!(worker.player(), owner);
                            assert_eq!(worker.layer(), Layer::Surface);
                            assert!(!worker.is_ship() && !worker.is_aircraft());
                            assert!(
                                !worker.can_attack_ground() && worker.anti_air_damage().is_none()
                            );
                            assert!(w.visible(owner, at) && w.standable(at));
                            assert_eq!(w.resources(at), 255);
                            assert!(routes[slot].replace((unit, at)).is_none());
                        }
                        w.issue(owner, cmd)?;
                    }
                }
            }
            let cash = owners.map(|p| w.credits(p));
            w.step()?;
            for (slot, owner) in owners.into_iter().enumerate() {
                if paid[slot] {
                    continue;
                }
                let (unit, at) = routes[slot].expect("visible ore at each base");
                let worker = w.unit(unit).unwrap();
                assert_eq!(worker.command(), Some(Command::Harvest { unit, at }));
                if !loaded[slot] && worker.cargo() > 0 {
                    assert_eq!(worker.pos(), at);
                    assert_eq!(worker.cargo(), 100);
                    assert_eq!(w.resources(at), 155);
                    let copy = restore(&w)?;
                    assert_eq!(bot(&copy, owner), bot(&w, owner));
                    w = copy;
                    loaded[slot] = true;
                }
                if w.income(owner) > 0 {
                    assert!(loaded[slot]);
                    assert_eq!(w.unit(unit).unwrap().cargo(), 0);
                    assert_eq!(w.income(owner), 100);
                    assert_eq!(w.credits(owner), cash[slot] + 100);
                    paid[slot] = true;
                }
            }
            if paid == [true; 4] {
                break;
            }
        }
        assert_eq!(paid, [true; 4], "{catalog} at tick {}", w.tick());
        restore(&w)?;
    }
    Ok(())
}

#[test]
#[ignore = "set MOON_WD to local WDFiles"]
fn installed_aegeansea_ore_worker_scouts_until_the_deposit_is_visible() -> Result<()> {
    // All four Aegean bases see ore immediately. Give the same ED worker
    // and factory product a flat map with one unseen deposit instead.
    let params = installed("Parameters.wd")?.parameters()?;
    let owner = Player(0);
    let start = |land| -> Result<World> {
        let mut w = World::new(land, 12);
        w.spawn_factory(owner, Pos { x: 2, y: 5 })?;
        w.spawn_profile(
            owner,
            Pos { x: 4, y: 5 },
            params.combat("EDUBU1", &[])?,
            100,
        )?;
        w.spawn(Player(1), Pos { x: 26, y: 59 })?;
        w.set_placed_products([(owner.0, params.placed_product("EDBFA")?.unwrap())].into())?;
        w.enable_fog()?;
        Ok(w)
    };
    let land = Land::flat(32, 64)?;
    let scout = bot(&start(land.clone())?, owner);
    let [Command::Move { unit, to: at }] = *scout.as_slice() else {
        panic!("expected one scout order, got {scout:?}");
    };
    let mut w = start(land.with_deposit(at.x, at.y, 255))?;
    assert!(!w.explored(owner, at));
    assert_eq!(bot(&w, owner), scout);
    for _ in 0..100 {
        let batch = bot(&w, owner);
        for command in batch {
            if matches!(command, Command::Harvest { .. }) {
                assert!(w.visible(owner, at));
                assert_eq!(command, Command::Harvest { unit, at });
                w.issue(owner, command)?;
                return Ok(());
            }
            w.issue(owner, command)?;
        }
        for _ in 0..TICKS_PER_TURN {
            w.step()?;
        }
    }
    panic!("scout never switched to harvesting at {at:?}");
}
