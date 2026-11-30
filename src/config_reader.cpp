module;

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>
#include <spdlog/spdlog.h>

module aw.gitsync.config_reader;

import aw.gitsync.config;

using json = nlohmann::json;

namespace aw::gitsync {

namespace {

std::optional<std::string> safe_getenv(const char* name) {
#ifdef _WIN32
    char* buffer = nullptr;
    size_t size = 0;
    if (_dupenv_s(&buffer, &size, name) == 0 && buffer != nullptr) {
        std::string result(buffer);
        free(buffer);
        return result;
    }
    return std::nullopt;
#else
    const char* value = std::getenv(name);
    if (value != nullptr) {
        return std::string(value);
    }
    return std::nullopt;
#endif
}

std::optional<std::filesystem::path> get_home_dir() {
#ifdef _WIN32
    if (auto userprofile = safe_getenv("USERPROFILE")) {
        return std::filesystem::path(*userprofile);
    }
#else
    if (auto home = safe_getenv("HOME")) {
        return std::filesystem::path(*home);
    }
#endif
    return std::nullopt;
}

PartialConfigSettings parse_json(const json& j) {
    PartialConfigSettings result;

    spdlog::debug("Parsing config JSON: {}", j.dump());

    /* Helper: pick snake_case over PascalCase when both present */
    auto get_str = [&](const char* snake, const char* pascal) -> std::optional<std::string> {
        if (j.contains(snake) && j[snake].is_string()) return j[snake].get<std::string>();
        if (j.contains(pascal) && j[pascal].is_string()) return j[pascal].get<std::string>();
        return std::nullopt;
    };
    auto get_int = [&](const char* snake, const char* pascal) -> std::optional<int> {
        if (j.contains(snake) && j[snake].is_number_integer()) return j[snake].get<int>();
        if (j.contains(pascal) && j[pascal].is_number_integer()) return j[pascal].get<int>();
        return std::nullopt;
    };
    auto get_obj = [&](const char* snake, const char* pascal) -> std::optional<std::map<std::string,std::string>> {
        const json* src = nullptr;
        if (j.contains(snake) && j.at(snake).is_object()) src = &j.at(snake);
        else if (j.contains(pascal) && j.at(pascal).is_object()) src = &j.at(pascal);
        if (!src) return std::nullopt;
        std::map<std::string, std::string> m;
        for (const auto& [k, v] : src->items()) {
            if (v.is_string()) m[k] = v.get<std::string>();
        }
        return m;
    };
    auto get_arr = [&](const char* snake, const char* pascal) -> std::optional<std::vector<std::string>> {
        const json* src = nullptr;
        if (j.contains(snake) && j.at(snake).is_array()) src = &j.at(snake);
        else if (j.contains(pascal) && j.at(pascal).is_array()) src = &j.at(pascal);
        if (!src) return std::nullopt;
        std::vector<std::string> v;
        for (const auto& item : *src) {
            if (item.is_string()) v.push_back(item.get<std::string>());
        }
        return v;
    };

    result.log_level                   = get_str("log_level", "LogLevel");
    result.remote_branch_template      = get_str("remote_branch_template", "RemoteBranchTemplate");
    result.source_remote_name          = get_str("source_remote_name", "SourceRemoteName");
    result.ssh_key_types               = get_str("ssh_key_types", "SshKeyTypes");
    result.update_check_url            = get_str("update_check_url", "UpdateCheckUrl");
    result.release_download_url_template = get_str("release_download_url_template", "ReleaseDownloadUrlTemplate");
    result.max_retries                 = get_int("max_retries", "MaxRetries");
    result.remote_urls                 = get_obj("remote_urls", "RemoteUrls");
    result.include_branches            = get_arr("include_branches", "IncludeBranches");
    result.exclude_branches            = get_arr("exclude_branches", "ExcludeBranches");
    result.include_remotes             = get_arr("include_remotes", "IncludeRemotes");
    result.exclude_remotes             = get_arr("exclude_remotes", "ExcludeRemotes");

    return result;
}

} // namespace

ConfigSettings ConfigReader::read_config() {
    auto paths = collect_config_paths();

    if (paths.empty()) {
        spdlog::warn("No config files found, using defaults");
        return PartialConfigSettings().into_final_settings();
    }

    PartialConfigSettings final_partial;
    for (const auto& path : paths) {
        try {
            auto cfg = read_config_from_path(path);
            final_partial.merge(cfg);
            spdlog::debug("Loaded config from: {}", path.string());
        } catch (const std::exception& e) {
            spdlog::warn("Failed to load config from {}: {}", path.string(), e.what());
        }
    }

    return final_partial.into_final_settings();
}

PartialConfigSettings ConfigReader::read_config_from_path(const std::filesystem::path& config_path) {
    std::ifstream file(config_path);
    if (!file.is_open()) {
        throw std::runtime_error(std::string("Failed to read config file: ") + config_path.string());
    }

    try {
        json j;
        file >> j;
        return parse_json(j);
    } catch (const json::exception& e) {
        throw std::runtime_error(std::string("Failed to parse JSON: ") + e.what());
    }
}

std::vector<std::filesystem::path> ConfigReader::collect_config_paths() {
    std::vector<std::filesystem::path> paths;

    spdlog::debug("Searching for config files...");

    if (auto env_path = safe_getenv("GITSYNC_CONFIG_PATH")) {
        auto p = std::filesystem::path(*env_path);
        spdlog::debug("Checking GITSYNC_CONFIG_PATH: {}", p.string());
        if (std::filesystem::exists(p)) {
            paths.push_back(p);
            spdlog::debug("Found config at: {}", p.string());
            return paths;
        }
    }

    if (auto home = get_home_dir()) {
        auto config_file = *home / ".gitsync" / "config.json";
        spdlog::debug("Checking home config: {}", config_file.string());
        if (std::filesystem::exists(config_file)) {
            paths.push_back(config_file);
            spdlog::debug("Found config at: {}", config_file.string());
        }
    }

    /* Search for .gitsync/config.json in current dir and parent dirs (up to filesystem root) */
    try {
        auto current = std::filesystem::current_path();
        while (true) {
            auto config_file = current / ".gitsync" / "config.json";
            spdlog::debug("Checking for config: {}", config_file.string());
            if (std::filesystem::exists(config_file)) {
                if (std::find(paths.begin(), paths.end(), config_file) == paths.end()) {
                    paths.push_back(config_file);
                    spdlog::debug("Found config at: {}", config_file.string());
                }
            }
            
            auto parent = current.parent_path();
            if (parent == current) break;  /* Reached filesystem root */
            current = parent;
        }
    } catch (...) {
        /* Current directory may be inaccessible */
    }

    return paths;
}

} // namespace aw::gitsync
