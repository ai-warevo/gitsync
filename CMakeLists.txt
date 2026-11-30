cmake_minimum_required(VERSION 4.1.2)
set(CMAKE_EXPERIMENTAL_CXX_IMPORT_STD "451f2fe2-a8a2-47c3-bc32-94786d8fc91b")

# Read version from VERSION file
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/VERSION" PROJECT_VERSION)
string(STRIP "${PROJECT_VERSION}" PROJECT_VERSION)

# Fetch CMake modules from template_cpp
include(FetchContent)
FetchContent_Declare(
    aw_cmake_modules
    GIT_REPOSITORY https://github.com/ai-warevo/template_cpp
    GIT_TAG main)
FetchContent_MakeAvailable(aw_cmake_modules)
list(APPEND CMAKE_MODULE_PATH "${aw_cmake_modules_SOURCE_DIR}/cmake")

project(gitsync VERSION ${PROJECT_VERSION} LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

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
    CXX_MODULE_STD ON
)
target_link_libraries(gitsync_core PUBLIC fmt::fmt spdlog::spdlog nlohmann_json::nlohmann_json)

add_library(aw::gitsync_core ALIAS gitsync_core)

# Windows version resource and icon
if(WIN32)
    configure_file(
        "${CMAKE_SOURCE_DIR}/product.ico"
        "${CMAKE_BINARY_DIR}/product.ico"
        COPYONLY)
    configure_file(
        "${CMAKE_CURRENT_SOURCE_DIR}/cmake/gitsync.rc.in"
        "${CMAKE_BINARY_DIR}/gitsync.rc")
    set(GITSYNC_WIN_RESOURCES "${CMAKE_BINARY_DIR}/gitsync.rc")
endif()

add_executable(gitsync src/main.cpp ${GITSYNC_WIN_RESOURCES})
target_link_libraries(gitsync PRIVATE gitsync_core)
target_compile_definitions(gitsync PRIVATE GITSYNC_VERSION="${PROJECT_VERSION}")
set_target_properties(gitsync PROPERTIES CXX_MODULE_STD ON)

# Build preset for self-update
if(DEFINED ENV{PRESET})
    target_compile_definitions(gitsync PRIVATE GITSYNC_BUILD_PRESET="$ENV{PRESET}")
endif()

install(TARGETS gitsync RUNTIME DESTINATION .)

# Windows code signing (Release only)
if(WIN32 AND CMAKE_BUILD_TYPE STREQUAL "Release")
    include(Windows/CodeSign)
    aw_code_sign_target(
        TARGET gitsync
        CERT_NAME "AI-Warevo Code Signing"
    )
endif()

if(GITSYNC_WARNINGS_AS_ERRORS)
    if(MSVC)
        target_compile_options(gitsync_core PRIVATE /WX)
        target_compile_options(gitsync PRIVATE /WX)
    else()
        target_compile_options(gitsync_core PRIVATE -Werror)
        target_compile_options(gitsync PRIVATE -Werror)
    endif()
endif()

if(GITSYNC_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
