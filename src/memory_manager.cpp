#include "memory_manager.hpp"

#include <fstream>
#include <unistd.h>

namespace noting {

MemoryManager::MemoryManager(const BrowserConfig& config) : config_(config) {
    WebKitMemoryPressureSettings* pressure = webkit_memory_pressure_settings_new();
    webkit_memory_pressure_settings_set_memory_limit(pressure, config_.memory_limit_mb);
    webkit_memory_pressure_settings_set_conservative_threshold(pressure, 0.35);
    webkit_memory_pressure_settings_set_strict_threshold(pressure, 0.60);
    webkit_memory_pressure_settings_set_kill_threshold(pressure, 0.85);
    webkit_memory_pressure_settings_set_poll_interval(pressure, 5.0);

    // Apply strict memory pressure settings to all web processes in this context.
    web_context_ = WEBKIT_WEB_CONTEXT(g_object_new(
        WEBKIT_TYPE_WEB_CONTEXT,
        "memory-pressure-settings", pressure,
        nullptr
    ));

    // Minimize WebKit's in-memory decoded resource cache.
    webkit_web_context_set_cache_model(web_context_, WEBKIT_CACHE_MODEL_DOCUMENT_VIEWER);

    // Apply memory pressure settings to the network process as well.
    webkit_network_session_set_memory_pressure_settings(pressure);
    webkit_memory_pressure_settings_free(pressure);

    if (config_.ephemeral) {
        network_session_ = webkit_network_session_new_ephemeral();
    } else {
        network_session_ = webkit_network_session_new(nullptr, nullptr);
    }
}

MemoryManager::~MemoryManager() {
    g_clear_object(&network_session_);
    g_clear_object(&web_context_);
}

WebKitSettings* MemoryManager::create_tab_settings(bool js_enabled) const {
    WebKitSettings* settings = webkit_settings_new();

    webkit_settings_set_enable_javascript(settings, js_enabled ? TRUE : FALSE);
    webkit_settings_set_enable_page_cache(settings, config_.enable_page_cache ? TRUE : FALSE);
    webkit_settings_set_enable_dns_prefetching(settings, FALSE);
    webkit_settings_set_enable_webgl(settings, config_.enable_webgl ? TRUE : FALSE);
    webkit_settings_set_enable_media_stream(settings, FALSE);
    webkit_settings_set_enable_smooth_scrolling(settings, FALSE);
    webkit_settings_set_enable_developer_extras(settings, FALSE);
    webkit_settings_set_hardware_acceleration_policy(
        settings,
        WEBKIT_HARDWARE_ACCELERATION_POLICY_ON_DEMAND
    );

    return settings;
}

std::uint64_t MemoryManager::read_self_rss_kb() {
    std::ifstream statm("/proc/self/statm");
    if (!statm.is_open()) {
        return 0;
    }

    std::uint64_t total_pages = 0;
    std::uint64_t resident_pages = 0;
    if (!(statm >> total_pages >> resident_pages)) {
        return 0;
    }

    const long page_size_bytes = sysconf(_SC_PAGESIZE);
    if (page_size_bytes <= 0) {
        return 0;
    }

    return (resident_pages * static_cast<std::uint64_t>(page_size_bytes)) / 1024;
}

}  // namespace noting
