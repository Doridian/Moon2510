//! A turn at a time. Only the commands leave this terminal.
use moon2510::turns::ORDERS_PER_MACHINE;
use moon2510::world::{Building, Command, Player, Pos, UnitId, World};
use std::collections::BTreeMap;
use std::io::{self, BufRead, Write};

pub fn prompt(world: &World, player: Player) -> io::Result<Option<Vec<Command>>> {
    read_turn(world, player, io::stdin().lock(), io::stdout().lock())
}

fn read_turn(
    world: &World,
    player: Player,
    mut input: impl BufRead,
    mut out: impl Write,
) -> io::Result<Option<Vec<Command>>> {
    draw(world, player, &mut out)?;
    if let Some(spare) = world.spare_power(player) {
        writeln!(
            out,
            "Power available {spare}    plant ID X Y    factory ID X Y    (adjacent tile)"
        )?;
    }
    writeln!(
        out,
        "move ID X Y    attack ID TARGET    harvest ID X Y    stop ID    build ID"
    )?;
    writeln!(
        out,
        "Separate commands with commas. Enter passes. Type quit to leave."
    )?;
    loop {
        write!(out, "P{} > ", player.0)?;
        out.flush()?;
        let mut line = String::new();
        if input.read_line(&mut line)? == 0 || line.trim() == "quit" {
            return Ok(None);
        }
        match commands(world, player, line.trim()) {
            Ok(turn) => return Ok(Some(turn)),
            Err(error) => writeln!(out, "{error}. Re-enter the whole turn.")?,
        }
    }
}

fn command(input: &str) -> Result<Command, &'static str> {
    let id = |s: &str| {
        s.parse()
            .ok()
            .and_then(UnitId::new)
            .ok_or("expected a positive unit ID")
    };
    let coord = |s: &str| s.parse().map_err(|_| "expected a map coordinate");
    Ok(
        match input.split_whitespace().collect::<Vec<_>>().as_slice() {
            ["stop", unit] => Command::Stop { unit: id(unit)? },
            ["build", unit] => Command::Produce { unit: id(unit)? },
            [kind @ ("plant" | "factory"), unit, x, y] => Command::Construct {
                unit: id(unit)?,
                building: if *kind == "plant" {
                    Building::PowerPlant
                } else {
                    Building::Factory
                },
                at: Pos {
                    x: coord(x)?,
                    y: coord(y)?,
                },
            },
            ["attack", unit, target] => Command::Attack {
                unit: id(unit)?,
                target: id(target)?,
            },
            ["harvest", unit, x, y] => Command::Harvest {
                unit: id(unit)?,
                at: Pos {
                    x: coord(x)?,
                    y: coord(y)?,
                },
            },
            ["move", unit, x, y] => Command::Move {
                unit: id(unit)?,
                to: Pos {
                    x: coord(x)?,
                    y: coord(y)?,
                },
            },
            _ => return Err("expected move, attack, harvest, stop, build, plant or factory"),
        },
    )
}

fn commands(world: &World, player: Player, line: &str) -> Result<Vec<Command>, String> {
    if line.is_empty() {
        return Ok(Vec::new());
    }
    // Try the entire batch on a private copy. Two build requests can each
    // be affordable alone while the pair would overdraw the same account.
    let mut preview = world.clone();
    let mut orders = Vec::new();
    for (i, text) in line.split(',').enumerate() {
        let n = i + 1;
        if n > ORDERS_PER_MACHINE as usize {
            return Err(format!(
                "Each turn allows up to {ORDERS_PER_MACHINE} commands"
            ));
        }
        let order = command(text).map_err(|e| format!("Command {n}, {e}"))?;
        preview
            .issue(player, order)
            .map_err(|e| format!("Command {n}, {e}"))?;
        orders.push(order);
    }
    Ok(orders)
}

fn draw(world: &World, player: Player, out: &mut impl Write) -> io::Result<()> {
    let map = world.land();
    let focus = world
        .units()
        .find(|u| u.player() == player)
        .map(|u| u.pos())
        .unwrap_or(Pos {
            x: map.width() / 2,
            y: map.height() / 2,
        });
    let mut cells = BTreeMap::new();
    let mut width = map.width().to_string().len() + 1;
    for unit in world.units() {
        let base = if unit.is_factory() || unit.is_power_plant() {
            b'A'
        } else {
            b'a'
        };
        let letter = char::from(base + unit.player().0);
        let label = format!("{letter}{}", unit.id().get());
        width = width.max(label.len() + 1);
        cells.insert((unit.pos().x, unit.pos().y), label);
    }
    let cols = map.width().min((74 / width) as u16);
    let rows = map.height().min(16);
    let left = focus.x.saturating_sub(cols / 2).min(map.width() - cols);
    let top = focus.y.saturating_sub(rows / 2).min(map.height() - rows);
    let xs = left..left + cols;
    writeln!(
        out,
        "\nTick {}    P{}    {} credits    Map {} x {}",
        world.tick(),
        player.0,
        world.credits(player),
        map.width(),
        map.height()
    )?;
    writeln!(
        out,
        "a/A P0, b/B P1, ...    Uppercase factories    ~ water  # border  + ore"
    )?;
    write!(out, " y\\x")?;
    for x in xs.clone() {
        write!(out, "{x:>width$}")?;
    }
    writeln!(out)?;
    for y in top..top + rows {
        write!(out, "{y:>4}")?;
        for x in xs.clone() {
            let label = match cells.get(&(x, y)) {
                Some(id) => id.as_str(),
                None => match map.point(x, y) {
                    Some(p) if p.water > p.height => "~",
                    _ if !world.standable(Pos { x, y }) => "#",
                    Some(_) if world.resources(Pos { x, y }) > 0 => "+",
                    _ => ".",
                },
            };
            write!(out, "{label:>width$}")?;
        }
        writeln!(out)?;
    }
    writeln!(out, "  ID   Side    X   Y    HP   Unit")?;
    for u in world.units() {
        write!(
            out,
            "{:>4}     P{}  {:>3} {:>3}   {:>3}   ",
            u.id().get(),
            u.player().0,
            u.pos().x,
            u.pos().y,
            u.hp()
        )?;
        match u.production() {
            None if u.is_power_plant() => writeln!(out, "Power plant")?,
            None if u.is_builder() => match u.construction() {
                Some((building, at, ticks)) => writeln!(
                    out,
                    "Builder, {building:?} at {},{} in {ticks} ticks",
                    at.x, at.y
                )?,
                None => writeln!(out, "Builder")?,
            },
            None => writeln!(out, "Vehicle, cargo {}", u.cargo())?,
            Some(_) if !world.powered(u.id()) => writeln!(out, "Factory without power")?,
            Some((0, _)) => writeln!(out, "Factory idle")?,
            Some((n, 0)) => writeln!(out, "Factory waiting for exit, {n} queued")?,
            Some((n, t)) => writeln!(out, "Factory building, {n} queued, {t} ticks left")?,
        }
    }
    Ok(())
}

#[cfg(test)]
mod tests {
    use super::*;
    use moon2510::land::Land;

    fn game() -> World {
        let mut w = World::new(Land::flat(16, 16).unwrap(), 1);
        w.spawn(Player(0), Pos { x: 3, y: 4 }).unwrap();
        w.spawn_factory(Player(0), Pos { x: 2, y: 4 }).unwrap();
        w.spawn(Player(1), Pos { x: 8, y: 4 }).unwrap();
        w
    }

    #[test]
    fn retries_a_whole_turn_without_mutating_the_world() {
        let w = game();
        let before = w.snapshot();
        let mut out = Vec::new();
        let input = b"build 2, stop 3\nmove 1 4 4, build 2\n";
        let orders = read_turn(&w, Player(0), &input[..], &mut out)
            .unwrap()
            .unwrap();
        assert_eq!(
            orders,
            [
                Command::Move {
                    unit: UnitId::new(1).unwrap(),
                    to: Pos { x: 4, y: 4 }
                },
                Command::Produce {
                    unit: UnitId::new(2).unwrap()
                }
            ]
        );
        assert_eq!(w.snapshot(), before);
        let display = String::from_utf8(out).unwrap();
        for text in ["Command 2", "a1", "A2", "b3", "Factory idle", "credits"] {
            assert!(display.contains(text));
        }
    }

    #[test]
    fn reject_invalid_batches() {
        let w = game();
        for bad in [
            "stop 0",
            "build 1",
            "attack 1 2",
            "move 1 -1 2",
            "move 1 2 16",
            "stop 3",
            "stop 1,",
            "stop 1 now",
            "build 2,build 2,build 2,build 2,build 2,build 2",
        ] {
            assert!(commands(&w, Player(0), bad).is_err(), "{bad}");
        }
        assert!(commands(&w, Player(1), "stop 3, attack 3 1").is_ok());
    }

    #[test]
    fn passing_is_distinct_from_quit_and_eof() {
        let w = game();
        let read = |line: &str| read_turn(&w, Player(0), line.as_bytes(), io::sink()).unwrap();
        assert_eq!(read("   \n"), Some(Vec::new()));
        assert_eq!(read("quit\n"), None);
        assert_eq!(read(""), None);
    }

    #[test]
    fn clipped_map_uses_absolute_coordinates() {
        let mut w = World::new(Land::flat(256, 256).unwrap(), 5);
        w.spawn(Player(1), Pos { x: 255, y: 255 }).unwrap();
        let mut out = Vec::new();
        draw(&w, Player(1), &mut out).unwrap();
        let view = String::from_utf8(out).unwrap();
        assert!(
            view.lines()
                .any(|row| row.trim_start().starts_with("255 ") && row.ends_with("b1"))
        );
        assert!(view.lines().all(|row| row.len() <= 80));
    }
}
