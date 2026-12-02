// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// A setting in ~/.config/ticktockrc as a control binding (tick-tock-controls
// docs/bindings.md: read by name, so any module may provide one), for the
// settings pies (docs/settings-map.md; plan task 6.3). It reads and writes one
// key through its owner's installed KConfigXT schema (the kcfg folder,
// docs/settings-conventions.md): the type, range, choices and default are the
// owner's, and a key the schema does not have is never written.
//
//   SettingBinding { bindingId: "feedback-volume"
//                    schema: "ticktock-themes.kcfg"; group: "Sound"; key: "FeedbackVolume" }
//
// Numbers (Double, Int, UInt) are a value in their schema's range; a Bool is
// 0 or 1 (a flip slice); an Enum is its choice's index, with `choices`,
// `currentChoice` and `requestChoice()` for a choice submenu. Writes go out
// with KConfig::Notify, so every component follows; changes from elsewhere
// are followed through KConfigWatcher. Without KDE Frameworks' KConfigGui the
// binding is never available.

#pragma once

#include <QObject>
#include <QStringList>
#include <QVariantList>
#include <qqmlregistration.h>

#include <memory>

class SettingBinding : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    // ---- which setting ----
    Q_PROPERTY(QString bindingId READ bindingId WRITE setBindingId NOTIFY changed)
    /// The owner's schema: a file name in the kcfg folder, or a path.
    Q_PROPERTY(QString schema READ schema WRITE setSchema NOTIFY changed)
    Q_PROPERTY(QString group READ group WRITE setGroup NOTIFY changed)
    Q_PROPERTY(QString key READ key WRITE setKey NOTIFY changed)

    // ---- the binding (tick-tock-controls docs/bindings.md) ----
    Q_PROPERTY(bool available READ available NOTIFY changed)
    Q_PROPERTY(double value READ value NOTIFY changed)
    Q_PROPERTY(double minimum READ minimum NOTIFY changed)
    Q_PROPERTY(double maximum READ maximum NOTIFY changed)
    Q_PROPERTY(double step READ step NOTIFY changed)
    Q_PROPERTY(double page READ page NOTIFY changed)
    Q_PROPERTY(QString unit READ unit NOTIFY changed)
    Q_PROPERTY(QString label READ label NOTIFY changed)
    Q_PROPERTY(QString kind READ kind CONSTANT)
    Q_PROPERTY(bool hasToggle READ hasToggle CONSTANT)
    Q_PROPERTY(bool toggled READ toggled NOTIFY changed)
    Q_PROPERTY(QVariantList detents READ detents NOTIFY changed)

    // ---- an Enum's choices ----
    Q_PROPERTY(QStringList choices READ choices NOTIFY changed)
    Q_PROPERTY(QStringList choiceLabels READ choiceLabels NOTIFY changed)
    Q_PROPERTY(QString currentChoice READ currentChoice NOTIFY changed)
    /// The entry's type in the schema: "Bool", "Double", "Int", "Enum", "String"...
    Q_PROPERTY(QString type READ type NOTIFY changed)

public:
    explicit SettingBinding(QObject *parent = nullptr);
    ~SettingBinding() override;

    QString bindingId() const;
    void setBindingId(const QString &id);
    QString schema() const;
    void setSchema(const QString &schema);
    QString group() const;
    void setGroup(const QString &group);
    QString key() const;
    void setKey(const QString &key);

    bool available() const;
    double value() const;
    double minimum() const;
    double maximum() const;
    double step() const;
    double page() const;
    QString unit() const;
    QString label() const;
    QString kind() const;
    bool hasToggle() const;
    bool toggled() const;
    QVariantList detents() const;
    QStringList choices() const;
    QStringList choiceLabels() const;
    QString currentChoice() const;
    QString type() const;

    /// Sets the value (clamped to the range; an Enum's index, a Bool's 0 or 1).
    Q_INVOKABLE void request(double value);
    Q_INVOKABLE void requestSwitch(bool on);
    /// Sets an Enum by its choice's name.
    Q_INVOKABLE void requestChoice(const QString &name);
    /// Reads the setting and its schema again.
    Q_INVOKABLE void reload();

Q_SIGNALS:
    void changed();

private:
    void load();
    void write(const QVariant &value);

    struct Private;
    std::unique_ptr<Private> d;
};
