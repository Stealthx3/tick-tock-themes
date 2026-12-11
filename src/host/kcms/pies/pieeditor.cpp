// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "pieeditor.h"

#include <KLocalizedString>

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
/// [Layouts] key suffixes, by form (docs/pie-layouts.md).
constexpr const char *suffixes[] = {"", "@fan", "@corner"};
KConfigGroup iconsGroup(const QString &pie)
{
    return KSharedConfig::openConfig(QStringLiteral("ticktockrc"))->group(QStringLiteral("Icons")).group(pie);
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
            auto defaultOf = [&](const char *field) {
                std::vector<PieSlot> out;
                for (const QJsonValue &v : d.value(QLatin1String(field)).toArray()) {
                    if (const auto s = slotOf(v.toString()); s && out.size() < catalog.maxSlices)
                        out.push_back(*s);
                }
                return out;
            };
            catalog.layout = defaultOf("layout");
            const std::array<std::vector<PieSlot>, 3> shipped{catalog.layout, defaultOf("layoutFan"), defaultOf("layoutCorner")};
            if (catalog.layout.empty())
                continue;
            if (const QJsonObject fan = d.value(QLatin1String("fan")).toObject(); !fan.isEmpty())
                pie.fan = fan.toVariantMap();
            for (int f = 0; f < 3; ++f) {
                PieCatalog own = catalog;
                if (!shipped[f].empty())
                    own.layout = shipped[f];
                pie.ownDefault[f] = !shipped[f].empty();
                pie.layouts[f] = std::make_unique<PieLayout>(std::move(own));
            }
            // In order: a form may take its default from the one before.
            for (int f = 0; f < 3; ++f) {
                follow(pie);
                std::vector<std::string> entries;
                for (const QString &e : layouts.readEntry(id + QLatin1String(suffixes[f]), QStringList()))
                    entries.push_back(e.toStdString());
                pie.layouts[f]->load(entries);
                pie.saved[f] = entriesOf(*pie.layouts[f]);
            }
            follow(pie);
            pie.icons = iconsGroup(id).entryMap();
            pie.savedIcons = pie.icons;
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

void PieEditor::follow(Pie &pie)
{
    for (int f = 1; f < 3; ++f) {
        if (!pie.ownDefault[f])
            pie.layouts[f]->setDefault(pie.layouts[f - 1]->slots());
    }
}

QStringList PieEditor::entriesOf(const PieLayout &layout)
{
    QStringList out;
    for (const std::string &e : layout.entries())
        out << q(e);
    return out;
}

void PieEditor::save()
{
    KConfigGroup layouts = layoutsGroup();
    for (auto &[id, pie] : m_pies) {
        for (int f = 0; f < 3; ++f) {
            const QStringList now = entriesOf(*pie.layouts[f]);
            if (now == pie.saved[f])
                continue;
            const QString key = id + QLatin1String(suffixes[f]);
            if (now.isEmpty())
                layouts.deleteEntry(key, KConfig::Notify); // the default is never written
            else
                layouts.writeEntry(key, now, KConfig::Notify);
            pie.saved[f] = now;
        }
        if (pie.icons != pie.savedIcons) {
            KConfigGroup icons = iconsGroup(id);
            for (auto it = pie.savedIcons.cbegin(); it != pie.savedIcons.cend(); ++it) {
                if (!pie.icons.contains(it.key()))
                    icons.deleteEntry(it.key(), KConfig::Notify);
            }
            for (auto it = pie.icons.cbegin(); it != pie.icons.cend(); ++it)
                icons.writeEntry(it.key(), it.value(), KConfig::Notify);
            pie.savedIcons = pie.icons;
        }
    }
    layouts.sync();
}

void PieEditor::defaults()
{
    for (auto &[id, pie] : m_pies) {
        for (auto &layout : pie.layouts)
            layout->restoreDefault();
        pie.icons.clear();
        follow(pie);
    }
    Q_EMIT changed();
    Q_EMIT edited();
}

bool PieEditor::isSaveNeeded() const
{
    return std::any_of(m_pies.begin(), m_pies.end(), [](const auto &p) {
        if (p.second.icons != p.second.savedIcons)
            return true;
        for (int f = 0; f < 3; ++f) {
            if (entriesOf(*p.second.layouts[f]) != p.second.saved[f])
                return true;
        }
        return false;
    });
}

bool PieEditor::isDefaults() const
{
    return std::all_of(m_pies.begin(), m_pies.end(), [](const auto &p) {
        return p.second.icons.isEmpty() && std::all_of(p.second.layouts.begin(), p.second.layouts.end(), [](const auto &l) {
            return l->isDefault();
        });
    });
}

int PieEditor::form() const
{
    return m_form;
}

void PieEditor::setForm(int form)
{
    if (form == m_form || form < 0 || form > 2)
        return;
    m_form = form;
    m_error.clear();
    Q_EMIT changed();
}

PieLayout *PieEditor::layout() const
{
    const Pie *p = pie();
    return p ? p->layouts[m_form].get() : nullptr;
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

QString PieEditor::iconKey(const PieSlot &slot)
{
    if (slot.kind == PieSlot::Kind::Empty)
        return {};
    return slot.kind == PieSlot::Kind::Item ? q(slot.value) : q(formatPieSlot(slot));
}

std::pair<QString, QString> PieEditor::describe(const Pie &pie, const PieSlot &slot) const
{
    std::pair<QString, QString> out = own(pie, slot);
    if (const QString icon = pie.icons.value(iconKey(slot)); !icon.isEmpty())
        out.second = icon;
    return out;
}

std::pair<QString, QString> PieEditor::own(const Pie &pie, const PieSlot &slot) const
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
        for (const PieSlot &s : layout()->slots()) {
            const auto [label, icon] = describe(*p, s);
            out << QVariantMap{{QStringLiteral("entry"), q(formatPieSlot(s))},
                               {QStringLiteral("label"), label},
                               {QStringLiteral("icon"), icon},
                               {QStringLiteral("ownIcon"), !p->icons.contains(iconKey(s))},
                               {QStringLiteral("empty"), s.kind == PieSlot::Kind::Empty},
                               {QStringLiteral("fixed"), layout()->isFixed(s)}};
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
    const auto &current = layout()->slots();
    auto offer = [&](const PieSlot &s, const QString &label, const QString &icon) {
        if (std::find(current.begin(), current.end(), s) == current.end())
            out << QVariantMap{{QStringLiteral("entry"), q(formatPieSlot(s))}, {QStringLiteral("label"), label}, {QStringLiteral("icon"), icon}};
    };
    for (const QString &item : p->order) {
        const auto [label, icon] = p->items.value(item);
        offer({PieSlot::Kind::Item, item.toStdString()}, label, icon);
    }
    if (layout()->catalog().apps) {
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
    for (const PieSlot &s : layout()->slots()) {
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

QStringList PieEditor::liveIds() const
{
    QStringList out;
    if (!pie())
        return out;
    // As the owners name their slices: an item by its own id, an app and a
    // folder by their whole layout entry (tick-tock-pie-engine,
    // docs/menu-model.md).
    for (const PieSlot &s : layout()->slots()) {
        const QString value = QString::fromStdString(s.value);
        switch (s.kind) {
        case PieSlot::Kind::Empty:
            out << QString();
            break;
        case PieSlot::Kind::Item:
            out << value;
            break;
        case PieSlot::Kind::App:
            out << QStringLiteral("app:") + value;
            break;
        case PieSlot::Kind::Folder:
            out << QStringLiteral("folder:") + value;
            break;
        }
    }
    return out;
}

bool PieEditor::canAppend() const
{
    const Pie *p = pie();
    return p && layout()->slots().size() < layout()->catalog().maxSlices;
}
bool PieEditor::canUndo() const
{
    const Pie *p = pie();
    return p && layout()->canUndo();
}
bool PieEditor::isCurrentDefault() const
{
    const Pie *p = pie();
    return !p || layout()->isDefault();
}
bool PieEditor::acceptsFolders() const
{
    const Pie *p = pie();
    return p && layout()->catalog().folders;
}
QString PieEditor::error() const
{
    return m_error;
}

QVariantMap PieEditor::fan() const
{
    const Pie *p = pie();
    if (!p || m_form == 0)
        return {};
    // A bottom edge's half circle, or a bottom-left corner's quarter, unless
    // the pie's own fan says where its edge fan starts.
    const bool corner = m_form == 2;
    const int start = corner ? 0 : p->fan.value(QStringLiteral("corner")).toBool() ? 270 : p->fan.value(QStringLiteral("start"), 270).toInt();
    return {{QStringLiteral("start"), start},
            {QStringLiteral("corner"), corner},
            {QStringLiteral("hubless"), p->fan.value(QStringLiteral("hubless")).toBool()}};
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
    if (Pie *edited = pie(); edited && done)
        follow(*edited);
    m_error = done || !p ? QString() : q(layout()->error());
    Q_EMIT changed();
    if (done)
        Q_EMIT edited();
}

void PieEditor::move(int from, int to)
{
    if (Pie *p = pie(); p && from >= 0 && to >= 0)
        after(layout()->move(std::size_t(from), std::size_t(to)));
}
void PieEditor::replace(int at, const QString &entry)
{
    if (Pie *p = pie(); p && at >= 0) {
        if (const auto s = slotOf(entry))
            after(layout()->replace(std::size_t(at), *s));
    }
}
void PieEditor::remove(int at)
{
    Pie *p = pie();
    if (!p || at < 0)
        return;
    // A pie keeps at least one slice with an item (audit TH-32: removing
    // every slice saved a pie that opens as an empty ring).
    const QVariantList all = slices();
    int filled = 0;
    for (const QVariant &v : all)
        filled += v.toMap().value(QStringLiteral("empty")).toBool() ? 0 : 1;
    if (at < all.size() && !all.at(at).toMap().value(QStringLiteral("empty")).toBool() && filled <= 1) {
        m_error = i18n("A pie keeps at least one slice.");
        Q_EMIT changed();
        return;
    }
    after(layout()->remove(std::size_t(at)));
}
void PieEditor::add(int at, const QString &entry)
{
    if (Pie *p = pie(); p && at >= 0) {
        if (const auto s = slotOf(entry))
            after(layout()->add(std::size_t(at), *s));
    }
}
void PieEditor::restoreDefault()
{
    if (pie()) {
        layout()->restoreDefault();
        after(true);
    }
}
void PieEditor::undo()
{
    if (Pie *p = pie())
        after(layout()->undo());
}

void PieEditor::setIcon(int at, const QString &icon)
{
    Pie *p = pie();
    if (!p || at < 0 || std::size_t(at) >= layout()->slots().size())
        return;
    const QString key = iconKey(layout()->slots()[std::size_t(at)]);
    if (key.isEmpty() || icon == p->icons.value(key))
        return;
    if (icon.isEmpty())
        p->icons.remove(key);
    else
        p->icons.insert(key, icon);
    m_error.clear();
    Q_EMIT changed();
    Q_EMIT edited();
}

#include "moc_pieeditor.cpp"
