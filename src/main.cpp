#include "browser_config.hpp"
#include "browser_window.hpp"
#include "theme.hpp"

#include <gtk/gtk.h>
#include <iostream>
#include <string>

namespace {

struct AppLaunchContext {
    noting::BrowserConfig config;
};

void on_activate(GtkApplication* app, gpointer user_data) {
    noting::apply_liquid_glass_theme();
    auto* ctx = static_cast<AppLaunchContext*>(user_data);
    auto* window = new noting::BrowserWindow(app, ctx->config);
    window->present();
}

}  // namespace

int main(int argc, char** argv) {
    AppLaunchContext ctx;
    std::string error;
    const auto parse_result = noting::parse_cli_args(argc, argv, ctx.config, error);

    if (parse_result == noting::CliParseResult::HelpRequested) {
        std::cout << noting::cli_help_text(argc > 0 ? argv[0] : "noting_browser");
        return 0;
    }
    if (parse_result == noting::CliParseResult::Error) {
        std::cerr << "Error: " << error << "\n\n"
                  << noting::cli_help_text(argc > 0 ? argv[0] : "noting_browser");
        return 1;
    }

    GtkApplication* app = gtk_application_new(
        "org.noting.browser",
        G_APPLICATION_DEFAULT_FLAGS
    );
    g_signal_connect(app, "activate", G_CALLBACK(on_activate), &ctx);

    // Pass only argv[0] to GTK so our custom CLI flags aren't rejected by GApplication.
    int gtk_argc = 1;
    char* gtk_argv[] = {argv[0], nullptr};
    const int status = g_application_run(G_APPLICATION(app), gtk_argc, gtk_argv);
    g_object_unref(app);

    return status;
}
