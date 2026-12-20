# Thin wrapper around CMake.
PREFIX ?= $(HOME)/.local

.PHONY: all release debug test smoke install format clean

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

# Copies the plugin to $(PREFIX)/lib/hyprland-plugins/
install: release
	cmake --install build --prefix $(PREFIX)

format:
	clang-format -i src/*.cpp src/*.hpp tests/*.cpp

clean:
	rm -rf build build-debug build-tests
