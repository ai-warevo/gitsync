module;

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

export module aw.gitsync.config_reader;

import aw.gitsync.config;

namespace aw::gitsync {

export class ConfigReader {
public:
    /* Read config from hierarchy: env var → home → parent → current */
    static ConfigSettings read_config();

    /* Read config from specific file */
    static PartialConfigSettings read_config_from_path(const std::filesystem::path& config_path);

    /* Collect config paths from hierarchy */
    static std::vector<std::filesystem::path> collect_config_paths();

private:
    static std::vector<std::filesystem::path> resolve_config_hierarchy(
        const std::optional<std::string>& config_env,
        const std::optional<std::filesystem::path>& home_dir,
        const std::optional<std::filesystem::path>& current_dir);
};

} // namespace aw::gitsync
