// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// The Tick-Tock Ember global themes as Plasma loads them (docs/plasma-theme.md):
// Ember, and Ember Still with reduced motion. Each is a Plasma/LookAndFeel
// package whose defaults apply Ember's color scheme, Plasma style and its own
// splash, with Breeze's global theme behind it for every screen it does not
// carry.

#include <KConfig>
#include <KConfigGroup>
#include <KPackage/Package>
#include <KPackage/PackageLoader>
#include <QTest>

#include <tuple>

class PlasmaGlobalThemeTest : public QObject
{
    Q_OBJECT

    static KPackage::Package package()
    {
        KPackage::Package p = KPackage::PackageLoader::self()->loadPackage(QStringLiteral("Plasma/LookAndFeel"));
        p.setPath(QString::fromLatin1(QTest::currentDataTag()));
        return p;
    }
    static void packages()
    {
        QTest::addColumn<QString>("name");
        QTest::newRow("org.ticktock.ember.desktop") << QStringLiteral("Tick-Tock Ember");
        QTest::newRow("org.ticktock.ember.still.desktop") << QStringLiteral("Tick-Tock Ember Still");
    }

private Q_SLOTS:
    void initTestCase()
    {
        if (!KPackage::PackageLoader::self()->loadPackage(QStringLiteral("Plasma/LookAndFeel")).hasValidStructure())
            QSKIP("No Plasma/LookAndFeel package structure (plasma-workspace is not installed)");
    }

    void loads_data() { packages(); }
    void loads()
    {
        QFETCH(QString, name);
        const KPackage::Package p = package();
        QVERIFY(p.isValid());
        QCOMPARE(p.metadata().pluginId(), QString::fromLatin1(QTest::currentDataTag()));
        QCOMPARE(p.metadata().name(), name);
    }

    void defaultsApplyEmber_data() { packages(); }
    void defaultsApplyEmber()
    {
        const QString id = QString::fromLatin1(QTest::currentDataTag());
        const QString defaults = package().filePath("defaults");
        QVERIFY2(defaults.contains(id), qPrintable(defaults));
        KConfig config(defaults, KConfig::SimpleConfig);
        const auto entry = [&config](const QString &file, const QString &group, const char *key) {
            return KConfigGroup(&config, file).group(group).readEntry(key);
        };
        QCOMPARE(entry(QStringLiteral("kdeglobals"), QStringLiteral("General"), "ColorScheme"), QStringLiteral("TickTockEmber"));
        QCOMPARE(entry(QStringLiteral("plasmarc"), QStringLiteral("Theme"), "name"), QStringLiteral("org.ticktock.ember"));
        QCOMPARE(entry(QStringLiteral("kdeglobals"), QStringLiteral("Icons"), "Theme"), QStringLiteral("org.ticktock.ember"));
        QCOMPARE(entry(QStringLiteral("kcminputrc"), QStringLiteral("Mouse"), "cursorTheme"), QStringLiteral("breeze_cursors"));
        QCOMPARE(entry(QStringLiteral("kdeglobals"), QStringLiteral("KDE"), "widgetStyle"), QStringLiteral("TickTockEmber"));
        QCOMPARE(entry(QStringLiteral("ksplashrc"), QStringLiteral("KSplash"), "Theme"), id);
    }

    // Inter, the artbook's typeface (p. 41), at the plates' size and Medium
    // (the maintainer, 2026-12-17): 11.5 pt, and 9 pt for the smallest
    // readable text. The fixed-width font stays Plasma's.
    void defaultsSetInter_data() { packages(); }
    void defaultsSetInter()
    {
        KConfig config(package().filePath("defaults"), KConfig::SimpleConfig);
        const KConfigGroup globals(&config, QStringLiteral("kdeglobals"));
        // QFont::toString(): family, point size, pixel size, style hint, weight, ...
        const QString general = QStringLiteral("General"), wm = QStringLiteral("WM");
        for (const auto &[group, key, size] : {std::tuple{general, "font", 11.5}, {general, "menuFont", 11.5}, {general, "toolBarFont", 11.5},
                                               {general, "smallestReadableFont", 9.0}, {wm, "activeFont", 11.5}}) {
            const QStringList f = globals.group(group).readEntry(key).split(QLatin1Char(','));
            QVERIFY2(f.size() >= 16, key);
            QCOMPARE(f.at(0), QStringLiteral("Inter"));
            QCOMPARE(f.at(1).toDouble(), size);
            QCOMPARE(f.at(4).toInt(), 500); // Medium
        }
        QVERIFY(!globals.group(general).hasKey("fixed"));
        // Plasma 6.6 and 6.7 look for this key under [General] before they apply a
        // global theme's fonts at all.
        QCOMPARE(globals.group(general).readEntry("activeFont"), globals.group(wm).readEntry("activeFont"));
    }

    // Its own previews and splash, not Breeze's (live walk LW-76: System
    // Settings showed a Breeze screenshot for Ember).
    void itsPreviewsAndSplashAreItsOwn_data() { packages(); }
    void itsPreviewsAndSplashAreItsOwn()
    {
        for (const char *name : {"preview", "fullscreenpreview", "splashpreview", "splashmainscript"}) {
            const QString file = package().filePath(name);
            QVERIFY2(file.contains(QString::fromLatin1(QTest::currentDataTag())), qPrintable(QLatin1String(name) + QLatin1String(": ") + file));
        }
    }

    void breezeCarriesTheRest()
    {
        KPackage::Package p = KPackage::PackageLoader::self()->loadPackage(QStringLiteral("Plasma/LookAndFeel"));
        p.setPath(QStringLiteral("org.ticktock.ember.desktop"));
        const QString logout = p.filePath("logoutmainscript");
        if (logout.isEmpty())
            QSKIP("Breeze's global theme is not installed");
        QVERIFY2(logout.contains(QLatin1String("org.kde.breeze.desktop")), qPrintable(logout));
    }
};

QTEST_GUILESS_MAIN(PlasmaGlobalThemeTest)
#include "plasma_global_theme_test.moc"
