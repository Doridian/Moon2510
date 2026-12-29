//! Commands only. Each construction step needs an adjacent, idle constructor.
use crate::{
    mission::Layer,
    objective::Passage,
    world::{Command, Player, World},
};

pub fn passage_orders(w: &World, player: Player, goal: Passage) -> Vec<Command> {
    if player != Player(1) || goal.outcome().is_some() || w.shaft_progress().is_some() {
        return vec![];
    }
    let Some([_, south, a, b, flag]) = w.passage_points() else {
        return vec![];
    };
    if let Some(c) = w.transporter() {
        if c.command().is_some() {
            return vec![];
        }
        let to = w.gruz().map_or(flag, |g| g.pos());
        if c.pos() == to && !w.passage_aboard() {
            return vec![];
        }
        return vec![Command::Move { unit: c.id(), to }];
    }
    let Some(u) = w.gruz() else { return vec![] };
    let unit = u.id();
    if u.command().is_some() {
        return vec![];
    }
    let cmd = if w.passage_done() == 1 && goal.goals()[0] == 0 {
        Command::Move {
            unit,
            to: crate::world::Pos {
                x: south.x,
                y: south.y + 1,
            },
        }
    } else if let Some((layer, at)) = w.passage_site() {
        if u.layer() != layer {
            Command::Enter { unit, to: a }
        } else if u.pos() != at {
            Command::Move { unit, to: at }
        } else {
            Command::Shaft { unit, at }
        }
    } else if u.layer() == Layer::Tunnel {
        Command::Enter { unit, to: b }
    } else {
        return vec![];
    };
    vec![cmd]
}
