// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// One D-Bus call from a program that ends right after it: the lock screen's
// greeter, which up to Plasma 6.7 ends with _exit() as soon as it is told to
// quit. Qt's and Plasma's asynchronous calls are still in a queue of another
// thread then, and are lost.

#pragma once

#include <QObject>
#include <QString>
#include <qqmlregistration.h>

class LastCall : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    using QObject::QObject;

    /// Longest that send() takes, in milliseconds: only when the session bus
    /// itself does not answer.
    static constexpr int Longest = 100;

    /// Calls `member` with one string, on the session bus. It has left this
    /// program when this returns. Neither the answer nor the service is waited
    /// for, and a service that does not run is not started.
    Q_INVOKABLE void send(const QString &service, const QString &path, const QString &interface, const QString &member, const QString &argument);
};
