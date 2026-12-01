// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// The Ember Plasma style's Tick-Tock extras (docs/plasma-theme.md; maintainer
// decision 16, 2026-12-01): a version 3 theme with no colors, inside the style,
// that the core reads as Ember's shape, motion and sounds, its sounds beside it.

#include "theme.h"

#include <QFile>
#include <QTest>

using namespace ticktock::themes;

class PlasmaExtrasTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void theStyleIsComplete()
    {
        for (const char *file : {"metadata.json", "colors", "plasmarc", "ticktock/theme.json"})
            QVERIFY2(QFile::exists(QStringLiteral(PLASMA_STYLE "/") + QLatin1String(file)), file);
    }

    void theExtrasAreEmberWithoutColors()
    {
        QFile file(QStringLiteral(PLASMA_STYLE "/ticktock/theme.json"));
        QVERIFY(file.open(QIODevice::ReadOnly));
        const QByteArray json = file.readAll();
        QVERIFY2(!json.contains("\"colors\""), "colors come from the Plasma style");

        const ThemeReadResult r = readTheme(std::string_view(json.constData(), size_t(json.size())));
        QVERIFY2(r.theme, r.errors.empty() ? "" : r.errors.front().c_str());
        QVERIFY2(r.warnings.empty(), r.warnings.empty() ? "" : r.warnings.front().c_str());
        const Theme &t = *r.theme;
        const Theme &ember = defaultTheme();
        QCOMPARE(t.formatVersion, 3);
        QCOMPARE(t.id, std::string("org.ticktock.ember"));
        QCOMPARE(t.shape.discOuter, ember.shape.discOuter);
        QCOMPARE(t.animation.open.duration, ember.animation.open.duration);
        QCOMPARE(t.texture.backdropBlur, ember.texture.backdropBlur);

        // Every sound is the style's own file, next to the extras.
        QCOMPARE(t.sounds.feedback.size(), ember.sounds.feedback.size());
        for (const auto &[event, sound] : t.sounds.feedback) {
            QVERIFY(!sound.fromDefault);
            const QString path = QStringLiteral(PLASMA_STYLE "/ticktock/") + QString::fromStdString(sound.file);
            QVERIFY2(QFile::exists(path), qPrintable(path));
        }
        QVERIFY(t.sounds.ambiance);
        QVERIFY(!t.sounds.ambiance->fromDefault);
        QVERIFY(QFile::exists(QStringLiteral(PLASMA_STYLE "/ticktock/") + QString::fromStdString(t.sounds.ambiance->file)));
    }
};

QTEST_GUILESS_MAIN(PlasmaExtrasTest)
#include "plasma_extras_test.moc"
