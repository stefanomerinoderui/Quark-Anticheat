/*
 * Demo game server for the attestation challenge (sdk/quark_server.h).
 * Stands in for RecoilEngine's CGameServer until the engine speaks the
 * protocol itself: it challenges each client, verifies the signed answer and
 * remembers each account's key on first use (TOFU).
 *
 *   quark_attest_server [--port 8453] [--server-id NAME] [--store FILE]
 *                       [--ttl-ms 3000] [--policy lab|prod]
 *                       [--require-bpf-lsm] [--rounds 3] [--interval-sec 2]
 *
 * One client at a time; each nonce is used once and expires --ttl-ms after
 * it was sent, measured on this server's monotonic clock.
 */
#include <arpa/inet.h>
#include <errno.h>
#include <limits.h>
#include <netinet/in.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <time.h>

#include "demo_net.h"
#include "quark_attest.h"
#include "quark_server.h"

#define MAX_ACCOUNTS 256
#define MAX_NAME 64

struct enrolled {
  char name[MAX_NAME + 1];
  uint8_t pubkey[QUARK_ATTEST_PUBKEY_SIZE];
  struct quark_attest_prev prev;
};

static struct enrolled accounts[MAX_ACCOUNTS];
static size_t account_count = 0;

static int parse_long(const char *text, long min, long max, long *out) {
  char *end = NULL;
  errno = 0;
  long value = strtol(text, &end, 10);
  if (errno != 0 || end == text || *end != '\0' || value < min ||
      value > max) {
    return -1;
  }
  *out = value;
  return 0;
}

static int hex_to_bytes(const char *hex, uint8_t *out, size_t len) {
  size_t i;
  if (strlen(hex) != len * 2) {
    return -1;
  }
  for (i = 0; i < len; i++) {
    char pair[3] = {hex[i * 2], hex[i * 2 + 1], '\0'};
    char *end = NULL;
    unsigned long v = strtoul(pair, &end, 16);
    if (end != pair + 2) {
      return -1;
    }
    out[i] = (uint8_t)v;
  }
  return 0;
}

static void bytes_to_hex(const uint8_t *in, size_t len, char *out) {
  static const char digits[] = "0123456789abcdef";
  size_t i;
  for (i = 0; i < len; i++) {
    out[i * 2] = digits[in[i] >> 4];
    out[i * 2 + 1] = digits[in[i] & 0x0fU];
  }
  out[len * 2] = '\0';
}

/* Store format, one account per line: <name> <pubkey hex> <boot_id hex>
 * <counter>. Missing file means no accounts yet. */
static void load_store(const char *path) {
  char line[512];
  FILE *fp = fopen(path, "r");
  if (!fp) {
    return;
  }
  while (account_count < MAX_ACCOUNTS && fgets(line, sizeof(line), fp)) {
    char *save = NULL;
    char *name = strtok_r(line, " \n", &save);
    char *pub = strtok_r(NULL, " \n", &save);
    char *boot = strtok_r(NULL, " \n", &save);
    char *counter = strtok_r(NULL, " \n", &save);
    struct enrolled *e = &accounts[account_count];
    char *end = NULL;
    if (!name || !pub || !boot || !counter || strlen(name) > MAX_NAME) {
      continue;
    }
    memset(e, 0, sizeof(*e));
    (void)snprintf(e->name, sizeof(e->name), "%s", name);
    errno = 0;
    e->prev.counter = strtoull(counter, &end, 10);
    if (hex_to_bytes(pub, e->pubkey, sizeof(e->pubkey)) != 0 ||
        hex_to_bytes(boot, e->prev.boot_id, sizeof(e->prev.boot_id)) != 0 ||
        errno != 0 || *end != '\0') {
      continue;
    }
    account_count++;
  }
  (void)fclose(fp);
}

static void save_store(const char *path) {
  char pub[QUARK_ATTEST_PUBKEY_SIZE * 2 + 1];
  char boot[QUARK_REPORT_BOOT_ID_SIZE * 2 + 1];
  size_t i;
  FILE *fp = fopen(path, "w");
  if (!fp) {
    perror("[SERVER] cannot write key store");
    return;
  }
  for (i = 0; i < account_count; i++) {
    bytes_to_hex(accounts[i].pubkey, sizeof(accounts[i].pubkey), pub);
    bytes_to_hex(accounts[i].prev.boot_id, sizeof(accounts[i].prev.boot_id),
                 boot);
    (void)fprintf(fp, "%s %s %s %llu\n", accounts[i].name, pub, boot,
                  (unsigned long long)accounts[i].prev.counter);
  }
  (void)fclose(fp);
}

static struct enrolled *find_account(const char *name) {
  size_t i;
  for (i = 0; i < account_count; i++) {
    if (strcmp(accounts[i].name, name) == 0) {
      return &accounts[i];
    }
  }
  return NULL;
}

static uint64_t now_ms(void) {
  struct timespec ts;
  (void)clock_gettime(CLOCK_MONOTONIC, &ts);
  return (uint64_t)ts.tv_sec * 1000U + (uint64_t)ts.tv_nsec / 1000000U;
}

struct options {
  int port;
  const char *server_id;
  const char *store;
  long ttl_ms;
  unsigned int policy;
  long rounds;
  long interval_sec;
};

static void serve_client(int fd, const struct options *opt,
                         const uint8_t server_id[QUARK_ATTEST_ID_SIZE],
                         uint64_t session_id) {
  uint8_t name_len = 0;
  char name[MAX_NAME + 1];
  long round;

  if (demo_read_full(fd, &name_len, 1) != 0 || name_len == 0 ||
      name_len > MAX_NAME ||
      demo_read_full(fd, (uint8_t *)name, name_len) != 0) {
    (void)fprintf(stderr, "[SERVER] bad hello, dropping client\n");
    return;
  }
  name[name_len] = '\0';
  printf("[SERVER] client says it is account '%s'\n", name);

  for (round = 1; round <= opt->rounds; round++) {
    uint8_t challenge[QUARK_CHALLENGE_SIZE];
    uint8_t response[QUARK_RESPONSE_SIZE];
    struct quark_attest_report report;
    struct enrolled *known = find_account(name);
    quark_verify_status status;
    uint64_t sent_at;
    uint64_t elapsed;
    uint8_t verdict;

    if (quark_server_new_challenge(server_id, session_id, challenge) != 0) {
      (void)fprintf(stderr, "[SERVER] no randomness, giving up\n");
      return;
    }
    sent_at = now_ms();
    if (demo_write_full(fd, challenge, sizeof(challenge)) != 0 ||
        demo_read_full(fd, response, sizeof(response)) != 0) {
      printf("[SERVER] round %ld: client went away\n", round);
      return;
    }
    elapsed = now_ms() - sent_at;

    if (elapsed > (uint64_t)opt->ttl_ms) {
      // The nonce expired: the answer is discarded unread.
      printf("[SERVER] round %ld: REJECT, answered after %llu ms (limit %ld)\n",
             round, (unsigned long long)elapsed, opt->ttl_ms);
      verdict = 0xFFU;
      (void)demo_write_full(fd, &verdict, 1);
      return;
    }

    status = quark_server_verify(challenge, response, sizeof(response),
                                 known ? known->pubkey : NULL,
                                 known ? &known->prev : NULL, opt->policy,
                                 &report);
    // memset of the challenge would go here in a real server: each nonce is
    // only ever checked once, and this loop never looks at it again.
    if (status == QUARK_VERIFY_OK) {
      if (!known && account_count < MAX_ACCOUNTS) {
        known = &accounts[account_count++];
        memset(known, 0, sizeof(*known));
        (void)snprintf(known->name, sizeof(known->name), "%s", name);
        memcpy(known->pubkey, report.pubkey, sizeof(known->pubkey));
        printf("[SERVER] first time we see '%s': key enrolled (TOFU)\n",
               name);
      }
      if (known) {
        memcpy(known->prev.boot_id, report.boot_id,
               sizeof(known->prev.boot_id));
        known->prev.counter = report.counter;
        save_store(opt->store);
      }
      printf("[SERVER] round %ld: ACCEPT pid=%u flags=0x%02x module=%s "
             "(%llu ms)\n",
             round, report.game_pid, report.flags, report.module_version,
             (unsigned long long)elapsed);
    } else {
      printf("[SERVER] round %ld: REJECT, %s\n", round,
             quark_verify_status_str(status));
    }
    verdict = (uint8_t)status;
    if (demo_write_full(fd, &verdict, 1) != 0 || status != QUARK_VERIFY_OK) {
      return;
    }
    if (round < opt->rounds) {
      (void)sleep((unsigned int)opt->interval_sec);
    }
  }
}

int main(int argc, char *argv[]) {
  struct options opt = {8453, "quark-attest-demo", "attest-keys.txt", 3000,
                        0, 3, 2};
  uint8_t server_id[QUARK_ATTEST_ID_SIZE];
  struct sockaddr_in addr;
  uint64_t session_id = 0;
  int listen_fd;
  int one = 1;
  int i;
  long value = 0;

  // Line-buffered so the log reads in order even when piped to a file.
  (void)setvbuf(stdout, NULL, _IOLBF, 0);

  for (i = 1; i < argc; i++) {
    const char *a = argv[i];
    const char *next = (i + 1 < argc) ? argv[i + 1] : NULL;
    if (strcmp(a, "--require-bpf-lsm") == 0) {
      opt.policy |= QUARK_POLICY_REQUIRE_BPF_LSM;
    } else if (next && strcmp(a, "--port") == 0 &&
               parse_long(next, 1, 65535, &value) == 0) {
      opt.port = (int)value;
      i++;
    } else if (next && strcmp(a, "--server-id") == 0) {
      opt.server_id = next;
      i++;
    } else if (next && strcmp(a, "--store") == 0) {
      opt.store = next;
      i++;
    } else if (next && strcmp(a, "--ttl-ms") == 0 &&
               parse_long(next, 1, 600000, &value) == 0) {
      opt.ttl_ms = value;
      i++;
    } else if (next && strcmp(a, "--rounds") == 0 &&
               parse_long(next, 1, 1000, &value) == 0) {
      opt.rounds = value;
      i++;
    } else if (next && strcmp(a, "--interval-sec") == 0 &&
               parse_long(next, 0, 3600, &value) == 0) {
      opt.interval_sec = value;
      i++;
    } else if (next && strcmp(a, "--policy") == 0 &&
               (strcmp(next, "lab") == 0 || strcmp(next, "prod") == 0)) {
      if (strcmp(next, "lab") == 0) {
        opt.policy |= QUARK_POLICY_ALLOW_TESTING_BUILD;
      }
      i++;
    } else {
      (void)fprintf(stderr,
                    "usage: %s [--port N] [--server-id NAME] [--store FILE] "
                    "[--ttl-ms N] [--policy lab|prod] [--require-bpf-lsm] "
                    "[--rounds N] [--interval-sec N]\n",
                    argv[0]);
      return 2;
    }
  }

  if (quark_server_id_from_name(opt.server_id, server_id) != 0) {
    return 1;
  }
  load_store(opt.store);
  printf("[SERVER] server id '%s', %zu enrolled account(s), policy: %s%s\n",
         opt.server_id, account_count,
         (opt.policy & QUARK_POLICY_ALLOW_TESTING_BUILD) ? "lab" : "prod",
         (opt.policy & QUARK_POLICY_REQUIRE_BPF_LSM) ? " + BPF-LSM" : "");

  listen_fd = socket(AF_INET, SOCK_STREAM, 0);
  if (listen_fd < 0) {
    perror("socket");
    return 1;
  }
  (void)setsockopt(listen_fd, SOL_SOCKET, SO_REUSEADDR, &one, sizeof(one));
  memset(&addr, 0, sizeof(addr));
  addr.sin_family = AF_INET;
  addr.sin_addr.s_addr = htonl(INADDR_ANY);
  addr.sin_port = htons((uint16_t)opt.port);
  if (bind(listen_fd, (struct sockaddr *)&addr, sizeof(addr)) != 0 ||
      listen(listen_fd, 4) != 0) {
    perror("bind/listen");
    (void)close(listen_fd);
    return 1;
  }
  printf("[SERVER] listening on port %d\n", opt.port);

  for (;;) {
    int fd = accept(listen_fd, NULL, NULL);
    if (fd < 0) {
      if (errno == EINTR) {
        continue;
      }
      perror("accept");
      break;
    }
    serve_client(fd, &opt, server_id, ++session_id);
    (void)close(fd);
  }
  (void)close(listen_fd);
  return 0;
}
