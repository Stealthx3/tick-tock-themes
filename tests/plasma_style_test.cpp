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

        for (const QString &frame : {QStringLiteral("dialogs/background"), 
                                     QStringLiteral("widgets/lineedit"), QStringLiteral("widgets/panel-background")}) {
            KSvg::Svg svg;
            svg.setImageSet(&style);
            svg.setImagePath(frame);
            QVERIFY2(svg.isValid(), qPrintable(frame));
            QVERIFY2(!svg.fromCurrentImageSet(), qPrintable(frame)); // Breeze's, for now
        }

        // KWin's outline (the tiling preview) is the style's own, with the
        // nine parts a frame needs.
        KSvg::Svg card;
        card.setImageSet(&style);
        card.setImagePath(QStringLiteral("widgets/background"));
        QVERIFY(card.fromCurrentImageSet());
        for (const char *part : {"topleft", "top", "topright", "left", "center", "right", "bottomleft", "bottom", "bottomright"})
            QVERIFY2(card.hasElement(QLatin1String(part)), part);
        QCOMPARE(card.elementSize(QStringLiteral("hint-top-margin")).height(), 16.0);
        QCOMPARE(card.elementSize(QStringLiteral("hint-left-margin")).width(), 16.0);
        KSvg::Svg outline;
        outline.setImageSet(&style);
        outline.setImagePath(QStringLiteral("widgets/translucentbackground"));
        QVERIFY(outline.isValid());
        QVERIFY(outline.fromCurrentImageSet());
        for (const char *part : {"topleft", "top", "topright", "left", "center", "right", "bottomleft", "bottom", "bottomright"})
            QVERIFY2(outline.hasElement(QLatin1String(part)), part);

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
