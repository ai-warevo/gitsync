module;

#include <string>
#include <string_view>

export module aw.gitsync.utils;

namespace aw::gitsync {

export constexpr std::string_view UPDATE_FILE_BASE = "gitsync-update";

export std::string parse_latest_version(std::string_view json_response,
                                        std::string_view current_version);

export int compare_versions(std::string_view v1, std::string_view v2);

export std::string get_executable_suffix();

export std::string get_update_file_name();

export std::string get_release_asset_name(std::string_view version, std::string_view preset);

export std::string get_build_preset();

} // namespace aw::gitsync
