// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "homelayout.h"

#include <algorithm>

namespace ticktock::themes
{

namespace
{
bool startsWith(std::string_view s, std::string_view prefix)
{
    return s.substr(0, prefix.size()) == prefix;
}
bool endsWith(std::string_view s, std::string_view suffix)
{
    return s.size() >= suffix.size() && s.substr(s.size() - suffix.size()) == suffix;
}
} // namespace

const std::vector<std::string> &homeBuiltins()
{
    // Rule 1.5's order (tick-tock-home-search's home menu ids).
    static const std::vector<std::string> ids = {"apps", "windows", "context", "table", "power", "settings", "music", "favorites"};
    return ids;
}

std::optional<HomeSlot> parseHomeSlot(std::string_view entry)
{
    if (entry == "empty")
        return HomeSlot{};
    if (startsWith(entry, "builtin:")) {
        const std::string id(entry.substr(8));
        const auto &ids = homeBuiltins();
        if (std::find(ids.begin(), ids.end(), id) == ids.end())
            return std::nullopt;
        return HomeSlot{HomeSlot::Kind::Builtin, id};
    }
    if (startsWith(entry, "app:")) {
        std::string_view id = entry.substr(4);
        if (endsWith(id, ".desktop"))
            id.remove_suffix(8);
        if (id.empty() || id.find('/') != std::string_view::npos)
            return std::nullopt;
        return HomeSlot{HomeSlot::Kind::App, std::string(id)};
    }
    if (startsWith(entry, "folder:")) {
        const std::string_view where = entry.substr(7);
        if (startsWith(where, "/"))
            return HomeSlot{HomeSlot::Kind::Folder, "file://" + std::string(where)};
        const auto scheme = where.find("://");
        if (scheme == std::string_view::npos || scheme == 0 || where.size() <= scheme + 3)
            return std::nullopt;
        return HomeSlot{HomeSlot::Kind::Folder, std::string(where)};
    }
    return std::nullopt;
}

std::string formatHomeSlot(const HomeSlot &slot)
{
    switch (slot.kind) {
    case HomeSlot::Kind::Empty:
        return "empty";
    case HomeSlot::Kind::Builtin:
        return "builtin:" + slot.value;
    case HomeSlot::Kind::App:
        return "app:" + slot.value;
    case HomeSlot::Kind::Folder:
        return "folder:" + slot.value;
    }
    return "empty";
}

HomeLayout::HomeLayout(std::size_t maxSlices)
    : m_max(std::max<std::size_t>(1, maxSlices))
    , m_slots(defaultSlots(m_max))
{
}

std::vector<HomeSlot> HomeLayout::defaultSlots(std::size_t maxSlices)
{
    static const std::vector<std::string> phone = {"apps", "windows", "context", "table", "settings", "music"};
    const std::vector<std::string> &ids = maxSlices <= phone.size() ? phone : homeBuiltins();
    std::vector<HomeSlot> slots;
    for (const std::string &id : ids) {
        if (slots.size() < maxSlices)
            slots.push_back({HomeSlot::Kind::Builtin, id});
    }
    return slots;
}

bool HomeLayout::isProtected(const HomeSlot &slot) const
{
    if (slot.kind != HomeSlot::Kind::Builtin || (slot.value != "power" && slot.value != "settings"))
        return false;
    const auto d = defaultSlots(m_max);
    return std::find(d.begin(), d.end(), slot) != d.end();
}

void HomeLayout::load(const std::vector<std::string> &entries, std::vector<std::string> *warnings)
{
    m_undo.clear();
    m_error.clear();
    auto warn = [warnings](std::string w) {
        if (warnings)
            warnings->push_back(std::move(w));
    };
    std::vector<HomeSlot> slots;
    for (const std::string &e : entries) {
        const auto slot = parseHomeSlot(e);
        if (!slot) {
            warn("not a home slice: \"" + e + "\"");
            continue;
        }
        if (slot->kind != HomeSlot::Kind::Empty && std::find(slots.begin(), slots.end(), *slot) != slots.end()) {
            warn("repeated: \"" + e + "\"");
            continue;
        }
        if (slots.size() == m_max) {
            warn("more than " + std::to_string(m_max) + " slices: \"" + e + "\" left out");
            continue;
        }
        slots.push_back(*slot);
    }
    const bool anySlice = std::any_of(slots.begin(), slots.end(), [](const HomeSlot &s) { return s.kind != HomeSlot::Kind::Empty; });
    bool protectedKept = true;
    for (const HomeSlot &d : defaultSlots(m_max)) {
        if (isProtected(d) && std::find(slots.begin(), slots.end(), d) == slots.end())
            protectedKept = false;
    }
    if (entries.empty()) {
        slots = defaultSlots(m_max);
    } else if (!anySlice || !protectedKept) {
        warn(anySlice ? "Power actions or Settings is missing: the default layout is used" : "no slices: the default layout is used");
        slots = defaultSlots(m_max);
    }
    m_slots = std::move(slots);
}

std::vector<std::string> HomeLayout::entries() const
{
    if (isDefault())
        return {};
    std::vector<std::string> out;
    for (const HomeSlot &s : m_slots)
        out.push_back(formatHomeSlot(s));
    return out;
}

bool HomeLayout::isDefault() const
{
    return m_slots == defaultSlots(m_max);
}

bool HomeLayout::refuse(std::string why)
{
    m_error = std::move(why);
    return false;
}

bool HomeLayout::contains(const HomeSlot &slot, std::size_t except) const
{
    for (std::size_t i = 0; i < m_slots.size(); ++i) {
        if (i != except && m_slots[i] == slot)
            return true;
    }
    return false;
}

void HomeLayout::push()
{
    m_undo.push_back(m_slots);
    m_error.clear();
}

bool HomeLayout::move(std::size_t from, std::size_t to)
{
    if (from >= m_slots.size() || to >= m_slots.size())
        return refuse("no such slot");
    if (from == to)
        return refuse("already there");
    push();
    std::swap(m_slots[from], m_slots[to]);
    return true;
}

bool HomeLayout::replace(std::size_t at, const HomeSlot &with)
{
    if (at >= m_slots.size())
        return refuse("no such slot");
    if (m_slots[at].kind == HomeSlot::Kind::Empty)
        return refuse("a gap is filled with Add");
    if (with.kind == HomeSlot::Kind::Empty)
        return refuse("a slice is taken out with Remove");
    if (isProtected(m_slots[at]))
        return refuse("this slice cannot leave the home pie");
    if (contains(with, at))
        return refuse("already on the home pie");
    push();
    m_slots[at] = with;
    return true;
}

bool HomeLayout::remove(std::size_t at)
{
    if (at >= m_slots.size())
        return refuse("no such slot");
    if (m_slots[at].kind == HomeSlot::Kind::Empty)
        return refuse("already a gap");
    if (isProtected(m_slots[at]))
        return refuse("this slice cannot leave the home pie");
    push();
    m_slots[at] = HomeSlot{};
    return true;
}

bool HomeLayout::add(std::size_t at, const HomeSlot &slot)
{
    if (slot.kind == HomeSlot::Kind::Empty)
        return refuse("nothing to add");
    if (contains(slot, m_slots.size()))
        return refuse("already on the home pie");
    if (at == m_slots.size()) {
        if (m_slots.size() >= m_max)
            return refuse("the home pie is full");
        push();
        m_slots.push_back(slot);
        return true;
    }
    if (at > m_slots.size())
        return refuse("no such slot");
    if (m_slots[at].kind != HomeSlot::Kind::Empty)
        return refuse("not a gap");
    push();
    m_slots[at] = slot;
    return true;
}

bool HomeLayout::undo()
{
    if (m_undo.empty())
        return false;
    m_slots = std::move(m_undo.back());
    m_undo.pop_back();
    m_error.clear();
    return true;
}

} // namespace ticktock::themes
