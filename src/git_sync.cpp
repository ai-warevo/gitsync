module;

#include <spdlog/spdlog.h>

module aw.gitsync.git_sync;
import std;

import aw.gitsync.config;
import aw.gitsync.process;

namespace aw::gitsync {

void GitSyncService::run() {
    ensure_inside_git_repo();
    spdlog::info("Start syncing");

    auto refspec = build_refspec();
    for (const auto& [name, url] : config_.remote_urls) {
        ensure_remote(name, url);
    }

    auto results = push_all(refspec);
    log_summary(results);
}

void GitSyncService::ensure_inside_git_repo() {
    try {
        auto output = ProcessRunner::run("git", {"rev-parse", "--is-inside-work-tree"});
        if (!output.success) {
            throw std::runtime_error("Current directory is not a git repository: " +
                                     output.diagnostic());
        }
    } catch (const std::exception& e) {
        throw std::runtime_error("Process execution error: " + std::string(e.what()));
    }
}

std::string GitSyncService::try_get_remote_url(const std::string& remote_name) {
    try {
        auto output = ProcessRunner::run("git", {"remote", "get-url", remote_name});
        if (output.success) {
            return output.stdout_str;
        }
        if (output.diagnostic().find("No such remote") != std::string::npos) {
            return "";
        }
        throw std::runtime_error("Failed to get remote url: " + output.diagnostic());
    } catch (const std::exception& e) {
        throw std::runtime_error("Process run failed: " + std::string(e.what()));
    }
}

void GitSyncService::ensure_remote(const std::string& remote_name, const std::string& remote_url) {
    auto existing_url = try_get_remote_url(remote_name);

    if (existing_url.empty()) {
        spdlog::info("{} adding remote url...", remote_name);
        auto output = ProcessRunner::run("git", {"remote", "add", remote_name, remote_url});
        if (!output.success) {
            throw std::runtime_error(remote_name + " add error: " + output.diagnostic());
        }
        spdlog::info("{} remote url successfully added", remote_name);
    } else {
        bool urls_match = std::equal(
            existing_url.begin(), existing_url.end(), remote_url.begin(), remote_url.end(),
            [](unsigned char c1, unsigned char c2) { return std::tolower(c1) == std::tolower(c2); });

        if (urls_match) {
            spdlog::debug("{} remote url already exists, skipping", remote_name);
        } else {
            spdlog::info("{} updating remote url...", remote_name);
            auto output = ProcessRunner::run("git", {"remote", "set-url", remote_name, remote_url});
            if (!output.success) {
                throw std::runtime_error(remote_name + " set-url error: " + output.diagnostic());
            }
            spdlog::info("{} remote url successfully updated", remote_name);
        }
    }
}

std::string GitSyncService::build_refspec() {
    try {
        auto output = ProcessRunner::run("git", {"symbolic-ref", "--short", "HEAD"});
        if (!output.success) {
            throw std::runtime_error("Failed to get current branch: " + output.diagnostic());
        }
        return output.stdout_str;
    } catch (const std::exception& e) {
        throw std::runtime_error("Build refspec error: " + std::string(e.what()));
    }
}

void GitSyncService::push_remote(const std::string& name, const std::string& refspec) {
    auto remote_branch = build_remote_branch(config_.remote_branch_template,
                                             try_get_remote_url(config_.source_remote_name), refspec);

    spdlog::info("Pushing {} to {}:{}", refspec, name, remote_branch);
    auto output = ProcessRunner::run("git", {"push", name, refspec + ":" + remote_branch});
    if (!output.success) {
        throw std::runtime_error("Push failed: " + output.diagnostic());
    }
    spdlog::info("Push to {} succeeded", name);
}

std::vector<SyncResult> GitSyncService::push_all(const std::string& refspec) {
    std::vector<SyncResult> results;
    for (const auto& [name, url] : config_.remote_urls) {
        try {
            push_remote(name, refspec);
            results.emplace_back(name, true, "");
        } catch (const std::exception& e) {
            results.emplace_back(name, false, e.what());
        }
    }
    return results;
}

void GitSyncService::log_summary(const std::vector<SyncResult>& results) {
    int success = 0, errors = 0;
    for (const auto& r : results) {
        if (r.success) {
            success++;
        } else {
            errors++;
            spdlog::error("{}: {}", r.remote_name, r.error);
        }
    }

    if (errors > 0) {
        spdlog::warn("Sync complete: {}/{} succeeded, {}/{} errors", success,
                     (int)results.size(), errors, (int)results.size());
    } else {
        spdlog::info("Sync complete: {}/{} succeeded", success, (int)results.size());
    }
}

std::string GitSyncService::build_remote_branch(const std::string& tmpl,
                                                const std::string& origin_url,
                                                const std::string& branch_name) {
    /* Detect URL format:
       SSH:   git@github.com:owner/repo.git  — colon immediately before path, no slashes before it
       HTTPS: https://github.com/owner/repo.git — scheme:// then host/path */
    std::string repo_part;

    auto scheme_end = origin_url.find("://");
    if (scheme_end != std::string::npos) {
        /* HTTPS/HTTP: skip scheme://host, take /owner/repo.git */
        auto host_end = origin_url.find('/', scheme_end + 3);
        if (host_end == std::string::npos)
            throw std::runtime_error("Invalid origin url: " + origin_url);
        repo_part = origin_url.substr(host_end + 1);
    } else {
        /* SSH: git@host:owner/repo.git — take everything after ':' */
        auto colon_pos = origin_url.find(':');
        if (colon_pos == std::string::npos)
            throw std::runtime_error("Invalid origin url: " + origin_url);
        repo_part = origin_url.substr(colon_pos + 1);
    }

    if (repo_part.length() > 4 && repo_part.substr(repo_part.length() - 4) == ".git") {
        repo_part = repo_part.substr(0, repo_part.length() - 4);
    }

    auto sep_pos = repo_part.find('/');
    std::string owner = "", reponame = "";
    if (sep_pos != std::string::npos) {
        owner = repo_part.substr(0, sep_pos);
        reponame = repo_part.substr(sep_pos + 1);
    }

    if (owner.empty() || reponame.empty()) {
        throw std::runtime_error("Invalid origin url: " + origin_url);
    }

    std::string result = tmpl;
    std::size_t pos = 0;
    while ((pos = result.find("%owner%", pos)) != std::string::npos) {
        result.replace(pos, 7, owner);
        pos += owner.length();
    }
    pos = 0;
    while ((pos = result.find("%reponame%", pos)) != std::string::npos) {
        result.replace(pos, 10, reponame);
        pos += reponame.length();
    }
    pos = 0;
    while ((pos = result.find("%branchname%", pos)) != std::string::npos) {
        result.replace(pos, 12, branch_name);
        pos += branch_name.length();
    }

    return sanitize_branch_name(result);
}

std::string GitSyncService::sanitize_branch_name(const std::string& name) {
    std::vector<std::string> components;
    std::string current;
    for (char c : name) {
        if (c == '/') {
            components.push_back(current);
            current.clear();
        } else {
            current += c;
        }
    }
    components.push_back(current);

    std::vector<std::string> sanitized;
    for (const auto& comp : components) {
        std::string safe;
        for (char c : comp) {
            if (std::isalnum(c) || c == '-' || c == '_') {
                safe += c;
            } else {
                safe += '_';
            }
        }
        sanitized.push_back(safe);
    }

    std::string result;
    for (std::size_t i = 0; i < sanitized.size(); ++i) {
        if (i > 0) result += '/';
        result += sanitized[i];
    }
    return result;
}

} // namespace aw::gitsync
