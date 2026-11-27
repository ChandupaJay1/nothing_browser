#include "browser_config.hpp"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <cstdio>
#include <sstream>

namespace noting {

namespace {

std::string_view trim_ascii(std::string_view sv) {
    while (!sv.empty() && std::isspace(static_cast<unsigned char>(sv.front()))) {
        sv.remove_prefix(1);
    }
    while (!sv.empty() && std::isspace(static_cast<unsigned char>(sv.back()))) {
        sv.remove_suffix(1);
    }
    return sv;
}

bool starts_with_ci(std::string_view value, std::string_view prefix) {
    if (value.size() < prefix.size()) {
        return false;
    }
    for (std::size_t i = 0; i < prefix.size(); ++i) {
        const auto a = static_cast<unsigned char>(std::tolower(static_cast<unsigned char>(value[i])));
        const auto b = static_cast<unsigned char>(std::tolower(static_cast<unsigned char>(prefix[i])));
        if (a != b) {
            return false;
        }
    }
    return true;
}

bool looks_like_host_or_domain(std::string_view input) {
    if (input.empty()) {
        return false;
    }
    for (char ch : input) {
        if (std::isspace(static_cast<unsigned char>(ch))) {
            return false;
        }
    }
    const auto slash_pos = input.find('/');
    const auto host_part = (slash_pos == std::string_view::npos) ? input : input.substr(0, slash_pos);
    return host_part.find('.') != std::string_view::npos ||
           starts_with_ci(host_part, "localhost") ||
           host_part.find(':') != std::string_view::npos;
}

bool is_local_host(std::string_view input) {
    return starts_with_ci(input, "localhost") ||
           input.starts_with("127.0.0.1") ||
           input.starts_with("[::1]");
}

std::string url_encode_query(std::string_view text) {
    static constexpr char kHex[] = "0123456789ABCDEF";
    std::string out;
    out.reserve(text.size() * 2);
    for (unsigned char c : text) {
        if (std::isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') {
            out.push_back(static_cast<char>(c));
        } else if (c == ' ') {
            out.push_back('+');
        } else {
            out.push_back('%');
            out.push_back(kHex[(c >> 4) & 0x0F]);
            out.push_back(kHex[c & 0x0F]);
        }
    }
    return out;
}

bool parse_uint(std::string_view text, unsigned int& value) {
    if (text.empty()) {
        return false;
    }
    unsigned int parsed = 0;
    const auto* begin = text.data();
    const auto* end = begin + text.size();
    const auto [ptr, ec] = std::from_chars(begin, end, parsed);
    if (ec != std::errc{} || ptr != end) {
        return false;
    }
    value = parsed;
    return true;
}

}  // namespace

std::string normalize_url(std::string_view raw_input) {
    const std::string_view trimmed = trim_ascii(raw_input);
    if (trimmed.empty()) {
        return "about:home";
    }

    constexpr std::string_view kSchemes[] = {
        "http://", "https://", "file://", "about:", "data:"
    };
    for (std::string_view scheme : kSchemes) {
        if (starts_with_ci(trimmed, scheme)) {
            return std::string(trimmed);
        }
    }

    if (looks_like_host_or_domain(trimmed)) {
        if (is_local_host(trimmed)) {
            return "http://" + std::string(trimmed);
        }
        return "https://" + std::string(trimmed);
    }

    return "https://lite.duckduckgo.com/lite/?q=" + url_encode_query(trimmed);
}

CliParseResult parse_cli_args(int argc, const char* const* argv, BrowserConfig& config, std::string& error_out) {
    error_out.clear();

    for (int i = 1; i < argc; ++i) {
        const std::string_view arg = argv[i];

        auto require_value = [&](std::string_view flag_name, std::string_view& out_val) -> bool {
            if (i + 1 >= argc) {
                error_out = "Missing value for " + std::string(flag_name);
                return false;
            }
            out_val = argv[++i];
            return true;
        };

        if (arg == "-h" || arg == "--help") {
            return CliParseResult::HelpRequested;
        } else if (arg == "--no-js") {
            config.js_enabled_by_default = false;
        } else if (arg == "--ephemeral") {
            config.ephemeral = true;
        } else if (arg == "--webgl") {
            config.enable_webgl = true;
        } else if (arg == "--page-cache") {
            config.enable_page_cache = true;
        } else if (arg == "--home") {
            std::string_view val;
            if (!require_value(arg, val)) {
                return CliParseResult::Error;
            }
            config.home_url = normalize_url(val);
        } else if (arg == "--mem-limit-mb") {
            std::string_view val;
            if (!require_value(arg, val)) {
                return CliParseResult::Error;
            }
            unsigned int mb = 0;
            if (!parse_uint(val, mb) || mb < 64) {
                error_out = "Invalid --mem-limit-mb value (must be an integer >= 64)";
                return CliParseResult::Error;
            }
            config.memory_limit_mb = mb;
        } else if (arg == "--idle-seconds") {
            std::string_view val;
            if (!require_value(arg, val)) {
                return CliParseResult::Error;
            }
            unsigned int secs = 0;
            if (!parse_uint(val, secs)) {
                error_out = "Invalid --idle-seconds value (must be a non-negative integer)";
                return CliParseResult::Error;
            }
            config.idle_timeout_seconds = secs;
        } else if (!arg.empty() && arg.front() == '-') {
            error_out = "Unknown option: " + std::string(arg);
            return CliParseResult::Error;
        } else {
            config.initial_urls.push_back(normalize_url(arg));
        }
    }

    return CliParseResult::Ok;
}

std::string cli_help_text(std::string_view program_name) {
    std::ostringstream oss;
    oss << "Usage: " << program_name << " [OPTIONS] [URL...]\n\n"
        << "Low-memory C++ WebKitGTK 6.0 tabbed web browser.\n\n"
        << "Options:\n"
        << "  -h, --help                Show this help message\n"
        << "  --home <url>              Default start page (default: about:home)\n"
        << "  --mem-limit-mb <MB>       WebKit process memory limit in MB (default: 256, min: 64)\n"
        << "  --idle-seconds <SEC>      Auto-suspend background tabs after SEC (default: 120, 0=off)\n"
        << "  --no-js                   Disable JavaScript by default for minimal RAM\n"
        << "  --ephemeral               In-memory private session (no disk cache/cookies)\n"
        << "  --webgl                   Enable WebGL (disabled by default to save RAM/GPU)\n"
        << "  --page-cache              Enable back/forward page cache (disabled by default)\n";
    return oss.str();
}

bool should_suspend_tab(
    bool is_active,
    bool is_already_suspended,
    bool is_loading,
    std::uint64_t idle_seconds,
    std::uint64_t threshold_seconds
) {
    if (threshold_seconds == 0 || is_active || is_already_suspended || is_loading) {
        return false;
    }
    return idle_seconds >= threshold_seconds;
}

std::string format_memory_kb(std::uint64_t kibibytes) {
    char buf[64];
    if (kibibytes < 1024) {
        std::snprintf(buf, sizeof(buf), "%llu KiB", static_cast<unsigned long long>(kibibytes));
        return buf;
    }
    const double mib = static_cast<double>(kibibytes) / 1024.0;
    std::snprintf(buf, sizeof(buf), "%.1f MiB", mib);
    return buf;
}

}  // namespace noting
