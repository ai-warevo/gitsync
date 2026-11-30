#include <map>
#include <string>
#include <filesystem>
#include <fstream>

#include <catch2/catch_test_macros.hpp>
#include <nlohmann/json.hpp>

import aw.gitsync.utils;
import aw.gitsync.self_update;

using namespace aw::gitsync;

TEST_CASE("parse_latest_version extracts version from JSON", "[utils]") {
    const std::string json = R"({
        "tag_name": "v1.2.3",
        "name": "Release v1.2.3"
    })";

    auto result = parse_latest_version(json, "0.0.0");
    REQUIRE(result == "v1.2.3");
}

TEST_CASE("parse_latest_version returns current_version on failure", "[utils]") {
    const std::string json = R"({ "name": "Release" })"; // Missing tag_name

    auto result = parse_latest_version(json, "1.0.0");
    REQUIRE(result == "1.0.0");
}

TEST_CASE("parse_latest_version handles plain-text VERSION file", "[utils]") {
    const std::string text = "2.0.20\n";

    auto result = parse_latest_version(text, "1.0.0");
    REQUIRE(result == "2.0.20");
}

TEST_CASE("parse_latest_version handles plain-text with v prefix", "[utils]") {
    const std::string text = "  v3.1.0  \n";

    auto result = parse_latest_version(text, "1.0.0");
    REQUIRE(result == "v3.1.0");
}

TEST_CASE("compare_versions handles equal versions", "[utils]") {
    REQUIRE(compare_versions("1.2.3", "1.2.3") == 0);
    REQUIRE(compare_versions("v1.2.3", "1.2.3") == 0); // With/without 'v' prefix
}

TEST_CASE("compare_versions detects newer version", "[utils]") {
    REQUIRE(compare_versions("1.2.4", "1.2.3") == 1);
    REQUIRE(compare_versions("2.0.0", "1.9.9") == 1);
    REQUIRE(compare_versions("1.3.0", "1.2.9") == 1);
}

TEST_CASE("compare_versions detects older version", "[utils]") {
    REQUIRE(compare_versions("1.2.2", "1.2.3") == -1);
    REQUIRE(compare_versions("0.9.0", "1.0.0") == -1);
    REQUIRE(compare_versions("1.2.9", "1.3.0") == -1);
}

TEST_CASE("compare_versions handles different length versions", "[utils]") {
    REQUIRE(compare_versions("1.2.3.4", "1.2.3") == 1); // Longer is greater
    REQUIRE(compare_versions("1.2", "1.2.0") == -1);    // Shorter is less
}

TEST_CASE("compare_versions handles malformed versions", "[utils]") {
    REQUIRE(compare_versions("abc", "1.2.3") == -2);   // Parse error
    REQUIRE(compare_versions("1.2.x", "1.2.3") == -2); // Parse error
}

TEST_CASE("get_update_file_name returns platform-specific name", "[utils]") {
    std::string name = get_update_file_name();

#ifdef _WIN32
    REQUIRE(name == "gitsync-update.exe");
#else
    REQUIRE(name == "gitsync-update");
#endif
}

TEST_CASE("get_build_preset returns compile-time or fallback preset", "[utils]") {
    std::string preset = get_build_preset();

#ifdef GITSYNC_BUILD_PRESET
    REQUIRE(preset == GITSYNC_BUILD_PRESET);
#else
    REQUIRE_FALSE(preset.empty());
    REQUIRE((preset.ends_with("-debug") || preset.ends_with("-release")));
#endif
}

TEST_CASE("release asset name includes version and preset", "[utils]") {
    const auto name = get_release_asset_name("2.1.0", "msvc-release");
#ifdef _WIN32
    REQUIRE(name == "gitsync-v2.1.0-msvc-release.exe");
#else
    REQUIRE(name == "gitsync-v2.1.0-msvc-release");
#endif
}

TEST_CASE("self_update rejects invalid downloaded executable", "[self_update]") {
    const auto root = std::filesystem::temp_directory_path() / "gitsync-self-update-test";
    std::filesystem::remove_all(root);
    std::filesystem::create_directories(root);

    const auto current = root / "gitsync";
    const auto update = root / get_update_file_name();
    {
        std::ofstream(current) << "original";
        std::ofstream(update) << "not an executable";
    }

    auto [ok, error] = self_update(current, get_update_file_name());

    REQUIRE_FALSE(ok);
    REQUIRE(error.has_value());
    REQUIRE(std::filesystem::exists(current));
    REQUIRE_FALSE(std::filesystem::exists(current.string() + ".old"));

    std::filesystem::remove_all(root);
}
