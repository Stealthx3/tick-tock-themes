// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "qmltheme.h"

#include "wavcheck.h"

#include <theme.h>

#include <QColor>
#include <QDir>
#include <QEasingCurve>
#include <QFile>
#include <QFileInfo>
#include <QFileSystemWatcher>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>
#include <QUrl>
#include <QtEndian>
#include <QTimer>

using ticktock::themes::Animation;
using ticktock::themes::Color;
using ticktock::themes::Colors;
using ticktock::themes::DiscShape;
using ticktock::themes::Easing;
using ticktock::themes::HubShape;
using ticktock::themes::isThemeId;
using ticktock::themes::Material;
using ticktock::themes::Motion;
using ticktock::themes::OpenStyle;
using ticktock::themes::readTheme;
using ticktock::themes::soundEventKey;
using ticktock::themes::RimBand;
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
    case Easing::Bezier:
        return QEasingCurve::BezierSpline;
    }
    return QEasingCurve::OutCubic;
}

/// One effect for QML. `curve` is the BezierSpline control list QML's
/// easing.bezierCurve takes (empty for the named curves).
QVariantMap motion(const Motion &m)
{
    QVariantList curve;
    if (m.easing == Easing::Bezier)
        curve = {m.bezier[0], m.bezier[1], m.bezier[2], m.bezier[3], 1.0, 1.0};
    return {{QStringLiteral("duration"), m.duration},
            {QStringLiteral("easing"), easingType(m.easing)},
            {QStringLiteral("curve"), curve},
            {QStringLiteral("from"), m.from},
            {QStringLiteral("to"), m.to.value_or(m.from)},
            {QStringLiteral("opacityFrom"), m.opacityFrom},
            {QStringLiteral("delay"), m.delay},
            {QStringLiteral("stagger"), m.stagger},
            {QStringLiteral("each"), m.each},
            {QStringLiteral("fromDistance"), m.fromDistance.value_or(-1.0)}};
}

QVariantMap rimBand(const RimBand &b)
{
    return {{QStringLiteral("from"), b.from}, {QStringLiteral("to"), b.to}, {QStringLiteral("width"), b.width}};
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

QString Theme::document() const
{
    return m_document;
}

void Theme::setDocument(const QString &document)
{
    if (document == m_document)
        return;
    m_document = document;
    Q_EMIT documentChanged();
    if (m_source.isEmpty())
        load();
}

QVariantMap Theme::colorOverride() const
{
    return m_colorOverride;
}

void Theme::setColorOverride(const QVariantMap &colors)
{
    if (colors == m_colorOverride)
        return;
    m_colorOverride = colors;
    Q_EMIT colorOverrideChanged();
    if (!m_source.isEmpty() || !m_document.isEmpty())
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
    // An installed theme by id. Only a real id is looked up: it becomes a
    // folder name under the data directories, so it must not hold a path.
    if (!isThemeId(name.toStdString()))
        return {};
    const QString found = QStandardPaths::locate(QStandardPaths::GenericDataLocation, QLatin1String("tick-tock/themes/") + name + QLatin1String("/theme.json"));
    if (!found.isEmpty()) {
        *documentPath = found;
        return QUrl::fromLocalFile(QFileInfo(found).absolutePath() + QLatin1Char('/')).toString();
    }
    return {};
}

void Theme::watch(const QString &documentPath)
{
    if (m_watcher && !m_watcher->files().isEmpty())
        m_watcher->removePaths(m_watcher->files());
    if (documentPath.isEmpty() || documentPath.startsWith(QLatin1Char(':')))
        return;
    if (!m_watcher) {
        m_watcher = new QFileSystemWatcher(this);
        m_reload = new QTimer(this);
        m_reload->setSingleShot(true);
        m_reload->setInterval(150); // an editor's save is often a write and a rename
        connect(m_reload, &QTimer::timeout, this, &Theme::load);
        connect(m_watcher, &QFileSystemWatcher::fileChanged, m_reload, qOverload<>(&QTimer::start));
    }
    m_watcher->addPath(documentPath);
}

void Theme::load()
{
    m_status = Null;
    m_error.clear();
    m_warnings.clear();
    m_info.clear();
    m_shape.clear();
    m_colors.clear();
    m_overview.clear();
    m_texture.clear();
    m_animation.clear();
    m_sounds.clear();
    m_ambiance.clear();
    m_appearance.clear();
    m_icons.clear();
    m_fonts.clear();

    if (m_source.isEmpty() && m_document.isEmpty()) {
        Q_EMIT loaded();
        return;
    }
    QString base; // empty for an inline document: it has no folder
    QByteArray json;
    if (!m_source.isEmpty()) {
        QString documentPath;
        base = resolve(&documentPath);
        watch(documentPath);
        QFile file(documentPath);
        if (base.isEmpty() || !file.open(QIODevice::ReadOnly)) {
            m_status = Error;
            m_error = QStringLiteral("no theme called \"%1\"").arg(m_source);
            Q_EMIT loaded();
            return;
        }
        json = file.readAll();
    } else {
        json = m_document.toUtf8();
    }
    if (!m_colorOverride.isEmpty()) {
        // Lay the colors over the document's, key by key; a document that is
        // not an object is left for the reader to refuse.
        const QJsonDocument doc = QJsonDocument::fromJson(json);
        if (doc.isObject()) {
            QJsonObject root = doc.object();
            QJsonObject colors = root.value(QLatin1String("colors")).toObject();
            for (auto it = m_colorOverride.cbegin(); it != m_colorOverride.cend(); ++it)
                colors.insert(it.key(), QJsonValue::fromVariant(it.value()));
            root.insert(QLatin1String("colors"), colors);
            json = QJsonDocument(root).toJson(QJsonDocument::Compact);
        }
    }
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
    // Version 3: files the theme left out are Ember's, inside Ember's folder.
    const QString emberBase = QStringLiteral("qrc") + QLatin1String(BuiltInPrefix) + QStringLiteral("ember/");
    auto url = [&](const std::string &relative, bool fromDefault = false) {
        if (relative.empty() || (!fromDefault && base.isEmpty()))
            return QString(); // an inline document has no files of its own
        return QString((fromDefault ? emberBase : base) + q(relative));
    };

    m_info = {{QStringLiteral("formatVersion"), t.formatVersion},
              {QStringLiteral("id"), q(t.id)},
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
               {QStringLiteral("discOuter"), t.shape.discOuter},
               {QStringLiteral("sliceInset"), t.shape.sliceInset},
               {QStringLiteral("dimmedOpacity"), t.shape.dimmedOpacity},
               {QStringLiteral("aimedScale"), t.shape.aimedScale},
               {QStringLiteral("minIconSize"), t.shape.minIconSize},
               {QStringLiteral("previewIconSize"), t.shape.previewIconSize}};
    QVariantMap ticks{{QStringLiteral("count"), t.shape.ticks.count},
                      {QStringLiteral("majorEvery"), t.shape.ticks.majorEvery},
                      {QStringLiteral("length"), t.shape.ticks.length},
                      {QStringLiteral("width"), t.shape.ticks.width}};
    if (t.shape.ticks.band)
        ticks.insert(QStringLiteral("band"), rimBand(*t.shape.ticks.band));
    if (t.shape.ticks.boundary)
        ticks.insert(QStringLiteral("boundary"), rimBand(*t.shape.ticks.boundary));
    m_shape.insert(QStringLiteral("ticks"), ticks);
    if (const auto &h = t.shape.handArc)
        m_shape.insert(QStringLiteral("handArc"),
                       QVariantMap{{QStringLiteral("depth"), h->depth},
                                   {QStringLiteral("spanFraction"), h->spanFraction},
                                   {QStringLiteral("maxHalfSpan"), h->maxHalfSpan},
                                   {QStringLiteral("notchFrom"), h->notchFrom},
                                   {QStringLiteral("notchTo"), h->notchTo},
                                   {QStringLiteral("notchWidth"), h->notchWidth}});
    if (const auto &l = t.shape.labels)
        m_shape.insert(QStringLiteral("labels"),
                       QVariantMap{{QStringLiteral("size"), l->size},
                                   {QStringLiteral("icon"), l->icon},
                                   {QStringLiteral("aimedIcon"), l->aimedIcon},
                                   {QStringLiteral("aimedName"), l->aimedName}});
    if (const auto &d = t.shape.shadow)
        m_shape.insert(QStringLiteral("shadow"),
                       QVariantMap{{QStringLiteral("size"), d->size}, {QStringLiteral("blur"), d->blur}, {QStringLiteral("offsetY"), d->offsetY}});
    if (const auto &d = t.shape.clockShadow)
        m_shape.insert(QStringLiteral("clockShadow"), QVariantMap{{QStringLiteral("blur"), d->blur}, {QStringLiteral("offsetY"), d->offsetY}});
    if (t.shape.flashBand)
        m_shape.insert(QStringLiteral("flashBand"), rimBand(*t.shape.flashBand));
    if (const auto &o = t.shape.outline)
        m_shape.insert(QStringLiteral("outline"),
                       QVariantMap{{QStringLiteral("path"), q(o->path)}, {QStringLiteral("center"), o->center}, {QStringLiteral("specimen"), o->specimen}});
    const Colors &c = t.colors;
    // Version 2 tokens resolve to their fallbacks here, so a look always reads every token.
    // `top` laid over `below` (source over): a solid color from a translucent token.
    auto over = [](const QColor &top, const QColor &below) {
        const qreal a = top.alphaF() + below.alphaF() * (1 - top.alphaF());
        if (a <= 0)
            return QColor(Qt::transparent);
        auto mix = [&](qreal t, qreal b) { return (t * top.alphaF() + b * below.alphaF() * (1 - top.alphaF())) / a; };
        return QColor::fromRgbF(float(mix(top.redF(), below.redF())), float(mix(top.greenF(), below.greenF())), float(mix(top.blueF(), below.blueF())), float(a));
    };
    const QColor none(Qt::transparent);
    auto withAlpha = [](QColor color, qreal alpha) {
        color.setAlphaF(float(alpha));
        return color;
    };
    auto orElse = [](const std::optional<Color> &v, const QColor &fallback) { return v ? toQColor(*v) : fallback; };
    QVariantList fills;
    for (const Color &f : c.fills)
        fills << toQColor(f);
    if (t.overview) {
        const auto &v = *t.overview;
        auto put = [this](const char *key, const auto &color) {
            if (color)
                m_overview.insert(QLatin1String(key), toQColor(*color));
        };
        put("dim", v.dim);
        put("card", v.card);
        put("cardBar", v.cardBar);
        put("cardBorder", v.cardBorder);
        put("glow", v.glow);
        put("chip", v.chip);
        put("handBadge", v.handBadge);
        QVariantList badges;
        for (const auto &b : v.badges)
            badges << toQColor(b);
        m_overview.insert(QStringLiteral("badges"), badges);
        m_overview.insert(QStringLiteral("cardRadius"), v.cardRadius);
        m_overview.insert(QStringLiteral("glowRadius"), v.glowRadius);
        m_overview.insert(QStringLiteral("dropFrameRadius"), v.dropFrameRadius);
    }
    m_colors = {{QStringLiteral("surface"), toQColor(c.surface)},       {QStringLiteral("surfaceEdge"), toQColor(c.surfaceEdge)},
                {QStringLiteral("label"), toQColor(c.label)},           {QStringLiteral("labelMuted"), toQColor(c.labelMuted)},
                {QStringLiteral("accent"), toQColor(c.accent)},         {QStringLiteral("accentLabel"), toQColor(c.accentLabel)},
                {QStringLiteral("hub"), toQColor(c.hub)},               {QStringLiteral("hubLabel"), toQColor(c.hubLabel)},
                {QStringLiteral("tick"), toQColor(c.tick)},             {QStringLiteral("link"), toQColor(c.link)},
                {QStringLiteral("fill"), orElse(c.fill, none)},         {QStringLiteral("fillEdge"), orElse(c.fillEdge, none)},
                {QStringLiteral("hubEdge"), orElse(c.hubEdge, toQColor(c.surfaceEdge))},
                {QStringLiteral("tickMinor"), orElse(c.tickMinor, toQColor(c.tick))},
                {QStringLiteral("flash"), orElse(c.flash, toQColor(c.accent))},
                // A missing danger is Ember's, never an empty color (controls CT-30).
                {QStringLiteral("danger"), orElse(c.danger, QColor::fromRgba(0x1aff5a5a))},
                {QStringLiteral("dangerLabel"), orElse(c.dangerLabel, toQColor(c.label))},
                {QStringLiteral("shadow"), orElse(c.shadow, none)},
                {QStringLiteral("raised"), orElse(c.raised, over(orElse(c.fill, none), toQColor(c.surface)))},
                {QStringLiteral("accentFill"), orElse(c.accentFill, toQColor(c.accent))},
                {QStringLiteral("attention"), orElse(c.attention, toQColor(c.accent))},
                {QStringLiteral("callAnswer"), orElse(c.callAnswer, QColor(0x2f, 0x7d, 0x57))},
                {QStringLiteral("callDecline"), orElse(c.callDecline, QColor(0x8c, 0x2f, 0x2f))},
                {QStringLiteral("callLabel"), orElse(c.callLabel, QColor(Qt::white))},
                {QStringLiteral("peekDisc"), orElse(c.peekDisc, withAlpha(toQColor(c.surface), 0.9))},
                {QStringLiteral("peekRim"), orElse(c.peekRim, withAlpha(toQColor(c.label), 0.22))},
                {QStringLiteral("peekGlyph"), orElse(c.peekGlyph, toQColor(c.label))},
                {QStringLiteral("fills"), fills}};
    m_texture = {{QStringLiteral("material"), QString::fromLatin1(materialName(t.texture.material))},
                 {QStringLiteral("opacity"), t.texture.opacity},
                 {QStringLiteral("sheen"), t.texture.sheen},
                 {QStringLiteral("grain"), t.texture.grain},
                 {QStringLiteral("backgroundBlur"), t.texture.backgroundBlur},
                 // Logical pixels; a version 1 theme's 0 to 1 hint maps onto 0 to 32 px (GUESS).
                 {QStringLiteral("backdropBlur"), t.texture.backdropBlur.value_or(t.texture.backgroundBlur * 32)},
                 {QStringLiteral("image"), url(t.texture.image, t.texture.imageFromDefault)}};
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
    // Version 2 effects; an unset one is absent and happens at once.
    const std::pair<const char *, const std::optional<Motion> *> extra[] = {
        {"selectFlash", &a.selectFlash},           {"flip", &a.flip},           {"aimHandSwing", &a.aimHandSwing},
        {"aimHandFade", &a.aimHandFade},           {"submenuLink", &a.submenuLink}, {"childRing", &a.childRing},
        {"submenuFold", &a.submenuFold},           {"submenuRegrow", &a.submenuRegrow}, {"controlSlicesOut", &a.controlSlicesOut},
        {"controlIn", &a.controlIn},               {"controlBackOrbit", &a.controlBackOrbit},
        {"controlGather", &a.controlGather},       {"controlHold", &a.controlHold},     {"controlBecome", &a.controlBecome},
        {"controlReturn", &a.controlReturn},
    };
    for (const auto &[key, m] : extra) {
        if (*m)
            m_animation.insert(QString::fromLatin1(key), motion(**m));
    }
    // A sound file the playback path would resample or refuse is reported
    // here, where the settings can show it, not at play time (audit TH-19).
    auto checkWav = [this](const QString &where, const QString &url) {
        if (url.isEmpty())
            return;
        const QString path = url.startsWith(QLatin1String("qrc:")) ? url.mid(3) : QUrl(url).toLocalFile();
        QFile f(path);
        if (!f.open(QIODevice::ReadOnly)) {
            m_warnings << QStringLiteral("%1: cannot read %2").arg(where, url);
            return;
        }
        const QByteArray head = f.read(4096);
        const qsizetype fmt = head.indexOf("fmt ");
        if (!head.startsWith("RIFF") || head.mid(8, 4) != "WAVE" || fmt < 0 || fmt + 24 > head.size()) {
            m_warnings << QStringLiteral("%1: %2 is not a WAV file").arg(where, url);
            return;
        }
        const char *p = head.constData() + fmt + 8;
        const int format = qFromLittleEndian<quint16>(p), rate = int(qFromLittleEndian<quint32>(p + 4)), bits = qFromLittleEndian<quint16>(p + 14);
        if (format != 1 || (bits != 16 && bits != 24) || rate != 48000)
            m_warnings << QStringLiteral("%1: %2 is %3 Hz, %4-bit%5; sounds should be PCM, 16 or 24-bit, at 48 kHz (they are resampled or refused at play time)")
                              .arg(where, url)
                              .arg(rate)
                              .arg(bits)
                              .arg(format == 1 ? QString() : QStringLiteral(", not PCM"));
        const QString problem = ticktock::themes::wavProblem(QUrl(url));
        if (!problem.isEmpty())
            m_warnings << QStringLiteral("%1: %2 %3; it may stay silent").arg(where, url, problem);
    };
    for (const auto &[event, sound] : t.sounds.feedback) {
        if (!sound.fromDefault)
            checkWav(QStringLiteral("sounds.feedback.") + q(std::string(soundEventKey(event))), url(sound.file));
    }
    if (t.sounds.ambiance && !t.sounds.ambiance->fromDefault)
        checkWav(QStringLiteral("sounds.ambiance"), url(t.sounds.ambiance->file));
    for (const auto &[event, sound] : t.sounds.feedback)
        m_sounds.insert(q(std::string(soundEventKey(event))),
                        QVariantMap{{QStringLiteral("url"), url(sound.file, sound.fromDefault)},
                                    {QStringLiteral("volume"), sound.volume},
                                    {QStringLiteral("loudness"), sound.loudness ? QVariant(*sound.loudness) : QVariant()}});
    if (t.sounds.ambiance)
        m_ambiance = {{QStringLiteral("url"), url(t.sounds.ambiance->file, t.sounds.ambiance->fromDefault)}, {QStringLiteral("volume"), t.sounds.ambiance->volume}};
    if (t.appearance) {
        const bool dark = t.appearance->mode == ticktock::themes::AppMode::Dark;
        const QString scheme = QString::fromStdString(t.appearance->colorScheme);
        m_appearance = {{QStringLiteral("mode"), dark ? QStringLiteral("dark") : QStringLiteral("light")},
                        {QStringLiteral("colorScheme"), !scheme.isEmpty() ? scheme : dark ? QStringLiteral("BreezeDark") : QStringLiteral("BreezeLight")}};
    }
    if (t.icons && !t.icons->apps.empty())
        m_icons = {{QStringLiteral("apps"), QString::fromStdString(t.icons->apps)}};
    if (t.fonts) {
        const auto add = [this](const char *role, const std::optional<ticktock::themes::FontFace> &f) {
            if (f)
                m_fonts.insert(QLatin1String(role),
                               QVariantMap{{QStringLiteral("family"), QString::fromStdString(f->family)},
                                           {QStringLiteral("style"), QString::fromStdString(f->style)},
                                           {QStringLiteral("weight"), f->weight}});
        };
        add("display", t.fonts->display);
        add("hub", t.fonts->hub);
        add("label", t.fonts->label);
        add("detail", t.fonts->detail);
    }
    m_status = Ready;
    Q_EMIT loaded();
}

qreal Theme::controlRingOuter(qreal radius, qreal zoom) const
{
    if (m_shape.value(QStringLiteral("disc")).toString() != QLatin1String("glass-disc"))
        return radius;
    const qreal outer = m_shape.value(QStringLiteral("discOuter"), 1.0).toReal();
    const qreal edge = m_shape.value(QStringLiteral("edgeWidth"), 0.0).toReal();
    return radius * outer + edge * zoom / 2;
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
int Theme::formatVersion() const
{
    return m_info.value(QStringLiteral("formatVersion"), 0).toInt();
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
QVariantMap Theme::overview() const
{
    return m_overview;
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
QVariantMap Theme::appearance() const
{
    return m_appearance;
}

QVariantMap Theme::fonts() const
{
    return m_fonts;
}

QVariantMap Theme::icons() const
{
    return m_icons;
}
QVariantMap Theme::ambiance() const
{
    return m_ambiance;
}
