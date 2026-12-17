// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// Ember's fonts go when Ember goes (docs/plasma-theme.md, "Fonts"). The
// Ember global themes set Inter as Plasma's general, menu, toolbar, window
// title and smallest fonts; Plasma keeps them as defaults
// (~/.config/kdedefaults/kdeglobals), under any font the person picks. A
// global theme without fonts (Breeze's) leaves those defaults in place, so
// Inter would stay after Ember was left. When another global theme is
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

private:
    QString m_emberDefaults;
};

} // namespace ticktock::themes
