// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// Ember's controls over Breeze (docs/qt-style.md). The numbers are the GTK
// theme's (gtk/ember/_controls.scss), which takes them from artbook edition
// 5.17:
//
//   p. 60   the classic list: menu plate, aimed row, check boxes, radio dots,
//           tick-row separators, shortcuts
//   p. 104  Tray settings: chips (toggled buttons), round day toggles
//   p. 91   the Timepiece button: the warm dark of a press, its amber rim
//   p. 32   Apply: the main action, solid amber with a dark bold label
//   p. 41   Alert: destructive actions in dangerLabel on its own tint
//   p. 104  8 px corners on buttons, fields, combo boxes and spin boxes
//           (Breeze's frames, through EmberLayer)
//
// Nothing here is copied from Breeze: Breeze is the base style, found at run
// time, and draws everything this file passes on.

#include "emberstyle.h"
#include "emberlayer.h"

#include <KColorScheme>

#include <QAbstractButton>
#include <QApplication>
#include <QDialogButtonBox>
#include <QFontDatabase>
#include <QLoggingCategory>
#include <QPainter>
#include <QPainterPath>
#include <QStyleFactory>
#include <QStyleOption>
#include <QTabBar>
#include <QWidget>

Q_LOGGING_CATEGORY(lcEmberStyle, "org.ticktock.themes.style", QtInfoMsg)

namespace
{
// Check boxes and radio dots (p. 60): 14 px, 2 px lines, 3 px corners.
constexpr qreal CheckSize = 14;
constexpr qreal CheckLine = 2;
constexpr qreal CheckRadius = 3;

// Menus (p. 60): a plate rounded 16 with a hairline; rows 30 high, 2 px apart
// (two each side), inset 6 px inside the hairline; the aimed row rounded 8.
constexpr int PlateRadius = 16;
constexpr int PlateMargin = 7; // the hairline and the 6 px inset
constexpr int RowHeight = 30;
constexpr int RowGap = 4; // two pixels above and below a row's highlight
constexpr int RowRadius = 8;
constexpr int RowPadding = 10;
constexpr int RowSpacing = 8; // between the check box, icon, text and arrow
constexpr int ShortcutGap = 24; // between an item's text and its shortcut
constexpr int ArrowSize = 16;
// Separators (p. 60): a row of ticks, every 10 px, every fifth long; 14 px
// from the plate's edge as in the GTK theme.
constexpr int TickRowHeight = 13;
constexpr int TickInset = 14 - PlateMargin;
constexpr qreal TickPitch = 10;
constexpr qreal TickWidth = 1.5;

// Buttons: Breeze's geometry (one pixel of shadow room and a 1 px frame) with
// Ember's 8 px corners (p. 104), the corners EmberLayer gives Breeze's own
// frames, so a button keeps its shape when it changes state.
constexpr qreal ButtonInset = 1.5;
constexpr qreal ButtonRadius = 8 - 0.5;

// The KDE property that makes a button round (Breeze's and Kirigami's).
constexpr const char *RoundButtonProperty = "_kde_round_button";

QColor withAlpha(QColor color, qreal alpha)
{
    color.setAlphaF(color.alphaF() * alpha);
    return color;
}

// a mixed into b by t (0..1), as KColorUtils::mix and GTK's mix() do.
QColor mix(const QColor &a, const QColor &b, qreal t)
{
    return QColor::fromRgbF(a.redF() + (b.redF() - a.redF()) * t, //
                            a.greenF() + (b.greenF() - a.greenF()) * t,
                            a.blueF() + (b.blueF() - a.blueF()) * t);
}

// The accent (DecorationFocus, the selection color in the palette), the text
// on it (accentLabel) and the window's text. Always the active group: Ember
// draws them the same in inactive windows, as the GTK theme does in backdrop.
QColor amber(const QPalette &palette)
{
    return palette.color(QPalette::Active, QPalette::Highlight);
}
QColor ink(const QPalette &palette)
{
    return palette.color(QPalette::Active, QPalette::HighlightedText);
}
QColor label(const QPalette &palette)
{
    return palette.color(QPalette::Active, QPalette::WindowText);
}
// dangerLabel: the color scheme's negative text (p. 41).
QColor danger()
{
    return KColorScheme(QPalette::Active, KColorScheme::View).foreground(KColorScheme::NegativeText).color();
}

QRectF centered(const QRect &rect, qreal size)
{
    // Whole pixels, so the 2 px lines are crisp.
    const qreal x = std::floor(rect.x() + (rect.width() - size) / 2);
    const qreal y = std::floor(rect.y() + (rect.height() - size) / 2);
    return QRectF(x, y, size, size);
}

enum class Mark {
    None,
    Tick,
    Dash,
};

// One check box or radio dot: an outline (`line`), or filled (`fill`) with a
// mark in `markColor`.
void paintCheck(QPainter *painter, const QRectF &box, bool radio, const QColor &line, const QColor &fill, Mark mark, const QColor &markColor)
{
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    if (fill.isValid()) {
        painter->setPen(Qt::NoPen);
        painter->setBrush(fill);
        if (radio) {
            painter->drawEllipse(box);
        } else {
            painter->drawRoundedRect(box, CheckRadius, CheckRadius);
        }
    } else {
        const QRectF stroke = box.adjusted(CheckLine / 2, CheckLine / 2, -CheckLine / 2, -CheckLine / 2);
        painter->setPen(QPen(line, CheckLine));
        painter->setBrush(Qt::NoBrush);
        if (radio) {
            painter->drawEllipse(stroke);
        } else {
            painter->drawRoundedRect(stroke, CheckRadius - CheckLine / 2, CheckRadius - CheckLine / 2);
        }
    }
    if (mark != Mark::None) {
        const qreal s = box.width() / CheckSize;
        QPen pen(markColor, CheckLine * s, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
        painter->setPen(pen);
        painter->setBrush(Qt::NoBrush);
        const QPointF o = box.topLeft();
        if (mark == Mark::Tick) {
            QPainterPath tick;
            tick.moveTo(o + QPointF(3.5, 7.2) * s);
            tick.lineTo(o + QPointF(6.0, 9.7) * s);
            tick.lineTo(o + QPointF(10.5, 4.5) * s);
            painter->drawPath(tick);
        } else {
            painter->drawLine(o + QPointF(4, 7) * s, o + QPointF(10, 7) * s);
        }
    }
    painter->restore();
}

bool isDestructive(const QWidget *widget)
{
    const auto button = qobject_cast<const QAbstractButton *>(widget);
    const auto box = button ? qobject_cast<const QDialogButtonBox *>(button->parentWidget()) : nullptr;
    return box && box->buttonRole(const_cast<QAbstractButton *>(button)) == QDialogButtonBox::DestructiveRole;
}

bool isRound(const QStyleOption *option, const QWidget *widget)
{
    const QObject *object = widget ? static_cast<const QObject *>(widget) : static_cast<const QObject *>(option->styleObject);
    return object && object->property(RoundButtonProperty).toBool();
}

// The palette Ember takes its colors from: the control's. qqc2-desktop-style
// hands a disabled Qt Quick control's palette over with every group in
// Kirigami's disabled colors (a gray accent); Ember dims its own colors
// instead, so there it takes the application's.
QPalette emberPalette(const QStyleOption *option)
{
    const QObject *object = option->styleObject;
    if (!(option->state & QStyle::State_Enabled) && object && object->inherits("QQuickItem")) {
        return QApplication::palette();
    }
    return option->palette;
}

// The same role in every color group.
void setRole(QPalette &palette, QPalette::ColorRole role, const QColor &active, const QColor &disabled)
{
    palette.setColor(QPalette::Active, role, active);
    palette.setColor(QPalette::Inactive, role, active);
    palette.setColor(QPalette::Disabled, role, disabled);
}

int mnemonicFlags(const QStyle *style, const QStyleOption *option, const QWidget *widget)
{
    return style->styleHint(QStyle::SH_UnderlineShortcut, option, widget) ? Qt::TextShowMnemonic : Qt::TextHideMnemonic;
}
}

EmberStyle::EmberStyle()
    : QProxyStyle(createBaseStyle())
{
    m_overBreeze = baseStyle() && baseStyle()->name().compare(QLatin1String("breeze"), Qt::CaseInsensitive) == 0;
}

QStyle *EmberStyle::createBaseStyle()
{
    QString name = qEnvironmentVariable("TICKTOCK_EMBER_BASE_STYLE");
    if (name.isEmpty() || name.compare(QLatin1String("TickTockEmber"), Qt::CaseInsensitive) == 0) {
        name = QStringLiteral("Breeze");
    }
    if (QStyle *base = QStyleFactory::create(name)) {
        return base;
    }
    qCWarning(lcEmberStyle).noquote() << QStringLiteral(
                                             "TickTockEmber: the Qt widget style %1 is not installed, so Ember's controls are drawn over Fusion "
                                             "instead. Install Breeze's Qt style (the breeze package) for Ember's look.")
                                             .arg(name);
    return QStyleFactory::create(QStringLiteral("Fusion"));
}

bool EmberStyle::overBreeze() const
{
    return m_overBreeze;
}

// ---- Buttons ---------------------------------------------------------------

EmberStyle::ButtonLook EmberStyle::buttonLook(const QStyleOption *option, const QWidget *widget) const
{
    const bool enabled = option->state & State_Enabled;
    const auto button = qstyleoption_cast<const QStyleOptionButton *>(option);
    if (button && enabled && isDestructive(widget)) {
        return ButtonLook::Destructive;
    }
    if (option->state & State_On) {
        return isRound(option, widget) ? ButtonLook::ToggledRound : ButtonLook::Toggled;
    }
    if (button && enabled && (button->features & QStyleOptionButton::DefaultButton)) {
        return ButtonLook::Default;
    }
    if (enabled && (option->state & State_Sunken)) {
        return ButtonLook::Pressed;
    }
    return ButtonLook::Breeze;
}

void EmberStyle::drawButtonPanel(ButtonLook look, const QStyleOption *option, QPainter *painter, const QRectF &rect, bool round) const
{
    const QPalette palette = emberPalette(option);
    const bool enabled = option->state & State_Enabled;
    const bool sunken = option->state & State_Sunken;
    const bool hot = enabled && (option->state & (State_MouseOver | State_HasFocus));
    const QColor accent = amber(palette);

    QColor fill;
    QColor line;
    switch (look) {
    case ButtonLook::Default:
        // p. 32: solid amber; darker while pressed.
        fill = sunken ? mix(accent, Qt::black, 0.15) : accent;
        line = fill;
        break;
    case ButtonLook::Toggled:
        // p. 104: an amber outline on an amber tint.
        fill = withAlpha(accent, enabled ? 0.15 : 0.08);
        line = withAlpha(accent, enabled ? 1.0 : 0.4);
        break;
    case ButtonLook::ToggledRound:
        fill = withAlpha(accent, enabled ? 1.0 : 0.4);
        line = fill;
        break;
    case ButtonLook::Pressed:
        // p. 91: amber laid faintly over the window, with the amber rim.
        fill = mix(palette.color(QPalette::Active, QPalette::Window), accent, 0.12);
        line = accent;
        break;
    case ButtonLook::Destructive: {
        // p. 41: dangerLabel on its own faint tint.
        const QColor red = danger();
        fill = withAlpha(red, sunken ? 0.2 : 0.12);
        line = withAlpha(red, hot || sunken ? 1.0 : 0.6);
        break;
    }
    case ButtonLook::Breeze:
        return;
    }

    const QRectF frame = rect.adjusted(ButtonInset, ButtonInset, -ButtonInset, -ButtonInset);
    const qreal radius = round ? std::min(frame.width(), frame.height()) / 2 : ButtonRadius;
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setBrush(fill);
    painter->setPen(QPen(line, 1.0));
    painter->drawRoundedRect(frame, radius, radius);
    painter->restore();
}

QPalette EmberStyle::labelPalette(ButtonLook look, const QPalette &palette) const
{
    QColor color;
    QColor disabled;
    switch (look) {
    case ButtonLook::Default:
    case ButtonLook::ToggledRound:
        color = ink(palette);
        disabled = withAlpha(color, 0.6);
        break;
    case ButtonLook::Toggled:
        color = amber(palette);
        disabled = withAlpha(color, 0.5);
        break;
    case ButtonLook::Destructive:
        color = danger();
        disabled = withAlpha(color, 0.5);
        break;
    case ButtonLook::Pressed:
    case ButtonLook::Breeze:
        return palette;
    }
    QPalette copy(palette);
    for (const auto role : {QPalette::ButtonText, QPalette::WindowText, QPalette::Text}) {
        setRole(copy, role, color, disabled);
    }
    return copy;
}

void EmberStyle::layered(QPainter *painter, const QStyleOption *option, const std::function<void(QPainter *)> &draw) const
{
    // Two pixels around the control's rect, for anything Breeze draws there.
    EmberLayer::paint(painter, option->rect.adjusted(-2, -2, 2, 2), draw);
}

// ---- Check boxes and radio dots (p. 60) ------------------------------------

void EmberStyle::drawCheck(const QStyleOption *option, QPainter *painter, bool radio) const
{
    const QPalette palette = emberPalette(option);
    const bool enabled = option->state & State_Enabled;
    const bool partial = !radio && (option->state & State_NoChange);
    const bool on = partial || (option->state & State_On);
    const bool hover = enabled && (option->state & State_MouseOver);
    const QRectF box = centered(option->rect, CheckSize);

    if (on) {
        // Solid amber, a dark tick (a dash when partial); a radio is a solid dot.
        const QColor fill = withAlpha(amber(palette), enabled ? 1.0 : 0.4);
        const Mark mark = radio ? Mark::None : (partial ? Mark::Dash : Mark::Tick);
        paintCheck(painter, box, radio, QColor(), fill, mark, withAlpha(ink(palette), enabled ? 1.0 : 0.6));
    } else {
        // The outline: the label at 60 %, amber under the pointer.
        const QColor line = !enabled ? withAlpha(label(palette), 0.25) : hover ? amber(palette) : withAlpha(label(palette), 0.6);
        paintCheck(painter, box, radio, line, QColor(), Mark::None, QColor());
    }
}

// ---- Menus (p. 60) ---------------------------------------------------------

void EmberStyle::drawMenuPlate(const QStyleOption *option, QPainter *painter, const QWidget *widget) const
{
    const QPalette &palette = option->palette;
    // Breeze makes every menu translucent: then the plate is rounded. Where
    // nothing can be transparent, the window color fills the corners.
    const bool translucent = widget && widget->testAttribute(Qt::WA_TranslucentBackground);
    const QRectF rect(option->rect);
    painter->save();
    if (translucent) {
        painter->setCompositionMode(QPainter::CompositionMode_Source);
        painter->fillRect(rect, Qt::transparent);
        painter->setCompositionMode(QPainter::CompositionMode_SourceOver);
    } else {
        painter->fillRect(rect, palette.color(QPalette::Window));
    }
    painter->setRenderHint(QPainter::Antialiasing, true);
    // The plate, then its hairline (the label at 14 % over it) inside its edge.
    const QColor window = palette.color(QPalette::Window);
    painter->setPen(Qt::NoPen);
    painter->setBrush(window);
    painter->drawRoundedRect(rect, PlateRadius, PlateRadius);
    painter->setBrush(Qt::NoBrush);
    painter->setPen(QPen(mix(window, label(palette), 0.14), 1.0));
    painter->drawRoundedRect(rect.adjusted(0.5, 0.5, -0.5, -0.5), PlateRadius - 0.5, PlateRadius - 0.5);
    painter->restore();
}

void EmberStyle::drawTicks(QPainter *painter, const QRect &rect, const QPalette &palette) const
{
    // Every 10 px a short tick at 15 %, every fifth a long one at 40 %.
    const qreal middle = rect.top() + rect.height() / 2.0;
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setPen(Qt::NoPen);
    for (int i = 0; rect.left() + i * TickPitch + TickWidth <= rect.right() + 1; ++i) {
        const bool long_ = i % 5 == 0;
        const qreal height = long_ ? 6 : 3;
        const qreal x = rect.left() + i * TickPitch;
        painter->fillRect(QRectF(x, middle - height / 2, TickWidth, height), withAlpha(label(palette), long_ ? 0.4 : 0.15));
    }
    painter->restore();
}

// A menu item's shortcut, in the fixed-width font (artbook 5.20 p. 45:
// "shortcuts and fixed text are IBM Plex Mono"; Ember's global theme sets
// that as Plasma's fixed-width font) at the item's own size.
static QFont shortcutFont(const QFont &font)
{
    QFont fixed = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    if (font.pixelSize() > 0) {
        fixed.setPixelSize(font.pixelSize());
    } else {
        fixed.setPointSizeF(font.pointSizeF());
    }
    return fixed;
}

static QFont sectionFont(const QFont &font)
{
    // The list's amber section names (p. 60, "VIEW"): small capitals.
    QFont small(font);
    if (small.pointSizeF() > 0) {
        small.setPointSizeF(small.pointSizeF() * 0.8);
    } else if (small.pixelSize() > 0) {
        small.setPixelSize(std::max(1, qRound(small.pixelSize() * 0.8)));
    }
    small.setWeight(QFont::DemiBold);
    small.setCapitalization(QFont::AllUppercase);
    small.setLetterSpacing(QFont::AbsoluteSpacing, 1.0);
    return small;
}

void EmberStyle::drawMenuItem(const QStyleOptionMenuItem *option, QPainter *painter, const QWidget *widget) const
{
    const QPalette &palette = option->palette;
    const QRect &rect = option->rect;
    const bool reverse = option->direction == Qt::RightToLeft;

    if (option->menuItemType == QStyleOptionMenuItem::Separator) {
        QRect ticks = rect.adjusted(TickInset, 0, -TickInset, 0);
        if (!option->text.isEmpty()) {
            // A section: its name in amber at the end of the tick row.
            const QFont font = sectionFont(option->font);
            const QFontMetrics metrics(font);
            const int width = metrics.horizontalAdvance(option->text);
            QRect text(ticks.right() - width + 1, ticks.top(), width, ticks.height());
            ticks.setRight(text.left() - RowSpacing);
            painter->save();
            painter->setFont(font);
            painter->setPen(amber(palette));
            painter->drawText(visualRect(option->direction, rect, text), Qt::AlignVCenter | Qt::TextSingleLine | Qt::TextHideMnemonic, option->text);
            painter->restore();
        }
        drawTicks(painter, visualRect(option->direction, rect, ticks), palette);
        return;
    }

    const bool enabled = option->state & State_Enabled;
    const bool aimed = enabled && (option->state & (State_Selected | State_Sunken));
    const QRect row = rect.adjusted(0, RowGap / 2, 0, -RowGap / 2);
    const QColor accent = amber(palette);
    const QColor dark = ink(palette);

    if (aimed) {
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);
        painter->setPen(Qt::NoPen);
        painter->setBrush(accent);
        painter->drawRoundedRect(QRectF(row), RowRadius, RowRadius);
        painter->restore();
    }

    const QColor text = aimed ? dark : withAlpha(label(palette), enabled ? 1.0 : 0.38);
    const QColor shortcut = aimed ? dark : withAlpha(label(palette), enabled ? 0.6 : 0.3);
    const int middle = row.top() + row.height() / 2;
    QRect contents = row.adjusted(RowPadding, 0, -RowPadding, 0);

    // The check box or radio dot: dark on the aimed row, with an amber tick.
    if (option->menuHasCheckableItems) {
        const QRect cell(contents.left(), middle - int(CheckSize) / 2, int(CheckSize), int(CheckSize));
        contents.setLeft(cell.right() + 1 + RowSpacing);
        if (option->checkType != QStyleOptionMenuItem::NotCheckable) {
            const bool radio = option->checkType == QStyleOptionMenuItem::Exclusive;
            const QRectF box(visualRect(option->direction, rect, cell));
            const QColor on = aimed ? dark : withAlpha(accent, enabled ? 1.0 : 0.4);
            if (option->checked) {
                paintCheck(painter, box, radio, QColor(), on, radio ? Mark::None : Mark::Tick, aimed ? accent : dark);
            } else {
                const QColor line = aimed ? dark : withAlpha(label(palette), enabled ? 0.6 : 0.25);
                paintCheck(painter, box, radio, line, QColor(), Mark::None, QColor());
            }
        }
    }

    // The icon, in its column; on the aimed row in its selected colors (dark
    // for the theme's monochrome icons).
    if (option->maxIconWidth > 0) {
        const QRect cell(contents.left(), middle - option->maxIconWidth / 2, option->maxIconWidth, option->maxIconWidth);
        contents.setLeft(cell.right() + 1 + RowSpacing);
        if (!option->icon.isNull()) {
            const int size = proxy()->pixelMetric(PM_SmallIconSize, option, widget);
            const QIcon::Mode mode = !enabled ? QIcon::Disabled : aimed ? QIcon::Selected : QIcon::Normal;
            const qreal dpr = painter->device() ? painter->device()->devicePixelRatioF() : 1.0;
            const QPixmap pixmap = option->icon.pixmap(QSize(size, size), dpr, mode, option->checked ? QIcon::On : QIcon::Off);
            proxy()->drawItemPixmap(painter, visualRect(option->direction, rect, cell), Qt::AlignCenter, pixmap);
        }
    }

    // The submenu arrow, in its column.
    const QRect arrow(contents.right() - ArrowSize + 1, middle - ArrowSize / 2, ArrowSize, ArrowSize);
    contents.setRight(arrow.left() - RowSpacing - 1);
    if (option->menuItemType == QStyleOptionMenuItem::SubMenu) {
        QStyleOption arrowOption(*option);
        arrowOption.rect = visualRect(option->direction, rect, arrow);
        arrowOption.state &= ~(State_Selected | State_Sunken | State_MouseOver);
        for (const auto role : {QPalette::WindowText, QPalette::ButtonText, QPalette::Text}) {
            setRole(arrowOption.palette, role, aimed ? dark : label(palette), withAlpha(label(palette), 0.38));
        }
        proxy()->drawPrimitive(reverse ? PE_IndicatorArrowLeft : PE_IndicatorArrowRight, &arrowOption, painter, widget);
    }

    // The label, semi-bold on the aimed row, and the shortcut at the end.
    QString labelText = option->text;
    QString shortcutText;
    if (const qsizetype tab = labelText.indexOf(QLatin1Char('\t')); tab >= 0) {
        shortcutText = labelText.mid(tab + 1);
        labelText = labelText.left(tab);
    }
    QFont font = option->font;
    if (aimed) {
        font.setWeight(QFont::DemiBold);
    }
    painter->save();
    painter->setFont(font);
    const QRect textRect = visualRect(option->direction, rect, contents);
    if (!shortcutText.isEmpty()) {
        painter->setPen(shortcut);
        painter->setFont(shortcutFont(option->font));
        painter->drawText(textRect, int(visualAlignment(option->direction, Qt::AlignRight)) | Qt::AlignVCenter | Qt::TextSingleLine, shortcutText);
        painter->setFont(font);
    }
    // Through the base style's drawItemText: Breeze underlines the mnemonics
    // only while Alt is held (its setting).
    QPalette textPalette(palette);
    setRole(textPalette, QPalette::WindowText, text, text);
    proxy()->drawItemText(painter,
                          textRect,
                          int(visualAlignment(option->direction, Qt::AlignLeft)) | Qt::AlignVCenter | Qt::TextSingleLine
                              | mnemonicFlags(proxy(), option, widget),
                          textPalette,
                          true,
                          labelText,
                          QPalette::WindowText);
    painter->restore();
}

QSize EmberStyle::menuItemSize(const QStyleOptionMenuItem *option, const QSize &contents, const QWidget *widget) const
{
    Q_UNUSED(contents)
    Q_UNUSED(widget)
    if (option->menuItemType == QStyleOptionMenuItem::Separator) {
        if (option->text.isEmpty()) {
            return QSize(2 * TickInset + 5 * int(TickPitch), TickRowHeight);
        }
        const QFontMetrics metrics(sectionFont(option->font));
        return QSize(2 * TickInset + 5 * int(TickPitch) + RowSpacing + metrics.horizontalAdvance(option->text),
                     std::max(TickRowHeight + 4, metrics.height() + 8));
    }

    QString text = option->text;
    const qsizetype tab = text.indexOf(QLatin1Char('\t'));
    // Qt adds room for the widest shortcut measured in the menu's font; the
    // shortcut is drawn in the fixed-width font, so this item adds what its
    // own shortcut needs beyond that.
    int shortcutExtra = 0;
    if (tab >= 0) {
        const QString shortcutText = text.mid(tab + 1);
        shortcutExtra = std::max(0, QFontMetrics(shortcutFont(option->font)).horizontalAdvance(shortcutText)
                                        - QFontMetrics(option->font).horizontalAdvance(shortcutText));
        text = text.left(tab);
    }
    // Measured semi-bold, so a label fits when its row is aimed. Qt adds the
    // widest shortcut itself.
    QFont font = option->font;
    font.setWeight(QFont::DemiBold);
    const QFontMetrics metrics(font);
    int width = 2 * RowPadding + metrics.horizontalAdvance(QString(text).remove(QLatin1Char('&'))) + RowSpacing + ArrowSize;
    if (option->menuHasCheckableItems) {
        width += int(CheckSize) + RowSpacing;
    }
    if (option->maxIconWidth > 0) {
        width += option->maxIconWidth + RowSpacing;
    }
    if (tab >= 0) {
        width += ShortcutGap + shortcutExtra;
    }
    const int height = std::max({RowHeight, metrics.height() + 8, option->maxIconWidth + 6});
    return QSize(width, height + RowGap);
}

// ---- The QStyle interface --------------------------------------------------

void EmberStyle::drawPrimitive(PrimitiveElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget) const
{
    switch (element) {
    case PE_IndicatorCheckBox:
        // Also check boxes in item views and in Qt Quick controls.
        drawCheck(option, painter, false);
        return;
    case PE_IndicatorRadioButton:
        drawCheck(option, painter, true);
        return;
    case PE_PanelMenu:
        if (!widget || widget->isWindow()) {
            drawMenuPlate(option, painter, widget);
            return;
        }
        break;
    case PE_PanelButtonCommand:
    case PE_PanelButtonTool:
        if (const ButtonLook look = buttonLook(option, widget); look != ButtonLook::Breeze) {
            drawButtonPanel(look, option, painter, option->rect, isRound(option, widget));
            return;
        }
        layered(painter, option, [&](QPainter *layer) {
            QProxyStyle::drawPrimitive(element, option, layer, widget);
        });
        return;
    case PE_FrameLineEdit:
    case PE_PanelLineEdit:
        // p. 104: fields with Ember's 8 px corners.
        layered(painter, option, [&](QPainter *layer) {
            QProxyStyle::drawPrimitive(element, option, layer, widget);
        });
        return;
    default:
        break;
    }
    QProxyStyle::drawPrimitive(element, option, painter, widget);
}

void EmberStyle::drawControl(ControlElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget) const
{
    switch (element) {
    case CE_PushButtonBevel:
        if (const ButtonLook look = buttonLook(option, widget); look != ButtonLook::Breeze) {
            drawButtonPanel(look, option, painter, option->rect, isRound(option, widget));
            return;
        }
        layered(painter, option, [&](QPainter *layer) {
            QProxyStyle::drawControl(element, option, layer, widget);
        });
        return;
    case CE_PushButtonLabel:
        if (const auto button = qstyleoption_cast<const QStyleOptionButton *>(option)) {
            const ButtonLook look = buttonLook(option, widget);
            if (look == ButtonLook::Breeze || look == ButtonLook::Pressed) {
                break;
            }
            QStyleOptionButton copy(*button);
            copy.palette = labelPalette(look, emberPalette(option));
            painter->save();
            if (look == ButtonLook::Default) {
                // p. 32: the main action's label is bold.
                QFont font = painter->font();
                font.setBold(true);
                painter->setFont(font);
                copy.fontMetrics = QFontMetrics(font);
            }
            QProxyStyle::drawControl(element, &copy, painter, widget);
            painter->restore();
            return;
        }
        break;
    case CE_MenuItem:
        if (const auto item = qstyleoption_cast<const QStyleOptionMenuItem *>(option)) {
            switch (item->menuItemType) {
            case QStyleOptionMenuItem::Normal:
            case QStyleOptionMenuItem::DefaultItem:
            case QStyleOptionMenuItem::SubMenu:
            case QStyleOptionMenuItem::Separator:
                drawMenuItem(item, painter, widget);
                return;
            default:
                break;
            }
        }
        break;
    default:
        break;
    }
    QProxyStyle::drawControl(element, option, painter, widget);
}

void EmberStyle::drawComplexControl(ComplexControl control, const QStyleOptionComplex *option, QPainter *painter, const QWidget *widget) const
{
    // Toggled and pressed tool buttons: Ember's panel, then Breeze draws the
    // rest (arrows, icon, text) as for a resting flat button, in the label's
    // colors. Tab bar buttons and dock title buttons stay Breeze's.
    if (control == CC_ToolButton) {
        const auto button = qstyleoption_cast<const QStyleOptionToolButton *>(option);
        const bool special = widget && (qobject_cast<const QTabBar *>(widget->parentWidget()) || widget->inherits("QDockWidgetTitleButton"));
        if (button && !special && (button->subControls & SC_ToolButton)) {
            const ButtonLook look = buttonLook(option, widget);
            if (look != ButtonLook::Breeze) {
                const QRect panel = (option->state & State_AutoRaise) ? option->rect : proxy()->subControlRect(control, option, SC_ToolButton, widget);
                drawButtonPanel(look, option, painter, panel, isRound(option, widget));
                QStyleOptionToolButton copy(*button);
                // Breeze tints a focused flat button: the chip shows instead.
                copy.state &= ~(State_On | State_Sunken | State_MouseOver | State_HasFocus);
                copy.state |= State_AutoRaise;
                copy.palette = labelPalette(look, emberPalette(option));
                layered(painter, option, [&](QPainter *layer) {
                    QProxyStyle::drawComplexControl(control, &copy, layer, widget);
                });
                return;
            }
        }
    }
    switch (control) {
    case CC_ToolButton:
    case CC_ComboBox:
    case CC_SpinBox:
        // p. 104: Breeze's frames with Ember's 8 px corners.
        layered(painter, option, [&](QPainter *layer) {
            QProxyStyle::drawComplexControl(control, option, layer, widget);
        });
        return;
    default:
        break;
    }
    QProxyStyle::drawComplexControl(control, option, painter, widget);
}

QSize EmberStyle::sizeFromContents(ContentsType type, const QStyleOption *option, const QSize &size, const QWidget *widget) const
{
    switch (type) {
    case CT_MenuItem:
        if (const auto item = qstyleoption_cast<const QStyleOptionMenuItem *>(option)) {
            switch (item->menuItemType) {
            case QStyleOptionMenuItem::Normal:
            case QStyleOptionMenuItem::DefaultItem:
            case QStyleOptionMenuItem::SubMenu:
            case QStyleOptionMenuItem::Separator:
                return menuItemSize(item, size, widget);
            default:
                break;
            }
        }
        break;
    case CT_PushButton:
        // Room for the bold label of a button that is, or can become, the
        // default one.
        if (const auto button = qstyleoption_cast<const QStyleOptionButton *>(option)) {
            QSize result = QProxyStyle::sizeFromContents(type, option, size, widget);
            if (!button->text.isEmpty() && (button->features & (QStyleOptionButton::DefaultButton | QStyleOptionButton::AutoDefaultButton))) {
                QFont bold = widget ? widget->font() : QApplication::font("QPushButton");
                bold.setBold(true);
                const int extra = QFontMetrics(bold).horizontalAdvance(button->text) - button->fontMetrics.horizontalAdvance(button->text);
                result.rwidth() += std::max(0, extra);
            }
            return result;
        }
        break;
    default:
        break;
    }
    return QProxyStyle::sizeFromContents(type, option, size, widget);
}

int EmberStyle::pixelMetric(PixelMetric metric, const QStyleOption *option, const QWidget *widget) const
{
    switch (metric) {
    // The plate's hairline and the rows' 6 px inset (qqc2-desktop-style's
    // menus take them as their padding too).
    case PM_MenuHMargin:
    case PM_MenuVMargin:
        return PlateMargin;
    default:
        break;
    }
    return QProxyStyle::pixelMetric(metric, option, widget);
}
