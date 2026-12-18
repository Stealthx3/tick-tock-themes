// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "themeicon.h"
#include "appicons.h"
#include "iconsource.h"

#include <QFile>
#include <QGuiApplication>
#include <QPalette>
#include <QQuickWindow>
#include <QSGImageNode>
#include <QTimer>
#include <QUrl>

#include <utility>

/// The icons that wait for a picture at their new size: drawn one by one on
/// the GUI thread between its events, and shown together. On the Dell the 14
/// of the home pie took 80 ms at the end of a zoom, all in one frame, with
/// both threads standing still (2026-12-16).
class IconPictures
{
public:
    static IconPictures &instance()
    {
        static IconPictures pictures;
        return pictures;
    }
    void wait(ThemeIcon *icon)
    {
        if (!m_icons.contains(icon))
            m_icons.append(icon);
        // An icon that grows or shrinks asks in every frame: not before it
        // has stood still.
        m_timer.start(Still);
    }
    void forget(ThemeIcon *icon)
    {
        m_icons.removeOne(icon);
    }

private:
    static constexpr int Still = 50; // ms
    IconPictures()
    {
        m_timer.setSingleShot(true);
        QObject::connect(&m_timer, &QTimer::timeout, &m_timer, [this] {
            step();
        });
    }
    void step()
    {
        // One out of sight asks again when it shows.
        m_icons.removeIf([](const ThemeIcon *icon) {
            return !icon->isVisible();
        });
        for (ThemeIcon *icon : std::as_const(m_icons)) {
            if (icon->m_next.side != icon->pixels()) {
                icon->m_next = icon->draw();
                m_timer.start(0); // the next one after what else is waiting
                return;
            }
        }
        const QList<ThemeIcon *> done = std::exchange(m_icons, {});
        for (ThemeIcon *icon : done) {
            icon->m_picture = std::exchange(icon->m_next, {});
            icon->changed();
        }
    }
    QTimer m_timer;
    QList<ThemeIcon *> m_icons;
};

ThemeIcon::ThemeIcon(QQuickItem *parent)
    : QQuickItem(parent)
{
    setFlag(ItemHasContents);
    connect(IconSource::instance(), &IconSource::changed, this, &ThemeIcon::resolve);
}

ThemeIcon::~ThemeIcon()
{
    IconPictures::instance().forget(this);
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
    IconPictures::instance().forget(this);
    m_picture = {}; // another icon: not shown any longer
    m_next = {};
    polish();
    // An app's icon stays the app's: Ember's glyph for a freedesktop name
    // (input-keyboard) is for what is not an app (iconsource.h).
    const bool forApp = !m_app.isEmpty() || !IconSource::instance()->appGlyph(m_name).isEmpty();
    m_resolved = IconSource::instance()->resolve(m_name, !forApp);
    QString file = IconSource::instance()->appGlyph(m_resolved, m_app);
    m_glyph = !file.isEmpty() && AppIcons::followsColor(file);
    if (file.isEmpty())
        file = IconSource::instance()->ownIcon(m_resolved);
    if (!file.isEmpty()) {
        m_icon = QIcon(file);
        changed();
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
    changed();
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
    changed();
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

/// The image's shape in one color. Not with QPainter: it hands even a small
/// fill to other threads and waits for them, 1 ms an icon.
QImage inColor(QImage image, const QColor &color)
{
    const QRgb c = color.rgba();
    for (int y = 0; y < image.height(); ++y) {
        QRgb *line = reinterpret_cast<QRgb *>(image.scanLine(y));
        for (int x = 0; x < image.width(); ++x) {
            const int a = qAlpha(line[x]) * qAlpha(c) / 255;
            line[x] = qPremultiply(qRgba(qRed(c), qGreen(c), qBlue(c), a));
        }
    }
    return image;
}
} // namespace

int ThemeIcon::side() const
{
    return int(qMin(width(), height()));
}

int ThemeIcon::pixels() const
{
    return qRound(side() * (window() ? window()->effectiveDevicePixelRatio() : 1.0));
}

ThemeIcon::Picture ThemeIcon::draw() const
{
    const qreal dpr = window() ? window()->effectiveDevicePixelRatio() : 1.0;
    Picture p;
    p.side = pixels();
    p.image = m_icon.pixmap(QSize(side(), side()), dpr).toImage().convertToFormat(QImage::Format_ARGB32_Premultiplied);
    const bool file = m_resolved.startsWith(QLatin1Char('/')) || m_resolved.startsWith(QLatin1String("file:"));
    p.mono = m_glyph || (!file && isMonochrome(p.image));
    return p;
}

bool ThemeIcon::hasStandIn() const
{
    // A speck, of an icon that starts from nothing, shows no icon. A larger
    // one will do at any size: a pie zoomed all the way in from all the way out
    // was drawn that much scaled until now.
    return !m_picture.image.isNull() && (m_picture.side >= 16 || pixels() <= m_picture.side);
}

void ThemeIcon::geometryChange(const QRectF &now, const QRectF &before)
{
    QQuickItem::geometryChange(now, before);
    if (now.size() != before.size()) {
        polish();
        update();
    }
}

void ThemeIcon::itemChange(ItemChange change, const ItemChangeData &data)
{
    QQuickItem::itemChange(change, data);
    if (change == ItemVisibleHasChanged || change == ItemDevicePixelRatioHasChanged || change == ItemSceneChange)
        polish();
}

// Before the frame is synchronized, so the render thread goes on meanwhile.
void ThemeIcon::updatePolish()
{
    if (m_icon.isNull() || !isVisible() || side() <= 0 || m_picture.side == pixels())
        return;
    if (hasStandIn()) {
        IconPictures::instance().wait(this);
    } else {
        m_picture = draw();
        changed();
    }
}

void ThemeIcon::changed()
{
    m_changed = true;
    update();
}

QImage ThemeIcon::picture()
{
    if (m_icon.isNull() || side() <= 0)
        return {};
    if (m_picture.side != pixels() && !hasStandIn())
        m_picture = draw(); // without a window, or not polished yet
    if (m_glyph || (m_picture.mono && m_color.alpha() > 0))
        return inColor(m_picture.image, m_color.alpha() > 0 ? m_color : QGuiApplication::palette().color(QPalette::WindowText));
    return m_picture.image;
}

QSGNode *ThemeIcon::updatePaintNode(QSGNode *old, UpdatePaintNodeData *)
{
    auto *node = static_cast<QSGImageNode *>(old);
    if (!node || m_changed) {
        const QImage image = picture();
        if (image.isNull()) {
            delete node;
            return nullptr;
        }
        if (!node) {
            node = window()->createImageNode();
            node->setOwnsTexture(true);
            // Aimed marks grow and blooms shrink the item: scaled smoothly,
            // and from mipmaps where an icon shrinks a lot.
            node->setFiltering(QSGTexture::Linear);
            node->setMipmapFiltering(QSGTexture::Linear);
        }
        node->setTexture(window()->createTextureFromImage(image, {QQuickWindow::TextureHasAlphaChannel, QQuickWindow::TextureHasMipmaps}));
        m_changed = false;
    }
    node->setRect(QRectF(int((width() - side()) / 2), int((height() - side()) / 2), side(), side()));
    return node;
}
