cmake_minimum_required(VERSION 3.27)
project(hypr-custom-splash VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23) # the Hyprland 0.57 headers need it
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

option(HCS_BUILD_PLUGIN "Build the plugin (needs the Hyprland headers)" ON)
option(HCS_BUILD_TESTS "Build the unit tests (no Hyprland needed)" OFF)

add_compile_options(-Wall -Wextra -Wpedantic)

if(HCS_BUILD_PLUGIN)
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(DEPS REQUIRED hyprland pixman-1 libdrm pangocairo libinput libudev wayland-server xkbcommon)
    # Headers only, for <lua.h>: the Lua symbols come from the Hyprland
    # process. Must be the Lua version Hyprland links (5.5 on Arch).
    pkg_search_module(LUA REQUIRED lua lua5.5 lua55)

    add_library(hypr-custom-splash SHARED src/main.cpp src/template.cpp)
    set_target_properties(hypr-custom-splash PROPERTIES PREFIX "")
    target_include_directories(hypr-custom-splash SYSTEM PRIVATE ${DEPS_INCLUDE_DIRS} ${LUA_INCLUDE_DIRS})
    target_compile_options(hypr-custom-splash PRIVATE ${DEPS_CFLAGS_OTHER})
    target_compile_definitions(hypr-custom-splash PRIVATE HCS_VERSION="${PROJECT_VERSION}")
    if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        # Otherwise g++ may emit STB_GNU_UNIQUE symbols, and a .so with those
        # can never really be unloaded.
        target_compile_options(hypr-custom-splash PRIVATE -fno-gnu-unique)
    endif()
    install(TARGETS hypr-custom-splash LIBRARY DESTINATION lib/hyprland-plugins)
endif()

if(HCS_BUILD_TESTS)
    enable_testing()
    add_executable(hcs-tests tests/test_main.cpp src/template.cpp)
    add_test(NAME unit COMMAND hcs-tests)
endif()
