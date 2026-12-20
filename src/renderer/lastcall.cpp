// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "lastcall.h"

#include <QDBusConnection>
#include <QDBusMessage>

void LastCall::send(const QString &service, const QString &path, const QString &interface, const QString &member, const QString &argument)
{
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.isConnected())
        return;
    QDBusMessage call = QDBusMessage::createMethodCall(service, path, interface, member);
    call.setAutoStartService(false);
    call << argument;
    bus.send(call);
    // Messages leave in their order. So when the bus itself, not the service,
    // has answered this one, the one before it is on its way.
    const QDBusMessage ping = QDBusMessage::createMethodCall(QStringLiteral("org.freedesktop.DBus"), QStringLiteral("/org/freedesktop/DBus"),
                                                             QStringLiteral("org.freedesktop.DBus"), QStringLiteral("GetId"));
    bus.call(ping, QDBus::Block, Longest);
}

#include "moc_lastcall.cpp"
