/*
 * Demo client for the attestation challenge. Normally answers through the
 * real stack (quark_sdk_attest -> quark_daemon -> quark_cli -> kernel), so it
 * must run on a machine with Quark installed and loaded.
 *
 *   quark_attest_client [--host 127.0.0.1] [--port 8453] [--account NAME]
 *                       [--dump] [--delay-ms N]
 *                       [--replay | --flip-flag | --forge-key FILE.pem]
 *                       [--offline-key FILE.pem]
 *
 * Attack modes, each of which the server should reject:
 *   --replay         answer every challenge after the first with the first
 *                    response (a recorded "yes").
 *   --flip-flag      sign honestly, then toggle the BPF-LSM bit in the report
 *                    (what editing quarkActive in the engine amounts to today).
 *   --forge-key F    sign with another key F, i.e. a cheater's own key, sent
 *                    for an account that already enrolled a different one.
 *   --delay-ms N     wait N ms before answering, to hit the server's TTL.
 * --offline-key F    skip the daemon and sign locally with F claiming a
 *                    protected pid: only for trying the server without the
 *                    kernel module. It is exactly what root on a cheater's
 *                    machine can do with the machine key (see the vault note).
 */
#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <openssl/evp.h>
#include <openssl/pem.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <time.h>

#include "demo_net.h"
#include "quark_attest.h"
#include "quark_attest_sign.h"
#include "quark_sdk.h"

static EVP_PKEY *load_key(const char *path) {
  EVP_PKEY *key = NULL;
  FILE *fp = fopen(path, "r");
  if (!fp) {
    perror(path);
    return NULL;
  }
  key = PEM_read_PrivateKey(fp, NULL, NULL, NULL);
  (void)fclose(fp);
  if (!key) {
    (void)fprintf(stderr, "[CLIENT] cannot parse key %s\n", path);
  }
  return key;
}

static int sign_locally(EVP_PKEY *key, const uint8_t *challenge,
                        uint8_t *out) {
  struct quark_attest_inputs in;
  struct timespec ts;
  memset(&in, 0, sizeof(in));
  in.game_pid = (uint32_t)getpid();
  in.flags = QUARK_ATTEST_FLAG_PID_PROTECTED;
  (void)snprintf(in.module_version, sizeof(in.module_version), "%s",
                 "offline");
  (void)clock_gettime(CLOCK_BOOTTIME, &ts);
  in.counter = (uint64_t)ts.tv_sec * 1000000000ULL + (uint64_t)ts.tv_nsec;
  // boot_id left zeroed: a fixed fake boot.
  return quark_attest_sign(key, challenge, &in, out);
}

static long parse_nonneg(const char *text) {
  char *end = NULL;
  errno = 0;
  long v = strtol(text, &end, 10);
  if (errno != 0 || end == text || *end != '\0' || v < 0) {
    return -1;
  }
  return v;
}

int main(int argc, char *argv[]) {
  const char *host = "127.0.0.1";
  const char *account = "player1";
  const char *offline_key = NULL;
  const char *forge_key = NULL;
  long port = 8453;
  long delay_ms = 0;
  int dump = 0;
  int replay = 0;
  int flip_flag = 0;
  EVP_PKEY *local_key = NULL;
  uint8_t first[QUARK_RESPONSE_SIZE];
  int have_first = 0;
  struct sockaddr_in addr;
  int fd;
  int i;
  int rc = 1;

  // Line-buffered so the log reads in order even when piped to a file.
  (void)setvbuf(stdout, NULL, _IOLBF, 0);

  for (i = 1; i < argc; i++) {
    const char *a = argv[i];
    const char *next = (i + 1 < argc) ? argv[i + 1] : NULL;
    if (strcmp(a, "--dump") == 0) {
      dump = 1;
    } else if (strcmp(a, "--replay") == 0) {
      replay = 1;
    } else if (strcmp(a, "--flip-flag") == 0) {
      flip_flag = 1;
    } else if (next && strcmp(a, "--host") == 0) {
      host = next;
      i++;
    } else if (next && strcmp(a, "--port") == 0) {
      port = parse_nonneg(next);
      i++;
    } else if (next && strcmp(a, "--account") == 0 && strlen(next) > 0 &&
               strlen(next) <= 64) {
      account = next;
      i++;
    } else if (next && strcmp(a, "--delay-ms") == 0) {
      delay_ms = parse_nonneg(next);
      i++;
    } else if (next && strcmp(a, "--offline-key") == 0) {
      offline_key = next;
      i++;
    } else if (next && strcmp(a, "--forge-key") == 0) {
      forge_key = next;
      i++;
    } else {
      (void)fprintf(stderr,
                    "usage: %s [--host H] [--port N] [--account NAME] [--dump] "
                    "[--delay-ms N] [--replay | --flip-flag | --forge-key "
                    "PEM] [--offline-key PEM]\n",
                    argv[0]);
      return 2;
    }
  }

  if (port <= 0 || port > 65535 || delay_ms < 0) {
    (void)fprintf(stderr, "[CLIENT] invalid --port or --delay-ms\n");
    return 2;
  }

  if (forge_key || offline_key) {
    local_key = load_key(forge_key ? forge_key : offline_key);
    if (!local_key) {
      return 1;
    }
  } else if (quark_sdk_init() != 0) {
    (void)fprintf(stderr, "[CLIENT] Quark is not active on this machine\n");
    return 1;
  }

  fd = socket(AF_INET, SOCK_STREAM, 0);
  memset(&addr, 0, sizeof(addr));
  addr.sin_family = AF_INET;
  addr.sin_port = htons((uint16_t)port);
  if (fd < 0 || inet_pton(AF_INET, host, &addr.sin_addr) != 1 ||
      connect(fd, (struct sockaddr *)&addr, sizeof(addr)) != 0) {
    perror("[CLIENT] connect");
    goto out;
  }

  {
    uint8_t name_len = (uint8_t)strlen(account);
    if (demo_write_full(fd, &name_len, 1) != 0 ||
        demo_write_full(fd, (const uint8_t *)account, name_len) != 0) {
      goto out;
    }
  }

  for (;;) {
    uint8_t challenge[QUARK_CHALLENGE_SIZE];
    uint8_t response[QUARK_RESPONSE_SIZE];
    size_t response_len = 0;
    uint8_t verdict = 0;

    if (demo_read_full(fd, challenge, sizeof(challenge)) != 0) {
      rc = 0; // server finished the rounds and closed
      break;
    }
    if (dump) {
      demo_print_hex("[CLIENT] challenge: ", challenge, sizeof(challenge));
    }

    if (replay && have_first) {
      memcpy(response, first, sizeof(response));
    } else if (local_key) {
      if (sign_locally(local_key, challenge, response) != 0) {
        break;
      }
    } else if (quark_sdk_attest(challenge, sizeof(challenge), response,
                                sizeof(response), &response_len) != 0) {
      (void)fprintf(stderr, "[CLIENT] the daemon could not attest\n");
      break;
    }
    if (!have_first) {
      memcpy(first, response, sizeof(first));
      have_first = 1;
    }
    if (flip_flag) {
      response[QUARK_REPORT_OFF_FLAGS] ^= QUARK_ATTEST_FLAG_BPF_LSM;
    }
    if (dump) {
      demo_print_hex("[CLIENT] response: ", response, sizeof(response));
    }
    if (delay_ms > 0) {
      struct timespec ts = {delay_ms / 1000, (delay_ms % 1000) * 1000000L};
      (void)nanosleep(&ts, NULL);
    }
    if (demo_write_full(fd, response, sizeof(response)) != 0 ||
        demo_read_full(fd, &verdict, 1) != 0) {
      break;
    }
    printf("[CLIENT] server verdict: %s\n",
           verdict == 0 ? "accepted" : "rejected");
    if (verdict != 0) {
      break;
    }
  }

out:
  if (fd >= 0) {
    (void)close(fd);
  }
  EVP_PKEY_free(local_key);
  if (!local_key) {
    quark_sdk_close();
  }
  return rc;
}
