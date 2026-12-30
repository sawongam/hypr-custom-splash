# Thin wrapper around CMake.
PREFIX ?= $(HOME)/.local
PLUGIN = $(PREFIX)/lib/hyprland-plugins/hypr-custom-splash.so

.PHONY: all release debug test smoke install rebuild install-hook uninstall-hook format clean

all: release

release:
	cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
	cmake --build build -j

debug:
	cmake -S . -B build-debug -DCMAKE_BUILD_TYPE=Debug
	cmake --build build-debug -j

# Unit tests; no Hyprland needed.
test:
	cmake -S . -B build-tests -DHCS_BUILD_PLUGIN=OFF -DHCS_BUILD_TESTS=ON
	cmake --build build-tests -j
	ctest --test-dir build-tests --output-on-failure

# End-to-end checks in a nested Hyprland (needs a running Wayland session and jq).
smoke: release
	tests/smoke.sh build/hypr-custom-splash.so

# Copies the plugin to $(PREFIX)/lib/hyprland-plugins/. The rename swaps the new
# file in, so the copy a running Hyprland has loaded is never written to.
install: release
	install -Dm755 build/hypr-custom-splash.so "$(PLUGIN).new"
	mv -f "$(PLUGIN).new" "$(PLUGIN)"

# Build from scratch and install; run this after a Hyprland update. If the build
# fails, the installed plugin stays as it was.
rebuild:
	@{ $(MAKE) clean && $(MAKE) install; } || { \
		echo "hypr-custom-splash: rebuild failed, so it won't load in the new Hyprland." >&2; \
		echo "Look for a newer version: cd '$(CURDIR)' && git pull && make rebuild" >&2; \
		exit 1; }

# Arch: a pacman hook that runs `make rebuild` after every Hyprland update.
install-hook: install
	scripts/pacman-hook.sh install "$(PREFIX)"

uninstall-hook:
	scripts/pacman-hook.sh uninstall

format:
	clang-format -i src/*.cpp src/*.hpp tests/*.cpp

clean:
	rm -rf build build-debug build-tests
