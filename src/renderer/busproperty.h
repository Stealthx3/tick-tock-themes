// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// One property of a D-Bus service, read now and then without waiting for it, as
// the lock screen does with how many notifications wait. With no service, no
// answer or an error `value` is undefined. (Plasma's D-Bus module loses answers:
// its reply can be gone before they come.)

#pragma once

#include <QObject>
#include <QString>
#include <QVariant>
#include <qqmlregistration.h>

class BusProperty : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    /// On the system bus; else on the session's.
    Q_PROPERTY(bool system MEMBER m_system)
    Q_PROPERTY(QString service MEMBER m_service)
    Q_PROPERTY(QString path MEMBER m_path)
    Q_PROPERTY(QString iface MEMBER m_interface)
    Q_PROPERTY(QString name MEMBER m_name)
    /// As last read.
    Q_PROPERTY(QVariant value READ value NOTIFY valueChanged)

public:
    using QObject::QObject;

    /// Longest an answer is waited for, in milliseconds.
    static constexpr int Patience = 5000;

    QVariant value() const;
    /// Asks for it. A service that does not run is not started. Asked again
    /// before an answer came, only the last one counts.
    Q_INVOKABLE void read();

Q_SIGNALS:
    void valueChanged();

private:
    bool m_system = false;
    QString m_service, m_path, m_interface, m_name;
    QVariant m_value;
    int m_asked = 0;
};
