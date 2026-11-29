// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include <ticktock_themes.h>

#include <cstdio>

int main()
{
    const auto v = ticktock::themes::version();
    std::printf("found tick-tock-themes %.*s\n", int(v.size()), v.data());
    return v.empty() ? 1 : 0;
}
