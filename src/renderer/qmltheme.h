// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// A theme, loaded for QML: reads a theme document through the core's reader
// (docs/theme-format.md) and exposes its tokens to looks. It holds nothing
// about slices or input, so nothing read from it can change slice order or
// behavior (rule 1.19).

#pragma once

#include <QObject>
#include <QStringList>
#include <QUrl>
#include <QVariantMap>
#include <qqmlregistration.h>

class QFileSystemWatcher;
class QTimer;

class Theme : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    /// A shipped theme's short name ("ember", "petal") or id
    /// ("org.ticktock.ember"), an installed theme's id (found in
    /// $XDG_DATA_DIRS/tick-tock/themes/<id>/theme.json), or a theme folder
    /// as a path or file URL.
    Q_PROPERTY(QString source READ source WRITE setSource NOTIFY sourceChanged)
    /// Instead of a source: a theme document given inline (a theme source
    /// that is not a folder, such as the Plasma source, docs/theme-format.md
    /// "Theme sources"). It names no files of its own; a version 3 document
    /// takes Ember's. Used when `source` is empty.
    Q_PROPERTY(QString document READ document WRITE setDocument NOTIFY documentChanged)
    /// Color tokens laid over the document's own, key by key, before it is
    /// read ({"accent": "#3daee9ff", ...}): the "plasma" theme source puts the
    /// Plasma style's colors over its Tick-Tock extras (docs/plasma-theme.md).
    Q_PROPERTY(QVariantMap colorOverride READ colorOverride WRITE setColorOverride NOTIFY colorOverrideChanged)
    Q_PROPERTY(Status status READ status NOTIFY loaded)
    Q_PROPERTY(QString errorString READ errorString NOTIFY loaded)
    Q_PROPERTY(QStringList warnings READ warnings NOTIFY loaded)

    Q_PROPERTY(QString themeId READ themeId NOTIFY loaded)
    Q_PROPERTY(QString name READ name NOTIFY loaded)
    Q_PROPERTY(QString author READ author NOTIFY loaded)
    Q_PROPERTY(QString themeVersion READ themeVersion NOTIFY loaded)
    Q_PROPERTY(QString license READ license NOTIFY loaded)
    Q_PROPERTY(QString description READ description NOTIFY loaded)
    /// The theme document's format version (1 or 2; 0 when not loaded).
    Q_PROPERTY(int formatVersion READ formatVersion NOTIFY loaded)

    /// disc ("glass-disc", "petals", ...), hub ("disc", "ring"), sliceGap,
    /// cornerRadius, edgeWidth, aimHandWidth, ticks {count, majorEvery, length, width}.
    Q_PROPERTY(QVariantMap shape READ shape NOTIFY loaded)
    /// The color tokens as colors.
    Q_PROPERTY(QVariantMap colors READ colors NOTIFY loaded)
    /// The window overview's tokens (docs/theme-format.md); empty when the
    /// theme has none.
    Q_PROPERTY(QVariantMap overview READ overview NOTIFY loaded)
    /// material, opacity, sheen, grain, backgroundBlur, image (URL, may be empty).
    Q_PROPERTY(QVariantMap texture READ texture NOTIFY loaded)
    /// openStyle, and per effect {duration (ms at Standard), easing (Easing.Type), from}.
    Q_PROPERTY(QVariantMap animation READ animation NOTIFY loaded)
    /// Per feedback event: {url, volume}. Events without a sound are absent.
    Q_PROPERTY(QVariantMap sounds READ sounds NOTIFY loaded)
    /// {url, volume}, or empty: the ambiance, for the Table to play.
    Q_PROPERTY(QVariantMap ambiance READ ambiance NOTIFY loaded)
    /// The appearance it asks of applications (docs/theme-format.md,
    /// "appearance"): `mode` ("dark" or "light") and `colorScheme` (the KDE
    /// color scheme, Breeze's for the mode when the theme names none). Empty
    /// when the theme asks for none.
    Q_PROPERTY(QVariantMap appearance READ appearance NOTIFY loaded)
    /// The icon sets it brings (docs/theme-format.md, "icons"): `apps`, an icon
    /// theme's name. Empty when the theme has none.
    Q_PROPERTY(QVariantMap icons READ icons NOTIFY loaded)
    /// The faces of its own text (docs/theme-format.md, "fonts"): per role
    /// (display, hub, label, detail) a map of family, style and weight.
    Q_PROPERTY(QVariantMap fonts READ fonts NOTIFY loaded)

public:
    enum Status { Null, Ready, Error };
    Q_ENUM(Status)

    explicit Theme(QObject *parent = nullptr);

    /// The shipped themes' short names.
    Q_INVOKABLE static QStringList builtIn();

    /// How far the tick ring the look draws round a control (the A to Z
    /// reel) reaches from the control's centre, its hairline included, for
    /// a control of `radius` at `zoom`: radius × discOuter + edgeWidth × zoom
    /// / 2 with a glass disc; `radius` for a theme that draws no ring.
    /// tick-tock-controls places the reel's orbits (Back, More) clear of it.
    Q_INVOKABLE qreal controlRingOuter(qreal radius, qreal zoom) const;

    QString source() const;
    void setSource(const QString &source);
    QString document() const;
    void setDocument(const QString &document);
    QVariantMap colorOverride() const;
    void setColorOverride(const QVariantMap &colors);
    Status status() const;
    QString errorString() const;
    QStringList warnings() const;
    QString themeId() const;
    QString name() const;
    int formatVersion() const;
    QString author() const;
    QString themeVersion() const;
    QString license() const;
    QString description() const;
    QVariantMap shape() const;
    QVariantMap colors() const;
    QVariantMap overview() const;
    QVariantMap texture() const;
    QVariantMap animation() const;
    QVariantMap sounds() const;
    QVariantMap ambiance() const;
    QVariantMap appearance() const;
    QVariantMap icons() const;
    QVariantMap fonts() const;

Q_SIGNALS:
    void sourceChanged();
    void documentChanged();
    void colorOverrideChanged();
    void loaded();

private:
    void load();
    /// The folder (as a URL prefix ending in '/') that holds theme.json, or empty.
    QString resolve(QString *documentPath) const;

    /// Follows a folder or installed theme's theme.json on disk, so a theme
    /// author sees an edit without restarting (audit TH-21). Not for themes
    /// compiled in.
    void watch(const QString &documentPath);
    QFileSystemWatcher *m_watcher = nullptr;
    QTimer *m_reload = nullptr;

    QString m_source;
    QString m_document;
    QVariantMap m_colorOverride;
    Status m_status = Null;
    QString m_error;
    QStringList m_warnings;
    QVariantMap m_info;
    QVariantMap m_overview;
    QVariantMap m_shape, m_colors, m_texture, m_animation, m_sounds, m_ambiance, m_appearance, m_icons, m_fonts;
};
