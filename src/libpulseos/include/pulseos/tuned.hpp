#pragma once

#include <optional>
#include <string>
#include <string_view>

namespace pulseos {

std::optional<std::string> current_tuned_profile();
bool set_tuned_profile(const std::string& profile);

// Pure helpers, kept separate so they can be unit tested without TuneD.
std::optional<std::string> parse_tuned_active_output(std::string_view output);
bool is_valid_tuned_profile_name(std::string_view profile);

}  // namespace pulseos
