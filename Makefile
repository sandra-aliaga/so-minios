BUILD_DIR ?= build
CMAKE ?= cmake
CLANG_FORMAT ?= clang-format
CLANG_TIDY ?= clang-tidy
RUFF ?= ruff

.PHONY: all configure check test kernel smoke format format-check lint image run debug hooks
all: check kernel

configure:
	$(CMAKE) -S . -B $(BUILD_DIR)

check: configure
	$(CMAKE) --build $(BUILD_DIR) --target contract_checks boot_validation_tests physical_tests paging_tests
	ctest --test-dir $(BUILD_DIR) --output-on-failure

kernel: configure
	$(CMAKE) --build $(BUILD_DIR) --target kernel_normal
	python3 scripts/check-elf.py $(BUILD_DIR)/kernel-normal.elf

smoke: configure
	$(CMAKE) --build $(BUILD_DIR) --target kernel_normal kernel_bad_magic kernel_bad_map kernel_exception kernel_protection kernel_nmi kernel_page_fault
	python3 scripts/smoke-qemu.py --build-dir $(BUILD_DIR)

test: check kernel smoke

format:
	$(RUFF) format --config .ruff.toml scripts/*.py
	python3 scripts/check-format.py --write --formatter $(CLANG_FORMAT)

format-check:
	$(RUFF) format --check --config .ruff.toml scripts/*.py
	python3 scripts/check-format.py --formatter $(CLANG_FORMAT)

lint: check
	$(RUFF) check --config .ruff.toml scripts/*.py
	python3 scripts/check-lint.py --build-dir $(BUILD_DIR) --linter $(CLANG_TIDY)

image: kernel
	sh scripts/build-image.sh --build-dir $(BUILD_DIR)

run: kernel
	sh scripts/run-qemu.sh --build-dir $(BUILD_DIR)

debug: kernel
	sh scripts/debug-qemu.sh --build-dir $(BUILD_DIR)

hooks:
	prek install
