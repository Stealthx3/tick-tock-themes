// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// A static pie's slices as the person arranged them (maintainer, 2026-12-04:
// every static pie is editable, in System Settings with a preview). The
// shared shape, docs/pie-layouts.md: ticktockrc [Layouts] <pie id> is a list
// of entries over the pie owner's catalog. Standard C++ only (core layer).

#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace ticktock::themes
{

struct PieSlot {
    enum class Kind {
        Empty, ///< A gap: every other slice keeps its direction.
        Item, ///< One of the owner's own slices, by its catalog id.
        App, ///< An application, by desktop id without ".desktop".
        Folder, ///< A folder or place, as a URL.
    };
    Kind kind = Kind::Empty;
    std::string value;

    bool operator==(const PieSlot &) const = default;
};

/// "item:apps", "app:org.kde.dolphin" (".desktop" dropped), "folder:file:///srv"
/// (an absolute path becomes a file:// URL) or "empty". Nothing otherwise.
std::optional<PieSlot> parsePieSlot(std::string_view entry);
std::string formatPieSlot(const PieSlot &slot);

/// What a pie offers, from its owner's descriptor (docs/pie-layouts.md).
struct PieCatalog {
    struct Item {
        std::string id;
        bool fixed = false; ///< May move, but not be removed or replaced.
    };
    std::vector<Item> items;
    std::vector<PieSlot> layout; ///< The built-in default.
    std::size_t maxSlices = 8;
    bool apps = false; ///< Whether app: entries may be added.
    bool folders = false; ///< Whether folder: entries may be added.
};

class PieLayout
{
public:
    explicit PieLayout(PieCatalog catalog);

    /// Reads [Layouts] <pie id>. Unknown, unaccepted and repeated entries become
    /// gaps and extra slots are cut; an empty list, one with no slice, or one
    /// without a fixed item, gives the default. `warnings` says what.
    void load(const std::vector<std::string> &entries, std::vector<std::string> *warnings = nullptr);
    /// What to write; empty while it is the default (never written).
    std::vector<std::string> entries() const;

    const std::vector<PieSlot> &slots() const { return m_slots; }
    const PieCatalog &catalog() const { return m_catalog; }
    bool isDefault() const { return m_slots == m_catalog.layout; }
    /// Why the last edit was refused.
    const std::string &error() const { return m_error; }

    /// Move: swaps two slots, so every other slice keeps its place.
    bool move(std::size_t from, std::size_t to);
    bool replace(std::size_t at, const PieSlot &with);
    /// Remove: the slot becomes a gap.
    bool remove(std::size_t at);
    /// Into the gap at `at`, or appended when `at` is the slot count.
    bool add(std::size_t at, const PieSlot &slot);
    void restoreDefault();
    /// A form that follows another (docs/pie-layouts.md, "Forms"): replaces
    /// the default; a layout still at its default moves with it.
    void setDefault(std::vector<PieSlot> layout);
    bool undo();
    bool canUndo() const { return !m_undo.empty(); }

    bool isFixed(const PieSlot &slot) const;

private:
    bool accepts(const PieSlot &slot) const;
    bool refuse(std::string why);
    bool contains(const PieSlot &slot, std::size_t except) const;
    void push();

    PieCatalog m_catalog;
    std::vector<PieSlot> m_slots;
    std::vector<std::vector<PieSlot>> m_undo;
    std::string m_error;
};

} // namespace ticktock::themes
