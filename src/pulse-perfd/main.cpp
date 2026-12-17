#include "pulseos/process.hpp"
#include "pulseos/tuned.hpp"

#include <syslog.h>

#include <atomic>
#include <chrono>
#include <csignal>
#include <filesystem>
#include <fstream>
#include <string>
#include <thread>
#include <unordered_map>
#include <unordered_set>

namespace fs = std::filesystem;
using namespace std::chrono_literals;

namespace {

std::atomic_bool running{true};
constexpr auto kPollInterval = 1s;
constexpr auto kExitHysteresis = 8s;
const fs::path kStateDir{"/run/pulseos"};
const fs::path kPreviousProfile{kStateDir / "previous-tuned-profile"};

void handle_signal(int) {
    running.store(false);
}

void save_previous_profile(const std::string& profile) {
    std::error_code ec;
    fs::create_directories(kStateDir, ec);
    std::ofstream out(kPreviousProfile, std::ios::trunc);
    if (out) {
        out << profile << '\n';
    }
}

std::string load_previous_profile() {
    std::ifstream in(kPreviousProfile);
    std::string profile;
    std::getline(in, profile);
    return profile.empty() ? "balanced" : profile;
}

void clear_previous_profile() {
    std::error_code ec;
    fs::remove(kPreviousProfile, ec);
}

void enter_gaming_mode() {
    if (const auto current = pulseos::current_tuned_profile()) {
        save_previous_profile(*current);
    }
    if (pulseos::set_tuned_profile("latency-performance")) {
        ::syslog(LOG_NOTICE, "gaming policy active: TuneD latency-performance");
    } else {
        ::syslog(LOG_WARNING, "unable to activate TuneD latency-performance; continuing with per-process tuning");
    }
}

void leave_gaming_mode() {
    const auto previous = load_previous_profile();
    if (!pulseos::set_tuned_profile(previous) && previous != "balanced") {
        pulseos::set_tuned_profile("balanced");
    }
    clear_previous_profile();
    ::syslog(LOG_NOTICE, "gaming policy inactive: previous TuneD profile restored");
}

}  // namespace

int main() {
    ::openlog("pulse-perfd", LOG_PID | LOG_NDELAY, LOG_DAEMON);
    std::signal(SIGINT, handle_signal);
    std::signal(SIGTERM, handle_signal);

    bool gaming_active = false;
    auto last_game_seen = std::chrono::steady_clock::now() - kExitHysteresis;
    // Game pid -> thread ids already tuned. Games keep spawning worker threads
    // (render, audio, shader compile), so each poll tunes the new ones too.
    std::unordered_map<pid_t, std::unordered_set<pid_t>> tuned_threads;

    ::syslog(LOG_NOTICE, "PulseOS native performance daemon started");

    while (running.load()) {
        const auto games = pulseos::scan_game_processes();
        const bool marker = pulseos::gaming_marker_present();
        const auto now = std::chrono::steady_clock::now();

        if (!games.empty() || marker) {
            last_game_seen = now;
            if (!gaming_active) {
                enter_gaming_mode();
                gaming_active = true;
            }

            std::unordered_map<pid_t, std::unordered_set<pid_t>> alive;
            for (const auto& game : games) {
                // Rebuild the set from the live thread list so exited (and
                // possibly reused) thread ids are not remembered forever.
                const auto previous = tuned_threads.find(game.pid);
                const bool first_seen = previous == tuned_threads.end();
                auto& current = alive[game.pid];
                std::size_t newly_tuned = 0;
                bool all_ok = true;
                for (const pid_t tid : pulseos::list_threads(game.pid)) {
                    current.insert(tid);
                    if (first_seen || !previous->second.contains(tid)) {
                        all_ok = pulseos::tune_thread(tid) && all_ok;
                        ++newly_tuned;
                    }
                }
                if (!all_ok) {
                    ::syslog(LOG_WARNING, "partial tuning failure pid=%d appid=%s",
                             game.pid, game.app_id.c_str());
                } else if (first_seen && newly_tuned > 0) {
                    ::syslog(LOG_INFO, "tuned game pid=%d appid=%s command=%s threads=%zu",
                             game.pid, game.app_id.c_str(), game.command.c_str(), newly_tuned);
                }
            }
            tuned_threads = std::move(alive);
        } else if (gaming_active && now - last_game_seen >= kExitHysteresis) {
            leave_gaming_mode();
            gaming_active = false;
            tuned_threads.clear();
        }

        std::this_thread::sleep_for(kPollInterval);
    }

    if (gaming_active) {
        leave_gaming_mode();
    }
    ::syslog(LOG_NOTICE, "PulseOS native performance daemon stopped");
    ::closelog();
    return 0;
}
