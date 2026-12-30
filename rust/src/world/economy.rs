//! ED campaign missions with a single active mine and refinery.
use super::*;
mod mine;
pub(super) use mine::Mine;
#[cfg(test)]
mod mine_test;
mod refinery;
pub(super) use refinery::Refinery;
#[cfg(test)]
mod refinery_test;

// Eight ore units per load, a flat sale price even for the final partial
// load (src/start.cpp and src/buildingticks.cpp).
pub(super) const LOAD: u8 = 8;
pub(super) const SALE: u32 = 250;

impl World {
    pub fn timed_ed_economy(&self) -> bool {
        self.ed1() || self.ed2() || self.ed4() || self.ed5() || self.ed9()
    }
}
