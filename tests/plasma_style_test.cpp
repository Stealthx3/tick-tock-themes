// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// The Ember Plasma style as plasmashell loads it, through KSvg
// (docs/plasma-theme.md): Ember's colors from its colors file, and Breeze's
// frames for every SVG it does not carry yet.

#include <KSvg/ImageSet>
#include <KSvg/Svg>
#include <QColor>
#include <QTest>

class PlasmaStyleTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void emberColorsOnBreezeFrames()
    {
        KSvg::ImageSet style(QStringLiteral("org.ticktock.ember"), QStringLiteral("plasma/desktoptheme"));
        QCOMPARE(style.imageSetName(), QStringLiteral("org.ticktock.ember"));
        QVERIFY(style.hasColors());

        for (const QString &frame : {QStringLiteral("dialogs/background"), QStringLiteral("widgets/background"),
                                     QStringLiteral("widgets/lineedit"), QStringLiteral("widgets/panel-background")}) {
            KSvg::Svg svg;
            svg.setImageSet(&style);
            svg.setImagePath(frame);
            QVERIFY2(svg.isValid(), qPrintable(frame));
            QVERIFY2(!svg.fromCurrentImageSet(), qPrintable(frame)); // Breeze's, for now
        }

        KSvg::Svg svg;
        svg.setImageSet(&style);
        svg.setImagePath(QStringLiteral("dialogs/background"));
        QCOMPARE(svg.color(KSvg::Svg::Text), QColor(QStringLiteral("#e9edf3")));
        QCOMPARE(svg.color(KSvg::Svg::Background), QColor(QStringLiteral("#0e1118")));
        QCOMPARE(svg.color(KSvg::Svg::Highlight), QColor(QStringLiteral("#ffb23f")));
    }
};

QTEST_MAIN(PlasmaStyleTest)
#include "plasma_style_test.moc"
