#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <string>
#include <vector>

#ifdef _WIN32
#    include <windows.h>
#    define popen _popen
#    define pclose _pclose
#endif

#include <spdlog/spdlog.h>
#include <spdlog/pattern_formatter.h>
#include <spdlog/details/os.h>

import aw.gitsync.cli;
import aw.gitsync.config;
import aw.gitsync.config_reader;
import aw.gitsync.process;
import aw.gitsync.git_sync;
import aw.gitsync.known_hosts;
import aw.gitsync.utils;
import aw.gitsync.self_update;

#ifndef GITSYNC_VERSION
#    define GITSYNC_VERSION "0.0.1"
#endif

using namespace aw::gitsync;

namespace {

void init_logging(const std::string& log_level) {
    if (log_level == "debug") {
        spdlog::set_level(spdlog::level::debug);
    } else if (log_level == "info") {
        spdlog::set_level(spdlog::level::info);
    } else if (log_level == "warn") {
        spdlog::set_level(spdlog::level::warn);
    } else if (log_level == "err" || log_level == "error") {
        spdlog::set_level(spdlog::level::err);
    } else {
        spdlog::set_level(spdlog::level::info);
    }

    /* Flush on every log to avoid buffering issues on Windows console */
    spdlog::flush_on(spdlog::level::trace);
    spdlog::set_formatter(std::make_unique<spdlog::pattern_formatter>(
        "%+", spdlog::pattern_time_type::local, spdlog::details::os::default_eol
    ));
}

void run_app(const CliArgs& cli_args) {
    try {
        ConfigSettings config;
        if (cli_args.config_path) {
            spdlog::debug("Loading config from: {}", *cli_args.config_path);
            auto partial = ConfigReader::read_config_from_path(*cli_args.config_path);
            config = partial.into_final_settings();
        } else {
            config = ConfigReader::read_config();
        }

        if (auto override = cli_args.log_level_override()) {
            config.log_level = *override;
        }

        init_logging(config.log_level);

        KnownHostsService known_hosts(config);
        GitSyncService git_sync(config);

        if (!cli_args.skip_host) {
            spdlog::debug("Warming up known_hosts");
            known_hosts.warm_up();
        }

        if (cli_args.dry_run) {
            spdlog::info("Running in dry-run mode (no changes will be made)");
            spdlog::debug("Source remote: {}", config.source_remote_name);
            spdlog::debug("Will sync to remotes:");
            for (const auto& [name, url] : config.remote_urls) {
                spdlog::debug("  - {}: {}", name, url);
            }
            if (!config.exclude_remotes.empty()) {
                spdlog::debug("Will exclude remotes:");
                for (const auto& remote : config.exclude_remotes) {
                    spdlog::debug("  - {}", remote);
                }
            }
            spdlog::info("Dry-run complete (exit code: 0)");
            return;
        }

        spdlog::info("Starting synchronization");
        git_sync.run();
        spdlog::info("Synchronization complete");
    } catch (const std::exception& e) {
        spdlog::error("Application error: {}", e.what());
        throw;
    }
}

void print_version() {
    spdlog::info("gitsync v{}", GITSYNC_VERSION);
}

void print_help() {
    spdlog::info(R"(Usage: gitsync [options]
  -h,  --help            Show this help
  -v,  --version         Show the version
  -d,  --dry-run         Preview without making changes
       --config PATH     Path to config file
       --json            JSON output
  -q,  --quiet           Only show errors
  -vv, --verbose         Show debug output
  -s,  --skip-host       Skip SSH known_hosts warmup
  -c,  --cleanup         Remove .old binary after update
       --jobs N          Parallel jobs (reserved)
  -u,  --update          Check for updates and apply
)");
}

} // namespace

int main(int argc, char** argv) {
    try {
        std::vector<std::string> args(argv, argv + argc);
        const auto cli = parse_cli_args(args);

        if (cli.help) {
            print_help();
            return 0;
        }

        if (cli.version) {
            print_version();
            return 0;
        }

        if (cli.verbose) spdlog::set_level(spdlog::level::debug);
        if (cli.quiet) spdlog::set_level(spdlog::level::err);

        if (cli.cleanup) {
            auto [self_path, err] = get_self_path();
            if (err) {
                spdlog::error("Cannot determine self path: {}", err->msg);
                return 1;
            }
            spdlog::debug("Cleaning up old binary after update");
            cleanup_old_binary(self_path);
            return 0;
        }

        if (cli.check_update) {
            print_version();
            spdlog::info("Checking for updates...");
            
            ConfigSettings config = ConfigReader::read_config();
            init_logging(config.log_level);

            const std::string& url = config.update_check_url;
            auto now = std::chrono::system_clock::now().time_since_epoch().count();
            std::string url_with_cache = url + "?t=" + std::to_string(now);

            spdlog::debug("Fetching from: {}", url_with_cache);
            const std::string curl_cmd = "curl -s -H \"Cache-Control: no-cache\" \"" + url_with_cache + "\"";

            FILE* pipe = popen(curl_cmd.c_str(), "r");
            if (!pipe) {
                spdlog::error("Failed to run curl");
                return 1;
            }

            std::string response;
            char buffer[256];
            while (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
                response += buffer;
            }
            int status = pclose(pipe);

            if (status != 0) {
                spdlog::error("Curl failed with status {}", status);
                return 1;
            }

            std::string latest = parse_latest_version(response, GITSYNC_VERSION);
            spdlog::debug("Latest version from response: {}", latest);

            int cmp = compare_versions(GITSYNC_VERSION, latest);
            if (cmp >= 0) {
                spdlog::info("Already up to date (v{})", GITSYNC_VERSION);
                return 0;
            }

            spdlog::info("New version available: v{}", latest);
            
            /* Download update */
            std::string asset_name = get_release_asset_name(latest, get_build_preset());
            std::string asset_url = config.release_download_url_template;
            
            /* Replace {version} and {filename} */
            size_t pos = 0;
            while ((pos = asset_url.find("{version}", pos)) != std::string::npos) {
                asset_url.replace(pos, 9, latest);
                pos += latest.length();
            }
            pos = 0;
            while ((pos = asset_url.find("{filename}", pos)) != std::string::npos) {
                asset_url.replace(pos, 10, asset_name);
                pos += asset_name.length();
            }

            spdlog::debug("Download URL: {}", asset_url);
            spdlog::info("Downloading update...");

            auto [current_exe, err] = get_self_path();
            if (err) {
                spdlog::error("Failed to get executable path: {}", err->msg);
                return 1;
            }

            std::string update_file_name = get_update_file_name();
            std::filesystem::path parent_dir = current_exe.parent_path();
            std::filesystem::path update_file = parent_dir / update_file_name;

            const std::string download_cmd = "curl -fL --retry 3 --retry-delay 1 -o \"" + 
                                            update_file.string() + "\" \"" + asset_url + "\"";
            int download_status = std::system(download_cmd.c_str());
            if (download_status != 0) {
                spdlog::error("Download failed (exit code: {})", download_status);
                return 1;
            }

            spdlog::info("Applying update...");
            auto [ok, update_err] = self_update(current_exe, update_file_name);
            if (!ok) {
                spdlog::error("Self-update failed: {}", update_err->msg);
                return 1;
            }

            spdlog::info("Updated to v{}", latest);
            return 0;
        }

        if (cli.update) {
            auto [self_path, err] = get_self_path();
            if (err) {
                spdlog::error("Cannot determine self path: {}", err->msg);
                return 1;
            }
            spdlog::info("Applying update from: {}", *cli.update);
            auto [ok, update_err] = self_update(self_path, *cli.update);
            if (!ok) {
                spdlog::error("Update failed: {}", update_err->msg);
                return 1;
            }
            return 0;
        }

        run_app(cli);
        return 0;
    } catch (const std::exception& error) {
        spdlog::error("{}", error.what());
        return 2;
    }
}
