// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// Ember's fonts go when Ember goes (gtk/follower/emberfonts.h): Plasma keeps a
// global theme's fonts as defaults, and Breeze's global theme sets none, so
// leaving Ember must take its fonts out of the defaults; a font the person picked,
// and another theme's fonts, stay.

#include "emberfonts.h"

#include <KConfig>
#include <KConfigGroup>
#include <QDir>
#include <QTemporaryDir>
#include <QTest>

using namespace ticktock::themes;

class EmberFontsTest : public QObject
{
    Q_OBJECT

    QTemporaryDir m_dir;

    QString path(const QString &name) const
    {
        return m_dir.filePath(name);
    }
    QString emberFont(const char *group, const char *key) const
    {
        const KConfig ember(QStringLiteral(EMBER_DEFAULTS), KConfig::SimpleConfig);
        return KConfigGroup(&ember, QStringLiteral("kdeglobals")).group(QLatin1String(group)).readEntry(key);
    }
    // What applying a global theme leaves: its package in kdeglobals, its
    // fonts (if any) in kdedefaults.
    void chosen(const QString &package, bool emberFontsInDefaults)
    {
        KConfig globals(path(QStringLiteral("config/kdeglobals")), KConfig::SimpleConfig);
        globals.group(QStringLiteral("KDE")).writeEntry("LookAndFeelPackage", package);
        globals.sync();
        KConfig defaults(path(QStringLiteral("config/kdedefaults/kdeglobals")), KConfig::SimpleConfig);
        defaults.group(QStringLiteral("General")).writeEntry("ColorScheme", QStringLiteral("TickTockEmber"));
        if (emberFontsInDefaults) {
            for (const char *key : {"font", "fixed", "menuFont", "toolBarFont", "smallestReadableFont"})
                defaults.group(QStringLiteral("General")).writeEntry(key, emberFont("General", key));
            defaults.group(QStringLiteral("WM")).writeEntry("activeFont", emberFont("WM", "activeFont"));
        }
        defaults.sync();
    }
    QString inDefaults(const char *group, const char *key) const
    {
        const KConfig defaults(path(QStringLiteral("config/kdedefaults/kdeglobals")), KConfig::SimpleConfig);
        return KConfigGroup(&defaults, QLatin1String(group)).readEntry(key, QString());
    }

private Q_SLOTS:
    void initTestCase()
    {
        QVERIFY(m_dir.isValid());
        QVERIFY(QDir().mkpath(path(QStringLiteral("config/kdedefaults"))));
        qputenv("XDG_CONFIG_HOME", path(QStringLiteral("config")).toLocal8Bit());
        QVERIFY(emberFont("General", "font").startsWith(QLatin1String("Figtree,")));
    }

    void init()
    {
        QFile::remove(path(QStringLiteral("config/konsolerc")));
        QFile::remove(path(QStringLiteral("config/kdeglobals")));
        QFile::remove(path(QStringLiteral("config/kdedefaults/kdeglobals")));
    }

    void emberKeepsItsFonts()
    {
        chosen(QStringLiteral("org.ticktock.ember.desktop"), true);
        QVERIFY(EmberFonts::emberChosen());
        QVERIFY(EmberFonts(QStringLiteral(EMBER_DEFAULTS)).sync().isEmpty());
        chosen(QStringLiteral("org.ticktock.ember.still.desktop"), true);
        QVERIFY(EmberFonts(QStringLiteral(EMBER_DEFAULTS)).sync().isEmpty());
        QCOMPARE(inDefaults("General", "font"), emberFont("General", "font"));
    }

    // Breeze after Ember: Ember's fonts go, Plasma's own fonts come back; the
    // rest of the defaults stay.
    void leavingEmberTakesItsFontsAway()
    {
        chosen(QStringLiteral("org.kde.breezedark.desktop"), true);
        QVERIFY(!EmberFonts::emberChosen());
        const QHash<QString, QStringList> removed = EmberFonts(QStringLiteral(EMBER_DEFAULTS)).sync();
        QCOMPARE(removed.value(QStringLiteral("General")).size(), 5);
        QCOMPARE(removed.value(QStringLiteral("WM")), QStringList{QStringLiteral("activeFont")});
        for (const char *key : {"font", "fixed", "menuFont", "toolBarFont", "smallestReadableFont"})
            QVERIFY2(inDefaults("General", key).isEmpty(), key);
        QVERIFY(inDefaults("WM", "activeFont").isEmpty());
        QCOMPARE(inDefaults("General", "ColorScheme"), QStringLiteral("TickTockEmber"));
        QVERIFY(EmberFonts(QStringLiteral(EMBER_DEFAULTS)).sync().isEmpty());
    }

    // A font the person picked is theirs: it is in kdeglobals itself, and stays.
    void thePersonsFontStays()
    {
        chosen(QStringLiteral("org.kde.breeze.desktop"), true);
        KConfig globals(path(QStringLiteral("config/kdeglobals")), KConfig::SimpleConfig);
        globals.group(QStringLiteral("General")).writeEntry("font", QStringLiteral("Cantarell,11,-1,5,400,0,0,0,0,0,0,0,0,0,0,1"));
        globals.sync();
        EmberFonts(QStringLiteral(EMBER_DEFAULTS)).sync();
        const KConfig after(path(QStringLiteral("config/kdeglobals")), KConfig::SimpleConfig);
        QCOMPARE(KConfigGroup(&after, QStringLiteral("General")).readEntry("font"), QStringLiteral("Cantarell,11,-1,5,400,0,0,0,0,0,0,0,0,0,0,1"));
    }

    // Another global theme's own fonts are its, not Ember's: they stay.
    void anotherThemesFontsStay()
    {
        chosen(QStringLiteral("com.example.other.desktop"), false);
        KConfig defaults(path(QStringLiteral("config/kdedefaults/kdeglobals")), KConfig::SimpleConfig);
        defaults.group(QStringLiteral("General")).writeEntry("font", QStringLiteral("Inter,11,-1,5,400,0,0,0,0,0,0,0,0,0,0,1"));
        defaults.sync();
        QVERIFY(EmberFonts(QStringLiteral(EMBER_DEFAULTS)).sync().isEmpty());
        QCOMPARE(inDefaults("General", "font"), QStringLiteral("Inter,11,-1,5,400,0,0,0,0,0,0,0,0,0,0,1"));
    }

    QString konsoleDefault() const
    {
        const KConfig konsole(path(QStringLiteral("config/konsolerc")), KConfig::SimpleConfig);
        return KConfigGroup(&konsole, QStringLiteral("Desktop Entry")).readEntry("DefaultProfile", QString());
    }

    // Konsole: Ember's profile is the default while Ember is chosen, and goes
    // with it; a profile the person chose stays, with Ember and after it.
    void konsoleFollowsEmber()
    {
        chosen(QStringLiteral("org.ticktock.ember.desktop"), true);
        QCOMPARE(EmberFonts::syncKonsole(), EmberFonts::KonsoleChange::Set);
        QCOMPARE(konsoleDefault(), QLatin1String(EmberFonts::KonsoleProfile));
        QCOMPARE(EmberFonts::syncKonsole(), EmberFonts::KonsoleChange::None);
        chosen(QStringLiteral("org.kde.breezedark.desktop"), true);
        QCOMPARE(EmberFonts::syncKonsole(), EmberFonts::KonsoleChange::Removed);
        QVERIFY(konsoleDefault().isEmpty());
    }
    void thePersonsKonsoleProfileStays()
    {
        KConfig konsole(path(QStringLiteral("config/konsolerc")), KConfig::SimpleConfig);
        konsole.group(QStringLiteral("Desktop Entry")).writeEntry("DefaultProfile", QStringLiteral("Mine.profile"));
        konsole.sync();
        chosen(QStringLiteral("org.ticktock.ember.desktop"), true);
        QCOMPARE(EmberFonts::syncKonsole(), EmberFonts::KonsoleChange::None);
        chosen(QStringLiteral("org.kde.breeze.desktop"), true);
        QCOMPARE(EmberFonts::syncKonsole(), EmberFonts::KonsoleChange::None);
        QCOMPARE(konsoleDefault(), QStringLiteral("Mine.profile"));
    }

    // Plain Plasma that never had Ember: nothing to do.
    void neverEmberNothingToDo()
    {
        chosen(QStringLiteral("org.kde.breeze.desktop"), false);
        QVERIFY(EmberFonts(QStringLiteral(EMBER_DEFAULTS)).sync().isEmpty());
    }
};

QTEST_GUILESS_MAIN(EmberFontsTest)

#include "ember_fonts_test.moc"
