cmake_minimum_required(VERSION 4.1.2)

# This UUID is required for CMake 4.3+. CMake 4.2 and older need a different UUID
# or use cmake_minimum_required to trigger the right one.
# UUID for CMake 4.3+:
set(CMAKE_EXPERIMENTAL_CXX_IMPORT_STD "451f2fe2-a8a2-47c3-bc32-94786d8fc91b")

project(gitsync VERSION 0.0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Suppress MSVC C5202 warning about global module fragments
# (import std; in module units is experimental but required for C++23 std)
if(MSVC)
    add_compile_options(/wd5202)
endif()

option(GITSYNC_BUILD_TESTS "Build tests" OFF)
option(GITSYNC_WARNINGS_AS_ERRORS "Treat warnings as errors" OFF)

if(CMAKE_CXX_COMPILER_ID STREQUAL "Clang" AND CMAKE_CXX_FLAGS MATCHES "-stdlib=libc\\+\\+")
    set(_gitsync_libcxx_modules_json "/usr/lib/llvm-22/lib/libc++.modules.json")
    if(EXISTS "${_gitsync_libcxx_modules_json}")
        set(CMAKE_CXX_STDLIB_MODULES_JSON "${_gitsync_libcxx_modules_json}")
    endif()
endif()

find_package(fmt REQUIRED)
find_package(spdlog REQUIRED)
find_package(nlohmann_json REQUIRED)

add_library(gitsync_core STATIC
    src/config.cpp src/cli.cpp src/config_reader.cpp
    src/process.cpp src/git_sync.cpp src/filter.cpp src/known_hosts.cpp src/utils.cpp src/json_output.cpp src/self_update.cpp)
target_sources(gitsync_core
    PUBLIC
        FILE_SET CXX_MODULES
        BASE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/include"
        FILES
            include/aw/gitsync/config.ixx
            include/aw/gitsync/cli.ixx
            include/aw/gitsync/config_reader.ixx
            include/aw/gitsync/process.ixx
            include/aw/gitsync/git_sync.ixx
            include/aw/gitsync/filter.ixx
            include/aw/gitsync/known_hosts.ixx
            include/aw/gitsync/utils.ixx
            include/aw/gitsync/json_output.ixx
            include/aw/gitsync/self_update.ixx)
target_compile_features(gitsync_core PUBLIC cxx_std_23)
set_target_properties(gitsync_core PROPERTIES
    CXX_SCAN_FOR_MODULES ON
    # CXX_MODULE_STD ON  # Requires CMake 4.3+ with proper UUID
)
target_link_libraries(gitsync_core PUBLIC fmt::fmt spdlog::spdlog nlohmann_json::nlohmann_json)

add_library(aw::gitsync_core ALIAS gitsync_core)

add_executable(gitsync src/main.cpp)
target_link_libraries(gitsync PRIVATE gitsync_core)
target_compile_definitions(gitsync PRIVATE GITSYNC_VERSION="${PROJECT_VERSION}")
set_target_properties(gitsync PROPERTIES CXX_MODULE_STD ON)

install(TARGETS gitsync RUNTIME DESTINATION .)

if(GITSYNC_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
