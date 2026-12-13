// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// The app colors a Tick-Tock theme asks for (theme format "appearance"),
// applied only when the person picks that theme in Tick-Tock's Look settings,
// never at login (maintainer, 2026-12-13: "Dark mode shouldn't be enabled at
// login, but it should be applied and provided to applications when it is
// configured in settings").
//
// Applying runs plasma-apply-colorscheme (TICKTOCK_APPLY_COLORSCHEME names
// another program, for tests). It remembers the scheme it replaced, in
// ticktockstaterc [AppAppearance]. Picking a theme without the key, the Plasma
// theme, or turning the box off restores that scheme. That happens only while
// the scheme Tick-Tock applied is still the one in use: a scheme the person
// chose in System Settings since is never replaced.

#pragma once

#include <QString>

namespace ticktock::themes
{

enum class AppAppearanceChange {
    None, ///< Nothing to do.
    Applied, ///< The wanted scheme was applied.
    Kept, ///< The wanted scheme was already in use.
    Restored, ///< The scheme it had replaced is back.
    LeftAlone, ///< The person chose another scheme since: theirs stays.
    Failed, ///< The program did not apply it.
};

/// After the person saved the Look settings with a change to the theme or to
/// the box: apply `wanted` (a color scheme's name; empty: the theme asks for
/// none) when `allowed`, else restore what an earlier apply replaced.
AppAppearanceChange updateAppAppearance(const QString &wanted, bool allowed);

/// The color scheme in use now (kdeglobals [General] ColorScheme; Plasma's
/// default, BreezeLight, when unset).
QString currentColorScheme();

} // namespace ticktock::themes
