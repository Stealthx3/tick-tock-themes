// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "busproperty.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusVariant>

QVariant BusProperty::value() const
{
    return m_value;
}

void BusProperty::read()
{
    QDBusMessage get = QDBusMessage::createMethodCall(m_service, m_path, QStringLiteral("org.freedesktop.DBus.Properties"), QStringLiteral("Get"));
    get.setAutoStartService(false);
    get << m_interface << m_name;
    const QDBusConnection bus = m_system ? QDBusConnection::systemBus() : QDBusConnection::sessionBus();
    auto *watcher = new QDBusPendingCallWatcher(bus.asyncCall(get, Patience), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, asked = ++m_asked](QDBusPendingCallWatcher *call) {
        call->deleteLater();
        if (asked != m_asked)
            return;
        const QDBusPendingReply<QDBusVariant> reply = *call;
        const QVariant value = reply.isError() ? QVariant() : reply.value().variant();
        if (value != m_value) {
            m_value = value;
            Q_EMIT valueChanged();
        }
    });
}

#include "moc_busproperty.cpp"
