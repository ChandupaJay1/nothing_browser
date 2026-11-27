#pragma once

#include "browser_config.hpp"
#include "memory_manager.hpp"
#include "tab.hpp"

#include <gtk/gtk.h>
#include <memory>
#include <string>
#include <vector>

namespace noting {

/**
 * Main GTK 4 browser window managing tabs, navigation toolbar, per-tab JS toggle,
 * automatic idle tab suspension, and live memory status reporting.
 */
class BrowserWindow {
public:
    BrowserWindow(GtkApplication* app, const BrowserConfig& config);
    ~BrowserWindow();

    BrowserWindow(const BrowserWindow&) = delete;
    BrowserWindow& operator=(const BrowserWindow&) = delete;

    void present();
    BrowserTab* open_tab(const std::string& url, bool switch_to_tab = true);

private:
    BrowserTab* current_tab() const;
    BrowserTab* find_tab_by_container(GtkWidget* container) const;

    void close_tab(BrowserTab* tab);
    void suspend_background_tabs(bool force_all_inactive);
    void sync_toolbar_and_status(BrowserTab* active_override = nullptr);
    void update_status_bar();

    GtkWidget* handle_create_related(
        BrowserTab* source_tab,
        WebKitWebView* parent_view,
        WebKitNavigationAction* action
    );

    static void on_back_clicked(GtkButton* button, gpointer user_data);
    static void on_forward_clicked(GtkButton* button, gpointer user_data);
    static void on_reload_clicked(GtkButton* button, gpointer user_data);
    static void on_url_activate(GtkEntry* entry, gpointer user_data);
    static void on_js_toggled(GtkToggleButton* button, gpointer user_data);
    static void on_sleep_bg_clicked(GtkButton* button, gpointer user_data);
    static void on_new_tab_clicked(GtkButton* button, gpointer user_data);
    static void on_notebook_switch_page(
        GtkNotebook* notebook,
        GtkWidget* page,
        guint page_num,
        gpointer user_data
    );
    static gboolean on_idle_timer(gpointer user_data);
    static void on_window_destroy(GtkWidget* widget, gpointer user_data);

    BrowserConfig config_;
    MemoryManager memory_manager_;

    GtkWidget* window_ = nullptr;
    GtkWidget* back_btn_ = nullptr;
    GtkWidget* forward_btn_ = nullptr;
    GtkWidget* reload_btn_ = nullptr;
    GtkWidget* url_entry_ = nullptr;
    GtkWidget* js_toggle_ = nullptr;
    GtkWidget* progress_bar_ = nullptr;
    GtkWidget* notebook_ = nullptr;
    GtkWidget* status_tabs_label_ = nullptr;
    GtkWidget* status_mem_label_ = nullptr;

    std::vector<std::unique_ptr<BrowserTab>> tabs_;
    guint idle_timer_id_ = 0;
    bool updating_ui_ = false;
};

}  // namespace noting
