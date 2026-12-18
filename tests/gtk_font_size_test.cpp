// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// GTK's font at its exact size (gtk/follower/gtkfontsize.h): where
// kde-gtk-config wrote Plasma's general font rounded to whole points (Ember's
// Inter Medium 11.5 as 12), the follower writes 11.5, in every place
// kde-gtk-config writes it, in each place's own form; a GTK font the person
// set another way, and whole sizes, are left alone.

#include "gtkfontsize.h"

#include <KConfig>
#include <KConfigGroup>
#include <QDir>
#include <QFile>
#include <QHash>
#include <QTemporaryDir>
#include <QTest>

using namespace ticktock::themes;

namespace
{
class FakeGSettings : public GtkFontSettings
{
public:
    QHash<QString, QString> values;
    QString value(const QString &key) const override
    {
        return values.value(key);
    }
    void setValue(const QString &key, const QString &value) override
    {
        values[key] = value;
    }
};
} // namespace

class GtkFontSizeTest : public QObject
{
    Q_OBJECT

    QTemporaryDir m_dir;

    QString path(const QString &name) const
    {
        return m_dir.filePath(name);
    }
    void write(const QString &name, const QByteArray &contents)
    {
        QFile file(path(name));
        QVERIFY(QDir().mkpath(QFileInfo(file).absolutePath()));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(contents);
    }
    QByteArray read(const QString &name) const
    {
        QFile file(path(name));
        return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
    }
    QString iniFont(const QString &name) const
    {
        const KConfig ini(path(name), KConfig::SimpleConfig);
        return KConfigGroup(&ini, QStringLiteral("Settings")).readEntry("gtk-font-name", QString());
    }
    // Plasma's general font, and what kde-gtk-config 6.6 writes for it (as
    // seen in a container with the real kded): `gtk` in settings.ini, gtkrc
    // and xsettingsd, `gsettings` in gsettings.
    void kdeGtkConfigWrote(const QByteArray &font, const QByteArray &gtk, const QByteArray &gsettings, FakeGSettings &fake)
    {
        KConfig globals(path(QStringLiteral("config/kdeglobals")), KConfig::SimpleConfig);
        globals.group(QStringLiteral("General")).writeEntry("font", QString::fromLatin1(font));
        globals.sync();
        for (const char *version : {"3", "4"})
            write(QStringLiteral("config/gtk-%1.0/settings.ini").arg(QLatin1String(version)),
                  "[Settings]\ngtk-application-prefer-dark-theme=true\ngtk-font-name=" + gtk + "\ngtk-theme-name=TickTockEmber\n");
        write(QStringLiteral("home/.gtkrc-2.0"), "gtk-theme-name=\"TickTockEmber\"\ngtk-font-name=\"" + gtk + "\"\ngtk-enable-animations=1\n");
        write(QStringLiteral("config/xsettingsd/xsettingsd.conf"), "Gtk/EnableAnimations 1\nGtk/FontName \"" + gtk + "\"\nNet/ThemeName \"TickTockEmber\"\n");
        fake.values[QStringLiteral("font-name")] = QString::fromLatin1(gsettings);
        fake.values[QStringLiteral("document-font-name")] = QString::fromLatin1(gsettings);
    }

private Q_SLOTS:
    void initTestCase()
    {
        QVERIFY(m_dir.isValid());
        QVERIFY(QDir().mkpath(path(QStringLiteral("config"))));
        QVERIFY(QDir().mkpath(path(QStringLiteral("home"))));
        qputenv("XDG_CONFIG_HOME", path(QStringLiteral("config")).toLocal8Bit());
        qputenv("HOME", path(QStringLiteral("home")).toLocal8Bit());
    }

    void exact_data()
    {
        QTest::addColumn<QString>("value");
        QTest::addColumn<QString>("family");
        QTest::addColumn<double>("size");
        QTest::addColumn<QString>("expected");
        QTest::newRow("settings.ini") << "Inter, Medium 12" << "Inter" << 11.5 << "Inter, Medium 11.5";
        QTest::newRow("gsettings") << "Inter Medium 12" << "Inter" << 11.5 << "Inter Medium 11.5";
        QTest::newRow("rounded down") << "Noto Sans,  10" << "Noto Sans" << 10.25 << "Noto Sans,  10.25";
        QTest::newRow("whole size") << "Inter, Medium 12" << "Inter" << 12.0 << QString();
        QTest::newRow("another size") << "Inter, Medium 14" << "Inter" << 11.5 << QString();
        QTest::newRow("another family") << "Cantarell 12" << "Inter" << 11.5 << QString();
        QTest::newRow("already exact") << "Inter, Medium 11.5" << "Inter" << 11.5 << QString();
    }
    void exact()
    {
        QFETCH(QString, value);
        QFETCH(QString, family);
        QFETCH(double, size);
        QFETCH(QString, expected);
        QCOMPARE(GtkFontSize::exact(value, family, size), expected);
    }

    void embersFontReachesGtkExactly()
    {
        FakeGSettings gsettings;
        kdeGtkConfigWrote("Inter,11.5,-1,5,500,0,0,0,0,0,0,0,0,0,0,1", "Inter, Medium 12", "Inter Medium 12", gsettings);
        const QStringList changed = GtkFontSize(&gsettings).sync();
        QCOMPARE(changed.size(), 6);
        QCOMPARE(iniFont(QStringLiteral("config/gtk-3.0/settings.ini")), QStringLiteral("Inter, Medium 11.5"));
        QCOMPARE(iniFont(QStringLiteral("config/gtk-4.0/settings.ini")), QStringLiteral("Inter, Medium 11.5"));
        QCOMPARE(read(QStringLiteral("home/.gtkrc-2.0")),
                 QByteArray("gtk-theme-name=\"TickTockEmber\"\ngtk-font-name=\"Inter, Medium 11.5\"\ngtk-enable-animations=1\n"));
        QCOMPARE(read(QStringLiteral("config/xsettingsd/xsettingsd.conf")),
                 QByteArray("Gtk/EnableAnimations 1\nGtk/FontName \"Inter, Medium 11.5\"\nNet/ThemeName \"TickTockEmber\"\n"));
        QCOMPARE(gsettings.values.value(QStringLiteral("font-name")), QStringLiteral("Inter Medium 11.5"));
        QCOMPARE(gsettings.values.value(QStringLiteral("document-font-name")), QStringLiteral("Inter Medium 11.5"));
        // The rest of settings.ini stays.
        const KConfig ini(path(QStringLiteral("config/gtk-4.0/settings.ini")), KConfig::SimpleConfig);
        QCOMPARE(KConfigGroup(&ini, QStringLiteral("Settings")).readEntry("gtk-theme-name"), QStringLiteral("TickTockEmber"));
        // Once is enough.
        QVERIFY(GtkFontSize(&gsettings).sync().isEmpty());
    }

    void wholeSizesNeedNothing()
    {
        FakeGSettings gsettings;
        kdeGtkConfigWrote("Noto Sans,10,-1,5,400,0,0,0,0,0,0,0,0,0,0,1", "Noto Sans,  10", "Noto Sans 10", gsettings);
        QVERIFY(GtkFontSize(&gsettings).sync().isEmpty());
        QCOMPARE(iniFont(QStringLiteral("config/gtk-3.0/settings.ini")), QStringLiteral("Noto Sans,  10"));
    }

    void thePersonsOwnGtkFontStays()
    {
        FakeGSettings gsettings;
        kdeGtkConfigWrote("Inter,11.5,-1,5,500,0,0,0,0,0,0,0,0,0,0,1", "Inter, Medium 12", "Inter Medium 12", gsettings);
        // Set elsewhere afterwards (GNOME's settings, a tweak tool).
        gsettings.values[QStringLiteral("font-name")] = QStringLiteral("Cantarell 11");
        write(QStringLiteral("config/gtk-4.0/settings.ini"), "[Settings]\ngtk-font-name=Inter, Medium 13\n");
        const QStringList changed = GtkFontSize(&gsettings).sync();
        QVERIFY(!changed.contains(QStringLiteral("gsettings font-name")));
        QVERIFY(!changed.contains(QStringLiteral("gtk-4.0/settings.ini")));
        QCOMPARE(gsettings.values.value(QStringLiteral("font-name")), QStringLiteral("Cantarell 11"));
        QCOMPARE(iniFont(QStringLiteral("config/gtk-4.0/settings.ini")), QStringLiteral("Inter, Medium 13"));
        QCOMPARE(iniFont(QStringLiteral("config/gtk-3.0/settings.ini")), QStringLiteral("Inter, Medium 11.5"));
    }

    void withoutGsettingsOrFiles()
    {
        QFile::remove(path(QStringLiteral("config/gtk-3.0/settings.ini")));
        QFile::remove(path(QStringLiteral("config/gtk-4.0/settings.ini")));
        QFile::remove(path(QStringLiteral("home/.gtkrc-2.0")));
        QFile::remove(path(QStringLiteral("config/xsettingsd/xsettingsd.conf")));
        QVERIFY(GtkFontSize(nullptr).sync().isEmpty());
        QVERIFY(!QFile::exists(path(QStringLiteral("config/gtk-3.0/settings.ini"))));
    }
};

QTEST_GUILESS_MAIN(GtkFontSizeTest)
#include "gtk_font_size_test.moc"
