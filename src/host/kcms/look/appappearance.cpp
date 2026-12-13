// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "appappearance.h"

#include <KConfig>
#include <KConfigGroup>
#include <KSharedConfig>
#include <QProcess>

namespace ticktock::themes
{

namespace
{
KConfigGroup state(KSharedConfig::Ptr &config)
{
    config = KSharedConfig::openStateConfig(QStringLiteral("ticktockstaterc"));
    return config->group(QStringLiteral("AppAppearance"));
}

bool runApply(const QString &scheme)
{
    const QString program = qEnvironmentVariable("TICKTOCK_APPLY_COLORSCHEME", QStringLiteral("plasma-apply-colorscheme"));
    return QProcess::execute(program, {scheme}) == 0;
}
} // namespace

QString currentColorScheme()
{
    const KConfig globals(QStringLiteral("kdeglobals"), KConfig::NoGlobals);
    return globals.group(QStringLiteral("General")).readEntry("ColorScheme", QStringLiteral("BreezeLight"));
}

AppAppearanceChange updateAppAppearance(const QString &wanted, bool allowed)
{
    KSharedConfig::Ptr config;
    KConfigGroup group = state(config);
    const QString applied = group.readEntry("Applied", QString());
    const QString replaced = group.readEntry("Replaced", QString());
    const QString current = currentColorScheme();

    if (allowed && !wanted.isEmpty()) {
        if (current == wanted)
            return AppAppearanceChange::Kept;
        // Still Tick-Tock's earlier scheme: what that replaced stays the one
        // to restore.
        const QString toRestore = !applied.isEmpty() && current == applied ? replaced : current;
        if (!runApply(wanted))
            return AppAppearanceChange::Failed;
        group.writeEntry("Applied", wanted);
        group.writeEntry("Replaced", toRestore);
        config->sync();
        return AppAppearanceChange::Applied;
    }

    if (applied.isEmpty())
        return AppAppearanceChange::None;
    AppAppearanceChange change = AppAppearanceChange::LeftAlone;
    if (current == applied && !replaced.isEmpty()) {
        if (!runApply(replaced))
            return AppAppearanceChange::Failed;
        change = AppAppearanceChange::Restored;
    }
    group.deleteEntry("Applied");
    group.deleteEntry("Replaced");
    config->sync();
    return change;
}

} // namespace ticktock::themes
