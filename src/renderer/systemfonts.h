// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// The system's fixed-width font for Tick-Tock's own fixed text (shortcuts in
// lists, calculator answers, passwords to read out). Under Plasma it is the
// fixed-width font of System Settings → Fonts, which Ember's global theme sets
// to IBM Plex Mono (the maintainer, 2026-12-26: Tick-Tock's fixed-width text
// follows Plasma's fixed font). Qt's own QFontDatabase::systemFont, so the
// renderer stays free of Plasma; it follows a change at once.
//
//   import org.ticktock.themes
//   Text { font.family: SystemFonts.fixed.family; font.styleName: SystemFonts.fixed.styleName }

#pragma once

#include <QFont>
#include <QObject>
#include <qqmlregistration.h>

class SystemFonts : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    /// The fixed-width font: family and style name (its size is the caller's).
    Q_PROPERTY(QFont fixed READ fixed NOTIFY changed)

public:
    explicit SystemFonts(QObject *parent = nullptr);
    QFont fixed() const;

Q_SIGNALS:
    void changed();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
};
