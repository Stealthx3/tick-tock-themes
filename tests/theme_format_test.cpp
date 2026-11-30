// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// The theme format, version 1 (docs/theme-format.md): the shipped themes
// read cleanly and differ in all five things a theme may change; nothing that
// reaches slice order or behavior is accepted (rule 1.19); paths stay inside
// the theme folder; versions are checked.

#include <theme.h>

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTest>

#include <functional>

using namespace ticktock::themes;

namespace
{
QByteArray shipped(const char *name)
{
    QFile f(QStringLiteral(THEMES_DIR "/%1/theme.json").arg(QLatin1String(name)));
    if (!f.open(QIODevice::ReadOnly))
        qFatal("cannot read the shipped theme %s", name);
    return f.readAll();
}

ThemeReadResult read(const QByteArray &json)
{
    return readTheme(std::string_view(json.constData(), size_t(json.size())));
}

QByteArray emberWith(const std::function<void(QJsonObject &)> &change)
{
    QJsonObject o = QJsonDocument::fromJson(shipped("ember")).object();
    change(o);
    return QJsonDocument(o).toJson();
}

QJsonObject set(QJsonObject o, const QString &key, const QJsonValue &value)
{
    o.insert(key, value);
    return o;
}

bool mentions(const std::vector<std::string> &messages, const std::string &text)
{
    for (const std::string &m : messages) {
        if (m.find(text) != std::string::npos)
            return true;
    }
    return false;
}
} // namespace

class ThemeFormatTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    // Ember ships; Petal is the second-theme test's theme (not installed).
    void shippedThemesReadCleanly_data()
    {
        QTest::addColumn<QString>("name");
        QTest::newRow("ember") << QStringLiteral("ember");
        QTest::newRow("petal (test only)") << QStringLiteral("petal");
    }
    void shippedThemesReadCleanly()
    {
        QFETCH(QString, name);
        const ThemeReadResult r = read(shipped(name.toLatin1().constData()));
        for (const std::string &e : r.errors)
            qWarning("%s", e.c_str());
        for (const std::string &w : r.warnings)
            qWarning("%s", w.c_str());
        QVERIFY(r.theme);
        QVERIFY(r.errors.empty());
        QVERIFY(r.warnings.empty());
        QCOMPARE(QString::fromStdString(r.theme->id), QStringLiteral("org.ticktock.") + name);
        // Every sound and image the theme names exists in its folder.
        for (const auto &[event, sound] : r.theme->sounds.feedback)
            QVERIFY2(QFile::exists(QStringLiteral(THEMES_DIR "/") + name + QLatin1Char('/') + QString::fromStdString(sound.file)), sound.file.c_str());
        if (r.theme->sounds.ambiance)
            QVERIFY(QFile::exists(QStringLiteral(THEMES_DIR "/") + name + QLatin1Char('/') + QString::fromStdString(r.theme->sounds.ambiance->file)));
        if (!r.theme->texture.image.empty())
            QVERIFY(QFile::exists(QStringLiteral(THEMES_DIR "/") + name + QLatin1Char('/') + QString::fromStdString(r.theme->texture.image)));
    }

    // The default look (rule 1.17) and the motion studies' sourced timing.
    void emberIsTheDefaultLook()
    {
        const Theme t = *read(shipped("ember")).theme;
        QCOMPARE(t.shape.disc, DiscShape::GlassDisc);
        QVERIFY(t.shape.ticks.count > 0); // clock ticks
        QCOMPARE(t.shape.hub, HubShape::Disc);
        QCOMPARE(t.texture.material, Material::Glass);
        QCOMPARE(t.animation.openStyle, OpenStyle::Bloom);
        QCOMPARE(t.animation.open.duration, 280); // bloom out of the hub, shown value (artbook p. 28)
        QCOMPARE(t.animation.open.from, 0.55);
        QCOMPARE(t.animation.aimFill.duration, 120);
        QCOMPARE(t.animation.aimDrain.duration, 180);
        QVERIFY(t.sounds.feedback.count(SoundEvent::Aim)); // glass ticks
        QVERIFY(t.sounds.feedback.count(SoundEvent::Select)); // a soft chime
        QVERIFY(t.sounds.ambiance); // a low, warm room tone
    }

    // The prototype: the second theme changes shape, color, texture,
    // animation and sound (case study p. 63).
    void petalChangesAllFive()
    {
        const Theme e = *read(shipped("ember")).theme;
        const Theme p = *read(shipped("petal")).theme;
        QVERIFY(p.shape.disc != e.shape.disc);
        QVERIFY(p.shape.sliceGap != e.shape.sliceGap);
        QVERIFY(!(p.colors.accent == e.colors.accent));
        QVERIFY(!(p.colors.surface == e.colors.surface));
        QVERIFY(p.texture.material != e.texture.material);
        QVERIFY(p.texture.image != e.texture.image);
        QVERIFY(p.animation.openStyle != e.animation.openStyle);
        QCOMPARE(p.animation.open.duration, 440); // petals unfold clockwise (artbook p. 28)
        QVERIFY(p.sounds.feedback.at(SoundEvent::Aim).file != e.sounds.feedback.at(SoundEvent::Aim).file);
        QVERIFY(p.sounds.ambiance->file != e.sounds.ambiance->file);
    }

    void refusesWhatChangesOrderOrBehavior_data()
    {
        QTest::addColumn<QByteArray>("json");
        QTest::addColumn<QString>("key");
        const auto top = [](const char *key, const QJsonValue &v) {
            return emberWith([=](QJsonObject &o) { o.insert(QLatin1String(key), v); });
        };
        QTest::newRow("slice order") << top("order", QJsonArray{QStringLiteral("apps"), QStringLiteral("windows")}) << QStringLiteral("order");
        QTest::newRow("slices") << top("slices", QJsonArray{}) << QStringLiteral("slices");
        QTest::newRow("directions") << top("directions", QJsonObject{{QStringLiteral("apps"), 90}}) << QStringLiteral("directions");
        QTest::newRow("actions") << top("actions", QJsonObject{}) << QStringLiteral("actions");
        QTest::newRow("metrics") << top("metrics", QJsonObject{{QStringLiteral("hubRadius"), 10}}) << QStringLiteral("metrics");
        QTest::newRow("hub size") << emberWith([](QJsonObject &o) {
            o.insert(QStringLiteral("shape"), set(o.value(QStringLiteral("shape")).toObject(), QStringLiteral("hubRadius"), 80));
        }) << QStringLiteral("shape.hubRadius");
        QTest::newRow("rim size") << emberWith([](QJsonObject &o) {
            o.insert(QStringLiteral("shape"), set(o.value(QStringLiteral("shape")).toObject(), QStringLiteral("radius"), 300));
        }) << QStringLiteral("shape.radius");
        QTest::newRow("commit distance") << emberWith([](QJsonObject &o) {
            QJsonObject a = o.value(QStringLiteral("animation")).toObject();
            a.insert(QStringLiteral("open"), set(a.value(QStringLiteral("open")).toObject(), QStringLiteral("commitDistance"), 10));
            o.insert(QStringLiteral("animation"), a);
        }) << QStringLiteral("animation.open.commitDistance");
        QTest::newRow("pie mode") << top("mode", QStringLiteral("child-ring")) << QStringLiteral("mode");
        QTest::newRow("input") << top("input", QJsonObject{}) << QStringLiteral("input");
        QTest::newRow("shortcuts") << top("shortcuts", QJsonObject{}) << QStringLiteral("shortcuts");
        QTest::newRow("code") << top("qml", QStringLiteral("Look.qml")) << QStringLiteral("qml");
        QTest::newRow("script") << top("script", QStringLiteral("x()")) << QStringLiteral("script");
        QTest::newRow("a sound's action") << emberWith([](QJsonObject &o) {
            QJsonObject s = o.value(QStringLiteral("sounds")).toObject();
            QJsonObject f = s.value(QStringLiteral("feedback")).toObject();
            f.insert(QStringLiteral("select"), set(f.value(QStringLiteral("select")).toObject(), QStringLiteral("action"), QStringLiteral("run")));
            s.insert(QStringLiteral("feedback"), f);
            o.insert(QStringLiteral("sounds"), s);
        }) << QStringLiteral("sounds.feedback.select.action");
    }
    void refusesWhatChangesOrderOrBehavior()
    {
        QFETCH(QByteArray, json);
        QFETCH(QString, key);
        const ThemeReadResult r = read(json);
        QVERIFY(!r.theme);
        QVERIFY2(mentions(r.errors, key.toStdString() + ": a theme cannot change slice order or how the pie behaves"), key.toUtf8().constData());
    }

    void unknownKeysOnlyWarn()
    {
        const ThemeReadResult r = read(emberWith([](QJsonObject &o) {
            o.insert(QStringLiteral("sparkle"), true);
            o.insert(QStringLiteral("colors"), set(o.value(QStringLiteral("colors")).toObject(), QStringLiteral("glow"), QStringLiteral("#ffffff")));
        }));
        QVERIFY(r.theme);
        QVERIFY(mentions(r.warnings, "sparkle: unknown key"));
        QVERIFY(mentions(r.warnings, "colors.glow: unknown key"));
    }

    void versions()
    {
        QVERIFY(!read(emberWith([](QJsonObject &o) { o.insert(QStringLiteral("version"), 2); })).theme);
        QVERIFY(mentions(read(emberWith([](QJsonObject &o) { o.insert(QStringLiteral("version"), 2); })).errors, "newer than this reader"));
        QVERIFY(!read(emberWith([](QJsonObject &o) { o.insert(QStringLiteral("version"), 0); })).theme);
        QVERIFY(!read(emberWith([](QJsonObject &o) { o.insert(QStringLiteral("version"), 1.5); })).theme);
        QVERIFY(!read(emberWith([](QJsonObject &o) { o.insert(QStringLiteral("format"), QStringLiteral("kando.theme")); })).theme);
        QVERIFY(!read(emberWith([](QJsonObject &o) { o.remove(QStringLiteral("version")); })).theme);
        QVERIFY(!read("not json").theme);
        QVERIFY(!read("[1, 2]").theme);
    }

    void pathsStayInsideTheThemeFolder_data()
    {
        QTest::addColumn<QString>("file");
        QTest::addColumn<bool>("ok");
        QTest::newRow("plain") << QStringLiteral("sounds/tick.wav") << true;
        QTest::newRow("upper-case extension") << QStringLiteral("sounds/TICK.WAV") << true;
        QTest::newRow("parent") << QStringLiteral("../tick.wav") << false;
        QTest::newRow("parent inside") << QStringLiteral("sounds/../../tick.wav") << false;
        QTest::newRow("absolute") << QStringLiteral("/usr/share/sounds/tick.wav") << false;
        QTest::newRow("url") << QStringLiteral("https://example.org/tick.wav") << false;
        QTest::newRow("drive") << QStringLiteral("C:tick.wav") << false;
        QTest::newRow("backslash") << QStringLiteral("sounds\\tick.wav") << false;
        QTest::newRow("empty segment") << QStringLiteral("sounds//tick.wav") << false;
        QTest::newRow("not a wav") << QStringLiteral("sounds/tick.ogg") << false;
        QTest::newRow("code") << QStringLiteral("sounds/tick.qml") << false;
    }
    void pathsStayInsideTheThemeFolder()
    {
        QFETCH(QString, file);
        QFETCH(bool, ok);
        const ThemeReadResult r = read(emberWith([&](QJsonObject &o) {
            QJsonObject s = o.value(QStringLiteral("sounds")).toObject();
            QJsonObject f = s.value(QStringLiteral("feedback")).toObject();
            f.insert(QStringLiteral("aim"), QJsonObject{{QStringLiteral("file"), file}, {QStringLiteral("volume"), 0.5}});
            s.insert(QStringLiteral("feedback"), f);
            o.insert(QStringLiteral("sounds"), s);
        }));
        QCOMPARE(bool(r.theme), ok);
        const ThemeReadResult texture = read(emberWith([&](QJsonObject &o) {
            QString image = file;
            image.replace(QLatin1String(".wav"), QLatin1String(".png"), Qt::CaseInsensitive);
            o.insert(QStringLiteral("texture"), set(o.value(QStringLiteral("texture")).toObject(), QStringLiteral("image"), image));
        }));
        if (!file.endsWith(QLatin1String(".ogg")) && !file.endsWith(QLatin1String(".qml")))
            QCOMPARE(bool(texture.theme), ok);
    }

    void valuesAreChecked()
    {
        auto animation = [](const char *effect, const char *key, const QJsonValue &v) {
            return emberWith([=](QJsonObject &o) {
                QJsonObject a = o.value(QStringLiteral("animation")).toObject();
                a.insert(QLatin1String(effect), set(a.value(QLatin1String(effect)).toObject(), QLatin1String(key), v));
                o.insert(QStringLiteral("animation"), a);
            });
        };
        QVERIFY(!read(animation("open", "duration", 5000)).theme);
        QVERIFY(!read(animation("open", "duration", -1)).theme);
        QVERIFY(!read(animation("open", "easing", QStringLiteral("bounce-forever"))).theme);
        QVERIFY(!read(animation("open", "from", 2)).theme);
        QVERIFY(!read(emberWith([](QJsonObject &o) {
                     QJsonObject a = o.value(QStringLiteral("animation")).toObject();
                     a.remove(QStringLiteral("close"));
                     o.insert(QStringLiteral("animation"), a);
                 })).theme); // every effect is timed explicitly
        QVERIFY(!read(emberWith([](QJsonObject &o) {
                     o.insert(QStringLiteral("shape"), set(o.value(QStringLiteral("shape")).toObject(), QStringLiteral("sliceGap"), 30));
                 })).theme);
        QVERIFY(!read(emberWith([](QJsonObject &o) {
                     o.insert(QStringLiteral("shape"), set(o.value(QStringLiteral("shape")).toObject(), QStringLiteral("disc"), QStringLiteral("hexagon")));
                 })).theme);
        QVERIFY(!read(emberWith([](QJsonObject &o) {
                     o.insert(QStringLiteral("colors"), set(o.value(QStringLiteral("colors")).toObject(), QStringLiteral("accent"), QStringLiteral("#12345")));
                 })).theme);
        QVERIFY(!read(emberWith([](QJsonObject &o) {
                     QJsonObject c = o.value(QStringLiteral("colors")).toObject();
                     c.remove(QStringLiteral("accent"));
                     o.insert(QStringLiteral("colors"), c);
                 })).theme);
        QVERIFY(!read(emberWith([](QJsonObject &o) {
                     QJsonObject s = o.value(QStringLiteral("sounds")).toObject();
                     s.insert(QStringLiteral("ambiance"), QJsonObject{{QStringLiteral("file"), QStringLiteral("a.wav")}, {QStringLiteral("volume"), 2}});
                     o.insert(QStringLiteral("sounds"), s);
                 })).theme);
        QVERIFY(!read(emberWith([](QJsonObject &o) { o.insert(QStringLiteral("id"), QStringLiteral("Ember Theme")); })).theme);
        QVERIFY(!read(emberWith([](QJsonObject &o) { o.remove(QStringLiteral("license")); })).theme);
        QVERIFY(!read(emberWith([](QJsonObject &o) {
                     o.insert(QStringLiteral("texture"), set(o.value(QStringLiteral("texture")).toObject(), QStringLiteral("grain"), 0.5));
                 })).theme); // a grain needs an image
    }

    void unknownSoundEventsWarn()
    {
        const ThemeReadResult r = read(emberWith([](QJsonObject &o) {
            QJsonObject s = o.value(QStringLiteral("sounds")).toObject();
            QJsonObject f = s.value(QStringLiteral("feedback")).toObject();
            f.insert(QStringLiteral("sneeze"), QJsonObject{{QStringLiteral("file"), QStringLiteral("a.wav")}});
            s.insert(QStringLiteral("feedback"), f);
            o.insert(QStringLiteral("sounds"), s);
        }));
        QVERIFY(r.theme);
        QVERIFY(mentions(r.warnings, "sounds.feedback.sneeze: unknown sound event"));
    }

    void colors()
    {
        QCOMPARE(*parseColor("#ffb02e"), (Color{255, 176, 46, 255}));
        QCOMPARE(*parseColor("#FFFFFF2E"), (Color{255, 255, 255, 46}));
        QVERIFY(!parseColor("ffb02e"));
        QVERIFY(!parseColor("#ffb02"));
        QVERIFY(!parseColor("#ggb02e"));
        QCOMPARE(formatColor(Color{255, 176, 46, 255}), std::string("#ffb02eff"));
        QCOMPARE(*parseColor(formatColor(Color{1, 2, 3, 4})), (Color{1, 2, 3, 4}));
    }

    void soundEventKeysRoundTrip()
    {
        for (SoundEvent e : AllSoundEvents)
            QCOMPARE(*soundEventFromKey(soundEventKey(e)), e);
        QVERIFY(!soundEventFromKey("sneeze"));
    }
};

QTEST_GUILESS_MAIN(ThemeFormatTest)
#include "theme_format_test.moc"
