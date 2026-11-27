#include "browser_window.hpp"

#include <algorithm>
#include <chrono>
#include <sstream>

namespace noting {

namespace {

std::uint64_t steady_now_seconds() {
    const auto now = std::chrono::steady_clock::now().time_since_epoch();
    return static_cast<std::uint64_t>(
        std::chrono::duration_cast<std::chrono::seconds>(now).count()
    );
}

}  // namespace

BrowserWindow::BrowserWindow(GtkApplication* app, const BrowserConfig& config)
    : config_(config), memory_manager_(config_) {
    window_ = gtk_application_window_new(app);
    gtk_widget_add_css_class(window_, "glass-window");
    gtk_window_set_title(GTK_WINDOW(window_), "Noting Browser");
    gtk_window_set_default_size(GTK_WINDOW(window_), 1160, 760);
    g_signal_connect(window_, "destroy", G_CALLBACK(on_window_destroy), this);

    // Unified minimal Liquid Glass HeaderBar
    GtkWidget* header = gtk_header_bar_new();
    gtk_widget_add_css_class(header, "glass-header");
    gtk_header_bar_set_show_title_buttons(GTK_HEADER_BAR(header), TRUE);
    gtk_window_set_titlebar(GTK_WINDOW(window_), header);

    GtkWidget* nav_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);

    back_btn_ = gtk_button_new_with_label("‹");
    gtk_widget_add_css_class(back_btn_, "glass-btn");
    gtk_widget_set_tooltip_text(back_btn_, "Back");
    g_signal_connect(back_btn_, "clicked", G_CALLBACK(on_back_clicked), this);

    forward_btn_ = gtk_button_new_with_label("›");
    gtk_widget_add_css_class(forward_btn_, "glass-btn");
    gtk_widget_set_tooltip_text(forward_btn_, "Forward");
    g_signal_connect(forward_btn_, "clicked", G_CALLBACK(on_forward_clicked), this);

    reload_btn_ = gtk_button_new_with_label("↻");
    gtk_widget_add_css_class(reload_btn_, "glass-btn");
    gtk_widget_set_tooltip_text(reload_btn_, "Reload / Stop");
    g_signal_connect(reload_btn_, "clicked", G_CALLBACK(on_reload_clicked), this);

    gtk_box_append(GTK_BOX(nav_box), back_btn_);
    gtk_box_append(GTK_BOX(nav_box), forward_btn_);
    gtk_box_append(GTK_BOX(nav_box), reload_btn_);
    gtk_header_bar_pack_start(GTK_HEADER_BAR(header), nav_box);

    url_entry_ = gtk_entry_new();
    gtk_widget_add_css_class(url_entry_, "glass-url");
    gtk_widget_set_size_request(url_entry_, 460, -1);
    gtk_widget_set_hexpand(url_entry_, TRUE);
    gtk_entry_set_placeholder_text(GTK_ENTRY(url_entry_), "Search or enter address");
    g_signal_connect(url_entry_, "activate", G_CALLBACK(on_url_activate), this);
    gtk_header_bar_set_title_widget(GTK_HEADER_BAR(header), url_entry_);

    GtkWidget* actions_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);

    js_toggle_ = gtk_toggle_button_new_with_label("JS");
    gtk_widget_add_css_class(js_toggle_, "glass-pill");
    gtk_widget_set_tooltip_text(js_toggle_, "Toggle JavaScript for this tab");
    g_signal_connect(js_toggle_, "toggled", G_CALLBACK(on_js_toggled), this);

    GtkWidget* sleep_bg_btn = gtk_button_new_with_label("☾ Sleep");
    gtk_widget_add_css_class(sleep_bg_btn, "glass-btn");
    gtk_widget_set_tooltip_text(sleep_bg_btn, "Suspend background tabs now to reclaim RAM");
    g_signal_connect(sleep_bg_btn, "clicked", G_CALLBACK(on_sleep_bg_clicked), this);

    gtk_box_append(GTK_BOX(actions_box), sleep_bg_btn);
    gtk_box_append(GTK_BOX(actions_box), js_toggle_);
    gtk_header_bar_pack_end(GTK_HEADER_BAR(header), actions_box);

    GtkWidget* root = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_window_set_child(GTK_WINDOW(window_), root);

    progress_bar_ = gtk_progress_bar_new();
    gtk_widget_add_css_class(progress_bar_, "glass-progress");
    gtk_widget_set_visible(progress_bar_, FALSE);

    notebook_ = gtk_notebook_new();
    gtk_widget_add_css_class(notebook_, "glass-tabs");
    gtk_notebook_set_scrollable(GTK_NOTEBOOK(notebook_), TRUE);
    gtk_notebook_set_show_border(GTK_NOTEBOOK(notebook_), FALSE);
    gtk_widget_set_hexpand(notebook_, TRUE);
    gtk_widget_set_vexpand(notebook_, TRUE);
    g_signal_connect(notebook_, "switch-page", G_CALLBACK(on_notebook_switch_page), this);

    GtkWidget* new_tab_btn = gtk_button_new_with_label("+");
    gtk_widget_add_css_class(new_tab_btn, "glass-btn");
    gtk_widget_set_tooltip_text(new_tab_btn, "New tab");
    g_signal_connect(new_tab_btn, "clicked", G_CALLBACK(on_new_tab_clicked), this);
    gtk_notebook_set_action_widget(GTK_NOTEBOOK(notebook_), new_tab_btn, GTK_PACK_END);

    // Slim frosted status strip
    GtkWidget* status_bar = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    gtk_widget_add_css_class(status_bar, "glass-status");

    status_tabs_label_ = gtk_label_new("");
    gtk_widget_add_css_class(status_tabs_label_, "glass-status-text");
    gtk_widget_set_hexpand(status_tabs_label_, TRUE);
    gtk_label_set_xalign(GTK_LABEL(status_tabs_label_), 0.0f);

    status_mem_label_ = gtk_label_new("");
    gtk_widget_add_css_class(status_mem_label_, "glass-status-text");
    gtk_label_set_xalign(GTK_LABEL(status_mem_label_), 1.0f);

    gtk_box_append(GTK_BOX(status_bar), status_tabs_label_);
    gtk_box_append(GTK_BOX(status_bar), status_mem_label_);

    gtk_box_append(GTK_BOX(root), progress_bar_);
    gtk_box_append(GTK_BOX(root), notebook_);
    gtk_box_append(GTK_BOX(root), status_bar);

    if (config_.initial_urls.empty()) {
        open_tab(config_.home_url, true);
    } else {
        for (std::size_t i = 0; i < config_.initial_urls.size(); ++i) {
            open_tab(config_.initial_urls[i], i == 0);
        }
    }

    idle_timer_id_ = g_timeout_add_seconds(10, on_idle_timer, this);
    sync_toolbar_and_status();
}

BrowserWindow::~BrowserWindow() {
    if (idle_timer_id_ != 0) {
        g_source_remove(idle_timer_id_);
        idle_timer_id_ = 0;
    }
    tabs_.clear();
}

void BrowserWindow::present() {
    gtk_window_present(GTK_WINDOW(window_));
}

BrowserTab* BrowserWindow::open_tab(const std::string& url, bool switch_to_tab) {
    TabCallbacks callbacks;
    callbacks.on_state_changed = [this](BrowserTab* tab) {
        if (tab == current_tab()) {
            sync_toolbar_and_status(tab);
        } else {
            update_status_bar();
        }
    };
    callbacks.on_close_requested = [this](BrowserTab* tab) {
        close_tab(tab);
    };
    callbacks.on_create_related = [this](BrowserTab* source, WebKitWebView* parent, WebKitNavigationAction* action) {
        return handle_create_related(source, parent, action);
    };

    auto tab = std::make_unique<BrowserTab>(
        config_,
        memory_manager_,
        config_.js_enabled_by_default,
        std::move(callbacks)
    );
    BrowserTab* raw_tab = tab.get();
    tabs_.push_back(std::move(tab));

    const int page_index = gtk_notebook_append_page(
        GTK_NOTEBOOK(notebook_),
        raw_tab->container(),
        raw_tab->tab_label_widget()
    );

    if (switch_to_tab) {
        raw_tab->load_url(url);
        gtk_notebook_set_current_page(GTK_NOTEBOOK(notebook_), page_index);
        sync_toolbar_and_status(raw_tab);
    } else {
        // Keep background tabs suspended until selected when opening multiple tabs at startup.
        raw_tab->load_url(url);
        update_status_bar();
    }

    return raw_tab;
}

BrowserTab* BrowserWindow::current_tab() const {
    if (notebook_ == nullptr) {
        return nullptr;
    }
    const int page_index = gtk_notebook_get_current_page(GTK_NOTEBOOK(notebook_));
    if (page_index < 0) {
        return nullptr;
    }
    GtkWidget* page = gtk_notebook_get_nth_page(GTK_NOTEBOOK(notebook_), page_index);
    return find_tab_by_container(page);
}

BrowserTab* BrowserWindow::find_tab_by_container(GtkWidget* container) const {
    for (const auto& tab : tabs_) {
        if (tab->container() == container) {
            return tab.get();
        }
    }
    return nullptr;
}

void BrowserWindow::close_tab(BrowserTab* tab) {
    if (tab == nullptr) {
        return;
    }

    const int page_index = gtk_notebook_page_num(GTK_NOTEBOOK(notebook_), tab->container());
    if (page_index >= 0) {
        gtk_notebook_remove_page(GTK_NOTEBOOK(notebook_), page_index);
    }

    auto it = std::find_if(tabs_.begin(), tabs_.end(), [tab](const std::unique_ptr<BrowserTab>& item) {
        return item.get() == tab;
    });
    if (it != tabs_.end()) {
        tabs_.erase(it);
    }

    if (tabs_.empty()) {
        gtk_window_close(GTK_WINDOW(window_));
        return;
    }

    sync_toolbar_and_status();
}

void BrowserWindow::suspend_background_tabs(bool force_all_inactive) {
    BrowserTab* active = current_tab();
    const std::uint64_t now = steady_now_seconds();

    for (const auto& tab : tabs_) {
        const bool is_active = (tab.get() == active);
        if (force_all_inactive) {
            if (!is_active && !tab->is_suspended() && !tab->is_loading()) {
                tab->suspend("Tab suspended manually to save memory");
            }
            continue;
        }

        const std::uint64_t idle_secs =
            (now >= tab->last_active_epoch_sec()) ? (now - tab->last_active_epoch_sec()) : 0;
        if (should_suspend_tab(
                is_active,
                tab->is_suspended(),
                tab->is_loading(),
                idle_secs,
                config_.idle_timeout_seconds)) {
            tab->suspend("Tab auto-suspended after inactivity");
        }
    }

    update_status_bar();
}

void BrowserWindow::sync_toolbar_and_status(BrowserTab* active_override) {
    BrowserTab* tab = active_override != nullptr ? active_override : current_tab();
    updating_ui_ = true;

    if (tab != nullptr) {
        gtk_editable_set_text(GTK_EDITABLE(url_entry_), tab->url().c_str());
        gtk_widget_set_sensitive(back_btn_, tab->can_go_back() ? TRUE : FALSE);
        gtk_widget_set_sensitive(forward_btn_, tab->can_go_forward() ? TRUE : FALSE);
        gtk_button_set_label(GTK_BUTTON(reload_btn_), tab->is_loading() ? "✕" : "↻");

        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(js_toggle_), tab->is_js_enabled() ? TRUE : FALSE);
        gtk_button_set_label(
            GTK_BUTTON(js_toggle_),
            tab->is_js_enabled() ? "JS: ON" : "JS: OFF"
        );

        if (tab->is_loading()) {
            gtk_widget_set_visible(progress_bar_, TRUE);
            gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(progress_bar_), tab->load_progress());
        } else {
            gtk_widget_set_visible(progress_bar_, FALSE);
        }

        const std::string title = tab->title().empty() ? "Noting Browser" : tab->title() + " — Noting Browser";
        gtk_window_set_title(GTK_WINDOW(window_), title.c_str());
    }

    updating_ui_ = false;
    update_status_bar();
}

void BrowserWindow::update_status_bar() {
    std::size_t active_count = 0;
    std::size_t suspended_count = 0;
    for (const auto& tab : tabs_) {
        if (tab->is_suspended()) {
            ++suspended_count;
        } else {
            ++active_count;
        }
    }

    std::ostringstream tabs_oss;
    tabs_oss << tabs_.size() << (tabs_.size() == 1 ? " tab" : " tabs")
             << "  ·  " << active_count << " active"
             << "  ·  " << suspended_count << " sleeping";
    gtk_label_set_text(GTK_LABEL(status_tabs_label_), tabs_oss.str().c_str());

    const std::uint64_t rss_kb = MemoryManager::read_self_rss_kb();
    std::ostringstream mem_oss;
    if (rss_kb > 0) {
        mem_oss << "UI RSS " << format_memory_kb(rss_kb) << "  ·  ";
    }
    mem_oss << "Cap " << config_.memory_limit_mb << " MB"
            << "  ·  Minimal Cache"
            << (config_.ephemeral ? "  ·  Private" : "");
    gtk_label_set_text(GTK_LABEL(status_mem_label_), mem_oss.str().c_str());
}

GtkWidget* BrowserWindow::handle_create_related(
    BrowserTab* source_tab,
    WebKitWebView* parent_view,
    WebKitNavigationAction* /*action*/
) {
    TabCallbacks callbacks;
    callbacks.on_state_changed = [this](BrowserTab* tab) {
        if (tab == current_tab()) {
            sync_toolbar_and_status(tab);
        } else {
            update_status_bar();
        }
    };
    callbacks.on_close_requested = [this](BrowserTab* tab) {
        close_tab(tab);
    };
    callbacks.on_create_related = [this](BrowserTab* src, WebKitWebView* parent, WebKitNavigationAction* act) {
        return handle_create_related(src, parent, act);
    };

    const bool js_flag = source_tab != nullptr ? source_tab->is_js_enabled() : config_.js_enabled_by_default;
    auto tab = std::make_unique<BrowserTab>(config_, memory_manager_, js_flag, std::move(callbacks));
    BrowserTab* raw_tab = tab.get();
    tabs_.push_back(std::move(tab));

    GtkWidget* related = raw_tab->attach_related_web_view(parent_view);
    const int page_index = gtk_notebook_append_page(
        GTK_NOTEBOOK(notebook_),
        raw_tab->container(),
        raw_tab->tab_label_widget()
    );
    gtk_notebook_set_current_page(GTK_NOTEBOOK(notebook_), page_index);
    sync_toolbar_and_status(raw_tab);
    return related;
}

void BrowserWindow::on_back_clicked(GtkButton* /*button*/, gpointer user_data) {
    auto* self = static_cast<BrowserWindow*>(user_data);
    if (auto* tab = self->current_tab()) {
        tab->go_back();
    }
}

void BrowserWindow::on_forward_clicked(GtkButton* /*button*/, gpointer user_data) {
    auto* self = static_cast<BrowserWindow*>(user_data);
    if (auto* tab = self->current_tab()) {
        tab->go_forward();
    }
}

void BrowserWindow::on_reload_clicked(GtkButton* /*button*/, gpointer user_data) {
    auto* self = static_cast<BrowserWindow*>(user_data);
    if (auto* tab = self->current_tab()) {
        tab->reload_or_stop();
    }
}

void BrowserWindow::on_url_activate(GtkEntry* entry, gpointer user_data) {
    auto* self = static_cast<BrowserWindow*>(user_data);
    const char* raw = gtk_editable_get_text(GTK_EDITABLE(entry));
    const std::string url = normalize_url(raw != nullptr ? raw : "");
    if (auto* tab = self->current_tab()) {
        tab->load_url(url);
    }
}

void BrowserWindow::on_js_toggled(GtkToggleButton* button, gpointer user_data) {
    auto* self = static_cast<BrowserWindow*>(user_data);
    if (self->updating_ui_) {
        return;
    }
    const bool enabled = gtk_toggle_button_get_active(button) == TRUE;
    if (auto* tab = self->current_tab()) {
        tab->set_javascript_enabled(enabled);
    }
    self->sync_toolbar_and_status();
}

void BrowserWindow::on_sleep_bg_clicked(GtkButton* /*button*/, gpointer user_data) {
    auto* self = static_cast<BrowserWindow*>(user_data);
    self->suspend_background_tabs(true);
}

void BrowserWindow::on_new_tab_clicked(GtkButton* /*button*/, gpointer user_data) {
    auto* self = static_cast<BrowserWindow*>(user_data);
    self->open_tab(self->config_.home_url, true);
}

void BrowserWindow::on_notebook_switch_page(
    GtkNotebook* /*notebook*/,
    GtkWidget* page,
    guint /*page_num*/,
    gpointer user_data
) {
    auto* self = static_cast<BrowserWindow*>(user_data);
    BrowserTab* tab = self->find_tab_by_container(page);
    if (tab == nullptr) {
        return;
    }

    tab->touch_activity();
    if (tab->is_suspended()) {
        tab->resume();
    }
    self->sync_toolbar_and_status(tab);
}

gboolean BrowserWindow::on_idle_timer(gpointer user_data) {
    auto* self = static_cast<BrowserWindow*>(user_data);
    self->suspend_background_tabs(false);
    return G_SOURCE_CONTINUE;
}

void BrowserWindow::on_window_destroy(GtkWidget* /*widget*/, gpointer user_data) {
    auto* self = static_cast<BrowserWindow*>(user_data);
    delete self;
}

}  // namespace noting
