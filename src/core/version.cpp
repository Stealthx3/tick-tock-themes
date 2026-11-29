// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "ticktock_themes.h"
#include "ticktock_themes_version.h"

namespace ticktock::themes
{
std::string_view version() noexcept
{
    return TICKTOCK_THEMES_VERSION_STRING;
}
}
