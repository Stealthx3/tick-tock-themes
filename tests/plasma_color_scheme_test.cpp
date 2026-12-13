// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// The generated TickTockEmber color scheme, read by KColorScheme as every KDE
// app and the Plasma style read it: Ember's tokens in their roles
// (docs/plasma-theme.md; the mapping is a placeholder, docs/status.md).

#include <KColorScheme>
#include <KConfigGroup>
#include <KSharedConfig>
#include <QColor>
#include <QFile>
#include <QTest>

class PlasmaColorSchemeTest : public QObject
{
    Q_OBJECT

    KSharedConfigPtr m_config;

    QColor background(KColorScheme::ColorSet set, KColorScheme::BackgroundRole role = KColorScheme::NormalBackground) const
    {
        return KColorScheme(QPalette::Active, set, m_config).background(role).color();
    }
    QColor foreground(KColorScheme::ColorSet set, KColorScheme::ForegroundRole role = KColorScheme::NormalText) const
    {
        return KColorScheme(QPalette::Active, set, m_config).foreground(role).color();
    }

private Q_SLOTS:
    void initTestCase()
    {
        QVERIFY2(QFile::exists(QStringLiteral(COLOR_SCHEME)), COLOR_SCHEME);
        m_config = KSharedConfig::openConfig(QStringLiteral(COLOR_SCHEME), KConfig::SimpleConfig);
    }

    void named()
    {
        const KConfigGroup general(m_config, QStringLiteral("General"));
        QCOMPARE(general.readEntry("ColorScheme"), QStringLiteral("TickTockEmber"));
        QCOMPARE(general.readEntry("Name"), QStringLiteral("Tick-Tock Ember"));
    }

    // Ember is a dark theme, and says so to every application that follows
    // the system (maintainer, 2026-12-13): the KDE platform theme
    // (QStyleHints::colorScheme), xdg-desktop-portal-kde's color-scheme and
    // kde-gtk-config's prefer-dark all call a scheme dark when its window
    // background is darker than its window text.
    void emberReadsAsDark()
    {
        const QColor bg = background(KColorScheme::Window), fg = foreground(KColorScheme::Window);
        QVERIFY2(qGray(bg.rgb()) < qGray(fg.rgb()), qPrintable(bg.name() + QStringLiteral(" over ") + fg.name()));
        QVERIFY(bg.lightnessF() < 0.5);
        QVERIFY(background(KColorScheme::View).lightnessF() < 0.5);
        QVERIFY(background(KColorScheme::Button).lightnessF() < 0.5);
        // The Plasma style carries the same colors.
        QVERIFY2(QFile::exists(QStringLiteral(PLASMA_STYLE_COLORS)), PLASMA_STYLE_COLORS);
        const KSharedConfig::Ptr style = KSharedConfig::openConfig(QStringLiteral(PLASMA_STYLE_COLORS), KConfig::SimpleConfig);
        {
            const QColor sbg = KColorScheme(QPalette::Active, KColorScheme::Window, style).background().color();
            const QColor sfg = KColorScheme(QPalette::Active, KColorScheme::Window, style).foreground().color();
            QVERIFY2(qGray(sbg.rgb()) < qGray(sfg.rgb()), qPrintable(sbg.name() + QStringLiteral(" over ") + sfg.name()));
        }
    }

    void emberTokensInTheirRoles()
    {
        // surface, label, hub, raised, accent, accentLabel (themes/ember/theme.json)
        QCOMPARE(background(KColorScheme::Window), QColor(QStringLiteral("#0e1118")));
        QCOMPARE(foreground(KColorScheme::Window), QColor(QStringLiteral("#e9edf3")));
        QCOMPARE(background(KColorScheme::View), QColor(QStringLiteral("#151a23")));
        QCOMPARE(background(KColorScheme::Button), QColor(QStringLiteral("#1d232e")));
        QCOMPARE(background(KColorScheme::Selection), QColor(QStringLiteral("#ffb23f")));
        QCOMPARE(foreground(KColorScheme::Selection), QColor(QStringLiteral("#0e1116")));
        QCOMPARE(foreground(KColorScheme::Window, KColorScheme::LinkText), QColor(QStringLiteral("#ffb23f")));
        QCOMPARE(foreground(KColorScheme::Window, KColorScheme::NegativeText), QColor(QStringLiteral("#ff8a8a")));
        QCOMPARE(KColorScheme(QPalette::Active, KColorScheme::View, m_config).decoration(KColorScheme::FocusColor).color(),
                 QColor(QStringLiteral("#ffb23f")));
    }

    void translucentTokensAreLaidOverTheirSurface()
    {
        // labelMuted #e9edf399 over the surface; link #ffb23f99 over it; fill #ffffff0b over it.
        QCOMPARE(foreground(KColorScheme::Window, KColorScheme::InactiveText), QColor(QStringLiteral("#91959b")));
        QCOMPARE(foreground(KColorScheme::Window, KColorScheme::VisitedText), QColor(QStringLiteral("#9f722f")));
        QCOMPARE(background(KColorScheme::Window, KColorScheme::AlternateBackground), QColor(QStringLiteral("#181b22")));
        // accentLabel at labelMuted's alpha over the accent
        QCOMPARE(foreground(KColorScheme::Selection, KColorScheme::InactiveText), QColor(QStringLiteral("#6e5126")));
    }
};

QTEST_MAIN(PlasmaColorSchemeTest)
#include "plasma_color_scheme_test.moc"
