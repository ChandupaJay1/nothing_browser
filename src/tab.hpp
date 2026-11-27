#pragma once

#include "browser_config.hpp"
#include "memory_manager.hpp"

#include <cstdint>
#include <functional>
#include <gtk/gtk.h>
#include <string>
#include <webkit/webkit.h>

namespace noting {

struct TabCallbacks {
    std::function<void(class BrowserTab*)> on_state_changed;
    std::function<void(class BrowserTab*)> on_close_requested;
    std::function<GtkWidget*(class BrowserTab*, WebKitWebView*, WebKitNavigationAction*)> on_create_related;
};

/**
 * Represents a single browser tab that can suspend its WebKitWebView and
 * terminate its WebProcess when idle to reclaim RAM, then wake lazily on demand.
 */
class BrowserTab {
public:
    BrowserTab(
        const BrowserConfig& config,
        const MemoryManager& memory_manager,
        bool js_enabled,
        TabCallbacks callbacks
    );
    ~BrowserTab();

    BrowserTab(const BrowserTab&) = delete;
    BrowserTab& operator=(const BrowserTab&) = delete;

    GtkWidget* container() const { return container_; }
    GtkWidget* tab_label_widget() const { return tab_label_box_; }
    WebKitWebView* web_view() const { return web_view_; }

    const std::string& url() const { return url_; }
    const std::string& title() const { return title_; }
    bool is_suspended() const { return suspended_; }
    bool is_loading() const { return loading_; }
    bool is_js_enabled() const { return js_enabled_; }
    double load_progress() const { return load_progress_; }
    std::uint64_t last_active_epoch_sec() const { return last_active_epoch_sec_; }

    void touch_activity();
    void load_url(const std::string& url);
    void suspend(const std::string& reason_label = "Tab suspended to save memory");
    void resume();

    /**
     * Creates a WebKitWebView linked to an existing view (used for target="_blank" / window.open).
     */
    GtkWidget* attach_related_web_view(WebKitWebView* parent_view);

    void set_javascript_enabled(bool enabled);
    void go_back();
    void go_forward();
    void reload_or_stop();
    bool can_go_back() const;
    bool can_go_forward() const;

private:
    void create_web_view(WebKitWebView* related_view);
    void destroy_web_view(bool terminate_process);
    void show_placeholder(const std::string& reason_label);
    void hide_placeholder();
    void load_home_page();
    void update_tab_label();
    void connect_web_view_signals();

    static std::uint64_t now_epoch_seconds();

    static void on_title_changed(GObject* object, GParamSpec* pspec, gpointer user_data);
    static void on_uri_changed(GObject* object, GParamSpec* pspec, gpointer user_data);
    static void on_progress_changed(GObject* object, GParamSpec* pspec, gpointer user_data);
    static void on_load_changed(WebKitWebView* view, WebKitLoadEvent event, gpointer user_data);
    static void on_web_process_terminated(
        WebKitWebView* view,
        WebKitWebProcessTerminationReason reason,
        gpointer user_data
    );
    static GtkWidget* on_create_signal(
        WebKitWebView* view,
        WebKitNavigationAction* action,
        gpointer user_data
    );
    static void on_close_button_clicked(GtkButton* button, gpointer user_data);
    static void on_wake_button_clicked(GtkButton* button, gpointer user_data);

    const BrowserConfig& config_;
    const MemoryManager& memory_manager_;
    TabCallbacks callbacks_;

    std::string url_;
    std::string title_ = "New Tab";
    bool js_enabled_ = true;
    bool suspended_ = true;
    bool loading_ = false;
    double load_progress_ = 0.0;
    std::uint64_t last_active_epoch_sec_ = 0;

    GtkWidget* container_ = nullptr;
    GtkWidget* tab_label_box_ = nullptr;
    GtkWidget* tab_title_label_ = nullptr;
    GtkWidget* placeholder_box_ = nullptr;
    WebKitWebView* web_view_ = nullptr;
};

}  // namespace noting
