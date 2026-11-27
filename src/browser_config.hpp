#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace noting {

struct BrowserConfig {
    std::string home_url = "about:home";
    unsigned int memory_limit_mb = 256;
    unsigned int idle_timeout_seconds = 120;
    bool js_enabled_by_default = true;
    bool ephemeral = false;
    bool enable_webgl = false;
    bool enable_page_cache = false;
    std::vector<std::string> initial_urls;
};

enum class CliParseResult {
    Ok,
    HelpRequested,
    Error,
};

/**
 * Normalizes user-entered address bar text into a navigable URL.
 * Supports explicit schemes, local hostnames, domain-like inputs, and fallback search.
 */
std::string normalize_url(std::string_view raw_input);

/**
 * Parses command-line options into BrowserConfig.
 */
CliParseResult parse_cli_args(int argc, const char* const* argv, BrowserConfig& config, std::string& error_out);

/**
 * Returns usage text for --help.
 */
std::string cli_help_text(std::string_view program_name);

/**
 * Returns true if a background tab should be suspended to reclaim memory.
 */
bool should_suspend_tab(
    bool is_active,
    bool is_already_suspended,
    bool is_loading,
    std::uint64_t idle_seconds,
    std::uint64_t threshold_seconds
);

/**
 * Formats a memory value in KiB as a compact human-readable string.
 */
std::string format_memory_kb(std::uint64_t kibibytes);

}  // namespace noting
