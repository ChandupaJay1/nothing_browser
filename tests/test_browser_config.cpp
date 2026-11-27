#include "browser_config.hpp"

#include <cstdlib>
#include <iostream>
#include <iterator>
#include <string>

using namespace noting;

#define CHECK(cond)                                                              \
    do {                                                                         \
        if (!(cond)) {                                                           \
            std::cerr << "CHECK failed: " << #cond << " at " << __FILE__ << ":"  \
                      << __LINE__ << "\n";                                       \
            std::abort();                                                        \
        }                                                                        \
    } while (false)

namespace {

void test_normalize_url() {
    CHECK(normalize_url("") == "about:home");
    CHECK(normalize_url("   ") == "about:home");
    CHECK(normalize_url("about:blank") == "about:blank");
    CHECK(normalize_url("HTTPS://example.com/path") == "HTTPS://example.com/path");
    CHECK(normalize_url("example.com") == "https://example.com");
    CHECK(normalize_url("localhost:8080/app") == "http://localhost:8080/app");
    CHECK(normalize_url("127.0.0.1:3000") == "http://127.0.0.1:3000");
    CHECK(normalize_url("low memory browser") ==
          "https://lite.duckduckgo.com/lite/?q=low+memory+browser");
}

void test_cli_parsing() {
    BrowserConfig cfg;
    std::string err;
    const char* argv[] = {
        "noting_browser",
        "--no-js",
        "--ephemeral",
        "--mem-limit-mb", "192",
        "--idle-seconds", "45",
        "--home", "example.org",
        "webkit.org"
    };

    const auto res = parse_cli_args(static_cast<int>(std::size(argv)), argv, cfg, err);
    CHECK(res == CliParseResult::Ok);
    CHECK(err.empty());
    CHECK(!cfg.js_enabled_by_default);
    CHECK(cfg.ephemeral);
    CHECK(cfg.memory_limit_mb == 192);
    CHECK(cfg.idle_timeout_seconds == 45);
    CHECK(cfg.home_url == "https://example.org");
    CHECK(cfg.initial_urls.size() == 1);
    CHECK(cfg.initial_urls[0] == "https://webkit.org");
}

void test_cli_validation_errors() {
    BrowserConfig cfg;
    std::string err;

    const char* bad_mem[] = {"noting_browser", "--mem-limit-mb", "32"};
    CHECK(parse_cli_args(static_cast<int>(std::size(bad_mem)), bad_mem, cfg, err) == CliParseResult::Error);
    CHECK(!err.empty());

    const char* unknown[] = {"noting_browser", "--unknown-flag"};
    CHECK(parse_cli_args(static_cast<int>(std::size(unknown)), unknown, cfg, err) == CliParseResult::Error);

    const char* help[] = {"noting_browser", "--help"};
    CHECK(parse_cli_args(static_cast<int>(std::size(help)), help, cfg, err) == CliParseResult::HelpRequested);
}

void test_idle_suspension_policy() {
    CHECK(!should_suspend_tab(true, false, false, 300, 120));   // Active tab never suspended
    CHECK(!should_suspend_tab(false, true, false, 300, 120));   // Already suspended
    CHECK(!should_suspend_tab(false, false, true, 300, 120));   // Currently loading
    CHECK(!should_suspend_tab(false, false, false, 300, 0));    // Disabled when threshold == 0
    CHECK(!should_suspend_tab(false, false, false, 119, 120));  // Under threshold
    CHECK(should_suspend_tab(false, false, false, 120, 120));   // Reached threshold
}

void test_memory_formatting() {
    CHECK(format_memory_kb(512) == "512 KiB");
    CHECK(format_memory_kb(2048) == "2.0 MiB");
}

}  // namespace

int main() {
    test_normalize_url();
    test_cli_parsing();
    test_cli_validation_errors();
    test_idle_suspension_policy();
    test_memory_formatting();
    std::cout << "All noting_browser_tests passed.\n";
    return 0;
}
