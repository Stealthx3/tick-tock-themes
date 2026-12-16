// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later

// Milestone M0 placeholder for the org.ticktock.themes QML module: it only reports the
// core version, which shows the renderer-to-core direction. No UI yet.

#pragma once

#include <QObject>
#include <QString>
#include <qqmlregistration.h>

class ModuleInfo : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(QString coreVersion READ coreVersion CONSTANT)
    /// The ThemeSource setting's starting value until the shell's settings
    /// set it: TICKTOCK_THEME_SOURCE when it names a source, else "ticktock".
    Q_PROPERTY(QString environmentThemeSource READ environmentThemeSource CONSTANT)
    /// The morph's shaders were compiled in (Qt Shader Tools at build time).
    Q_PROPERTY(bool shaders READ shaders CONSTANT)

public:
    using QObject::QObject;
    QString coreVersion() const;
    QString environmentThemeSource() const;
    bool shaders() const;
};
