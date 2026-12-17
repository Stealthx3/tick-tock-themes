// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// The colors kde-gtk-config hands Breeze GTK for a color scheme (its
// ~/.config/gtk-3.0/colors.css), written as an SCSS partial at build time,
// so the GTK theme built from that scheme is what a KDE session shows with
// Breeze GTK and the scheme, also where kde-gtk-config's colors.css is not
// read (GTK 4's sheet is self-contained, docs/gtk-theme.md). Each name takes
// the color role kde-gtk-config gives it (kded/configvalueprovider.cpp,
// Plasma 6.6 to 6.9), read with KColorScheme as kde-gtk-config reads it.
// Frame contrast is KColorScheme's default, 0.2.
//
// Usage: gtk-colors <scheme.colors> <out.scss>

#include <KColorScheme>
#include <KConfigGroup>
#include <KSharedConfig>
#include <QFile>
#include <QGuiApplication>
#include <QTextStream>

#include <map>

namespace
{
using KCS = KColorScheme;

// As KColorUtils::mix: b over a by bias, alpha premultiplied.
QColor mix(const QColor &a, const QColor &b, qreal bias)
{
    const auto lerp = [bias](qreal x, qreal y) {
        return x + (y - x) * bias;
    };
    const qreal alpha = lerp(a.alphaF(), b.alphaF());
    if (alpha <= 0)
        return Qt::transparent;
    return QColor::fromRgbF(float(lerp(a.redF() * a.alphaF(), b.redF() * b.alphaF()) / alpha),
                            float(lerp(a.greenF() * a.alphaF(), b.greenF() * b.alphaF()) / alpha),
                            float(lerp(a.blueF() * a.alphaF(), b.blueF() * b.alphaF()) / alpha),
                            float(alpha));
}
} // namespace

int main(int argc, char **argv)
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QGuiApplication app(argc, argv);
    if (argc != 3) {
        qWarning("usage: gtk-colors <scheme.colors> <out.scss>");
        return 2;
    }
    const KSharedConfigPtr scheme = KSharedConfig::openConfig(QString::fromLocal8Bit(argv[1]), KConfig::SimpleConfig);
    if (!scheme->hasGroup(QStringLiteral("Colors:Window"))) {
        qWarning("gtk-colors: %s is not a color scheme", argv[1]);
        return 1;
    }
    const auto cs = [&scheme](QPalette::ColorGroup state, KCS::ColorSet set) {
        return KCS(state, set, scheme);
    };
    const qreal bias = 0.2;
    const auto A = QPalette::Active, I = QPalette::Inactive, D = QPalette::Disabled;
    const auto borders = [&](QPalette::ColorGroup state, KCS::ColorSet set) {
        return mix(cs(state, set).background(KCS::NormalBackground).color(), cs(state, set).foreground(KCS::NormalText).color(), bias);
    };
    const auto bg = [&](QPalette::ColorGroup state, KCS::ColorSet set) {
        return cs(state, set).background(KCS::NormalBackground).color();
    };
    const auto fg = [&](QPalette::ColorGroup state, KCS::ColorSet set, KCS::ForegroundRole role = KCS::NormalText) {
        return cs(state, set).foreground(role).color();
    };
    const auto deco = [&](QPalette::ColorGroup state, KCS::ColorSet set, KCS::DecorationRole role) {
        return cs(state, set).decoration(role).color();
    };

    std::map<QString, QColor> colors = {
        // Normal
        {QStringLiteral("theme_fg_color_breeze"), fg(A, KCS::Window)},
        {QStringLiteral("theme_bg_color_breeze"), bg(A, KCS::Window)},
        {QStringLiteral("theme_text_color_breeze"), fg(A, KCS::View)},
        {QStringLiteral("theme_base_color_breeze"), bg(A, KCS::View)},
        {QStringLiteral("theme_view_hover_decoration_color_breeze"), deco(A, KCS::View, KCS::HoverColor)},
        {QStringLiteral("theme_hovering_selected_bg_color_breeze"), deco(A, KCS::Selection, KCS::HoverColor)},
        {QStringLiteral("theme_selected_bg_color_breeze"), bg(A, KCS::Selection)},
        {QStringLiteral("theme_selected_fg_color_breeze"), fg(A, KCS::Selection)},
        {QStringLiteral("theme_view_active_decoration_color_breeze"), deco(A, KCS::View, KCS::HoverColor)},
        {QStringLiteral("theme_button_background_normal_breeze"), bg(A, KCS::Button)},
        {QStringLiteral("theme_button_decoration_hover_breeze"), deco(A, KCS::Button, KCS::HoverColor)},
        {QStringLiteral("theme_button_decoration_focus_breeze"), deco(A, KCS::Button, KCS::FocusColor)},
        {QStringLiteral("theme_button_foreground_normal_breeze"), fg(A, KCS::Button)},
        {QStringLiteral("theme_button_foreground_active_breeze"), fg(A, KCS::Selection)},
        {QStringLiteral("borders_breeze"), borders(A, KCS::Window)},
        {QStringLiteral("warning_color_breeze"), fg(A, KCS::View, KCS::NeutralText)},
        {QStringLiteral("success_color_breeze"), fg(A, KCS::View, KCS::PositiveText)},
        {QStringLiteral("error_color_breeze"), fg(A, KCS::View, KCS::NegativeText)},
        {QStringLiteral("placeholder_text_color_breeze"), fg(A, KCS::View, KCS::InactiveText)},
        // Backdrop (inactive window)
        {QStringLiteral("theme_unfocused_fg_color_breeze"), fg(I, KCS::Window)},
        {QStringLiteral("theme_unfocused_text_color_breeze"), fg(I, KCS::View)},
        {QStringLiteral("theme_unfocused_bg_color_breeze"), bg(I, KCS::Window)},
        {QStringLiteral("theme_unfocused_base_color_breeze"), bg(I, KCS::View)},
        {QStringLiteral("theme_unfocused_selected_bg_color_alt_breeze"), bg(I, KCS::Selection)},
        {QStringLiteral("theme_unfocused_selected_bg_color_breeze"), bg(I, KCS::Selection)},
        {QStringLiteral("theme_unfocused_selected_fg_color_breeze"), fg(I, KCS::Selection)},
        {QStringLiteral("theme_button_background_backdrop_breeze"), bg(I, KCS::Button)},
        {QStringLiteral("theme_button_decoration_hover_backdrop_breeze"), deco(I, KCS::Button, KCS::HoverColor)},
        {QStringLiteral("theme_button_decoration_focus_backdrop_breeze"), deco(I, KCS::Button, KCS::FocusColor)},
        {QStringLiteral("theme_button_foreground_backdrop_breeze"), fg(I, KCS::Button)},
        {QStringLiteral("theme_button_foreground_active_backdrop_breeze"), fg(I, KCS::Selection)},
        {QStringLiteral("unfocused_borders_breeze"), borders(I, KCS::Window)},
        {QStringLiteral("warning_color_backdrop_breeze"), fg(I, KCS::View, KCS::NeutralText)},
        {QStringLiteral("success_color_backdrop_breeze"), fg(I, KCS::View, KCS::PositiveText)},
        {QStringLiteral("error_color_backdrop_breeze"), fg(I, KCS::View, KCS::NegativeText)},
        // Insensitive (disabled)
        {QStringLiteral("insensitive_fg_color_breeze"), fg(D, KCS::Window)},
        {QStringLiteral("insensitive_base_fg_color_breeze"), fg(D, KCS::View)},
        {QStringLiteral("insensitive_bg_color_breeze"), bg(D, KCS::Window)},
        {QStringLiteral("insensitive_base_color_breeze"), bg(D, KCS::View)},
        {QStringLiteral("insensitive_selected_bg_color_breeze"), bg(D, KCS::Selection)},
        {QStringLiteral("insensitive_selected_fg_color_breeze"), fg(D, KCS::Selection)},
        {QStringLiteral("theme_button_background_insensitive_breeze"), bg(D, KCS::Button)},
        {QStringLiteral("theme_button_decoration_hover_insensitive_breeze"), deco(D, KCS::Button, KCS::HoverColor)},
        {QStringLiteral("theme_button_decoration_focus_insensitive_breeze"), deco(D, KCS::Button, KCS::FocusColor)},
        {QStringLiteral("theme_button_foreground_insensitive_breeze"), fg(D, KCS::Button)},
        {QStringLiteral("theme_button_foreground_active_insensitive_breeze"), fg(D, KCS::Selection)},
        {QStringLiteral("insensitive_borders_breeze"), borders(D, KCS::Window)},
        {QStringLiteral("warning_color_insensitive_breeze"), fg(D, KCS::View, KCS::NeutralText)},
        {QStringLiteral("success_color_insensitive_breeze"), fg(D, KCS::View, KCS::PositiveText)},
        {QStringLiteral("error_color_insensitive_breeze"), fg(D, KCS::View, KCS::NegativeText)},
        // Insensitive backdrop
        {QStringLiteral("insensitive_unfocused_fg_color_breeze"), fg(D, KCS::Window)},
        {QStringLiteral("theme_unfocused_view_text_color_breeze"), fg(D, KCS::View)},
        {QStringLiteral("insensitive_unfocused_bg_color_breeze"), bg(D, KCS::Window)},
        {QStringLiteral("theme_unfocused_view_bg_color_breeze"), bg(D, KCS::View)},
        {QStringLiteral("insensitive_unfocused_selected_bg_color_breeze"), bg(D, KCS::Selection)},
        {QStringLiteral("insensitive_unfocused_selected_fg_color_breeze"), fg(D, KCS::Selection)},
        {QStringLiteral("theme_button_background_backdrop_insensitive_breeze"), bg(D, KCS::Button)},
        {QStringLiteral("theme_button_decoration_hover_backdrop_insensitive_breeze"), deco(D, KCS::Button, KCS::HoverColor)},
        {QStringLiteral("theme_button_decoration_focus_backdrop_insensitive_breeze"), deco(D, KCS::Button, KCS::FocusColor)},
        {QStringLiteral("theme_button_foreground_backdrop_insensitive_breeze"), fg(D, KCS::Button)},
        {QStringLiteral("theme_button_foreground_active_backdrop_insensitive_breeze"), fg(D, KCS::Selection)},
        {QStringLiteral("unfocused_insensitive_borders_breeze"), borders(D, KCS::Window)},
        {QStringLiteral("warning_color_insensitive_backdrop_breeze"), fg(D, KCS::View, KCS::NeutralText)},
        {QStringLiteral("success_color_insensitive_backdrop_breeze"), fg(D, KCS::View, KCS::PositiveText)},
        {QStringLiteral("error_color_insensitive_backdrop_breeze"), fg(D, KCS::View, KCS::NegativeText)},
        // Whatever the state
        {QStringLiteral("link_color_breeze"), fg(A, KCS::View, KCS::LinkText)},
        {QStringLiteral("link_visited_color_breeze"), fg(A, KCS::View, KCS::VisitedText)},
        {QStringLiteral("tooltip_text_breeze"), fg(A, KCS::Tooltip)},
        {QStringLiteral("tooltip_background_breeze"), bg(A, KCS::Tooltip)},
        {QStringLiteral("tooltip_border_breeze"), borders(A, KCS::Tooltip)},
        {QStringLiteral("content_view_bg_breeze"), bg(A, KCS::View)},
    };
    // Menu bars and header bars: the Header set where the scheme has one (as
    // Ember has), else the window's colors and the window manager's.
    const bool header = KCS::isColorSetSupported(scheme, KCS::Header);
    const KCS::ColorSet headerSet = header ? KCS::Header : KCS::Window;
    for (const QString &part : {QStringLiteral("header"), QStringLiteral("titlebar")}) {
        const auto key = [&part](const char *what) {
            return QStringLiteral("theme_%1_%2_breeze").arg(part, QLatin1String(what));
        };
        colors[key("background")] = bg(A, headerSet);
        colors[key("foreground")] = fg(A, headerSet);
        colors[key("background_light")] = bg(A, KCS::Window);
        colors[key("foreground_backdrop")] = fg(I, headerSet);
        colors[key("background_backdrop")] = bg(I, headerSet);
        colors[key("foreground_insensitive")] = fg(D, headerSet);
        colors[key("foreground_insensitive_backdrop")] = fg(D, headerSet);
    }
    if (!header) {
        const KConfigGroup wm = scheme->group(QStringLiteral("WM"));
        colors[QStringLiteral("theme_titlebar_background_breeze")] = wm.readEntry("activeBackground", QColor());
        colors[QStringLiteral("theme_titlebar_foreground_breeze")] = wm.readEntry("activeForeground", QColor());
        colors[QStringLiteral("theme_titlebar_background_backdrop_breeze")] = wm.readEntry("inactiveBackground", QColor());
        colors[QStringLiteral("theme_titlebar_foreground_backdrop_breeze")] = wm.readEntry("inactiveForeground", QColor());
    }

    QFile out(QString::fromLocal8Bit(argv[2]));
    if (!out.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        qWarning("gtk-colors: cannot write %s", argv[2]);
        return 1;
    }
    QTextStream stream(&out);
    stream << "// Generated by gtk/ember/gtk-colors.cpp from " << QFile::decodeName(argv[1]).section(QLatin1Char('/'), -1)
           << ": the colors kde-gtk-config gives Breeze GTK for it.\n\n";
    for (const auto &[name, color] : colors)
        stream << "@define-color " << name << ' ' << color.name() << ";\n";
    return 0;
}
