CC = gcc
# `?=`/`+=` so distro build systems (makepkg) can inject their own optimisation
# and hardening flags through the environment; the warning flags are always kept.
CFLAGS ?= -O2
CFLAGS += -Wall -Wextra
LDFLAGS ?=
# Extra cargo flags, e.g. `--frozen` for reproducible package builds.
CARGO_FLAGS ?=

# Paths
SDK_DIR = sdk
GAME_DIR = game_target
CHEAT_DIR = cheat
DAEMON_DIR = quark_daemon
BPF_VMLINUX = $(DAEMON_DIR)/src/bpf/vmlinux.h

# The daemon's Cargo.toml is the single source of truth for the project version.
VERSION := $(shell sed -n 's/^version = "\(.*\)"/\1/p' $(DAEMON_DIR)/Cargo.toml)
SDK_SONAME = libquark_sdk.so.$(firstword $(subst ., ,$(VERSION)))
SDK_LIB = $(SDK_DIR)/libquark_sdk.so.$(VERSION)

# Optional override of where quark_cli looks for its signing key (defaults to
# the dev rig's /opt path, see quark_daemon/quark_cli.c). Packages set it.
ifdef QUARK_SIGNING_KEY_PATH
QUARK_CLI_DEFS = -DQUARK_SIGNING_KEY_PATH='"$(QUARK_SIGNING_KEY_PATH)"'
endif


.PHONY: all daemon sdk vmlinux game cheat kernel kernel-testing clean lint compile_commands.json kernel/compile_flags.txt test-attest attest-demo

all: daemon sdk game cheat

daemon: $(DAEMON_DIR)/quark_cli $(BPF_VMLINUX)
	@echo "=== Compiling Quark Daemon (Rust) ==="
	cargo build --release $(CARGO_FLAGS) --manifest-path $(DAEMON_DIR)/Cargo.toml

# Shared library for games linking the SDK dynamically (the mock game below
# still compiles quark_sdk.c in statically).
sdk: $(SDK_LIB)

$(SDK_LIB): $(SDK_DIR)/quark_sdk.c $(SDK_DIR)/quark_sdk.h
	@echo "=== Compiling SDK shared library (C) ==="
	$(CC) $(CFLAGS) -fPIC -shared $(LDFLAGS) -Wl,-soname,$(SDK_SONAME) $(SDK_DIR)/quark_sdk.c -o $@ -pthread

# Kernel type definitions for the daemon's BPF-LSM/telemetry programs
# (quark_daemon/src/bpf/quark.bpf.c), dumped from the build host's BTF. CO-RE
# relocations let the resulting object load on other kernels too, so this only
# needs regenerating if the BPF code starts using types this kernel lacks.
# Not committed (.gitignore): ~160k lines and host-specific.
vmlinux: $(BPF_VMLINUX)

$(BPF_VMLINUX):
	@echo "=== Generating vmlinux.h from /sys/kernel/btf/vmlinux ==="
	bpftool btf dump file /sys/kernel/btf/vmlinux format c > $@

# quark_cli signs every protect/unprotect request with the testing private key
# (tooling/keys/generate-testing-key.sh) -- needs OpenSSL's libcrypto.
$(DAEMON_DIR)/quark_cli: $(DAEMON_DIR)/quark_cli.c $(SDK_DIR)/quark_attest_sign.c $(SDK_DIR)/quark_attest_sign.h $(SDK_DIR)/quark_attest.h
	@echo "=== Compiling Quark Netlink CLI Client (C) ==="
	$(CC) $(CFLAGS) $(QUARK_CLI_DEFS) -I$(SDK_DIR) $(LDFLAGS) $(DAEMON_DIR)/quark_cli.c $(SDK_DIR)/quark_attest_sign.c -o $(DAEMON_DIR)/quark_cli -lcrypto

game: $(GAME_DIR)/game.c $(SDK_DIR)/quark_sdk.c
	@echo "=== Compiling Game & SDK (C) ==="
	$(CC) $(CFLAGS) -I$(SDK_DIR) $(LDFLAGS) $(GAME_DIR)/game.c $(SDK_DIR)/quark_sdk.c -o $(GAME_DIR)/game

cheat: $(CHEAT_DIR)/cheat.c
	@echo "=== Compiling Cheat (C) ==="
	$(CC) $(CFLAGS) $(LDFLAGS) $(CHEAT_DIR)/cheat.c -o $(CHEAT_DIR)/cheat

kernel/compile_flags.txt:
	@echo "=== Generating kernel/compile_flags.txt dynamically for kernel $(shell uname -r) ==="
	@mkdir -p kernel
	@echo "-D__KERNEL__" > kernel/compile_flags.txt
	@echo "-DMODULE" >> kernel/compile_flags.txt
	@echo "-DCC_USING_FENTRY" >> kernel/compile_flags.txt
	@echo "-std=gnu11" >> kernel/compile_flags.txt
	@echo "-mfentry" >> kernel/compile_flags.txt
	@echo "-pg" >> kernel/compile_flags.txt
	@echo "-I/lib/modules/$(shell uname -r)/build/include" >> kernel/compile_flags.txt
	@echo "-I/lib/modules/$(shell uname -r)/build/arch/x86/include" >> kernel/compile_flags.txt
	@echo "-I/lib/modules/$(shell uname -r)/build/arch/x86/include/generated" >> kernel/compile_flags.txt
	@echo "-I/lib/modules/$(shell uname -r)/build/include/uapi" >> kernel/compile_flags.txt
	@echo "-I/lib/modules/$(shell uname -r)/build/arch/x86/include/uapi" >> kernel/compile_flags.txt
	@echo "-I/lib/modules/$(shell uname -r)/build/arch/x86/include/generated/uapi" >> kernel/compile_flags.txt
	@echo "-I/lib/modules/$(shell uname -r)/build/include/generated/uapi" >> kernel/compile_flags.txt
	@echo "-include" >> kernel/compile_flags.txt
	@echo "/lib/modules/$(shell uname -r)/build/include/linux/kconfig.h" >> kernel/compile_flags.txt
	@echo "-include" >> kernel/compile_flags.txt
	@echo "/lib/modules/$(shell uname -r)/build/include/linux/compiler_types.h" >> kernel/compile_flags.txt

compile_commands.json:
	@echo "=== Generating compile_commands.json for Kernel Module ==="
	$(MAKE) -C kernel
	python3 /lib/modules/$(shell uname -r)/build/scripts/clang-tools/gen_compile_commands.py -d kernel
	python3 -c "import json; f=open('compile_commands.json','r'); cmds=json.load(f); f.close(); [cmd.update({'command': ' '.join([arg for arg in cmd['command'].split() if not any(x in arg for x in ['-fdiagnostics-show-context', '-fmin-function-alignment', '-fno-allow-store-data-races', '-fzero-init-padding-bits', '-mindirect-branch', '-mpreferred-stack-boundary', '-mrecord-mcount'])])}) for cmd in cmds]; f=open('compile_commands.json','w'); json.dump(cmds, f, indent=2); f.close()"

lint: compile_commands.json
	@echo "=== Linting Userspace C Codebases ==="
	clang-tidy $(SDK_DIR)/quark_sdk.c -- -I$(SDK_DIR)
	clang-tidy $(GAME_DIR)/game.c -- -I$(SDK_DIR)
	clang-tidy $(CHEAT_DIR)/cheat.c --
	clang-tidy $(DAEMON_DIR)/quark_cli.c -- -I$(SDK_DIR)
	clang-tidy $(SDK_DIR)/quark_attest_sign.c -- -I$(SDK_DIR)
	clang-tidy $(SDK_DIR)/quark_server.c -- -I$(SDK_DIR)
	clang-tidy tests/attest/test_attest.c -- -I$(SDK_DIR)
	clang-tidy $(ATTEST_DEMO_DIR)/quark_attest_server.c -- -I$(SDK_DIR)
	clang-tidy $(ATTEST_DEMO_DIR)/quark_attest_client.c -- -I$(SDK_DIR)
	@echo "=== Linting Kernel Module ==="
	clang-tidy kernel/quark_kernel.c

# Expected SHA-256 of the real quark_cli binary, embedded in the kernel module so it
# can tell "root process running the genuine quark_cli" apart from "some other root
# process" (kernel/quark_kernel.c's quark_check_sender). Regenerated on every build
# from whatever quark_cli was actually just compiled -- not committed (.gitignore).
kernel/quark_cli_hash.h: $(DAEMON_DIR)/quark_cli
	@echo "=== Generating expected quark_cli hash for kernel module ==="
	@printf '/* Auto-generated by the top-level Makefile -- DO NOT hand-edit. */\n#ifndef QUARK_CLI_HASH_H\n#define QUARK_CLI_HASH_H\nstatic const unsigned char quark_cli_expected_sha256[32] = {%s};\n#endif\n' \
	  "$$(sha256sum $(DAEMON_DIR)/quark_cli | cut -d' ' -f1 | sed 's/../0x&,/g')" \
	  > kernel/quark_cli_hash.h

# Release kernel module: refuses to protect anything inside a VM, no bypass compiled in.
kernel: kernel/quark_cli_hash.h
	@echo "=== Compiling Quark Kernel Module (release) ==="
	make -C kernel

# Testing kernel module: VM check is bypassed, since this project's own VM test rig is
# itself a hypervisor guest. Never intended for a real release.
kernel-testing: kernel/quark_cli_hash.h
	@echo "=== Compiling Quark Kernel Module (testing, VM check bypassed) ==="
	make -C kernel testing

# Attestation challenge (sdk/quark_attest.h): signer + server verifier unit
# tests. Need only libcrypto -- no kernel module, daemon or root.
ATTEST_TEST = tests/attest/test_attest
test-attest: $(ATTEST_TEST)
	./$(ATTEST_TEST)

$(ATTEST_TEST): tests/attest/test_attest.c $(SDK_DIR)/quark_attest_sign.c $(SDK_DIR)/quark_server.c $(SDK_DIR)/quark_attest.h $(SDK_DIR)/quark_attest_sign.h $(SDK_DIR)/quark_server.h
	$(CC) $(CFLAGS) -I$(SDK_DIR) $(LDFLAGS) tests/attest/test_attest.c $(SDK_DIR)/quark_attest_sign.c $(SDK_DIR)/quark_server.c -o $@ -lcrypto

# Demo game server/client for the attestation challenge (tooling/attest-demo/).
ATTEST_DEMO_DIR = tooling/attest-demo
attest-demo: $(ATTEST_DEMO_DIR)/quark_attest_server $(ATTEST_DEMO_DIR)/quark_attest_client

$(ATTEST_DEMO_DIR)/quark_attest_server: $(ATTEST_DEMO_DIR)/quark_attest_server.c $(ATTEST_DEMO_DIR)/demo_net.h $(SDK_DIR)/quark_server.c $(SDK_DIR)/quark_server.h $(SDK_DIR)/quark_attest.h
	$(CC) $(CFLAGS) -I$(SDK_DIR) $(LDFLAGS) $(ATTEST_DEMO_DIR)/quark_attest_server.c $(SDK_DIR)/quark_server.c -o $@ -lcrypto

$(ATTEST_DEMO_DIR)/quark_attest_client: $(ATTEST_DEMO_DIR)/quark_attest_client.c $(ATTEST_DEMO_DIR)/demo_net.h $(SDK_DIR)/quark_sdk.c $(SDK_DIR)/quark_sdk.h $(SDK_DIR)/quark_attest_sign.c $(SDK_DIR)/quark_attest.h
	$(CC) $(CFLAGS) -I$(SDK_DIR) $(LDFLAGS) $(ATTEST_DEMO_DIR)/quark_attest_client.c $(SDK_DIR)/quark_sdk.c $(SDK_DIR)/quark_attest_sign.c -o $@ -lcrypto -pthread

clean:
	@echo "=== Cleaning Build Artifacts ==="
	cargo clean --manifest-path $(DAEMON_DIR)/Cargo.toml
	rm -f $(DAEMON_DIR)/quark_cli
	rm -f $(GAME_DIR)/game
	rm -f $(CHEAT_DIR)/cheat
	rm -f $(SDK_DIR)/libquark_sdk.so*
	rm -f $(ATTEST_TEST) $(ATTEST_DEMO_DIR)/quark_attest_server $(ATTEST_DEMO_DIR)/quark_attest_client
	rm -f kernel/quark_cli_hash.h
	rm -f $(BPF_VMLINUX)
	-rm -f /run/quark/quark.sock
	rm -f compile_commands.json
	rm -f kernel/compile_flags.txt
	$(MAKE) -C kernel clean

