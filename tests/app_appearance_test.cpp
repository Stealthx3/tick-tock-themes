// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// The app colors a Tick-Tock theme asks for (src/host/kcms/look/appappearance.h):
// applied on a pick, restored on a switch away or an opt-out, never over a
// scheme the person chose since. plasma-apply-colorscheme is a stub here that
// writes kdeglobals and logs each call.

#include "appappearance.h"

#include <KConfig>
#include <KConfigGroup>
#include <KSharedConfig>
#include <QDir>
#include <QFile>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

using namespace ticktock::themes;

class AppAppearanceTest : public QObject
{
    Q_OBJECT

    QTemporaryDir m_dir;

    QString path(const QString &name) const
    {
        return m_dir.filePath(name);
    }
    void setScheme(const QString &scheme)
    {
        KConfig globals(path(QStringLiteral("config/kdeglobals")), KConfig::SimpleConfig);
        globals.group(QStringLiteral("General")).writeEntry("ColorScheme", scheme);
        globals.sync();
    }
    QStringList calls() const
    {
        QFile log(path(QStringLiteral("applied.log")));
        if (!log.open(QIODevice::ReadOnly))
            return {};
        return QString::fromUtf8(log.readAll()).split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    }
    QString recorded(const char *key) const
    {
        KSharedConfig::Ptr state = KSharedConfig::openStateConfig(QStringLiteral("ticktockstaterc"));
        state->reparseConfiguration();
        return state->group(QStringLiteral("AppAppearance")).readEntry(key, QString());
    }

private Q_SLOTS:
    void initTestCase()
    {
        QVERIFY(m_dir.isValid());
        QVERIFY(QDir().mkpath(path(QStringLiteral("config"))) && QDir().mkpath(path(QStringLiteral("state"))));
        qputenv("XDG_CONFIG_HOME", path(QStringLiteral("config")).toLocal8Bit());
        qputenv("XDG_STATE_HOME", path(QStringLiteral("state")).toLocal8Bit());
        QStandardPaths::setTestModeEnabled(false);
        // The stub: applies by writing kdeglobals, as the real one does, and
        // logs the call. "fail" makes it fail.
        QFile stub(path(QStringLiteral("apply-colorscheme")));
        QVERIFY(stub.open(QIODevice::WriteOnly));
        stub.write(QStringLiteral("#!/bin/sh\n[ \"$1\" = fail ] && exit 1\n"
                                  "printf '[General]\\nColorScheme=%s\\n' \"$1\" > '%1'\n"
                                  "echo \"$1\" >> '%2'\n")
                       .arg(path(QStringLiteral("config/kdeglobals")), path(QStringLiteral("applied.log")))
                       .toUtf8());
        stub.close();
        QVERIFY(stub.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
        qputenv("TICKTOCK_APPLY_COLORSCHEME", path(QStringLiteral("apply-colorscheme")).toLocal8Bit());
    }

    void init()
    {
        QFile::remove(path(QStringLiteral("applied.log")));
        QFile::remove(path(QStringLiteral("state/ticktockstaterc")));
        KSharedConfig::openStateConfig(QStringLiteral("ticktockstaterc"))->reparseConfiguration();
        setScheme(QStringLiteral("BreezeLight"));
    }

    // Picked: Ember's dark scheme is applied, and what it replaced recorded.
    // Picked again: nothing to do.
    void aPickApplies()
    {
        QCOMPARE(updateAppAppearance(QStringLiteral("TickTockEmber"), true), AppAppearanceChange::Applied);
        QCOMPARE(calls(), QStringList{QStringLiteral("TickTockEmber")});
        QCOMPARE(currentColorScheme(), QStringLiteral("TickTockEmber"));
        QCOMPARE(recorded("Applied"), QStringLiteral("TickTockEmber"));
        QCOMPARE(recorded("Replaced"), QStringLiteral("BreezeLight"));
        QCOMPARE(updateAppAppearance(QStringLiteral("TickTockEmber"), true), AppAppearanceChange::Kept);
        QCOMPARE(calls().size(), 1);
    }

    // A theme that asks for none (or the Plasma theme): the scheme it
    // replaced comes back, and the record goes.
    void aSwitchAwayRestores()
    {
        QCOMPARE(updateAppAppearance(QStringLiteral("TickTockEmber"), true), AppAppearanceChange::Applied);
        QCOMPARE(updateAppAppearance(QString(), true), AppAppearanceChange::Restored);
        QCOMPARE(calls(), (QStringList{QStringLiteral("TickTockEmber"), QStringLiteral("BreezeLight")}));
        QCOMPARE(currentColorScheme(), QStringLiteral("BreezeLight"));
        QVERIFY(recorded("Applied").isEmpty());
        QCOMPARE(updateAppAppearance(QString(), true), AppAppearanceChange::None);
        QCOMPARE(calls().size(), 2);
    }

    // The box turned off: restored the same way; before any apply, nothing.
    void anOptOutRestoresOrDoesNothing()
    {
        QCOMPARE(updateAppAppearance(QStringLiteral("TickTockEmber"), false), AppAppearanceChange::None);
        QVERIFY(calls().isEmpty());
        QCOMPARE(currentColorScheme(), QStringLiteral("BreezeLight"));
        QCOMPARE(updateAppAppearance(QStringLiteral("TickTockEmber"), true), AppAppearanceChange::Applied);
        QCOMPARE(updateAppAppearance(QStringLiteral("TickTockEmber"), false), AppAppearanceChange::Restored);
        QCOMPARE(currentColorScheme(), QStringLiteral("BreezeLight"));
    }

    // The person chose another scheme in System Settings since: switching
    // away leaves theirs, and forgets the record.
    void theirOwnChoiceStays()
    {
        QCOMPARE(updateAppAppearance(QStringLiteral("TickTockEmber"), true), AppAppearanceChange::Applied);
        setScheme(QStringLiteral("Oxygen"));
        QCOMPARE(updateAppAppearance(QString(), true), AppAppearanceChange::LeftAlone);
        QCOMPARE(calls().size(), 1);
        QCOMPARE(currentColorScheme(), QStringLiteral("Oxygen"));
        QVERIFY(recorded("Applied").isEmpty());
        // Picked again later: what it now replaces is theirs.
        QCOMPARE(updateAppAppearance(QStringLiteral("TickTockEmber"), true), AppAppearanceChange::Applied);
        QCOMPARE(recorded("Replaced"), QStringLiteral("Oxygen"));
    }

    // A failed apply changes nothing and records nothing.
    void aFailureRecordsNothing()
    {
        QCOMPARE(updateAppAppearance(QStringLiteral("fail"), true), AppAppearanceChange::Failed);
        QCOMPARE(currentColorScheme(), QStringLiteral("BreezeLight"));
        QVERIFY(recorded("Applied").isEmpty());
    }
};

QTEST_GUILESS_MAIN(AppAppearanceTest)
#include "app_appearance_test.moc"
