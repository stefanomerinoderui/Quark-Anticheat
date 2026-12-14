//! CMD_ATTEST plumbing: the daemon's half of the attestation challenge
//! (sdk/quark_attest.h). The daemon never holds the key and never signs: it
//! checks the game's challenge, hands it to quark_cli (root, holds the key,
//! talks to the kernel) and relays the signed response back.
//!
//! Kept free of I/O so it can be tested alone:
//!   rustc --edition 2024 --test quark_daemon/src/attest.rs -o /tmp/attest_tests

/// Mirrors QUARK_ATTEST_VERSION / QUARK_CHALLENGE_SIZE / QUARK_RESPONSE_SIZE.
pub const ATTEST_VERSION: u8 = 1;
pub const CHALLENGE_SIZE: usize = 73;
pub const RESPONSE_SIZE: usize = 307;

/// Reply to CMD_ATTEST, mirrored by QUARK_ATTEST_STATUS_* in sdk/quark_sdk.c:
/// `[status:1][len:u16 LE][len bytes]`, len is RESPONSE_SIZE only on Ok.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
#[repr(u8)]
pub enum AttestStatus {
    Ok = 0,
    BadRequest = 1,
    NotRegistered = 2,
    SignerFailed = 3,
}

/// Checks a challenge's length and version before anything is run with it.
pub fn validate_challenge(payload: &[u8]) -> Result<(), AttestStatus> {
    if payload.len() != CHALLENGE_SIZE || payload[0] != ATTEST_VERSION {
        return Err(AttestStatus::BadRequest);
    }
    Ok(())
}

pub fn hex_encode(bytes: &[u8]) -> String {
    const DIGITS: &[u8; 16] = b"0123456789abcdef";
    let mut out = String::with_capacity(bytes.len() * 2);
    for b in bytes {
        out.push(DIGITS[(b >> 4) as usize] as char);
        out.push(DIGITS[(b & 0x0f) as usize] as char);
    }
    out
}

fn hex_decode(text: &str) -> Option<Vec<u8>> {
    let text = text.as_bytes();
    if !text.len().is_multiple_of(2) {
        return None;
    }
    let nibble = |c: u8| -> Option<u8> {
        match c {
            b'0'..=b'9' => Some(c - b'0'),
            b'a'..=b'f' => Some(c - b'a' + 10),
            b'A'..=b'F' => Some(c - b'A' + 10),
            _ => None,
        }
    };
    text.chunks(2)
        .map(|pair| Some((nibble(pair[0])? << 4) | nibble(pair[1])?))
        .collect()
}

/// Extra quark_cli arguments after `4 <pid>`: `<bpf_lsm 0|1> <challenge hex>`.
pub fn attest_cli_args(bpf_lsm_active: bool, challenge: &[u8]) -> [String; 2] {
    [
        (bpf_lsm_active as u8).to_string(),
        hex_encode(challenge),
    ]
}

/// Pulls the signed response out of quark_cli's stdout (`QUARK_ATTEST:<hex>`).
/// None unless exactly one well-formed line of the right size is present.
pub fn parse_attest_output(stdout: &str) -> Option<[u8; RESPONSE_SIZE]> {
    let mut found: Option<[u8; RESPONSE_SIZE]> = None;
    for line in stdout.lines() {
        if let Some(hex) = line.strip_prefix("QUARK_ATTEST:") {
            if found.is_some() {
                return None;
            }
            let bytes = hex_decode(hex.trim())?;
            found = Some(bytes.try_into().ok()?);
        }
    }
    found
}

pub fn build_attest_reply(status: AttestStatus, body: Option<&[u8; RESPONSE_SIZE]>) -> Vec<u8> {
    let body: &[u8] = match (status, body) {
        (AttestStatus::Ok, Some(b)) => b,
        _ => &[],
    };
    let status = if body.is_empty() && status == AttestStatus::Ok {
        AttestStatus::SignerFailed
    } else {
        status
    };
    let mut reply = Vec::with_capacity(3 + body.len());
    reply.push(status as u8);
    reply.extend_from_slice(&(body.len() as u16).to_le_bytes());
    reply.extend_from_slice(body);
    reply
}

#[cfg(test)]
mod tests {
    use super::*;

    fn challenge() -> Vec<u8> {
        let mut c = vec![0xabu8; CHALLENGE_SIZE];
        c[0] = ATTEST_VERSION;
        c
    }

    #[test]
    fn challenge_validation() {
        assert_eq!(validate_challenge(&challenge()), Ok(()));
        assert_eq!(validate_challenge(&challenge()[..72]), Err(AttestStatus::BadRequest));
        let mut bad = challenge();
        bad[0] = 2;
        assert_eq!(validate_challenge(&bad), Err(AttestStatus::BadRequest));
    }

    #[test]
    fn cli_args_are_flag_and_hex() {
        let args = attest_cli_args(true, &challenge());
        assert_eq!(args[0], "1");
        assert_eq!(args[1].len(), CHALLENGE_SIZE * 2);
        assert!(args[1].starts_with("01abab"));
        assert_eq!(attest_cli_args(false, &challenge())[0], "0");
    }

    #[test]
    fn parses_the_attest_line_among_others() {
        let body: Vec<u8> = (0..RESPONSE_SIZE).map(|i| i as u8).collect();
        let out = format!(
            "[QUARK-CLI] Sending...\nQUARK_OK:1\nQUARK_VERSION:0.4.0\nQUARK_ATTEST:{}\n",
            hex_encode(&body)
        );
        let parsed = parse_attest_output(&out).expect("parsed");
        assert_eq!(&parsed[..], &body[..]);
    }

    #[test]
    fn rejects_missing_short_bad_or_duplicate_lines() {
        assert!(parse_attest_output("QUARK_OK:1\n").is_none());
        assert!(parse_attest_output("QUARK_ATTEST:abcd\n").is_none());
        let good = hex_encode(&[0u8; RESPONSE_SIZE]);
        let mut bad = good.clone();
        bad.replace_range(0..1, "z");
        assert!(parse_attest_output(&format!("QUARK_ATTEST:{}\n", bad)).is_none());
        assert!(parse_attest_output(&format!("QUARK_ATTEST:{good}\nQUARK_ATTEST:{good}\n")).is_none());
    }

    #[test]
    fn reply_layout() {
        let body = [7u8; RESPONSE_SIZE];
        let ok = build_attest_reply(AttestStatus::Ok, Some(&body));
        assert_eq!(ok.len(), 3 + RESPONSE_SIZE);
        assert_eq!(ok[0], 0);
        assert_eq!(u16::from_le_bytes([ok[1], ok[2]]) as usize, RESPONSE_SIZE);
        assert_eq!(ok[3], 7);

        let err = build_attest_reply(AttestStatus::NotRegistered, Some(&body));
        assert_eq!(err, vec![2, 0, 0]);
        // "Ok" without a body is never sent as success.
        assert_eq!(build_attest_reply(AttestStatus::Ok, None), vec![3, 0, 0]);
    }
}
