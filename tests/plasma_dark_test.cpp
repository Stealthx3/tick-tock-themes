// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// With Ember's color scheme applied (kdeglobals as plasma-apply-colorscheme
// writes it, in a private config), Qt under the KDE platform theme tells every
// application the system is dark: QStyleHints::colorScheme() is Dark
// (maintainer, 2026-12-13). Skipped (77) where the KDE platform theme
// (plasma-integration) is not installed: the color scheme test checks the
// luminance rule it applies everywhere.

#include <QFile>
#include <QGuiApplication>
#include <QStyleHints>
#include <QTemporaryDir>
#include <cstdio>

int main(int argc, char **argv)
{
    QTemporaryDir config;
    if (!config.isValid())
        return 1;
    // kdeglobals: the scheme's name and its colors, as an applied scheme is.
    QFile scheme(QStringLiteral(COLOR_SCHEME));
    QFile globals(config.filePath(QStringLiteral("kdeglobals")));
    if (!scheme.open(QIODevice::ReadOnly) || !globals.open(QIODevice::WriteOnly)) {
        std::printf("FAIL: cannot read %s or write kdeglobals\n", COLOR_SCHEME);
        return 1;
    }
    globals.write(scheme.readAll());
    globals.write("\n[General]\nColorScheme=TickTockEmber\n");
    globals.close();
    qputenv("XDG_CONFIG_HOME", config.path().toLocal8Bit());
    qputenv("QT_QPA_PLATFORMTHEME", "kde");

    QGuiApplication app(argc, argv);
    const Qt::ColorScheme seen = QGuiApplication::styleHints()->colorScheme();
    if (seen == Qt::ColorScheme::Unknown) {
        std::printf("SKIP: the KDE platform theme is not installed here (colorScheme Unknown)\n");
        return 77;
    }
    if (seen != Qt::ColorScheme::Dark) {
        std::printf("FAIL: Ember applied, Qt reports colorScheme %d, not Dark (%d)\n", int(seen), int(Qt::ColorScheme::Dark));
        return 1;
    }
    std::printf("PASS: Ember applied, Qt reports colorScheme Dark\n");
    return 0;
}
