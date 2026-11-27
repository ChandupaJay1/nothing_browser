#include "browser_config.hpp"

#include <cassert>
#include <iostream>
#include <iterator>
#include <string>

using namespace noting;

namespace {

void test_normalize_url() {
    assert(normalize_url("") == "about:home");
    assert(normalize_url("   ") == "about:home");
    assert(normalize_url("about:blank") == "about:blank");
    assert(normalize_url("HTTPS://example.com/path") == "HTTPS://example.com/path");
    assert(normalize_url("example.com") == "https://example.com");
    assert(normalize_url("localhost:8080/app") == "http://localhost:8080/app");
    assert(normalize_url("127.0.0.1:3000") == "http://127.0.0.1:3000");
    assert(normalize_url("low memory browser") ==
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
    assert(res == CliParseResult::Ok);
    assert(err.empty());
    assert(!cfg.js_enabled_by_default);
    assert(cfg.ephemeral);
    assert(cfg.memory_limit_mb == 192);
    assert(cfg.idle_timeout_seconds == 45);
    assert(cfg.home_url == "https://example.org");
    assert(cfg.initial_urls.size() == 1);
    assert(cfg.initial_urls[0] == "https://webkit.org");
}

void test_cli_validation_errors() {
    BrowserConfig cfg;
    std::string err;

    const char* bad_mem[] = {"noting_browser", "--mem-limit-mb", "32"};
    assert(parse_cli_args(3, bad_mem, cfg, err) == CliParseResult::Error);
    assert(!err.empty());

    const char* unknown[] = {"noting_browser", "--unknown-flag"};
    assert(parse_cli_args(2, unknown, cfg, err) == CliParseResult::Error);

    const char* help[] = {"noting_browser", "--help"};
    assert(parse_cli_args(2, help, cfg, err) == CliParseResult::HelpRequested);
}

void test_idle_suspension_policy() {
    assert(!should_suspend_tab(true, false, false, 300, 120));   // Active tab never suspended
    assert(!should_suspend_tab(false, true, false, 300, 120));   // Already suspended
    assert(!should_suspend_tab(false, false, true, 300, 120));   // Currently loading
    assert(!should_suspend_tab(false, false, false, 300, 0));    // Disabled when threshold == 0
    assert(!should_suspend_tab(false, false, false, 119, 120));  // Under threshold
    assert(should_suspend_tab(false, false, false, 120, 120));   // Reached threshold
}

void test_memory_formatting() {
    assert(format_memory_kb(512) == "512 KiB");
    assert(format_memory_kb(2048) == "2.0 MiB");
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
