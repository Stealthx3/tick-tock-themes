// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "theme.h"
#include "ember-default.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QString>
#include <QStringList>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <set>
#include <utility>

namespace ticktock::themes
{
namespace
{

/// Keys that would reach into slice order or behavior (rule 1.19). A theme that
/// carries any of them, at any depth, is refused, so no future reader can be
/// tempted to honor them.
const std::set<std::string> &behaviorKeys()
{
    static const std::set<std::string> keys = {
        "action",     "actions",   "angle",     "angles",   "bindings",  "code",        "commitDistance", "commitDistanceMm", "direction", "directions",
        "enabled",    "hitTest",   "hubRadius", "input",    "items",     "keys",        "layout",         "maxSlices", "menu",
        "metrics",    "mode",      "order",     "qml",      "radius",    "ringWidth",   "script",         "scripts",   "shortcut",
        "shortcuts",  "slices",    "spanStart", "targets",  "zoomLimits", "zoomStep",
    };
    return keys;
}

std::string str(const QString &s)
{
    return s.toStdString();
}

class Reader
{
public:
    ThemeReadResult result;
    int version = 1; ///< The document's format version.

    void error(const std::string &where, const std::string &what)
    {
        result.errors.push_back(where + ": " + what);
    }
    void warn(const std::string &where, const std::string &what)
    {
        result.warnings.push_back(where + ": " + what);
    }

    /// Refuses behavior keys anywhere below `value`.
    void scanForBehavior(const QJsonValue &value, const std::string &where)
    {
        if (value.isObject()) {
            const QJsonObject o = value.toObject();
            for (auto it = o.begin(); it != o.end(); ++it) {
                const std::string key = str(it.key());
                const std::string path = where.empty() ? key : where + "." + key;
                // appearance.mode is dark or light for applications, not
                // the pie's mode: the one name the scan lets through.
                if (behaviorKeys().count(key) && path != "appearance.mode")
                    error(path, "a theme cannot change slice order or how the pie behaves (rule 1.19)");
                scanForBehavior(it.value(), path);
            }
        } else if (value.isArray()) {
            const QJsonArray a = value.toArray();
            for (qsizetype i = 0; i < a.size(); ++i)
                scanForBehavior(a.at(i), where + "[" + std::to_string(i) + "]");
        }
    }

    /// Warns about keys outside `known`.
    void checkKeys(const QJsonObject &o, const std::string &where, std::initializer_list<const char *> known, std::initializer_list<const char *> sinceV2 = {})
    {
        std::vector<const char *> all(known);
        if (version >= 2)
            all.insert(all.end(), sinceV2.begin(), sinceV2.end());
        for (auto it = o.begin(); it != o.end(); ++it) {
            const std::string key = str(it.key());
            if (behaviorKeys().count(key) && !(where == "appearance" && key == "mode"))
                continue; // already an error
            if (std::none_of(all.begin(), all.end(), [&](const char *k) { return key == k; }))
                warn(where.empty() ? key : where + "." + key, "unknown key, ignored");
        }
    }

    QJsonObject object(const QJsonObject &parent, const char *key, const std::string &where, bool required = true)
    {
        const QJsonValue v = parent.value(QLatin1String(key));
        if (v.isUndefined()) {
            if (required)
                error(where + key, "missing");
            return {};
        }
        if (!v.isObject()) {
            error(where + key, "must be an object");
            return {};
        }
        return v.toObject();
    }

    std::string text(const QJsonObject &o, const char *key, const std::string &where, bool required)
    {
        const QJsonValue v = o.value(QLatin1String(key));
        if (v.isUndefined()) {
            if (required)
                error(where + key, "missing");
            return {};
        }
        if (!v.isString()) {
            error(where + key, "must be a string");
            return {};
        }
        const std::string s = str(v.toString());
        if (required && s.empty())
            error(where + key, "must not be empty");
        return s;
    }

    double number(const QJsonObject &o, const char *key, const std::string &where, double lo, double hi, std::optional<double> fallback)
    {
        const QJsonValue v = o.value(QLatin1String(key));
        if (v.isUndefined()) {
            if (!fallback)
                error(where + key, "missing");
            return fallback.value_or(lo);
        }
        if (!v.isDouble() || !std::isfinite(v.toDouble())) {
            error(where + key, "must be a number");
            return fallback.value_or(lo);
        }
        const double d = v.toDouble();
        if (d < lo || d > hi) {
            error(where + key, "must be from " + trim(lo) + " to " + trim(hi));
            return std::clamp(d, lo, hi);
        }
        return d;
    }

    static std::string trim(double d)
    {
        std::string s = std::to_string(d);
        while (s.size() > 1 && s.back() == '0')
            s.pop_back();
        if (!s.empty() && s.back() == '.')
            s.pop_back();
        return s;
    }

    template<typename E>
    E choice(const QJsonObject &o, const char *key, const std::string &where, std::initializer_list<std::pair<const char *, E>> options, std::optional<E> fallback)
    {
        const QJsonValue v = o.value(QLatin1String(key));
        if (v.isUndefined()) {
            if (!fallback)
                error(where + key, "missing");
            return fallback.value_or(options.begin()->second);
        }
        const std::string s = str(v.toString());
        for (const auto &[name, value] : options) {
            if (s == name)
                return value;
        }
        std::string all;
        for (const auto &[name, value] : options)
            all += (all.empty() ? "" : ", ") + std::string(name);
        error(where + key, "must be one of " + all);
        return fallback.value_or(options.begin()->second);
    }

    /// A version 2 color: absent is fine.
    std::optional<Color> optionalColor(const QJsonObject &o, const char *key, const std::string &where)
    {
        if (version < 2 || !o.contains(QLatin1String(key)))
            return std::nullopt;
        return color(o, key, where);
    }

    /// A version 2 number: absent is fine.
    std::optional<double> optionalNumber(const QJsonObject &o, const char *key, const std::string &where, double lo, double hi)
    {
        if (version < 2 || !o.contains(QLatin1String(key)))
            return std::nullopt;
        return number(o, key, where, lo, hi, std::nullopt);
    }

    RimBand rimBand(const QJsonObject &parent, const char *key, const std::string &where, bool withWidth)
    {
        const QJsonObject o = object(parent, key, where);
        const std::string at = where + key + ".";
        if (withWidth)
            checkKeys(o, where + key, {"from", "to", "width"});
        else
            checkKeys(o, where + key, {"from", "to"});
        RimBand b;
        b.from = number(o, "from", at, -200, 200, std::nullopt);
        b.to = number(o, "to", at, -200, 200, std::nullopt);
        if (withWidth)
            b.width = number(o, "width", at, 0, 8, 1.0);
        if (b.to < b.from)
            error(where + key, "\"to\" must not be less than \"from\"");
        return b;
    }

    /// "cubic-bezier(x1, y1, x2, y2)" as in CSS: x in 0 to 1.
    bool bezier(const std::string &text, std::array<double, 4> &out)
    {
        const std::string head = "cubic-bezier(";
        if (text.rfind(head, 0) != 0 || text.back() != ')')
            return false;
        std::string inner = text.substr(head.size(), text.size() - head.size() - 1);
        std::replace(inner.begin(), inner.end(), ',', ' ');
        const QStringList parts = QString::fromStdString(inner).split(QLatin1Char(' '), Qt::SkipEmptyParts);
        if (parts.size() != 4)
            return false;
        for (int i = 0; i < 4; ++i) {
            bool ok = false;
            out[size_t(i)] = parts[i].toDouble(&ok);
            if (!ok || !std::isfinite(out[size_t(i)]))
                return false;
        }
        return out[0] >= 0 && out[0] <= 1 && out[2] >= 0 && out[2] <= 1 && out[1] >= -2 && out[1] <= 3 && out[3] >= -2 && out[3] <= 3;
    }

    Color color(const QJsonObject &o, const char *key, const std::string &where)
    {
        const QJsonValue v = o.value(QLatin1String(key));
        if (v.isUndefined()) {
            error(where + key, "missing");
            return {};
        }
        const auto c = v.isString() ? parseColor(str(v.toString())) : std::nullopt;
        if (!c) {
            error(where + key, "must be a color, \"#rrggbb\" or \"#rrggbbaa\"");
            return {};
        }
        return *c;
    }

    std::string file(const QJsonObject &o, const char *key, const std::string &where, bool required, std::initializer_list<const char *> extensions)
    {
        const std::string f = text(o, key, where, required);
        if (f.empty())
            return f;
        if (!isSafeThemePath(f)) {
            error(where + key, "must be a relative path inside the theme folder");
            return {};
        }
        std::string lower = f;
        std::transform(lower.begin(), lower.end(), lower.begin(), [](unsigned char ch) { return char(std::tolower(ch)); });
        const bool ok = std::any_of(extensions.begin(), extensions.end(), [&](const char *ext) {
            const std::string e(ext);
            return lower.size() > e.size() && lower.compare(lower.size() - e.size(), e.size(), e) == 0;
        });
        if (!ok) {
            std::string all;
            for (const char *e : extensions)
                all += (all.empty() ? "" : ", ") + std::string(e);
            error(where + key, "must be a " + all + " file");
            return {};
        }
        return f;
    }

    Motion motion(const QJsonObject &parent, const char *key, const std::string &where, bool withFrom)
    {
        Motion m;
        if (withFrom)
            m.opacityFrom = 0; // open, close and submenu fade, as in version 1
        const QJsonObject o = object(parent, key, where);
        const std::string at = where + key + ".";
        if (withFrom)
            checkKeys(o, where + key, {"duration", "easing", "from"}, {"to", "opacityFrom", "delay", "stagger", "each", "fromDistance"});
        else
            checkKeys(o, where + key, {"duration", "easing"}, {"from", "to", "opacityFrom", "delay", "stagger", "each", "fromDistance"});
        m.duration = int(std::lround(number(o, "duration", at, 0, 2000, std::nullopt)));
        const QJsonValue curve = o.value(QLatin1String("easing"));
        if (version >= 2 && curve.isString() && curve.toString().startsWith(QLatin1String("cubic-bezier"))) {
            m.easing = Easing::Bezier;
            if (!bezier(str(curve.toString()), m.bezier))
                error(at + "easing", "must be \"cubic-bezier(x1, y1, x2, y2)\" with x1 and x2 from 0 to 1");
        } else
            m.easing = choice<Easing>(o, "easing", at,
                                  {{"linear", Easing::Linear},
                                   {"in-quad", Easing::InQuad},
                                   {"out-quad", Easing::OutQuad},
                                   {"in-out-quad", Easing::InOutQuad},
                                   {"in-cubic", Easing::InCubic},
                                   {"out-cubic", Easing::OutCubic},
                                   {"in-out-cubic", Easing::InOutCubic},
                                   {"out-back", Easing::OutBack}},
                                  Easing::OutCubic);
        if (withFrom || version >= 2)
            m.from = number(o, "from", at, 0, 1, 0.0);
        if (version >= 2) {
            m.to = optionalNumber(o, "to", at, 0, 1);
            m.opacityFrom = number(o, "opacityFrom", at, 0, 1, m.opacityFrom);
            m.delay = int(std::lround(number(o, "delay", at, 0, 2000, 0.0)));
            m.stagger = int(std::lround(number(o, "stagger", at, 0, 500, 0.0)));
            m.each = int(std::lround(number(o, "each", at, 0, 2000, 0.0)));
            m.fromDistance = optionalNumber(o, "fromDistance", at, 0, 200);
        }
        return m;
    }

    /// A version 2 effect: absent means at once.
    std::optional<Motion> optionalMotion(const QJsonObject &parent, const char *key, const std::string &where)
    {
        if (version < 2 || !parent.contains(QLatin1String(key)))
            return std::nullopt;
        return motion(parent, key, where, false);
    }

    Sound sound(const QJsonObject &o, const std::string &where)
    {
        checkKeys(o, where, {"file", "volume"}, {"loudness"});
        Sound s;
        s.file = file(o, "file", where + ".", true, {".wav"});
        s.volume = number(o, "volume", where + ".", 0, 1, 1.0);
        s.loudness = optionalNumber(o, "loudness", where + ".", -70, 0);
        return s;
    }
};

} // namespace

std::string_view soundEventKey(SoundEvent event)
{
    switch (event) {
    case SoundEvent::Open:
        return "open";
    case SoundEvent::Aim:
        return "aim";
    case SoundEvent::Select:
        return "select";
    case SoundEvent::Back:
        return "back";
    case SoundEvent::Cancel:
        return "cancel";
    case SoundEvent::Submenu:
        return "submenu";
    case SoundEvent::Detent:
        return "detent";
    case SoundEvent::Notch:
        return "notch";
    case SoundEvent::Flip:
        return "flip";
    case SoundEvent::NotificationArrive:
        return "notificationArrive";
    case SoundEvent::NotificationFold:
        return "notificationFold";
    case SoundEvent::TimepieceDodge:
        return "timepieceDodge";
    case SoundEvent::TimepieceWake:
        return "timepieceWake";
    case SoundEvent::FlipOff:
        return "flipOff";
    case SoundEvent::Tick:
        return "tick";
    case SoundEvent::Pull:
        return "pull";
    }
    return {};
}

std::optional<SoundEvent> soundEventFromKey(std::string_view key)
{
    for (SoundEvent e : AllSoundEvents) {
        if (soundEventKey(e) == key)
            return e;
    }
    return std::nullopt;
}

std::optional<Color> parseColor(std::string_view t)
{
    if ((t.size() != 7 && t.size() != 9) || t[0] != '#')
        return std::nullopt;
    auto hex = [](char ch) -> int {
        if (ch >= '0' && ch <= '9')
            return ch - '0';
        if (ch >= 'a' && ch <= 'f')
            return ch - 'a' + 10;
        if (ch >= 'A' && ch <= 'F')
            return ch - 'A' + 10;
        return -1;
    };
    std::uint8_t v[4] = {0, 0, 0, 255};
    for (size_t i = 0; i < (t.size() - 1) / 2; ++i) {
        const int hi = hex(t[1 + 2 * i]);
        const int lo = hex(t[2 + 2 * i]);
        if (hi < 0 || lo < 0)
            return std::nullopt;
        v[i] = std::uint8_t(hi * 16 + lo);
    }
    return Color{v[0], v[1], v[2], v[3]};
}

std::string formatColor(const Color &c)
{
    static const char *digits = "0123456789abcdef";
    std::string s = "#";
    for (std::uint8_t v : {c.r, c.g, c.b, c.a}) {
        s += digits[v >> 4];
        s += digits[v & 15];
    }
    return s;
}

bool isSimpleOutline(std::string_view p)
{
    if (p.empty() || p.size() > 512)
        return false;
    // Each command letter takes a fixed count of numbers (Z none), repeated.
    int expect = -1; // numbers per group for the current command
    int numbers = 0;
    bool started = false;
    size_t i = 0;
    auto finish = [&]() { return expect <= 0 ? numbers == 0 : numbers > 0 && numbers % expect == 0; };
    while (i < p.size()) {
        const char ch = p[i];
        if (ch == ' ' || ch == ',' || ch == '\n' || ch == '\t') {
            ++i;
            continue;
        }
        if (std::isalpha(static_cast<unsigned char>(ch))) {
            if (started && !finish())
                return false;
            switch (ch) {
            case 'M':
            case 'L':
                expect = 2;
                break;
            case 'C':
                expect = 6;
                break;
            case 'Q':
                expect = 4;
                break;
            case 'Z':
                expect = 0;
                break;
            default:
                return false;
            }
            if (!started && ch != 'M')
                return false;
            started = true;
            numbers = 0;
            ++i;
            continue;
        }
        // A number: optional sign, digits, optional fraction.
        size_t j = i;
        if (p[j] == '-' || p[j] == '+')
            ++j;
        const size_t digits = j;
        while (j < p.size() && (std::isdigit(static_cast<unsigned char>(p[j])) || p[j] == '.'))
            ++j;
        if (j == digits || !started || expect == 0)
            return false;
        ++numbers;
        i = j;
    }
    return started && finish();
}

bool isThemeId(std::string_view id)
{
    return !id.empty() && std::all_of(id.begin(), id.end(), [](char ch) { return (ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') || ch == '.' || ch == '-'; })
        && id.find('.') != std::string_view::npos && id.front() != '.' && id.back() != '.';
}

bool isSafeThemePath(std::string_view p)
{
    if (p.empty() || p.front() == '/' || p.find('\\') != std::string_view::npos || p.find(':') != std::string_view::npos)
        return false;
    // No "..", no "." and no empty segments.
    size_t start = 0;
    while (start <= p.size()) {
        const size_t end = std::min(p.find('/', start), p.size());
        const std::string_view seg = p.substr(start, end - start);
        if (seg.empty() || seg == "." || seg == "..")
            return false;
        start = end + 1;
    }
    return true;
}

/// A name of something installed (a color scheme, an icon theme), safe as a
/// file name; or empty.
static bool isPlainName(const std::string &name)
{
    return name.size() <= 64 && (name.empty() || name.front() != '.') && std::all_of(name.begin(), name.end(), [](char c) {
        return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.';
    });
}

/// The theme in a document whose format and version are already checked.
static Theme parseBody(Reader &r, const QJsonObject &root)
{
    r.scanForBehavior(root, "");
    r.checkKeys(root, "", {"format", "version", "id", "name", "author", "themeVersion", "license", "description", "shape", "colors", "texture", "animation", "sounds"},
                {"overview", "appearance", "icons", "fonts"});

    Theme t;
    t.formatVersion = r.version;
    t.id = r.text(root, "id", "", true);
    if (!t.id.empty()) {
        if (!isThemeId(t.id))
            r.error("id", "must be reverse-DNS in lower case, such as \"org.example.mytheme\"");
    }
    t.name = r.text(root, "name", "", true);
    // Version 3: only id and name are required.
    t.author = r.text(root, "author", "", r.version < 3);
    t.version = r.text(root, "themeVersion", "", r.version < 3);
    t.license = r.text(root, "license", "", r.version < 3);
    t.description = r.text(root, "description", "", false);

    // Shape.
    {
        const QJsonObject o = r.object(root, "shape", "");
        r.checkKeys(o, "shape", {"disc", "hub", "sliceGap", "cornerRadius", "edgeWidth", "ticks", "aimHandWidth"},
                    {"discOuter", "sliceInset", "dimmedOpacity", "aimedScale", "handArc", "labels", "shadow", "clockShadow", "flashBand", "outline", "minIconSize", "previewIconSize"});
        const std::string at = "shape.";
        t.shape.disc = r.choice<DiscShape>(o, "disc", at,
                                           {{"glass-disc", DiscShape::GlassDisc},
                                            {"petals", DiscShape::Petals},
                                            {"orbit", DiscShape::Orbit},
                                            {"facets", DiscShape::Facets},
                                            {"dial", DiscShape::Dial},
                                            {"outline", DiscShape::Outline}},
                                           std::nullopt);
        t.shape.hub = r.choice<HubShape>(o, "hub", at, {{"disc", HubShape::Disc}, {"ring", HubShape::Ring}}, HubShape::Disc);
        t.shape.sliceGap = r.number(o, "sliceGap", at, 0, 20, 0.0);
        t.shape.cornerRadius = r.number(o, "cornerRadius", at, 0, 40, 0.0);
        t.shape.edgeWidth = r.number(o, "edgeWidth", at, 0, 8, 1.0);
        t.shape.aimHandWidth = r.number(o, "aimHandWidth", at, 0, 8, 0.0);
        if (o.contains(QLatin1String("ticks"))) {
            const QJsonObject k = r.object(o, "ticks", at);
            r.checkKeys(k, "shape.ticks", {"count", "majorEvery", "length", "width"}, {"band", "boundary"});
            const std::string kt = "shape.ticks.";
            t.shape.ticks.count = int(std::lround(r.number(k, "count", kt, 0, 120, std::nullopt)));
            t.shape.ticks.majorEvery = int(std::lround(r.number(k, "majorEvery", kt, 0, 60, 0.0)));
            t.shape.ticks.length = r.number(k, "length", kt, 0, 0.5, 0.1);
            t.shape.ticks.width = r.number(k, "width", kt, 0, 8, 1.0);
            if (r.version >= 2 && k.contains(QLatin1String("band")))
                t.shape.ticks.band = r.rimBand(k, "band", kt, false);
            if (r.version >= 2 && k.contains(QLatin1String("boundary")))
                t.shape.ticks.boundary = r.rimBand(k, "boundary", kt, true);
        }
        if (r.version >= 2) {
            t.shape.discOuter = r.number(o, "discOuter", at, 1, 1.5, 1.0);
            t.shape.sliceInset = r.number(o, "sliceInset", at, 0, 20, 0.0);
            t.shape.dimmedOpacity = r.number(o, "dimmedOpacity", at, 0.1, 1, 0.35);
            t.shape.aimedScale = r.number(o, "aimedScale", at, 1, 1.5, 1.0);
            t.shape.minIconSize = r.number(o, "minIconSize", at, 0, 48, 16.0);
            t.shape.previewIconSize = r.number(o, "previewIconSize", at, 16, 96, 28.0);
            if (o.contains(QLatin1String("handArc"))) {
                const QJsonObject h = r.object(o, "handArc", at);
                r.checkKeys(h, "shape.handArc", {"depth", "spanFraction", "maxHalfSpan", "notchFrom", "notchTo", "notchWidth"});
                const std::string ht = "shape.handArc.";
                HandArc a;
                a.depth = r.number(h, "depth", ht, 0, 20, std::nullopt);
                a.spanFraction = r.number(h, "spanFraction", ht, 0, 0.5, std::nullopt);
                a.maxHalfSpan = r.number(h, "maxHalfSpan", ht, 0, 90, std::nullopt);
                a.notchFrom = r.number(h, "notchFrom", ht, -20, 40, 0.0);
                a.notchTo = r.number(h, "notchTo", ht, -20, 40, 0.0);
                a.notchWidth = r.number(h, "notchWidth", ht, 0, 30, 0.0);
                t.shape.handArc = a;
            }
            if (o.contains(QLatin1String("labels"))) {
                const QJsonObject l = r.object(o, "labels", at);
                r.checkKeys(l, "shape.labels", {"size", "icon", "aimedIcon", "aimedName"});
                const std::string lt = "shape.labels.";
                Labels a;
                a.size = r.number(l, "size", lt, 6, 40, std::nullopt);
                a.icon = r.number(l, "icon", lt, 0.5, 5, std::nullopt);
                a.aimedIcon = r.number(l, "aimedIcon", lt, 0.5, 5, a.icon);
                a.aimedName = r.number(l, "aimedName", lt, 0, 3, 0.0);
                t.shape.labels = a;
            }
            if (o.contains(QLatin1String("shadow"))) {
                const QJsonObject d = r.object(o, "shadow", at);
                r.checkKeys(d, "shape.shadow", {"size", "blur", "offsetY"});
                const std::string dt = "shape.shadow.";
                Shadow a;
                a.size = r.number(d, "size", dt, 0.5, 1.5, std::nullopt);
                a.blur = r.number(d, "blur", dt, 0, 0.5, 0.0);
                a.offsetY = r.number(d, "offsetY", dt, -0.5, 0.5, 0.0);
                t.shape.shadow = a;
            }
            if (o.contains(QLatin1String("clockShadow"))) {
                const QJsonObject d = r.object(o, "clockShadow", at);
                r.checkKeys(d, "shape.clockShadow", {"blur", "offsetY"});
                const std::string dt = "shape.clockShadow.";
                ClockShadow a;
                a.blur = r.number(d, "blur", dt, 0, 1, 0.0);
                a.offsetY = r.number(d, "offsetY", dt, -0.5, 0.5, 0.0);
                t.shape.clockShadow = a;
            }
            if (o.contains(QLatin1String("flashBand")))
                t.shape.flashBand = r.rimBand(o, "flashBand", at, false);
            if (o.contains(QLatin1String("outline"))) {
                const QJsonObject l = r.object(o, "outline", at);
                r.checkKeys(l, "shape.outline", {"path", "center", "specimen"});
                const std::string lt = "shape.outline.";
                Outline a;
                a.path = r.text(l, "path", lt, true);
                if (!a.path.empty() && !isSimpleOutline(a.path))
                    r.error("shape.outline.path", "must use only absolute M, L, C, Q and Z commands with numbers, at most 512 characters");
                a.center = r.number(l, "center", lt, 0, 1000, std::nullopt);
                a.specimen = r.number(l, "specimen", lt, 1, 1000, std::nullopt);
                t.shape.outline = a;
            }
        }
    }

    // Colors: every token is required, so a theme reads the same everywhere.
    {
        const QJsonObject o = r.object(root, "colors", "");
        r.checkKeys(o, "colors", {"surface", "surfaceEdge", "label", "labelMuted", "accent", "accentLabel", "hub", "hubLabel", "tick", "link"},
                    {"fill", "fillEdge", "hubEdge", "tickMinor", "flash", "danger", "dangerLabel", "shadow", "fills", "raised", "accentFill",
                     "attention", "callAnswer", "callDecline", "callLabel", "peekDisc", "peekRim", "peekGlyph"});
        const std::string at = "colors.";
        t.colors.surface = r.color(o, "surface", at);
        t.colors.surfaceEdge = r.color(o, "surfaceEdge", at);
        t.colors.label = r.color(o, "label", at);
        t.colors.labelMuted = r.color(o, "labelMuted", at);
        t.colors.accent = r.color(o, "accent", at);
        t.colors.accentLabel = r.color(o, "accentLabel", at);
        t.colors.hub = r.color(o, "hub", at);
        t.colors.hubLabel = r.color(o, "hubLabel", at);
        t.colors.tick = r.color(o, "tick", at);
        t.colors.link = r.color(o, "link", at);
        t.colors.fill = r.optionalColor(o, "fill", at);
        t.colors.fillEdge = r.optionalColor(o, "fillEdge", at);
        t.colors.hubEdge = r.optionalColor(o, "hubEdge", at);
        t.colors.tickMinor = r.optionalColor(o, "tickMinor", at);
        t.colors.flash = r.optionalColor(o, "flash", at);
        t.colors.danger = r.optionalColor(o, "danger", at);
        t.colors.dangerLabel = r.optionalColor(o, "dangerLabel", at);
        t.colors.raised = r.optionalColor(o, "raised", at);
        t.colors.shadow = r.optionalColor(o, "shadow", at);
        t.colors.accentFill = r.optionalColor(o, "accentFill", at);
        t.colors.attention = r.optionalColor(o, "attention", at);
        t.colors.callAnswer = r.optionalColor(o, "callAnswer", at);
        t.colors.callDecline = r.optionalColor(o, "callDecline", at);
        t.colors.callLabel = r.optionalColor(o, "callLabel", at);
        t.colors.peekDisc = r.optionalColor(o, "peekDisc", at);
        t.colors.peekRim = r.optionalColor(o, "peekRim", at);
        t.colors.peekGlyph = r.optionalColor(o, "peekGlyph", at);
        if (r.version >= 2 && o.contains(QLatin1String("fills"))) {
            const QJsonValue v = o.value(QLatin1String("fills"));
            const QJsonArray a = v.toArray();
            if (!v.isArray() || a.isEmpty() || a.size() > 32)
                r.error("colors.fills", "must be a list of 1 to 32 colors");
            for (qsizetype i = 0; i < a.size(); ++i) {
                const auto c = a.at(i).isString() ? parseColor(str(a.at(i).toString())) : std::nullopt;
                if (!c)
                    r.error("colors.fills[" + std::to_string(i) + "]", "must be a color, \"#rrggbb\" or \"#rrggbbaa\"");
                else
                    t.colors.fills.push_back(*c);
            }
        }
    }

    // The window overview's look (optional, version 2 on).
    if (r.version >= 2 && root.contains(QLatin1String("overview"))) {
        const QJsonObject o = r.object(root, "overview", "");
        r.checkKeys(o, "overview", {"dim", "card", "cardBar", "cardBorder", "glow", "chip", "badges", "handBadge", "cardRadius", "glowRadius", "dropFrameRadius"});
        const std::string at = "overview.";
        Overview v;
        v.dim = r.optionalColor(o, "dim", at);
        v.card = r.optionalColor(o, "card", at);
        v.cardBar = r.optionalColor(o, "cardBar", at);
        v.cardBorder = r.optionalColor(o, "cardBorder", at);
        v.glow = r.optionalColor(o, "glow", at);
        v.chip = r.optionalColor(o, "chip", at);
        v.handBadge = r.optionalColor(o, "handBadge", at);
        if (o.contains(QLatin1String("badges"))) {
            const QJsonValue list = o.value(QLatin1String("badges"));
            const QJsonArray a = list.toArray();
            if (!list.isArray() || a.isEmpty() || a.size() > 32)
                r.error("overview.badges", "must be a list of 1 to 32 colors");
            for (qsizetype i = 0; i < a.size(); ++i) {
                const auto color = a.at(i).isString() ? parseColor(str(a.at(i).toString())) : std::nullopt;
                if (!color)
                    r.error("overview.badges[" + std::to_string(i) + "]", "must be a color, \"#rrggbb\" or \"#rrggbbaa\"");
                else
                    v.badges.push_back(*color);
            }
        }
        v.cardRadius = r.number(o, "cardRadius", at, 0, 64, v.cardRadius);
        v.glowRadius = r.number(o, "glowRadius", at, 0, 64, v.glowRadius);
        v.dropFrameRadius = r.number(o, "dropFrameRadius", at, 0, 64, v.dropFrameRadius);
        t.overview = std::move(v);
    }

    // The appearance it asks of applications (optional, version 2 on).
    if (r.version >= 2 && root.contains(QLatin1String("appearance"))) {
        const QJsonObject o = r.object(root, "appearance", "");
        r.checkKeys(o, "appearance", {"mode", "colorScheme"});
        Appearance a;
        a.mode = r.choice<AppMode>(o, "mode", "appearance.", {{"dark", AppMode::Dark}, {"light", AppMode::Light}}, std::nullopt);
        a.colorScheme = r.text(o, "colorScheme", "appearance.", false);
        if (!isPlainName(a.colorScheme))
            r.error("appearance.colorScheme", "must be a color scheme's name: letters, digits, '-', '_' and '.', at most 64");
        else
            t.appearance = a;
    }

    // The icon sets it brings (optional, version 2 on).
    if (r.version >= 2 && root.contains(QLatin1String("icons"))) {
        const QJsonObject o = r.object(root, "icons", "");
        r.checkKeys(o, "icons", {"apps"});
        Icons i;
        i.apps = r.text(o, "apps", "icons.", false);
        if (!isPlainName(i.apps))
            r.error("icons.apps", "must be an icon theme's name: letters, digits, '-', '_' and '.', at most 64");
        else
            t.icons = i;
    }

    // The faces of its own text (optional, version 2 on).
    if (r.version >= 2 && root.contains(QLatin1String("fonts"))) {
        const QJsonObject o = r.object(root, "fonts", "");
        r.checkKeys(o, "fonts", {}, {"display", "hub", "label", "detail"});
        Fonts f;
        bool ok = true;
        const auto face = [&](const char *role, std::optional<FontFace> &out) {
            if (!o.contains(QLatin1String(role)))
                return;
            const std::string at = std::string("fonts.") + role;
            const QJsonObject j = r.object(o, role, "fonts.");
            r.checkKeys(j, at, {"family"}, {"style", "weight"});
            FontFace v;
            v.family = r.text(j, "family", at + ".", true);
            v.style = r.text(j, "style", at + ".", false);
            v.weight = int(std::lround(r.number(j, "weight", at + ".", 100, 900, 400.0)));
            if (v.family.empty() || v.family.size() > 64 || v.style.size() > 64) {
                r.error(at, "family must be given, and family and style at most 64 characters");
                ok = false;
                return;
            }
            out = v;
        };
        face("display", f.display);
        face("hub", f.hub);
        face("label", f.label);
        face("detail", f.detail);
        if (ok)
            t.fonts = f;
    }

    // Texture.
    {
        const QJsonObject o = r.object(root, "texture", "");
        r.checkKeys(o, "texture", {"material", "opacity", "sheen", "grain", "backgroundBlur", "image"}, {"backdropBlur"});
        const std::string at = "texture.";
        t.texture.material = r.choice<Material>(
            o, "material", at, {{"glass", Material::Glass}, {"matte", Material::Matte}, {"flat", Material::Flat}, {"metal", Material::Metal}}, std::nullopt);
        t.texture.opacity = r.number(o, "opacity", at, 0, 1, 1.0);
        t.texture.sheen = r.number(o, "sheen", at, 0, 1, 0.0);
        t.texture.grain = r.number(o, "grain", at, 0, 1, 0.0);
        t.texture.backgroundBlur = r.number(o, "backgroundBlur", at, 0, 1, 0.0);
        t.texture.backdropBlur = r.optionalNumber(o, "backdropBlur", at, 0, 64);
        t.texture.image = r.file(o, "image", at, false, {".png", ".jpg", ".jpeg", ".webp", ".svg"});
        if (t.texture.grain > 0 && t.texture.image.empty())
            r.error("texture.grain", "needs texture.image");
    }

    // Animation: every effect is timed explicitly.
    {
        const QJsonObject o = r.object(root, "animation", "");
        r.checkKeys(o, "animation", {"openStyle", "open", "close", "aimFill", "aimDrain", "rimFlash", "hubLabel", "submenu", "zoom", "aimHand"},
                    {"selectFlash", "flip", "aimHandSwing", "aimHandFade", "submenuLink", "childRing", "submenuFold", "submenuRegrow", "controlSlicesOut",
                     "controlIn", "controlBackOrbit", "controlGather", "controlHold", "controlBecome", "controlReturn"});
        const std::string at = "animation.";
        t.animation.openStyle = r.choice<OpenStyle>(o, "openStyle", at,
                                                    {{"bloom", OpenStyle::Bloom},
                                                     {"unfold", OpenStyle::Unfold},
                                                     {"travel", OpenStyle::Travel},
                                                     {"swing", OpenStyle::Swing},
                                                     {"sweep", OpenStyle::Sweep},
                                                     {"draw", OpenStyle::Draw}},
                                                    std::nullopt);
        t.animation.open = r.motion(o, "open", at, true);
        t.animation.close = r.motion(o, "close", at, true);
        t.animation.aimFill = r.motion(o, "aimFill", at, false);
        t.animation.aimDrain = r.motion(o, "aimDrain", at, false);
        t.animation.rimFlash = r.motion(o, "rimFlash", at, false);
        t.animation.hubLabel = r.motion(o, "hubLabel", at, false);
        t.animation.submenu = r.motion(o, "submenu", at, true);
        t.animation.zoom = r.motion(o, "zoom", at, false);
        t.animation.aimHand = r.motion(o, "aimHand", at, false);
        t.animation.selectFlash = r.optionalMotion(o, "selectFlash", at);
        t.animation.flip = r.optionalMotion(o, "flip", at);
        t.animation.aimHandSwing = r.optionalMotion(o, "aimHandSwing", at);
        t.animation.aimHandFade = r.optionalMotion(o, "aimHandFade", at);
        t.animation.submenuLink = r.optionalMotion(o, "submenuLink", at);
        t.animation.childRing = r.optionalMotion(o, "childRing", at);
        t.animation.submenuFold = r.optionalMotion(o, "submenuFold", at);
        t.animation.submenuRegrow = r.optionalMotion(o, "submenuRegrow", at);
        t.animation.controlSlicesOut = r.optionalMotion(o, "controlSlicesOut", at);
        t.animation.controlIn = r.optionalMotion(o, "controlIn", at);
        t.animation.controlBackOrbit = r.optionalMotion(o, "controlBackOrbit", at);
        t.animation.controlGather = r.optionalMotion(o, "controlGather", at);
        t.animation.controlHold = r.optionalMotion(o, "controlHold", at);
        t.animation.controlBecome = r.optionalMotion(o, "controlBecome", at);
        t.animation.controlReturn = r.optionalMotion(o, "controlReturn", at);
    }

    // Sounds: optional per event; feedback and ambiance (rule 1.18).
    {
        const QJsonObject o = r.object(root, "sounds", "");
        r.checkKeys(o, "sounds", {"feedback", "ambiance"});
        const QJsonObject fb = r.object(o, "feedback", "sounds.");
        for (auto it = fb.begin(); it != fb.end(); ++it) {
            const std::string key = str(it.key());
            const std::string where = "sounds.feedback." + key;
            auto event = soundEventFromKey(key);
            if (event == SoundEvent::FlipOff && r.version < 2)
                event.reset(); // a version 2 event
            if (!event) {
                if (!behaviorKeys().count(key))
                    r.warn(where, "unknown sound event, ignored");
                continue;
            }
            if (!it.value().isObject()) {
                r.error(where, "must be an object");
                continue;
            }
            t.sounds.feedback[*event] = r.sound(it.value().toObject(), where);
        }
        if (o.contains(QLatin1String("ambiance"))) {
            const QJsonObject a = r.object(o, "ambiance", "sounds.");
            t.sounds.ambiance = r.sound(a, "sounds.ambiance");
        }
    }

    return t;
}

namespace
{

/// "a.b[2].c" as keys: "a", "b", "c" (an index stands for its whole list).
QStringList pathKeys(const std::string &path)
{
    QStringList keys;
    for (const QString &part : QString::fromStdString(path).split(QLatin1Char('.'), Qt::SkipEmptyParts)) {
        const qsizetype bracket = part.indexOf(QLatin1Char('['));
        keys << (bracket < 0 ? part : part.left(bracket));
        if (bracket >= 0)
            break;
    }
    return keys;
}


std::optional<QJsonValue> valueAt(const QJsonObject &root, const QStringList &keys)
{
    QJsonValue v = root;
    for (const QString &k : keys) {
        if (!v.isObject() || !v.toObject().contains(k))
            return std::nullopt;
        v = v.toObject().value(k);
    }
    return v;
}

/// `root` with the value at `keys` set to `value`, or removed when there is none.
QJsonObject withValue(QJsonObject root, const QStringList &keys, const std::optional<QJsonValue> &value)
{
    if (keys.isEmpty())
        return root;
    if (keys.size() == 1) {
        if (value)
            root.insert(keys.first(), *value);
        else
            root.remove(keys.first());
        return root;
    }
    const QJsonValue child = root.value(keys.first());
    root.insert(keys.first(), withValue(child.isObject() ? child.toObject() : QJsonObject{}, keys.mid(1), value));
    return root;
}

/// `top` laid over `base`, key by key: objects merge, anything else replaces.
QJsonObject overlay(QJsonObject base, const QJsonObject &top)
{
    for (auto it = top.begin(); it != top.end(); ++it) {
        const QJsonValue below = base.value(it.key());
        if (it.value().isObject() && below.isObject())
            base.insert(it.key(), overlay(below.toObject(), it.value().toObject()));
        else
            base.insert(it.key(), it.value());
    }
    return base;
}

const QJsonObject &emberRoot()
{
    static const QJsonObject root = [] {
        const std::string_view j = generated::EmberJson;
        return QJsonDocument::fromJson(QByteArray(j.data(), qsizetype(j.size()))).object();
    }();
    return root;
}

bool isMetadata(const QString &key)
{
    static const QStringList keys{QStringLiteral("format"), QStringLiteral("version"), QStringLiteral("id"), QStringLiteral("name"),
                                  QStringLiteral("author"), QStringLiteral("themeVersion"), QStringLiteral("license"), QStringLiteral("description")};
    return keys.contains(key);
}

/// Version 3: the document laid over Ember, key by key; a malformed value is
/// replaced by Ember's (or dropped where Ember has none), with a warning.
ThemeReadResult readOverEmber(const QJsonObject &root, int version)
{
    // Behavior keys and a bad id or name still refuse the whole document.
    {
        Reader r;
        r.version = version;
        r.scanForBehavior(root, "");
        r.text(root, "id", "", true);
        r.text(root, "name", "", true);
        if (!r.result.errors.empty())
            return std::move(r.result);
    }

    // Not inherited from Ember: its metadata, its appearance (a theme says
    // itself whether it is dark or light) and its icons (Ember's app glyphs
    // are Ember's; without the key, apps keep their own icons).
    QJsonObject merged = emberRoot();
    for (const QString &k : merged.keys()) {
        if (isMetadata(k) || k == QLatin1String("appearance") || k == QLatin1String("icons"))
            merged.remove(k);
    }
    merged = overlay(merged, root);
    merged.insert(QStringLiteral("version"), version);

    std::vector<QStringList> replaced;
    std::vector<std::string> fallbacks;
    for (int round = 0; round < 64; ++round) {
        Reader r;
        r.version = version;
        Theme t = parseBody(r, merged);
        if (r.result.errors.empty()) {
            // Files the theme left out (or got wrong) are Ember's, in Ember's folder.
            auto fromTheme = [&](const QStringList &keys) {
                if (!valueAt(root, keys))
                    return false;
                return std::none_of(replaced.begin(), replaced.end(), [&](const QStringList &p) { return keys.mid(0, p.size()) == p; });
            };
            const QStringList fb{QStringLiteral("sounds"), QStringLiteral("feedback")};
            for (auto &[event, sound] : t.sounds.feedback)
                sound.fromDefault = !fromTheme(fb + QStringList{QString::fromLatin1(soundEventKey(event).data()), QStringLiteral("file")});
            if (t.sounds.ambiance)
                t.sounds.ambiance->fromDefault = !fromTheme({QStringLiteral("sounds"), QStringLiteral("ambiance"), QStringLiteral("file")});
            if (!t.texture.image.empty())
                t.texture.imageFromDefault = !fromTheme({QStringLiteral("texture"), QStringLiteral("image")});
            r.result.warnings.insert(r.result.warnings.end(), fallbacks.begin(), fallbacks.end());
            r.result.theme = std::move(t);
            return std::move(r.result);
        }
        bool progressed = false;
        std::vector<QStringList> thisRound;
        for (const std::string &e : r.result.errors) {
            const std::string where = e.substr(0, e.find(": "));
            QStringList keys = pathKeys(where);
            if (std::any_of(thisRound.begin(), thisRound.end(), [&](const QStringList &p) { return keys.mid(0, p.size()) == p; }))
                continue; // already taken from Ember with what encloses it
            // Already replaced and still wrong (a rule between keys): take the
            // enclosing object from Ember as a whole.
            while (!keys.isEmpty() && std::find(replaced.begin(), replaced.end(), keys) != replaced.end())
                keys.removeLast();
            if (keys.isEmpty() || isMetadata(keys.first())) {
                ThemeReadResult refused;
                refused.errors = r.result.errors;
                return refused;
            }
            merged = withValue(merged, keys, valueAt(emberRoot(), keys));
            replaced.push_back(keys);
            thisRound.push_back(keys);
            fallbacks.push_back(e + "; Ember's value used");
            progressed = true;
        }
        if (!progressed)
            break;
    }
    ThemeReadResult refused;
    refused.errors.push_back("document: could not be read over Ember");
    return refused;
}

} // namespace

std::string_view defaultThemeJson()
{
    return generated::EmberJson;
}

const Theme &defaultTheme()
{
    static const Theme ember = [] {
        ThemeReadResult r = readTheme(generated::EmberJson);
        return r.theme ? *r.theme : Theme{};
    }();
    return ember;
}

ThemeReadResult readTheme(std::string_view json)
{
    Reader r;
    QJsonParseError parseError{};
    const QJsonDocument doc = QJsonDocument::fromJson(QByteArray(json.data(), qsizetype(json.size())), &parseError);
    if (parseError.error != QJsonParseError::NoError) {
        r.error("document", "not valid JSON: " + str(parseError.errorString()) + " at offset " + std::to_string(parseError.offset));
        return std::move(r.result);
    }
    if (!doc.isObject()) {
        r.error("document", "must be a JSON object");
        return std::move(r.result);
    }
    const QJsonObject root = doc.object();

    // The format and its version come first: a newer document is refused whole.
    if (root.value(QLatin1String("format")).toString() != QLatin1String(ThemeFormatName.data(), qsizetype(ThemeFormatName.size()))) {
        r.error("format", "must be \"" + std::string(ThemeFormatName) + "\"");
        return std::move(r.result);
    }
    const QJsonValue version = root.value(QLatin1String("version"));
    if (!version.isDouble() || version.toDouble() != std::floor(version.toDouble()) || version.toDouble() < 1) {
        r.error("version", "must be a whole number from 1");
        return std::move(r.result);
    }
    if (version.toInt() > ThemeFormatVersion) {
        r.error("version", "format version " + std::to_string(version.toInt()) + " is newer than this reader (" + std::to_string(ThemeFormatVersion) + ")");
        return std::move(r.result);
    }

    r.version = version.toInt();
    if (r.version < 3) {
        Theme t = parseBody(r, root);
        if (r.result.errors.empty())
            r.result.theme = std::move(t);
        return std::move(r.result);
    }
    return readOverEmber(root, r.version);
}

} // namespace ticktock::themes
