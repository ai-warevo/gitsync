#include <string>
#include <vector>

#include <fmt/format.h>
#include <spdlog/spdlog.h>

import aw.gitsync.cli;
import aw.gitsync.config;
import aw.gitsync.config_reader;

namespace {

void print_help() {
    fmt::print("Usage: gitsync [options]\n"
               "  -h, --help       Show this help\n"
               "  -v, --version    Show the version\n"
               "  -d, --dry-run    Preview without changes\n"
               "      --json       JSON output\n"
               "  -q, --quiet      Only errors\n"
               "      --verbose    Debug output\n");
}

} // namespace

int main(int argc, char** argv) {
    try {
        std::vector<std::string> args(argv, argv + argc);
        const auto cli = aw::gitsync::parse_cli_args(args);

        if (cli.verbose) spdlog::set_level(spdlog::level::debug);
        if (cli.quiet)   spdlog::set_level(spdlog::level::err);

        if (cli.help) {
            print_help();
            return 0;
        }
        if (cli.version) {
            fmt::println("gitsync {}", GITSYNC_VERSION);
            return 0;
        }

        const auto settings = aw::gitsync::ConfigReader::read_config();

        spdlog::debug("log level:     {}", settings.log_level);
        spdlog::debug("source remote: {}", settings.source_remote_name);
        spdlog::debug("branch tmpl:   {}", settings.remote_branch_template);
        spdlog::debug("max retries:   {}", settings.max_retries);

        if (cli.dry_run) {
            spdlog::info("dry-run mode — no changes will be made");
            for (const auto& [name, url] : settings.remote_urls) {
                spdlog::info("  remote: {} → {}", name, url);
            }
            return 0;
        }

        spdlog::info("sync started");

        return 0;
    } catch (const std::exception& error) {
        spdlog::error("{}", error.what());
        return 2;
    }
}
