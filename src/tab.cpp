#include "tab.hpp"

#include <chrono>
#include <sstream>

namespace noting {

BrowserTab::BrowserTab(
    const BrowserConfig& config,
    const MemoryManager& memory_manager,
    bool js_enabled,
    TabCallbacks callbacks
)
    : config_(config),
      memory_manager_(memory_manager),
      callbacks_(std::move(callbacks)),
      url_(config.home_url),
      js_enabled_(js_enabled),
      last_active_epoch_sec_(now_epoch_seconds()) {
    container_ = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    g_object_ref_sink(container_);
    gtk_widget_set_hexpand(container_, TRUE);
    gtk_widget_set_vexpand(container_, TRUE);

    tab_label_box_ = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    tab_title_label_ = gtk_label_new("New Tab");
    gtk_label_set_ellipsize(GTK_LABEL(tab_title_label_), PANGO_ELLIPSIZE_END);
    gtk_label_set_max_width_chars(GTK_LABEL(tab_title_label_), 22);

    GtkWidget* close_btn = gtk_button_new_with_label("×");
    gtk_widget_add_css_class(close_btn, "tab-close-btn");
    gtk_widget_set_tooltip_text(close_btn, "Close tab");
    g_signal_connect(close_btn, "clicked", G_CALLBACK(on_close_button_clicked), this);

    gtk_box_append(GTK_BOX(tab_label_box_), tab_title_label_);
    gtk_box_append(GTK_BOX(tab_label_box_), close_btn);

    update_tab_label();
}

BrowserTab::~BrowserTab() {
    destroy_web_view(true);
    hide_placeholder();
    g_clear_object(&container_);
}

std::uint64_t BrowserTab::now_epoch_seconds() {
    const auto now = std::chrono::steady_clock::now().time_since_epoch();
    return static_cast<std::uint64_t>(
        std::chrono::duration_cast<std::chrono::seconds>(now).count()
    );
}

void BrowserTab::touch_activity() {
    last_active_epoch_sec_ = now_epoch_seconds();
}

void BrowserTab::load_url(const std::string& url) {
    url_ = url.empty() ? config_.home_url : url;
    touch_activity();

    if (suspended_ || web_view_ == nullptr) {
        resume();
        return;
    }

    if (url_ == "about:home") {
        load_home_page();
    } else {
        webkit_web_view_load_uri(web_view_, url_.c_str());
    }

    update_tab_label();
    if (callbacks_.on_state_changed) {
        callbacks_.on_state_changed(this);
    }
}

void BrowserTab::suspend(const std::string& reason_label) {
    if (suspended_ && web_view_ == nullptr) {
        return;
    }

    if (web_view_ != nullptr) {
        const char* current_uri = webkit_web_view_get_uri(web_view_);
        if (current_uri != nullptr && *current_uri != '\0') {
            url_ = current_uri;
        }
        const char* current_title = webkit_web_view_get_title(web_view_);
        if (current_title != nullptr && *current_title != '\0') {
            title_ = current_title;
        }
    }

    destroy_web_view(true);
    suspended_ = true;
    loading_ = false;
    load_progress_ = 0.0;

    show_placeholder(reason_label);
    update_tab_label();

    if (callbacks_.on_state_changed) {
        callbacks_.on_state_changed(this);
    }
}

void BrowserTab::resume() {
    if (!suspended_ && web_view_ != nullptr) {
        return;
    }

    hide_placeholder();
    create_web_view(nullptr);
    suspended_ = false;
    touch_activity();

    if (url_ == "about:home") {
        load_home_page();
    } else {
        webkit_web_view_load_uri(web_view_, url_.c_str());
    }

    update_tab_label();
    if (callbacks_.on_state_changed) {
        callbacks_.on_state_changed(this);
    }
}

GtkWidget* BrowserTab::attach_related_web_view(WebKitWebView* parent_view) {
    hide_placeholder();
    destroy_web_view(true);
    create_web_view(parent_view);
    suspended_ = false;
    touch_activity();
    update_tab_label();
    return GTK_WIDGET(web_view_);
}

void BrowserTab::set_javascript_enabled(bool enabled) {
    js_enabled_ = enabled;
    if (web_view_ != nullptr) {
        WebKitSettings* settings = webkit_web_view_get_settings(web_view_);
        webkit_settings_set_enable_javascript(settings, js_enabled_ ? TRUE : FALSE);
        // Reload so the updated JS policy takes effect immediately on the current page.
        if (url_ != "about:home") {
            webkit_web_view_reload(web_view_);
        }
    }
    if (callbacks_.on_state_changed) {
        callbacks_.on_state_changed(this);
    }
}

void BrowserTab::go_back() {
    touch_activity();
    if (web_view_ != nullptr && webkit_web_view_can_go_back(web_view_)) {
        webkit_web_view_go_back(web_view_);
    }
}

void BrowserTab::go_forward() {
    touch_activity();
    if (web_view_ != nullptr && webkit_web_view_can_go_forward(web_view_)) {
        webkit_web_view_go_forward(web_view_);
    }
}

void BrowserTab::reload_or_stop() {
    touch_activity();
    if (suspended_ || web_view_ == nullptr) {
        resume();
        return;
    }
    if (loading_) {
        webkit_web_view_stop_loading(web_view_);
    } else if (url_ == "about:home") {
        load_home_page();
    } else {
        webkit_web_view_reload(web_view_);
    }
}

bool BrowserTab::can_go_back() const {
    return web_view_ != nullptr && webkit_web_view_can_go_back(web_view_);
}

bool BrowserTab::can_go_forward() const {
    return web_view_ != nullptr && webkit_web_view_can_go_forward(web_view_);
}

void BrowserTab::create_web_view(WebKitWebView* related_view) {
    WebKitSettings* settings = memory_manager_.create_tab_settings(js_enabled_);

    if (related_view != nullptr) {
        web_view_ = WEBKIT_WEB_VIEW(g_object_new(
            WEBKIT_TYPE_WEB_VIEW,
            "related-view", related_view,
            "settings", settings,
            nullptr
        ));
    } else {
        web_view_ = WEBKIT_WEB_VIEW(g_object_new(
            WEBKIT_TYPE_WEB_VIEW,
            "web-context", memory_manager_.web_context(),
            "network-session", memory_manager_.network_session(),
            "settings", settings,
            nullptr
        ));
    }

    g_object_unref(settings);

    gtk_widget_set_hexpand(GTK_WIDGET(web_view_), TRUE);
    gtk_widget_set_vexpand(GTK_WIDGET(web_view_), TRUE);
    gtk_box_append(GTK_BOX(container_), GTK_WIDGET(web_view_));

    connect_web_view_signals();
}

void BrowserTab::destroy_web_view(bool terminate_process) {
    if (web_view_ == nullptr) {
        return;
    }

    g_signal_handlers_disconnect_by_data(web_view_, this);

    if (terminate_process) {
        webkit_web_view_terminate_web_process(web_view_);
    }

    gtk_box_remove(GTK_BOX(container_), GTK_WIDGET(web_view_));
    web_view_ = nullptr;
}

void BrowserTab::show_placeholder(const std::string& reason_label) {
    hide_placeholder();

    placeholder_box_ = gtk_box_new(GTK_ORIENTATION_VERTICAL, 14);
    gtk_widget_add_css_class(placeholder_box_, "suspended-card");
    gtk_widget_set_hexpand(placeholder_box_, TRUE);
    gtk_widget_set_vexpand(placeholder_box_, TRUE);
    gtk_widget_set_halign(placeholder_box_, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(placeholder_box_, GTK_ALIGN_CENTER);

    GtkWidget* heading = gtk_label_new(reason_label.c_str());
    gtk_widget_add_css_class(heading, "suspended-title");
    GtkWidget* url_label = gtk_label_new(url_.c_str());
    gtk_widget_add_css_class(url_label, "suspended-url");
    gtk_label_set_ellipsize(GTK_LABEL(url_label), PANGO_ELLIPSIZE_MIDDLE);
    gtk_label_set_max_width_chars(GTK_LABEL(url_label), 64);

    GtkWidget* wake_btn = gtk_button_new_with_label("↻  Wake Tab");
    gtk_widget_add_css_class(wake_btn, "glass-btn");
    gtk_widget_set_halign(wake_btn, GTK_ALIGN_CENTER);
    g_signal_connect(wake_btn, "clicked", G_CALLBACK(on_wake_button_clicked), this);

    gtk_box_append(GTK_BOX(placeholder_box_), heading);
    gtk_box_append(GTK_BOX(placeholder_box_), url_label);
    gtk_box_append(GTK_BOX(placeholder_box_), wake_btn);
    gtk_box_append(GTK_BOX(container_), placeholder_box_);
}

void BrowserTab::hide_placeholder() {
    if (placeholder_box_ == nullptr) {
        return;
    }
    gtk_box_remove(GTK_BOX(container_), placeholder_box_);
    placeholder_box_ = nullptr;
}

void BrowserTab::load_home_page() {
    if (web_view_ == nullptr) {
        return;
    }

    std::ostringstream html;
    html << "<!doctype html><html><head><meta charset=\"utf-8\">"
         << "<title>Noting Browser</title>"
         << "<style>"
         << "*{box-sizing:border-box;}"
         << "body{margin:0;min-height:100vh;display:flex;align-items:center;justify-content:center;"
         << "font-family:system-ui,-apple-system,sans-serif;color:#f1f5f9;"
         << "background:radial-gradient(circle at 20% 20%,rgba(56,189,248,.22),transparent 42%),"
         << "radial-gradient(circle at 80% 25%,rgba(129,140,248,.24),transparent 45%),"
         << "radial-gradient(circle at 50% 85%,rgba(45,212,191,.14),transparent 45%),"
         << "linear-gradient(160deg,#080c15 0%,#0d1424 100%);}"
         << ".glass{width:min(620px,90vw);padding:34px 36px;border-radius:26px;"
         << "background:linear-gradient(145deg,rgba(255,255,255,.12),rgba(255,255,255,.04));"
         << "backdrop-filter:blur(24px) saturate(160%);"
         << "-webkit-backdrop-filter:blur(24px) saturate(160%);"
         << "border:1px solid rgba(255,255,255,.18);"
         << "box-shadow:inset 0 1px 0 rgba(255,255,255,.28),0 24px 60px rgba(0,0,0,.5);}"
         << "h1{margin:0 0 6px;font-size:1.65rem;font-weight:600;letter-spacing:-0.02em;}"
         << ".meta{color:rgba(203,213,225,.75);font-size:0.86rem;margin-bottom:22px;}"
         << "form{display:flex;gap:10px;margin-bottom:22px;}"
         << "input[type=text]{flex:1;padding:11px 18px;border-radius:999px;font-size:0.95rem;color:#f8fafc;"
         << "background:rgba(255,255,255,.08);border:1px solid rgba(255,255,255,.18);outline:none;"
         << "box-shadow:inset 0 1px 0 rgba(255,255,255,.2);}"
         << "input[type=text]:focus{border-color:rgba(125,211,252,.65);background:rgba(255,255,255,.12);}"
         << "button{padding:11px 20px;border-radius:999px;border:1px solid rgba(125,211,252,.4);"
         << "background:linear-gradient(135deg,rgba(56,189,248,.35),rgba(99,102,241,.28));"
         << "color:#f0f9ff;font-weight:600;cursor:pointer;}"
         << ".links{display:flex;flex-wrap:wrap;gap:10px;}"
         << ".pill{padding:8px 15px;border-radius:999px;font-size:0.86rem;color:#e2e8f0;text-decoration:none;"
         << "background:rgba(255,255,255,.07);border:1px solid rgba(255,255,255,.13);"
         << "box-shadow:inset 0 1px 0 rgba(255,255,255,.18);}"
         << ".pill:hover{background:rgba(255,255,255,.15);border-color:rgba(255,255,255,.26);}"
         << "</style></head><body>"
         << "<main class=\"glass\">"
         << "<h1>Noting Browser</h1>"
         << "<div class=\"meta\">Liquid Glass WebKitGTK 6.0 &bull; Cap "
         << config_.memory_limit_mb << " MB &bull; Auto-sleep "
         << (config_.idle_timeout_seconds == 0 ? "Off" : std::to_string(config_.idle_timeout_seconds) + "s")
         << " &bull; JS " << (js_enabled_ ? "ON" : "OFF") << "</div>"
         << "<form action=\"https://lite.duckduckgo.com/lite/\" method=\"get\">"
         << "<input type=\"text\" name=\"q\" placeholder=\"Search privately with DuckDuckGo Lite...\" autofocus>"
         << "<button type=\"submit\">Go</button>"
         << "</form>"
         << "<div class=\"links\">"
         << "<a class=\"pill\" href=\"https://lite.duckduckgo.com/lite/\">DuckDuckGo Lite</a>"
         << "<a class=\"pill\" href=\"https://en.m.wikipedia.org/\">Wikipedia</a>"
         << "<a class=\"pill\" href=\"https://news.ycombinator.com/\">Hacker News</a>"
         << "<a class=\"pill\" href=\"https://example.com/\">Example</a>"
         << "</div></main></body></html>";

    title_ = "Home";
    webkit_web_view_load_html(web_view_, html.str().c_str(), "about:home");
}

void BrowserTab::update_tab_label() {
    std::string display = title_.empty() ? url_ : title_;
    if (display.empty()) {
        display = "New Tab";
    }
    if (suspended_) {
        display = "☾ " + display;
        gtk_widget_add_css_class(tab_title_label_, "tab-sleeping");
    } else {
        gtk_widget_remove_css_class(tab_title_label_, "tab-sleeping");
    }
    gtk_label_set_text(GTK_LABEL(tab_title_label_), display.c_str());
}

void BrowserTab::connect_web_view_signals() {
    g_signal_connect(web_view_, "notify::title", G_CALLBACK(on_title_changed), this);
    g_signal_connect(web_view_, "notify::uri", G_CALLBACK(on_uri_changed), this);
    g_signal_connect(web_view_, "notify::estimated-load-progress", G_CALLBACK(on_progress_changed), this);
    g_signal_connect(web_view_, "load-changed", G_CALLBACK(on_load_changed), this);
    g_signal_connect(web_view_, "web-process-terminated", G_CALLBACK(on_web_process_terminated), this);
    g_signal_connect(web_view_, "create", G_CALLBACK(on_create_signal), this);
}

void BrowserTab::on_title_changed(GObject* /*object*/, GParamSpec* /*pspec*/, gpointer user_data) {
    auto* self = static_cast<BrowserTab*>(user_data);
    if (self->web_view_ == nullptr) {
        return;
    }
    const char* new_title = webkit_web_view_get_title(self->web_view_);
    if (new_title != nullptr && *new_title != '\0') {
        self->title_ = new_title;
        self->update_tab_label();
        if (self->callbacks_.on_state_changed) {
            self->callbacks_.on_state_changed(self);
        }
    }
}

void BrowserTab::on_uri_changed(GObject* /*object*/, GParamSpec* /*pspec*/, gpointer user_data) {
    auto* self = static_cast<BrowserTab*>(user_data);
    if (self->web_view_ == nullptr) {
        return;
    }
    const char* new_uri = webkit_web_view_get_uri(self->web_view_);
    if (new_uri != nullptr && *new_uri != '\0') {
        self->url_ = new_uri;
        if (self->callbacks_.on_state_changed) {
            self->callbacks_.on_state_changed(self);
        }
    }
}

void BrowserTab::on_progress_changed(GObject* /*object*/, GParamSpec* /*pspec*/, gpointer user_data) {
    auto* self = static_cast<BrowserTab*>(user_data);
    if (self->web_view_ == nullptr) {
        return;
    }
    self->load_progress_ = webkit_web_view_get_estimated_load_progress(self->web_view_);
    if (self->callbacks_.on_state_changed) {
        self->callbacks_.on_state_changed(self);
    }
}

void BrowserTab::on_load_changed(WebKitWebView* /*view*/, WebKitLoadEvent event, gpointer user_data) {
    auto* self = static_cast<BrowserTab*>(user_data);
    self->loading_ = (event != WEBKIT_LOAD_FINISHED);
    if (event == WEBKIT_LOAD_FINISHED) {
        self->load_progress_ = 1.0;
    }
    if (self->callbacks_.on_state_changed) {
        self->callbacks_.on_state_changed(self);
    }
}

void BrowserTab::on_web_process_terminated(
    WebKitWebView* /*view*/,
    WebKitWebProcessTerminationReason reason,
    gpointer user_data
) {
    auto* self = static_cast<BrowserTab*>(user_data);
    if (reason == WEBKIT_WEB_PROCESS_TERMINATED_BY_API) {
        return;
    }
    const std::string message =
        (reason == WEBKIT_WEB_PROCESS_EXCEEDED_MEMORY_LIMIT)
            ? "Tab stopped: exceeded memory limit"
            : "Web process stopped unexpectedly";
    self->suspend(message);
}

GtkWidget* BrowserTab::on_create_signal(
    WebKitWebView* view,
    WebKitNavigationAction* action,
    gpointer user_data
) {
    auto* self = static_cast<BrowserTab*>(user_data);
    if (self->callbacks_.on_create_related) {
        return self->callbacks_.on_create_related(self, view, action);
    }
    return nullptr;
}

void BrowserTab::on_close_button_clicked(GtkButton* /*button*/, gpointer user_data) {
    auto* self = static_cast<BrowserTab*>(user_data);
    if (self->callbacks_.on_close_requested) {
        self->callbacks_.on_close_requested(self);
    }
}

void BrowserTab::on_wake_button_clicked(GtkButton* /*button*/, gpointer user_data) {
    auto* self = static_cast<BrowserTab*>(user_data);
    self->resume();
}

}  // namespace noting
