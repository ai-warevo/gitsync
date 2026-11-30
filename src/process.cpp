module;

#include <array>
#include <cstdlib>
#include <stdexcept>
#include <string>
#include <vector>

#include <spdlog/spdlog.h>

#ifdef _WIN32
#define popen _popen
#define pclose _pclose
#endif

module aw.gitsync.process;

namespace aw::gitsync {

ProcessOutput ProcessRunner::run(const std::string& command, const std::vector<std::string>& args) {
    std::string cmd_line = command;
    for (const auto& arg : args) {
        cmd_line += " ";
        if (arg.find(' ') != std::string::npos) {
            cmd_line += "\"" + arg + "\"";
        } else {
            cmd_line += arg;
        }
    }

    std::string args_str;
    for (size_t i = 0; i < args.size(); ++i) {
        if (i > 0) args_str += ", ";
        args_str += args[i];
    }
    spdlog::debug("Executing command: {} with args: {}", command, args_str);

    std::string full_cmd = cmd_line + " 2>&1";
    std::FILE* pipe = popen(full_cmd.c_str(), "r");
    if (pipe == nullptr) {
        throw std::runtime_error("Failed to execute command: " + command);
    }

    std::string stdout_str;
    std::array<char, 128> buffer{};
    while (fgets(buffer.data(), static_cast<int>(buffer.size()), pipe) != nullptr) {
        stdout_str += buffer.data();
    }

    int status = pclose(pipe);
    bool success = (status == 0);

    while (!stdout_str.empty() && (stdout_str.back() == '\n' || stdout_str.back() == '\r' ||
                                   stdout_str.back() == ' ' || stdout_str.back() == '\t')) {
        stdout_str.pop_back();
    }

    if (!stdout_str.empty()) {
        spdlog::debug("[{}] STDOUT:\n{}", command, stdout_str);
    }

    return ProcessOutput{
        .stdout_str = stdout_str,
        .stderr_str = "",
        .success = success,
    };
}

} // namespace aw::gitsync
