// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "settingbinding.h"
#include "rcfilewatch.h"

#include <QFile>
#include <QFileInfo>
#include <QPointer>
#include <QStandardPaths>
#include <QXmlStreamReader>
#include <cmath>

#if TICKTOCK_THEMES_HAVE_KDE
#include <KConfigGroup>
#include <KConfigWatcher>
#include <KSharedConfig>
#endif

namespace
{
struct Choice {
    QString name, label;
};

/// One entry of a KConfigXT schema, as the settings need it.
struct Entry {
    bool found = false;
    QString file; ///< kcfgfile name, e.g. "ticktockrc"
    QStringList groups; ///< outermost first (parentGroupName, then name)
    QString type, label;
    QString defaultText;
    bool hasMin = false, hasMax = false;
    double min = 0, max = 0;
    QList<Choice> choices;
};

QString locateSchema(const QString &schema)
{
    if (schema.isEmpty())
        return {};
    if (QFileInfo(schema).isAbsolute())
        return QFileInfo::exists(schema) ? schema : QString();
    if (schema.contains(QLatin1Char('/')))
        return {}; // a name in the kcfg folder, never a relative path
    return QStandardPaths::locate(QStandardPaths::GenericDataLocation, QLatin1String("config.kcfg/") + schema);
}

Entry readSchema(const QString &path, const QString &group, const QString &key)
{
    Entry e;
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly))
        return e;
    QXmlStreamReader xml(&f);
    QStringList groupPath;
    bool inEntry = false, mine = false, inChoices = false;
    Choice choice;
    QString text;
    auto entryKey = [](const QXmlStreamAttributes &a) {
        const QString k = a.value(QLatin1String("key")).toString();
        return k.isEmpty() ? a.value(QLatin1String("name")).toString() : k;
    };
    while (!xml.atEnd()) {
        xml.readNext();
        if (xml.isStartElement()) {
            const auto name = xml.name();
            const QXmlStreamAttributes a = xml.attributes();
            if (name == QLatin1String("kcfgfile")) {
                e.file = a.value(QLatin1String("name")).toString();
            } else if (name == QLatin1String("group")) {
                groupPath.clear();
                const QString parent = a.value(QLatin1String("parentGroupName")).toString();
                if (!parent.isEmpty())
                    groupPath = parent.split(QLatin1Char('/'));
                groupPath << a.value(QLatin1String("name")).toString();
            } else if (name == QLatin1String("entry")) {
                inEntry = true;
                mine = groupPath.join(QLatin1String("][")) == group && entryKey(a) == key;
                if (mine) {
                    e.found = true;
                    e.groups = groupPath;
                    e.type = a.value(QLatin1String("type")).toString();
                }
            } else if (inEntry && mine && name == QLatin1String("choices")) {
                inChoices = true;
            } else if (inChoices && name == QLatin1String("choice")) {
                choice = {a.value(QLatin1String("name")).toString(), {}};
            }
            text.clear();
        } else if (xml.isCharacters()) {
            text += xml.text();
        } else if (xml.isEndElement()) {
            const auto name = xml.name();
            if (name == QLatin1String("entry")) {
                inEntry = false;
                if (mine)
                    break;
            } else if (inEntry && mine) {
                if (name == QLatin1String("label") && !inChoices)
                    e.label = text.trimmed();
                else if (name == QLatin1String("label") && inChoices)
                    choice.label = text.trimmed();
                else if (name == QLatin1String("default"))
                    e.defaultText = text.trimmed();
                else if (name == QLatin1String("min")) {
                    e.hasMin = true;
                    e.min = text.trimmed().toDouble();
                } else if (name == QLatin1String("max")) {
                    e.hasMax = true;
                    e.max = text.trimmed().toDouble();
                } else if (name == QLatin1String("choice")) {
                    e.choices << choice;
                } else if (name == QLatin1String("choices")) {
                    inChoices = false;
                }
            }
            text.clear();
        }
    }
    if (e.file.isEmpty())
        e.found = false;
    return e;
}

bool isNumber(const QString &type)
{
    return type == QLatin1String("Double") || type == QLatin1String("Int") || type == QLatin1String("UInt") || type == QLatin1String("LongLong")
        || type == QLatin1String("ULongLong");
}
} // namespace

struct SettingBinding::Private {
    QString id, schema, group, key;
    Entry entry;
    QString schemaPath;
    QVariant current; ///< what the file says, or the schema's default
#if TICKTOCK_THEMES_HAVE_KDE
    KSharedConfigPtr config;
    KConfigWatcher::Ptr watcher;
    QPointer<ticktock::themes::RcFileWatch> file;
#endif
    bool usable() const
    {
        return entry.found && (entry.type == QLatin1String("Bool") || entry.type == QLatin1String("Enum") || isNumber(entry.type));
    }
    int choiceIndex(const QString &text) const
    {
        for (int i = 0; i < entry.choices.size(); ++i) {
            if (entry.choices.at(i).name.compare(text, Qt::CaseInsensitive) == 0)
                return i;
        }
        bool ok = false;
        const int n = text.toInt(&ok);
        return ok && n >= 0 && n < entry.choices.size() ? n : -1;
    }
};

SettingBinding::SettingBinding(QObject *parent)
    : QObject(parent)
    , d(std::make_unique<Private>())
{
}

SettingBinding::~SettingBinding() = default;

void SettingBinding::load()
{
    d->schemaPath = locateSchema(d->schema);
    d->entry = d->schemaPath.isEmpty() || d->group.isEmpty() || d->key.isEmpty() ? Entry() : readSchema(d->schemaPath, d->group, d->key);
    d->current = QVariant();
#if TICKTOCK_THEMES_HAVE_KDE
    if (d->entry.found) {
        if (!d->config || d->config->name() != d->entry.file) {
            d->config = KSharedConfig::openConfig(d->entry.file);
            d->watcher = KConfigWatcher::create(d->config);
            connect(d->watcher.data(), &KConfigWatcher::configChanged, this, [this](const KConfigGroup &g) {
                if (g.name() == d->entry.groups.constLast())
                    reload();
            });
            // The file too: a page left open must not keep showing a value
            // whose ConfigChanged was lost (kwriteconfig6 --notify exits
            // before it goes out) or never sent (RcFileWatch).
            delete d->file;
            d->file = new ticktock::themes::RcFileWatch(d->entry.file, this);
            connect(d->file, &ticktock::themes::RcFileWatch::changed, this, &SettingBinding::reload);
        }
        d->config->reparseConfiguration();
        KConfigGroup g(d->config, d->entry.groups.constFirst());
        for (qsizetype i = 1; i < d->entry.groups.size(); ++i)
            g = g.group(d->entry.groups.at(i));
        d->current = g.readEntry(d->key, d->entry.defaultText);
    }
#endif
    Q_EMIT changed();
}

void SettingBinding::reload()
{
    load();
}

void SettingBinding::write(const QVariant &v)
{
#if TICKTOCK_THEMES_HAVE_KDE
    if (!available())
        return;
    KConfigGroup g(d->config, d->entry.groups.constFirst());
    for (qsizetype i = 1; i < d->entry.groups.size(); ++i)
        g = g.group(d->entry.groups.at(i));
    g.writeEntry(d->key, v, KConfig::Notify);
    d->config->sync();
    d->current = v.toString();
    Q_EMIT changed();
#else
    Q_UNUSED(v);
#endif
}

QString SettingBinding::bindingId() const
{
    return d->id;
}
void SettingBinding::setBindingId(const QString &id)
{
    if (id == d->id)
        return;
    d->id = id;
    Q_EMIT changed();
}
QString SettingBinding::schema() const
{
    return d->schema;
}
void SettingBinding::setSchema(const QString &schema)
{
    if (schema == d->schema)
        return;
    d->schema = schema;
    load();
}
QString SettingBinding::group() const
{
    return d->group;
}
void SettingBinding::setGroup(const QString &group)
{
    if (group == d->group)
        return;
    d->group = group;
    load();
}
QString SettingBinding::key() const
{
    return d->key;
}
void SettingBinding::setKey(const QString &key)
{
    if (key == d->key)
        return;
    d->key = key;
    load();
}

bool SettingBinding::available() const
{
#if TICKTOCK_THEMES_HAVE_KDE
    return d->usable() && d->config;
#else
    return false;
#endif
}

QString SettingBinding::type() const
{
    return d->entry.type;
}

double SettingBinding::minimum() const
{
    if (d->entry.type == QLatin1String("Bool") || d->entry.type == QLatin1String("Enum"))
        return 0;
    return d->entry.hasMin ? d->entry.min : 0;
}

double SettingBinding::maximum() const
{
    if (d->entry.type == QLatin1String("Bool"))
        return 1;
    if (d->entry.type == QLatin1String("Enum"))
        return std::max<qsizetype>(0, d->entry.choices.size() - 1);
    return d->entry.hasMax ? d->entry.max : 100;
}

double SettingBinding::step() const
{
    if (d->entry.type == QLatin1String("Double"))
        return (maximum() - minimum()) / 20; // PLACEHOLDER: 20 steps over the range
    return 1;
}

double SettingBinding::page() const
{
    if (d->entry.type == QLatin1String("Double"))
        return (maximum() - minimum()) / 5; // PLACEHOLDER
    return std::max(1.0, std::round((maximum() - minimum()) / 10));
}

QString SettingBinding::unit() const
{
    // A level from 0 to 1 reads as a share of its range.
    return d->entry.type == QLatin1String("Double") && minimum() == 0 && maximum() == 1 ? QStringLiteral("%") : QString();
}

QString SettingBinding::label() const
{
    return d->entry.label;
}

QString SettingBinding::kind() const
{
    return QStringLiteral("value");
}

bool SettingBinding::hasToggle() const
{
    return false;
}

double SettingBinding::value() const
{
    const QString text = d->current.toString();
    if (d->entry.type == QLatin1String("Bool"))
        return text.compare(QLatin1String("true"), Qt::CaseInsensitive) == 0 || text == QLatin1String("1") ? 1 : 0;
    if (d->entry.type == QLatin1String("Enum"))
        return std::max(0, d->choiceIndex(text));
    return text.toDouble();
}

bool SettingBinding::toggled() const
{
    return value() >= maximum() && maximum() > minimum();
}

QVariantList SettingBinding::detents() const
{
    QVariantList stops;
    if (d->entry.type == QLatin1String("Enum")) {
        for (int i = 0; i < d->entry.choices.size(); ++i)
            stops << i;
    }
    return stops;
}

QStringList SettingBinding::choices() const
{
    QStringList names;
    for (const auto &c : d->entry.choices)
        names << c.name;
    return names;
}

QStringList SettingBinding::choiceLabels() const
{
    QStringList labels;
    for (const auto &c : d->entry.choices)
        labels << (c.label.isEmpty() ? c.name : c.label);
    return labels;
}

QString SettingBinding::currentChoice() const
{
    if (d->entry.type != QLatin1String("Enum") || d->entry.choices.isEmpty())
        return {};
    return d->entry.choices.at(int(value())).name;
}

void SettingBinding::request(double v)
{
    if (!available())
        return;
    v = std::clamp(v, minimum(), maximum());
    if (d->entry.type == QLatin1String("Bool"))
        write(v >= 0.5);
    else if (d->entry.type == QLatin1String("Enum"))
        write(d->entry.choices.at(int(std::lround(v))).name);
    else if (d->entry.type == QLatin1String("Double"))
        write(v);
    else
        write(qlonglong(std::llround(v)));
}

void SettingBinding::requestSwitch(bool on)
{
    request(on ? maximum() : minimum());
}

void SettingBinding::requestChoice(const QString &name)
{
    const int i = d->choiceIndex(name);
    if (d->entry.type == QLatin1String("Enum") && i >= 0)
        request(i);
}

#include "moc_settingbinding.cpp"
