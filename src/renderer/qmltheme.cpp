// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "qmltheme.h"

#include <theme.h>

#include <QColor>
#include <QDir>
#include <QEasingCurve>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>

using ticktock::themes::Animation;
using ticktock::themes::Color;
using ticktock::themes::Colors;
using ticktock::themes::DiscShape;
using ticktock::themes::Easing;
using ticktock::themes::HubShape;
using ticktock::themes::Material;
using ticktock::themes::Motion;
using ticktock::themes::OpenStyle;
using ticktock::themes::readTheme;
using ticktock::themes::soundEventKey;
using ticktock::themes::ThemeReadResult;

namespace
{
// The shipped themes are compiled into the module (src/renderer/CMakeLists.txt,
// TICKTOCK_SHIPPED_THEMES). Release 1 ships Ember only; Petal is a test theme
// loaded by folder.
constexpr auto BuiltInPrefix = ":/ticktock-themes/";
const QStringList BuiltIn = {QStringLiteral("ember")};

QString q(const std::string &s)
{
    return QString::fromStdString(s);
}

QColor toQColor(const Color &c)
{
    return QColor(c.r, c.g, c.b, c.a);
}

const char *discName(DiscShape d)
{
    switch (d) {
    case DiscShape::GlassDisc:
        return "glass-disc";
    case DiscShape::Petals:
        return "petals";
    case DiscShape::Orbit:
        return "orbit";
    case DiscShape::Facets:
        return "facets";
    case DiscShape::Dial:
        return "dial";
    case DiscShape::Outline:
        return "outline";
    }
    return "glass-disc";
}

const char *materialName(Material m)
{
    switch (m) {
    case Material::Glass:
        return "glass";
    case Material::Matte:
        return "matte";
    case Material::Flat:
        return "flat";
    case Material::Metal:
        return "metal";
    }
    return "flat";
}

const char *openStyleName(OpenStyle s)
{
    switch (s) {
    case OpenStyle::Bloom:
        return "bloom";
    case OpenStyle::Unfold:
        return "unfold";
    case OpenStyle::Travel:
        return "travel";
    case OpenStyle::Swing:
        return "swing";
    case OpenStyle::Sweep:
        return "sweep";
    case OpenStyle::Draw:
        return "draw";
    }
    return "bloom";
}

int easingType(Easing e)
{
    switch (e) {
    case Easing::Linear:
        return QEasingCurve::Linear;
    case Easing::InQuad:
        return QEasingCurve::InQuad;
    case Easing::OutQuad:
        return QEasingCurve::OutQuad;
    case Easing::InOutQuad:
        return QEasingCurve::InOutQuad;
    case Easing::InCubic:
        return QEasingCurve::InCubic;
    case Easing::OutCubic:
        return QEasingCurve::OutCubic;
    case Easing::InOutCubic:
        return QEasingCurve::InOutCubic;
    case Easing::OutBack:
        return QEasingCurve::OutBack;
    }
    return QEasingCurve::OutCubic;
}

QVariantMap motion(const Motion &m)
{
    return {{QStringLiteral("duration"), m.duration}, {QStringLiteral("easing"), easingType(m.easing)}, {QStringLiteral("from"), m.from}};
}
} // namespace

Theme::Theme(QObject *parent)
    : QObject(parent)
{
}

QStringList Theme::builtIn()
{
    return BuiltIn;
}

QString Theme::source() const
{
    return m_source;
}

void Theme::setSource(const QString &source)
{
    if (source == m_source)
        return;
    m_source = source;
    Q_EMIT sourceChanged();
    load();
}

QString Theme::resolve(QString *documentPath) const
{
    QString name = m_source;
    // A shipped theme by short name or id.
    QString shortName = name;
    if (shortName.startsWith(QLatin1String("org.ticktock.")))
        shortName = shortName.mid(13);
    if (BuiltIn.contains(shortName)) {
        *documentPath = QLatin1String(BuiltInPrefix) + shortName + QLatin1String("/theme.json");
        return QStringLiteral("qrc") + QLatin1String(BuiltInPrefix) + shortName + QLatin1Char('/');
    }
    // A folder, as a path or a file URL.
    QString folder = name.startsWith(QLatin1String("file:")) ? QUrl(name).toLocalFile() : name;
    if (QFileInfo(folder).isDir() && QFileInfo::exists(folder + QLatin1String("/theme.json"))) {
        folder = QFileInfo(folder).absoluteFilePath();
        *documentPath = folder + QLatin1String("/theme.json");
        return QUrl::fromLocalFile(folder + QLatin1Char('/')).toString();
    }
    // An installed theme by id.
    const QString found = QStandardPaths::locate(QStandardPaths::GenericDataLocation, QLatin1String("tick-tock/themes/") + name + QLatin1String("/theme.json"));
    if (!found.isEmpty()) {
        *documentPath = found;
        return QUrl::fromLocalFile(QFileInfo(found).absolutePath() + QLatin1Char('/')).toString();
    }
    return {};
}

void Theme::load()
{
    m_status = Null;
    m_error.clear();
    m_warnings.clear();
    m_info.clear();
    m_shape.clear();
    m_colors.clear();
    m_texture.clear();
    m_animation.clear();
    m_sounds.clear();
    m_ambiance.clear();

    if (m_source.isEmpty()) {
        Q_EMIT loaded();
        return;
    }
    QString documentPath;
    const QString base = resolve(&documentPath);
    QFile file(documentPath);
    if (base.isEmpty() || !file.open(QIODevice::ReadOnly)) {
        m_status = Error;
        m_error = QStringLiteral("no theme called \"%1\"").arg(m_source);
        Q_EMIT loaded();
        return;
    }
    const QByteArray json = file.readAll();
    const ThemeReadResult r = readTheme(std::string_view(json.constData(), size_t(json.size())));
    for (const std::string &w : r.warnings)
        m_warnings << q(w);
    if (!r.theme) {
        m_status = Error;
        QStringList errors;
        for (const std::string &e : r.errors)
            errors << q(e);
        m_error = errors.join(QLatin1String("; "));
        Q_EMIT loaded();
        return;
    }
    const ticktock::themes::Theme &t = *r.theme;
    auto url = [&](const std::string &relative) { return relative.empty() ? QString() : base + q(relative); };

    m_info = {{QStringLiteral("id"), q(t.id)},
              {QStringLiteral("name"), q(t.name)},
              {QStringLiteral("author"), q(t.author)},
              {QStringLiteral("version"), q(t.version)},
              {QStringLiteral("license"), q(t.license)},
              {QStringLiteral("description"), q(t.description)}};
    m_shape = {{QStringLiteral("disc"), QString::fromLatin1(discName(t.shape.disc))},
               {QStringLiteral("hub"), t.shape.hub == HubShape::Ring ? QStringLiteral("ring") : QStringLiteral("disc")},
               {QStringLiteral("sliceGap"), t.shape.sliceGap},
               {QStringLiteral("cornerRadius"), t.shape.cornerRadius},
               {QStringLiteral("edgeWidth"), t.shape.edgeWidth},
               {QStringLiteral("aimHandWidth"), t.shape.aimHandWidth},
               {QStringLiteral("ticks"),
                QVariantMap{{QStringLiteral("count"), t.shape.ticks.count},
                            {QStringLiteral("majorEvery"), t.shape.ticks.majorEvery},
                            {QStringLiteral("length"), t.shape.ticks.length},
                            {QStringLiteral("width"), t.shape.ticks.width}}}};
    const Colors &c = t.colors;
    m_colors = {{QStringLiteral("surface"), toQColor(c.surface)},       {QStringLiteral("surfaceEdge"), toQColor(c.surfaceEdge)},
                {QStringLiteral("label"), toQColor(c.label)},           {QStringLiteral("labelMuted"), toQColor(c.labelMuted)},
                {QStringLiteral("accent"), toQColor(c.accent)},         {QStringLiteral("accentLabel"), toQColor(c.accentLabel)},
                {QStringLiteral("hub"), toQColor(c.hub)},               {QStringLiteral("hubLabel"), toQColor(c.hubLabel)},
                {QStringLiteral("tick"), toQColor(c.tick)},             {QStringLiteral("link"), toQColor(c.link)}};
    m_texture = {{QStringLiteral("material"), QString::fromLatin1(materialName(t.texture.material))},
                 {QStringLiteral("opacity"), t.texture.opacity},
                 {QStringLiteral("sheen"), t.texture.sheen},
                 {QStringLiteral("grain"), t.texture.grain},
                 {QStringLiteral("backgroundBlur"), t.texture.backgroundBlur},
                 {QStringLiteral("image"), url(t.texture.image)}};
    const Animation &a = t.animation;
    m_animation = {{QStringLiteral("openStyle"), QString::fromLatin1(openStyleName(a.openStyle))},
                   {QStringLiteral("open"), motion(a.open)},
                   {QStringLiteral("close"), motion(a.close)},
                   {QStringLiteral("aimFill"), motion(a.aimFill)},
                   {QStringLiteral("aimDrain"), motion(a.aimDrain)},
                   {QStringLiteral("rimFlash"), motion(a.rimFlash)},
                   {QStringLiteral("hubLabel"), motion(a.hubLabel)},
                   {QStringLiteral("submenu"), motion(a.submenu)},
                   {QStringLiteral("zoom"), motion(a.zoom)},
                   {QStringLiteral("aimHand"), motion(a.aimHand)}};
    for (const auto &[event, sound] : t.sounds.feedback)
        m_sounds.insert(q(std::string(soundEventKey(event))), QVariantMap{{QStringLiteral("url"), url(sound.file)}, {QStringLiteral("volume"), sound.volume}});
    if (t.sounds.ambiance)
        m_ambiance = {{QStringLiteral("url"), url(t.sounds.ambiance->file)}, {QStringLiteral("volume"), t.sounds.ambiance->volume}};
    m_status = Ready;
    Q_EMIT loaded();
}

Theme::Status Theme::status() const
{
    return m_status;
}
QString Theme::errorString() const
{
    return m_error;
}
QStringList Theme::warnings() const
{
    return m_warnings;
}
QString Theme::themeId() const
{
    return m_info.value(QStringLiteral("id")).toString();
}
QString Theme::name() const
{
    return m_info.value(QStringLiteral("name")).toString();
}
QString Theme::author() const
{
    return m_info.value(QStringLiteral("author")).toString();
}
QString Theme::themeVersion() const
{
    return m_info.value(QStringLiteral("version")).toString();
}
QString Theme::license() const
{
    return m_info.value(QStringLiteral("license")).toString();
}
QString Theme::description() const
{
    return m_info.value(QStringLiteral("description")).toString();
}
QVariantMap Theme::shape() const
{
    return m_shape;
}
QVariantMap Theme::colors() const
{
    return m_colors;
}
QVariantMap Theme::texture() const
{
    return m_texture;
}
QVariantMap Theme::animation() const
{
    return m_animation;
}
QVariantMap Theme::sounds() const
{
    return m_sounds;
}
QVariantMap Theme::ambiance() const
{
    return m_ambiance;
}
