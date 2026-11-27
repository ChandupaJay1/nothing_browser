#pragma once

#include "browser_config.hpp"

#include <cstdint>
#include <webkit/webkit.h>

namespace noting {

/**
 * Owns shared low-memory WebKitGTK 6.0 WebContext and NetworkSession instances
 * and creates per-tab WebKitSettings tuned for minimal RAM usage.
 */
class MemoryManager {
public:
    explicit MemoryManager(const BrowserConfig& config);
    ~MemoryManager();

    MemoryManager(const MemoryManager&) = delete;
    MemoryManager& operator=(const MemoryManager&) = delete;

    WebKitWebContext* web_context() const { return web_context_; }
    WebKitNetworkSession* network_session() const { return network_session_; }

    /**
     * Creates a new WebKitSettings object tuned for low memory usage.
     * Caller owns the returned GObject reference.
     */
    WebKitSettings* create_tab_settings(bool js_enabled) const;

    /**
     * Reads current UI process resident set size (RSS) in KiB from /proc/self/statm.
     * Returns 0 if unavailable.
     */
    static std::uint64_t read_self_rss_kb();

private:
    BrowserConfig config_;
    WebKitWebContext* web_context_ = nullptr;
    WebKitNetworkSession* network_session_ = nullptr;
};

}  // namespace noting
