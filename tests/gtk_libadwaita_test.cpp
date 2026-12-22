// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// Ember's colors for libadwaita apps (themes/TickTockEmber/libadwaita/ember.css),
// loaded as the follower loads them: from the user's gtk.css, over
// libadwaita's own sheet, in dark. The sheet parses with no error or warning,
// and what libadwaita draws takes the color scheme's colors: a window's
// background, a view's, and a suggested button's accent; and Ember's
// controls (artbook p. 60, 104): a chosen radio a solid amber dot, a switch
// on amber with a dark knob.
// Usage: gtk_libadwaita_test <colors.css> <TickTockEmber.colors>
// It needs a display (run under xvfb-run); without one it skips (77), and
// under GTK older than 4.16 too.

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

// A pixel of what `widget` draws, as "r,g,b": the middle one by default.
std::string pixelAt(GtkWidget *widget, int x, int y);

std::string middlePixel(GtkWidget *widget)
{
    return pixelAt(widget, -1, -1);
}

std::string pixelAt(GtkWidget *widget, int px, int py)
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
        const int x = px < 0 ? width / 2 : px, y = py < 0 ? height / 2 : py;
        const guint8 *pixel = data + gsize(y) * stride + gsize(x) * 4;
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
    // GTK older than 4.16 cannot read the file's CSS variables (:root;
    // docs/gtk-theme.md, "Not covered"): KDE neon's nightly image, on Ubuntu
    // 24.04, has GTK 4.14.
    if (gtk_get_minor_version() < 16) {
        std::printf("SKIP: GTK %u.%u is older than 4.16, the oldest GTK the file is written for\n", gtk_get_major_version(),
                    gtk_get_minor_version());
        return 77;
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
    GtkWidget *other = gtk_check_button_new();
    GtkWidget *radio = gtk_check_button_new();
    gtk_check_button_set_group(GTK_CHECK_BUTTON(radio), GTK_CHECK_BUTTON(other));
    gtk_check_button_set_active(GTK_CHECK_BUTTON(radio), TRUE);
    gtk_widget_set_halign(radio, GTK_ALIGN_START);
    gtk_widget_set_focusable(radio, FALSE);
    GtkWidget *toggle = gtk_switch_new();
    gtk_switch_set_active(GTK_SWITCH(toggle), TRUE);
    gtk_widget_set_halign(toggle, GTK_ALIGN_START);
    gtk_widget_set_focusable(toggle, FALSE);
    gtk_box_append(GTK_BOX(column), radio);
    gtk_box_append(GTK_BOX(column), toggle);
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
    // The radio is drawn on the window's background: its middle is the dot.
    GtkWidget *dot = gtk_widget_get_first_child(radio);
    const std::string middle = dot ? middlePixel(dot) : "none";
    const std::string amber = scheme.at("Colors:Button/DecorationFocus");
    if (middle != amber) {
        ++g_problems;
        std::fprintf(stderr, "FAIL a chosen radio's middle is drawn %s, not the solid amber %s\n", middle.c_str(), amber.c_str());
    } else {
        std::printf("ok a chosen radio is a solid amber dot\n");
    }
    const int h = gtk_widget_get_height(toggle);
    const std::string knob = pixelAt(toggle, gtk_widget_get_width(toggle) - h / 2, h / 2);
    const std::string ink = scheme.at("Colors:Selection/ForegroundNormal");
    if (knob != ink) {
        ++g_problems;
        std::fprintf(stderr, "FAIL a switch on has its knob drawn %s, not Ember's dark %s\n", knob.c_str(), ink.c_str());
    } else {
        std::printf("ok a switch on has a dark knob\n");
    }
    std::printf("%d problem(s)\n", g_problems);
    return g_problems == 0 ? 0 : 1;
}
