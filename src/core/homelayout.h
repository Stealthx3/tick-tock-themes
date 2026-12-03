// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// The home pie's slices as the person arranged them (artbook p. 30,
// "Rearrange, replace or add slices on the home pie"; plan 5.11). The model of
// the home pie's edit mode, accepted as a PLACEHOLDER by the maintainer
// (2026-12-02): aim at a slice to Move, Replace or Remove it, at a gap to Add
// one; changes apply at once; Undo in the hub. tick-tock-home-search hosts the
// edit mode and builds its home menu from this layout; the layout is stored as
// `[Home] Slices` in its schema (docs/settings-map.md).
//
// Slot i is the i-th slice clockwise from 12 o'clock. An `empty` slot is a
// gap that keeps every other slice's direction (rule 2.30's fixed places).
// Standard C++ only (the core layer).

#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace ticktock::themes
{

struct HomeSlot {
    enum class Kind {
        Empty,
        Builtin, ///< One of the home pie's own slices: apps, windows, context, table, power, settings, music, favorites.
        App, ///< An application, by desktop id without ".desktop".
        Folder, ///< A folder or place, as a URL (file:// for a local folder).
    };
    Kind kind = Kind::Empty;
    std::string value; ///< The builtin's id, the desktop id or the URL; empty for a gap.

    bool operator==(const HomeSlot &) const = default;
};

/// Reads one `[Home] Slices` entry: "builtin:apps", "app:org.kde.dolphin" (a
/// trailing ".desktop" is dropped), "folder:file:///srv/music" (an
/// absolute path becomes a file:// URL) or "empty". Nothing for anything else.
std::optional<HomeSlot> parseHomeSlot(std::string_view entry);
/// The entry for a slot, as written to `[Home] Slices`.
std::string formatHomeSlot(const HomeSlot &slot);
/// The home pie's own slice ids, in rule 1.5's order.
const std::vector<std::string> &homeBuiltins();

class HomeLayout
{
public:
    /// The most slices a home pie holds: eight, six on a phone (decided
    /// 29 Nov: every phone pie has at most six slices).
    explicit HomeLayout(std::size_t maxSlices = 8);

    /// The default for a pie of this size: the eight builtins in rule 1.5's
    /// order; on a phone (six slices), Apps, Windows, Context, Table,
    /// Settings and Music, with Favorites and Power actions inside Apps and
    /// Settings (shell settings list, decided 29 Nov).
    static std::vector<HomeSlot> defaultSlots(std::size_t maxSlices = 8);

    /// Reads `[Home] Slices`. Unknown or repeated entries are dropped and
    /// extra slots cut; a list that leaves out a protected slice, or holds no
    /// slice at all, falls back to the default. `warnings` says what was dropped.
    void load(const std::vector<std::string> &entries, std::vector<std::string> *warnings = nullptr);
    /// `[Home] Slices` to write; empty while the layout is the default (the
    /// default is never written, docs/settings-conventions.md).
    std::vector<std::string> entries() const;

    const std::vector<HomeSlot> &slots() const { return m_slots; }
    std::size_t maxSlices() const { return m_max; }
    bool isDefault() const;

    /// Why the last edit was refused; empty after one that was done.
    const std::string &error() const { return m_error; }

    // ---- the edit mode's operations; each returns false and says why when refused ----
    /// Move: the slice at `from` goes to `to`, and whatever was there takes
    /// `from`'s place, so every other slice keeps its direction.
    bool move(std::size_t from, std::size_t to);
    /// Replace the slice at `at` with another.
    bool replace(std::size_t at, const HomeSlot &with);
    /// Remove the slice at `at`: it becomes a gap.
    bool remove(std::size_t at);
    /// Add a slice in the gap at `at`, or after the last slice when `at` is
    /// the slot count and there is room.
    bool add(std::size_t at, const HomeSlot &slot);
    /// Undo the last edit; false when there is nothing to undo.
    bool undo();
    bool canUndo() const { return !m_undo.empty(); }

    /// Whether a slice may not leave the pie. PLACEHOLDER (to the maintainer,
    /// 2026-12-02): Power actions (the only place lock and log out live,
    /// rule 1.5) and Settings, where this size's default has them, may move
    /// but not be removed or replaced.
    bool isProtected(const HomeSlot &slot) const;

private:
    bool refuse(std::string why);
    bool contains(const HomeSlot &slot, std::size_t except) const;
    void push();

    std::size_t m_max;
    std::vector<HomeSlot> m_slots;
    std::vector<std::vector<HomeSlot>> m_undo;
    std::string m_error;
};

} // namespace ticktock::themes
