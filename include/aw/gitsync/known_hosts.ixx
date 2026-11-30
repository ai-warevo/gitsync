module;

#include <filesystem>
#include <string>
#include <vector>

export module aw.gitsync.known_hosts;

import aw.gitsync.config;

namespace aw::gitsync {

export class KnownHostsService {
public:
    explicit KnownHostsService(const ConfigSettings& config) : config_(config) {}

    void warm_up();
    void warm_up_at(const std::filesystem::path& known_hosts_path);

    static bool line_is_valid_known_host_line(const std::string& line);
    static bool line_matches_host(const std::string& line, const std::string& host);
    static std::string parse_host(const std::string& remote_url);

private:
    ConfigSettings config_;

    std::vector<std::string> get_hosts();
    static std::filesystem::path get_known_hosts_path();
    static std::vector<std::string> load_known_hosts(const std::filesystem::path& known_hosts_path);
    std::vector<std::string> build_updated_known_hosts(const std::vector<std::string>& existing,
                                                       const std::vector<std::string>& hosts);
    std::vector<std::string> scan_hosts(const std::vector<std::string>& hosts);
    void execute_scan_with_fallback(const std::string& host, std::vector<std::string>& result);
    static void save_known_hosts(const std::filesystem::path& known_hosts_path,
                                 const std::vector<std::string>& lines);
};

} // namespace aw::gitsync
