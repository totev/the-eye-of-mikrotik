# Device (ESP32-C6, ESP-IDF v6.1.1) + desktop simulator.
# Requires SDL2 for the sim (macOS: brew install sdl2).
# IDF is installed via EIM; override the version or paths if yours differ:
#   make IDF_VERSION=v6.0 build
#   make IDF_ACTIVATE=... IDF_PYTHON=... IDF_PATH=... build

.DEFAULT_GOAL := build

# Firmware target (ESP32-C6, RISC-V). lint.sh defaults to this too.
# Export it so every idf.py invocation inherits it: without the
# export, a plain `make build` on a fresh tree lets idf.py fall back
# to its esp32 default. `?=` keeps an explicit environment or
# command-line override (e.g. `make IDF_TARGET=esp32 build`).
IDF_TARGET ?= esp32c6
export IDF_TARGET
IDF_VERSION ?= v6.1.1
IDF_ACTIVATE ?= $(HOME)/.espressif/tools/activate_idf_$(IDF_VERSION).sh
IDF_PYTHON ?= $(HOME)/.espressif/tools/python/$(IDF_VERSION)/venv/bin/python
IDF_PATH ?= $(HOME)/.espressif/$(IDF_VERSION)/esp-idf
# Cache compiler output across clean builds (requires ccache on PATH).
IDF_CCACHE_ENABLE ?= 1
export IDF_CCACHE_ENABLE
# First USB serial port, or set explicitly: make flash PORT=/dev/cu.usbmodem12345
PORT ?= $(shell ls -d /dev/cu.usbmodem* /dev/cu.wchusbserial* /dev/cu.SLAB* 2>/dev/null | head -n 1)
# The EIM activation script defines idf.py as a shell alias, which Make
# cannot use, so invoke the tool through its Python directly.
IDF := . $(IDF_ACTIVATE) >/dev/null 2>&1 && $(IDF_PYTHON) $(IDF_PATH)/tools/idf.py

SIM_BUILD_DIR := sim/build
SIM_BIN := $(SIM_BUILD_DIR)/router_dash_sim
JOBS := $(shell nproc 2>/dev/null || sysctl -n hw.ncpu 2>/dev/null || echo 4)

.PHONY: build flash monitor flash-monitor menuconfig clean test format lint sim sim-run sim-shot sim-clean help backup-sdkconfig

# Never delete sdkconfig to fix Kconfig: it is the only copy of Wi-Fi /
# MikroTik credentials (gitignored). Fix values in place, and back up
# before any regeneration. Restore with: cp sdkconfig.bak-<timestamp> sdkconfig
backup-sdkconfig:
	@if [ -f sdkconfig ]; then cp sdkconfig "sdkconfig.bak-$(shell date +%Y%m%d-%H%M%S)" && echo "Backed up sdkconfig"; else echo "No sdkconfig yet"; fi

# Reconfigure unconditionally on every build: main/CMakeLists.txt
# copies the CA PEM at configure time, so a plain incremental build
# would keep the previously embedded CA (or an empty placeholder)
# after the CA path, contents, or presence change. `reconfigure`
# preserves the existing sdkconfig; `set-target` runs only when no
# sdkconfig exists yet, so an existing configuration is never reset.
build:
	@if [ ! -f sdkconfig ]; then $(IDF) set-target $(IDF_TARGET); fi
	$(IDF) reconfigure
	$(IDF) build

flash: build
	@test -n "$(PORT)" || { echo "No serial port found. Plug in the board or run: make flash PORT=/dev/cu.usbmodemXXXX"; exit 1; }
	python3 scripts/preflight_flash.py
	$(IDF) -p $(PORT) flash

monitor:
	@test -n "$(PORT)" || { echo "No serial port found. Plug in the board or run: make monitor PORT=/dev/cu.usbmodemXXXX"; exit 1; }
	$(IDF) -p $(PORT) monitor

flash-monitor: flash
	$(IDF) -p $(PORT) monitor

menuconfig: backup-sdkconfig
	$(IDF) menuconfig

clean:
	$(IDF) clean

# Reformat all hand-written C sources (generated fonts excluded).
format:
	./scripts/format.sh

# Lint: clang-format check + cppcheck + clang-tidy (pure modules).
# Run explicitly or in CI; `build` does not depend on it.
lint:
	IDF_TARGET=$(IDF_TARGET) ./scripts/lint.sh

# Host unit tests for the pure modules (DSP, data scaling, mock
# generator, API word codec). No ESP-IDF, no hardware.
test:
	cmake -S test/native -B build/test -DCMAKE_BUILD_TYPE=Release
	cmake --build build/test -j$(JOBS)
	ctest --test-dir build/test --output-on-failure


sim:
	cmake -S sim -B $(SIM_BUILD_DIR) -DCMAKE_BUILD_TYPE=Release
	cmake --build $(SIM_BUILD_DIR) -j$(JOBS)

sim-run: sim
	$(SIM_BIN)

# Headless render for visual checks; writes sim/build/shot.bmp (240x240, 1:1).
sim-shot: sim
	SDL_VIDEODRIVER=dummy $(SIM_BIN) --screenshot $(SIM_BUILD_DIR)/shot.bmp 2000

sim-clean:
	rm -rf $(SIM_BUILD_DIR)

help:
	@echo "make build         build firmware (ESP32-C6)"
	@echo "make flash         build, preflight-check credentials/CA, flash to the auto-detected USB port"
	@echo "make monitor       open serial monitor on the auto-detected USB port"
	@echo "make flash-monitor build, flash, then open the monitor"
	@echo "make menuconfig    edit sdkconfig"
	@echo "make clean         remove build artifacts"
	@echo "make test          run native unit tests (no hardware)"
	@echo "make format        reformat C sources (clang-format)"
	@echo "make lint          clang-format check + cppcheck + clang-tidy"
	@echo "make sim           configure + build the desktop simulator"
	@echo "make sim-run       build and open the simulator window"
	@echo "make sim-shot      build and render sim/build/shot.bmp headlessly"
	@echo "make sim-clean     remove sim/build"
