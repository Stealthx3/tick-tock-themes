// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "plasmastyle.h"
#include "rcfilewatch.h"

#include <QEvent>
#include <QFileInfo>
#include <QGuiApplication>
#include <QStandardPaths>

#if TICKTOCK_THEMES_HAVE_KDE
#include <KColorScheme>
#include <KConfigGroup>
#include <KConfigWatcher>
#include <KSharedConfig>
#endif

namespace
{
const QLatin1String StyleBase("plasma/desktoptheme/");

// A style id becomes a folder name under the data directories: never a path.
bool isStyleName(const QString &name)
{
    return !name.isEmpty() && !name.contains(QLatin1Char('/')) && !name.contains(QLatin1Char('\\')) && name != QLatin1String(".")
        && name != QLatin1String("..");
}
} // namespace

struct PlasmaStyle::Private {
    QString name;
    QString extras;
    bool ownColors = false;
    QColor window, windowText, base, text, button, highlight, highlightedText;
#if TICKTOCK_THEMES_HAVE_KDE
    KSharedConfigPtr plasmarc;
    KConfigWatcher::Ptr watcher;
#endif
};

PlasmaStyle::PlasmaStyle(QObject *parent)
    : QObject(parent)
    , d(std::make_unique<Private>())
{
    if (QCoreApplication::instance())
        QCoreApplication::instance()->installEventFilter(this);
#if TICKTOCK_THEMES_HAVE_KDE
    d->plasmarc = KSharedConfig::openConfig(QStringLiteral("plasmarc"));
    d->watcher = KConfigWatcher::create(d->plasmarc);
    connect(d->watcher.data(), &KConfigWatcher::configChanged, this, [this](const KConfigGroup &group) {
        if (group.name() == QLatin1String("Theme"))
            reload();
    });
    // The file too: plasma-apply-desktoptheme, like kwriteconfig6 --notify,
    // may exit before its asynchronous ConfigChanged goes out (RcFileWatch).
    connect(new ticktock::themes::RcFileWatch(QStringLiteral("plasmarc"), this), &ticktock::themes::RcFileWatch::changed, this, &PlasmaStyle::reload);
#endif
    reload();
}

PlasmaStyle::~PlasmaStyle() = default;

void PlasmaStyle::reload()
{
    QString name;
#if TICKTOCK_THEMES_HAVE_KDE
    d->plasmarc->reparseConfiguration();
    name = KConfigGroup(d->plasmarc, QStringLiteral("Theme")).readEntry("name", QStringLiteral("default"));
#endif
    const bool valid = isStyleName(name);

    QString extras;
    if (valid) {
        const QString found = QStandardPaths::locate(QStandardPaths::GenericDataLocation, StyleBase + name + QLatin1String("/ticktock/theme.json"));
        if (!found.isEmpty())
            extras = QFileInfo(found).absolutePath();
    }

    const QPalette palette = QGuiApplication::palette();
    auto role = [&palette](QPalette::ColorRole r) {
        return palette.color(QPalette::Active, r);
    };
    QColor window = role(QPalette::Window), windowText = role(QPalette::WindowText), base = role(QPalette::Base), text = role(QPalette::Text),
           button = role(QPalette::Button), highlight = role(QPalette::Highlight), highlightedText = role(QPalette::HighlightedText);
    bool ownColors = false;
#if TICKTOCK_THEMES_HAVE_KDE
    const QString colorsFile = valid ? QStandardPaths::locate(QStandardPaths::GenericDataLocation, StyleBase + name + QLatin1String("/colors")) : QString();
    if (!colorsFile.isEmpty()) {
        // As KSvg reads a style's colors (KSvg::ImageSet).
        KSharedConfigPtr colors = KSharedConfig::openConfig(colorsFile, KConfig::SimpleConfig);
        colors->reparseConfiguration();
        const KColorScheme windowSet(QPalette::Active, KColorScheme::Window, colors);
        const KColorScheme viewSet(QPalette::Active, KColorScheme::View, colors);
        const KColorScheme buttonSet(QPalette::Active, KColorScheme::Button, colors);
        const KColorScheme selectionSet(QPalette::Active, KColorScheme::Selection, colors);
        window = windowSet.background().color();
        windowText = windowSet.foreground().color();
        base = viewSet.background().color();
        text = viewSet.foreground().color();
        button = buttonSet.background().color();
        highlight = selectionSet.background().color();
        highlightedText = selectionSet.foreground().color();
        ownColors = true;
    }
#endif

    const bool same = name == d->name && extras == d->extras && ownColors == d->ownColors && window == d->window && windowText == d->windowText
        && base == d->base && text == d->text && button == d->button && highlight == d->highlight && highlightedText == d->highlightedText;
    if (same)
        return;
    d->name = name;
    d->extras = extras;
    d->ownColors = ownColors;
    d->window = window;
    d->windowText = windowText;
    d->base = base;
    d->text = text;
    d->button = button;
    d->highlight = highlight;
    d->highlightedText = highlightedText;
    Q_EMIT changed();
}

bool PlasmaStyle::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == QCoreApplication::instance() && event->type() == QEvent::ApplicationPaletteChange)
        reload();
    return QObject::eventFilter(watched, event);
}

QString PlasmaStyle::name() const
{
    return d->name;
}
QString PlasmaStyle::extras() const
{
    return d->extras;
}
bool PlasmaStyle::ownColors() const
{
    return d->ownColors;
}
QString PlasmaStyle::backend() const
{
    return TICKTOCK_THEMES_HAVE_KDE ? QStringLiteral("kde") : QStringLiteral("palette");
}
QColor PlasmaStyle::window() const
{
    return d->window;
}
QColor PlasmaStyle::windowText() const
{
    return d->windowText;
}
QColor PlasmaStyle::base() const
{
    return d->base;
}
QColor PlasmaStyle::text() const
{
    return d->text;
}
QColor PlasmaStyle::button() const
{
    return d->button;
}
QColor PlasmaStyle::highlight() const
{
    return d->highlight;
}
QColor PlasmaStyle::highlightedText() const
{
    return d->highlightedText;
}

#include "moc_plasmastyle.cpp"
