// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// Ember's app icons (docs/app-icons.md): the icon theme
// org.ticktock.ember and ThemeIcon, which draws an app with the active theme's
// icon whatever the desktop's icon theme is: an app with a drawing of its own
// always, a kind's drawing for the person's default app of the kind. Every
// other app shows its own icon, and so do all with Ember's switched off. The
// apps here are made up, with a mimeapps.list of the test's own.

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QGuiApplication>
#include <QIcon>
#include <QPainter>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickPaintedItem>
#include <QRegularExpression>
#include <QScopeGuard>
#include <QSettings>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QtMath>

#include <cmath>

class AppIconsTest : public QObject
{
    Q_OBJECT

    QTemporaryDir &m_dir;
    QQmlEngine *m_engine = nullptr;
    QObject *m_active = nullptr;
public:
    explicit AppIconsTest(QTemporaryDir &dir)
        : m_dir(dir)
    {
    }

private:
    const QString m_theme = QStringLiteral(ICONS_DIR "/org.ticktock.ember/");

    QString path(const QString &name) const
    {
        return m_dir.path() + QLatin1Char('/') + name;
    }
    void write(const QString &name, const QByteArray &text)
    {
        QVERIFY(QDir().mkpath(QFileInfo(path(name)).path()));
        QFile file(path(name));
        QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
        file.write(text);
    }
    /// An app's own icon: a plain square in two colors, so never taken for a mask.
    void app(const QString &id, const QString &icon = {})
    {
        write(QStringLiteral("data/applications/%1.desktop").arg(id),
              "[Desktop Entry]\nType=Application\nName=Example\nIcon=" + (icon.isEmpty() ? id : icon).toUtf8() + "\n[Desktop Action new]\nIcon=no\n");
    }
    void ownIcon(const QString &name)
    {
        QVERIFY(QDir().mkpath(QFileInfo(path(name)).path()));
        QImage image(64, 64, QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::blue);
        QPainter(&image).fillRect(16, 16, 32, 32, Qt::red);
        QVERIFY(image.save(path(name)));
    }
    /// Written as any editor would; the icons follow the file.
    void setAppIcons(bool on)
    {
        write(QStringLiteral("config/ticktockrc"), on ? "" : "[Theme]\nAppIcons=false\n");
    }

    /// What ThemeIcon draws at 48 px in green; null when it has no icon.
    QImage drawn(const QString &name, const QString &app = {})
    {
        QQmlComponent component(m_engine);
        component.setData("import org.ticktock.themes\nThemeIcon { width: 48; height: 48; color: \"#00ff00\" }", QUrl(QStringLiteral("file:///icon.qml")));
        QScopedPointer<QObject> object(component.create());
        auto *item = qobject_cast<QQuickPaintedItem *>(object.data());
        if (!item) {
            qWarning() << component.errors();
            return {};
        }
        item->setProperty("app", app);
        item->setProperty("name", name);
        if (!item->property("valid").toBool())
            return {};
        QImage image(48, 48, QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::transparent);
        QPainter painter(&image);
        item->paint(&painter);
        return image;
    }
    enum Kind { None, Glyph, Own };
    /// A glyph is all in the color asked for; the test's own icons are blue and red.
    static Kind kind(const QImage &image)
    {
        int green = 0, other = 0;
        for (int y = 0; y < image.height(); ++y) {
            for (int x = 0; x < image.width(); ++x) {
                const QColor c = image.pixelColor(x, y);
                if (c.alpha() < 40)
                    continue;
                (c.red() < 20 && c.blue() < 20 ? green : other)++;
            }
        }
        return other > 0 ? Own : green > 20 ? Glyph : None;
    }

private Q_SLOTS:
    void initTestCase()
    {
        QVERIFY(m_dir.isValid());
        // The desktop's icon theme: "plain", with own icons for three apps.
        for (const char *name : {"vlc", "some.game", "kate", "example-browser", "org.example.Browser", "example-terminal", "utilities-terminal", "example-mail", "example-sketch"})
            ownIcon(QStringLiteral("data/icons/plain/apps/64/%1.png").arg(QLatin1String(name)));
        write(QStringLiteral("data/icons/plain/index.theme"),
              "[Icon Theme]\nName=Plain\nInherits=hicolor\nDirectories=apps/64\n\n[apps/64]\nSize=64\nContext=Applications\nType=Fixed\n");
        app(QStringLiteral("example-browser"));
        app(QStringLiteral("org.example.Browser"));
        app(QStringLiteral("example-terminal"));
        app(QStringLiteral("org.kde.konsole"), QStringLiteral("utilities-terminal"));
        app(QStringLiteral("vlc"));
        // The person's own additions to Ember's icons.
        write(QStringLiteral("data/icons/org.ticktock.ember/apps/scalable/example-sketch.svg"),
              "<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 24 24\"><circle cx=\"12\" cy=\"12\" r=\"8\" fill=\"none\" stroke=\"currentColor\" stroke-width=\"2\"/></svg>");
        ownIcon(QStringLiteral("data/icons/org.ticktock.ember/apps/scalable/example-picture.png"));
        QIcon::setThemeSearchPaths({path(QStringLiteral("data/icons"))});
        QIcon::setThemeName(QStringLiteral("plain"));
        m_engine = new QQmlEngine(this);
        m_engine->addImportPath(QStringLiteral(QML_IMPORT_DIR));
        m_active = m_engine->singletonInstance<QObject *>("org.ticktock.themes", "ActiveTheme");
        QVERIFY(m_active);
        QCOMPARE(m_active->property("appIcons").toString(), QStringLiteral("org.ticktock.ember"));
    }

    // Every name in the list has a drawing, and it is drawn, in one color; the
    // names a kind shares with an app of that kind wait for the default app.
    void everyNameDraws()
    {
        QFile list(QStringLiteral(ALIASES));
        QVERIFY(list.open(QIODevice::ReadOnly));
        int apps = 0, kinds = 0;
        while (!list.atEnd()) {
            const QString line = QString::fromUtf8(list.readLine()).trimmed();
            if (line.startsWith(QLatin1Char('#')))
                continue;
            const QString file = line.section(QLatin1Char('\t'), 0, 0);
            QVERIFY2(QFile::exists(m_theme + file + QStringLiteral(".svg")), qPrintable(file));
            const QString name = file.section(QLatin1Char('/'), -1);
            if (file.startsWith(QLatin1String("kinds/"))) {
                ++kinds;
            } else if (name != QLatin1String("utilities-terminal") && name != QLatin1String("system-file-manager")) {
                QVERIFY2(kind(drawn(name)) == Glyph, qPrintable(name));
                ++apps;
            }
        }
        QVERIFY(apps >= 200);
        QCOMPARE(kinds, 13);
    }

    // As KDE recolors icons: one color, currentColor on its stylesheet class;
    // and nothing that depends on the machine (a font).
    void theDrawingsFollowTheColorScheme()
    {
        const QSettings index(m_theme + QStringLiteral("index.theme"), QSettings::IniFormat);
        QVERIFY(index.value(QStringLiteral("Icon Theme/FollowsColorScheme")).toBool());
        QCOMPARE(index.value(QStringLiteral("Icon Theme/Inherits")).toStringList().value(0), QStringLiteral("breeze-dark"));
        QDirIterator it(m_theme + QStringLiteral("glyphs"), {QStringLiteral("*.svg")});
        int files = 0;
        while (it.hasNext()) {
            QFile file(it.next());
            QVERIFY(file.open(QIODevice::ReadOnly));
            QString svg = QString::fromUtf8(file.readAll());
            QVERIFY2(svg.contains(QLatin1String("id=\"current-color-scheme\"")) && svg.contains(QLatin1String("class=\"ColorScheme-Text\"")), qPrintable(it.fileName()));
            svg.remove(QRegularExpression(QStringLiteral("<style.*</style>")));
            QVERIFY2(!svg.contains(QLatin1String("<text")) && !svg.contains(QLatin1Char('#')), qPrintable(it.fileName()));
            ++files;
        }
        QVERIFY(files >= 100);
    }

    // The gap between a badge and its glyph is a hole, not a painted disc.
    void theBadgeIsCutOut()
    {
        const QImage image = QIcon(m_theme + QStringLiteral("glyphs/kdesystemsettings.svg")).pixmap(QSize(240, 240), 1.0).toImage();
        QCOMPARE(image.width(), 240);
        // The disc is 6.6 of the grid's 24 round (18.5, 18.5); the gear in it
        // ends at 3.4 and its stroke at 4.2, so 5.5 is clear all the way round.
        int seen = 0;
        for (int a = 0; a < 360; a += 5) {
            const QPointF at = QPointF(18.5, 18.5) + 5.4 * QPointF(std::cos(qDegreesToRadians(double(a))), std::sin(qDegreesToRadians(double(a))));
            if (at.x() >= 24 || at.y() >= 24)
                continue;
            QVERIFY2(image.pixelColor((at * 10).toPoint()).alpha() < 10, qPrintable(QString::number(a)));
            ++seen;
        }
        QVERIFY(seen > 40);
        QVERIFY(image.pixelColor(30, 100).alpha() > 200); // the monitor's left edge is there
    }

    // Ember's glyph whatever the desktop's icon theme says; an app without one
    // keeps its own icon (live walk LW-23), and so does everything that is not
    // an app.
    void theThemesIconWinsWhereThereIsOne()
    {
        QCOMPARE(kind(drawn(QStringLiteral("vlc"))), Glyph);
        QCOMPARE(kind(drawn(QStringLiteral("some.game"))), Own);
        QVERIFY(drawn(QStringLiteral("no.such.app")).isNull());
    }

    // Names other things use are not claimed; the app is found by its id. And
    // of two apps with one icon name, the id tells which.
    void commonNamesAreLeftAlone()
    {
        for (const char *name : {"dialog-information", "printer", "input-keyboard", "applications-other", "preferences-system-bluetooth", "info"})
            QVERIFY2(!QFile::exists(m_theme + QStringLiteral("apps/scalable/%1.svg").arg(QLatin1String(name))), name);
        QCOMPARE(kind(drawn(QStringLiteral("printer"), QStringLiteral("system-config-printer"))), Glyph);
        QCOMPARE(kind(drawn(QStringLiteral("input-keyboard"), QStringLiteral("im-config.desktop"))), Glyph);
        const QImage app = drawn(QStringLiteral("kdeconnect"));
        const QImage sms = drawn(QStringLiteral("kdeconnect"), QStringLiteral("org.kde.kdeconnect.sms"));
        QCOMPARE(kind(sms), Glyph);
        QVERIFY(app != sms);
    }

    // A kind's drawing is the default app's of that kind, and follows a change
    // at once; the other apps of the kind keep their own icon. No default: none
    // has it. A default app with a drawing of its own keeps that one.
    void aKindsIconIsTheDefaultApps()
    {
        const auto handlers = [this](const QByteArray &lines) {
            write(QStringLiteral("config/mimeapps.list"), "[Added Associations]\nx-scheme-handler/https=vlc.desktop;\n\n[Default Applications]\n" + lines);
        };
        const QString one = QStringLiteral("example-browser"), two = QStringLiteral("org.example.Browser");
        QCOMPARE(kind(drawn(one)), Own);
        QCOMPARE(kind(drawn(two)), Own);

        handlers("x-scheme-handler/https=not.installed.desktop;example-browser.desktop;\n");
        QTRY_COMPARE(kind(drawn(one)), Glyph);
        QCOMPARE(kind(drawn(two)), Own);
        QCOMPARE(drawn(one), drawn(QStringLiteral("internet-web-browser")));
        // The same by its id, and an app that only borrows the icon's name is
        // not the browser.
        QCOMPARE(kind(drawn(QString(), one + QStringLiteral(".desktop"))), Glyph);
        QCOMPARE(kind(drawn(one, QStringLiteral("example-other"))), Own);

        handlers("x-scheme-handler/https=org.example.Browser.desktop\n");
        QTRY_COMPARE(kind(drawn(two)), Glyph);
        QCOMPARE(kind(drawn(one)), Own);

        // VLC as the video player draws VLC's cone, not the kind's.
        const QImage cone = drawn(QStringLiteral("vlc"));
        handlers("video/mp4=vlc.desktop\n");
        QTRY_COMPARE(kind(drawn(two)), Own); // the browser has no default now
        QCOMPARE(drawn(QStringLiteral("vlc")), cone);
        handlers("");
    }

    // The terminal is in kdeglobals, and Konsole where nothing is set. Its icon
    // name is also the kind's, so it draws the kind's only as the default.
    void theDefaultTerminal()
    {
        const QString konsole = QStringLiteral("utilities-terminal"), other = QStringLiteral("example-terminal");
        QCOMPARE(kind(drawn(konsole)), Glyph);
        QCOMPARE(kind(drawn(other)), Own);
        write(QStringLiteral("config/kdeglobals"), "[General]\nTerminalApplication[$e]=example-terminal --wait\nTerminalService=example-terminal.desktop\n");
        QTRY_COMPARE(kind(drawn(other)), Glyph);
        QCOMPARE(kind(drawn(konsole)), Own);
        QFile::remove(path(QStringLiteral("config/kdeglobals")));
        QTRY_COMPARE(kind(drawn(konsole)), Glyph);
    }

    // Icons of one's own in ~/.local/share/icons/org.ticktock.ember count as
    // Ember's: one that follows the text color is drawn in it, any other
    // picture as it is.
    void iconsOfOnesOwn()
    {
        QCOMPARE(kind(drawn(QStringLiteral("example-sketch"))), Glyph);
        QCOMPARE(kind(drawn(QStringLiteral("example-picture"))), Own);
    }

    // Snaps and AppImages name their icon by its path: found through the app's
    // desktop file. A picture nobody's desktop file names is drawn as it is.
    void anIconGivenAsAPathIsFound()
    {
        ownIcon(QStringLiteral("apps/rgb-lights.png"));
        ownIcon(QStringLiteral("Pictures/vlc.png"));
        write(QStringLiteral("data/applications/openrgb.desktop"),
              "[Desktop Entry]\nType=Application\nName=OpenRGB\nIcon=" + path(QStringLiteral("apps/rgb-lights.png")).toUtf8() + "\n[Desktop Action x]\nIcon=no\n");
        QCOMPARE(kind(drawn(path(QStringLiteral("apps/rgb-lights.png")))), Glyph);
        QCOMPARE(kind(drawn(QStringLiteral("file://") + path(QStringLiteral("apps/rgb-lights.png")))), Glyph);
        QCOMPARE(kind(drawn(path(QStringLiteral("Pictures/vlc.png")))), Own);
        QCOMPARE(kind(drawn(QStringLiteral("/snap/vlc/current/usr/share/vlc/icon-128.png"))), Glyph);
    }

    // [Theme] AppIcons=false: the apps' own icons, live, and also where Ember's
    // icon theme is the desktop's.
    void thePersonCanHaveTheAppsOwnIcons()
    {
        if (!HAVE_KCONFIG)
            QSKIP("ThemeSettings reads ticktockrc with KConfig, not in this build");
        auto restore = qScopeGuard([this] {
            QIcon::setThemeSearchPaths({path(QStringLiteral("data/icons"))});
            QIcon::setThemeName(QStringLiteral("plain"));
            setAppIcons(true);
        });
        QTRY_COMPARE(kind(drawn(QStringLiteral("kate"))), Glyph);
        setAppIcons(false);
        QTRY_COMPARE(kind(drawn(QStringLiteral("kate"))), Own);

        ownIcon(QStringLiteral("data/icons/hicolor/64x64/apps/kate.png"));
        write(QStringLiteral("data/icons/hicolor/index.theme"),
              "[Icon Theme]\nName=Hicolor\nDirectories=64x64/apps\n\n[64x64/apps]\nSize=64\nContext=Applications\nType=Fixed\n");
        QIcon::setThemeSearchPaths({QStringLiteral(ICONS_DIR), path(QStringLiteral("data/icons"))});
        QIcon::setThemeName(QStringLiteral("org.ticktock.ember"));
        QVERIFY(QIcon::hasThemeIcon(QStringLiteral("kate")));
        QTRY_COMPARE(kind(drawn(QStringLiteral("kate"))), Own);
        setAppIcons(true);
        QTRY_COMPARE(kind(drawn(QStringLiteral("kate"))), Glyph);
    }

    // With the "plasma" theme source, and with a theme that brings no icons,
    // apps look as the desktop's icon theme draws them.
    void onlyTheThemesThatBringIcons()
    {
        m_active->setProperty("themeSource", QStringLiteral("plasma"));
        QCOMPARE(kind(drawn(QStringLiteral("vlc"))), Own);
        m_active->setProperty("themeSource", QStringLiteral("ticktock"));
        QCOMPARE(kind(drawn(QStringLiteral("vlc"))), Glyph);
        m_active->setProperty("source", QStringLiteral(THEMES_DIR "/petal"));
        QCOMPARE(kind(drawn(QStringLiteral("vlc"))), Own);
        m_active->setProperty("source", QString());
        QCOMPARE(kind(drawn(QStringLiteral("vlc"))), Glyph);
    }
};

int main(int argc, char **argv)
{
    // Qt and KDE read these once: set before either is asked.
    QTemporaryDir dir;
    qputenv("XDG_CONFIG_HOME", QFile::encodeName(dir.path() + QStringLiteral("/config")));
    qputenv("XDG_DATA_HOME", QFile::encodeName(dir.path() + QStringLiteral("/data")));
    qputenv("XDG_DATA_DIRS", QFileInfo(QStringLiteral(ICONS_DIR)).path().toLocal8Bit());
    QGuiApplication app(argc, argv);
    AppIconsTest test(dir);
    return QTest::qExec(&test, argc, argv);
}
#include "app_icons_test.moc"
