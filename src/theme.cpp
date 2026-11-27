#include "theme.hpp"

#include <gtk/gtk.h>

namespace noting {

namespace {

constexpr const char* kLiquidGlassCss = R"CSS(
window.glass-window {
    background-color: #090d16;
    background-image:
        radial-gradient(circle at 18% 0%, rgba(56, 189, 248, 0.16), transparent 45%),
        radial-gradient(circle at 85% 5%, rgba(129, 140, 248, 0.15), transparent 42%),
        linear-gradient(180deg, #0d1321 0%, #080b12 100%);
    color: #eef2f8;
}

headerbar.glass-header {
    background-color: transparent;
    background-image: linear-gradient(
        180deg,
        rgba(255, 255, 255, 0.08) 0%,
        rgba(255, 255, 255, 0.03) 100%
    );
    border-bottom: 1px solid rgba(255, 255, 255, 0.10);
    box-shadow: inset 0 1px 0 rgba(255, 255, 255, 0.16);
    padding: 6px 10px;
    min-height: 46px;
}

button.glass-btn {
    background-color: transparent;
    background-image: linear-gradient(
        145deg,
        rgba(255, 255, 255, 0.12) 0%,
        rgba(255, 255, 255, 0.04) 100%
    );
    color: rgba(241, 245, 249, 0.92);
    border: 1px solid rgba(255, 255, 255, 0.14);
    border-radius: 999px;
    box-shadow:
        inset 0 1px 0 rgba(255, 255, 255, 0.22),
        0 2px 8px rgba(0, 0, 0, 0.25);
    padding: 4px 12px;
    min-height: 28px;
    min-width: 28px;
    font-size: 13px;
    font-weight: 500;
    transition: all 150ms ease;
}

button.glass-btn:hover {
    background-image: linear-gradient(
        145deg,
        rgba(255, 255, 255, 0.20) 0%,
        rgba(255, 255, 255, 0.08) 100%
    );
    border-color: rgba(255, 255, 255, 0.26);
    color: #ffffff;
}

button.glass-btn:active {
    background-image: linear-gradient(
        145deg,
        rgba(255, 255, 255, 0.07) 0%,
        rgba(255, 255, 255, 0.14) 100%
    );
}

button.glass-btn:disabled {
    opacity: 0.35;
    box-shadow: none;
}

togglebutton.glass-pill {
    background-color: transparent;
    background-image: linear-gradient(
        145deg,
        rgba(255, 255, 255, 0.09) 0%,
        rgba(255, 255, 255, 0.03) 100%
    );
    color: rgba(203, 213, 225, 0.78);
    border: 1px solid rgba(255, 255, 255, 0.13);
    border-radius: 999px;
    box-shadow: inset 0 1px 0 rgba(255, 255, 255, 0.16);
    padding: 4px 12px;
    min-height: 28px;
    font-size: 12px;
    font-weight: 600;
    transition: all 150ms ease;
}

togglebutton.glass-pill:checked {
    background-image: linear-gradient(
        135deg,
        rgba(56, 189, 248, 0.32) 0%,
        rgba(99, 102, 241, 0.22) 100%
    );
    color: #e0f2fe;
    border-color: rgba(125, 211, 252, 0.45);
    box-shadow:
        inset 0 1px 0 rgba(255, 255, 255, 0.30),
        0 0 12px rgba(56, 189, 248, 0.22);
}

entry.glass-url {
    background-color: transparent;
    background-image: linear-gradient(
        180deg,
        rgba(255, 255, 255, 0.10) 0%,
        rgba(255, 255, 255, 0.05) 100%
    );
    color: #f8fafc;
    caret-color: #7dd3fc;
    border: 1px solid rgba(255, 255, 255, 0.16);
    border-radius: 999px;
    box-shadow:
        inset 0 1px 0 rgba(255, 255, 255, 0.22),
        0 4px 16px rgba(0, 0, 0, 0.28);
    padding: 5px 16px;
    min-height: 30px;
    font-size: 13px;
    transition: all 160ms ease;
}

entry.glass-url:focus-within {
    background-image: linear-gradient(
        180deg,
        rgba(255, 255, 255, 0.15) 0%,
        rgba(255, 255, 255, 0.07) 100%
    );
    border-color: rgba(125, 211, 252, 0.55);
    box-shadow:
        inset 0 1px 0 rgba(255, 255, 255, 0.32),
        0 0 0 2px rgba(56, 189, 248, 0.18),
        0 6px 20px rgba(0, 0, 0, 0.35);
}

progressbar.glass-progress {
    min-height: 2px;
    background-color: transparent;
}

progressbar.glass-progress > trough {
    min-height: 2px;
    background-color: rgba(255, 255, 255, 0.04);
    border: none;
}

progressbar.glass-progress > trough > progress {
    min-height: 2px;
    border-radius: 999px;
    background-image: linear-gradient(90deg, #38bdf8, #818cf8);
    box-shadow: 0 0 8px rgba(56, 189, 248, 0.55);
}

notebook.glass-tabs {
    background-color: transparent;
    border: none;
}

notebook.glass-tabs > header.top {
    background-color: transparent;
    background-image: linear-gradient(
        180deg,
        rgba(255, 255, 255, 0.03) 0%,
        rgba(255, 255, 255, 0.01) 100%
    );
    border-bottom: 1px solid rgba(255, 255, 255, 0.08);
    padding: 5px 8px 4px 8px;
}

notebook.glass-tabs > header > tabs > tab {
    background-color: transparent;
    background-image: linear-gradient(
        180deg,
        rgba(255, 255, 255, 0.04) 0%,
        rgba(255, 255, 255, 0.01) 100%
    );
    color: rgba(148, 163, 184, 0.88);
    border: 1px solid rgba(255, 255, 255, 0.07);
    border-radius: 11px;
    box-shadow: none;
    margin: 0 3px;
    padding: 4px 10px;
    min-height: 26px;
    font-size: 12px;
    transition: all 140ms ease;
}

notebook.glass-tabs > header > tabs > tab:hover {
    background-image: linear-gradient(
        180deg,
        rgba(255, 255, 255, 0.10) 0%,
        rgba(255, 255, 255, 0.04) 100%
    );
    color: #e2e8f0;
    border-color: rgba(255, 255, 255, 0.14);
}

notebook.glass-tabs > header > tabs > tab:checked {
    background-image: linear-gradient(
        150deg,
        rgba(255, 255, 255, 0.16) 0%,
        rgba(148, 163, 184, 0.07) 100%
    );
    color: #ffffff;
    border-color: rgba(255, 255, 255, 0.22);
    box-shadow:
        inset 0 1px 0 rgba(255, 255, 255, 0.30),
        0 3px 10px rgba(0, 0, 0, 0.25);
}

button.tab-close-btn {
    background-color: transparent;
    background-image: none;
    border: none;
    border-radius: 999px;
    box-shadow: none;
    color: rgba(148, 163, 184, 0.8);
    padding: 0 4px;
    min-width: 18px;
    min-height: 18px;
    font-size: 12px;
}

button.tab-close-btn:hover {
    background-color: rgba(255, 255, 255, 0.16);
    color: #ffffff;
}

label.tab-sleeping {
    opacity: 0.62;
    font-style: italic;
}

box.glass-status {
    background-color: transparent;
    background-image: linear-gradient(
        180deg,
        rgba(255, 255, 255, 0.02) 0%,
        rgba(255, 255, 255, 0.05) 100%
    );
    border-top: 1px solid rgba(255, 255, 255, 0.08);
    padding: 4px 12px;
}

label.glass-status-text {
    color: rgba(203, 213, 225, 0.72);
    font-size: 11px;
    font-weight: 500;
}

box.suspended-card {
    background-color: transparent;
    background-image: linear-gradient(
        145deg,
        rgba(255, 255, 255, 0.11) 0%,
        rgba(255, 255, 255, 0.03) 100%
    );
    border: 1px solid rgba(255, 255, 255, 0.16);
    border-radius: 20px;
    box-shadow:
        inset 0 1px 0 rgba(255, 255, 255, 0.26),
        0 18px 42px rgba(0, 0, 0, 0.45);
    padding: 28px 36px;
}

label.suspended-title {
    font-size: 16px;
    font-weight: 600;
    color: #f8fafc;
}

label.suspended-url {
    font-size: 12px;
    color: rgba(148, 163, 184, 0.9);
}
)CSS";

}  // namespace

void apply_liquid_glass_theme() {
    GdkDisplay* display = gdk_display_get_default();
    if (display == nullptr) {
        return;
    }

    GtkCssProvider* provider = gtk_css_provider_new();
    gtk_css_provider_load_from_string(provider, kLiquidGlassCss);

    gtk_style_context_add_provider_for_display(
        display,
        GTK_STYLE_PROVIDER(provider),
        GTK_STYLE_PROVIDER_PRIORITY_APPLICATION
    );

    g_object_unref(provider);
}

}  // namespace noting
