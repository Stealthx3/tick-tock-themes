// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// The Tick-Tock Ember global theme as Plasma loads it (docs/plasma-theme.md):
// a Plasma/LookAndFeel package whose defaults apply Ember's color scheme and
// Plasma style, with Breeze's global theme behind it for every screen it does
// not carry.

#include <KConfig>
#include <KConfigGroup>
#include <KPackage/Package>
#include <KPackage/PackageLoader>
#include <QTest>

class PlasmaGlobalThemeTest : public QObject
{
    Q_OBJECT

    KPackage::Package m_package;

private Q_SLOTS:
    void initTestCase()
    {
        m_package = KPackage::PackageLoader::self()->loadPackage(QStringLiteral("Plasma/LookAndFeel"));
        if (!m_package.hasValidStructure())
            QSKIP("No Plasma/LookAndFeel package structure (plasma-workspace is not installed)");
        m_package.setPath(QStringLiteral("org.ticktock.ember.desktop"));
    }

    void loads()
    {
        QVERIFY(m_package.isValid());
        QCOMPARE(m_package.metadata().pluginId(), QStringLiteral("org.ticktock.ember.desktop"));
        QCOMPARE(m_package.metadata().name(), QStringLiteral("Tick-Tock Ember"));
    }

    void defaultsApplyEmber()
    {
        const QString defaults = m_package.filePath("defaults");
        QVERIFY(!defaults.isEmpty());
        QVERIFY(defaults.contains(QLatin1String("org.ticktock.ember.desktop")));
        KConfig config(defaults, KConfig::SimpleConfig);
        const auto entry = [&config](const QString &file, const QString &group, const char *key) {
            return KConfigGroup(&config, file).group(group).readEntry(key);
        };
        QCOMPARE(entry(QStringLiteral("kdeglobals"), QStringLiteral("General"), "ColorScheme"), QStringLiteral("TickTockEmber"));
        QCOMPARE(entry(QStringLiteral("plasmarc"), QStringLiteral("Theme"), "name"), QStringLiteral("org.ticktock.ember"));
        QCOMPARE(entry(QStringLiteral("kdeglobals"), QStringLiteral("Icons"), "Theme"), QStringLiteral("org.ticktock.ember"));
        QCOMPARE(entry(QStringLiteral("kcminputrc"), QStringLiteral("Mouse"), "cursorTheme"), QStringLiteral("breeze_cursors"));
    }

    // Its own previews, not Breeze's (live walk LW-76: System Settings showed
    // a Breeze screenshot for Ember).
    void itsPreviewsAreEmbers()
    {
        for (const char *name : {"preview", "fullscreenpreview"}) {
            const QString file = m_package.filePath(name);
            QVERIFY2(!file.isEmpty(), name);
            QVERIFY2(file.contains(QLatin1String("org.ticktock.ember.desktop")), qPrintable(file));
        }
    }

    void breezeCarriesTheRest()
    {
        const QString splash = m_package.filePath("splashmainscript");
        if (splash.isEmpty())
            QSKIP("Breeze's global theme is not installed");
        QVERIFY2(splash.contains(QLatin1String("org.kde.breeze.desktop")), qPrintable(splash));
    }
};

QTEST_GUILESS_MAIN(PlasmaGlobalThemeTest)
#include "plasma_global_theme_test.moc"
