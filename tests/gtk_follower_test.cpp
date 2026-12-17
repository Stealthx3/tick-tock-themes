// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// The GTK theme follower (gtk/follower/gtkthemefollower.h): choosing Ember's
// color scheme gives GTK apps Ember's GTK theme and libadwaita apps its
// colors; choosing Breeze takes both away and brings back what was there.
// Installing selects nothing, and a GTK theme the person picked stays.
// kde-gtk-config is a stand-in that records the GTK theme.

#include "gtkthemefollower.h"

#include <KConfig>
#include <KConfigGroup>
#include <KSharedConfig>
#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>

using namespace ticktock::themes;

namespace
{
class FakeGtkConfig : public GtkConfigClient
{
public:
    bool running = true;
    QString theme = QStringLiteral("Breeze");
    QStringList calls;

    bool available() const override
    {
        return running;
    }
    QString gtkTheme() const override
    {
        return theme;
    }
    void setGtkTheme(const QString &name) override
    {
        theme = name;
        calls << name;
    }
};

// What kde-gtk-config keeps in ~/.config/gtk-4.0/gtk.css.
const QByteArray kdeGtkConfigImport = QByteArrayLiteral("@import 'colors.css';");
const QByteArray followerImport = QByteArrayLiteral("@import 'ticktock-ember-libadwaita.css';");
} // namespace

class GtkFollowerTest : public QObject
{
    Q_OBJECT

    QTemporaryDir m_dir;
    FakeGtkConfig m_gtk;

    QString path(const QString &name) const
    {
        return m_dir.filePath(name);
    }
    QString gtk4(const QString &name) const
    {
        return path(QStringLiteral("config/gtk-4.0/") + name);
    }
    QByteArray read(const QString &file) const
    {
        QFile f(file);
        return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
    }
    void setScheme(const QString &scheme)
    {
        KConfig globals(path(QStringLiteral("config/kdeglobals")), KConfig::SimpleConfig);
        globals.group(QStringLiteral("General")).writeEntry("ColorScheme", scheme);
        globals.sync();
    }
    GtkFollowChange sync()
    {
        GtkThemeFollower follower(m_gtk, QStringLiteral(LIBADWAITA_COLORS));
        return follower.sync();
    }
    bool libadwaitaColored() const
    {
        return read(gtk4(QStringLiteral("ticktock-ember-libadwaita.css"))) == read(QStringLiteral(LIBADWAITA_COLORS))
            && read(gtk4(QStringLiteral("gtk.css"))).contains(followerImport);
    }

private Q_SLOTS:
    void initTestCase()
    {
        QVERIFY(m_dir.isValid());
        QVERIFY(QDir().mkpath(path(QStringLiteral("config/gtk-4.0"))) && QDir().mkpath(path(QStringLiteral("state"))));
        qputenv("XDG_CONFIG_HOME", path(QStringLiteral("config")).toLocal8Bit());
        qputenv("XDG_STATE_HOME", path(QStringLiteral("state")).toLocal8Bit());
        QVERIFY(!read(QStringLiteral(LIBADWAITA_COLORS)).isEmpty());
    }

    // A fresh start: Plasma's Breeze, kde-gtk-config's own gtk.css.
    void init()
    {
        QFile::remove(path(QStringLiteral("state/ticktockstaterc")));
        KSharedConfig::openStateConfig(QStringLiteral("ticktockstaterc"))->reparseConfiguration();
        QFile::remove(gtk4(QStringLiteral("ticktock-ember-libadwaita.css")));
        QFile css(gtk4(QStringLiteral("gtk.css")));
        QVERIFY(css.open(QIODevice::WriteOnly | QIODevice::Truncate));
        css.write(kdeGtkConfigImport);
        css.close();
        m_gtk = FakeGtkConfig();
        setScheme(QStringLiteral("BreezeLight"));
    }

    // Installed with Breeze chosen: nothing is selected, nothing written.
    void installingSelectsNothing()
    {
        QCOMPARE(sync(), GtkFollowChange::None);
        QCOMPARE(sync(), GtkFollowChange::None);
        QVERIFY(m_gtk.calls.isEmpty());
        QCOMPARE(read(gtk4(QStringLiteral("gtk.css"))), kdeGtkConfigImport);
        QVERIFY(!QFile::exists(gtk4(QStringLiteral("ticktock-ember-libadwaita.css"))));
    }

    // Choosing Ember (the global theme, or Look and Sound's app colors) sets
    // the GTK theme through kde-gtk-config and adds libadwaita's colors beside
    // kde-gtk-config's import. Choosing Breeze removes both.
    void choosingEmberAppliesAndBreezeRemoves()
    {
        QCOMPARE(sync(), GtkFollowChange::None);
        setScheme(QStringLiteral("TickTockEmber"));
        QCOMPARE(sync(), GtkFollowChange::Applied);
        QCOMPARE(m_gtk.theme, QStringLiteral("TickTockEmber"));
        QVERIFY(libadwaitaColored());
        QVERIFY(read(gtk4(QStringLiteral("gtk.css"))).contains(kdeGtkConfigImport));

        QCOMPARE(sync(), GtkFollowChange::Kept);
        QCOMPARE(m_gtk.calls, QStringList{QStringLiteral("TickTockEmber")});

        setScheme(QStringLiteral("BreezeDark"));
        QCOMPARE(sync(), GtkFollowChange::Restored);
        QCOMPARE(m_gtk.theme, QStringLiteral("Breeze"));
        QVERIFY(!QFile::exists(gtk4(QStringLiteral("ticktock-ember-libadwaita.css"))));
        QCOMPARE(read(gtk4(QStringLiteral("gtk.css"))).trimmed(), kdeGtkConfigImport);
        QCOMPARE(sync(), GtkFollowChange::None);
    }

    // The GTK theme Ember replaced comes back, whichever it was.
    void theReplacedThemeComesBack()
    {
        m_gtk.theme = QStringLiteral("Orchis-Dark");
        setScheme(QStringLiteral("TickTockEmber"));
        QCOMPARE(sync(), GtkFollowChange::Applied);
        setScheme(QStringLiteral("BreezeClassic"));
        QCOMPARE(sync(), GtkFollowChange::Restored);
        QCOMPARE(m_gtk.theme, QStringLiteral("Orchis-Dark"));
    }

    // A GTK theme the person picks while Ember is on stays theirs, also when
    // they leave Ember; libadwaita's colors still go with the scheme.
    void thePersonsOwnChoiceStays()
    {
        setScheme(QStringLiteral("TickTockEmber"));
        QCOMPARE(sync(), GtkFollowChange::Applied);
        m_gtk.theme = QStringLiteral("Adwaita-dark");
        QCOMPARE(sync(), GtkFollowChange::Kept);
        QCOMPARE(m_gtk.theme, QStringLiteral("Adwaita-dark"));
        setScheme(QStringLiteral("BreezeDark"));
        QCOMPARE(sync(), GtkFollowChange::LeftAlone);
        QCOMPARE(m_gtk.theme, QStringLiteral("Adwaita-dark"));
        QVERIFY(!QFile::exists(gtk4(QStringLiteral("ticktock-ember-libadwaita.css"))));
    }

    // Already Ember when the follower first runs (the theme was chosen
    // before this was installed): the choice is followed.
    void anEarlierChoiceIsFollowed()
    {
        setScheme(QStringLiteral("TickTockEmber"));
        QCOMPARE(sync(), GtkFollowChange::Applied);
        QCOMPARE(m_gtk.theme, QStringLiteral("TickTockEmber"));
    }

    // Before kde-gtk-config runs, nothing changes and the choice waits.
    void itWaitsForKdeGtkConfig()
    {
        m_gtk.running = false;
        setScheme(QStringLiteral("TickTockEmber"));
        QCOMPARE(sync(), GtkFollowChange::Waiting);
        QVERIFY(m_gtk.calls.isEmpty());
        QVERIFY(!QFile::exists(gtk4(QStringLiteral("ticktock-ember-libadwaita.css"))));
        m_gtk.running = true;
        QCOMPARE(sync(), GtkFollowChange::Applied);
        QCOMPARE(m_gtk.theme, QStringLiteral("TickTockEmber"));
        QVERIFY(libadwaitaColored());
    }

    // kde-gtk-config rewrites gtk.css with its imports; the follower's line
    // survives that, is never added twice, and a stale copy is renewed.
    void theImportIsKeptOnce()
    {
        setScheme(QStringLiteral("TickTockEmber"));
        QCOMPARE(sync(), GtkFollowChange::Applied);
        QFile copy(gtk4(QStringLiteral("ticktock-ember-libadwaita.css")));
        QVERIFY(copy.open(QIODevice::WriteOnly | QIODevice::Truncate));
        copy.write("/* an older package's colors */\n");
        copy.close();
        QCOMPARE(sync(), GtkFollowChange::Kept);
        QVERIFY(libadwaitaColored());
        QCOMPARE(read(gtk4(QStringLiteral("gtk.css"))).count(followerImport), 1);
    }
};

QTEST_GUILESS_MAIN(GtkFollowerTest)

#include "gtk_follower_test.moc"
