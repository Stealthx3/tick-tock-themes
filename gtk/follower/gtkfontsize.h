// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// GTK apps get Plasma's font at its exact size (docs/gtk-theme.md, "Fonts").
// kde-gtk-config hands GTK the general font in whole points (it writes
// QFont::pointSize()), so the Ember global themes' Inter Medium 11.5 pt
// reached GTK apps as 12 pt while Qt apps drew 11.5. GTK (Pango) takes
// fractional sizes, so wherever kde-gtk-config has just written the rounded
// size of the font kdeglobals names, this writes the exact one instead:
// GTK 3's and 4's settings.ini, GTK 2's ~/.gtkrc-2.0, xsettingsd's
// configuration (and xsettingsd is told to reread it) and gsettings'
// org.gnome.desktop.interface font-name and document-font-name.
//
// Only kde-gtk-config's own value is replaced: a GTK font the person set
// another way (another family, another size) is left as it is, and whole
// sizes need nothing. Any font, not only Ember's, is put right.

#pragma once

#include <QString>
#include <QStringList>

namespace ticktock::themes
{

/// gsettings' org.gnome.desktop.interface, or a stand-in for tests.
class GtkFontSettings
{
public:
    virtual ~GtkFontSettings() = default;
    /// The key's value; empty when the schema or key is not there.
    virtual QString value(const QString &key) const = 0;
    virtual void setValue(const QString &key, const QString &value) = 0;
};

class GtkFontSize
{
public:
    /// `gsettings` may be null (no gsettings, or not wanted).
    explicit GtkFontSize(GtkFontSettings *gsettings = nullptr);

    /// Put the exact size where kde-gtk-config wrote the rounded one. Returns
    /// what was changed ("gtk-3.0/settings.ini", "gsettings font-name", ...);
    /// empty when nothing was.
    QStringList sync();

    /// `value` with its size made exact, when it is kde-gtk-config's rounded
    /// value for `family` at `pointSize` ("Inter, Medium 12" for Inter at
    /// 11.5 becomes "Inter, Medium 11.5"); otherwise empty.
    static QString exact(const QString &value, const QString &family, double pointSize);

private:
    GtkFontSettings *m_gsettings;
};

} // namespace ticktock::themes
