// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "systemfonts.h"

#include <QEvent>
#include <QFontDatabase>
#include <QGuiApplication>

SystemFonts::SystemFonts(QObject *parent)
    : QObject(parent)
{
    // The platform theme announces new system fonts as an application font
    // change (Plasma's does when System Settings → Fonts changes).
    if (qApp)
        qApp->installEventFilter(this);
}

QFont SystemFonts::fixed() const
{
    return QFontDatabase::systemFont(QFontDatabase::FixedFont);
}

bool SystemFonts::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == qApp && event->type() == QEvent::ApplicationFontChange)
        Q_EMIT changed();
    return QObject::eventFilter(watched, event);
}
