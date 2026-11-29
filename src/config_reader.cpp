module;

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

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
    
    if (j.contains("log_level") && j["log_level"].is_string()) {
        result.log_level = j["log_level"].get<std::string>();
    }
    if (j.contains("remote_branch_template") && j["remote_branch_template"].is_string()) {
        result.remote_branch_template = j["remote_branch_template"].get<std::string>();
    }
    if (j.contains("source_remote_name") && j["source_remote_name"].is_string()) {
        result.source_remote_name = j["source_remote_name"].get<std::string>();
    }
    if (j.contains("ssh_key_types") && j["ssh_key_types"].is_string()) {
        result.ssh_key_types = j["ssh_key_types"].get<std::string>();
    }
    if (j.contains("max_retries") && j["max_retries"].is_number_integer()) {
        result.max_retries = j["max_retries"].get<int>();
    }
    if (j.contains("update_check_url") && j["update_check_url"].is_string()) {
        result.update_check_url = j["update_check_url"].get<std::string>();
    }
    if (j.contains("release_download_url_template") && j["release_download_url_template"].is_string()) {
        result.release_download_url_template = j["release_download_url_template"].get<std::string>();
    }

    if (j.contains("remote_urls") && j["remote_urls"].is_object()) {
        std::map<std::string, std::string> urls;
        for (const auto& [key, val] : j["remote_urls"].items()) {
            if (val.is_string()) {
                urls[key] = val.get<std::string>();
            }
        }
        result.remote_urls = urls;
    }

    if (j.contains("include_branches") && j["include_branches"].is_array()) {
        std::vector<std::string> branches;
        for (const auto& val : j["include_branches"]) {
            if (val.is_string()) {
                branches.push_back(val.get<std::string>());
            }
        }
        result.include_branches = branches;
    }

    if (j.contains("exclude_branches") && j["exclude_branches"].is_array()) {
        std::vector<std::string> branches;
        for (const auto& val : j["exclude_branches"]) {
            if (val.is_string()) {
                branches.push_back(val.get<std::string>());
            }
        }
        result.exclude_branches = branches;
    }

    if (j.contains("include_remotes") && j["include_remotes"].is_array()) {
        std::vector<std::string> remotes;
        for (const auto& val : j["include_remotes"]) {
            if (val.is_string()) {
                remotes.push_back(val.get<std::string>());
            }
        }
        result.include_remotes = remotes;
    }

    if (j.contains("exclude_remotes") && j["exclude_remotes"].is_array()) {
        std::vector<std::string> remotes;
        for (const auto& val : j["exclude_remotes"]) {
            if (val.is_string()) {
                remotes.push_back(val.get<std::string>());
            }
        }
        result.exclude_remotes = remotes;
    }

    return result;
}

} // namespace

ConfigSettings ConfigReader::read_config() {
    auto paths = collect_config_paths();

    PartialConfigSettings final_partial;
    for (const auto& path : paths) {
        auto cfg = read_config_from_path(path);
        final_partial.merge(cfg);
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

    if (auto env_path = safe_getenv("GITSYNC_CONFIG_PATH")) {
        auto p = std::filesystem::path(*env_path);
        if (std::filesystem::exists(p)) {
            paths.push_back(p);
            return paths;
        }
    }

    if (auto home = get_home_dir()) {
        auto config_file = *home / ".gitsync" / "config.json";
        if (std::filesystem::exists(config_file)) {
            paths.push_back(config_file);
        }
    }

    try {
        auto current = std::filesystem::current_path();
        auto config_file = current / ".gitsync" / "config.json";
        if (std::filesystem::exists(config_file)) {
            if (std::find(paths.begin(), paths.end(), config_file) == paths.end()) {
                paths.push_back(config_file);
            }
        }
    } catch (...) {
        /* Current directory may be inaccessible */
    }

    return paths;
}

} // namespace aw::gitsync
