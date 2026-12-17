// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// TickTockEmber, Ember's Qt widget style (docs/qt-style.md), rendered
// offscreen with the TickTockEmber color scheme and checked the way the GTK
// theme's test checks GTK's: a checked box solid amber with no light tick, a
// chosen radio a solid dot, the aimed menu row amber with dark text,
// separators as ticks, a toggled button a chip, the default button amber. And
// Qt Quick Controls drawn by qqc2-desktop-style through it, where that is
// installed. Breeze is found at run time; without it the style is Fusion's
// and says so.

#include "emberstyle.h"

#include <KColorScheme>
#include <KSharedConfig>

#include <QActionGroup>
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QLineEdit>
#include <QSpinBox>
#include <QDialogButtonBox>
#include <QMenu>
#include <QPushButton>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQmlProperty>
#include <QQuickItem>
#include <QQuickWindow>
#include <QRadioButton>
#include <QStyleFactory>
#include <QStyleOptionButton>
#include <QTest>
#include <QToolButton>
#include <QVBoxLayout>

#include <memory>

namespace
{
int distance(const QColor &a, const QColor &b)
{
    return std::max({std::abs(a.red() - b.red()), std::abs(a.green() - b.green()), std::abs(a.blue() - b.blue())});
}

QColor over(const QColor &top, qreal alpha, const QColor &under)
{
    return QColor::fromRgbF(under.redF() + (top.redF() - under.redF()) * alpha,
                            under.greenF() + (top.greenF() - under.greenF()) * alpha,
                            under.blueF() + (top.blueF() - under.blueF()) * alpha);
}

int luma(const QColor &c)
{
    return (c.red() * 299 + c.green() * 587 + c.blue() * 114) / 1000;
}

// Light like the label (#E9EDF3), not like the amber (whose blue is low).
bool isLight(const QColor &c)
{
    return std::min({c.red(), c.green(), c.blue()}) > 170;
}

QString describe(const QColor &c)
{
    return c.name(QColor::HexArgb);
}

#define COLOR_NEAR(actual, expected, tolerance)                                                                                                                \
    QVERIFY2(distance((actual), (expected)) <= (tolerance),                                                                                                    \
             qPrintable(QStringLiteral("%1 is %2, expected %3").arg(QStringLiteral(#actual), describe(actual), describe(expected))))

struct Count {
    int light = 0;
    int dark = 0;
    int near = 0; // near the color asked for
};

Count count(const QImage &image, const QRect &rect, const QColor &near = QColor(), int tolerance = 24)
{
    Count result;
    const QRect r = rect.intersected(image.rect());
    for (int y = r.top(); y <= r.bottom(); ++y) {
        for (int x = r.left(); x <= r.right(); ++x) {
            const QColor c = image.pixelColor(x, y);
            if (c.alpha() < 200) {
                continue;
            }
            if (isLight(c)) {
                ++result.light;
            }
            if (luma(c) < 60) {
                ++result.dark;
            }
            if (near.isValid() && distance(c, near) <= tolerance) {
                ++result.near;
            }
        }
    }
    return result;
}
}

class QtStyleTest : public QObject
{
    Q_OBJECT

    QColor m_window, m_label, m_accent, m_ink, m_danger;
    std::unique_ptr<QWidget> m_host;

    // A widget in a window filled with the window color, laid out and shown.
    template<typename W>
    W *place(W *widget)
    {
        m_host = std::make_unique<QWidget>();
        m_host->setAutoFillBackground(true);
        auto layout = new QVBoxLayout(m_host.get());
        widget->setParent(m_host.get());
        layout->addWidget(widget);
        m_host->show();
        QApplication::processEvents();
        return widget;
    }
    QImage shot()
    {
        QApplication::processEvents();
        const QImage image = m_host->grab().toImage().convertToFormat(QImage::Format_ARGB32);
        dump(image);
        return image;
    }
    // TICKTOCK_QT_STYLE_TEST_DUMP=<folder> keeps each picture the test checks.
    static void dump(const QImage &image)
    {
        const QString folder = qEnvironmentVariable("TICKTOCK_QT_STYLE_TEST_DUMP");
        if (!folder.isEmpty()) {
            QString name = QString::fromLatin1(QTest::currentTestFunction());
            if (QTest::currentDataTag()) {
                name += u'-' + QString::fromLatin1(QTest::currentDataTag());
            }
            image.save(folder + u'/' + name + QStringLiteral(".png"));
        }
    }

private Q_SLOTS:
    void initTestCase()
    {
        // The color scheme, as a KDE session gives it to every app.
        const QString scheme = QStringLiteral(SCHEME);
        QVERIFY(QFile::exists(scheme));
        qApp->setProperty("KDE_COLOR_SCHEME_PATH", scheme);
        const QPalette palette = KColorScheme::createApplicationPalette(KSharedConfig::openConfig(scheme));
        QApplication::setPalette(palette);
        m_window = palette.color(QPalette::Active, QPalette::Window);
        m_label = palette.color(QPalette::Active, QPalette::WindowText);
        m_accent = palette.color(QPalette::Active, QPalette::Highlight);
        m_ink = palette.color(QPalette::Active, QPalette::HighlightedText);
        m_danger = KColorScheme(QPalette::Active, KColorScheme::View).foreground(KColorScheme::NegativeText).color();
        QVERIFY2(luma(m_window) < 40 && isLight(m_label) && !isLight(m_accent) && luma(m_ink) < 40, "not the Ember color scheme");

        QVERIFY2(QStyleFactory::keys().contains(QLatin1String("TickTockEmber")), qPrintable(QStyleFactory::keys().join(u' ')));
        QStyle *style = QStyleFactory::create(QStringLiteral("TickTockEmber"));
        // The plugin's: its own copy of the class, so by name.
        QVERIFY(style && style->inherits("EmberStyle"));
        QApplication::setStyle(style);
    }

    void cleanup()
    {
        m_host.reset();
    }

    // Breeze is found at run time and does everything Ember does not.
    void baseIsBreeze()
    {
        if (!QStyleFactory::keys().contains(QLatin1String("Breeze"), Qt::CaseInsensitive)) {
            QSKIP("Breeze's Qt style is not installed here");
        }
        auto style = qobject_cast<QProxyStyle *>(QApplication::style());
        QVERIFY(style->property("overBreeze").toBool());
        QCOMPARE(style->baseStyle()->name().toLower(), QStringLiteral("breeze"));
    }

    // Without Breeze: Fusion, and a warning that says so.
    void fallsBackToFusion()
    {
        qputenv("TICKTOCK_EMBER_BASE_STYLE", "NoSuchStyle");
        QTest::ignoreMessage(QtWarningMsg, QRegularExpression(QStringLiteral("NoSuchStyle is not installed.*Fusion")));
        EmberStyle style;
        qunsetenv("TICKTOCK_EMBER_BASE_STYLE");
        QVERIFY(!style.overBreeze());
        QCOMPARE(style.baseStyle()->name().toLower(), QStringLiteral("fusion"));
    }

    // p. 60: checked, a solid amber box with a dark tick and no light one;
    // unchecked, an outline in the label at 60 %.
    void checkBoxes_data()
    {
        QTest::addColumn<int>("state");
        QTest::newRow("checked") << int(Qt::Checked);
        QTest::newRow("partial") << int(Qt::PartiallyChecked);
        QTest::newRow("unchecked") << int(Qt::Unchecked);
    }
    void checkBoxes()
    {
        QFETCH(int, state);
        auto box = place(new QCheckBox(QStringLiteral("checkbutton")));
        box->setTristate(true);
        box->setCheckState(Qt::CheckState(state));
        const QImage image = shot();
        QStyleOptionButton option;
        option.initFrom(box);
        const QRect indicator = box->style()->subElementRect(QStyle::SE_CheckBoxIndicator, &option, box).translated(box->pos());
        const QPoint c = indicator.center();
        const QRect inner(c.x() - 5, c.y() - 5, 11, 11); // inside the 14 px box's outline
        const Count marks = count(image, inner, m_accent, 12);
        if (state == Qt::Unchecked) {
            COLOR_NEAR(image.pixelColor(c), m_window, 2);
            // The 2 px outline, 6 px from the middle.
            COLOR_NEAR(image.pixelColor(c.x() - 6, c.y()), over(m_label, 0.6, m_window), 12);
        } else {
            COLOR_NEAR(image.pixelColor(c.x() - 5, c.y() - 5), m_accent, 2);
            QVERIFY2(marks.near > 40, qPrintable(QString::number(marks.near)));
            QVERIFY2(marks.dark > 6, "no dark mark");
            QCOMPARE(marks.light, 0);
        }
    }

    // p. 60: a chosen radio is a solid amber dot, with no inner dot.
    void radios()
    {
        auto radio = place(new QRadioButton(QStringLiteral("radiobutton")));
        radio->setChecked(true);
        const QImage image = shot();
        QStyleOptionButton option;
        option.initFrom(radio);
        const QPoint c = radio->style()->subElementRect(QStyle::SE_RadioButtonIndicator, &option, radio).translated(radio->pos()).center();
        for (const QPoint d : {QPoint(0, 0), QPoint(-4, 0), QPoint(4, 0), QPoint(0, -4), QPoint(0, 4), QPoint(2, 2)}) {
            COLOR_NEAR(image.pixelColor(c + d), m_accent, 2);
        }
        // Inside the 14 px dot (a 9 px square's corners are 6.4 px out).
        const Count all = count(image, QRect(c.x() - 4, c.y() - 4, 9, 9));
        QCOMPARE(all.light, 0);
        QCOMPARE(all.dark, 0);
    }

    // p. 60: the plate rounded 16 with a hairline; rows 34 apart, the aimed one
    // solid amber, rounded 8, with dark semi-bold text and its check box dark;
    // separators a row of ticks, every fifth long; a section's name amber.
    void menus()
    {
        QMenu menu;
        menu.addAction(QStringLiteral("New window"))->setShortcut(QKeySequence(QStringLiteral("Ctrl+N")));
        QAction *separator = menu.addSeparator();
        QAction *hidden = menu.addAction(QStringLiteral("Hidden files"));
        hidden->setCheckable(true);
        hidden->setChecked(true);
        hidden->setShortcut(QKeySequence(QStringLiteral("Ctrl+H")));
        QAction *section = menu.addSection(QStringLiteral("View"));
        QAction *previews = menu.addAction(QStringLiteral("Previews"));
        previews->setCheckable(true);
        menu.setMinimumWidth(240);
        menu.popup(QPoint(0, 0));
        QVERIFY(QTest::qWaitForWindowExposed(&menu));
        menu.setActiveAction(hidden);
        QApplication::processEvents();
        const QImage image = menu.grab().toImage().convertToFormat(QImage::Format_ARGB32);
        dump(image);

        // The plate: its corners clear (Breeze makes menus translucent), the
        // hairline along its top.
        QVERIFY(menu.testAttribute(Qt::WA_TranslucentBackground));
        QCOMPARE(image.pixelColor(0, 0).alpha(), 0);
        QCOMPARE(image.pixelColor(2, 2).alpha(), 0);
        COLOR_NEAR(image.pixelColor(image.width() / 2, 0), over(m_label, 0.14, m_window), 3);
        COLOR_NEAR(image.pixelColor(image.width() / 2, 3), m_window, 2);

        // Rows: 30 high plus their gaps.
        const QRect plain = menu.actionGeometry(menu.actions().at(0));
        QCOMPARE(plain.height(), 34);
        COLOR_NEAR(image.pixelColor(plain.left() + 4, plain.center().y()), m_window, 2);

        // The aimed row: amber, rounded, its text dark, nothing light.
        const QRect aimed = menu.actionGeometry(hidden);
        const QRect row = aimed.adjusted(0, 2, 0, -2);
        COLOR_NEAR(image.pixelColor(row.left() + 4, row.center().y()), m_accent, 2);
        COLOR_NEAR(image.pixelColor(row.right() - 4, row.center().y()), m_accent, 2);
        QVERIFY2(distance(image.pixelColor(row.topLeft()), m_accent) > 40, "the aimed row is not rounded");
        const QRect inside = row.adjusted(4, 4, -4, -4);
        const Count text = count(image, inside, m_accent, 8);
        QCOMPARE(text.light, 0);
        QVERIFY2(text.dark > 60, qPrintable(QStringLiteral("dark text pixels: %1").arg(text.dark)));
        QVERIFY2(text.near > inside.width() * inside.height() / 2, "the aimed row is not solid amber");
        // Its check box dark, with an amber tick: the box's middle column.
        const int boxLeft = row.left() + 10;
        COLOR_NEAR(image.pixelColor(boxLeft + 1, row.center().y()), m_ink, 2);

        // A row that is not aimed has light text and no amber.
        const Count other = count(image, menu.actionGeometry(previews).adjusted(4, 6, -4, -6), m_accent, 8);
        QVERIFY(other.light > 10);
        QCOMPARE(other.near, 0);

        // The separator: ticks every 10 px; every fifth reaches 3 px from the
        // middle, the others 1.5.
        const QRect sep = menu.actionGeometry(separator);
        const qreal middle = sep.top() + sep.height() / 2.0;
        QList<int> starts;
        bool inTick = false;
        for (int x = sep.left(); x <= sep.right(); ++x) {
            const bool tick = distance(image.pixelColor(x, int(middle)), m_window) > 6;
            if (tick && !inTick) {
                starts.append(x);
            }
            inTick = tick;
        }
        QVERIFY2(starts.size() >= 10, qPrintable(QString::number(starts.size())));
        for (int i = 1; i < starts.size(); ++i) {
            QVERIFY2(std::abs(starts.at(i) - starts.at(i - 1) - 10) <= 1, "ticks are not 10 px apart");
            const bool long_ = distance(image.pixelColor(starts.at(i), int(middle - 2.5)), m_window) > 6;
            QCOMPARE(long_, i % 5 == 0);
        }
        // Long ticks are stronger: 40 % against 15 %.
        QVERIFY(distance(image.pixelColor(starts.at(0), int(middle)), m_window) > distance(image.pixelColor(starts.at(1), int(middle)), m_window) + 10);

        // A section: its name amber, the ticks before it.
        const Count name = count(image, menu.actionGeometry(section), m_accent, 40);
        QVERIFY2(name.near > 5, "no amber section name");
        menu.hide();
    }

    // p. 104: a toggled button is a chip, an amber outline and amber text on an
    // amber tint; a round toggle is solid amber with a dark letter.
    void toggledButtons()
    {
        auto button = place(new QPushButton(QStringLiteral("togglebutton")));
        button->setCheckable(true);
        button->setChecked(true);
        const QImage image = shot();
        const QRect r = button->geometry();
        const int y = r.center().y();
        COLOR_NEAR(image.pixelColor(r.left() + 6, y), over(m_accent, 0.15, m_window), 3);
        COLOR_NEAR(image.pixelColor(r.left() + 1, y), m_accent, 30);
        const Count text = count(image, r.adjusted(8, 4, -8, -4), m_accent, 40);
        QVERIFY2(text.near > 20, "the label is not amber");
        QCOMPARE(text.light, 0);
    }

    void roundToggles()
    {
        auto toggle = place(new QToolButton);
        toggle->setText(QStringLiteral("M"));
        toggle->setCheckable(true);
        toggle->setChecked(true);
        toggle->setProperty("_kde_round_button", true);
        toggle->setFixedSize(28, 28);
        const QImage image = shot();
        const QRect r = toggle->geometry();
        COLOR_NEAR(image.pixelColor(r.left() + 6, r.center().y()), m_accent, 2);
        QVERIFY(distance(image.pixelColor(r.topLeft() + QPoint(2, 2)), m_accent) > 40); // round
        const Count text = count(image, r.adjusted(6, 6, -6, -6));
        QVERIFY(text.dark > 5);
        QCOMPARE(text.light, 0);
    }

    // Checked tool buttons, flat ones included (Dolphin's view modes): chips.
    void toggledToolButtons()
    {
        auto tool = place(new QToolButton);
        tool->setText(QStringLiteral("Details"));
        tool->setToolButtonStyle(Qt::ToolButtonTextOnly);
        tool->setAutoRaise(true);
        tool->setCheckable(true);
        tool->setChecked(true);
        QVERIFY(tool->hasFocus());
        // Breeze fades out its focus tint once the chip takes over.
        QTest::qWait(500);
        const QImage image = shot();
        const QRect r = tool->geometry();
        COLOR_NEAR(image.pixelColor(r.left() + 3, r.center().y()), over(m_accent, 0.15, m_window), 3);
        QVERIFY(count(image, r.adjusted(4, 3, -4, -3), m_accent, 40).near > 10);
    }

    // p. 91: pressed, the warm dark with the amber rim.
    void pressedButtons()
    {
        auto button = place(new QPushButton(QStringLiteral("button")));
        button->setDown(true);
        const QImage image = shot();
        const QRect r = button->geometry();
        COLOR_NEAR(image.pixelColor(r.left() + 6, r.center().y()), over(m_accent, 0.12, m_window), 3);
        COLOR_NEAR(image.pixelColor(r.left() + 1, r.center().y()), m_accent, 30);
    }

    // p. 32: the default button solid amber with a dark bold label, and room
    // for the bold label.
    void defaultButton()
    {
        auto button = new QPushButton(QStringLiteral("Apply the changes"));
        button->setDefault(true);
        place(button);
        const QImage image = shot();
        const QRect r = button->geometry();
        COLOR_NEAR(image.pixelColor(r.left() + 6, r.center().y()), m_accent, 2);
        const Count text = count(image, r.adjusted(4, 4, -4, -4));
        QVERIFY2(text.dark > 30, "the label is not dark");
        QCOMPARE(text.light, 0);
        QFont bold = button->font();
        bold.setBold(true);
        QVERIFY(button->sizeHint().width() >= QFontMetrics(bold).horizontalAdvance(button->text()) + 12);
    }

    // p. 41: a destructive button (QDialogButtonBox's destructive role) in
    // dangerLabel on its own tint.
    void destructiveButton()
    {
        auto box = place(new QDialogButtonBox(QDialogButtonBox::Discard));
        QPushButton *discard = box->button(QDialogButtonBox::Discard);
        discard->setDefault(false);
        discard->setAutoDefault(false);
        const QImage image = shot();
        const QRect r = discard->geometry().translated(box->pos());
        COLOR_NEAR(image.pixelColor(r.left() + 6, r.center().y()), over(m_danger, 0.12, m_window), 3);
        QVERIFY(count(image, r.adjusted(6, 4, -6, -4), m_danger, 40).near > 10);
    }

    // p. 104 (the maintainer, 2026-12-17): buttons, fields, combo boxes and
    // spin boxes have Ember's 8 px corners, and Breeze's frame shadow and
    // focus outline follow them: in each corner nothing is drawn outside the
    // 8 px curve, while the straight edges reach to it. On a white window, so
    // Breeze's faint shadow shows.
    void eightPixelCorners_data()
    {
        QTest::addColumn<QString>("kind");
        for (const char *kind : {"button", "default", "toggled", "line edit", "focused line edit", "combo box", "editable combo box", "spin box", "tool button"}) {
            QTest::newRow(kind) << QString::fromLatin1(kind);
        }
    }
    void eightPixelCorners()
    {
        QFETCH(QString, kind);
        QWidget *widget = nullptr;
        if (kind == QLatin1String("line edit") || kind == QLatin1String("focused line edit")) {
            widget = new QLineEdit(QStringLiteral("entry"));
        } else if (kind.endsWith(QLatin1String("combo box"))) {
            auto combo = new QComboBox;
            combo->addItems({QStringLiteral("Left"), QStringLiteral("Middle")});
            combo->setEditable(kind.startsWith(QLatin1String("editable")));
            widget = combo;
        } else if (kind == QLatin1String("spin box")) {
            widget = new QSpinBox;
        } else if (kind == QLatin1String("tool button")) {
            auto tool = new QToolButton;
            tool->setText(QStringLiteral("Tool"));
            widget = tool;
        } else {
            auto button = new QPushButton(QStringLiteral("button"));
            button->setAutoDefault(false);
            button->setDefault(kind == QLatin1String("default"));
            button->setCheckable(kind == QLatin1String("toggled"));
            button->setChecked(kind == QLatin1String("toggled"));
            widget = button;
        }
        widget->setMinimumWidth(120);
        widget->setFocusPolicy(Qt::ClickFocus);
        place(widget);
        QPalette white = m_host->palette();
        white.setColor(QPalette::Window, Qt::white);
        m_host->setPalette(white);
        const bool focused = kind == QLatin1String("focused line edit");
        if (focused) {
            m_host->activateWindow();
            QVERIFY(QTest::qWaitForWindowActive(m_host.get()));
            widget->setFocus(Qt::TabFocusReason);
            QTest::qWait(400); // Breeze fades its focus outline in
        }
        const QImage image = shot();
        const QColor bg = Qt::white;
        // Anything at all: Breeze's outline on a white window is nearly white.
        auto drawn = [&](int x, int y) {
            return distance(image.pixelColor(x, y), bg) > 3;
        };

        // The frame's extent, shadow included, from the middle of each side.
        const QRect r = widget->geometry();
        const int cx = r.center().x();
        const int cy = r.center().y();
        int left = r.left() - 3, right = r.right() + 3, top = r.top() - 3, bottom = r.bottom() + 3;
        while (left < cx && !drawn(left, cy)) {
            ++left;
        }
        while (right > cx && !drawn(right, cy)) {
            --right;
        }
        while (top < cy && !drawn(cx, top)) {
            ++top;
        }
        while (bottom > cy && !drawn(cx, bottom)) {
            --bottom;
        }
        QVERIFY2(right - left > 40 && bottom - top > 15, qPrintable(QStringLiteral("frame %1,%2 to %3,%4").arg(left).arg(top).arg(right).arg(bottom)));

        // Outside the 8 px curve (by more than a pixel): nothing, frame,
        // shadow and focus outline alike. 5 px corners draw there.
        constexpr qreal Corner = 8;
        const QRectF frame(left, top, right - left + 1, bottom - top + 1);
        const QPointF centers[] = {frame.topLeft() + QPointF(Corner, Corner), frame.topRight() + QPointF(-Corner, Corner), frame.bottomLeft() + QPointF(Corner, -Corner),
                                   frame.bottomRight() + QPointF(-Corner, -Corner)};
        for (const QPointF center : centers) {
            for (int dy = -int(Corner); dy <= int(Corner); ++dy) {
                for (int dx = -int(Corner); dx <= int(Corner); ++dx) {
                    const QPointF pixel(std::floor(center.x()) + dx + 0.5, std::floor(center.y()) + dy + 0.5);
                    const bool outward = (pixel.x() - center.x()) * (center.x() - frame.center().x()) > 0
                        && (pixel.y() - center.y()) * (center.y() - frame.center().y()) > 0;
                    if (outward && QLineF(pixel, center).length() > Corner + 1.0 && frame.contains(pixel)) {
                        QVERIFY2(!drawn(int(pixel.x()), int(pixel.y())),
                                 qPrintable(QStringLiteral("drawn outside the 8 px corner at %1,%2: %3")
                                                .arg(pixel.x() - frame.left())
                                                .arg(pixel.y() - frame.top())
                                                .arg(describe(image.pixelColor(int(pixel.x()), int(pixel.y()))))));
                    }
                }
            }
        }
        // The straight edges reach the curve: rounded 8, not more.
        QVERIFY(drawn(left + int(Corner) + 1, top));
        QVERIFY(drawn(left, top + int(Corner) + 1));
        QVERIFY(drawn(right - int(Corner) - 1, top));
        if (focused) {
            // Breeze's focus outline, amber-tinted, on the same frame: along the
            // straight edge right up to the curve.
            for (const int x : {cx, left + int(Corner) + 1}) {
                const QColor c = image.pixelColor(x, top);
                QVERIFY2(c.red() - c.blue() > 30, qPrintable(describe(c)));
            }
        }
    }

    // The corners at a device pixel ratio of 2: sharp, the same shape.
    void eightPixelCornersAtTwice()
    {
        auto button = place(new QPushButton(QStringLiteral("button")));
        button->setAutoDefault(false);
        QImage image(button->size() * 2, QImage::Format_ARGB32_Premultiplied);
        image.setDevicePixelRatio(2);
        image.fill(Qt::white);
        button->render(&image, QPoint(), QRegion(), QWidget::DrawChildren);
        dump(image);
        // The frame starts a pixel in (Breeze's shadow room): its top edge is
        // drawn, and at (2.5, 2.5) the 8 px corner leaves the window white,
        // where a 5 px corner draws.
        const int middle = image.width() / 2;
        QVERIFY(distance(image.pixelColor(middle, 3), Qt::white) > 40);
        QVERIFY2(distance(image.pixelColor(5, 5), Qt::white) <= 3, qPrintable(describe(image.pixelColor(5, 5))));
        QVERIFY(distance(image.pixelColor(2 * 9, 2 * 9), Qt::white) > 40);
        // Sharp: the top edge goes from white to the frame within two device pixels.
        int edge = 0;
        while (edge < image.height() / 2 && distance(image.pixelColor(middle, edge), Qt::white) <= 3) {
            ++edge;
        }
        QVERIFY2(distance(image.pixelColor(middle, edge + 2), Qt::white) > 40, qPrintable(describe(image.pixelColor(middle, edge + 2))));
    }

    // Breeze where Ember draws nothing: a resting button, its corners aside.
    void restingButtonsAreBreezes()
    {
        if (!QApplication::style()->property("overBreeze").toBool()) {
            QSKIP("Breeze's Qt style is not installed here");
        }
        auto button = place(new QPushButton(QStringLiteral("button")));
        button->setAutoDefault(false);
        const QImage ember = shot();
        QStyle *breeze = QStyleFactory::create(QStringLiteral("Breeze"));
        button->setStyle(breeze);
        const QImage plain = shot();
        button->setStyle(nullptr);
        delete breeze;
        // The same but for the corners (Ember's 8 px against Breeze's 5): every
        // row and column away from them is Breeze's to the pixel.
        QCOMPARE(ember.size(), plain.size());
        const QRect r = button->geometry();
        for (int y = 0; y < ember.height(); ++y) {
            for (int x = 0; x < ember.width(); ++x) {
                const bool corner = (x < r.left() + 10 || x > r.right() - 10) && (y < r.top() + 10 || y > r.bottom() - 10);
                if (!corner && ember.pixel(x, y) != plain.pixel(x, y)) {
                    QFAIL(qPrintable(QStringLiteral("differs from Breeze at %1,%2").arg(x).arg(y)));
                }
            }
        }
    }

    // Qt Quick Controls (System Settings, Kirigami apps): qqc2-desktop-style
    // asks the style to draw check boxes, radios and buttons.
    void qtQuickControls()
    {
        QQmlEngine engine;
        QQmlComponent component(&engine);
        component.setData(R"(
            import QtQuick
            import QtQuick.Controls
            Window {
                width: 300; height: 200; visible: true
                color: palette.window
                Column {
                    x: 10; y: 10; spacing: 8
                    CheckBox { objectName: "check"; text: "checkbutton"; checked: true }
                    RadioButton { objectName: "radio"; text: "radiobutton"; checked: true }
                    Button { objectName: "default"; text: "Default"; Accessible.defaultButton: true }
                }
            })",
                          QUrl());
        std::unique_ptr<QObject> root(component.create());
        if (!root) {
            QSKIP(qPrintable(QStringLiteral("qqc2-desktop-style is not usable here: ") + component.errorString()));
        }
        auto window = qobject_cast<QQuickWindow *>(root.get());
        QVERIFY(window);
        auto check = window->findChild<QQuickItem *>(QStringLiteral("check"));
        // qqc2-desktop-style's indicators are its StyleItem (KQuickStyleItem).
        auto drawnByTheStyle = [](const QObject *item) {
            for (auto meta = item ? item->metaObject() : nullptr; meta; meta = meta->superClass()) {
                if (QByteArray(meta->className()).contains("StyleItem")) {
                    return true;
                }
            }
            return false;
        };
        if (!check || !drawnByTheStyle(QQmlProperty(check, QStringLiteral("indicator")).read().value<QQuickItem *>())) {
            QSKIP("Qt Quick Controls are not qqc2-desktop-style's here (QT_QUICK_CONTROLS_STYLE=org.kde.desktop)");
        }
        QVERIFY(QTest::qWaitForWindowExposed(window));
        QTest::qWait(200);
        const QImage image = window->grabWindow().convertToFormat(QImage::Format_ARGB32);
        dump(image);

        auto centerOf = [](QQuickItem *item) {
            return item->mapToScene(QPointF(item->width() / 2, item->height() / 2)).toPoint();
        };
        auto indicator = [](QQuickItem *item) {
            return QQmlProperty(item, QStringLiteral("indicator")).read().value<QQuickItem *>();
        };
        // The check box: solid amber, a dark tick, nothing light.
        const QPoint box = centerOf(indicator(check));
        COLOR_NEAR(image.pixelColor(box + QPoint(-5, -5)), m_accent, 2);
        const Count marks = count(image, QRect(box.x() - 5, box.y() - 5, 11, 11));
        QVERIFY(marks.dark > 6);
        QCOMPARE(marks.light, 0);
        // The radio: a solid dot.
        const QPoint dot = centerOf(indicator(window->findChild<QQuickItem *>(QStringLiteral("radio"))));
        for (const QPoint d : {QPoint(0, 0), QPoint(-4, 0), QPoint(4, 0)}) {
            COLOR_NEAR(image.pixelColor(dot + d), m_accent, 2);
        }
        // The default button: amber, its label dark.
        auto button = window->findChild<QQuickItem *>(QStringLiteral("default"));
        const QRect r = button->mapRectToScene(QRectF(0, 0, button->width(), button->height())).toRect();
        COLOR_NEAR(image.pixelColor(r.left() + 6, r.center().y()), m_accent, 2);
        const Count label = count(image, r.adjusted(4, 4, -4, -4));
        QVERIFY(label.dark > 20);
        QCOMPARE(label.light, 0);
    }
};

QTEST_MAIN(QtStyleTest)
#include "qt_style_test.moc"
