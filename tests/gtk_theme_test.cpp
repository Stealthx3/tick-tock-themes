// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// Ember's GTK theme as GTK 3 or GTK 4 loads it (built twice, once for each):
//   1. every sheet given parses with no error and no warning, deprecations
//      included (the test runs with GTK_DEBUG=css, which GTK 4.22 and later
//      need to report them);
//   2. with the theme chosen by name, as kde-gtk-config chooses it, the
//      colors GTK apps ask for are the color scheme's;
//   3. Ember's controls, where the artbook draws them, as drawn: a checked
//      box solid amber with no light tick, a radio dot solid amber, a switch
//      amber with a dark knob (off: a light knob, no amber), a toggled button
//      outlined in amber, an aimed menu row solid amber with dark text (and,
//      in GTK 4, a menu separator as a row of ticks).
// Usage: gtk_theme_test <theme> <TickTockEmber.colors> <sheet.css>...
// It needs a display (run under xvfb-run); without one it skips (77). The
// GTK 4 build also skips under GTK older than 4.16, which cannot read the
// sheet's color-mix() (docs/gtk-theme.md, "Not covered"): KDE neon's
// nightly image, on Ubuntu 24.04, has GTK 4.14.

#include <gtk/gtk.h>

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>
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
                // Not about the theme: Xvfb has no GPU, and GDK 4.24 notes a
                // frame clock hiccup when the test's windows come and go fast.
                if (message.find("DRI") != std::string::npos || message.find("GL") != std::string::npos
                    || message.find("gdk_frame_timings") != std::string::npos)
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

// ---- Drawing a widget, as RGB over Ember's window color.
struct Rgb {
    int r, g, b;
};
const Rgb kAmber{255, 178, 63}, kInk{14, 17, 22}, kLabel{233, 237, 243}, kSurface{14, 17, 24};
// The list's unchecked outline: the label at 60 % over the window.
const Rgb kOutline{145, 149, 155};

int distance(const Rgb &a, const Rgb &b)
{
    return std::abs(a.r - b.r) + std::abs(a.g - b.g) + std::abs(a.b - b.b);
}

struct Picture {
    int width = 0, height = 0;
    std::vector<Rgb> pixels;
    const Rgb &at(int x, int y) const
    {
        return pixels[size_t(y) * size_t(width) + size_t(x)];
    }
    int count(const Rgb &color, int tolerance = 40) const
    {
        int n = 0;
        for (const Rgb &p : pixels)
            n += distance(p, color) <= tolerance;
        return n;
    }
};

Picture fromPremultiplied(const guint8 *data, int width, int height, gsize stride, bool bgra)
{
    Picture picture{width, height, {}};
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            const guint8 *p = data + size_t(y) * stride + size_t(x) * 4;
            const int r = bgra ? p[2] : p[0], g = p[1], b = bgra ? p[0] : p[2], a = p[3];
            const auto over = [a](int c, int under) {
                return c + under * (255 - a) / 255;
            };
            picture.pixels.push_back({over(r, kSurface.r), over(g, kSurface.g), over(b, kSurface.b)});
        }
    }
    return picture;
}

#if GTK_MAJOR_VERSION == 3
void settle()
{
    for (int i = 0; i < 50; ++i)
        while (gtk_events_pending())
            gtk_main_iteration();
}

Picture draw(GtkWidget *widget)
{
    GtkWidget *window = gtk_offscreen_window_new();
    gtk_container_add(GTK_CONTAINER(window), widget);
    gtk_widget_show_all(window);
    settle();
    const int width = gtk_widget_get_allocated_width(widget), height = gtk_widget_get_allocated_height(widget);
    cairo_surface_t *surface = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, width, height);
    cairo_t *cr = cairo_create(surface);
    gtk_widget_draw(widget, cr);
    cairo_destroy(cr);
    cairo_surface_flush(surface);
    Picture picture = fromPremultiplied(cairo_image_surface_get_data(surface), width, height,
                                        gsize(cairo_image_surface_get_stride(surface)), true);
    cairo_surface_destroy(surface);
    gtk_widget_destroy(window);
    return picture;
}
#else
void settle()
{
    const gint64 until = g_get_monotonic_time() + 300 * 1000;
    while (g_get_monotonic_time() < until)
        g_main_context_iteration(nullptr, FALSE);
}

Picture drawShown(GtkWidget *widget)
{
    const int width = gtk_widget_get_width(widget), height = gtk_widget_get_height(widget);
    GdkPaintable *paintable = gtk_widget_paintable_new(widget);
    GtkSnapshot *snapshot = gtk_snapshot_new();
    gdk_paintable_snapshot(paintable, snapshot, width, height);
    GskRenderNode *node = gtk_snapshot_free_to_node(snapshot);
    Picture picture{width, height, std::vector<Rgb>(size_t(width) * size_t(height), kSurface)};
    if (node) {
        GskRenderer *renderer = gsk_cairo_renderer_new();
        gsk_renderer_realize_for_display(renderer, gtk_widget_get_display(widget), nullptr);
        const graphene_rect_t area = GRAPHENE_RECT_INIT(0, 0, float(width), float(height));
        GdkTexture *texture = gsk_renderer_render_texture(renderer, node, &area);
        GdkTextureDownloader *downloader = gdk_texture_downloader_new(texture);
        gdk_texture_downloader_set_format(downloader, GDK_MEMORY_R8G8B8A8_PREMULTIPLIED);
        gsize stride = 0;
        GBytes *bytes = gdk_texture_downloader_download_bytes(downloader, &stride);
        picture = fromPremultiplied(static_cast<const guint8 *>(g_bytes_get_data(bytes, nullptr)), width, height, stride, false);
        g_bytes_unref(bytes);
        gdk_texture_downloader_free(downloader);
        g_object_unref(texture);
        gsk_renderer_unrealize(renderer);
        g_object_unref(renderer);
        gsk_render_node_unref(node);
    }
    g_object_unref(paintable);
    return picture;
}

// Drawn unfocused (a new window focuses its first control, and the focus
// ring is amber too).
Picture draw(GtkWidget *widget)
{
    gtk_widget_set_focusable(widget, FALSE);
    GtkWidget *window = gtk_window_new();
    gtk_window_set_child(GTK_WINDOW(window), widget);
    gtk_window_present(GTK_WINDOW(window));
    for (int i = 0; i < 400 && (!gtk_widget_get_mapped(widget) || gtk_widget_get_width(widget) == 0); ++i)
        g_main_context_iteration(nullptr, TRUE);
    settle();
    Picture picture = drawShown(widget);
    gtk_window_destroy(GTK_WINDOW(window));
    return picture;
}

GtkWidget *findByCssName(GtkWidget *root, const char *name)
{
    if (std::string(gtk_widget_get_css_name(root)) == name)
        return root;
    for (GtkWidget *child = gtk_widget_get_first_child(root); child; child = gtk_widget_get_next_sibling(child))
        if (GtkWidget *found = findByCssName(child, name))
            return found;
    return nullptr;
}
#endif

void expect(bool ok, const char *what, const std::string &detail)
{
    if (!ok)
        ++g_problems;
    std::fprintf(ok ? stdout : stderr, "%s %s (%s)\n", ok ? "ok" : "FAIL", what, detail.c_str());
}

std::string counts(const Picture &p)
{
    return "amber " + std::to_string(p.count(kAmber)) + ", light " + std::to_string(p.count(kLabel, 60)) + " of "
        + std::to_string(p.width) + "x" + std::to_string(p.height);
}

GtkWidget *checkButton(bool active, GtkWidget *group = nullptr)
{
#if GTK_MAJOR_VERSION == 3
    GtkWidget *button = group ? gtk_radio_button_new_from_widget(GTK_RADIO_BUTTON(group)) : gtk_check_button_new();
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(button), active);
#else
    GtkWidget *button = gtk_check_button_new();
    if (group)
        gtk_check_button_set_group(GTK_CHECK_BUTTON(button), GTK_CHECK_BUTTON(group));
    gtk_check_button_set_active(GTK_CHECK_BUTTON(button), active);
#endif
    return button;
}

void checkControls()
{
    // p. 60: the list's check box and radio dot.
    const Picture checked = draw(checkButton(true));
    expect(checked.count(kAmber) >= 90 && checked.count(kLabel, 60) == 0, "a checked box is solid amber with a dark tick",
           counts(checked));
    const Picture unchecked = draw(checkButton(false));
    expect(unchecked.count(kAmber) == 0 && unchecked.count(kOutline) >= 30, "an unchecked box is an outline",
           counts(unchecked) + ", outline " + std::to_string(unchecked.count(kOutline)));
#if GTK_MAJOR_VERSION == 3
    GtkWidget *first = gtk_radio_button_new(nullptr);
#else
    GtkWidget *first = gtk_check_button_new();
#endif
    g_object_ref_sink(first);
    const Picture radio = draw(checkButton(true, first));
    expect(radio.count(kAmber) >= 70 && radio.count(kLabel, 60) == 0, "a chosen radio is a solid amber dot", counts(radio));

    // p. 55, 100, 104: switches.
    GtkWidget *on = gtk_switch_new();
    gtk_switch_set_active(GTK_SWITCH(on), TRUE);
    const Picture switchOn = draw(on);
    const Rgb knobOn = switchOn.at(switchOn.width - switchOn.height / 2, switchOn.height / 2);
    expect(switchOn.count(kAmber) >= 250 && distance(knobOn, kInk) <= 12, "a switch on is amber with a dark knob",
           counts(switchOn) + ", knob " + std::to_string(knobOn.r) + "," + std::to_string(knobOn.g) + "," + std::to_string(knobOn.b));
    const Picture switchOff = draw(gtk_switch_new());
    expect(switchOff.count(kAmber) == 0 && switchOff.count(kLabel, 30) >= 150, "a switch off has a light knob and no amber",
           counts(switchOff));

    // p. 104: a toggled chip, outlined in amber with amber text.
    GtkWidget *chip = gtk_toggle_button_new_with_label("Screen 1");
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(chip), TRUE);
#if GTK_MAJOR_VERSION == 3
    const Picture toggled = draw(chip);
    expect(toggled.count(kAmber) >= 40, "a toggled button is outlined in amber", counts(toggled));
#else
    // GTK 4 draws a lone button into a paintable blank here: its text color
    // tells instead.
    GtkWidget *holder = gtk_window_new();
    gtk_window_set_child(GTK_WINDOW(holder), chip);
    G_GNUC_BEGIN_IGNORE_DEPRECATIONS
    GdkRGBA text;
    gtk_style_context_get_color(gtk_widget_get_style_context(chip), &text);
    G_GNUC_END_IGNORE_DEPRECATIONS
    const Rgb chipText{int(std::lround(text.red * 255)), int(std::lround(text.green * 255)), int(std::lround(text.blue * 255))};
    expect(distance(chipText, kAmber) <= 3, "a toggled button has amber text (and outline)",
           std::to_string(chipText.r) + "," + std::to_string(chipText.g) + "," + std::to_string(chipText.b));
    gtk_window_destroy(GTK_WINDOW(holder));
#endif

    // p. 60: the aimed menu row.
#if GTK_MAJOR_VERSION == 3
    GtkWidget *menu = gtk_menu_new();
    g_object_ref_sink(menu);
    GtkWidget *item = gtk_menu_item_new_with_label("Hidden files");
    gtk_menu_shell_append(GTK_MENU_SHELL(menu), item);
    gtk_widget_set_state_flags(item, GTK_STATE_FLAG_PRELIGHT, FALSE);
    G_GNUC_BEGIN_IGNORE_DEPRECATIONS
    GtkStyleContext *style = gtk_widget_get_style_context(item);
    GdkRGBA *background = nullptr, color;
    int radius = 0;
    gtk_style_context_get(style, gtk_style_context_get_state(style), "background-color", &background, "border-radius", &radius, nullptr);
    gtk_style_context_get_color(style, gtk_style_context_get_state(style), &color);
    G_GNUC_END_IGNORE_DEPRECATIONS
    const Rgb bg{int(std::lround(background->red * 255)), int(std::lround(background->green * 255)), int(std::lround(background->blue * 255))};
    const Rgb fg{int(std::lround(color.red * 255)), int(std::lround(color.green * 255)), int(std::lround(color.blue * 255))};
    gdk_rgba_free(background);
    expect(distance(bg, kAmber) <= 3 && distance(fg, kInk) <= 3 && radius == 8, "an aimed menu row is solid amber, rounded 8, dark text",
           "background " + std::to_string(bg.r) + "," + std::to_string(bg.g) + "," + std::to_string(bg.b) + ", radius "
               + std::to_string(radius));
#else
    GMenu *model = g_menu_new();
    GMenu *first_section = g_menu_new(), *second_section = g_menu_new();
    g_menu_append(first_section, "Create new", "test.none");
    g_menu_append(second_section, "Properties", "test.none");
    g_menu_append_section(model, nullptr, G_MENU_MODEL(first_section));
    g_menu_append_section(model, nullptr, G_MENU_MODEL(second_section));
    GtkWidget *window = gtk_window_new();
    GtkWidget *anchor = gtk_button_new_with_label("Menu");
    GSimpleActionGroup *actions = g_simple_action_group_new();
    GSimpleAction *none = g_simple_action_new("none", nullptr);
    g_action_map_add_action(G_ACTION_MAP(actions), G_ACTION(none));
    gtk_widget_insert_action_group(anchor, "test", G_ACTION_GROUP(actions));
    gtk_window_set_child(GTK_WINDOW(window), anchor);
    gtk_window_present(GTK_WINDOW(window));
    GtkWidget *popover = gtk_popover_menu_new_from_model(G_MENU_MODEL(model));
    gtk_widget_set_parent(popover, anchor);
    gtk_popover_popup(GTK_POPOVER(popover));
    for (int i = 0; i < 200 && !gtk_widget_get_mapped(popover); ++i)
        g_main_context_iteration(nullptr, TRUE);
    settle();
    GtkWidget *row = findByCssName(popover, "modelbutton");
    GtkWidget *separator = findByCssName(popover, "separator");
    if (!row || !separator) {
        expect(false, "a menu shows its rows and separator", "not found");
    } else {
        gtk_widget_set_state_flags(row, GTK_STATE_FLAG_PRELIGHT, FALSE);
        settle();
        const Picture aimed = drawShown(row);
        const Rgb edge = aimed.at(4, aimed.height / 2);
        expect(distance(edge, kAmber) <= 6 && aimed.height >= 30, "an aimed menu row is solid amber, 30 high",
               std::to_string(edge.r) + "," + std::to_string(edge.g) + "," + std::to_string(edge.b) + ", height "
                   + std::to_string(aimed.height));
        // Ticks every 10 px along the separator's middle row.
        const Picture ticks = drawShown(separator);
        int marks = 0;
        bool inMark = false;
        for (int x = 0; x < ticks.width; ++x) {
            const bool lit = distance(ticks.at(x, ticks.height / 2), kSurface) > 40;
            marks += lit && !inMark;
            inMark = lit;
        }
        expect(ticks.height >= 13 && marks >= ticks.width / 12, "a menu separator is a row of ticks",
               std::to_string(marks) + " ticks over " + std::to_string(ticks.width) + " px");
    }
    gtk_widget_unparent(popover);
    gtk_window_destroy(GTK_WINDOW(window));
#endif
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
#if GTK_MAJOR_VERSION == 4
    if (gtk_get_minor_version() < 16) {
        std::printf("SKIP: GTK %u.%u is older than 4.16, the oldest GTK the sheet is written for\n", gtk_get_major_version(),
                    gtk_get_minor_version());
        return 77;
    }
#endif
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

    checkControls();

    std::printf("%d problem(s)\n", g_problems);
    return g_problems == 0 ? 0 : 1;
}
