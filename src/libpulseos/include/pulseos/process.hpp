#pragma once

#include <sys/types.h>

#include <string>
#include <vector>

namespace pulseos {

struct GameProcess {
    pid_t pid{};
    uid_t uid{};
    std::string app_id;
    std::string command;
};

std::vector<GameProcess> scan_game_processes();

// Linux nice values and I/O priorities belong to threads, not processes, so a
// game is tuned thread by thread. list_threads() returns the thread ids of a
// process (empty once it has exited), and tune_thread() applies the gaming
// nice value and I/O priority to one of them.
std::vector<pid_t> list_threads(pid_t pid);
bool tune_thread(pid_t tid);

bool gaming_marker_present();

}  // namespace pulseos
