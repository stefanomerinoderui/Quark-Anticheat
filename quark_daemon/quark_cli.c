#include <errno.h>
#include <limits.h>
#include <linux/netlink.h>
#include <openssl/err.h>
#include <openssl/evp.h>
#include <openssl/pem.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>

#include "quark_attest.h"
#include "quark_attest_sign.h"

#define NETLINK_QUARK 31

// Private half of tooling/keys/generate-testing-key.sh's testing keypair. Never
// committed (see .gitignore); must be installed here, root-only-readable, on
// whichever box actually runs quark_cli. Matches kernel/quark_pubkey.h.
// Overridable at build time (`make QUARK_SIGNING_KEY_PATH=...`): distro packages
// use a per-machine key under /etc instead (see packaging/dkms/).
#ifndef QUARK_SIGNING_KEY_PATH
#define QUARK_SIGNING_KEY_PATH "/opt/quark-anticheat/keys/quark_signing_key.pem"
#endif

#define QUARK_MAX_SIG_LEN 72

// Mirrors kernel/quark_kernel.c's struct quark_netlink_request. Every protect/
// unprotect command is signed (ECDSA P-256 over SHA-256 of {command, pid,
// nonce}) and nonce-stamped, so the kernel module only ever honors a command
// actually produced by whoever holds the private key -- not just anything that
// can open a netlink socket to this protocol.
struct quark_netlink_request {
  int32_t pid;
  uint64_t nonce;
  uint16_t sig_len;
  uint8_t sig[QUARK_MAX_SIG_LEN];
};

// Mirrors kernel/quark_kernel.c's struct quark_protect_response.
struct quark_protect_response {
  uint8_t ok;
  uint8_t is_testing_build;
  uint8_t reserved[2];
  char version[16];
};

// The kernel replies over the same Netlink socket for command 1 (protect).
// This is a local round trip to a just-loaded module, so a short timeout is
// plenty; if it fires, quark_daemon (our only caller) must not hang waiting
// on us -- it services one client connection at a time.
#define QUARK_CLI_RECV_TIMEOUT_SEC 3

// Loads the machine's private signing key. Returns NULL (after printing why)
// if it is missing or unreadable.
static EVP_PKEY *quark_load_signing_key(void) {
  FILE *fp = fopen(QUARK_SIGNING_KEY_PATH, "r");
  EVP_PKEY *pkey;

  if (!fp) {
    perror("[QUARK-CLI] Failed to open signing key (" QUARK_SIGNING_KEY_PATH
           ")");
    return NULL;
  }
  pkey = PEM_read_PrivateKey(fp, NULL, NULL, NULL);
  (void)fclose(fp);
  if (!pkey) {
    (void)fprintf(stderr, "[QUARK-CLI] Failed to parse signing key: %s\n",
                  ERR_reason_error_string(ERR_get_error()));
  }
  return pkey;
}

// Builds the {command, pid, nonce} byte layout the kernel module hashes and
// verifies the signature over (kernel/quark_kernel.c's quark_nl_recv_msg) and
// signs it with pkey. Returns 0 on success, filling req->sig/sig_len; -1 on
// any OpenSSL failure.
static int quark_sign_request(EVP_PKEY *pkey, uint8_t command, int32_t pid,
                              uint64_t nonce,
                              struct quark_netlink_request *req) {
  uint8_t signed_buf[1 + sizeof(int32_t) + sizeof(uint64_t)];
  EVP_MD_CTX *mdctx;
  size_t sig_len;
  int ret = -1;

  signed_buf[0] = command;
  memcpy(&signed_buf[1], &pid, sizeof(pid));
  memcpy(&signed_buf[1 + sizeof(pid)], &nonce, sizeof(nonce));

  mdctx = EVP_MD_CTX_new();
  if (!mdctx) {
    return -1;
  }

  sig_len = sizeof(req->sig);
  if (EVP_DigestSignInit(mdctx, NULL, EVP_sha256(), NULL, pkey) == 1 &&
      EVP_DigestSign(mdctx, req->sig, &sig_len, signed_buf,
                     sizeof(signed_buf)) == 1) {
    req->sig_len = (uint16_t)sig_len;
    ret = 0;
  } else {
    (void)fprintf(stderr, "[QUARK-CLI] Signing failed: %s\n",
                  ERR_reason_error_string(ERR_get_error()));
  }

  EVP_MD_CTX_free(mdctx);
  return ret;
}

// Parses a base-10 int from `text`, rejecting empty input, trailing junk and
// out-of-range values (unlike atoi, which silently returns 0 on bad input).
// Returns 0 on success and stores the result in *out, -1 otherwise.
static int parse_int(const char *text, int *out) {
  char *end = NULL;
  errno = 0;
  long value = strtol(text, &end, 10);
  if (errno != 0 || end == text || *end != '\0' || value < INT_MIN ||
      value > INT_MAX) {
    return -1;
  }
  *out = (int)value;
  return 0;
}

// Parses exactly 2*len hex digits from text into out. Returns 0 on success.
static int parse_hex(const char *text, uint8_t *out, size_t len) {
  size_t i;

  if (strlen(text) != len * 2) {
    return -1;
  }
  for (i = 0; i < len * 2; i++) {
    char c = text[i];
    int v;
    if (c >= '0' && c <= '9') {
      v = c - '0';
    } else if (c >= 'a' && c <= 'f') {
      v = c - 'a' + 10;
    } else if (c >= 'A' && c <= 'F') {
      v = c - 'A' + 10;
    } else {
      return -1;
    }
    if (i % 2 == 0) {
      out[i / 2] = (uint8_t)(v << 4);
    } else {
      out[i / 2] |= (uint8_t)v;
    }
  }
  return 0;
}

// Reads this boot's random id (/proc/sys/kernel/random/boot_id). A server
// uses it with the counter below to notice a key answering from two machines
// at once, or an old response replayed.
static int read_boot_id(uint8_t out[QUARK_REPORT_BOOT_ID_SIZE]) {
  char text[64];
  FILE *fp = fopen("/proc/sys/kernel/random/boot_id", "r");
  int ok;

  if (!fp) {
    perror("[QUARK-CLI] Failed to read boot_id");
    return -1;
  }
  ok = fgets(text, sizeof(text), fp) != NULL;
  (void)fclose(fp);
  if (!ok) {
    return -1;
  }
  text[strcspn(text, "\n")] = '\0';
  return quark_attest_parse_boot_id(text, out);
}

// Signs the attestation report for command 4 and prints it as one
// "QUARK_ATTEST:<hex>" line for quark_daemon to pass to the game.
static int print_attestation(EVP_PKEY *pkey,
                             const uint8_t challenge[QUARK_CHALLENGE_SIZE],
                             int32_t pid, int bpf_lsm_active,
                             const struct quark_protect_response *resp) {
  struct quark_attest_inputs in;
  struct timespec boot;
  uint8_t out[QUARK_RESPONSE_SIZE];
  size_t i;

  memset(&in, 0, sizeof(in));
  in.game_pid = (uint32_t)pid;
  if (resp->ok) {
    in.flags |= QUARK_ATTEST_FLAG_PID_PROTECTED;
  }
  if (resp->is_testing_build) {
    in.flags |= QUARK_ATTEST_FLAG_TESTING_BUILD;
  }
  if (bpf_lsm_active) {
    in.flags |= QUARK_ATTEST_FLAG_BPF_LSM;
  }
  memcpy(in.module_version, resp->version, sizeof(resp->version));
  in.module_version[QUARK_REPORT_VERSION_SIZE] = '\0';
  if (read_boot_id(in.boot_id) != 0 ||
      clock_gettime(CLOCK_BOOTTIME, &boot) != 0) {
    (void)fprintf(stderr, "[QUARK-CLI] Failed to read boot id or clock\n");
    return -1;
  }
  // Nanoseconds since boot: only ever grows until the next reboot, which
  // changes boot_id anyway.
  in.counter = (uint64_t)boot.tv_sec * 1000000000ULL + (uint64_t)boot.tv_nsec;

  if (quark_attest_sign(pkey, challenge, &in, out) != 0) {
    (void)fprintf(stderr, "[QUARK-CLI] Failed to sign attestation report\n");
    return -1;
  }
  printf("QUARK_ATTEST:");
  for (i = 0; i < sizeof(out); i++) {
    printf("%02x", out[i]);
  }
  printf("\n");
  return 0;
}

int main(int argc, char *argv[]) {
  if (argc < 3) {
    (void)fprintf(
        stderr,
        "Usage: %s <1=protect/2=unprotect/3=register-trusted-monitor> <pid>\n"
        "       %s 4 <pid> <bpf_lsm 0|1> <challenge hex>   (attestation)\n",
        argv[0], argv[0]);
    return 1;
  }

  int command = 0;
  int target_pid = 0;
  if (parse_int(argv[1], &command) != 0 ||
      parse_int(argv[2], &target_pid) != 0) {
    (void)fprintf(stderr,
                  "Invalid arguments: command and pid must be integers.\n");
    return 1;
  }

  if (command != 1 && command != 2 && command != 3 && command != 4) {
    (void)fprintf(stderr,
                  "Invalid command. Use 1 for protect, 2 for unprotect, 3 to "
                  "register a trusted monitor pid, 4 to attest.\n");
    return 1;
  }

  // Command 4 asks the kernel whether pid is protected, then signs that
  // answer, together with the game server's challenge, as an attestation
  // report (sdk/quark_attest.h).
  int bpf_lsm_active = 0;
  uint8_t challenge[QUARK_CHALLENGE_SIZE];
  if (command == 4) {
    if (argc != 5 || parse_int(argv[3], &bpf_lsm_active) != 0 ||
        (bpf_lsm_active != 0 && bpf_lsm_active != 1) ||
        parse_hex(argv[4], challenge, sizeof(challenge)) != 0 ||
        challenge[QUARK_CHALLENGE_OFF_VERSION] != QUARK_ATTEST_VERSION) {
      (void)fprintf(stderr, "Invalid attestation arguments: expected "
                            "<pid> <0|1> <%d hex digits, version %d>.\n",
                    QUARK_CHALLENGE_SIZE * 2, QUARK_ATTEST_VERSION);
      return 1;
    }
  }

  EVP_PKEY *pkey = quark_load_signing_key();
  if (!pkey) {
    return 1;
  }

  int sock_fd = socket(AF_NETLINK, SOCK_RAW, NETLINK_QUARK);
  if (sock_fd < 0) {
    perror("[QUARK-CLI] Error creating netlink socket");
    EVP_PKEY_free(pkey);
    return 1;
  }

  struct sockaddr_nl src_addr;
  memset(&src_addr, 0, sizeof(src_addr));
  src_addr.nl_family = AF_NETLINK;
  src_addr.nl_pid = getpid();

  if (bind(sock_fd, (struct sockaddr *)&src_addr, sizeof(src_addr)) < 0) {
    perror("[QUARK-CLI] Error binding netlink socket");
    close(sock_fd);
    EVP_PKEY_free(pkey);
    return 1;
  }

  if (command != 2) {
    struct timeval tv;
    tv.tv_sec = QUARK_CLI_RECV_TIMEOUT_SEC;
    tv.tv_usec = 0;
    if (setsockopt(sock_fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv)) < 0) {
      perror("[QUARK-CLI] Warning: failed to set recv timeout");
    }
  }

  struct sockaddr_nl dest_addr;
  memset(&dest_addr, 0, sizeof(dest_addr));
  dest_addr.nl_family = AF_NETLINK;
  dest_addr.nl_pid = 0; // Kernel

  struct timespec ts;
  clock_gettime(CLOCK_REALTIME, &ts);
  uint64_t nonce = (uint64_t)ts.tv_sec * 1000000000ULL + (uint64_t)ts.tv_nsec;

  struct quark_netlink_request req;
  memset(&req, 0, sizeof(req));
  req.pid = target_pid;
  req.nonce = nonce;

  if (quark_sign_request(pkey, (uint8_t)command, target_pid, nonce, &req) !=
      0) {
    (void)fprintf(
        stderr,
        "[QUARK-CLI] Failed to sign request; refusing to send it unsigned.\n");
    close(sock_fd);
    EVP_PKEY_free(pkey);
    return 1;
  }

  // Allocate space for netlink message header + signed request payload
  struct nlmsghdr *nlh = (struct nlmsghdr *)malloc(NLMSG_SPACE(sizeof(req)));
  if (!nlh) {
    (void)fprintf(stderr, "[QUARK-CLI] Out of memory\n");
    close(sock_fd);
    EVP_PKEY_free(pkey);
    return 1;
  }
  memset(nlh, 0, NLMSG_SPACE(sizeof(req)));
  nlh->nlmsg_len = NLMSG_LENGTH(sizeof(req));
  nlh->nlmsg_pid = getpid();
  nlh->nlmsg_flags = 0;
  nlh->nlmsg_type = command;

  memcpy(NLMSG_DATA(nlh), &req, sizeof(req));

  printf("[QUARK-CLI] Sending signed command %d for PID %d to kernel...\n",
         command, target_pid);

  if (sendto(sock_fd, nlh, nlh->nlmsg_len, 0, (struct sockaddr *)&dest_addr,
             sizeof(dest_addr)) < 0) {
    perror("[QUARK-CLI] Error sending netlink message. Is the kernel module "
           "'quark_kernel' loaded?");
    free(nlh);
    close(sock_fd);
    EVP_PKEY_free(pkey);
    return 1;
  }

  printf("[QUARK-CLI] Command sent successfully.\n");
  free(nlh);

  if (command == 2) {
    // Unprotect stays fire-and-forget: nothing waits on it.
    close(sock_fd);
    EVP_PKEY_free(pkey);
    return 0;
  }

  // Protect, register-trusted-monitor and attest: wait for the kernel's
  // ok/testing-build/version reply (for attest, ok means "pid is protected"). Printed as parseable "KEY:VALUE" lines so
  // quark_daemon can scrape them out of our already-captured stdout without a
  // separate IPC channel.
  uint8_t resp_buf[NLMSG_SPACE(sizeof(struct quark_protect_response))];
  ssize_t n = recv(sock_fd, resp_buf, sizeof(resp_buf), 0);
  close(sock_fd);

  if (n < 0) {
    perror("[QUARK-CLI] Error waiting for kernel response (timed out or module "
           "not loaded?)");
    EVP_PKEY_free(pkey);
    return 1;
  }

  struct nlmsghdr *resp_nlh = (struct nlmsghdr *)resp_buf;
  if (n < (ssize_t)NLMSG_SPACE(sizeof(struct quark_protect_response)) ||
      resp_nlh->nlmsg_len <
          NLMSG_LENGTH(sizeof(struct quark_protect_response))) {
    (void)fprintf(stderr, "[QUARK-CLI] Malformed response from kernel\n");
    EVP_PKEY_free(pkey);
    return 1;
  }

  struct quark_protect_response resp;
  memcpy(&resp, NLMSG_DATA(resp_nlh), sizeof(resp));
  resp.version[sizeof(resp.version) - 1] = '\0';

  printf("QUARK_OK:%d\n", resp.ok);
  printf("QUARK_VERSION:%s\n", resp.version);
  printf("QUARK_TESTING_BUILD:%d\n", resp.is_testing_build);

  if (command == 4) {
    // An unprotected pid still gets a signed report: refusing would let the
    // client hide the answer, while a signed "not protected" lets the game
    // server decide. Exit 0 means "report produced", not "protected".
    int ret = print_attestation(pkey, challenge, target_pid, bpf_lsm_active,
                                &resp) == 0
                  ? 0
                  : 1;
    EVP_PKEY_free(pkey);
    return ret;
  }

  EVP_PKEY_free(pkey);
  return resp.ok ? 0 : 1;
}
