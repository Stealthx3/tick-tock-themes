// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "themeicon.h"
#include "appicons.h"
#include "iconsource.h"

#include <QFile>
#include <QGuiApplication>
#include <QPainter>
#include <QPalette>
#include <QQuickWindow>
#include <QUrl>

ThemeIcon::ThemeIcon(QQuickItem *parent)
    : QQuickPaintedItem(parent)
{
    setAntialiasing(true);
    // Aimed marks grow and blooms shrink the item: scaled smoothly, and
    // from mipmaps where an icon shrinks a lot.
    setSmooth(true);
    setMipmap(true);
    connect(IconSource::instance(), &IconSource::changed, this, &ThemeIcon::resolve);
}

QString ThemeIcon::name() const
{
    return m_name;
}

void ThemeIcon::setName(const QString &name)
{
    if (name == m_name)
        return;
    m_name = name;
    resolve();
    Q_EMIT nameChanged();
}

void ThemeIcon::resolve()
{
    m_resolved = IconSource::instance()->resolve(m_name);
    QString file = IconSource::instance()->appGlyph(m_resolved, m_app);
    m_glyph = !file.isEmpty() && AppIcons::followsColor(file);
    if (file.isEmpty())
        file = IconSource::instance()->ownIcon(m_resolved);
    if (!file.isEmpty()) {
        m_icon = QIcon(file);
        update();
        Q_EMIT resolvedChanged();
        return;
    }
    // A file (a person's own icon) is drawn as it is; else a theme name.
    const bool isUrl = m_resolved.startsWith(QLatin1String("file:"));
    if (isUrl || m_resolved.startsWith(QLatin1Char('/'))) {
        const QString path = isUrl ? QUrl(m_resolved).toLocalFile() : m_resolved;
        m_icon = QFile::exists(path) ? QIcon(path) : QIcon();
    } else {
        m_icon = m_resolved.isEmpty() || !QIcon::hasThemeIcon(m_resolved) ? QIcon() : QIcon::fromTheme(m_resolved);
    }
    update();
    Q_EMIT resolvedChanged();
}

QString ThemeIcon::resolvedName() const
{
    return m_resolved;
}

QString ThemeIcon::app() const
{
    return m_app;
}

void ThemeIcon::setApp(const QString &app)
{
    if (app == m_app)
        return;
    m_app = app;
    resolve();
    Q_EMIT appChanged();
}

bool ThemeIcon::isValid() const
{
    return !m_icon.isNull();
}

QColor ThemeIcon::color() const
{
    return m_color;
}

void ThemeIcon::setColor(const QColor &color)
{
    if (color == m_color)
        return;
    m_color = color;
    update();
    Q_EMIT colorChanged();
}

namespace
{
/// True when every visible pixel is one shade of gray: a symbolic icon. Two
/// tones of gray (a dark terminal with a white prompt, Breeze's Konsole) are
/// an app's own art, not a mask: tinting them made a solid silhouette (live
/// walk LW-23).
bool isMonochrome(const QImage &image)
{
    int opaque = 0;
    int darkest = 255, lightest = 0;
    for (int y = 0; y < image.height(); ++y) {
        const QRgb *line = reinterpret_cast<const QRgb *>(image.constScanLine(y));
        for (int x = 0; x < image.width(); ++x) {
            const QRgb p = line[x];
            if (qAlpha(p) < 32)
                continue;
            ++opaque;
            const int hi = qMax(qRed(p), qMax(qGreen(p), qBlue(p)));
            const int lo = qMin(qRed(p), qMin(qGreen(p), qBlue(p)));
            if (hi - lo > 40 * qAlpha(p) / 255)
                return false;
            if (qAlpha(p) >= 200) {
                const int gray = qGray(qUnpremultiply(p));
                darkest = qMin(darkest, gray);
                lightest = qMax(lightest, gray);
            }
        }
    }
    return opaque > 0 && lightest - darkest <= 64;
}
} // namespace

void ThemeIcon::paint(QPainter *painter)
{
    if (m_icon.isNull())
        return;
    const QRectF r = boundingRect();
    const int side = int(qMin(r.width(), r.height()));
    if (side <= 0)
        return;
    const QRect target(int(r.x() + (r.width() - side) / 2), int(r.y() + (r.height() - side) / 2), side, side);
    const qreal dpr = window() ? window()->effectiveDevicePixelRatio() : 1.0;
    QImage image = m_icon.pixmap(QSize(side, side), dpr).toImage().convertToFormat(QImage::Format_ARGB32_Premultiplied);
    const bool file = m_resolved.startsWith(QLatin1Char('/')) || m_resolved.startsWith(QLatin1String("file:"));
    if (m_glyph || (!file && m_color.alpha() > 0 && isMonochrome(image))) {
        QPainter tint(&image);
        tint.setCompositionMode(QPainter::CompositionMode_SourceIn);
        tint.fillRect(image.rect(), m_color.alpha() > 0 ? m_color : QGuiApplication::palette().color(QPalette::WindowText));
    }
    painter->setRenderHint(QPainter::SmoothPixmapTransform);
    painter->setRenderHint(QPainter::Antialiasing);
    painter->drawImage(target, image);
}
