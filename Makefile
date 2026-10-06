BUILD_DIR ?= build
CMAKE ?= cmake
CLANG_FORMAT ?= clang-format
CLANG_TIDY ?= clang-tidy
RUFF ?= ruff

.PHONY: all configure check format format-check lint image run debug hooks
all: check

configure:
	$(CMAKE) -S . -B $(BUILD_DIR)

check: configure
	$(CMAKE) --build $(BUILD_DIR) --target contract_checks

format:
	$(RUFF) format --config .ruff.toml scripts/*.py
	python3 scripts/check-format.py --write --formatter $(CLANG_FORMAT)

format-check:
	$(RUFF) format --check --config .ruff.toml scripts/*.py
	python3 scripts/check-format.py --formatter $(CLANG_FORMAT)

lint: check
	$(RUFF) check --config .ruff.toml scripts/*.py
	python3 scripts/check-lint.py --build-dir $(BUILD_DIR) --linter $(CLANG_TIDY)

image:
	sh scripts/build-image.sh

run:
	sh scripts/run-qemu.sh

debug:
	sh scripts/debug-qemu.sh

hooks:
	prek install
