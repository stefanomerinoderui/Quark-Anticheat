/*
 * Small helpers shared by the attestation demo server and client. Demo code:
 * not part of the SDK, not meant for production servers.
 *
 * Wire protocol over TCP (all sizes from sdk/quark_attest.h):
 *   client -> server: [name_len:1][account name]
 *   repeat N rounds:
 *     server -> client: challenge (QUARK_CHALLENGE_SIZE bytes)
 *     client -> server: response  (QUARK_RESPONSE_SIZE bytes)
 *     server -> client: [verdict:1] (quark_verify_status, 0 = accepted)
 */
#ifndef QUARK_DEMO_NET_H
#define QUARK_DEMO_NET_H

#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <unistd.h>

static inline int demo_read_full(int fd, uint8_t *buf, size_t len) {
  size_t got = 0;
  while (got < len) {
    ssize_t n = read(fd, buf + got, len - got);
    if (n < 0 && errno == EINTR) {
      continue;
    }
    if (n <= 0) {
      return -1;
    }
    got += (size_t)n;
  }
  return 0;
}

static inline int demo_write_full(int fd, const uint8_t *buf, size_t len) {
  size_t sent = 0;
  while (sent < len) {
    ssize_t n = write(fd, buf + sent, len - sent);
    if (n < 0 && errno == EINTR) {
      continue;
    }
    if (n <= 0) {
      return -1;
    }
    sent += (size_t)n;
  }
  return 0;
}

static inline void demo_print_hex(const char *label, const uint8_t *buf,
                                  size_t len) {
  size_t i;
  printf("%s", label);
  for (i = 0; i < len; i++) {
    printf("%02x", buf[i]);
  }
  printf("\n");
}

#endif /* QUARK_DEMO_NET_H */
