//! Deterministic, fixed-tick simulation and lockstep commands.
#![deny(
    clippy::float_arithmetic,
    clippy::float_cmp,
    clippy::disallowed_types,
    clippy::disallowed_methods
)]
pub mod archive;
pub mod deployment;
pub mod eco;
pub mod land;
pub mod mesh;
pub mod mission;
pub mod objective;
pub mod parameters;
pub mod peer;
pub mod replay;
pub mod research;
pub mod session;
pub mod skirmish;
pub mod turns;
pub mod wire;
pub mod world;

#[cfg(test)]
mod interchange;
