// Minimal self-contained unit tests for libpulseos pure helpers. No external
// test framework, so the image build and CI need nothing beyond a compiler.
#include "pulseos/process.hpp"
#include "pulseos/steam_env.hpp"
#include "pulseos/tuned.hpp"

#include <unistd.h>

#include <algorithm>
#include <cstdio>
#include <string>
#include <string_view>

namespace {

int failures = 0;

void check(bool condition, const char* expression, int line) {
    if (!condition) {
        std::fprintf(stderr, "FAIL line %d: %s\n", line, expression);
        ++failures;
    }
}

#define CHECK(expr) check((expr), #expr, __LINE__)

std::string env(std::string_view text) {
    // Turn '|' into NUL so environ blobs are readable in the tests.
    std::string out(text);
    std::replace(out.begin(), out.end(), '|', '\0');
    return out;
}

void test_steam_app_id() {
    using pulseos::steam_app_id_from_environment;
    CHECK(steam_app_id_from_environment(env("HOME=/home/a|SteamAppId=1091500|PATH=/usr/bin")) == "1091500");
    CHECK(steam_app_id_from_environment(env("SteamGameId=570")) == "570");
    CHECK(!steam_app_id_from_environment(env("HOME=/home/a|PATH=/usr/bin")));
    CHECK(!steam_app_id_from_environment(env("SteamAppId=0")));
    CHECK(!steam_app_id_from_environment(env("SteamAppId=769")));  // Steam client itself
    CHECK(!steam_app_id_from_environment(env("SteamAppId=")));
    CHECK(!steam_app_id_from_environment(env("XSteamAppId=42")));  // must match the key exactly
    CHECK(steam_app_id_from_environment(env("SteamAppId=0|SteamGameId=730")) == "730");
    CHECK(!steam_app_id_from_environment(""));
}

void test_tuned_parsing() {
    using pulseos::parse_tuned_active_output;
    CHECK(parse_tuned_active_output("Current active profile: balanced\n") == "balanced");
    CHECK(parse_tuned_active_output("Current active profile: latency-performance\r\nMode: auto\n") ==
          "latency-performance");
    CHECK(!parse_tuned_active_output("No current active profile.\n"));
    CHECK(!parse_tuned_active_output("Current active profile: \n"));
    CHECK(!parse_tuned_active_output(""));
}

void test_tuned_profile_names() {
    using pulseos::is_valid_tuned_profile_name;
    CHECK(is_valid_tuned_profile_name("latency-performance"));
    CHECK(is_valid_tuned_profile_name("power_saver.v2"));
    CHECK(!is_valid_tuned_profile_name(""));
    CHECK(!is_valid_tuned_profile_name("balanced; rm -rf /"));
    CHECK(!is_valid_tuned_profile_name("../etc"));
    CHECK(!is_valid_tuned_profile_name("a b"));
    CHECK(!pulseos::set_tuned_profile("bad profile"));  // rejected before running tuned-adm
}

void test_list_threads() {
    const auto self = pulseos::list_threads(::getpid());
    CHECK(!self.empty());
    CHECK(std::find(self.begin(), self.end(), ::getpid()) != self.end());
    CHECK(pulseos::list_threads(-1).empty());
}

}  // namespace

int main() {
    test_steam_app_id();
    test_tuned_parsing();
    test_tuned_profile_names();
    test_list_threads();
    if (failures != 0) {
        std::fprintf(stderr, "%d check(s) failed\n", failures);
        return 1;
    }
    std::puts("libpulseos tests: all checks passed");
    return 0;
}
