// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// TickTockEmber, the Qt widget style of the Ember global themes
// (docs/qt-style.md): Breeze, found at run time, with Ember's own controls
// where the artbook (edition 5.17) draws them, the same list as the GTK theme
// (docs/gtk-theme.md, "Ember's controls"). Everything else is Breeze's,
// untouched, so a Breeze update is followed with no fork. Colors come from the
// palette and KColorScheme, so the style follows the color scheme, Ember Still
// and a changed accent.

#pragma once

#include <QProxyStyle>

#include <functional>

class QStyleOptionButton;
class QStyleOptionMenuItem;

class EmberStyle : public QProxyStyle
{
    Q_OBJECT
    // Whether the base is Breeze (false: the Fusion fallback).
    Q_PROPERTY(bool overBreeze READ overBreeze CONSTANT)

public:
    EmberStyle();

    // The style Ember is drawn over: Breeze, or Fusion when Breeze is not
    // installed (with a warning). TICKTOCK_EMBER_BASE_STYLE names another
    // one, for the tests.
    static QStyle *createBaseStyle();
    bool overBreeze() const;

    void drawPrimitive(PrimitiveElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget = nullptr) const override;
    void drawControl(ControlElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget = nullptr) const override;
    void drawComplexControl(ComplexControl control, const QStyleOptionComplex *option, QPainter *painter, const QWidget *widget = nullptr) const override;
    QSize sizeFromContents(ContentsType type, const QStyleOption *option, const QSize &size, const QWidget *widget = nullptr) const override;
    int pixelMetric(PixelMetric metric, const QStyleOption *option = nullptr, const QWidget *widget = nullptr) const override;

private:
    enum class ButtonLook {
        Breeze, // not Ember's: Breeze draws it
        Default, // the main action (p. 32)
        Toggled, // a chip (p. 104)
        ToggledRound, // a round toggle (p. 104's weekdays)
        Pressed, // the pressed Timepiece button (p. 91)
        Destructive, // dangerLabel on its own tint (p. 41)
    };
    ButtonLook buttonLook(const QStyleOption *option, const QWidget *widget) const;
    void drawButtonPanel(ButtonLook look, const QStyleOption *option, QPainter *painter, const QRectF &rect, bool round) const;
    QPalette labelPalette(ButtonLook look, const QPalette &palette) const;

    // Breeze draws into `draw`'s painter with Ember's 8 px corners (EmberLayer).
    void layered(QPainter *painter, const QStyleOption *option, const std::function<void(QPainter *)> &draw) const;
    void drawCheck(const QStyleOption *option, QPainter *painter, bool radio) const;
    void drawMenuPlate(const QStyleOption *option, QPainter *painter, const QWidget *widget) const;
    void drawMenuItem(const QStyleOptionMenuItem *option, QPainter *painter, const QWidget *widget) const;
    void drawTicks(QPainter *painter, const QRect &rect, const QPalette &palette) const;
    QSize menuItemSize(const QStyleOptionMenuItem *option, const QSize &contents, const QWidget *widget) const;

    bool m_overBreeze = false;
};
