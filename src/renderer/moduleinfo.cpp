// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "moduleinfo.h"

#include <ticktock_themes.h>

QString ModuleInfo::coreVersion() const
{
    const auto v = ticktock::themes::version();
    return QString::fromUtf8(v.data(), static_cast<qsizetype>(v.size()));
}

QString ModuleInfo::environmentThemeSource() const
{
    const QString v = qEnvironmentVariable("TICKTOCK_THEME_SOURCE");
    return v == QLatin1String("plasma") ? v : QStringLiteral("ticktock");
}

bool ModuleInfo::shaders() const
{
    return TICKTOCK_THEMES_HAVE_SHADERS;
}

#include "moc_moduleinfo.cpp"
