module;

#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

export module aw.gitsync.self_update;

import aw.gitsync.utils;

namespace aw::gitsync {

export struct UpdateError {
    std::string msg;
};

export std::pair<std::filesystem::path, std::optional<UpdateError>> get_self_path();

export std::pair<bool, std::optional<UpdateError>> self_update(
    const std::filesystem::path& current_exe, std::string_view update_filename);

export void cleanup_old_binary(const std::filesystem::path& current_exe);

} // namespace aw::gitsync
