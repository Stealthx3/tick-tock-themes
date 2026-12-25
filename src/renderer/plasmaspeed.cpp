// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "plasmaspeed.h"

#include <KConfigGroup>
#include <QStringList>

namespace
{
const QLatin1String PlasmaGroup("KDE");
const QLatin1String PlasmaKey("AnimationDurationFactor");
const QLatin1String Group("Animation");
const QLatin1String OldKey("AllEffects");
const QLatin1String Moved("MovedToPlasma");
} // namespace

namespace ticktock::themes
{
std::optional<qreal> speedStepFactor(const QString &step)
{
    // The schema's order; `slow` reads as 0.5x since 2026-12-16.
    static const QStringList names{QStringLiteral("off"), QStringLiteral("faster"), QStringLiteral("fast"),
                                   QStringLiteral("standard"), QStringLiteral("slow"), QStringLiteral("slower")};
    static const qreal factors[] = {0.0, 0.5, 2.0 / 3.0, 1.0, 2.0, 2.0};
    int i = names.indexOf(step);
    if (i < 0) {
        bool ok = false;
        i = step.toInt(&ok);
        if (!ok || i < 0 || i >= int(names.size()))
            return std::nullopt;
    }
    return factors[i];
}

qreal allEffectsFactor(const KSharedConfigPtr &ticktockrc, const KSharedConfigPtr &kdeglobals)
{
    const KConfigGroup plasma(kdeglobals, PlasmaGroup);
    if (plasma.hasKey(PlasmaKey))
        return qMax(0.0, plasma.readEntry(PlasmaKey, 1.0));
    const KConfigGroup mine(ticktockrc, Group);
    if (!mine.readEntry(Moved, false)) {
        if (const auto f = speedStepFactor(mine.readEntry(OldKey, QString())))
            return *f;
    }
    return 1.0;
}

bool moveAllEffectsToPlasma(const KSharedConfigPtr &ticktockrc, const KSharedConfigPtr &kdeglobals)
{
    KConfigGroup mine(ticktockrc, Group);
    if (mine.readEntry(Moved, false))
        return false;
    const auto factor = speedStepFactor(mine.readEntry(OldKey, QString()));
    if (!factor)
        return false;
    KConfigGroup plasma(kdeglobals, PlasmaGroup);
    if (!plasma.hasKey(PlasmaKey) && !qFuzzyCompare(*factor, 1.0)) {
        plasma.writeEntry(PlasmaKey, *factor, KConfig::Notify);
        plasma.sync();
    }
    mine.writeEntry(Moved, true, KConfig::Notify);
    mine.sync();
    return true;
}
} // namespace ticktock::themes
