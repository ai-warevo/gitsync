module;

#include <string>
#include <vector>

export module aw.gitsync.git_sync;

import aw.gitsync.config;

namespace aw::gitsync {

export struct SyncResult {
    std::string remote_name;
    bool success;
    std::string error;
};

export class GitSyncService {
public:
    explicit GitSyncService(const ConfigSettings& config) : config_(config) {}

    void run();
    [[nodiscard]] static std::string build_remote_branch(const std::string& tmpl,
                                                          const std::string& origin_url,
                                                          const std::string& branch_name);
    [[nodiscard]] static std::string sanitize_branch_name(const std::string& name);

private:
    ConfigSettings config_;

    void ensure_inside_git_repo();
    void ensure_remote(const std::string& name, const std::string& url);
    std::string try_get_remote_url(const std::string& name);
    std::string build_refspec();
    void push_remote(const std::string& name, const std::string& refspec);
    std::vector<SyncResult> push_all(const std::string& refspec);
    void log_summary(const std::vector<SyncResult>& results);
};

} // namespace aw::gitsync
