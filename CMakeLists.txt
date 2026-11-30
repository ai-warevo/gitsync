cmake_minimum_required(VERSION 3.31)

project(gitsync VERSION 0.0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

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
target_link_libraries(gitsync_core PUBLIC fmt::fmt spdlog::spdlog nlohmann_json::nlohmann_json)

add_executable(gitsync src/main.cpp)
target_link_libraries(gitsync PRIVATE gitsync_core)
target_compile_definitions(gitsync PRIVATE GITSYNC_VERSION="${PROJECT_VERSION}")

install(TARGETS gitsync RUNTIME DESTINATION .)
