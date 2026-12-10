BUILD_DIR ?= build
CMAKE ?= cmake
CLANG_FORMAT ?= clang-format
CLANG_TIDY ?= clang-tidy
RUFF ?= ruff
BOOT_CC ?= clang
BOOT_LLD ?= ld.lld

.PHONY: all configure check test kernel smoke smoke-limine format format-check lint image run debug hooks image-limine run-limine shell run-shell run-shell-limine bootloader-custom image-custom run-custom
all: check kernel

configure:
	$(CMAKE) -S . -B $(BUILD_DIR)

check: configure
	$(CMAKE) --build $(BUILD_DIR) --target host_checks
	ctest --test-dir $(BUILD_DIR) --output-on-failure

kernel: configure
	$(CMAKE) --build $(BUILD_DIR) --target kernel_normal
	python3 scripts/check-elf.py $(BUILD_DIR)/kernel-normal.elf

smoke: configure bootloader-custom
	$(CMAKE) --build $(BUILD_DIR) --target kernel_normal kernel_protection kernel_nmi kernel_page_fault kernel_context kernel_cooperative kernel_preemptive kernel_user_mode kernel_observe kernel_threads kernel_syscalls kernel_shell kernel_sync kernel_deadlock kernel_compare
	python3 scripts/smoke-qemu.py --build-dir $(BUILD_DIR) --loader custom

smoke-limine: configure
	$(CMAKE) --build $(BUILD_DIR) --target kernel_normal kernel_bad_magic kernel_bad_map kernel_exception kernel_protection kernel_nmi kernel_page_fault kernel_context kernel_cooperative kernel_preemptive kernel_user_mode kernel_observe kernel_threads kernel_syscalls kernel_shell kernel_sync kernel_deadlock kernel_compare
	python3 scripts/smoke-qemu.py --build-dir $(BUILD_DIR) --loader limine

test: check kernel smoke

format:
	$(RUFF) format --config .ruff.toml scripts/*.py boot/custom/*.py
	python3 scripts/check-format.py --write --formatter $(CLANG_FORMAT)

format-check:
	$(RUFF) format --check --config .ruff.toml scripts/*.py boot/custom/*.py
	python3 scripts/check-format.py --formatter $(CLANG_FORMAT)

lint: check
	$(RUFF) check --config .ruff.toml scripts/*.py boot/custom/*.py
	python3 scripts/check-lint.py --build-dir $(BUILD_DIR) --linter $(CLANG_TIDY)

image: image-custom

run: run-custom

debug: image-custom
	python3 boot/custom/run.py --build-dir $(BUILD_DIR) --debug

image-limine: kernel
	sh scripts/build-image.sh --build-dir $(BUILD_DIR)

run-limine: kernel
	sh scripts/run-qemu.sh --build-dir $(BUILD_DIR)

hooks:
	prek install

shell: configure
	$(CMAKE) --build $(BUILD_DIR) --target kernel_shell

run-shell: shell bootloader-custom
	python3 boot/custom/run.py --build-dir $(BUILD_DIR) --mode shell

run-shell-limine: shell
	python3 scripts/qemu.py --build-dir $(BUILD_DIR) --mode shell

bootloader-custom:
	CC=$(BOOT_CC) LLD=$(BOOT_LLD) sh boot/custom/build.sh --build-dir $(BUILD_DIR)/custom

image-custom: kernel bootloader-custom
	python3 boot/custom/run.py --build-dir $(BUILD_DIR) --prepare-only

run-custom: image-custom
	python3 boot/custom/run.py --build-dir $(BUILD_DIR)
