// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// The org.ticktock.ember sound theme (docs/plasma-theme.md): a freedesktop
// sound theme with Ember's sounds under the desktop's event names, inheriting
// Ocean, Plasma's default, for the events Ember has no sound for.

#include "theme.h"

#include <QFile>
#include <QSettings>
#include <QTest>

using namespace ticktock::themes;

class PlasmaSoundThemeTest : public QObject
{
    Q_OBJECT

    static QByteArray contents(const QString &path)
    {
        QFile file(path);
        return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
    }

private Q_SLOTS:
    void index()
    {
        QSettings index(QStringLiteral(SOUND_THEME "/index.theme"), QSettings::IniFormat);
        QCOMPARE(index.value(QStringLiteral("Sound Theme/Name")).toString(), QStringLiteral("Tick-Tock Ember"));
        QCOMPARE(index.value(QStringLiteral("Sound Theme/Inherits")).toString(), QStringLiteral("ocean"));
        QCOMPARE(index.value(QStringLiteral("Sound Theme/Directories")).toString(), QStringLiteral("stereo"));
        QCOMPARE(index.value(QStringLiteral("stereo/OutputProfile")).toString(), QStringLiteral("stereo"));
    }

    void emberSoundsUnderEventNames_data()
    {
        QTest::addColumn<QString>("name");
        QTest::addColumn<QString>("event");
        QTest::newRow("notification") << QStringLiteral("message-new-instant") << QStringLiteral("notificationArrive");
        QTest::newRow("success") << QStringLiteral("completion-success") << QStringLiteral("select");
        QTest::newRow("login") << QStringLiteral("desktop-login") << QStringLiteral("open");
        QTest::newRow("logout") << QStringLiteral("desktop-logout") << QStringLiteral("cancel");
        QTest::newRow("device added") << QStringLiteral("device-added") << QStringLiteral("flip");
        QTest::newRow("device removed") << QStringLiteral("device-removed") << QStringLiteral("flipOff");
        QTest::newRow("volume") << QStringLiteral("audio-volume-change") << QStringLiteral("detent");
        QTest::newRow("bell") << QStringLiteral("bell") << QStringLiteral("notch");
    }

    void emberSoundsUnderEventNames()
    {
        QFETCH(QString, name);
        QFETCH(QString, event);
        const auto ev = soundEventFromKey(event.toStdString());
        QVERIFY(ev);
        const Theme &ember = defaultTheme();
        QVERIFY(ember.sounds.feedback.count(*ev));
        const QByteArray expected = contents(QStringLiteral(EMBER_DIR "/") + QString::fromStdString(ember.sounds.feedback.at(*ev).file));
        QVERIFY(!expected.isEmpty());
        QCOMPARE(contents(QStringLiteral(SOUND_THEME "/stereo/") + name + QStringLiteral(".wav")), expected);
    }

    void warningsAndErrorsAreOceans()
    {
        for (const char *name : {"dialog-warning", "dialog-error", "battery-low", "alarm-clock-elapsed", "trash-empty"})
            QVERIFY2(!QFile::exists(QStringLiteral(SOUND_THEME "/stereo/") + QLatin1String(name) + QStringLiteral(".wav")), name);
    }
};

QTEST_GUILESS_MAIN(PlasmaSoundThemeTest)
#include "plasma_sound_theme_test.moc"
