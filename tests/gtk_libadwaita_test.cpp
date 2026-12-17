// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// Ember's colors for libadwaita apps (themes/TickTockEmber/libadwaita/colors.css),
// loaded as the follower loads them: from the user's gtk.css, over
// libadwaita's own sheet, in dark. The sheet parses with no error or warning,
// and what libadwaita draws takes the color scheme's colors: a window's
// background, a view's, and a suggested button's accent.
// Usage: gtk_libadwaita_test <colors.css> <TickTockEmber.colors>
// It needs a display (run under xvfb-run); without one it skips (77).

#include <adwaita.h>

#include <cmath>
#include <cstdio>
#include <fstream>
#include <map>
#include <string>

namespace
{
int g_problems = 0;

void parsingError(GtkCssProvider *, GtkCssSection *section, GError *error, gpointer)
{
    ++g_problems;
    char *where = gtk_css_section_to_string(section);
    std::fprintf(stderr, "FAIL %s: %s\n", where, error->message);
    g_free(where);
}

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

// The middle pixel of what `widget` draws, as "r,g,b".
std::string middlePixel(GtkWidget *widget)
{
    const int width = gtk_widget_get_width(widget), height = gtk_widget_get_height(widget);
    GdkPaintable *paintable = gtk_widget_paintable_new(widget);
    GtkSnapshot *snapshot = gtk_snapshot_new();
    gdk_paintable_snapshot(paintable, snapshot, width, height);
    GskRenderNode *node = gtk_snapshot_free_to_node(snapshot);
    GskRenderer *renderer = gsk_cairo_renderer_new();
    gsk_renderer_realize_for_display(renderer, gtk_widget_get_display(widget), nullptr);
    const graphene_rect_t area = GRAPHENE_RECT_INIT(0, 0, float(width), float(height));
    GdkTexture *texture = gsk_renderer_render_texture(renderer, node, &area);
    std::string rgb = "none";
    if (texture) {
        GdkTextureDownloader *downloader = gdk_texture_downloader_new(texture);
        gdk_texture_downloader_set_format(downloader, GDK_MEMORY_R8G8B8A8);
        gsize stride = 0;
        GBytes *bytes = gdk_texture_downloader_download_bytes(downloader, &stride);
        const auto *data = static_cast<const guint8 *>(g_bytes_get_data(bytes, nullptr));
        const guint8 *pixel = data + (height / 2) * stride + (width / 2) * 4;
        rgb = std::to_string(pixel[0]) + "," + std::to_string(pixel[1]) + "," + std::to_string(pixel[2]);
        g_bytes_unref(bytes);
        gdk_texture_downloader_free(downloader);
        g_object_unref(texture);
    }
    gsk_renderer_unrealize(renderer);
    g_object_unref(renderer);
    if (node)
        gsk_render_node_unref(node);
    g_object_unref(paintable);
    return rgb;
}

GtkWidget *block(const char *cssClass)
{
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_widget_add_css_class(box, cssClass);
    gtk_widget_set_size_request(box, 80, 40);
    return box;
}
} // namespace

int main(int argc, char **argv)
{
    if (argc != 3) {
        std::fprintf(stderr, "usage: %s <colors.css> <scheme.colors>\n", argv[0]);
        return 2;
    }
    if (!gtk_init_check()) {
        std::printf("SKIP: no display\n");
        return 77;
    }
    adw_init();
    adw_style_manager_set_color_scheme(adw_style_manager_get_default(), ADW_COLOR_SCHEME_FORCE_DARK);

    GtkCssProvider *provider = gtk_css_provider_new();
    g_signal_connect(provider, "parsing-error", G_CALLBACK(parsingError), nullptr);
    gtk_css_provider_load_from_path(provider, argv[1]);
    gtk_style_context_add_provider_for_display(gdk_display_get_default(), GTK_STYLE_PROVIDER(provider), GTK_STYLE_PROVIDER_PRIORITY_USER);

    GtkWidget *window = gtk_window_new();
    GtkWidget *column = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    GtkWidget *background = block("background");
    GtkWidget *view = block("view");
    GtkWidget *button = gtk_button_new();
    gtk_widget_add_css_class(button, "suggested-action");
    gtk_widget_set_size_request(button, 80, 40);
    gtk_box_append(GTK_BOX(column), background);
    gtk_box_append(GTK_BOX(column), view);
    gtk_box_append(GTK_BOX(column), button);
    gtk_window_set_child(GTK_WINDOW(window), column);
    gtk_window_present(GTK_WINDOW(window));
    for (int i = 0; i < 200 && (!gtk_widget_get_mapped(button) || gtk_widget_get_width(button) == 0); ++i)
        g_main_context_iteration(nullptr, TRUE);
    for (int i = 0; i < 20; ++i)
        g_main_context_iteration(nullptr, FALSE);

    const auto scheme = readScheme(argv[2]);
    const std::pair<GtkWidget *, std::pair<const char *, const char *>> checks[] = {
        {background, {"a window's background", "Colors:Window/BackgroundNormal"}},
        {view, {"a view's background", "Colors:View/BackgroundNormal"}},
        {button, {"a suggested button (the accent)", "Colors:Button/DecorationFocus"}},
    };
    for (const auto &[widget, what] : checks) {
        const std::string drawn = middlePixel(widget);
        const auto expected = scheme.find(what.second);
        if (expected == scheme.end() || drawn != expected->second) {
            ++g_problems;
            std::fprintf(stderr, "FAIL %s is drawn %s, the scheme's %s is %s\n", what.first, drawn.c_str(), what.second,
                         expected == scheme.end() ? "missing" : expected->second.c_str());
        } else {
            std::printf("ok %s = %s\n", what.first, drawn.c_str());
        }
    }
    std::printf("%d problem(s)\n", g_problems);
    return g_problems == 0 ? 0 : 1;
}
