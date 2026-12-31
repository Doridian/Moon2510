//! The roster is a match setting. Only a host admitting guests knows which
//! remote slots have passed the opening handshake.
use super::super::super::{Canvas, art};
use super::super::{ACTIVE, CYAN, GOLD, INK, MUTED, PANEL, PAPER};
use crate::NetworkStatus;
use crate::display::interface;
use moon2510::world::Player;

const CANCEL: [f32; 4] = [40., 637., 254., 64.];
// Six full IPv6 groups, a dotted IPv4 tail, brackets and a five-digit port.
const ENDPOINT_CHARS: usize = 53;

fn copy_bounds(c: &Canvas) -> [f32; 4] {
    let [x, y] = origin(c);
    [x + 318., y + 637., 254., 64.]
}

pub(super) fn copy_hit(c: &Canvas, cursor: [f32; 2]) -> bool {
    let [x, y, w, h] = copy_bounds(c);
    (x..x + w).contains(&(cursor[0] / c.scale)) && (y..y + h).contains(&(cursor[1] / c.scale))
}

pub(super) fn copy_invite(c: &mut Canvas, notice: Option<&str>) {
    let rect = copy_bounds(c);
    let label = "COPY INVITE";
    if c.interface.is_some() {
        interface::button(c, rect, [f32::NAN; 2], label, false);
    } else {
        c.rect(rect[0], rect[1], rect[2], rect[3], ACTIVE);
        interface::label(c, rect, label, PAPER);
    }
    if let Some(text) = notice {
        interface::label(c, [rect[0] + 270., rect[1], 570., rect[3]], text, GOLD);
    }
}

fn origin(c: &Canvas) -> [f32; 2] {
    [(c.w - 1200.) / 2., (c.h - 740.) / 2.]
}

fn pane(c: &mut Canvas, [x, y, w, h]: [f32; 4]) {
    if c.interface.is_some() {
        interface::frame(c, 35, 0, [x, y, w, h]);
    } else {
        c.rect(x, y, w, h, PANEL);
    }
}

pub(super) fn cancel(c: &Canvas, cursor: [f32; 2]) -> bool {
    let [x, y] = origin(c);
    let [l, t, w, h] = CANCEL;
    (l..l + w).contains(&(cursor[0] / c.scale - x))
        && (t..t + h).contains(&(cursor[1] / c.scale - y))
}

// The bitmap font covers basic ASCII. Bound paths, socket errors and
// unbroken names without splitting a UTF-8 sequence or shrinking the type.
fn lines(text: &str, width: usize, limit: usize) -> Vec<String> {
    let clean: String = text
        .chars()
        .take(width * limit + 1)
        .map(|ch| {
            if ch.is_whitespace() {
                ' '
            } else if ch.is_ascii_graphic() {
                ch
            } else {
                '?'
            }
        })
        .collect();
    let mut rest = clean.trim();
    let mut rows = Vec::new();
    while !rest.is_empty() {
        if rest.len() <= width {
            rows.push(rest.to_owned());
            break;
        }
        if rows.len() + 1 == limit {
            rows.push(format!("{}...", &rest[..width - 3]));
            break;
        }
        let end = rest[..=width].rfind(' ').unwrap_or(width);
        rows.push(rest[..end].trim_end().to_owned());
        rest = rest[end..].trim_start();
    }
    rows
}

fn role(status: &NetworkStatus, slot: u8, open: Option<&[u8]>) -> (&'static str, u32) {
    if slot == status.local {
        return (
            if slot == status.host {
                "HOST / YOU"
            } else {
                "YOU"
            },
            GOLD,
        );
    }
    if slot == status.host {
        return ("HOST", CYAN);
    }
    let Some(bots) = status.bots else {
        return ("UNKNOWN", MUTED);
    };
    if bots & (1 << slot) != 0 {
        return ("BOT", PAPER);
    }
    match open {
        Some(ids) if ids.contains(&slot) => ("OPEN", MUTED),
        Some(_) => ("JOINED", art::ALLY),
        None => ("GUEST", MUTED),
    }
}

fn start_hint(status: &NetworkStatus, failed: bool) -> Option<String> {
    if failed || status.teams.is_empty() {
        return None;
    }
    // A fetched roster can go stale. Only the listener sees live arrivals.
    if !status.hosting {
        return Some("Starts automatically when all guests join.".into());
    }
    Some(match status.open.as_ref()?.len() {
        0 => "All guests joined. Starting automatically.".into(),
        1 => "Starts automatically when 1 more guest joins.".into(),
        n => format!("Starts automatically when {n} more guests join."),
    })
}

fn summary(count: usize, open: Option<&[u8]>, bots: Option<u16>) -> String {
    if let (Some(ids), Some(mask)) = (open, bots) {
        let guests = count.saturating_sub(1 + mask.count_ones() as usize);
        let joined = guests.saturating_sub(ids.len());
        format!("GUESTS JOINED  {joined}/{guests}")
    } else {
        format!("{count} TOTAL")
    }
}

fn roster(c: &mut Canvas, status: &NetworkStatus, [x, y]: [f32; 2], failed: bool) {
    let count = status.teams.len().min(16);
    pane(c, [x, y, 684., 501.]);
    if c.interface.is_some() {
        interface::heading(c, [x + 20., y + 11., 315., 36.], "PLAYER SLOTS", GOLD);
    } else {
        c.text(x + 20., y + 22., "PLAYER SLOTS", 1.75, CYAN);
    }
    if count == 0 {
        let message = if failed {
            "Roster unavailable"
        } else {
            "Loading match settings..."
        };
        if c.interface.is_some() {
            interface::label(c, [x + 20., y + 58., 644., 44.], message, MUTED);
        } else {
            c.text(x + 20., y + 74., message, 1.6, MUTED);
        }
        return;
    }
    let open = status.open.as_deref().filter(|_| status.hosting && !failed);
    let summary = summary(count, open, status.bots);
    if c.interface.is_some() {
        interface::label(c, [x + 349., y + 11., 315., 36.], &summary, PAPER);
    } else {
        c.text(
            x + 664. - 13.5 * summary.len() as f32,
            y + 23.,
            &summary,
            1.5,
            PAPER,
        );
    }
    let width = if count > 8 { 315. } else { 644. };
    for (i, &team) in status.teams.iter().take(count).enumerate() {
        let slot = i as u8;
        let left = x + 20. + 329. * (i / 8) as f32;
        let top = y + 58. + 54. * (i % 8) as f32;
        let paint = art::team(Player(slot));
        let (label, color) = role(status, slot, open);
        let side = team.map_or_else(|| "FFA".into(), |n| format!("TEAM {n}"));
        if c.interface.is_some() {
            interface::frame(c, 35, 0, [left, top, width, 44.]);
            interface::label(c, [left + 10., top, 58., 44.], &format!("P{slot}"), paint);
            interface::label(c, [left + 68., top, width - 207., 44.], &side, PAPER);
            interface::label(c, [left + width - 139., top, 130., 44.], label, color);
        } else {
            c.rect(
                left,
                top,
                width,
                44.,
                if slot == status.local { ACTIVE } else { INK },
            );
            c.text(left + 15., top + 15., &format!("P{slot}"), 1.65, paint);
            c.text(left + width * 0.24, top + 16., &side, 1.43, PAPER);
            c.text(left + width - 139., top + 16., label, 1.42, color);
        }
        c.rect(left, top, 4., 44., paint);
    }
}

pub(super) fn draw(
    c: &mut Canvas,
    status: &NetworkStatus,
    error: Option<&str>,
    setup: Option<bool>,
) {
    let [x, y] = origin(c);
    interface::backdrop(c);
    let mode = if status.hosting { "HOSTING" } else { "JOINING" };
    let address_label = if status.hosting {
        "LISTEN ADDRESS"
    } else {
        "HOST ADDRESS"
    };
    if c.interface.is_some() {
        pane(c, [x + 40., y + 16., 412., 80.]);
        interface::heading(c, [x + 49., y + 23., 394., 36.], "NETWORK GAME", GOLD);
        interface::label(c, [x + 49., y + 60., 394., 26.], mode, PAPER);
        pane(c, [x + 476., y + 16., 684., 80.]);
        interface::label(c, [x + 486., y + 24., 664., 22.], address_label, CYAN);
    } else {
        c.text(x + 40., y + 35., "NETWORK GAME", 3.4, PAPER);
        c.text(x + 40., y + 78., mode, 1.5, CYAN);
        c.text(x + 476., y + 30., address_label, 1.5, CYAN);
    }
    for (i, row) in lines(&status.address, ENDPOINT_CHARS, 2).iter().enumerate() {
        if c.interface.is_some() {
            interface::label(
                c,
                [x + 486., y + 46. + 21. * i as f32, 664., 21.],
                row,
                PAPER,
            );
        } else {
            let scale = (684. / (9. * row.len() as f32)).min(1.5);
            c.text(x + 476., y + 54. + 22. * i as f32, row, scale, PAPER);
        }
    }
    pane(c, [x + 40., y + 112., 412., 158.]);
    for (i, label, value, color) in [
        (0., "YOU", format!("P{}", status.local), GOLD),
        (1., "HOST", format!("P{}", status.host), CYAN),
        (2., "TICK", status.tick.to_string(), PAPER),
    ] {
        let top = y + 139. + 45. * i;
        let value = if status.teams.is_empty() {
            "--"
        } else {
            &value
        };
        if c.interface.is_some() {
            interface::label(c, [x + 52., top - 10., 118., 32.], label, MUTED);
            interface::label(c, [x + 170., top - 10., 270., 32.], value, color);
            continue;
        }
        c.text(x + 60., top, label, 1.65, MUTED);
        let scale = if value.len() > 16 { 1.5 } else { 1.9 };
        c.text(
            x + 432. - 9. * scale * value.len() as f32,
            top,
            value,
            scale,
            color,
        );
    }
    let (heading, message, color) = match error {
        Some(reason) => ("CONNECTION FAILED", reason, 0xff9281),
        None => ("CONNECTION", status.message.as_str(), CYAN),
    };
    pane(c, [x + 40., y + 288., 412., 325.]);
    c.rect(x + 40., y + 288., 4., 325., color);
    if c.interface.is_some() {
        interface::heading(
            c,
            [x + 50., y + 301., 392., 36.],
            heading,
            if error.is_some() { color } else { GOLD },
        );
    } else {
        c.text(x + 60., y + 312., heading, 1.75, color);
    }
    let hint = start_hint(status, error.is_some());
    let rows = if hint.is_some() { 7 } else { 10 };
    for (i, row) in lines(message, 29, rows).iter().enumerate() {
        if c.interface.is_some() {
            interface::label(
                c,
                [x + 55., y + 344. + 25. * i as f32, 382., 24.],
                row,
                PAPER,
            );
        } else {
            c.text(x + 60., y + 350. + 25. * i as f32, row, 1.42, PAPER);
        }
    }
    if let Some(hint) = hint {
        for (i, row) in lines(&hint, 29, 2).iter().enumerate() {
            let top = y + 544. + 25. * i as f32;
            if c.interface.is_some() {
                interface::label(c, [x + 55., top, 382., 24.], row, GOLD);
            } else {
                c.text(x + 60., top + 6., row, 1.42, GOLD);
            }
        }
    }
    roster(c, status, [x + 476., y + 112.], error.is_some());
    let [l, t, w, h] = CANCEL;
    let label = match (error, setup) {
        (None, _) => "ESC  CANCEL",
        (Some(_), None) => "ESC  EXIT",
        (Some(_), Some(refresh)) => {
            if refresh {
                let tip = "Back in setup, press F to refresh seats before retrying.";
                if c.interface.is_some() {
                    interface::label(c, [x + 308., y + t, 846., h], tip, GOLD);
                } else {
                    c.text(x + 324., y + t + 23., tip, 1.5, GOLD);
                }
            }
            "ESC  SETUP"
        }
    };
    if c.interface.is_some() {
        interface::button(c, [x + l, y + t, w, h], [f32::NAN; 2], label, false);
    } else {
        c.rect(x + l, y + t, w, h, ACTIVE);
        c.text(
            x + l + w / 2. - 9. * label.len() as f32,
            y + t + 24.,
            label,
            2.,
            PAPER,
        );
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn status() -> NetworkStatus {
        NetworkStatus {
            address: "[2001:db8:abcd:1234:5678:fedc:ba98:7654]:65535".into(),
            hosting: true,
            local: 13,
            host: 13,
            teams: (0..16).map(Some).collect(),
            bots: Some(0),
            tick: u64::MAX,
            open: Some(vec![0, 15]),
            message: "Waiting for players".into(),
        }
    }

    #[test]
    fn host_counts_only_real_guest_seats_and_guests_never_infer_arrivals() {
        let mut s = status();
        s.bots = Some((1 << 2) | (1 << 15));
        s.open = Some(vec![0, 1]);
        let totals = |s: &NetworkStatus| summary(s.teams.len(), s.open.as_deref(), s.bots);
        assert_eq!(totals(&s), "GUESTS JOINED  11/13");
        assert_eq!(role(&s, 15, s.open.as_deref()).0, "BOT");
        assert_eq!(role(&s, 2, s.open.as_deref()).0, "BOT");
        assert_eq!(role(&s, 3, s.open.as_deref()).0, "JOINED");
        assert_eq!(
            start_hint(&s, false).as_deref(),
            Some("Starts automatically when 2 more guests join.")
        );
        s.open = Some(vec![0]);
        assert_eq!(totals(&s), "GUESTS JOINED  12/13");
        assert_eq!(
            start_hint(&s, false).as_deref(),
            Some("Starts automatically when 1 more guest joins.")
        );
        s.open = Some(vec![]);
        assert_eq!(totals(&s), "GUESTS JOINED  13/13");
        assert!(start_hint(&s, true).is_none());

        s.hosting = false;
        s.local = 1;
        s.open = None;
        assert_eq!(role(&s, 15, None).0, "BOT");
        assert_eq!(role(&s, 3, None).0, "GUEST");
        assert_eq!(
            start_hint(&s, false).as_deref(),
            Some("Starts automatically when all guests join.")
        );
        s.bots = None;
        assert_eq!(role(&s, 15, None).0, "UNKNOWN");
        assert_eq!(role(&s, 3, None).0, "UNKNOWN");
        assert_eq!(role(&s, 13, None).0, "HOST");
        assert_eq!(role(&s, 1, None).0, "YOU");
    }

    #[test]
    fn only_admitting_hosts_show_remote_availability() {
        let render = |s: &NetworkStatus, error| {
            let mut c = Canvas::new(1200, 740);
            draw(&mut c, s, error, None);
            c.vertices
                .into_iter()
                .map(|v| (v.pos, v.color))
                .collect::<Vec<_>>()
        };
        let mut host = status();
        let mut unknown = host.clone();
        unknown.open = None;
        assert_eq!(role(&host, 0, host.open.as_deref()).0, "OPEN");
        assert_eq!(role(&host, 1, host.open.as_deref()).0, "JOINED");
        assert_eq!(role(&host, 13, host.open.as_deref()).0, "HOST / YOU");
        assert_eq!(role(&unknown, 1, None).0, "GUEST");
        assert!(render(&host, None) != render(&unknown, None));
        assert!(render(&host, Some("Disconnected")) == render(&unknown, Some("Disconnected")));
        for s in [&mut host, &mut unknown] {
            s.hosting = false;
            s.local = 8;
        }
        assert_eq!(role(&unknown, 8, None).0, "YOU");
        assert_eq!(role(&unknown, 13, None).0, "HOST");
        assert!(render(&host, None) == render(&unknown, None));
    }

    #[test]
    fn long_ipv6_address_and_port_fit_on_one_line() {
        let mut s = status();
        s.address = "[2001:0db8:ffff:ffff:ffff:ffff:192.168.100.200]:65535".into();
        assert_eq!(lines(&s.address, ENDPOINT_CHARS, 2), [s.address.as_str()]);
        for (width, height) in [(800, 500), (2400, 1480), (1920, 900)] {
            let mut c = Canvas::new(width, height);
            draw(&mut c, &s, None, Some(false));
            let [x, y] = origin(&c);
            let endpoint = c.vertices.iter().filter_map(|v| {
                let left = (1. + v.pos[0]) * c.w * 0.5 - x;
                let top = (1. - v.pos[1]) * c.h * 0.5 - y;
                (left >= 475. && (50. ..96.).contains(&top)).then_some((left, top))
            });
            let mut right = 0_f32;
            for (left, top) in endpoint {
                assert!(top < 75.);
                right = right.max(left);
            }
            assert!((1140. ..=1160.).contains(&right));
        }
    }

    #[test]
    fn long_errors_and_sixteen_slots_fit_and_cancel_tracks_physical_pixels() {
        let error = "Unable to open\n".to_owned() + &"ø".repeat(512);
        let rows = lines(&error, 29, 10);
        assert_eq!(rows.len(), 10);
        assert!(rows.iter().all(|s| s.is_ascii() && s.len() <= 29));
        assert!(rows.last().unwrap().ends_with("..."));
        for (w, h) in [(800, 500), (2400, 1480), (1920, 900)] {
            let mut c = Canvas::new(w, h);
            draw(&mut c, &status(), Some(&error), Some(true));
            assert!(!c.vertices.is_empty());
            assert!(
                c.vertices
                    .iter()
                    .all(|v| v.pos.iter().all(|p| p.abs() <= 1.001))
            );
            let [x, y] = origin(&c);
            let physical = |u, v| [(x + u) * c.scale, (y + v) * c.scale];
            assert!(cancel(&c, physical(160., 660.)));
            assert!(!cancel(&c, physical(160., 630.)));
            assert!(!cancel(&c, physical(300., 660.)));
        }
    }
}
