// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// The base of Tick-Tock's System Settings modules (docs/settings-map.md;
// maintainer, 2026-12-02: every setting in System Settings, the pies as
// shortcuts). A module edits ~/.config/ticktockrc only through each owner's
// installed KConfigXT schema (the kcfg folder, docs/settings-conventions.md):
// it loads every schema it names with KConfigLoader and hands QML one
// KConfigPropertyMap per schema, so Apply, Defaults and Reset work as in any
// KDE module.
//
//   kcm.settings("ticktock-themes.kcfg").FeedbackVolume
//
// `[Animation] AllEffects` is tick-tock-themes' own: other schemas that
// declare it (to read it) do not write it from here. Subgroups
// (parentGroupName, such as `[Pie][Zoom]`) are left out of the property
// maps, because KConfigLoader cannot place them; a module edits them with
// KConfigGroup.

#pragma once

#include <KCModuleData>
#include <KQuickManagedConfigModule>
#include <QHash>
#include <QStringList>
#include <QVariantMap>

class KConfigLoader;
class KConfigPropertyMap;

class TickTockSettingsModule : public KQuickManagedConfigModule
{
    Q_OBJECT
    /// Schemas this module names that are not installed (their pages say so).
    Q_PROPERTY(QStringList missingSchemas READ missingSchemas CONSTANT)

public:
    /// `speedsOnly` names schemas of which the module shows only the
    /// per-effect speeds (entries ending in "Speed"): nothing else of theirs
    /// is loaded, so Defaults and Apply cannot touch it. Of every other
    /// component's schema, the speeds are left out for the same reason.
    ///
    /// `keepOnly` narrows a schema to some of its groups or entries ("Group"
    /// or "Group/Entry"): nothing else of it is loaded, so the page's Defaults
    /// and Apply leave the rest alone (Tick-Tock Sounds keeps only themes'
    /// [Sound]).
    TickTockSettingsModule(QObject *parent,
                           const KPluginMetaData &data,
                           const QStringList &schemas,
                           const QStringList &speedsOnly = {},
                           const QHash<QString, QStringList> &keepOnly = {});

    QStringList missingSchemas() const;

    /// The settings of one installed schema, for QML: a property map whose
    /// names are the schema's entry names. Null when it is not installed.
    Q_INVOKABLE QObject *settings(const QString &schema) const;
    /// Whether a schema is installed and has the entry.
    Q_INVOKABLE bool has(const QString &schema, const QString &entry) const;
    /// An Enum entry's choice names, in order (the value is the index).
    Q_INVOKABLE QStringList choices(const QString &schema, const QString &entry) const;
    /// Sets one entry back to its schema's default (saved on Apply).
    Q_INVOKABLE void resetToDefault(const QString &schema, const QString &entry);

    /// The installed applications, for per-app pickers: id (the desktop id
    /// without ".desktop"), name and icon, by name.
    Q_INVOKABLE QVariantList applications() const;
    /// An application's name and icon by id ({} when unknown).
    Q_INVOKABLE QVariantMap application(const QString &id) const;

    void load() override;
    void defaults() override;

private:
    void refreshMaps();

    struct Loaded {
        KConfigLoader *loader = nullptr;
        KConfigPropertyMap *map = nullptr;
    };
    QHash<QString, Loaded> m_loaded;
    QStringList m_missing;
};

/// Every Tick-Tock module's data (docs/settings-conventions.md; maintainer,
/// 2026-12-25): its page is relevant only in the Tick-Tock session, so a plain
/// Plasma session's System Settings hides it. Search and "Show irrelevant
/// modules" still reach it. The modules' metadata sets
/// "X-KDE-System-Settings-Uses-ModuleData", which makes System Settings ask.
class TickTockModuleData : public KCModuleData
{
    Q_OBJECT

public:
    explicit TickTockModuleData(QObject *parent = nullptr);

    /// Whether this process runs in the Tick-Tock session: tick-tock-session
    /// exports TICKTOCK_SESSION=1, and its end empties it.
    static bool inTickTockSession();
};
