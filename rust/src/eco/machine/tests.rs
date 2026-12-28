//! Synthetic compiler forms only. No installed scripts or executable memory.
use super::*;

fn script(code: &[u8]) -> Script {
    Script {
        code: code.to_vec(),
        variables_size: 8,
        ..Script::default()
    }
}

fn evaluate(code: &[u8]) -> io::Result<i32> {
    run(&script(code), 0, &mut [0; 2], 5, &[], &mut |_, _, _| {
        panic!("unexpected callback")
    })
}

fn arithmetic(a: i32, b: i32, body: &[u8]) -> Vec<u8> {
    let mut code = vec![0xb8];
    code.extend(a.to_le_bytes());
    code.push(0xb9);
    code.extend(b.to_le_bytes());
    code.extend(body);
    code
}

#[test]
fn arithmetic_wraps_but_signed_branches_account_for_overflow() {
    let values = [i32::MIN, -1, 0, 1, 42, i32::MAX];
    for a in values {
        for b in values {
            let x = i64::from(a);
            let y = i64::from(b);
            let cases: &[(&[u8], i64)] = &[
                (&[0x03, 0xc1], x + y),
                (&[0x2b, 0xc1], x - y),
                (&[0x23, 0xc1], x & y),
                (&[0x0b, 0xc1], x | y),
                (&[0x31, 0xc8], x ^ y),
                (&[0x40], x + 1),
                (&[0x48], x - 1),
                (&[0xf7, 0xd8], -x),
                (&[0x83, 0xc0, 0xff], x - 1),
            ];
            for &(body, whole) in cases {
                let mut code = arithmetic(a, b, body);
                code.push(0xc3);
                let result = whole as i32;
                assert_eq!(evaluate(&code).unwrap(), result);
                code.pop();
                let equal = result == 0;
                let less = whole < 0;
                for (condition, taken) in [
                    (0x84, equal),
                    (0x85, !equal),
                    (0x8c, less),
                    (0x8d, !less),
                    (0x8e, less || equal),
                    (0x8f, !less && !equal),
                ] {
                    let mut branch = code.clone();
                    branch.extend([0x0f, condition, 6, 0, 0, 0]);
                    branch.extend([0xb8, 0, 0, 0, 0, 0xc3, 0xb8, 1, 0, 0, 0, 0xc3]);
                    assert_eq!(evaluate(&branch).unwrap(), i32::from(taken));
                }
            }
        }
    }
}

#[test]
fn signed_products_division_and_remainder() {
    for a in [i32::MIN, -21, 0, 21, i32::MAX] {
        for b in [i32::MIN, -4, -1, 0, 1, 4, i32::MAX] {
            let product = i64::from(a) * i64::from(b);
            for (op, want) in [
                (&[0xf7, 0xe9, 0xc3][..], Some(product as i32)),
                (
                    &[0xf7, 0xe9, 0x89, 0xd0, 0xc3],
                    Some((product >> 32) as i32),
                ),
                (&[0x99, 0xf7, 0xf9, 0xc3], a.checked_div(b)),
                (&[0x99, 0xf7, 0xf9, 0x89, 0xd0, 0xc3], a.checked_rem(b)),
            ] {
                assert_eq!(evaluate(&arithmetic(a, b, op)).ok(), want);
            }
        }
    }
    // A 64-bit minimum dividend cannot be negated, even before narrowing.
    let code = arithmetic(0, -1, &[0xba, 0, 0, 0, 0x80, 0xf7, 0xf9, 0xc3]);
    assert!(evaluate(&code).is_err());
}

#[test]
fn frames_variables_owner_and_relocated_callback() {
    let mut s = script(&[
        0x55, 0x89, 0xe5, 0x83, 0xec, 4, // reserve one local
        0x8b, 0x75, 8, 0x8b, 0x5e, 0xf4, // variables and owner
        0x8b, 0x45, 12, 0x03, 0x45, 16, // args[0] + args[1]
        0x89, 0x45, 0xfc, 0x8b, 0x4d, 0xfc, // round trip via local
        0x89, 0x4e, 4, 0x8d, 0x46, 4, // vars[1] and its virtual address
        0x50, 0x53, 0xe8,
    ]);
    s.links.insert(s.code.len() as u32, 17);
    s.code.extend([0xff; 4]);
    s.code.extend([0x03, 0x06, 0x89, 0xec, 0x5d, 0xc2, 12, 0]);
    let mut vars = [0, 0];
    let result = run(&s, 0, &mut vars, 91, &[20, 3], &mut |id, args, v| {
        assert_eq!(id, 17);
        assert_eq!(&args[..3], &[91, VARIABLES_AT + 4, 23]);
        assert_eq!(v[1], 23);
        v[0] = 12;
        Ok((2, 30))
    });
    assert_eq!(result.unwrap(), 42);
    assert_eq!(vars, [12, 23]);
    assert!(
        run(&s, 0, &mut vars, 0, &[1; 16], &mut |_, _, _| Ok((
            usize::MAX,
            0
        )))
        .is_err()
    );
    let error = run(&s, 0, &mut vars, 0, &[], &mut |_, _, _| unreachable!()).unwrap_err();
    assert!(error.to_string().contains("frame"));
}

#[test]
fn unlinked_calls_use_the_virtual_stack() {
    let code = [
        0xb8, 6, 0, 0, 0, 0x50, // one local-call argument
        0xe8, 1, 0, 0, 0, 0xc3, 0x55, 0x89, 0xe5, 0x8b, 0x45, 8, 0x05, 4, 0, 0, 0, 0x5d, 0xc2, 4,
        0,
    ];
    assert_eq!(evaluate(&code).unwrap(), 10);
    for n in 0..code.len() {
        assert!(evaluate(&code[..n]).is_err());
    }
}

#[test]
fn reject_invalid_operands_control_flow_and_unbounded_loops() {
    let cases: &[&[u8]] = &[
        &[],
        &[0x8b],
        &[0x8b, 0x08],
        &[0x89, 0xc4],
        &[0x83, 0xec, 0xfc],
        &[0x83, 0xec, 2],
        &[0x31, 0xe4],
        &[0x0b, 0xe0],
        &[0x54],
        &[0x5c],
        &[0x58, 0x58, 0x58],
        &[0x8d, 0xc0],
        &[0x0f, 0x80],
        &[0xff],
        &[0xe9, 0xfb, 0xff, 0xff, 0xff], // jump to self
        &[0xe8, 0xfb, 0xff, 0xff, 0xff], // recursive local call
    ];
    for code in cases {
        assert!(evaluate(code).unwrap_err().to_string().contains("ECO at"));
    }
    for body in [
        [0x89, 0x46, 0xf4],
        [0x8b, 0x46, 8],
        [0x8b, 0x46, 1],
        [0x8d, 0x66, 4],
        [0x8b, 0x45, 0xfc],
    ] {
        let mut code = vec![0x55, 0x89, 0xe5, 0x8b, 0x75, 8];
        code.extend(body);
        code.extend([0x5d, 0xc3]);
        assert!(evaluate(&code).unwrap_err().to_string().contains("0x6"));
    }
    let s = script(&[0xc3]);
    let mut noop = |_: u32, _: &[i32], _: &mut [i32]| Ok((0, 0));
    assert!(run(&s, 0, &mut [0; 2], 0, &[0; 17], &mut noop).is_err());
    assert!(run(&s, 0, &mut [0; 1], 0, &[], &mut noop).is_err());
    assert!(run(&s, u32::MAX, &mut [0; 2], 0, &[], &mut noop).is_err());
}
