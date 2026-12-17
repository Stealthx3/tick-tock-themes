// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// Ember's GTK theme as GTK 3 or GTK 4 loads it (built twice, once for each):
//   1. every sheet given parses with no error and no warning, deprecations
//      included (the test runs with GTK_DEBUG=css, which GTK 4.22 and later
//      need to report them);
//   2. with the theme chosen by name, as kde-gtk-config chooses it, the
//      colors GTK apps ask for are the color scheme's.
// Usage: gtk_theme_test <theme> <TickTockEmber.colors> <sheet.css>...
// It needs a display (run under xvfb-run); without one it skips (77).

#include <gtk/gtk.h>

#include <cmath>
#include <cstdio>
#include <fstream>
#include <map>
#include <string>

namespace
{
int g_problems = 0;

void parsingError(GtkCssProvider *, GtkCssSection *section, GError *error, gpointer file)
{
    ++g_problems;
#if GTK_MAJOR_VERSION == 3
    std::fprintf(stderr, "FAIL %s:%u: %s\n", static_cast<const char *>(file), gtk_css_section_get_start_line(section) + 1, error->message);
#else
    char *where = gtk_css_section_to_string(section);
    std::fprintf(stderr, "FAIL %s: %s (%s)\n", where, error->message, static_cast<const char *>(file));
    g_free(where);
#endif
}

// GTK's own warnings while it loads the theme by name ("Theme parser error").
GLogWriterOutput logWriter(GLogLevelFlags level, const GLogField *fields, gsize count, gpointer)
{
    if (level & (G_LOG_LEVEL_ERROR | G_LOG_LEVEL_CRITICAL | G_LOG_LEVEL_WARNING)) {
        for (gsize i = 0; i < count; ++i) {
            if (std::string(fields[i].key) == "MESSAGE") {
                const std::string message(static_cast<const char *>(fields[i].value));
                // Not about the theme: Xvfb has no GPU.
                if (message.find("DRI") != std::string::npos || message.find("GL") != std::string::npos)
                    return G_LOG_WRITER_HANDLED;
                ++g_problems;
                std::fprintf(stderr, "FAIL GTK said: %s\n", message.c_str());
            }
        }
    }
    return g_log_writer_default(level, fields, count, nullptr);
}

// The color scheme as "Group/Key" -> "r,g,b" ("Header][Inactive" groups as written).
std::map<std::string, std::string> readScheme(const char *path)
{
    std::map<std::string, std::string> values;
    std::ifstream file(path);
    std::string line, group;
    while (std::getline(file, line)) {
        if (line.size() > 2 && line.front() == '[' && line.back() == ']') {
            group = line.substr(1, line.size() - 2);
        } else if (auto eq = line.find('='); eq != std::string::npos) {
            values[group + "/" + line.substr(0, eq)] = line.substr(eq + 1);
        }
    }
    return values;
}

bool sameColor(const GdkRGBA &color, const std::string &rgb)
{
    int r = -1, g = -1, b = -1;
    if (std::sscanf(rgb.c_str(), "%d,%d,%d", &r, &g, &b) != 3)
        return false;
    return std::lround(color.red * 255) == r && std::lround(color.green * 255) == g && std::lround(color.blue * 255) == b
        && std::lround(color.alpha * 255) == 255;
}
} // namespace

int main(int argc, char **argv)
{
    if (argc < 4) {
        std::fprintf(stderr, "usage: %s <theme> <scheme.colors> <sheet.css>...\n", argv[0]);
        return 2;
    }
#if GTK_MAJOR_VERSION == 3
    if (!gtk_init_check(&argc, &argv)) {
#else
    if (!gtk_init_check()) {
#endif
        std::printf("SKIP: no display\n");
        return 77;
    }
    g_log_set_writer_func(logWriter, nullptr, nullptr);

    for (int i = 3; i < argc; ++i) {
        GtkCssProvider *provider = gtk_css_provider_new();
        g_signal_connect(provider, "parsing-error", G_CALLBACK(parsingError), argv[i]);
#if GTK_MAJOR_VERSION == 3
        GError *error = nullptr;
        gtk_css_provider_load_from_path(provider, argv[i], &error);
        g_clear_error(&error);
#else
        gtk_css_provider_load_from_path(provider, argv[i]);
#endif
        g_object_unref(provider);
        std::printf("parsed %s\n", argv[i]);
    }

    // The theme by name, dark as Ember asks apps to be: kde-gtk-config sets
    // gtk-application-prefer-dark-theme for a dark scheme; GTK 4.20 and later
    // take the dark preference as gtk-interface-color-scheme, and warn about
    // the older setting.
    GtkSettings *settings = gtk_settings_get_default();
    g_object_set(settings, "gtk-theme-name", argv[1], nullptr);
    if (g_object_class_find_property(G_OBJECT_GET_CLASS(settings), "gtk-interface-color-scheme"))
        g_object_set(settings, "gtk-interface-color-scheme", 2 /* GTK_INTERFACE_COLOR_SCHEME_DARK */, nullptr);
    else
        g_object_set(settings, "gtk-application-prefer-dark-theme", TRUE, nullptr);
#if GTK_MAJOR_VERSION == 3
    GtkWidget *window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
#else
    GtkWidget *window = gtk_window_new();
#endif
    G_GNUC_BEGIN_IGNORE_DEPRECATIONS
    GtkStyleContext *style = gtk_widget_get_style_context(window);
    const auto scheme = readScheme(argv[2]);
    // The named colors apps and Breeze's own sheet use, and the scheme's role
    // each one is.
    const std::pair<const char *, const char *> roles[] = {
        {"theme_bg_color", "Colors:Window/BackgroundNormal"},
        {"theme_fg_color", "Colors:Window/ForegroundNormal"},
        {"theme_base_color", "Colors:View/BackgroundNormal"},
        {"theme_text_color", "Colors:View/ForegroundNormal"},
        {"theme_selected_bg_color", "Colors:Selection/BackgroundNormal"},
        {"theme_selected_fg_color", "Colors:Selection/ForegroundNormal"},
        {"theme_button_decoration_focus_breeze", "Colors:Button/DecorationFocus"},
        {"theme_button_background_normal_breeze", "Colors:Button/BackgroundNormal"},
        {"theme_header_background_breeze", "Colors:Header/BackgroundNormal"},
        {"theme_header_background_backdrop_breeze", "Colors:Header][Inactive/BackgroundNormal"},
        {"theme_titlebar_background_breeze", "Colors:Header/BackgroundNormal"},
        {"tooltip_background_breeze", "Colors:Tooltip/BackgroundNormal"},
        {"error_color_breeze", "Colors:View/ForegroundNegative"},
    };
    for (const auto &[name, role] : roles) {
        GdkRGBA color;
        const auto expected = scheme.find(role);
        if (expected == scheme.end()) {
            ++g_problems;
            std::fprintf(stderr, "FAIL the color scheme has no %s\n", role);
        } else if (!gtk_style_context_lookup_color(style, name, &color)) {
            ++g_problems;
            std::fprintf(stderr, "FAIL the theme does not define %s\n", name);
        } else if (!sameColor(color, expected->second)) {
            ++g_problems;
            char *got = gdk_rgba_to_string(&color);
            std::fprintf(stderr, "FAIL %s is %s, the scheme's %s is %s\n", name, got, role, expected->second.c_str());
            g_free(got);
        } else {
            std::printf("ok %s = %s\n", name, expected->second.c_str());
        }
    }
    G_GNUC_END_IGNORE_DEPRECATIONS

    std::printf("%d problem(s)\n", g_problems);
    return g_problems == 0 ? 0 : 1;
}
