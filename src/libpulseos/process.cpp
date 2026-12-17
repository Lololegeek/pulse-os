#include "pulseos/process.hpp"
#include "pulseos/steam_env.hpp"

#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <unistd.h>

#include <cerrno>
#include <filesystem>
#include <fstream>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

namespace fs = std::filesystem;

namespace pulseos {
namespace {

constexpr int kIoPrioWhoProcess = 1;
constexpr int kIoPrioClassBestEffort = 2;
constexpr int kIoPrioClassShift = 13;
constexpr int kGamingNice = -5;
constexpr int kGamingIoPriority = 0;

const std::set<std::string> kIgnoredCommands = {
    "steam", "steamwebhelper", "steamservice", "gamescope",
    "pressure-vessel-wrap", "pressure-vessel-adverb", "pv-bwrap", "reaper",
    "explorer.exe", "services.exe", "wineserver", "winedevice.exe", "rpcss.exe"
};

std::optional<std::string> read_text_file(const fs::path& path) {
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        return std::nullopt;
    }
    std::ostringstream out;
    out << input.rdbuf();
    return out.str();
}

std::optional<GameProcess> inspect_process(pid_t pid) {
    const fs::path base = fs::path{"/proc"} / std::to_string(pid);

    struct stat st {};
    if (::stat(base.c_str(), &st) != 0) {
        return std::nullopt;
    }

    const auto environment = read_text_file(base / "environ");
    if (!environment) {
        return std::nullopt;
    }
    const auto app_id = steam_app_id_from_environment(*environment);
    if (!app_id) {
        return std::nullopt;
    }

    const auto command_raw = read_text_file(base / "comm");
    if (!command_raw) {
        return std::nullopt;
    }
    std::string command = *command_raw;
    while (!command.empty() && (command.back() == '\n' || command.back() == '\r')) {
        command.pop_back();
    }
    if (kIgnoredCommands.contains(command)) {
        return std::nullopt;
    }

    return GameProcess{pid, st.st_uid, *app_id, std::move(command)};
}

}  // namespace

std::vector<GameProcess> scan_game_processes() {
    std::vector<GameProcess> games;
    std::error_code ec;
    for (const auto& entry : fs::directory_iterator("/proc", fs::directory_options::skip_permission_denied, ec)) {
        if (ec) {
            break;
        }
        const auto name = entry.path().filename().string();
        if (name.empty() || name.find_first_not_of("0123456789") != std::string::npos) {
            continue;
        }
        try {
            const auto pid_value = std::stol(name);
            if (pid_value <= 1) {
                continue;
            }
            if (auto process = inspect_process(static_cast<pid_t>(pid_value))) {
                games.push_back(std::move(*process));
            }
        } catch (...) {
            continue;
        }
    }
    return games;
}

std::vector<pid_t> list_threads(pid_t pid) {
    std::vector<pid_t> threads;
    std::error_code ec;
    const fs::path tasks = fs::path{"/proc"} / std::to_string(pid) / "task";
    for (const auto& entry : fs::directory_iterator(tasks, fs::directory_options::skip_permission_denied, ec)) {
        if (ec) {
            break;
        }
        const auto name = entry.path().filename().string();
        if (name.empty() || name.find_first_not_of("0123456789") != std::string::npos) {
            continue;
        }
        try {
            threads.push_back(static_cast<pid_t>(std::stol(name)));
        } catch (...) {
            continue;
        }
    }
    return threads;
}

bool tune_thread(pid_t tid) {
    bool ok = true;

    // Thread exits between listing and tuning are normal (ESRCH), and
    // permission refusals are tolerated by design (EACCES/EPERM).
    if (::setpriority(PRIO_PROCESS, static_cast<id_t>(tid), kGamingNice) != 0 &&
        errno != EACCES && errno != EPERM && errno != ESRCH) {
        ok = false;
    }

#ifdef SYS_ioprio_set
    const int ioprio = (kIoPrioClassBestEffort << kIoPrioClassShift) | kGamingIoPriority;
    if (::syscall(SYS_ioprio_set, kIoPrioWhoProcess, tid, ioprio) != 0 &&
        errno != EACCES && errno != EPERM && errno != ESRCH) {
        ok = false;
    }
#endif

    return ok;
}

bool gaming_marker_present() {
    std::error_code ec;
    const fs::path run_user{"/run/user"};
    if (!fs::exists(run_user, ec)) {
        return false;
    }
    for (const auto& entry : fs::directory_iterator(run_user, fs::directory_options::skip_permission_denied, ec)) {
        if (ec) {
            return false;
        }
        if (fs::exists(entry.path() / "pulseos" / "gaming-active", ec) && !ec) {
            return true;
        }
        ec.clear();
    }
    return false;
}

}  // namespace pulseos
