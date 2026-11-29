#include "aw/gitsync/self_update.hpp"

#include <algorithm>
#include <array>
#include <cerrno>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <string>
#include <string_view>
#include <thread>

#include "aw/gitsync/utils.hpp"

#ifdef _WIN32
#    include <windows.h>
#elif defined(__APPLE__)
#    include <limits.h>
#    include <mach-o/dyld.h>
#    include <unistd.h>
#else
#    include <limits.h>
#    include <unistd.h>
#endif

namespace fs = std::filesystem;
using namespace std::chrono_literals;

namespace aw::gitsync {

namespace {

bool is_valid_update_binary(const fs::path& path) {
    std::ifstream file(path, std::ios::binary);
    std::array<unsigned char, 4> magic{};
    file.read(reinterpret_cast<char*>(magic.data()), magic.size());
    if (file.gcount() < 2) {
        return false;
    }

#ifdef _WIN32
    return magic[0] == 'M' && magic[1] == 'Z';
#elif defined(__APPLE__)
    return (magic[0] == 0xCF && magic[1] == 0xFA) || (magic[0] == 0xCA && magic[1] == 0xFE);
#else
    return magic[0] == 0x7F && magic[1] == 'E' && magic[2] == 'L' && magic[3] == 'F';
#endif
}

} // namespace

std::pair<fs::path, std::optional<UpdateError>> get_self_path() {
#ifdef _WIN32
    std::wstring buffer(MAX_PATH, L'\0');
    DWORD len = GetModuleFileNameW(nullptr, buffer.data(), static_cast<DWORD>(buffer.size()));
    if (len == 0) {
        return {fs::path(), UpdateError{"GetModuleFileNameW failed"}};
    }
    buffer.resize(len);
    return {fs::path(std::move(buffer)), std::nullopt};
#elif defined(__APPLE__)
    char buffer[PATH_MAX];
    uint32_t size = sizeof(buffer);
    if (_NSGetExecutablePath(buffer, &size) != 0) {
        return {fs::path(), UpdateError{"_NSGetExecutablePath failed"}};
    }
    std::error_code ec;
    auto path = fs::canonical(buffer, ec);
    if (ec)
        return {fs::path(), UpdateError{ec.message()}};
    return {path, std::nullopt};
#else
    std::error_code ec;
    auto path = fs::read_symlink("/proc/self/exe", ec);
    if (ec)
        return {fs::path(), UpdateError{ec.message()}};
    return {path, std::nullopt};
#endif
}

void cleanup_old_binary(const fs::path& current_exe) {
    fs::path old_exe = current_exe;
    old_exe += ".old";

    for (int i = 0; i < 20; ++i) {
        std::error_code ec;
        if (!fs::exists(old_exe, ec) || fs::remove(old_exe, ec)) {
            break;
        }
        std::this_thread::sleep_for(100ms);
    }

    /* Also remove update file if it exists */
    fs::path update_exe = current_exe.parent_path() / get_update_file_name();

    for (int i = 0; i < 20; ++i) {
        std::error_code ec;
        if (!fs::exists(update_exe, ec) || fs::remove(update_exe, ec)) {
            return;
        }
        std::this_thread::sleep_for(100ms);
    }
}

std::pair<bool, std::optional<UpdateError>> self_update(const fs::path& current_exe,
                                                        std::string_view update_filename) {
    fs::path update_bin = current_exe.parent_path() / update_filename;
    fs::path old_exe = current_exe;
    old_exe += ".old";

    std::error_code ec;
    if (!fs::exists(update_bin, ec)) {
        return {false, UpdateError{std::format("Update file not found: {}", update_bin.string())}};
    }
    if (ec) {
        return {false, UpdateError{std::format("Cannot inspect update file: {}", ec.message())}};
    }
    if (!is_valid_update_binary(update_bin)) {
        fs::remove(update_bin, ec);
        return {false,
                UpdateError{"Downloaded update is not a valid executable for this platform"}};
    }

    /* Keep the old binary until the replacement has been validated and started. */
    fs::remove(old_exe, ec);
    if (ec) {
        return {false,
                UpdateError{std::format("Failed to remove previous backup: {}", ec.message())}};
    }

    fs::rename(current_exe, old_exe, ec);
    if (ec) {
        return {false, UpdateError{std::format("Failed to rename current file: {}", ec.message())}};
    }

    fs::rename(update_bin, current_exe, ec);
    if (ec) {
        std::error_code rollback_ec;
        fs::rename(old_exe, current_exe, rollback_ec);
        if (rollback_ec) {
            return {false, UpdateError{std::format("Failed to install update ({}); rollback failed "
                                                   "({}): original binary remains at {}",
                                                   ec.message(), rollback_ec.message(),
                                                   old_exe.string())}};
        }
        return {false, UpdateError{std::format("Failed to install update: {}", ec.message())}};
    }

#ifndef _WIN32
    fs::permissions(current_exe,
                    fs::perms::owner_exec | fs::perms::group_exec | fs::perms::others_exec,
                    fs::perm_options::add, ec);
    if (ec) {
        fs::remove(current_exe, ec);
        std::error_code rollback_ec;
        fs::rename(old_exe, current_exe, rollback_ec);
        if (rollback_ec) {
            return {false, UpdateError{std::format(
                               "Failed to set update permissions ({}); rollback failed ({})",
                               ec.message(), rollback_ec.message())}};
        }
        return {false, UpdateError{"Failed to set update permissions; original binary restored"}};
    }
#endif

    /* Restart with cleanup flag; restore the old binary if launch fails. */
    auto rollback = [&]() -> std::string {
        std::error_code rollback_ec;
        fs::remove(current_exe, rollback_ec);
        if (rollback_ec) {
            return std::format("could not remove failed replacement: {}", rollback_ec.message());
        }
        fs::rename(old_exe, current_exe, rollback_ec);
        return rollback_ec ? rollback_ec.message() : std::string{};
    };

#ifdef _WIN32
    STARTUPINFOW si{.cb = sizeof(si)};
    PROCESS_INFORMATION pi{};
    std::wstring cmd = L"\"" + current_exe.wstring() + L"\" --cleanup";

    if (!CreateProcessW(nullptr, cmd.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si,
                        &pi)) {
        const auto create_error = GetLastError();
        const auto rollback_error = rollback();
        if (!rollback_error.empty()) {
            return {false, UpdateError{std::format("CreateProcessW error: {}; rollback failed: {}",
                                                   create_error, rollback_error)}};
        }
        return {false, UpdateError{std::format("CreateProcessW error: {}; original binary restored",
                                               create_error)}};
    }
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    return {true, std::nullopt};
#else
    std::string exe_str = current_exe.string();
    std::string arg_cleanup = "--cleanup";
    char* args[] = {exe_str.data(), arg_cleanup.data(), nullptr};

    execv(exe_str.c_str(), args);
    const auto exec_error = errno;
    const auto rollback_error = rollback();
    if (!rollback_error.empty()) {
        return {false, UpdateError{std::format("execv error: {}; rollback failed: {}", exec_error,
                                               rollback_error)}};
    }
    return {false, UpdateError{"execv failed; original binary restored"}};
#endif
}

} // namespace aw::gitsync
