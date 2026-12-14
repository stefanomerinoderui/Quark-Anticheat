#include "quark_attest_sign.h"

#include <openssl/core_names.h>
#include <openssl/sha.h>
#include <string.h>

int quark_attest_pubkey(EVP_PKEY *key, uint8_t out[QUARK_ATTEST_PUBKEY_SIZE]) {
  size_t len = 0;

  if (key == NULL || EVP_PKEY_get_base_id(key) != EVP_PKEY_EC) {
    return -1;
  }
  if (EVP_PKEY_get_octet_string_param(key, OSSL_PKEY_PARAM_PUB_KEY, out,
                                      QUARK_ATTEST_PUBKEY_SIZE, &len) != 1) {
    return -1;
  }
  // 65 bytes starting with 0x04 is exactly an uncompressed P-256 point; a
  // compressed point (33 bytes) or another curve doesn't fit the format.
  if (len != QUARK_ATTEST_PUBKEY_SIZE || out[0] != 0x04) {
    return -1;
  }
  return 0;
}

static void build_report(const uint8_t challenge[QUARK_CHALLENGE_SIZE],
                         const uint8_t key_id[SHA256_DIGEST_LENGTH],
                         const struct quark_attest_inputs *in,
                         uint8_t report[QUARK_REPORT_SIZE]) {
  memset(report, 0, QUARK_REPORT_SIZE);
  memcpy(&report[QUARK_REPORT_OFF_DOMAIN], QUARK_ATTEST_DOMAIN,
         sizeof(QUARK_ATTEST_DOMAIN)); // includes the NUL: 16 bytes
  memcpy(&report[QUARK_REPORT_OFF_SERVER_ID],
         &challenge[QUARK_CHALLENGE_OFF_SERVER_ID], QUARK_ATTEST_ID_SIZE);
  memcpy(&report[QUARK_REPORT_OFF_SESSION_ID],
         &challenge[QUARK_CHALLENGE_OFF_SESSION_ID], 8);
  memcpy(&report[QUARK_REPORT_OFF_NONCE], &challenge[QUARK_CHALLENGE_OFF_NONCE],
         QUARK_ATTEST_NONCE_SIZE);
  memcpy(&report[QUARK_REPORT_OFF_KEY_ID], key_id, SHA256_DIGEST_LENGTH);
  quark_put_le32(&report[QUARK_REPORT_OFF_PID], in->game_pid);
  report[QUARK_REPORT_OFF_FLAGS] = in->flags;
  // strnlen: module_version is NUL-terminated by contract, but never read past
  // the 16 bytes the report has room for.
  memcpy(&report[QUARK_REPORT_OFF_VERSION], in->module_version,
         strnlen(in->module_version, QUARK_REPORT_VERSION_SIZE));
  memcpy(&report[QUARK_REPORT_OFF_BOOT_ID], in->boot_id,
         QUARK_REPORT_BOOT_ID_SIZE);
  quark_put_le64(&report[QUARK_REPORT_OFF_COUNTER], in->counter);
}

int quark_attest_sign(EVP_PKEY *key,
                      const uint8_t challenge[QUARK_CHALLENGE_SIZE],
                      const struct quark_attest_inputs *in,
                      uint8_t out[QUARK_RESPONSE_SIZE]) {
  uint8_t pubkey[QUARK_ATTEST_PUBKEY_SIZE];
  uint8_t key_id[SHA256_DIGEST_LENGTH];
  EVP_MD_CTX *mdctx = NULL;
  size_t sig_len = QUARK_ATTEST_MAX_SIG_SIZE;
  int ret = -1;

  if (challenge == NULL || in == NULL || out == NULL ||
      challenge[QUARK_CHALLENGE_OFF_VERSION] != QUARK_ATTEST_VERSION) {
    return -1;
  }
  if (quark_attest_pubkey(key, pubkey) != 0) {
    return -1;
  }
  if (SHA256(pubkey, sizeof(pubkey), key_id) == NULL) {
    return -1;
  }

  memset(out, 0, QUARK_RESPONSE_SIZE);
  build_report(challenge, key_id, in, &out[QUARK_RESPONSE_OFF_REPORT]);
  memcpy(&out[QUARK_RESPONSE_OFF_PUBKEY], pubkey, sizeof(pubkey));

  mdctx = EVP_MD_CTX_new();
  if (mdctx == NULL) {
    return -1;
  }
  // Same primitive as quark_cli's netlink signatures (ECDSA P-256 over
  // SHA-256, DER output), so one OpenSSL call verifies it on the server.
  if (EVP_DigestSignInit(mdctx, NULL, EVP_sha256(), NULL, key) == 1 &&
      EVP_DigestSign(mdctx, &out[QUARK_RESPONSE_OFF_SIG], &sig_len,
                     &out[QUARK_RESPONSE_OFF_REPORT], QUARK_REPORT_SIZE) == 1 &&
      sig_len > 0 && sig_len <= QUARK_ATTEST_MAX_SIG_SIZE) {
    quark_put_le16(&out[QUARK_RESPONSE_OFF_SIG_LEN], (uint16_t)sig_len);
    ret = 0;
  }
  EVP_MD_CTX_free(mdctx);

  if (ret != 0) {
    memset(out, 0, QUARK_RESPONSE_SIZE);
  }
  return ret;
}

static int hex_value(char c) {
  if (c >= '0' && c <= '9') {
    return c - '0';
  }
  if (c >= 'a' && c <= 'f') {
    return c - 'a' + 10;
  }
  if (c >= 'A' && c <= 'F') {
    return c - 'A' + 10;
  }
  return -1;
}

int quark_attest_parse_boot_id(const char *text,
                               uint8_t out[QUARK_REPORT_BOOT_ID_SIZE]) {
  size_t filled = 0;
  int high = -1;

  if (text == NULL) {
    return -1;
  }
  for (const char *p = text; *p != '\0' && *p != '\n'; p++) {
    if (*p == '-') {
      continue;
    }
    int v = hex_value(*p);
    if (v < 0 || filled >= QUARK_REPORT_BOOT_ID_SIZE) {
      return -1;
    }
    if (high < 0) {
      high = v;
    } else {
      out[filled++] = (uint8_t)((high << 4) | v);
      high = -1;
    }
  }
  return (filled == QUARK_REPORT_BOOT_ID_SIZE && high < 0) ? 0 : -1;
}
