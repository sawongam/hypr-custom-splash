cmake_minimum_required(VERSION 3.27)
project(hypr-custom-splash VERSION 0.2.0 LANGUAGES CXX)

# Hyprland 0.57 headers need C++23 (std::expected, std::format, ...).
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

option(HCS_BUILD_PLUGIN "Build the Hyprland plugin (needs the Hyprland headers)" ON)
option(HCS_BUILD_TESTS "Build the unit tests (no Hyprland needed)" OFF)

# Code with no Hyprland dependency, shared by the plugin and the tests.
set(HCS_CORE_SOURCES
    src/template.cpp
    src/sysinfo.cpp)

if(HCS_BUILD_PLUGIN)
    find_package(PkgConfig REQUIRED)

    # The same set official plugins use (hyprwm/hyprland-plugins), since the
    # Hyprland headers include these libraries' headers.
    pkg_check_modules(HYPRLAND_DEPS REQUIRED
        hyprland pixman-1 libdrm pangocairo libinput libudev wayland-server xkbcommon)

    # Only for <lua.h>. We don't link liblua: the symbols come from the
    # Hyprland process, which already has Lua loaded.
    pkg_search_module(LUA REQUIRED lua54 lua5.4 lua)

    add_library(hypr-custom-splash SHARED
        src/main.cpp
        src/hyprland_glue.cpp
        ${HCS_CORE_SOURCES})

    set_target_properties(hypr-custom-splash PROPERTIES
        PREFIX "")

    target_include_directories(hypr-custom-splash SYSTEM PRIVATE
        ${HYPRLAND_DEPS_INCLUDE_DIRS} ${LUA_INCLUDE_DIRS})
    target_compile_options(hypr-custom-splash PRIVATE
        ${HYPRLAND_DEPS_CFLAGS_OTHER} -Wall -Wextra)

    if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        # Without this g++ may emit STB_GNU_UNIQUE symbols, which make the
        # .so impossible to unload with `hyprctl plugin unload`.
        target_compile_options(hypr-custom-splash PRIVATE -fno-gnu-unique)
    endif()

    install(TARGETS hypr-custom-splash LIBRARY DESTINATION lib/hyprland-plugins)
endif()

if(HCS_BUILD_TESTS)
    enable_testing()
    add_executable(hcs-tests tests/test_main.cpp ${HCS_CORE_SOURCES})
    target_compile_options(hcs-tests PRIVATE -Wall -Wextra -Wpedantic)
    add_test(NAME unit COMMAND hcs-tests)
endif()
