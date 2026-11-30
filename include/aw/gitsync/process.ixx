module;

#include <string>
#include <vector>

export module aw.gitsync.process;

namespace aw::gitsync {

export struct ProcessOutput {
    std::string stdout_str;
    std::string stderr_str;
    bool success = false;

    [[nodiscard]] std::string diagnostic() const {
        return stderr_str.empty() ? stdout_str : stderr_str;
    }
};

export class ProcessRunner {
public:
    /* Run external command and capture output */
    static ProcessOutput run(const std::string& command, const std::vector<std::string>& args);
};

} // namespace aw::gitsync
