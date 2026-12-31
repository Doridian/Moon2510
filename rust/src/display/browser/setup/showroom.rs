//! The unoccupied rows on a short product page can show the actual
//! assembled designs. Sorts keep the mesh keyed to its catalog number.
use super::{
    CYAN, Canvas, GOLD, MUTED, PAPER, maps::List, products::Product, products_view::label,
};
use crate::display::{facing::Facing, interface, models::Models};
use std::sync::Arc;

pub(super) fn load(data: &crate::Archive, entries: &[Product]) -> Option<Arc<Models>> {
    if !(1..=6).contains(&entries.len()) {
        return None;
    }
    let choices: Vec<_> = entries.iter().map(|p| p.name.clone()).collect();
    Models::setup_products(data, &choices).ok().map(Arc::new)
}

fn panel(count: usize, i: usize) -> [f32; 4] {
    let step = 1132. / count as f32;
    let top = 128. + 47. * count as f32;
    [40. + step * i as f32, top, step - 12., 578. - top]
}

pub(super) fn click(list: &List<Product>, [x, y]: [f32; 2]) -> Option<usize> {
    list.page().find_map(|(i, _)| {
        let [l, t, w, h] = panel(list.entries.len(), i);
        ((l..l + w).contains(&x) && (t..t + h).contains(&y)).then_some(i)
    })
}

pub(super) fn draw(c: &mut Canvas, [x, y]: [f32; 2], list: &List<Product>, models: &Models) {
    for (i, product) in list.page() {
        let [l, t, w, h] = panel(list.entries.len(), i);
        let (l, t) = (x + l, y + t);
        let ink = if i == list.cursor { GOLD } else { CYAN };
        if c.interface.is_some() {
            interface::frame(c, 35, 0, [l, t, w, h]);
            c.rect(l + 9., t + 31., w - 18., h - 62., 0x101f2c);
        } else {
            c.rect(l, t, w, h, 0x101f2c);
        }
        c.rect(l, t, w, 3., ink);
        let [hull, gun] = product.name.each_ref().map(|s| label(s));
        let title = if w >= 350. {
            format!("#{:03}   {hull} + {gun}", product.number)
        } else {
            format!("#{:03}  {hull}", product.number)
        };
        let text = |c: &mut Canvas, y, msg: &str, color| {
            if c.interface.is_some() {
                return interface::label(c, [l + 10., y - 5., w - 20., 22.], msg, color);
            }
            let size = ((w - 24.) / (9. * msg.len() as f32)).min(1.6);
            c.text(l + 12., y, msg, size, color);
        };
        text(c, t + 13., &title, ink);
        let profile = product.profile;
        let caption = if w >= 350. {
            format!(
                "{}   SHOTS {}   DELAY {}T",
                profile.effect, profile.rounds, profile.delay
            )
        } else {
            gun
        };
        text(c, t + h - 24., &caption, PAPER);
        let Some(index) = models.setup_index(product.number) else {
            text(c, t + h / 2., "MODEL UNAVAILABLE", MUTED);
            continue;
        };
        let center = [l + w * 0.5, t + h * 0.5];
        let size = (h - 66.).min(w - 28.);
        // Register the facing and the hull center against a dim grid.
        let [u, v] = center;
        for k in -4..=4 {
            let offset = k as f32 * size / 8.;
            let color = if k == 0 { 0x284152 } else { 0x1b3140 };
            c.rect(u + offset, v - size * 0.5, 1., size, color);
            c.rect(u - size * 0.5, v + offset, size, 1., color);
        }
        let rect = c.model_rect([u, v - size * 0.12], size * 0.93);
        let instance = models.meshes[index].instance(rect, Facing::default());
        c.placements
            .instances
            .entry(index)
            .or_default()
            .push(instance);
    }
    c.placements.split = c.vertices.len();
}
