// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// The theme format, versions 1 to 3 (docs/theme-format.md): the shipped themes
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

/// JSON written with single quotes, for short documents in the tests.
QByteArray json(const char *text)
{
    return QByteArray(text).replace('\'', '"');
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

    // Ember is the looks spec's (artbook edition 5.13, pp. 27 to 29; the
    // values approved on 30 Nov 2026).
    void emberFollowsTheLooksSpec()
    {
        const Theme t = *read(shipped("ember")).theme;
        QCOMPARE(t.formatVersion, 2);
        QCOMPARE(t.colors.accent, *parseColor("#ffb23f"));
        QCOMPARE(t.colors.label, *parseColor("#e9edf3"));
        QCOMPARE(t.colors.accentLabel, *parseColor("#0e1116"));
        // Sampled from the plates pp. 92 and 103 (the Timepiece's core pill).
        QCOMPARE(*t.colors.raised, *parseColor("#1d232e"));
        QCOMPARE(t.colors.hub, *parseColor("#151a23"));
        QCOMPARE(*t.colors.flash, *parseColor("#fff3dc"));
        QCOMPARE(t.texture.opacity, 0.93);
        QCOMPARE(*t.texture.backdropBlur, 20.0);
        QCOMPARE(t.shape.discOuter, 1.129);
        QVERIFY(t.shape.clockShadow);
        QCOMPARE(t.shape.clockShadow->blur, 0.22);
        QCOMPARE(t.shape.clockShadow->offsetY, 0.06);
        QCOMPARE(t.shape.sliceInset, 6.0);
        QCOMPARE(t.shape.sliceGap, 1.4);
        QCOMPARE(t.shape.edgeWidth, 1.5);
        QCOMPARE(t.shape.dimmedOpacity, 0.34);
        QCOMPARE(t.shape.ticks.count, 60);
        QCOMPARE(t.shape.ticks.band->from, 9.0);
        QCOMPARE(t.shape.ticks.boundary->to, 14.0);
        QCOMPARE(t.shape.handArc->maxHalfSpan, 30.0);
        QCOMPARE(t.shape.flashBand->to, 16.0);
        QCOMPARE(t.animation.open.easing, Easing::Bezier);
        QCOMPARE(t.animation.open.bezier, (std::array<double, 4>{0.33, 1, 0.68, 1}));
        QCOMPARE(t.animation.open.opacityFrom, 0.0);
        QCOMPARE(t.animation.close.duration, 220);
        QCOMPARE(*t.animation.close.to, 0.73);
        QCOMPARE(t.animation.selectFlash->duration, 180);
        QCOMPARE(t.animation.zoom.duration, 240);
        QCOMPARE(t.animation.aimHandSwing->bezier, (std::array<double, 4>{0.34, 1.4, 0.64, 1}));
        QCOMPARE(t.animation.childRing->duration, 400);
        QCOMPARE(t.animation.submenuRegrow->delay, 200);
        QCOMPARE(t.animation.controlIn->delay, 80);
        QCOMPARE(t.animation.flip->duration, 360); // rule 2.12
        // Every event has a sound, mastered to its loudness target.
        const std::pair<SoundEvent, double> loudness[] = {
            {SoundEvent::Open, -28},   {SoundEvent::Aim, -30},  {SoundEvent::Select, -24}, {SoundEvent::Back, -32},
            {SoundEvent::Cancel, -34}, {SoundEvent::Submenu, -30}, {SoundEvent::Detent, -34}, {SoundEvent::Notch, -27},
            {SoundEvent::Flip, -28},   {SoundEvent::FlipOff, -28}, {SoundEvent::NotificationArrive, -20},
            // TH-17 (maintainer, 2026-12-08): soft sounds for the last three.
            {SoundEvent::NotificationFold, -28}, {SoundEvent::TimepieceDodge, -36}, {SoundEvent::TimepieceWake, -32},
            {SoundEvent::Pull, -28}, // a loop (the maintainer, 2026-12-20)
        };
        for (const auto &[event, lufs] : loudness) {
            QVERIFY2(t.sounds.feedback.count(event), std::string(soundEventKey(event)).c_str());
            QCOMPARE(*t.sounds.feedback.at(event).loudness, lufs);
        }
        QCOMPARE(*t.sounds.ambiance->loudness, -42.0);
    }

    // Version 2 is additive: a version 1 document reads unchanged, and keys
    // that version 2 added are not read from it.
    // The raised token is optional: a theme without it has none (the
    // renderer then lays the fill over the surface), and a bad one is
    // refused in version 2, Ember's in version 3.
    void raisedIsOptional()
    {
        QVERIFY(!read(json("{'format': 'org.ticktock.theme', 'version': 3, 'id': 'org.example.x', 'name': 'X', 'colors': {'raised': '#223344'}}")).warnings.size());
        QCOMPARE(*read(json("{'format': 'org.ticktock.theme', 'version': 3, 'id': 'org.example.x', 'name': 'X', 'colors': {'raised': '#223344'}}")).theme->colors.raised, *parseColor("#223344"));
        QVERIFY(!read(emberWith([](QJsonObject &o) { QJsonObject c = o.value(QStringLiteral("colors")).toObject(); c.remove(QStringLiteral("raised")); o.insert(QStringLiteral("colors"), c); })).theme->colors.raised);
        QVERIFY(!read(emberWith([](QJsonObject &o) { o.insert(QStringLiteral("colors"), set(o.value(QStringLiteral("colors")).toObject(), QStringLiteral("raised"), QStringLiteral("grey"))); })).theme);
        const ThemeReadResult v3 = read(json("{'format': 'org.ticktock.theme', 'version': 3, 'id': 'org.example.x', 'name': 'X', 'colors': {'raised': 'grey'}}"));
        QCOMPARE(*v3.theme->colors.raised, *parseColor("#1d232e"));
    }

    void themeIds()
    {
        for (const char *ok : {"org.ticktock.ember", "org.example.my-theme", "a.b", "org.example.v2"})
            QVERIFY2(isThemeId(ok), ok);
        for (const char *bad : {"", "ember", ".org.x", "org.x.", "Org.Example.X", "org/x.y", "../../x.y", "org.x y", "org.x\\y"})
            QVERIFY2(!isThemeId(bad), bad);
    }

    void versionOneStillReads()
    {
        QFile f(QStringLiteral(V1_THEME));
        QVERIFY(f.open(QIODevice::ReadOnly));
        const QByteArray v1 = f.readAll();
        const ThemeReadResult r = read(v1);
        QVERIFY(r.theme);
        QVERIFY(r.warnings.empty());
        QCOMPARE(r.theme->formatVersion, 1);
        QCOMPARE(r.theme->animation.open.easing, Easing::OutCubic);
        QCOMPARE(r.theme->animation.open.opacityFrom, 0.0); // version 1's fade
        QVERIFY(!r.theme->animation.flip);
        QCOMPARE(r.theme->shape.discOuter, 1.0);

        QJsonObject o = QJsonDocument::fromJson(v1).object();
        QJsonObject a = o.value(QStringLiteral("animation")).toObject();
        a.insert(QStringLiteral("flip"), QJsonObject{{QStringLiteral("duration"), 360}});
        o.insert(QStringLiteral("animation"), a);
        const ThemeReadResult withFlip = read(QJsonDocument(o).toJson());
        QVERIFY(withFlip.theme);
        QVERIFY(mentions(withFlip.warnings, "animation.flip: unknown key"));
        QVERIFY(!withFlip.theme->animation.flip);

        a.remove(QStringLiteral("flip"));
        a.insert(QStringLiteral("open"), set(a.value(QStringLiteral("open")).toObject(), QStringLiteral("easing"), QStringLiteral("cubic-bezier(0.33, 1, 0.68, 1)")));
        o.insert(QStringLiteral("animation"), a);
        QVERIFY(!read(QJsonDocument(o).toJson()).theme); // curves are version 2
    }

    void versionTwoValuesAreChecked()
    {
        auto animation = [](const char *effect, const char *key, const QJsonValue &v) {
            return emberWith([=](QJsonObject &o) {
                QJsonObject a = o.value(QStringLiteral("animation")).toObject();
                a.insert(QLatin1String(effect), set(a.value(QLatin1String(effect)).toObject(), QLatin1String(key), v));
                o.insert(QStringLiteral("animation"), a);
            });
        };
        QVERIFY(read(animation("flip", "easing", QStringLiteral("cubic-bezier(0,0,1,1)"))).theme);
        QVERIFY(!read(animation("flip", "easing", QStringLiteral("cubic-bezier(1.5, 0, 0.5, 1)"))).theme); // x out of range
        QVERIFY(!read(animation("flip", "easing", QStringLiteral("cubic-bezier(0.1, 0.2, 0.3)"))).theme);
        QVERIFY(!read(animation("open", "stagger", 900)).theme);
        QVERIFY(!read(animation("open", "opacityFrom", 2)).theme);
        auto shape = [](const char *key, const QJsonValue &v) {
            return emberWith([=](QJsonObject &o) { o.insert(QStringLiteral("shape"), set(o.value(QStringLiteral("shape")).toObject(), QLatin1String(key), v)); });
        };
        QVERIFY(!read(shape("discOuter", 3)).theme);
        QVERIFY(!read(shape("clockShadow", QJsonObject{{QStringLiteral("blur"), 2}})).theme);
        QVERIFY(!read(shape("dimmedOpacity", 0)).theme);
        QVERIFY(!read(shape("flashBand", QJsonObject{{QStringLiteral("from"), 16}, {QStringLiteral("to"), 3}})).theme);
        const QJsonObject outline{{QStringLiteral("path"), QStringLiteral("M0 0 L 10 10 Z")}, {QStringLiteral("center"), 10}, {QStringLiteral("specimen"), 100}};
        QVERIFY(read(shape("outline", outline)).theme);
        QVERIFY(!read(shape("outline", set(outline, QStringLiteral("path"), QStringLiteral("M0 0 A 5 5 0 0 1 10 10")))).theme); // no arcs
        QVERIFY(!read(shape("outline", set(outline, QStringLiteral("path"), QStringLiteral("<script/>")))).theme);
        QVERIFY(!read(emberWith([](QJsonObject &o) {
                     o.insert(QStringLiteral("colors"), set(o.value(QStringLiteral("colors")).toObject(), QStringLiteral("fills"), QJsonArray{QStringLiteral("#fff")}));
                 })).theme);
        QVERIFY(!read(emberWith([](QJsonObject &o) {
                     QJsonObject s = o.value(QStringLiteral("sounds")).toObject();
                     s.insert(QStringLiteral("ambiance"), QJsonObject{{QStringLiteral("file"), QStringLiteral("a.wav")}, {QStringLiteral("loudness"), 6}});
                     o.insert(QStringLiteral("sounds"), s);
                 })).theme);
    }

    void outlines()
    {
        QVERIFY(isSimpleOutline("M0 -64 C 38 -60 42 20 0 52 C -42 20 -38 -60 0 -64 Z"));
        QVERIFY(isSimpleOutline("M0,0 L10,0 L10,10 Z"));
        QVERIFY(isSimpleOutline("M0 0 Q 5 5 10 0"));
        QVERIFY(!isSimpleOutline(""));
        QVERIFY(!isSimpleOutline("L0 0"));
        QVERIFY(!isSimpleOutline("M0 0 C 1 2 3"));
        QVERIFY(!isSimpleOutline("m0 0 l 1 1"));
        QVERIFY(!isSimpleOutline("M0 0 H 10"));
        QVERIFY(!isSimpleOutline(std::string(600, '1')));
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
        QTest::newRow("commit distance in mm") << emberWith([](QJsonObject &o) {
            o.insert(QStringLiteral("shape"), set(o.value(QStringLiteral("shape")).toObject(), QStringLiteral("commitDistanceMm"), 12));
        }) << QStringLiteral("shape.commitDistanceMm");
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

    // Version 3 (maintainer decision, 2026-11-30): every themeable key is
    // optional, and what a theme leaves out is Ember's, key by key.
    // The window overview's optional section: Ember's values, a partial
    // theme's from Ember, and a bad one replaced.
    void overviewTokens()
    {
        const Theme &ember = defaultTheme();
        QVERIFY(ember.overview);
        QCOMPARE(formatColor(*ember.overview->card), std::string("#1c2029ff"));
        QCOMPARE(ember.overview->badges.size(), std::size_t(6));
        const ThemeReadResult r = read(json("{'format': 'org.ticktock.theme', 'version': 3, 'id': 'org.example.o', 'name': 'O',"
                                            "'overview': {'card': '#000000', 'cardRadius': 999}}"));
        QVERIFY(r.theme && r.theme->overview);
        QCOMPARE(formatColor(*r.theme->overview->card), std::string("#000000ff"));
        QCOMPARE(formatColor(*r.theme->overview->dim), formatColor(*ember.overview->dim));
        QCOMPARE(r.theme->overview->cardRadius, ember.overview->cardRadius);
        QVERIFY(!r.warnings.empty());
    }

    // The badge of a group the person made: optional, Ember's inherited in
    // version 3, refused when it is no color (version 2).
    void handBadge()
    {
        const Theme &ember = defaultTheme();
        QVERIFY(ember.overview && ember.overview->handBadge);
        QCOMPARE(formatColor(*ember.overview->handBadge), std::string("#c79bffff"));
        ThemeReadResult r = read(json("{'format': 'org.ticktock.theme', 'version': 3, 'id': 'org.example.h', 'name': 'H', 'overview': {'card': '#000000'}}"));
        QVERIFY(r.theme && r.theme->overview && r.theme->overview->handBadge);
        QCOMPARE(formatColor(*r.theme->overview->handBadge), std::string("#c79bffff"));
        const auto with = [](const QJsonValue &badge) {
            return emberWith([&](QJsonObject &o) {
                QJsonObject overview = o.value(QStringLiteral("overview")).toObject();
                if (badge.isUndefined())
                    overview.remove(QStringLiteral("handBadge"));
                else
                    overview.insert(QStringLiteral("handBadge"), badge);
                o.insert(QStringLiteral("overview"), overview);
            });
        };
        r = read(with(QStringLiteral("#123456")));
        QVERIFY(r.theme && r.warnings.empty());
        QCOMPARE(formatColor(*r.theme->overview->handBadge), std::string("#123456ff"));
        r = read(with(QJsonValue(QJsonValue::Undefined)));
        QVERIFY(r.theme && !r.theme->overview->handBadge);
        QVERIFY(!read(with(QStringLiteral("purple"))).theme);
    }

    // The icon theme whose app icons Tick-Tock draws (maintainer, 2026-12-16):
    // Ember's own, taken by no other theme, and only ever a plain name.
    void icons()
    {
        const Theme ember = *read(shipped("ember")).theme;
        QVERIFY(ember.icons);
        QCOMPARE(ember.icons->apps, std::string("org.ticktock.ember"));
        auto r = read(json("{'format': 'org.ticktock.theme', 'version': 3, 'id': 'org.example.i', 'name': 'I'}"));
        QVERIFY(r.theme && !r.theme->icons);
        r = read(json("{'format': 'org.ticktock.theme', 'version': 3, 'id': 'org.example.i', 'name': 'I', 'icons': {'apps': 'papirus'}}"));
        QVERIFY(r.theme && r.theme->icons);
        QCOMPARE(r.theme->icons->apps, std::string("papirus"));
        r = read(emberWith([](QJsonObject &o) { o.insert(QStringLiteral("icons"), QJsonObject{{QStringLiteral("apps"), QStringLiteral("../evil")}}); }));
        QVERIFY(!r.theme);
        r = read(emberWith([](QJsonObject &o) { o.insert(QStringLiteral("icons"), QJsonObject{{QStringLiteral("apps"), QStringLiteral("x")}, {QStringLiteral("files"), QStringLiteral("y")}}); }));
        QVERIFY(r.theme && !r.warnings.empty());
    }

    // The appearance a theme asks of applications (maintainer, 2026-12-13):
    // Ember's is dark, with its own color scheme. A theme says its own and
    // never inherits Ember's; a bad one is refused (version 2).
    void appearance()
    {
        const Theme &ember = defaultTheme();
        QVERIFY(ember.appearance);
        QVERIFY(ember.appearance->mode == AppMode::Dark);
        QCOMPARE(ember.appearance->colorScheme, std::string("TickTockEmber"));
        ThemeReadResult r = read(json("{'format': 'org.ticktock.theme', 'version': 3, 'id': 'org.example.a', 'name': 'A'}"));
        QVERIFY(r.theme);
        QVERIFY(!r.theme->appearance);
        r = read(json("{'format': 'org.ticktock.theme', 'version': 3, 'id': 'org.example.l', 'name': 'L', 'appearance': {'mode': 'light'}}"));
        QVERIFY(r.theme && r.theme->appearance);
        QVERIFY(r.theme->appearance->mode == AppMode::Light);
        QVERIFY(r.theme->appearance->colorScheme.empty());
        r = read(emberWith([](QJsonObject &o) { o.insert(QStringLiteral("appearance"), QJsonObject{{QStringLiteral("mode"), QStringLiteral("dusk")}}); }));
        QVERIFY(!r.theme);
        r = read(emberWith([](QJsonObject &o) {
            o.insert(QStringLiteral("appearance"), QJsonObject{{QStringLiteral("mode"), QStringLiteral("dark")}, {QStringLiteral("colorScheme"), QStringLiteral("../evil")}});
        }));
        QVERIFY(!r.theme);
        r = read(emberWith([](QJsonObject &o) {
            o.insert(QStringLiteral("appearance"), QJsonObject{{QStringLiteral("mode"), QStringLiteral("dark")}, {QStringLiteral("shade"), 1}});
        }));
        QVERIFY(r.theme && r.theme->appearance);
        QVERIFY(!r.warnings.empty());
        // Only appearance.mode: a "mode" anywhere else is still behavior.
        r = read(emberWith([](QJsonObject &o) {
            QJsonObject shape = o.value(QStringLiteral("shape")).toObject();
            shape.insert(QStringLiteral("mode"), QStringLiteral("childRing"));
            o.insert(QStringLiteral("shape"), shape);
        }));
        QVERIFY(!r.theme);
    }

    void aOneKeyThemeIsEmberWithThatKey()
    {
        const ThemeReadResult r = read(json("{'format': 'org.ticktock.theme', 'version': 3, 'id': 'org.example.blue', 'name': 'Blue',"
                                    "'colors': {'accent': '#3fa9ff'}}"));
        QVERIFY2(r.theme, r.errors.empty() ? "" : r.errors.front().c_str());
        QVERIFY(r.warnings.empty());
        const Theme &t = *r.theme;
        const Theme &ember = defaultTheme();
        QCOMPARE(ember.name, std::string("Ember"));
        QCOMPARE(t.formatVersion, 3);
        QCOMPARE(t.name, std::string("Blue"));
        QCOMPARE(formatColor(t.colors.accent), std::string("#3fa9ffff"));
        // Everything else is Ember's: colors, shape, texture, motion, sounds.
        QCOMPARE(formatColor(t.colors.surface), formatColor(ember.colors.surface));
        QCOMPARE(formatColor(*t.colors.flash), formatColor(*ember.colors.flash));
        QCOMPARE(t.shape.discOuter, ember.shape.discOuter);
        QCOMPARE(t.shape.ticks.count, ember.shape.ticks.count);
        QVERIFY(t.shape.handArc && t.shape.labels);
        QCOMPARE(t.texture.backdropBlur, ember.texture.backdropBlur);
        QCOMPARE(t.animation.open.duration, ember.animation.open.duration);
        QVERIFY(t.animation.open.easing == ember.animation.open.easing);
        QCOMPARE(t.animation.flip->duration, ember.animation.flip->duration);
        QCOMPARE(t.sounds.feedback.size(), ember.sounds.feedback.size());
        for (const auto &[event, sound] : t.sounds.feedback) {
            QCOMPARE(sound.file, ember.sounds.feedback.at(event).file);
            QVERIFY(sound.fromDefault); // in Ember's folder
        }
        QVERIFY(t.sounds.ambiance && t.sounds.ambiance->fromDefault);
    }

    // Single keys inside a section, not whole sections.
    void keysComeFromEmberOneByOne()
    {
        const ThemeReadResult r = read(json("{'format': 'org.ticktock.theme', 'version': 3, 'id': 'org.example.slow', 'name': 'Slow',"
                                    "'animation': {'open': {'duration': 600}},"
                                    "'sounds': {'feedback': {'open': {'file': 'sounds/mine.wav'}, 'aim': {'volume': 0.5}}}}"));
        QVERIFY(r.theme);
        const Theme &t = *r.theme;
        const Theme &ember = defaultTheme();
        QCOMPARE(t.animation.open.duration, 600);
        QVERIFY(t.animation.open.easing == ember.animation.open.easing);
        QCOMPARE(t.animation.open.from, ember.animation.open.from);
        const Sound &open = t.sounds.feedback.at(SoundEvent::Open);
        QCOMPARE(open.file, std::string("sounds/mine.wav"));
        QVERIFY(!open.fromDefault);
        QCOMPARE(open.volume, ember.sounds.feedback.at(SoundEvent::Open).volume);
        const Sound &aim = t.sounds.feedback.at(SoundEvent::Aim);
        QCOMPARE(aim.volume, 0.5);
        QCOMPARE(aim.file, ember.sounds.feedback.at(SoundEvent::Aim).file);
        QVERIFY(aim.fromDefault);
    }

    // A malformed value is Ember's, with a warning; the rest of the theme stays.
    void aMalformedValueIsEmbers()
    {
        const ThemeReadResult r = read(json("{'format': 'org.ticktock.theme', 'version': 3, 'id': 'org.example.bad', 'name': 'Bad',"
                                    "'colors': {'accent': 'blue', 'label': '#102030'},"
                                    "'shape': {'sliceGap': 99, 'ticks': {'band': {'from': 14, 'to': 9}}},"
                                    "'texture': {'grain': 0.5},"
                                    "'animation': {'open': {'easing': 'wobbly'}},"
                                    "'sounds': {'feedback': {'select': {'file': '../escape.wav'}}}}"));
        QVERIFY2(r.theme, r.errors.empty() ? "" : r.errors.front().c_str());
        const Theme &t = *r.theme;
        const Theme &ember = defaultTheme();
        QCOMPARE(formatColor(t.colors.accent), formatColor(ember.colors.accent));
        QCOMPARE(formatColor(t.colors.label), std::string("#102030ff"));
        QCOMPARE(t.shape.sliceGap, ember.shape.sliceGap);
        QCOMPARE(t.shape.ticks.band->from, ember.shape.ticks.band->from);
        QCOMPARE(t.shape.ticks.band->to, ember.shape.ticks.band->to);
        QCOMPARE(t.texture.grain, ember.texture.grain);
        QVERIFY(t.animation.open.easing == ember.animation.open.easing);
        QCOMPARE(t.sounds.feedback.at(SoundEvent::Select).file, ember.sounds.feedback.at(SoundEvent::Select).file);
        QVERIFY(t.sounds.feedback.at(SoundEvent::Select).fromDefault);
        for (const char *key : {"colors.accent", "shape.sliceGap", "shape.ticks.band", "texture.grain", "animation.open.easing", "sounds.feedback.select.file"})
            QVERIFY2(mentions(r.warnings, std::string(key) + ": "), key);
        QVERIFY(mentions(r.warnings, "Ember's value used"));
    }

    // Still refused whole: behavior keys, a newer version, a missing or bad id
    // or name, and what is not a theme document at all. Unknown keys warn.
    void versionThreeStillRefuses()
    {
        QVERIFY(!read(json("{'format': 'org.ticktock.theme', 'version': 3, 'id': 'org.example.x', 'name': 'X', 'colors': {'order': [1]}}")).theme);
        QVERIFY(!read(json("{'format': 'org.ticktock.theme', 'version': 3, 'id': 'org.example.x', 'name': 'X', 'sounds': {'feedback': {'action': {}}}}")).theme);
        QVERIFY(!read(json("{'format': 'org.ticktock.theme', 'version': 3, 'id': 'org.example.x'}")).theme);
        QVERIFY(!read(json("{'format': 'org.ticktock.theme', 'version': 3, 'id': 'Not An Id', 'name': 'X'}")).theme);
        QVERIFY(read(json("{'format': 'org.ticktock.theme', 'version': 3, 'id': 'org.example.x', 'name': 'X', 'colors': 5}")).theme); // a malformed section is Ember's
        QVERIFY(!read(json("{'version': 3, 'id': 'org.example.x', 'name': 'X'}")).theme);
        QVERIFY(!read(json("{'format': 'org.ticktock.theme', 'version': 3, ")).theme);
        const ThemeReadResult r = read(json("{'format': 'org.ticktock.theme', 'version': 3, 'id': 'org.example.x', 'name': 'X', 'colors': {'sparkle': '#ffffff'}}"));
        QVERIFY(r.theme);
        QVERIFY(mentions(r.warnings, "colors.sparkle: unknown key"));
    }

    // Versions 1 and 2 keep their rules: complete documents, values refused.
    void olderVersionsStayStrict()
    {
        QVERIFY(!read(json("{'format': 'org.ticktock.theme', 'version': 2, 'id': 'org.example.x', 'name': 'X', 'colors': {'accent': '#3fa9ff'}}")).theme);
        QVERIFY(!read(emberWith([](QJsonObject &o) { o.insert(QStringLiteral("colors"), set(o.value(QStringLiteral("colors")).toObject(), QStringLiteral("accent"), QStringLiteral("blue"))); })).theme);
        QVERIFY(read(shipped("ember")).theme);
    }

    void versions()
    {
        QVERIFY(!read(emberWith([](QJsonObject &o) { o.insert(QStringLiteral("version"), 4); })).theme);
        QVERIFY(mentions(read(emberWith([](QJsonObject &o) { o.insert(QStringLiteral("version"), 4); })).errors, "newer than this reader"));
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
