// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "desktoppalette.h"

#include <QEvent>
#include <QGuiApplication>
#include <QPalette>

namespace
{
QColor role(QPalette::ColorRole r)
{
    return QGuiApplication::palette().color(QPalette::Active, r);
}
} // namespace

DesktopPalette::DesktopPalette(QObject *parent)
    : QObject(parent)
{
    if (QCoreApplication::instance())
        QCoreApplication::instance()->installEventFilter(this);
}

bool DesktopPalette::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == QCoreApplication::instance() && event->type() == QEvent::ApplicationPaletteChange)
        Q_EMIT changed();
    return QObject::eventFilter(watched, event);
}

QColor DesktopPalette::window() const
{
    return role(QPalette::Window);
}
QColor DesktopPalette::windowText() const
{
    return role(QPalette::WindowText);
}
QColor DesktopPalette::base() const
{
    return role(QPalette::Base);
}
QColor DesktopPalette::text() const
{
    return role(QPalette::Text);
}
QColor DesktopPalette::button() const
{
    return role(QPalette::Button);
}
QColor DesktopPalette::highlight() const
{
    return role(QPalette::Highlight);
}
QColor DesktopPalette::highlightedText() const
{
    return role(QPalette::HighlightedText);
}

#include "moc_desktoppalette.cpp"
