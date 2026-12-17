#include "pulseos/steam_env.hpp"

#include <optional>
#include <string>
#include <string_view>

namespace pulseos {

std::optional<std::string> steam_app_id_from_environment(std::string_view environment) {
    std::size_t pos = 0;
    while (pos < environment.size()) {
        const auto end = environment.find('\0', pos);
        const auto item_end = end == std::string_view::npos ? environment.size() : end;
        const auto item = environment.substr(pos, item_end - pos);
        for (const std::string_view key : {std::string_view{"SteamAppId="}, std::string_view{"SteamGameId="}}) {
            if (item.starts_with(key)) {
                const auto value = item.substr(key.size());
                if (!value.empty() && value != "0" && value != "769") {
                    return std::string(value);
                }
            }
        }
        if (end == std::string_view::npos) {
            break;
        }
        pos = end + 1;
    }
    return std::nullopt;
}

}  // namespace pulseos
