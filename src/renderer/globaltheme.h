// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// Plasma's global theme in use: kdeglobals [KDE] LookAndFeelPackage, which no
// QML module of Plasma's tells. Read once, when it is first asked for: it is for
// programs that start anew each time, as the lock screen does.
// Without KDE Frameworks' KConfig it is empty.

#pragma once

#include <QObject>
#include <QString>
#include <qqmlregistration.h>

class GlobalTheme : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    /// Its package, such as "org.ticktock.ember.desktop".
    Q_PROPERTY(QString packageId READ packageId CONSTANT)
    /// It is Ember or Ember Still.
    Q_PROPERTY(bool ember READ isEmber CONSTANT)
    /// It is Ember Still, the one with reduced motion.
    Q_PROPERTY(bool emberStill READ isEmberStill CONSTANT)

public:
    explicit GlobalTheme(QObject *parent = nullptr);

    QString packageId() const;
    bool isEmber() const;
    bool isEmberStill() const;

private:
    QString m_packageId;
};
