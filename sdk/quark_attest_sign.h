/*
 * Builds and signs an attestation report (sdk/quark_attest.h) with OpenSSL.
 *
 * Used by quark_cli, which runs as root and holds the machine key, and by the
 * tests. Not part of the game-facing SDK: a game never sees the key.
 */
#ifndef QUARK_ATTEST_SIGN_H
#define QUARK_ATTEST_SIGN_H

#include <openssl/evp.h>
#include <stdint.h>

#include "quark_attest.h"

#ifdef __cplusplus
extern "C" {
#endif

/* What the signer vouches for, besides the challenge it copies. */
struct quark_attest_inputs {
  uint32_t game_pid;
  uint8_t flags; /* QUARK_ATTEST_FLAG_* */
  char module_version[QUARK_REPORT_VERSION_SIZE + 1];
  uint8_t boot_id[QUARK_REPORT_BOOT_ID_SIZE];
  uint64_t counter;
};

/* Writes key's public point (SEC1 uncompressed, 65 bytes) to out.
 * Returns 0 on success, -1 if the key isn't an uncompressed P-256 key. */
int quark_attest_pubkey(EVP_PKEY *key, uint8_t out[QUARK_ATTEST_PUBKEY_SIZE]);

/* Checks the challenge's version, builds the report from it and `in`, signs
 * SHA-256(report) with key and writes the full response to out.
 * Returns 0 on success, -1 on a bad challenge or any OpenSSL failure. */
int quark_attest_sign(EVP_PKEY *key,
                      const uint8_t challenge[QUARK_CHALLENGE_SIZE],
                      const struct quark_attest_inputs *in,
                      uint8_t out[QUARK_RESPONSE_SIZE]);

/* Parses a boot_id UUID string ("xxxxxxxx-xxxx-...") into 16 raw bytes.
 * Returns 0 on success, -1 on malformed input. */
int quark_attest_parse_boot_id(const char *text,
                               uint8_t out[QUARK_REPORT_BOOT_ID_SIZE]);

#ifdef __cplusplus
}
#endif

#endif /* QUARK_ATTEST_SIGN_H */
