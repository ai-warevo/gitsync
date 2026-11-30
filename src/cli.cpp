module;

#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

module aw.gitsync.cli;

namespace aw::gitsync {

CliArgs parse_cli_args(const std::vector<std::string>& args) {
    CliArgs result;
    int max_jobs = static_cast<int>(std::thread::hardware_concurrency());
    if (max_jobs <= 0) max_jobs = 32;

    for (size_t i = 1; i < args.size(); ++i) {
        const std::string_view arg = args[i];
        if      (arg == "--dry-run"  || arg == "-d")  result.dry_run = true;
        else if (arg == "--verbose"  || arg == "-vv") result.verbose = true;
        else if (arg == "--quiet"    || arg == "-q")  result.quiet = true;
        else if (arg == "--json")                     result.json_output = true;
        else if (arg == "--help"     || arg == "-h")  result.help = true;
        else if (arg == "--version"  || arg == "-v")  result.version = true;
        else if (arg == "--cleanup"  || arg == "-c")  result.cleanup = true;
        else if (arg == "--skip-host"|| arg == "-s" || arg == "-sh") result.skip_host = true;
        else if (arg == "--check-update") result.check_update = true;
        else if (arg == "--config") {
            if (++i >= args.size()) throw std::runtime_error("--config requires a path");
            result.config_path = args[i];
        }
        else if (arg == "--update" || arg == "-u") {
            /* -u without arg = check for updates; -u FILE = apply update */
            if (i + 1 < args.size() && !args[i + 1].starts_with('-')) {
                result.update = args[++i];
            } else {
                result.check_update = true;
            }
        }
        else if (arg.starts_with("--jobs=")) {
            const std::string value(arg.substr(7));
            try { result.jobs = std::stoi(value); }
            catch (...) { throw std::runtime_error("Invalid --jobs value: " + value); }
            if (result.jobs < 1 || result.jobs > max_jobs)
                throw std::runtime_error("Invalid --jobs value: " + value);
        }
        else if (arg == "--jobs" || arg == "-j") {
            if (++i >= args.size()) throw std::runtime_error("--jobs requires a value");
            try { result.jobs = std::stoi(args[i]); }
            catch (...) { throw std::runtime_error("Invalid --jobs value: " + args[i]); }
            if (result.jobs < 1 || result.jobs > max_jobs)
                throw std::runtime_error("Invalid --jobs value: " + args[i]);
        }
        else if (arg.starts_with('-')) {
            throw std::runtime_error("Unknown flag: " + std::string(arg));
        }
        else {
            throw std::runtime_error("Unexpected positional argument: " + std::string(arg));
        }
    }

    if (result.verbose && result.quiet)
        throw std::runtime_error("Cannot specify both --verbose and --quiet");

    return result;
}

} // namespace aw::gitsync
