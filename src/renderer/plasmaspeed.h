// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// The global animation speed is Plasma's (maintainer, 2026-12-25; tick-tock-themes
// docs/settings-conventions.md): kdeglobals [KDE] AnimationDurationFactor, shared
// with the plain Plasma session. Tick-Tock's old key, ticktockrc
// [Animation] AllEffects, is honoured for one release while Plasma's key is
// absent and the one-time copy has not run ([Animation] MovedToPlasma).
//
// The all-effects factor, in this order:
//   1. kdeglobals [KDE] AnimationDurationFactor, when the key is there (0: off);
//   2. [Animation] AllEffects, unless MovedToPlasma is true;
//   3. 1 (standard).
//
// Only tick-tock-themes writes kdeglobals and the marker: moveAllEffectsToPlasma()
// copies a changed AllEffects once, then sets MovedToPlasma. AllEffects is never
// deleted. The marker is needed because Plasma's page deletes its key when the
// slider goes back to 1x, so "Plasma's key is absent" cannot tell "never moved"
// from "moved back to standard".

#pragma once

#include <KSharedConfig>
#include <QString>
#include <optional>

namespace ticktock::themes
{
/// A stored speed step as a duration factor: the choice's name or its index
/// in the schema (off, faster, fast, standard, slow, slower). Unknown: none.
std::optional<qreal> speedStepFactor(const QString &step);

/// The factor every effect is scaled by (2 takes twice as long; 0 is off).
qreal allEffectsFactor(const KSharedConfigPtr &ticktockrc, const KSharedConfigPtr &kdeglobals);

/// The one-time copy. Does nothing once MovedToPlasma is true or when
/// AllEffects holds no known step. Otherwise writes the step's factor to
/// Plasma's key if that key is absent and the factor is not standard, then
/// sets MovedToPlasma; both with KConfig::Notify. True when it wrote.
bool moveAllEffectsToPlasma(const KSharedConfigPtr &ticktockrc, const KSharedConfigPtr &kdeglobals);
} // namespace ticktock::themes
