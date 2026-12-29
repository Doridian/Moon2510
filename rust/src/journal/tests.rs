use super::*;

fn journal(actions: impl IntoIterator<Item = Action>) -> Journal {
    Journal {
        campaign: Some(1),
        orders: actions
            .into_iter()
            .map(|action| Order { after: 0, action })
            .collect(),
        expected: 123,
        ..Journal::default()
    }
}

#[test]
fn funded_records_are_bounded_and_canonical() -> Result<()> {
    let j = journal([
        Action::Queue(8),
        Action::Hold(8),
        Action::Release(8),
        Action::Pause(true),
        Action::Pause(false),
        Action::Cancel(8),
    ]);
    let valid = j.encode()?;
    assert_eq!(&valid[..6], FUNDED);
    let decoded = Journal::decode(&valid)?;
    assert!(decoded.wins.is_empty());
    assert_eq!(decoded.orders, j.orders);
    assert_eq!(decoded.encode()?, valid);
    let body = &valid[..valid.len() - 8];
    let reject = |mut bytes: Vec<u8>| {
        bytes.extend(checksum(&bytes).to_le_bytes());
        assert!(Journal::decode(&bytes).is_err());
    };
    for n in 0..body.len() {
        reject(body[..n].to_vec());
    }
    let count = FUNDED.len() + 8 + 1;
    let first = count + 2;
    for (offset, value) in [
        (4, 1),
        (4, 3),
        (5, 1), // legacy with a trailer, unknown version and reserved byte
        (first, 1),
        (first + 1, 5), // order in the future, unknown action
        (first + 3 * 6 + 2, 2),
        (first + 4 * 6 + 5, 1), // pause values must be exactly zero or one
    ] {
        let mut bad = body.to_vec();
        bad[offset] = value;
        reject(bad);
    }
    let mut trailing = body.to_vec();
    trailing.push(0);
    reject(trailing);

    // Supply the exact number of records for each declared count, even
    // on rejected inputs. An early EOF would hide a missing count check.
    let mut full = journal((0..funding::LIMIT).map(|n| Action::Pause(n % 2 == 0)));
    let bytes = full.encode()?;
    assert_eq!(Journal::decode(&bytes)?.orders, full.orders);
    let mut records = bytes[..bytes.len() - 8].to_vec();
    let extra = full.orders[0];
    full.orders.push(extra);
    assert!(full.encode().is_err());
    records[count..first].copy_from_slice(&(full.orders.len() as u16).to_le_bytes());
    records.splice(first..first, records[first..first + 6].to_vec());
    reject(records);
    let mut empty = body[..count].to_vec();
    empty.extend([0; 10]);
    reject(empty);
    Ok(())
}

#[test]
fn orders_may_share_a_boundary_but_cannot_go_back() -> Result<()> {
    let mut j = journal([
        Action::Pause(true),
        Action::Pause(false),
        Action::Pause(true),
    ]);
    j.wins.push(Win {
        slot: Some(1),
        save: Arc::from([7]),
    });
    j.orders[1].after = 1;
    j.orders[2].after = 1;
    let bytes = j.encode()?;
    assert_eq!(Journal::decode(&bytes)?.orders, j.orders);
    let mut bad = bytes[..bytes.len() - 8].to_vec();
    let last = bad.len() - 8 - 6;
    bad[last] = 0;
    bad.extend(checksum(&bad).to_le_bytes());
    assert!(Journal::decode(&bad).is_err());
    Ok(())
}

fn installed() -> Result<Archive> {
    Ok(Archive::open(Path::new(
        &std::env::var_os("MOON_WD").unwrap(),
    ))?)
}

#[test]
#[ignore = "set MOON_WD to the installed WDFiles directory"]
fn installed_funded_replay_checks_the_actions_and_the_projection() -> Result<()> {
    let data = installed()?;
    let script = data.script("campaignED_LS")?;
    let mut run = CampaignRuntime::start(&script)?;
    run.advance_to_choice(200)?;
    let params = data.parameters()?;
    let id = params.research_named("RES_ED_MOBART").unwrap().id;
    let mut j = journal([Action::Queue(id)]);
    j.campaign = Some(script.id());
    let state = Funding::rebuild(&data, &run, &[run.ticks()], &j.orders)?;
    j.expected = state.digest();
    let replay = |candidate: &Journal| -> Result<Funding> {
        let parsed = Journal::decode(&candidate.encode()?)?;
        parsed
            .funded(&data, &script)?
            .1
            .ok_or("missing funding".into())
    };
    assert_eq!(replay(&j)?.digest(), j.expected);
    for action in [
        Action::Queue(id),
        Action::Queue(u32::MAX),
        Action::Release(id),
        Action::Pause(false),
        Action::Hold(id),
    ] {
        // Recompute the outer checksum. A no-op has the same projection,
        // while a valid Hold must still fail against the previous digest.
        let mut edited = j.clone();
        edited.orders.push(Order { after: 0, action });
        assert!(replay(&edited).is_err());
    }
    let mut altered = j.clone();
    altered.expected ^= 1;
    assert!(replay(&altered).is_err());
    let mut other = j.clone();
    other.campaign = Some(data.script("campaignlc_ds")?.id());
    assert!(replay(&other).is_err());

    let (mut selected, funding) = j.selected(&data, &script, Some(1))?;
    let projected = funding.unwrap();
    let active = state.queue.current().unwrap();
    let next = projected.queue.current().unwrap();
    assert_eq!(selected.ticks(), run.ticks() + 1);
    assert_eq!(next.time_left + 1, active.time_left);
    assert_eq!(projected.cash() + next.paid(), state.cash());
    assert!(next.paid() > 0);
    // A second preview must not spend again or mutate the source.
    let (_, again) = j.selected(&data, &script, Some(1))?;
    assert_eq!(again.unwrap().digest(), projected.digest());
    assert_eq!(replay(&j)?.digest(), j.expected);
    assert!(j.selected(&data, &script, Some(10)).is_err());

    // TellCampaign can end the VM on the same tick. Earlier orders
    // still replay, but a new one on this terminal boundary is invalid.
    selected.tell_campaign(1, 2)?;
    assert!(selected.ended());
    let boundaries = [run.ticks(), selected.ticks()];
    Funding::rebuild(&data, &selected, &boundaries, &j.orders)?;
    j.orders.push(Order {
        after: 1,
        action: Action::Pause(true),
    });
    assert!(Funding::rebuild(&data, &selected, &boundaries, &j.orders).is_err());
    Ok(())
}

#[test]
#[ignore = "set MOON_WD to the installed WDFiles directory"]
fn installed_ucs_setup_tick_is_private_and_unpaid() -> Result<()> {
    let data = installed()?;
    let script = data.script("campaignUCS_LS")?;
    let mut run = CampaignRuntime::start(&script)?;
    let params = data.parameters()?;
    let items = params.research_items();
    let initial = Funding::rebuild(&data, &run, &[1], &[])?;
    let id = items
        .iter()
        .find(|item| item.campaign_cost > 0 && initial.queue.ready(items, item.id))
        .unwrap()
        .id;
    let mut j = journal([Action::Queue(id)]);
    j.campaign = Some(script.id());
    let opened = Funding::rebuild(&data, &run, &[1], &j.orders)?;
    j.expected = opened.digest();
    let (replayed, funding) = j.funded(&data, &script)?;
    assert_eq!(replayed.ticks(), 0);
    assert_eq!(funding.unwrap().cash(), 20000);
    assert_eq!(opened.queue.current().unwrap().paid(), 0);
    run.tick()?;
    assert_eq!(
        Funding::rebuild(&data, &run, &[1], &j.orders)?.digest(),
        j.expected
    );
    run.tick()?;
    let paid = Funding::rebuild(&data, &run, &[1, 2], &j.orders)?;
    assert!(paid.cash() < opened.cash());
    j.orders.push(Order {
        after: 1,
        action: Action::Cancel(id),
    });
    let refund = Funding::rebuild(&data, &run, &[1, 2], &j.orders)?;
    assert_eq!(refund.cash(), opened.cash());
    assert!(refund.queue.entries().is_empty());
    Ok(())
}
