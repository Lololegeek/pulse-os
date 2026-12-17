#include "pulseos/tuned.hpp"

#include <sys/wait.h>
#include <unistd.h>

#include <array>
#include <cerrno>
#include <cstdio>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace pulseos {
namespace {

bool run_program(const char* program, const std::vector<std::string>& args) {
    const pid_t child = ::fork();
    if (child < 0) {
        return false;
    }
    if (child == 0) {
        std::vector<char*> argv;
        argv.reserve(args.size() + 2);
        argv.push_back(const_cast<char*>(program));
        for (const auto& arg : args) {
            argv.push_back(const_cast<char*>(arg.c_str()));
        }
        argv.push_back(nullptr);
        ::execvp(program, argv.data());
        _exit(127);
    }

    int status = 0;
    while (::waitpid(child, &status, 0) < 0) {
        if (errno != EINTR) {
            return false;
        }
    }
    return WIFEXITED(status) && WEXITSTATUS(status) == 0;
}

}  // namespace

std::optional<std::string> current_tuned_profile() {
    std::array<char, 256> buffer{};
    std::string output;
    FILE* pipe = ::popen("LC_ALL=C tuned-adm active 2>/dev/null", "r");
    if (pipe == nullptr) {
        return std::nullopt;
    }
    while (std::fgets(buffer.data(), static_cast<int>(buffer.size()), pipe) != nullptr) {
        output += buffer.data();
    }
    const int status = ::pclose(pipe);
    if (status == -1 || !WIFEXITED(status) || WEXITSTATUS(status) != 0) {
        return std::nullopt;
    }

    return parse_tuned_active_output(output);
}

std::optional<std::string> parse_tuned_active_output(std::string_view output) {
    constexpr std::string_view prefix{"Current active profile: "};
    const auto start = output.find(prefix);
    if (start == std::string_view::npos) {
        return std::nullopt;
    }
    auto profile = output.substr(start + prefix.size());
    const auto newline = profile.find_first_of("\r\n");
    if (newline != std::string_view::npos) {
        profile = profile.substr(0, newline);
    }
    if (profile.empty()) {
        return std::nullopt;
    }
    return std::string(profile);
}

bool is_valid_tuned_profile_name(std::string_view profile) {
    return !profile.empty() &&
           profile.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-.") ==
               std::string_view::npos;
}

bool set_tuned_profile(const std::string& profile) {
    if (!is_valid_tuned_profile_name(profile)) {
        return false;
    }
    return run_program("tuned-adm", {"profile", profile});
}

}  // namespace pulseos
