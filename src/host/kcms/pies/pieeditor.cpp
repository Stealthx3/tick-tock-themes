// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "pieeditor.h"

#include <KConfigGroup>
#include <KSharedConfig>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>
#include <QUrl>

using namespace ticktock::themes;

namespace
{
QString q(const std::string &s)
{
    return QString::fromStdString(s);
}
std::optional<PieSlot> slotOf(const QString &entry)
{
    return parsePieSlot(entry.toStdString());
}
KConfigGroup layoutsGroup()
{
    KSharedConfigPtr rc = KSharedConfig::openConfig(QStringLiteral("ticktockrc"));
    rc->reparseConfiguration();
    return KConfigGroup(rc, QStringLiteral("Layouts"));
}
} // namespace

PieEditor::PieEditor(QVariantList applications, QObject *parent)
    : QObject(parent)
    , m_applications(std::move(applications))
{
}

void PieEditor::load()
{
    m_pies.clear();
    m_error.clear();
    const KConfigGroup layouts = layoutsGroup();
    const QStringList dirs =
        QStandardPaths::locateAll(QStandardPaths::GenericDataLocation, QStringLiteral("tick-tock/pies"), QStandardPaths::LocateDirectory);
    for (const QString &dir : dirs) {
        const QStringList files = QDir(dir).entryList({QStringLiteral("*.json")}, QDir::Files);
        for (const QString &name : files) {
            QFile f(dir + QLatin1Char('/') + name);
            if (!f.open(QIODevice::ReadOnly))
                continue;
            const QJsonObject d = QJsonDocument::fromJson(f.readAll()).object();
            const QString id = d.value(QLatin1String("id")).toString();
            // The first data directory wins, as for every XDG data file.
            if (d.value(QLatin1String("format")).toString() != QLatin1String("org.ticktock.pie-descriptor")
                || d.value(QLatin1String("version")).toInt() != 1 || id.isEmpty() || m_pies.count(id))
                continue;
            Pie pie;
            pie.name = d.value(QLatin1String("name")).toString(id);
            PieCatalog catalog;
            catalog.maxSlices = std::size_t(qBound(1, d.value(QLatin1String("maxSlices")).toInt(8), 32));
            for (const QJsonValue &v : d.value(QLatin1String("items")).toArray()) {
                const QJsonObject o = v.toObject();
                const QString item = o.value(QLatin1String("id")).toString();
                if (item.isEmpty())
                    continue;
                catalog.items.push_back({item.toStdString(), o.value(QLatin1String("fixed")).toBool()});
                pie.items.insert(item, {o.value(QLatin1String("label")).toString(item), o.value(QLatin1String("icon")).toString()});
                pie.order << item;
            }
            for (const QJsonValue &v : d.value(QLatin1String("accepts")).toArray()) {
                catalog.apps = catalog.apps || v.toString() == QLatin1String("app");
                catalog.folders = catalog.folders || v.toString() == QLatin1String("folder");
            }
            for (const QJsonValue &v : d.value(QLatin1String("layout")).toArray()) {
                if (const auto s = slotOf(v.toString()); s && catalog.layout.size() < catalog.maxSlices)
                    catalog.layout.push_back(*s);
            }
            if (catalog.layout.empty())
                continue;
            if (const QJsonObject fan = d.value(QLatin1String("fan")).toObject(); !fan.isEmpty())
                pie.fan = fan.toVariantMap();
            pie.layout = std::make_unique<PieLayout>(std::move(catalog));
            std::vector<std::string> entries;
            for (const QString &e : layouts.readEntry(id, QStringList()))
                entries.push_back(e.toStdString());
            pie.layout->load(entries);
            pie.saved = entriesOf(pie);
            m_pies.emplace(id, std::move(pie));
        }
    }
    if (!m_pies.count(m_current)) {
        m_current = m_pies.count(QStringLiteral("home")) ? QStringLiteral("home")
            : m_pies.empty()                             ? QString()
                                                         : m_pies.begin()->first;
    }
    Q_EMIT reloaded();
    Q_EMIT changed();
}

QStringList PieEditor::entriesOf(const Pie &pie)
{
    QStringList out;
    for (const std::string &e : pie.layout->entries())
        out << q(e);
    return out;
}

void PieEditor::save()
{
    KConfigGroup layouts = layoutsGroup();
    for (auto &[id, pie] : m_pies) {
        const QStringList now = entriesOf(pie);
        if (now == pie.saved)
            continue;
        if (now.isEmpty())
            layouts.deleteEntry(id, KConfig::Notify); // the default is never written
        else
            layouts.writeEntry(id, now, KConfig::Notify);
        pie.saved = now;
    }
    layouts.sync();
}

void PieEditor::defaults()
{
    for (auto &[id, pie] : m_pies)
        pie.layout->restoreDefault();
    Q_EMIT changed();
    Q_EMIT edited();
}

bool PieEditor::isSaveNeeded() const
{
    return std::any_of(m_pies.begin(), m_pies.end(), [](const auto &p) {
        return entriesOf(p.second) != p.second.saved;
    });
}

bool PieEditor::isDefaults() const
{
    return std::all_of(m_pies.begin(), m_pies.end(), [](const auto &p) {
        return p.second.layout->isDefault();
    });
}

const PieEditor::Pie *PieEditor::pie() const
{
    const auto it = m_pies.find(m_current);
    return it == m_pies.end() ? nullptr : &it->second;
}

PieEditor::Pie *PieEditor::pie()
{
    const auto it = m_pies.find(m_current);
    return it == m_pies.end() ? nullptr : &it->second;
}

QVariantList PieEditor::pies() const
{
    QVariantList out;
    for (const auto &[id, pie] : m_pies)
        out << QVariantMap{{QStringLiteral("id"), id}, {QStringLiteral("name"), pie.name}};
    return out;
}

QString PieEditor::current() const
{
    return m_current;
}

void PieEditor::setCurrent(const QString &id)
{
    if (id == m_current || !m_pies.count(id))
        return;
    m_current = id;
    m_error.clear();
    Q_EMIT changed();
}

std::pair<QString, QString> PieEditor::describe(const Pie &pie, const PieSlot &slot) const
{
    const QString value = q(slot.value);
    switch (slot.kind) {
    case PieSlot::Kind::Empty:
        return {};
    case PieSlot::Kind::Item:
        return pie.items.value(value, {value, QString()});
    case PieSlot::Kind::App:
        for (const QVariant &v : m_applications) {
            const QVariantMap a = v.toMap();
            if (a.value(QStringLiteral("id")).toString() == value)
                return {a.value(QStringLiteral("name")).toString(), a.value(QStringLiteral("icon")).toString()};
        }
        return {value, QStringLiteral("application-x-executable")};
    case PieSlot::Kind::Folder: {
        const QString name = QUrl(value).fileName();
        return {name.isEmpty() ? value : name, QStringLiteral("folder")};
    }
    }
    return {};
}

QVariantList PieEditor::slices() const
{
    QVariantList out;
    if (const Pie *p = pie()) {
        for (const PieSlot &s : p->layout->slots()) {
            const auto [label, icon] = describe(*p, s);
            out << QVariantMap{{QStringLiteral("entry"), q(formatPieSlot(s))},
                               {QStringLiteral("label"), label},
                               {QStringLiteral("icon"), icon},
                               {QStringLiteral("empty"), s.kind == PieSlot::Kind::Empty},
                               {QStringLiteral("fixed"), p->layout->isFixed(s)}};
        }
    }
    return out;
}

QVariantList PieEditor::choices() const
{
    QVariantList out;
    const Pie *p = pie();
    if (!p)
        return out;
    const auto &current = p->layout->slots();
    auto offer = [&](const PieSlot &s, const QString &label, const QString &icon) {
        if (std::find(current.begin(), current.end(), s) == current.end())
            out << QVariantMap{{QStringLiteral("entry"), q(formatPieSlot(s))}, {QStringLiteral("label"), label}, {QStringLiteral("icon"), icon}};
    };
    for (const QString &item : p->order) {
        const auto [label, icon] = p->items.value(item);
        offer({PieSlot::Kind::Item, item.toStdString()}, label, icon);
    }
    if (p->layout->catalog().apps) {
        for (const QVariant &v : m_applications) {
            const QVariantMap a = v.toMap();
            offer({PieSlot::Kind::App, a.value(QStringLiteral("id")).toString().toStdString()},
                  a.value(QStringLiteral("name")).toString(),
                  a.value(QStringLiteral("icon")).toString());
        }
    }
    return out;
}

QString PieEditor::menu() const
{
    const Pie *p = pie();
    if (!p)
        return {};
    QJsonArray items;
    int i = 0;
    for (const PieSlot &s : p->layout->slots()) {
        const auto [label, icon] = describe(*p, s);
        if (s.kind == PieSlot::Kind::Empty) {
            ++i;
            items << QJsonObject{{QStringLiteral("gap"), true}};
            continue;
        }
        QJsonObject o{{QStringLiteral("id"), QStringLiteral("slot-%1").arg(i++)},
                      {QStringLiteral("label"), label},
                      {QStringLiteral("action"), QJsonObject{{QStringLiteral("type"), QStringLiteral("preview")}, {QStringLiteral("args"), QJsonObject()}}}};
        if (!icon.isEmpty())
            o.insert(QStringLiteral("icon"), icon);
        items << o;
    }
    return QString::fromUtf8(QJsonDocument(QJsonObject{
                                               {QStringLiteral("format"), QStringLiteral("org.ticktock.menu")},
                                               {QStringLiteral("version"), 2},
                                               {QStringLiteral("menu"),
                                                QJsonObject{{QStringLiteral("id"), m_current}, {QStringLiteral("label"), p->name}, {QStringLiteral("items"), items}}}})
                                 .toJson(QJsonDocument::Compact));
}

bool PieEditor::canAppend() const
{
    const Pie *p = pie();
    return p && p->layout->slots().size() < p->layout->catalog().maxSlices;
}
bool PieEditor::canUndo() const
{
    const Pie *p = pie();
    return p && p->layout->canUndo();
}
bool PieEditor::isCurrentDefault() const
{
    const Pie *p = pie();
    return !p || p->layout->isDefault();
}
bool PieEditor::acceptsFolders() const
{
    const Pie *p = pie();
    return p && p->layout->catalog().folders;
}
QString PieEditor::error() const
{
    return m_error;
}

QVariantMap PieEditor::fan() const
{
    const Pie *p = pie();
    return p ? p->fan : QVariantMap();
}

void PieEditor::addFolder(int at, const QUrl &folder, bool replacing)
{
    const QString entry = QLatin1String("folder:") + QString::fromUtf8(folder.toEncoded());
    if (replacing)
        replace(at, entry);
    else
        add(at, entry);
}

void PieEditor::after(bool done)
{
    const Pie *p = pie();
    m_error = done || !p ? QString() : q(p->layout->error());
    Q_EMIT changed();
    if (done)
        Q_EMIT edited();
}

void PieEditor::move(int from, int to)
{
    if (Pie *p = pie(); p && from >= 0 && to >= 0)
        after(p->layout->move(std::size_t(from), std::size_t(to)));
}
void PieEditor::replace(int at, const QString &entry)
{
    if (Pie *p = pie(); p && at >= 0) {
        if (const auto s = slotOf(entry))
            after(p->layout->replace(std::size_t(at), *s));
    }
}
void PieEditor::remove(int at)
{
    if (Pie *p = pie(); p && at >= 0)
        after(p->layout->remove(std::size_t(at)));
}
void PieEditor::add(int at, const QString &entry)
{
    if (Pie *p = pie(); p && at >= 0) {
        if (const auto s = slotOf(entry))
            after(p->layout->add(std::size_t(at), *s));
    }
}
void PieEditor::restoreDefault()
{
    if (Pie *p = pie()) {
        p->layout->restoreDefault();
        after(true);
    }
}
void PieEditor::undo()
{
    if (Pie *p = pie())
        after(p->layout->undo());
}

#include "moc_pieeditor.cpp"
