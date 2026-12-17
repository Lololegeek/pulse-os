#pragma once

#include <optional>
#include <string>
#include <string_view>

namespace pulseos {

// Returns the Steam app id from a NUL-separated /proc/<pid>/environ blob, or
// nothing when the process is not a game (no id, id 0, or the Steam client 769).
std::optional<std::string> steam_app_id_from_environment(std::string_view environment);

}  // namespace pulseos
