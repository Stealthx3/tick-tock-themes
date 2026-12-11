// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// The pie editor behind System Settings → Tick-Tock → Pies
// (docs/pie-layouts.md): every installed static pie's descriptor, the layout
// being edited for each (PieLayout) and the menu the preview draws.

#pragma once

#include "pielayout.h"

#include <QHash>
#include <QMap>
#include <QObject>
#include <QStringList>
#include <QUrl>
#include <QVariantList>

#include <array>
#include <map>
#include <memory>

class PieEditor : public QObject
{
    Q_OBJECT
    /// The installed pies, by name: {id, name}.
    Q_PROPERTY(QVariantList pies READ pies NOTIFY reloaded)
    Q_PROPERTY(QString current READ current WRITE setCurrent NOTIFY changed)
    /// The form being edited: 0 the full pie, 1 the fan (an edge), 2 the
    /// half-fan (a corner). Each has its own layout.
    Q_PROPERTY(int form READ form WRITE setForm NOTIFY changed)
    /// The current pie's slots: {entry, label, icon, empty, fixed}.
    Q_PROPERTY(QVariantList slices READ slices NOTIFY changed)
    /// What Replace and Add may put in: {entry, label, icon}, without what is on the pie.
    Q_PROPERTY(QVariantList choices READ choices NOTIFY changed)
    /// The current pie as a menu document, for the preview.
    Q_PROPERTY(QString menu READ menu NOTIFY changed)
    /// The id each of the menu's items has in the live pie, in the menu's
    /// order (a gap: ""): "music", "app:org.kde.dolphin",
    /// "folder:file:///srv". The preview dims those the live pie dims
    /// (PieController::dimmedSlices, audit LW-40).
    Q_PROPERTY(QStringList liveIds READ liveIds NOTIFY changed)
    Q_PROPERTY(bool canAppend READ canAppend NOTIFY changed)
    Q_PROPERTY(bool canUndo READ canUndo NOTIFY changed)
    Q_PROPERTY(bool isDefault READ isCurrentDefault NOTIFY changed)
    Q_PROPERTY(bool acceptsFolders READ acceptsFolders NOTIFY changed)
    Q_PROPERTY(QString error READ error NOTIFY changed)
    /// How the preview draws the form ({start, hubless, corner}); empty: a full pie.
    Q_PROPERTY(QVariantMap fan READ fan NOTIFY changed)

public:
    /// `applications` lists what app: entries may name: {id, name, icon}.
    PieEditor(QVariantList applications, QObject *parent = nullptr);

    void load();
    void save();
    void defaults();
    bool isSaveNeeded() const;
    bool isDefaults() const;

    QVariantList pies() const;
    QString current() const;
    void setCurrent(const QString &id);
    int form() const;
    void setForm(int form);
    QVariantList slices() const;
    QVariantList choices() const;
    QString menu() const;
    QStringList liveIds() const;
    bool canAppend() const;
    bool canUndo() const;
    bool isCurrentDefault() const;
    bool acceptsFolders() const;
    QString error() const;
    QVariantMap fan() const;

    Q_INVOKABLE void addFolder(int at, const QUrl &folder, bool replacing);
    Q_INVOKABLE void move(int from, int to);
    Q_INVOKABLE void replace(int at, const QString &entry);
    Q_INVOKABLE void remove(int at);
    Q_INVOKABLE void add(int at, const QString &entry);
    Q_INVOKABLE void restoreDefault();
    Q_INVOKABLE void undo();
    /// The person's icon for slice `at`, a theme icon name or a file, for
    /// every form of the pie; empty: the item's own again.
    Q_INVOKABLE void setIcon(int at, const QString &icon);

Q_SIGNALS:
    void reloaded();
    void changed();
    void edited();

private:
    struct Pie {
        QString name;
        QHash<QString, std::pair<QString, QString>> items; ///< id → label, icon
        QStringList order;
        /// By form: full, fan, corner.
        std::array<std::unique_ptr<ticktock::themes::PieLayout>, 3> layouts;
        /// Whether the descriptor ships that form's own default.
        std::array<bool, 3> ownDefault{true, false, false};
        std::array<QStringList, 3> saved;
        QVariantMap fan;
        /// [Icons][<pie>]: item id (or app:/folder: entry) to icon.
        QMap<QString, QString> icons;
        QMap<QString, QString> savedIcons;
    };
    const Pie *pie() const;
    Pie *pie();
    ticktock::themes::PieLayout *layout() const;
    /// Moves the defaults of the forms that follow another.
    static void follow(Pie &pie);
    /// Label and icon as drawn: the person's icon wins over the item's own.
    std::pair<QString, QString> describe(const Pie &pie, const ticktock::themes::PieSlot &slot) const;
    std::pair<QString, QString> own(const Pie &pie, const ticktock::themes::PieSlot &slot) const;
    void after(bool done);
    static QStringList entriesOf(const ticktock::themes::PieLayout &layout);
    static QString iconKey(const ticktock::themes::PieSlot &slot);

    QVariantList m_applications;
    std::map<QString, Pie> m_pies;
    QString m_current;
    int m_form = 0;
    QString m_error;
};
