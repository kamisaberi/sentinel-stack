#pragma once

#include <algorithm>
#include <array>
#include <cerrno>
#include <cstdlib>
#include <fcntl.h>
#include <filesystem>
#include <iostream>
#include <memory>
#include <set>
#include <spawn.h>
#include <string>
#include <sys/wait.h>
#include <unistd.h>
#include <vector>

extern char **environ;

namespace fs = std::filesystem;

inline void print_banner()
{
    std::cout << "\033[1;36m"
              << "   ____  ______  __ ____ \n"
              << "  / __ \\/ __ \\ \\/ // __ \\\n"
              << " / /_/ / /_/ /\\  // /_/ /\n"
              << "/_/\\__,_/\\____/ /_/ \\____/ \n"
              << "\033[0m"
              << "\033[1mAryorithm Unified Active Defense & Research Master CLI (v2.5.0)\033[0m\n"
              << "Corporate: https://aryorithm.com | Hub: https://backend.aryorithm.com\n"
              << std::endl;
}

[[noreturn]] inline void forward_exec(const std::string &binary, const std::vector<std::string> &args)
{
    std::vector<char *> c_args;
    c_args.push_back(const_cast<char *>(binary.c_str()));
    for (const auto &a : args)
    {
        c_args.push_back(const_cast<char *>(a.c_str()));
    }
    c_args.push_back(nullptr);

    execvp(binary.c_str(), c_args.data());

    std::cerr << "\033[1;31m[-] Error: Failed to execute '" << binary << "'. Ensure it is installed in /usr/local/bin.\033[0m\n";
    exit(1);
}

inline int run_shell(const std::string &cmd)
{
    return std::system(cmd.c_str());
}

inline bool is_help_flag(const std::string &arg)
{
    return (arg == "-h" || arg == "--help" || arg == "help");
}

// Shell-free plugin description probe via pipe() + posix_spawn() + waitpid()
inline std::string query_plugin_desc(const std::string &bin_path)
{
    std::string desc = "External ecosystem extension";
    int pipefd[2]{-1, -1};
    if (::pipe(pipefd) != 0)
        return desc;

    posix_spawn_file_actions_t fa;
    if (posix_spawn_file_actions_init(&fa) != 0)
    {
        ::close(pipefd[0]);
        ::close(pipefd[1]);
        return desc;
    }

    (void)posix_spawn_file_actions_adddup2(&fa, pipefd[1], STDOUT_FILENO);
    (void)posix_spawn_file_actions_addopen(&fa, STDERR_FILENO, "/dev/null", O_WRONLY, 0);
    (void)posix_spawn_file_actions_addclose(&fa, pipefd[0]);
    (void)posix_spawn_file_actions_addclose(&fa, pipefd[1]);

    char flag[] = "--plugin-desc";
    char *argv[] = {const_cast<char *>(bin_path.c_str()), flag, nullptr};

    pid_t pid = -1;
    const int rc = posix_spawn(&pid, bin_path.c_str(), &fa, nullptr, argv, environ);
    posix_spawn_file_actions_destroy(&fa);
    ::close(pipefd[1]);

    if (rc == 0 && pid > 0)
    {
        std::array<char, 256> buffer{};
        size_t total = 0;
        while (total < buffer.size() - 1U)
        {
            const ssize_t n = ::read(pipefd[0], buffer.data() + total, buffer.size() - 1U - total);
            if (n > 0)
            {
                total += static_cast<size_t>(n);
                if (std::find(buffer.begin(), buffer.begin() + static_cast<ptrdiff_t>(total), '\n') !=
                    buffer.begin() + static_cast<ptrdiff_t>(total))
                    break;
            }
            else if (n < 0 && errno == EINTR)
            {
                continue;
            }
            else
            {
                break;
            }
        }
        if (total > 0)
        {
            std::string line(buffer.data(), total);
            const auto nl = line.find_first_of("\r\n");
            if (nl != std::string::npos)
                line.resize(nl);
            if (!line.empty())
                desc = std::move(line);
        }

        int status = 0;
        pid_t w = -1;
        do
        {
            w = ::waitpid(pid, &status, 0);
        } while (w < 0 && errno == EINTR);
    }

    ::close(pipefd[0]);
    return desc;
}

// Portable repository & workspace path resolver (works for ANY user/system)
inline fs::path get_repo_dir(const std::string &repo_name)
{
    std::error_code ec;

    // 1. Check system production installation path first
    fs::path sys_path = fs::path("/opt") / repo_name;
    if (fs::exists(sys_path, ec) && !ec)
        return sys_path;

    // 2. Check current user's home directory: $HOME/<repo_name>
    const char *home_env = std::getenv("HOME");
    if (home_env)
    {
        fs::path user_repo = fs::path(home_env) / repo_name;
        if (fs::exists(user_repo, ec) && !ec)
            return user_repo;
    }

    // 3. Check relative to current working directory
    fs::path cur_rel = fs::current_path() / repo_name;
    if (fs::exists(cur_rel, ec) && !ec)
        return cur_rel;

    fs::path parent_rel = fs::current_path() / ".." / repo_name;
    if (fs::exists(parent_rel, ec) && !ec)
        return parent_rel;

    // Fallback default
    return home_env ? (fs::path(home_env) / repo_name) : fs::path("/opt") / repo_name;
}

// Portable python research harness resolver
inline fs::path resolve_harness(const std::string &script_name)
{
    std::error_code ec;
    std::vector<fs::path> candidates = {
        fs::path("/opt/sentinel-stack/harnesses") / script_name,
        get_repo_dir("sentinel-lab") / "harness" / script_name,
        get_repo_dir("sentinel-lab") / "harnesses" / script_name,
        get_repo_dir("sentinel-stack") / "harnesses" / script_name
    };

    for (const auto &p : candidates)
    {
        if (fs::exists(p, ec) && !ec)
            return p;
    }
    // Return system default if not yet found
    return fs::path("/opt/sentinel-stack/harnesses") / script_name;
}

inline fs::path resolve_scenarios_scripts_dir()
{
    std::error_code ec;
    std::vector<fs::path> candidates;
    if (const char *home_env = std::getenv("HOME"))
        candidates.push_back(fs::path(home_env) / "sentinel-stack" / "scenarios" / "scripts");
    candidates.push_back("/opt/sentinel-stack/scenarios/scripts");
    candidates.push_back("/home/kami/sentinel-stack/scenarios/scripts");

    for (const auto &p : candidates)
    {
        if (fs::exists(p, ec) && fs::is_directory(p, ec) && !ec)
            return p;
    }
    return "/home/kami/sentinel-stack/scenarios/scripts";
}

// -----------------------------------------------------------------------------
// DYNAMIC ECOSYSTEM PLUGIN DISCOVERY & DISPATCH
// -----------------------------------------------------------------------------
inline std::vector<std::pair<std::string, std::string>> discover_aryo_plugins()
{
    std::vector<std::pair<std::string, std::string>> plugins;
    std::set<std::string> seen_domains;
    const std::vector<std::string> search_dirs = {"/usr/local/bin", "/usr/bin", "/etc/sentinel/plugins"};

    for (const auto &dir : search_dirs)
    {
        std::error_code ec;
        if (!fs::exists(dir, ec) || !fs::is_directory(dir, ec))
            continue;

        for (const auto &entry : fs::directory_iterator(dir, ec))
        {
            if (!entry.is_regular_file(ec))
                continue;

            const std::string filename = entry.path().filename().string();
            if (filename.rfind("aryo-", 0) == 0 && filename.length() > 5)
            {
                const std::string domain = filename.substr(5);
                if (seen_domains.contains(domain))
                    continue;

                seen_domains.insert(domain);

                const std::string desc = query_plugin_desc(entry.path().string());
                plugins.emplace_back(domain, desc);
            }
        }
    }
    return plugins;
}

inline bool find_and_exec_plugin(const std::string &domain, const std::vector<std::string> &args)
{
    const std::string bin_name = "aryo-" + domain;
    const std::vector<std::string> search_dirs = {"/usr/local/bin", "/usr/bin", "/etc/sentinel/plugins"};

    for (const auto &dir : search_dirs)
    {
        const fs::path p = fs::path(dir) / bin_name;
        std::error_code ec;
        if (fs::exists(p, ec) && (access(p.c_str(), X_OK) == 0))
        {
            forward_exec(p.string(), args);
        }
    }
    return false;
}

// -----------------------------------------------------------------------------
// DYNAMIC LAB RESEARCH HARNESS DISCOVERY & RESOLUTION
// -----------------------------------------------------------------------------
inline fs::path resolve_dynamic_lab_harness(const std::string &action)
{
    std::string script_name = action + ".py";
    std::string script_underscore = action;
    std::replace(script_underscore.begin(), script_underscore.end(), '-', '_');
    script_underscore += ".py";

    std::error_code ec;
    std::vector<fs::path> search_dirs = {
        "/etc/sentinel/lab/harnesses",
        "/usr/local/share/sentinel/lab/harnesses",
        get_repo_dir("ccsds-guard") / "harnesses",
        get_repo_dir("sentinel-lab") / "harnesses",
        get_repo_dir("sentinel-stack") / "harnesses",
        "/opt/sentinel-stack/harnesses"
    };

    for (const auto &dir : search_dirs)
    {
        if (!fs::exists(dir, ec)) continue;

        fs::path p1 = dir / script_name;
        if (fs::exists(p1, ec) && !ec) return p1;

        fs::path p2 = dir / script_underscore;
        if (fs::exists(p2, ec) && !ec) return p2;
    }
    return {};
}

inline std::vector<std::pair<std::string, std::string>> discover_lab_harnesses()
{
    std::vector<std::pair<std::string, std::string>> harnesses;
    std::set<std::string> seen;
    std::error_code ec;

    std::vector<fs::path> search_dirs = {
        "/etc/sentinel/lab/harnesses",
        "/usr/local/share/sentinel/lab/harnesses",
        get_repo_dir("ccsds-guard") / "harnesses"
    };

    for (const auto &dir : search_dirs)
    {
        if (!fs::exists(dir, ec) || !fs::is_directory(dir, ec)) continue;

        for (const auto &entry : fs::directory_iterator(dir, ec))
        {
            if (!entry.is_regular_file(ec) || entry.path().extension() != ".py") continue;

            std::string action = entry.path().stem().string();
            std::replace(action.begin(), action.end(), '_', '-');

            if (seen.contains(action)) continue;
            seen.insert(action);

            harnesses.emplace_back(action, "Autonomous dynamic research harness (" + entry.path().filename().string() + ")");
        }
    }
    return harnesses;
}