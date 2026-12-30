//! Opening factory products for installed builder skirmishes.
use super::{Map, Options, Result};
use moon2510::research::{Mode, Queue};

#[derive(Clone, Debug, PartialEq, Eq)]
pub(super) struct Product {
    pub name: [String; 2],
    pub default: bool,
    pub price: u32,
    pub ticks: u16,
    pub hp: u16,
    pub armor: u8,
    pub range: u16,
    pub damage: u16,
}

pub(super) fn catalog(opts: &Options) -> Result<Vec<Product>> {
    let Map::Mission(dir, _) = &opts.map else {
        return Ok(Vec::new());
    };
    if !opts.builders {
        return Ok(Vec::new());
    }
    let params = crate::archive(dir)?.parameters()?;
    let queue = Queue::new(2, Mode::Skirmish)?;
    let mut opening = None;
    let mut products = Vec::new();
    for design in params.ground_designs(&queue)? {
        let product = Product {
            name: [design.hull.to_owned(), design.weapon.to_owned()],
            default: params.is_builder_default(&design)?,
            price: design.price(),
            ticks: design.ticks(),
            hp: design.max_hp(),
            armor: design.armor(),
            range: design.range(),
            damage: design.damage(),
        };
        if product.default {
            opening = Some(product);
        } else {
            if products.len() == 4096 {
                return Err("too many vehicle designs".into());
            }
            products.push(product);
        }
    }
    // Modified archives can lack an exact match for the opening recipe.
    // Only show its stats if the complete product matched, including ammo.
    if let Some(product) = opening {
        products.insert(0, product);
    }
    Ok(products)
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn only_installed_builders_read_parameters() -> Result<()> {
        for flags in [
            vec!["--builders"],
            vec!["--mission", "missing.wd", "map.mis"],
        ] {
            let opts =
                crate::options::parse("skirmish".into(), flags.into_iter().map(String::from))?;
            assert!(catalog(&opts)?.is_empty());
        }
        Ok(())
    }

    #[test]
    #[ignore = "requires MOON_WD pointing to the installed WDFiles directory"]
    fn installed_products_match_factory_listing_and_archive_order() -> Result<()> {
        let dir = std::env::var("MOON_WD")?;
        let data = crate::archive(&dir)?;
        let member = data.missions().next().expect("installed mission");
        let flags = ["--builders", "--mission", &dir, member];
        let opts = crate::options::parse("skirmish".into(), flags.into_iter().map(String::from))?;
        let products = catalog(&opts)?;
        let (opening, alternatives) = products.split_first().expect("installed products");
        let params = data.parameters()?;
        let (hull, gun) = params.ed_vehicle_design(false)?;
        let queue = Queue::new(2, Mode::Skirmish)?;
        // The listing preserves PAR spelling, while the ED defaults can
        // name those same components in a different case.
        let default = params.ground_design(&queue, hull, gun)?;
        assert!(opening.default);
        assert_eq!(opening.name, [default.hull, default.weapon]);
        assert!(!alternatives.is_empty());
        assert!(alternatives.iter().all(|p| !p.default));
        let mut expected = Vec::new();
        for design in params.ground_designs(&queue)? {
            if !params.is_builder_default(&design)? {
                expected.push([design.hull, design.weapon]);
            }
        }
        assert!(
            alternatives
                .iter()
                .map(|p| p.name.each_ref().map(String::as_str))
                .eq(expected)
        );

        let mut listing = Vec::new();
        crate::builder_designs(&data, &mut listing)?;
        let listing = String::from_utf8(listing)?;
        for p in products {
            let [hull, gun] = p.name;
            let row = format!(
                "  {hull} {gun}   {} credits   {} ticks   HP {}   armor {}   range {}   damage {}",
                p.price, p.ticks, p.hp, p.armor, p.range, p.damage
            );
            assert!(listing.lines().any(|line| line == row), "{row}");
        }
        Ok(())
    }
}
