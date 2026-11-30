module;

#include <optional>
#include <string>
#include <vector>

export module aw.gitsync.cli;

namespace aw::gitsync {

export struct CliArgs {
    bool dry_run = false;
    bool verbose = false;
    bool quiet = false;
    bool json_output = false;
    bool help = false;
    bool version = false;
    bool skip_host = false;
    bool cleanup = false;
    bool check_update = false;
    std::optional<std::string> update;
    std::optional<std::string> config_path;
    int jobs = 1;

    [[nodiscard]] std::optional<std::string> log_level_override() const {
        if (verbose) return "debug";
        if (quiet) return "error";
        return std::nullopt;
    }
};

export CliArgs parse_cli_args(const std::vector<std::string>& args);

} // namespace aw::gitsync
