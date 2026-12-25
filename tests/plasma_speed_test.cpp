// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// The global animation speed is Plasma's (src/renderer/plasmaspeed.h;
// docs/settings-conventions.md): Plasma's key wins, Tick-Tock's old
// [Animation] AllEffects is honoured until the one-time copy, and the copy
// runs once and never deletes.

#include "plasmaspeed.h"

#include <KConfigGroup>
#include <QTemporaryDir>
#include <QTest>

using namespace ticktock::themes;

class PlasmaSpeedTest : public QObject
{
    Q_OBJECT

    QTemporaryDir m_dir;
    KSharedConfigPtr m_rc, m_globals;

    void write(const KSharedConfigPtr &c, const char *group, const char *key, const QVariant &value)
    {
        KConfigGroup g(c, QString::fromLatin1(group));
        if (value.isValid())
            g.writeEntry(key, value);
        else
            g.deleteEntry(key);
        g.sync();
    }

private Q_SLOTS:
    void initTestCase()
    {
        QVERIFY(m_dir.isValid());
        qputenv("XDG_CONFIG_HOME", QFile::encodeName(m_dir.path()));
        qputenv("XDG_CONFIG_DIRS", QFile::encodeName(m_dir.filePath(QStringLiteral("none"))));
    }
    void init()
    {
        QFile::remove(m_dir.filePath(QStringLiteral("ticktockrc")));
        QFile::remove(m_dir.filePath(QStringLiteral("kdeglobals")));
        m_rc = KSharedConfig::openConfig(m_dir.filePath(QStringLiteral("ticktockrc")), KConfig::SimpleConfig);
        m_globals = KSharedConfig::openConfig(m_dir.filePath(QStringLiteral("kdeglobals")), KConfig::SimpleConfig);
        m_rc->reparseConfiguration();
        m_globals->reparseConfiguration();
    }

    void steps()
    {
        QCOMPARE(speedStepFactor(QStringLiteral("off")), 0.0);
        QCOMPARE(speedStepFactor(QStringLiteral("faster")), 0.5);
        QCOMPARE(speedStepFactor(QStringLiteral("standard")), 1.0);
        QCOMPARE(speedStepFactor(QStringLiteral("slow")), 2.0);
        QCOMPARE(speedStepFactor(QStringLiteral("slower")), 2.0);
        QCOMPARE(speedStepFactor(QStringLiteral("0")), 0.0); // the Enum's index
        QCOMPARE(speedStepFactor(QStringLiteral("5")), 2.0);
        QVERIFY(!speedStepFactor(QStringLiteral("brisk")));
        QVERIFY(!speedStepFactor(QString()));
    }

    void standardWithNothingSet()
    {
        QCOMPARE(allEffectsFactor(m_rc, m_globals), 1.0);
    }

    void plasmasKeyWins()
    {
        write(m_rc, "Animation", "AllEffects", QStringLiteral("slower"));
        write(m_globals, "KDE", "AnimationDurationFactor", 0.25);
        QCOMPARE(allEffectsFactor(m_rc, m_globals), 0.25);
        write(m_globals, "KDE", "AnimationDurationFactor", 0.0);
        QCOMPARE(allEffectsFactor(m_rc, m_globals), 0.0); // off
        write(m_globals, "KDE", "AnimationDurationFactor", -3.0);
        QCOMPARE(allEffectsFactor(m_rc, m_globals), 0.0);
    }

    void oldKeyUntilMoved()
    {
        write(m_rc, "Animation", "AllEffects", QStringLiteral("faster"));
        QCOMPARE(allEffectsFactor(m_rc, m_globals), 0.5);
        write(m_rc, "Animation", "MovedToPlasma", true);
        QCOMPARE(allEffectsFactor(m_rc, m_globals), 1.0); // ignored after the move
    }

    void copiesOnce()
    {
        write(m_rc, "Animation", "AllEffects", QStringLiteral("slower"));
        QVERIFY(moveAllEffectsToPlasma(m_rc, m_globals));
        QCOMPARE(KConfigGroup(m_globals, QStringLiteral("KDE")).readEntry("AnimationDurationFactor", 0.0), 2.0);
        QVERIFY(KConfigGroup(m_rc, QStringLiteral("Animation")).readEntry("MovedToPlasma", false));
        QCOMPARE(KConfigGroup(m_rc, QStringLiteral("Animation")).readEntry("AllEffects", QString()), QStringLiteral("slower")); // never deleted
        QCOMPARE(allEffectsFactor(m_rc, m_globals), 2.0);

        // Plasma's slider back to 1x deletes its key: the old key stays ignored,
        // and the copy does not run again.
        write(m_globals, "KDE", "AnimationDurationFactor", QVariant());
        QCOMPARE(allEffectsFactor(m_rc, m_globals), 1.0);
        QVERIFY(!moveAllEffectsToPlasma(m_rc, m_globals));
        QVERIFY(!KConfigGroup(m_globals, QStringLiteral("KDE")).hasKey("AnimationDurationFactor"));
    }

    void keepsPlasmasOwnChoice()
    {
        write(m_rc, "Animation", "AllEffects", QStringLiteral("slower"));
        write(m_globals, "KDE", "AnimationDurationFactor", 0.5);
        QVERIFY(moveAllEffectsToPlasma(m_rc, m_globals));
        QCOMPARE(KConfigGroup(m_globals, QStringLiteral("KDE")).readEntry("AnimationDurationFactor", 0.0), 0.5);
    }

    void standardIsNotWritten()
    {
        write(m_rc, "Animation", "AllEffects", QStringLiteral("standard"));
        QVERIFY(moveAllEffectsToPlasma(m_rc, m_globals));
        QVERIFY(!KConfigGroup(m_globals, QStringLiteral("KDE")).hasKey("AnimationDurationFactor"));
        QVERIFY(KConfigGroup(m_rc, QStringLiteral("Animation")).readEntry("MovedToPlasma", false));
    }

    void nothingToCopy()
    {
        QVERIFY(!moveAllEffectsToPlasma(m_rc, m_globals));
        QVERIFY(!KConfigGroup(m_rc, QStringLiteral("Animation")).hasKey("MovedToPlasma"));
    }
};

QTEST_GUILESS_MAIN(PlasmaSpeedTest)
#include "plasma_speed_test.moc"
