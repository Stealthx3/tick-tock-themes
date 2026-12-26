// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// Ember's fonts go when Ember goes (docs/plasma-theme.md, "Fonts"). The
// Ember global themes set Figtree, Sora and IBM Plex Mono as Plasma's general,
// fixed, menu, toolbar, window title and smallest fonts; Plasma keeps them as
// defaults (~/.config/kdedefaults/kdeglobals), under any font the person
// picks. A global theme without fonts (Breeze's) leaves those defaults in
// place, so Ember's would stay after Ember was left. When another global theme is
// chosen, this takes out each default that is still exactly Ember's, and
// Plasma's own fonts come back. A font the person picked is never touched.

#pragma once

#include <QHash>
#include <QString>
#include <QStringList>

namespace ticktock::themes
{

class EmberFonts
{
public:
    /// `emberDefaults`: the Ember global theme's contents/defaults; empty:
    /// looked up in the data folders.
    explicit EmberFonts(const QString &emberDefaults = {});

    /// Act on the global theme in use now. Returns the keys taken out of the
    /// defaults, by kdeglobals group ("General", "WM"); empty when nothing
    /// changed.
    QHash<QString, QStringList> sync();

    /// Whether an Ember global theme is the one in use.
    static bool emberChosen();

    /// The keys an Ember global theme sets, by kdeglobals group.
    static QHash<QString, QStringList> fontKeys();

    /// Konsole's built-in profile asks fontconfig for "Monospace", not for
    /// Plasma's fixed-width font, so Ember brings a profile of its own in IBM
    /// Plex Mono (konsole/TickTockEmber.profile; the maintainer, 2026-12-26).
    /// While Ember is chosen it is Konsole's default profile, unless the person
    /// chose one; once Ember is left it stops being the default.
    enum class KonsoleChange { None, Set, Removed };
    static KonsoleChange syncKonsole();
    static constexpr const char *KonsoleProfile = "TickTockEmber.profile";

private:
    QString m_emberDefaults;
};

} // namespace ticktock::themes
