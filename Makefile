# Thin wrapper around CMake, so `make` works the way plugin users expect.

PREFIX ?= $(HOME)/.local

.PHONY: all release debug test install clean

all: release

release:
	cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
	cmake --build build -j

debug:
	cmake -S . -B build-debug -DCMAKE_BUILD_TYPE=Debug
	cmake --build build-debug -j

# Unit tests only; they don't need Hyprland installed.
test:
	cmake -S . -B build-tests -DHCS_BUILD_PLUGIN=OFF -DHCS_BUILD_TESTS=ON
	cmake --build build-tests -j
	ctest --test-dir build-tests --output-on-failure

# Installs build/hypr-custom-splash.so to $(PREFIX)/lib/hyprland-plugins/
install: release
	cmake --install build --prefix $(PREFIX)

clean:
	rm -rf build build-debug build-tests
