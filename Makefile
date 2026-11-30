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
	$(CMAKE) --build $(BUILD_DIR) --target host_checks
	ctest --test-dir $(BUILD_DIR) --output-on-failure

kernel: configure
	$(CMAKE) --build $(BUILD_DIR) --target kernel_normal
	python3 scripts/check-elf.py $(BUILD_DIR)/kernel-normal.elf

smoke: configure
	$(CMAKE) --build $(BUILD_DIR) --target kernel_normal kernel_bad_magic kernel_bad_map kernel_exception kernel_protection kernel_nmi kernel_page_fault kernel_context kernel_cooperative kernel_preemptive kernel_user_mode kernel_observe kernel_threads kernel_syscalls kernel_shell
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

.PHONY: bootloader-custom image-custom run-custom

bootloader-custom:
	@echo "[+] Construyendo bootloader propio..."
	cd boot/custom && sh build.sh

image-custom: kernel bootloader-custom
	@echo "[+] Empaquetando SO con bootloader propio..."
	python3 scripts/prepare_image.py \
		--bootloader custom \
		--efi-binary boot/custom/BOOTX64.EFI \
		--kernel $(BUILD_DIR)/kernel-normal.elf \
		--output $(BUILD_DIR)/minios-custom.img

run-custom: image-custom
	@echo "[+] Ejecutando QEMU (Ruta Custom)..."
	qemu-system-x86_64 \
		-bios /usr/share/ovmf/OVMF.fd \
		-drive format=raw,file=$(BUILD_DIR)/minios-custom.img \
		-serial stdio \
		-m 512M
