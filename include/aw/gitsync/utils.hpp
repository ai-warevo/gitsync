#ifndef AW_GITSYNC_UTILS_HPP
#define AW_GITSYNC_UTILS_HPP

#include <string>
#include <string_view>

namespace aw::gitsync {

/* Update file base name (without .exe extension) */
constexpr std::string_view UPDATE_FILE_BASE = "gitsync-update";

/** Parse the latest version from a GitHub API JSON response.
    Returns the version string from the response, or falls back to current_version if parsing fails.
 */
std::string parse_latest_version(std::string_view json_response, std::string_view current_version);

/** Compare two semantic versions (X.Y.Z format).
    Returns: 1 if v1 > v2, -1 if v1 < v2, 0 if equal, -2 if parsing error */
int compare_versions(std::string_view v1, std::string_view v2);

/** Get platform-specific executable suffix (empty on Unix, .exe on Windows). */
std::string get_executable_suffix();

/** Get platform-specific update file name (gitsync-update or gitsync-update.exe). */
std::string get_update_file_name();

/** Get build preset string (e.g., "gcc-15-release", "msvc-debug").
    Used to download matching binary during self-update. */
std::string get_build_preset();

/** Build the release asset filename for a version and build preset. */
std::string get_release_asset_name(std::string_view version, std::string_view preset);

} // namespace aw::gitsync

#endif // AW_GITSYNC_UTILS_HPP
