// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// Ember for GTK apps follows Ember for KDE apps (docs/gtk-theme.md): while
// TickTockEmber is the color scheme, GTK apps get the GTK theme TickTockEmber
// and libadwaita apps Ember's colors; when another scheme is chosen, what was
// there before comes back. The color scheme is what both the Ember global
// themes and Tick-Tock's Look and Sound ("Ember also sets dark colors for
// apps") set, and what kde-gtk-config itself follows.
//
// The GTK theme is set through kde-gtk-config (org.kde.GtkConfig
// setGtkTheme), as System Settings' GTK page sets it, so GTK 2, 3 and 4,
// gsettings and XSettings stay in step. libadwaita ignores GTK themes: its
// colors go into ~/.config/gtk-4.0/gtk.css, the one way to reach it, as
// kde-gtk-config's own colors.css does.
//
// Only a change of scheme acts (the last scheme seen is remembered in
// ticktockstaterc [GtkTheme]), so a GTK theme the person picks while Ember
// is on stays theirs; leaving Ember restores the theme it replaced only while
// TickTockEmber is still the GTK theme. Installing selects nothing.

#pragma once

#include <QString>

namespace ticktock::themes
{

/// kde-gtk-config's D-Bus service, or a stand-in for tests.
class GtkConfigClient
{
public:
    virtual ~GtkConfigClient() = default;
    /// Whether kde-gtk-config is running (its kded module is loaded).
    virtual bool available() const = 0;
    virtual QString gtkTheme() const = 0;
    virtual void setGtkTheme(const QString &name) = 0;
};

enum class GtkFollowChange {
    None, ///< Nothing to do.
    Applied, ///< Ember's GTK theme and libadwaita colors were set.
    Kept, ///< Already set for this choice.
    Restored, ///< Ember was left: the GTK theme it replaced is back.
    LeftAlone, ///< Ember was left, and the person had chosen another GTK theme meanwhile: theirs stays.
    Waiting, ///< kde-gtk-config is not running yet; nothing was changed.
};

class GtkThemeFollower
{
public:
    static constexpr auto colorScheme = "TickTockEmber";
    static constexpr auto gtkTheme = "TickTockEmber";
    /// The file the follower writes beside kde-gtk-config's in ~/.config/gtk-4.0.
    static constexpr auto libadwaitaFile = "ticktock-ember-libadwaita.css";

    /// `libadwaitaSource`: the installed colors and controls (themes/TickTockEmber/libadwaita/ember.css);
    /// empty: looked up in the data folders.
    explicit GtkThemeFollower(GtkConfigClient &client, const QString &libadwaitaSource = {});

    /// Act on the color scheme in use now.
    GtkFollowChange sync();

private:
    void installLibadwaita();
    void removeLibadwaita();

    GtkConfigClient &m_client;
    QString m_libadwaitaSource;
};

} // namespace ticktock::themes
