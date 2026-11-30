module;

#include <string>
#include <vector>

export module aw.gitsync.json_output;

namespace aw::gitsync {

// Forward declare JSON type (actual implementation in .cpp)
class json_wrapper;

export struct SyncRemoteResult {
    std::string remote_name;
    std::vector<std::string> branches_pushed;
    std::vector<std::string> errors;
    bool success = false;
};

export struct JsonOutput {
    std::string status;
    int exit_code = 0;
    bool dry_run = false;
    std::string timestamp;
    std::string duration;

    std::vector<SyncRemoteResult> synced_remotes;
    std::vector<std::string> warnings;
    std::vector<std::string> errors;

    std::string to_json_string() const;

    static JsonOutput make_success(bool dry_run, const std::vector<SyncRemoteResult>& results,
                                   double duration_secs);

    static JsonOutput make_partial(bool dry_run, const std::vector<SyncRemoteResult>& results,
                                   double duration_secs);

    static JsonOutput make_error(const std::string& error_msg, double duration_secs);
};

} // namespace aw::gitsync
