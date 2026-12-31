//! Magazine levels along the right edge, between the shield and travel bars.
use super::{INK, Player, Sprite, UnitStyle};

const PRIMARY: u32 = 0xffcd61;
const AIR: u32 = 0xc4a3ff;
const PRIMARY_TRACK: u32 = 0x674c29;
const AIR_TRACK: u32 = 0x4c3c6d;

pub(super) fn volleys((left, capacity): (u16, u16), cost: u16) -> (u16, u16) {
    let rounds = cost.max(1);
    (left / rounds, (capacity / rounds).max(1))
}

impl UnitStyle {
    pub(super) fn show_ammo(self, viewer: Player, owner: Player, size: f32) -> bool {
        viewer == owner && (self.selected || self.hovered) && size >= 32.
    }
}

impl Sprite<'_> {
    pub(super) fn magazines(
        &mut self,
        primary: Option<(u16, u16)>,
        anti_air: Option<(u16, u16)>,
        shared: bool,
    ) {
        // A shared mount reports the same rounds through both accessors.
        let separate = anti_air.filter(|_| !shared);
        let [mut right, y] = self.at([31, 10]);
        let w = (2. * self.scale).min(4.);
        let h = 12. * self.scale;
        for (magazine, track, color) in [
            (primary, PRIMARY_TRACK, PRIMARY),
            (separate, AIR_TRACK, AIR),
        ] {
            let Some((rounds, capacity)) = magazine else {
                continue;
            };
            let x = right - w - 1.;
            self.canvas.rect(x - 1., y - 1., w + 2., h + 2., INK);
            self.canvas.rect(x, y, w, h, track);
            if rounds != 0 {
                let fill = (h * f32::from(rounds) / f32::from(capacity)).max(1.);
                self.canvas.rect(x, y + h - fill, w, fill, color);
            }
            right = x;
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::display::Canvas;

    #[test]
    fn incomplete_volleys_do_not_fill_the_magazine_bar() {
        assert_eq!(volleys((1, 100), 2), (0, 50));
        assert_eq!(volleys((3, 100), 2), (1, 50));
        assert_eq!(volleys((3, 100), 1), (3, 100));
    }

    #[test]
    fn only_the_owner_inspecting_a_close_unit_gets_ammo() {
        let owner = Player(1);
        for (selected, hovered, recently_hit, inspected) in [
            (false, false, false, false),
            (false, false, true, false),
            (false, true, false, true),
            (true, false, false, true),
            (true, true, true, true),
        ] {
            let style = UnitStyle {
                selected,
                hovered,
                recently_hit,
                ..UnitStyle::default()
            };
            assert!(!style.show_ammo(owner, owner, 31.99));
            assert_eq!(style.show_ammo(owner, owner, 32.), inspected);
            assert!(!style.show_ammo(Player(0), owner, 96.));
        }
    }

    fn swatch(color: u32) -> [f32; 4] {
        let mut c = Canvas::new(1200, 740);
        c.rect(0., 0., 1., 1., color);
        c.vertices[0].color
    }

    #[test]
    #[ignore = "set MOON_WD to local WDFiles"]
    fn installed_mobile_ground_and_shared_weapons_have_one_private_track() -> crate::Result<()> {
        let (world, vehicles) = crate::terminal::armed_products()?;
        for id in vehicles {
            let vehicle = world.unit(id).unwrap();
            for viewer in world.players() {
                for modeled in [true, false] {
                    let mut c = Canvas::new(1200, 740);
                    crate::display::art::unit(
                        &mut c,
                        &world,
                        vehicle,
                        viewer,
                        ([600., 370.], 48.),
                        UnitStyle {
                            modeled,
                            hovered: true,
                            ..UnitStyle::default()
                        },
                    );
                    let count = |color| {
                        let rgb = swatch(color);
                        c.vertices.iter().filter(|v| v.color == rgb).count()
                    };
                    assert_eq!(
                        count(PRIMARY_TRACK),
                        if viewer == vehicle.player() { 6 } else { 0 }
                    );
                    assert_eq!(count(AIR_TRACK), 0);
                }
            }
        }
        Ok(())
    }

    #[test]
    #[ignore = "set MOON_WD to the installed WDFiles directory"]
    fn installed_ed_heavy_tower_shows_both_belts_only_to_its_owner() -> crate::Result<()> {
        use crate::display::art::unit;
        use moon2510::world::GridKind;

        let data = crate::archive(std::env::var("MOON_WD")?)?;
        let (mission, land) = data.mission("aegeansea")?;
        let game = crate::Deployment::read(land, &mission, &data.parameters()?, 12)?
            .start(4)?
            .with_teams(&[0, 0, 1, 2])?;
        let world = game.world();
        let power = world.grid_power();
        let owner = Player(1);
        assert!(crate::terminal::teammate(world, owner, Player(0)));
        assert!(world.hostile(owner, Player(2)));
        for kind in [GridKind::EdHeavy, GridKind::EdTower] {
            let tower = world
                .units()
                .find(|u| u.player() == owner && u.grid_kind() == Some(kind))
                .unwrap();
            let heavy = kind == GridKind::EdHeavy;
            if heavy {
                assert_eq!(tower.anti_air_damage(), Some(15));
                assert_eq!(tower.flank_ammo(), Some((200, 200)));
                assert!(tower.shared_anti_air());
                assert_eq!(
                    crate::terminal::weapon_label(tower).as_deref(),
                    Some("30 GND 2x15 DUAL R8")
                );
            }
            for viewer in [owner, Player(0), Player(2)] {
                for modeled in [true, false] {
                    for no_hud in [true, false] {
                        let mut c = Canvas::new(1200, 740);
                        c.no_hud = no_hud;
                        unit(
                            &mut c,
                            world,
                            tower,
                            viewer,
                            ([600., 370.], 48.),
                            UnitStyle {
                                modeled,
                                selected: true,
                                grid_power: (viewer == owner).then(|| power.contains(&tower.id())),
                                ..UnitStyle::default()
                            },
                        );
                        let show = viewer == owner && !no_hud;
                        for (color, visible) in [(PRIMARY, show), (AIR, show && heavy)] {
                            let rgb = swatch(color);
                            assert_eq!(c.vertices.iter().any(|v| v.color == rgb), visible);
                        }
                    }
                }
            }
        }
        Ok(())
    }

    #[test]
    fn shared_and_empty_magazines_have_one_track_and_unequipped_units_have_none() {
        let draw = |primary, aa, shared| {
            let mut c = Canvas::new(1200, 740);
            Sprite {
                canvas: &mut c,
                origin: [120., 120.],
                scale: 1.,
            }
            .magazines(primary, aa, shared);
            c.vertices
                .as_chunks::<6>()
                .0
                .iter()
                .map(|v| v[0].color)
                .collect::<Vec<_>>()
        };
        let empty = Some((0, 20));
        let full = Some((20, 20));
        assert!(draw(None, None, false).is_empty());
        assert_eq!(draw(empty, None, false), [INK, PRIMARY_TRACK].map(swatch));
        assert_eq!(draw(None, empty, false), [INK, AIR_TRACK].map(swatch));
        assert_eq!(
            draw(full, full, true),
            [INK, PRIMARY_TRACK, PRIMARY].map(swatch)
        );
        // Two independent magazines can have exactly the same count.
        assert_eq!(
            draw(full, full, false),
            [INK, PRIMARY_TRACK, PRIMARY, INK, AIR_TRACK, AIR].map(swatch)
        );
    }

    #[test]
    fn both_magazines_fill_upward_without_covering_the_shield_or_lower_bar() {
        for scale in [1., 1.5, 2., 4.] {
            let mut c = Canvas::new(1200, 740);
            let mut sprite = Sprite {
                canvas: &mut c,
                origin: [120., 120.],
                scale,
            };
            sprite.shield(100, 100, true);
            sprite.magazines(Some((1, 2)), Some((1, 100)), false);
            sprite.bar(29, 1., super::super::TRAVEL);
            let [
                shield,
                _,
                _,
                primary,
                main_track,
                main_fill,
                aa,
                aa_track,
                aa_fill,
                travel,
                _,
            ] = c.vertices.as_chunks::<6>().0
            else {
                panic!("unexpected status bar geometry");
            };
            for (back, track, fill, expected) in [
                (primary, main_track, main_fill, 6. * scale),
                (aa, aa_track, aa_fill, 1.),
            ] {
                assert!(shield[2].pos[1] > back[0].pos[1]);
                assert!(back[2].pos[1] > travel[0].pos[1]);
                let height = (fill[0].pos[1] - fill[2].pos[1]) * 370.;
                assert!((height - expected).abs() < 0.001);
                assert!((fill[2].pos[1] - track[2].pos[1]).abs() < 0.00001);
            }
            assert!(aa_track[2].pos[0] < main_track[0].pos[0]);
        }
    }
}
