// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// System Settings → Tick-Tock → Pies (docs/settings-map.md, "Pies and
// navigation"): the context menu style and the apps that keep the classic
// list (tick-tock-context-pies' [ContextMenus]), the remembered pie sizes
// (tick-tock-pie-engine's [Pie][Zoom], a subgroup, edited with KConfigGroup)
// and the home pie's layout (tick-tock-home-search's [Home] Slices).

#include "pieeditor.h"
#include "settingsmodule.h"

#include <KConfigGroup>
#include <KPluginFactory>
#include <KSharedConfig>

class PiesModule : public TickTockSettingsModule
{
    Q_OBJECT
    /// How many pies have a remembered size ([Pie][Zoom]).
    Q_PROPERTY(int rememberedZooms READ rememberedZooms NOTIFY zoomsChanged)
    /// Whether Apply will forget every remembered pie size.
    Q_PROPERTY(bool forgetZooms READ forgetZooms WRITE setForgetZooms NOTIFY zoomsChanged)
    /// Every static pie's layout (docs/pie-layouts.md).
    Q_PROPERTY(PieEditor *editor READ editor CONSTANT)

public:
    PiesModule(QObject *parent, const KPluginMetaData &data)
        : TickTockSettingsModule(parent,
                                 data,
                                 {QStringLiteral("contextmenusettings.kcfg"), QStringLiteral("ticktock-pie.kcfg"), QStringLiteral("ticktock-input.kcfg"), QStringLiteral("homesettings.kcfg")})
        , m_editor(new PieEditor(applications(), this))
    {
        connect(m_editor, &PieEditor::edited, this, [this] {
            settingsChanged();
        });
    }

    PieEditor *editor() const
    {
        return m_editor;
    }

    int rememberedZooms() const
    {
        const KConfigGroup zooms = zoomGroup();
        return int(zooms.keyList().size() + zooms.groupList().size()); // per pie, and per device
    }
    bool forgetZooms() const
    {
        return m_forgetZooms;
    }
    void setForgetZooms(bool forget)
    {
        if (forget == m_forgetZooms)
            return;
        m_forgetZooms = forget;
        Q_EMIT zoomsChanged();
        settingsChanged();
    }

    void load() override
    {
        TickTockSettingsModule::load();
        m_forgetZooms = false;
        Q_EMIT zoomsChanged();
        m_editor->load();
        settingsChanged();
    }
    void save() override
    {
        TickTockSettingsModule::save();
        m_editor->save();
        settingsChanged();
        if (m_forgetZooms) {
            KConfigGroup zooms = zoomGroup();
            zooms.deleteGroup(KConfig::Notify);
            zooms.sync();
            m_forgetZooms = false;
            Q_EMIT zoomsChanged();
            settingsChanged();
        }
    }
    void defaults() override
    {
        TickTockSettingsModule::defaults();
        m_editor->defaults();
        setForgetZooms(rememberedZooms() > 0);
    }

Q_SIGNALS:
    void zoomsChanged();

protected:
    bool isSaveNeeded() const override
    {
        return m_forgetZooms || m_editor->isSaveNeeded();
    }
    bool isDefaults() const override
    {
        return (rememberedZooms() == 0 || m_forgetZooms) && m_editor->isDefaults();
    }

private:
    KConfigGroup zoomGroup() const
    {
        KSharedConfigPtr rc = KSharedConfig::openConfig(QStringLiteral("ticktockrc"));
        rc->reparseConfiguration();
        return KConfigGroup(rc, QStringLiteral("Pie")).group(QStringLiteral("Zoom"));
    }

    PieEditor *const m_editor;
    bool m_forgetZooms = false;
};

// The module, and its data: System Settings hides the page outside the
// Tick-Tock session (TickTockModuleData, docs/settings-conventions.md).
K_PLUGIN_FACTORY_WITH_JSON(PiesModuleFactory, "kcm_ticktock_pies.json", registerPlugin<PiesModule>(); registerPlugin<TickTockModuleData>();)

#include "pies.moc"
