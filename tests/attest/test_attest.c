/*
 * Unit tests for the attestation challenge: signer (sdk/quark_attest_sign.c)
 * and server verifier (sdk/quark_server.c). No kernel, daemon or root needed:
 * a throwaway P-256 key stands in for the machine key.
 *
 *   make test-attest
 */
#include <openssl/ec.h>
#include <openssl/evp.h>
#include <stdio.h>
#include <string.h>

#include "quark_attest.h"
#include "quark_attest_sign.h"
#include "quark_server.h"

static int failures = 0;
static int checks = 0;

#define EXPECT_STATUS(got, want, what)                                         \
  do {                                                                         \
    quark_verify_status got_ = (got);                                          \
    checks++;                                                                  \
    if (got_ != (want)) {                                                      \
      failures++;                                                              \
      (void)fprintf(stderr, "FAIL %s: got '%s', want '%s'\n", (what),         \
                    quark_verify_status_str(got_),                             \
                    quark_verify_status_str(want));                            \
    } else {                                                                   \
      (void)printf("ok   %s\n", (what));                                       \
    }                                                                          \
  } while (0)

#define EXPECT_TRUE(cond, what)                                                \
  do {                                                                         \
    checks++;                                                                  \
    if (!(cond)) {                                                             \
      failures++;                                                              \
      (void)fprintf(stderr, "FAIL %s\n", (what));                              \
    } else {                                                                   \
      (void)printf("ok   %s\n", (what));                                       \
    }                                                                          \
  } while (0)

static EVP_PKEY *new_key(void) { return EVP_EC_gen("P-256"); }

static void default_inputs(struct quark_attest_inputs *in, uint8_t flags,
                           uint64_t counter) {
  static const char boot[] = "3f2c9a1e-7b44-4c1d-9e0a-5b6c7d8e9f10";
  memset(in, 0, sizeof(*in));
  in->game_pid = 4242;
  in->flags = flags;
  (void)snprintf(in->module_version, sizeof(in->module_version), "%s",
                 "0.4.0");
  (void)quark_attest_parse_boot_id(boot, in->boot_id);
  in->counter = counter;
}

static int sign_with(EVP_PKEY *key, const uint8_t *challenge, uint8_t flags,
                     uint64_t counter, uint8_t *out) {
  struct quark_attest_inputs in;
  default_inputs(&in, flags, counter);
  return quark_attest_sign(key, challenge, &in, out);
}

int main(void) {
  EVP_PKEY *key = new_key();
  EVP_PKEY *other = new_key();
  uint8_t server_id[QUARK_ATTEST_ID_SIZE];
  uint8_t other_server[QUARK_ATTEST_ID_SIZE];
  uint8_t challenge[QUARK_CHALLENGE_SIZE];
  uint8_t challenge2[QUARK_CHALLENGE_SIZE];
  uint8_t resp[QUARK_RESPONSE_SIZE];
  uint8_t tampered[QUARK_RESPONSE_SIZE];
  uint8_t pub[QUARK_ATTEST_PUBKEY_SIZE];
  uint8_t other_pub[QUARK_ATTEST_PUBKEY_SIZE];
  struct quark_attest_report report;
  struct quark_attest_prev prev;
  const uint8_t ok_flags = QUARK_ATTEST_FLAG_PID_PROTECTED;
  uint8_t boot[QUARK_REPORT_BOOT_ID_SIZE];

  if (key == NULL || other == NULL ||
      quark_attest_pubkey(key, pub) != 0 ||
      quark_attest_pubkey(other, other_pub) != 0 ||
      quark_server_id_from_name("lobby.example:8452", server_id) != 0 ||
      quark_server_id_from_name("evil.example:8452", other_server) != 0 ||
      quark_server_new_challenge(server_id, 7, challenge) != 0 ||
      quark_server_new_challenge(server_id, 7, challenge2) != 0) {
    (void)fprintf(stderr, "setup failed\n");
    return 2;
  }

  EXPECT_TRUE(memcmp(&challenge[QUARK_CHALLENGE_OFF_NONCE],
                     &challenge2[QUARK_CHALLENGE_OFF_NONCE],
                     QUARK_ATTEST_NONCE_SIZE) != 0,
              "two challenges get different nonces");
  EXPECT_TRUE(quark_attest_parse_boot_id("not-a-uuid", boot) != 0,
              "malformed boot_id rejected");

  /* 1. Happy path, first use (no enrolled key yet). */
  EXPECT_TRUE(sign_with(key, challenge, ok_flags, 1000, resp) == 0,
              "sign a valid report");
  EXPECT_STATUS(quark_server_verify(challenge, resp, sizeof(resp), NULL, NULL,
                                    0, &report),
                QUARK_VERIFY_OK, "valid response, first use");
  EXPECT_TRUE(report.game_pid == 4242 && report.counter == 1000 &&
                  strcmp(report.module_version, "0.4.0") == 0 &&
                  memcmp(report.pubkey, pub, sizeof(pub)) == 0,
              "report fields parsed back");

  /* 2. Same key, enrolled. */
  EXPECT_STATUS(quark_server_verify(challenge, resp, sizeof(resp), pub, NULL,
                                    0, NULL),
                QUARK_VERIFY_OK, "valid response, enrolled key");

  /* 3. Answer to another challenge (replay of an old response). */
  EXPECT_STATUS(quark_server_verify(challenge2, resp, sizeof(resp), pub, NULL,
                                    0, NULL),
                QUARK_VERIFY_CHALLENGE_MISMATCH, "replay against a new nonce");

  /* 4. Challenge meant for another server (relay). */
  {
    uint8_t foreign[QUARK_CHALLENGE_SIZE];
    uint8_t relayed[QUARK_RESPONSE_SIZE];
    memcpy(foreign, challenge, sizeof(foreign));
    memcpy(&foreign[QUARK_CHALLENGE_OFF_SERVER_ID], other_server,
           QUARK_ATTEST_ID_SIZE);
    (void)sign_with(key, foreign, ok_flags, 1001, relayed);
    EXPECT_STATUS(quark_server_verify(challenge, relayed, sizeof(relayed), pub,
                                      NULL, 0, NULL),
                  QUARK_VERIFY_CHALLENGE_MISMATCH,
                  "response made for another server");
  }

  /* 5. Same nonce, other session id. */
  {
    uint8_t other_session[QUARK_CHALLENGE_SIZE];
    memcpy(other_session, challenge, sizeof(other_session));
    quark_put_le64(&other_session[QUARK_CHALLENGE_OFF_SESSION_ID], 8);
    EXPECT_STATUS(quark_server_verify(other_session, resp, sizeof(resp), pub,
                                      NULL, 0, NULL),
                  QUARK_VERIFY_CHALLENGE_MISMATCH, "other session id");
  }

  /* 6. Flip the protected flag after signing (the attack we have today). */
  memcpy(tampered, resp, sizeof(tampered));
  tampered[QUARK_REPORT_OFF_FLAGS] ^= QUARK_ATTEST_FLAG_BPF_LSM;
  EXPECT_STATUS(quark_server_verify(challenge, tampered, sizeof(tampered), pub,
                                    NULL, QUARK_POLICY_REQUIRE_BPF_LSM, NULL),
                QUARK_VERIFY_BAD_SIGNATURE, "flags edited after signing");

  /* 7. Edit the pid after signing. */
  memcpy(tampered, resp, sizeof(tampered));
  tampered[QUARK_REPORT_OFF_PID] ^= 0x01U;
  EXPECT_STATUS(quark_server_verify(challenge, tampered, sizeof(tampered), pub,
                                    NULL, 0, NULL),
                QUARK_VERIFY_BAD_SIGNATURE, "pid edited after signing");

  /* 8. Signed by another key than the enrolled one. */
  {
    uint8_t forged[QUARK_RESPONSE_SIZE];
    (void)sign_with(other, challenge, ok_flags, 1002, forged);
    EXPECT_STATUS(quark_server_verify(challenge, forged, sizeof(forged), pub,
                                      NULL, 0, NULL),
                  QUARK_VERIFY_KEY_NOT_ENROLLED, "signed by a stranger's key");

    /* 9. Swap in the enrolled pubkey but keep the stranger's signature:
     * key_id no longer matches. */
    memcpy(&forged[QUARK_RESPONSE_OFF_PUBKEY], pub, sizeof(pub));
    EXPECT_STATUS(quark_server_verify(challenge, forged, sizeof(forged), pub,
                                      NULL, 0, NULL),
                  QUARK_VERIFY_KEY_ID_MISMATCH, "pubkey swapped, key_id kept");

    /* 10. ... and fix key_id too: now only the signature gives it away. */
    memcpy(&forged[QUARK_REPORT_OFF_KEY_ID], &resp[QUARK_REPORT_OFF_KEY_ID],
           QUARK_ATTEST_ID_SIZE);
    EXPECT_STATUS(quark_server_verify(challenge, forged, sizeof(forged), pub,
                                      NULL, 0, NULL),
                  QUARK_VERIFY_BAD_SIGNATURE, "pubkey and key_id swapped");
  }

  /* 11. Corrupted signature bytes. */
  memcpy(tampered, resp, sizeof(tampered));
  tampered[QUARK_RESPONSE_OFF_SIG + 10] ^= 0xFFU;
  EXPECT_STATUS(quark_server_verify(challenge, tampered, sizeof(tampered), pub,
                                    NULL, 0, NULL),
                QUARK_VERIFY_BAD_SIGNATURE, "signature bytes corrupted");

  /* 12. Wrong length and bad format. */
  EXPECT_STATUS(quark_server_verify(challenge, resp, sizeof(resp) - 1, pub,
                                    NULL, 0, NULL),
                QUARK_VERIFY_BAD_LENGTH, "truncated response");
  memcpy(tampered, resp, sizeof(tampered));
  tampered[0] = 'X';
  EXPECT_STATUS(quark_server_verify(challenge, tampered, sizeof(tampered), pub,
                                    NULL, 0, NULL),
                QUARK_VERIFY_BAD_FORMAT, "wrong domain string");
  memcpy(tampered, resp, sizeof(tampered));
  quark_put_le16(&tampered[QUARK_RESPONSE_OFF_SIG_LEN], 200);
  EXPECT_STATUS(quark_server_verify(challenge, tampered, sizeof(tampered), pub,
                                    NULL, 0, NULL),
                QUARK_VERIFY_BAD_FORMAT, "signature length out of range");

  /* 13. Counter: same boot must strictly increase, a reboot resets it. */
  memcpy(prev.boot_id, report.boot_id, sizeof(prev.boot_id));
  prev.counter = 1000;
  EXPECT_STATUS(quark_server_verify(challenge, resp, sizeof(resp), pub, &prev,
                                    0, NULL),
                QUARK_VERIFY_STALE_COUNTER, "counter not increasing");
  prev.counter = 999;
  EXPECT_STATUS(quark_server_verify(challenge, resp, sizeof(resp), pub, &prev,
                                    0, NULL),
                QUARK_VERIFY_OK, "counter increased");
  prev.boot_id[0] ^= 0xFFU;
  prev.counter = 5000000;
  EXPECT_STATUS(quark_server_verify(challenge, resp, sizeof(resp), pub, &prev,
                                    0, NULL),
                QUARK_VERIFY_OK, "new boot resets the counter");

  /* 14. Policy. */
  (void)sign_with(key, challenge, 0, 1003, tampered);
  EXPECT_STATUS(quark_server_verify(challenge, tampered, sizeof(tampered), pub,
                                    NULL, 0, &report),
                QUARK_VERIFY_NOT_PROTECTED, "kernel says pid not protected");
  EXPECT_TRUE(report.counter == 1003,
              "report still filled when policy rejects");
  (void)sign_with(key, challenge,
                  ok_flags | QUARK_ATTEST_FLAG_TESTING_BUILD, 1004, tampered);
  EXPECT_STATUS(quark_server_verify(challenge, tampered, sizeof(tampered), pub,
                                    NULL, 0, NULL),
                QUARK_VERIFY_TESTING_BUILD, "testing build, production policy");
  EXPECT_STATUS(quark_server_verify(challenge, tampered, sizeof(tampered), pub,
                                    NULL, QUARK_POLICY_ALLOW_TESTING_BUILD,
                                    NULL),
                QUARK_VERIFY_OK, "testing build, lab policy");
  EXPECT_STATUS(quark_server_verify(challenge, resp, sizeof(resp), pub, NULL,
                                    QUARK_POLICY_REQUIRE_BPF_LSM, NULL),
                QUARK_VERIFY_NO_BPF_LSM, "BPF-LSM required but off");
  (void)sign_with(key, challenge, ok_flags | QUARK_ATTEST_FLAG_BPF_LSM, 1005,
                  tampered);
  EXPECT_STATUS(quark_server_verify(challenge, tampered, sizeof(tampered), pub,
                                    NULL, QUARK_POLICY_REQUIRE_BPF_LSM, NULL),
                QUARK_VERIFY_OK, "BPF-LSM required and on");

  /* 15. The signer refuses a challenge with an unknown version. */
  {
    uint8_t bad[QUARK_CHALLENGE_SIZE];
    memcpy(bad, challenge, sizeof(bad));
    bad[QUARK_CHALLENGE_OFF_VERSION] = 2;
    EXPECT_TRUE(sign_with(key, bad, ok_flags, 1006, tampered) != 0,
                "signer rejects unknown challenge version");
  }

  EVP_PKEY_free(key);
  EVP_PKEY_free(other);
  (void)printf("\n%d/%d checks passed\n", checks - failures, checks);
  return failures == 0 ? 0 : 1;
}
