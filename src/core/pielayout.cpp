// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "pielayout.h"

#include <algorithm>

namespace ticktock::themes
{

std::optional<PieSlot> parsePieSlot(std::string_view entry)
{
    if (entry == "empty")
        return PieSlot{};
    if (entry.starts_with("item:")) {
        const std::string_view id = entry.substr(5);
        if (id.empty())
            return std::nullopt;
        return PieSlot{PieSlot::Kind::Item, std::string(id)};
    }
    if (entry.starts_with("app:")) {
        std::string_view id = entry.substr(4);
        if (id.ends_with(".desktop"))
            id.remove_suffix(8);
        if (id.empty() || id.find('/') != std::string_view::npos)
            return std::nullopt;
        return PieSlot{PieSlot::Kind::App, std::string(id)};
    }
    if (entry.starts_with("folder:")) {
        const std::string_view where = entry.substr(7);
        if (where.starts_with("/"))
            return PieSlot{PieSlot::Kind::Folder, "file://" + std::string(where)};
        const auto scheme = where.find("://");
        if (scheme == std::string_view::npos || scheme == 0 || where.size() <= scheme + 3)
            return std::nullopt;
        return PieSlot{PieSlot::Kind::Folder, std::string(where)};
    }
    return std::nullopt;
}

std::string formatPieSlot(const PieSlot &slot)
{
    switch (slot.kind) {
    case PieSlot::Kind::Empty:
        return "empty";
    case PieSlot::Kind::Item:
        return "item:" + slot.value;
    case PieSlot::Kind::App:
        return "app:" + slot.value;
    case PieSlot::Kind::Folder:
        return "folder:" + slot.value;
    }
    return "empty";
}

PieLayout::PieLayout(PieCatalog catalog)
    : m_catalog(std::move(catalog))
    , m_slots(m_catalog.layout)
{
}

bool PieLayout::accepts(const PieSlot &slot) const
{
    switch (slot.kind) {
    case PieSlot::Kind::Empty:
        return true;
    case PieSlot::Kind::Item:
        return std::any_of(m_catalog.items.begin(), m_catalog.items.end(), [&](const auto &i) { return i.id == slot.value; });
    case PieSlot::Kind::App:
        return m_catalog.apps;
    case PieSlot::Kind::Folder:
        return m_catalog.folders;
    }
    return false;
}

bool PieLayout::isFixed(const PieSlot &slot) const
{
    return slot.kind == PieSlot::Kind::Item
        && std::any_of(m_catalog.items.begin(), m_catalog.items.end(), [&](const auto &i) { return i.fixed && i.id == slot.value; });
}

void PieLayout::load(const std::vector<std::string> &entries, std::vector<std::string> *warnings)
{
    m_undo.clear();
    m_error.clear();
    auto warn = [warnings](std::string w) {
        if (warnings)
            warnings->push_back(std::move(w));
    };
    std::vector<PieSlot> slots;
    for (const std::string &e : entries) {
        if (slots.size() == m_catalog.maxSlices) {
            warn("too many slices: \"" + e + "\" left out");
            continue;
        }
        auto slot = parsePieSlot(e);
        // An entry that cannot be shown keeps its place as a gap, so every
        // other slice keeps its direction.
        if (!slot || !accepts(*slot)) {
            warn("not a slice of this pie: \"" + e + "\"");
            slot = PieSlot{};
        } else if (slot->kind != PieSlot::Kind::Empty && std::find(slots.begin(), slots.end(), *slot) != slots.end()) {
            warn("repeated: \"" + e + "\"");
            slot = PieSlot{};
        }
        slots.push_back(*slot);
    }
    if (entries.empty()) {
        m_slots = m_catalog.layout;
        return;
    }
    const bool any = std::any_of(slots.begin(), slots.end(), [](const PieSlot &s) { return s.kind != PieSlot::Kind::Empty; });
    const bool fixedKept = std::all_of(m_catalog.layout.begin(), m_catalog.layout.end(), [&](const PieSlot &d) {
        return !isFixed(d) || std::find(slots.begin(), slots.end(), d) != slots.end();
    });
    if (!any || !fixedKept) {
        warn(any ? "a fixed slice is missing: the default is used" : "no slices: the default is used");
        m_slots = m_catalog.layout;
        return;
    }
    m_slots = std::move(slots);
}

std::vector<std::string> PieLayout::entries() const
{
    std::vector<std::string> out;
    if (!isDefault()) {
        for (const PieSlot &s : m_slots)
            out.push_back(formatPieSlot(s));
    }
    return out;
}

bool PieLayout::refuse(std::string why)
{
    m_error = std::move(why);
    return false;
}

bool PieLayout::contains(const PieSlot &slot, std::size_t except) const
{
    for (std::size_t i = 0; i < m_slots.size(); ++i) {
        if (i != except && m_slots[i] == slot)
            return true;
    }
    return false;
}

void PieLayout::push()
{
    m_undo.push_back(m_slots);
    m_error.clear();
}

bool PieLayout::move(std::size_t from, std::size_t to)
{
    if (from >= m_slots.size() || to >= m_slots.size())
        return refuse("no such slot");
    if (from == to)
        return refuse("already there");
    push();
    std::swap(m_slots[from], m_slots[to]);
    return true;
}

bool PieLayout::replace(std::size_t at, const PieSlot &with)
{
    if (at >= m_slots.size())
        return refuse("no such slot");
    if (m_slots[at].kind == PieSlot::Kind::Empty)
        return refuse("a gap is filled with Add");
    if (with.kind == PieSlot::Kind::Empty)
        return refuse("a slice is taken out with Remove");
    if (isFixed(m_slots[at]))
        return refuse("this slice cannot leave the pie");
    if (!accepts(with))
        return refuse("this pie cannot hold that");
    if (contains(with, at))
        return refuse("already on the pie");
    push();
    m_slots[at] = with;
    return true;
}

bool PieLayout::remove(std::size_t at)
{
    if (at >= m_slots.size())
        return refuse("no such slot");
    if (m_slots[at].kind == PieSlot::Kind::Empty)
        return refuse("already a gap");
    if (isFixed(m_slots[at]))
        return refuse("this slice cannot leave the pie");
    push();
    m_slots[at] = PieSlot{};
    return true;
}

bool PieLayout::add(std::size_t at, const PieSlot &slot)
{
    if (slot.kind == PieSlot::Kind::Empty || !accepts(slot))
        return refuse("this pie cannot hold that");
    if (contains(slot, m_slots.size()))
        return refuse("already on the pie");
    if (at > m_slots.size())
        return refuse("no such slot");
    if (at == m_slots.size()) {
        if (m_slots.size() >= m_catalog.maxSlices)
            return refuse("the pie is full");
        push();
        m_slots.push_back(slot);
        return true;
    }
    if (m_slots[at].kind != PieSlot::Kind::Empty)
        return refuse("not a gap");
    push();
    m_slots[at] = slot;
    return true;
}

void PieLayout::setDefault(std::vector<PieSlot> layout)
{
    const bool follow = isDefault();
    m_catalog.layout = std::move(layout);
    if (follow) {
        m_slots = m_catalog.layout;
        m_undo.clear();
    }
}

void PieLayout::restoreDefault()
{
    if (isDefault())
        return;
    push();
    m_slots = m_catalog.layout;
}

bool PieLayout::undo()
{
    if (m_undo.empty())
        return false;
    m_slots = std::move(m_undo.back());
    m_undo.pop_back();
    m_error.clear();
    return true;
}

} // namespace ticktock::themes
