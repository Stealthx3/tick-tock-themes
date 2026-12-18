// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// Every slice of the home pie's levels draws Ember's own glyph, the artbook's
// (edition 5.17, pp. 18 and 19; docs/icons.md): the top level, Apps (Recent,
// All apps, Files, Internet, Office, Media, Games, Tools), Power and Settings,
// in the pie and in the clock's fan. The menu is shaped as tick-tock-home-
// search's homemenu.cpp makes it, with its icon names. The desktop theme is the
// real Breeze, dark with light as its fallback, as Plasma sets it.
//
// And a live pie follows a change of theme without a restart: the theme source
// (ticktockrc [Theme] Source) away and back, and the desktop's icon theme.

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QIcon>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

#include <memory>

using namespace Qt::StringLiterals;

namespace
{
/// How much of the item shows: its own opacity times its parents'.
qreal shownOpacity(const QQuickItem *item)
{
    qreal o = 1;
    for (; item; item = item->parentItem()) {
        o *= item->opacity();
    }
    return o;
}

/// Its pixels that are not transparent.
int inked(const QImage &image)
{
    int n = 0;
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            n += qAlpha(image.pixel(x, y)) > 40 ? 1 : 0;
        }
    }
    return n;
}

/// A ring of made-up apps, as homemenu.cpp's appItem() makes them; more than
/// eight open as a reel.
QString apps(const QString &id, const QString &label, const QString &icon, int count = 2)
{
    QStringList items;
    for (int i = 0; i < count; ++i) {
        items << uR"({"id": "app:org.example.%1%3", "label": "%2 %3", "icon": "application-x-executable", "kind": "app", "action": {"type": "launch-app", "args": {"app": "org.example.%1%3"}}})"_s
                     .arg(id, label)
                     .arg(i);
    }
    return uR"({"id": "%1", "label": "%2", "icon": "%3", "items": [%4]})"_s.arg(id, label, icon, items.join(u','));
}

QString leaf(const QString &id, const QString &label, const QString &icon)
{
    return uR"({"id": "%1", "label": "%2", "icon": "%3", "action": {"type": "t"}})"_s.arg(id, label, icon);
}

/// The home menu as homemenu.cpp makes it, its icons by name.
QString homeMenu()
{
    const QStringList appsLevel{
        apps(u"recent"_s, u"Recent"_s, u"tt-recent"_s),
        apps(u"all"_s, u"All apps"_s, u"tt-apps"_s, 12),
        uR"({"id": "files", "label": "Files", "icon": "tt-files", "action": {"type": "launch-app", "args": {"app": "org.example.files"}}})"_s,
        apps(u"internet"_s, u"Internet"_s, u"tt-web"_s),
        apps(u"office"_s, u"Office"_s, u"tt-office"_s),
        apps(u"media"_s, u"Media"_s, u"tt-play"_s),
        apps(u"games"_s, u"Games"_s, u"tt-gamepad"_s),
        apps(u"tools"_s, u"Tools"_s, u"tt-tools"_s),
    };
    const QStringList power{
        leaf(u"lock"_s, u"Lock"_s, u"tt-lockscreen"_s),     leaf(u"logout"_s, u"Log out"_s, u"tt-logout"_s),
        leaf(u"sleep"_s, u"Sleep"_s, u"tt-sleep"_s),         leaf(u"hibernate"_s, u"Hibernate"_s, u"tt-hibernate"_s),
        leaf(u"restart"_s, u"Restart"_s, u"tt-restart"_s),   leaf(u"shutdown"_s, u"Shut down"_s, u"tt-power"_s),
    };
    const QStringList settings{
        leaf(u"network"_s, u"Network"_s, u"tt-wifi"_s),       leaf(u"display"_s, u"Display"_s, u"tt-tv"_s),
        leaf(u"sound"_s, u"Sound"_s, u"tt-volume"_s),         leaf(u"appearance"_s, u"Appearance"_s, u"tt-brush"_s),
        leaf(u"input"_s, u"Input"_s, u"tt-keyboard"_s),       leaf(u"shell"_s, u"Shell"_s, u"tt-home"_s),
        leaf(u"allsettings"_s, u"All settings"_s, u"tt-settings"_s),
    };
    const QStringList root{
        uR"({"id": "apps", "label": "Apps", "icon": "tt-apps", "items": [%1]})"_s.arg(appsLevel.join(u','))
        , leaf(u"windows"_s, u"Windows"_s, u"tt-windows"_s)
        , leaf(u"context"_s, u"Context"_s, u"tt-context"_s)
        , leaf(u"table"_s, u"Table"_s, u"tt-table"_s)
        , uR"({"id": "power", "label": "Power actions", "icon": "tt-power", "items": [%1]})"_s.arg(power.join(u','))
        , uR"({"id": "settings", "label": "Settings", "icon": "tt-settings", "items": [%1]})"_s.arg(settings.join(u','))
        , leaf(u"music"_s, u"Music"_s, u"tt-music"_s)
        , leaf(u"favorites"_s, u"Favorites"_s, u"tt-favorite"_s)
    };
    return uR"({"format": "org.ticktock.menu", "version": 2, "menu": {"id": "home", "label": "Home", "items": [%1]}})"_s.arg(root.join(u','));
}

/// A file in the test's home.
void write(const QString &path, const QByteArray &text)
{
    QDir().mkpath(QFileInfo(path).path());
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
    file.write(text);
}
} // namespace

class HomeLevelIconsTest : public QObject
{
    Q_OBJECT

    QQmlEngine m_engine;
    std::unique_ptr<QQuickWindow> m_window;
    QObject *m_pie = nullptr;
    QQuickItem *m_view = nullptr;

    static QQuickItem *find(QQuickItem *root, const QString &name)
    {
        if (root->objectName() == name) {
            return root;
        }
        for (QQuickItem *child : root->childItems()) {
            if (QQuickItem *found = find(child, name)) {
                return found;
            }
        }
        return nullptr;
    }
    int depth() const
    {
        return m_pie->property("levels").toList().size();
    }

    /// Each slice of the open level whose icon is not drawn, and why.
    QStringList undrawn()
    {
        const QVariantList levels = m_pie->property("levels").toList();
        const int n = levels.size() - 1;
        const QVariantList slices = levels.value(n).toMap().value(u"slices"_s).toList();
        QQuickItem *level = find(m_view, u"level-%1"_s.arg(n));
        if (!level) {
            return {u"level %1 is not drawn"_s.arg(n)};
        }
        QStringList missing;
        for (int i = 0; i < slices.size(); ++i) {
            const QVariantMap slice = slices.at(i).toMap();
            QQuickItem *item = find(level, u"slice-%1-%2"_s.arg(n).arg(i));
            QQuickItem *mark = item ? find(item, u"mark"_s) : nullptr;
            QQuickItem *icon = mark ? find(mark, u"icon"_s) : nullptr;
            QString why;
            if (!slice.value(u"icon"_s).toString().startsWith(u"tt-"_s)) {
                why = u"not one of Ember's glyphs"_s;
            } else if (!icon) {
                why = u"no icon item"_s;
            } else {
                QImage picture;
                QMetaObject::invokeMethod(icon, "picture", Q_RETURN_ARG(QImage, picture));
                if (!icon->property("valid").toBool()) {
                    why = u"not found in the icon themes"_s;
                } else if (!icon->isVisible()) {
                    why = u"hidden"_s;
                } else if (icon->width() < 4 || icon->height() < 4) {
                    why = u"%1 by %2 px"_s.arg(icon->width()).arg(icon->height());
                } else if (shownOpacity(icon) < 0.9) {
                    why = u"opacity %1"_s.arg(shownOpacity(icon));
                } else if (inked(picture) < 20) {
                    why = u"an empty picture"_s;
                }
            }
            if (!why.isEmpty()) {
                missing << u"%1 (%2): %3"_s.arg(slice.value(u"label"_s).toString(), slice.value(u"icon"_s).toString(), why);
            }
        }
        return missing;
    }
    void picture(const QString &name)
    {
        if (const QString dir = qEnvironmentVariable("TICKTOCK_TEST_PICTURES"); !dir.isEmpty()) {
            m_window->grabWindow().save(dir + u"/home-"_s + name + u".png"_s);
        }
    }
    void allDrawn(const QString &name)
    {
        QStringList missing;
        QTRY_VERIFY2_WITH_TIMEOUT((missing = undrawn()).isEmpty(), qPrintable(name + u": "_s + missing.join(u"; "_s)), 3000);
    }
    /// Opens the root's submenu at `index` and checks its icons.
    void checkLevel(int index, const QString &name)
    {
        QMetaObject::invokeMethod(m_pie, "chooseItem", Q_ARG(int, index));
        QTRY_COMPARE(depth(), 2);
        allDrawn(name);
        picture(name);
    }

    /// The slice of the open level labelled `label`.
    int sliceOf(const QString &label) const
    {
        const QVariantList levels = m_pie->property("levels").toList();
        const QVariantList slices = levels.value(levels.size() - 1).toMap().value(u"slices"_s).toList();
        for (int i = 0; i < slices.size(); ++i) {
            if (slices.at(i).toMap().value(u"label"_s).toString() == label) {
                return i;
            }
        }
        return -1;
    }
    /// The icon item of slice `i` of the open level, and what it shows.
    QQuickItem *iconOf(int i)
    {
        const int n = depth() - 1;
        QQuickItem *level = find(m_view, u"level-%1"_s.arg(n));
        QQuickItem *item = level ? find(level, u"slice-%1-%2"_s.arg(n).arg(i)) : nullptr;
        QQuickItem *mark = item ? find(item, u"mark"_s) : nullptr;
        return mark ? find(mark, u"icon"_s) : nullptr;
    }
    static QImage pictureOf(QQuickItem *icon)
    {
        QImage picture;
        if (icon) {
            QMetaObject::invokeMethod(icon, "picture", Q_RETURN_ARG(QImage, picture));
        }
        return picture;
    }
    static QString config(const QString &file)
    {
        return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + u'/' + file;
    }
    /// An icon theme of one icon, `x-ticktock-probe`, drawn as `drawing`.
    static void probeTheme(const QString &name, const QByteArray &drawing)
    {
        const QString theme = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + u"/icons/"_s + name;
        write(theme + u"/index.theme"_s,
              "[Icon Theme]\nName=" + name.toUtf8() + "\nInherits=hicolor\nDirectories=actions/scalable\n\n[actions/scalable]\nSize=24\nType=Scalable\nContext=Actions\n");
        write(theme + u"/actions/scalable/x-ticktock-probe.svg"_s,
              "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"24\" height=\"24\" viewBox=\"0 0 24 24\">" + drawing + "</svg>\n");
    }

private Q_SLOTS:
    void initTestCase()
    {
        // Two icon themes to switch between, as Plasma does when the person
        // picks another icon theme (or another global theme).
        probeTheme(u"ticktock-probe-square"_s, "<rect x=\"3\" y=\"3\" width=\"18\" height=\"18\"/>");
        probeTheme(u"ticktock-probe-dot"_s, "<circle cx=\"12\" cy=\"12\" r=\"4\"/>");
        // The offscreen platform has no theme search paths of its own: the
        // XDG data folders' icons, as Plasma's platform theme has them.
        QIcon::setThemeSearchPaths(QStandardPaths::locateAll(QStandardPaths::GenericDataLocation, u"icons"_s, QStandardPaths::LocateDirectory));
        QIcon::setThemeName(u"breeze-dark"_s);
        QIcon::setFallbackThemeName(u"breeze"_s);
        for (const char *name : {"applications-internet", "applications-office", "tt-web", "tt-office", "tt-tools", "tt-lockscreen", "tt-recent", "tt-files", "tt-apps"}) {
            if (!QIcon::hasThemeIcon(QString::fromLatin1(name))) {
                QSKIP(qPrintable(u"%1 is not in the icon themes here: Breeze's icons (breeze-icons) are needed"_s.arg(QString::fromLatin1(name))));
            }
        }
        m_engine.addImportPath(QStringLiteral(QML_IMPORT_DIR));
        QObject *active = m_engine.singletonInstance<QObject *>("org.ticktock.themes", "ActiveTheme");
        QVERIFY(active);
        QCOMPARE(active->property("appIcons").toString(), u"org.ticktock.ember"_s);
    }

    void init()
    {
        QQmlComponent c(&m_engine);
        // As the home pie's window has it (tick-tock-home-search Home.qml):
        // the controls' host draws reels, through the morph. The clock's fan
        // as The Timepiece opens it (tick-tock-timepiece Timepiece.qml): a
        // hubless half fan from the clock at the bottom edge, reaching in
        // under it, its submenus clear of the clock and its band.
        c.setData(R"(
            import QtQuick
            import org.ticktock.pieengine
            import org.ticktock.themes
            Window {
                width: 1000; height: 800; visible: true; color: "#1d2127"
                property alias pie: pie
                property alias view: view
                property bool clock: false
                function summon(json) {
                    return pie.summonJson(json, 500, 400, PieController.NodeChain, true, false);
                }
                function summonFan(json) {
                    clock = true;
                    return pie.summonFanJson(json, 500, 760, PieController.EdgeFan, 270, true, -1, PieController.NodeChain, true, false, "",
                                             44, true, Qt.rect(330, 716, 340, 84));
                }
                PieController { id: pie; rememberZoom: false; controlsAvailable: true; controlMorph: true; screen: Qt.rect(0, 0, 1000, 800) }
                PieView { id: view; anchors.fill: parent; controller: pie; look: ActiveTheme.look; soundMuted: true }
                // Where the clock is, for the pictures.
                Rectangle {
                    visible: clock; x: 330; y: 736; width: 340; height: 48; radius: 24
                    color: "#14181f"; border.color: "#2c323c"
                }
                Rectangle {
                    visible: clock; x: 456; y: 716; width: 88; height: 88; radius: 44
                    color: "#14181f"; border.color: "#f5b041"; border.width: 2
                }
            })",
                  QUrl(u"qrc:/homelevelicons"_s));
        m_window.reset(qobject_cast<QQuickWindow *>(c.create()));
        QVERIFY2(m_window, qPrintable(c.errorString()));
        m_pie = m_window->property("pie").value<QObject *>();
        m_view = m_window->property("view").value<QQuickItem *>();
        QVariant ok;
        const QByteArray test(QTest::currentTestFunction());
        const bool fan = test.startsWith("clockFan");
        // A slice from the desktop's icon theme, beside one of Ember's.
        const QString probe = uR"({"format": "org.ticktock.menu", "version": 2, "menu": {"id": "probe", "label": "Probe", "items": [%1, %2]}})"_s.arg(
            leaf(u"a"_s, u"Probe"_s, u"x-ticktock-probe"_s), leaf(u"b"_s, u"Office"_s, u"tt-office"_s));
        if (test == "theOpenPieFollowsTheDesktopsIconTheme") {
            QIcon::setThemeName(u"ticktock-probe-square"_s);
        }
        QMetaObject::invokeMethod(m_window.get(), fan ? "summonFan" : "summon", Q_RETURN_ARG(QVariant, ok),
                                  Q_ARG(QVariant, test == "theOpenPieFollowsTheDesktopsIconTheme" ? probe : homeMenu()));
        QVERIFY2(ok.toBool(), qPrintable(m_pie->property("lastError").toString()));
    }
    void cleanup()
    {
        m_window.reset();
        QFile::remove(config(u"ticktockrc"_s));
        QIcon::setThemeName(u"breeze-dark"_s);
    }

    void theTopLevelDrawsEveryIcon()
    {
        allDrawn(u"top"_s);
        picture(u"top"_s);
    }
    void appsDrawsEveryIcon()
    {
        allDrawn(u"top"_s);
        checkLevel(0, u"apps"_s);
    }
    void powerDrawsEveryIcon()
    {
        allDrawn(u"top"_s);
        checkLevel(4, u"power"_s);
    }
    void settingsDrawsEveryIcon()
    {
        allDrawn(u"top"_s);
        checkLevel(5, u"settings"_s);
    }
    // The clock's fan is the same home menu (rule 4.2): its Apps level too.
    void clockFanDrawsEveryIcon()
    {
        allDrawn(u"clockfan-top"_s);
        picture(u"clockfan-top"_s);
        checkLevel(0, u"clockfan-apps"_s);
    }
    // All apps opens as a reel (more than eight); Back comes to Apps again.
    void appsDrawsEveryIconBackFromAllApps()
    {
        allDrawn(u"top"_s);
        checkLevel(0, u"apps"_s);
        QMetaObject::invokeMethod(m_pie, "chooseItem", Q_ARG(int, 1));
        QTRY_COMPARE(depth(), 3);
        QTest::qWait(300);
        QMetaObject::invokeMethod(m_pie, "controlReady");
        QTest::qWait(500);
        QMetaObject::invokeMethod(m_pie, "settleControl");
        QTest::qWait(200);
        QMetaObject::invokeMethod(m_pie, "back");
        QTRY_COMPARE(depth(), 2);
        allDrawn(u"apps-back"_s);
        picture(u"apps-back"_s);
    }
    // Back to the top level, and Apps again.
    void appsDrawsEveryIconTheSecondTime()
    {
        allDrawn(u"top"_s);
        checkLevel(0, u"apps"_s);
        QMetaObject::invokeMethod(m_pie, "back");
        QTRY_COMPARE(depth(), 1);
        allDrawn(u"top-back"_s);
        checkLevel(0, u"apps-again"_s);
    }

    // With Apps open, the theme source goes to Plasma's and back: the open
    // pie's icons follow each time, without opening it again.
    void theOpenPieFollowsTheThemeSource()
    {
        if (!HAVE_KCONFIG) {
            QSKIP("ThemeSettings reads ticktockrc with KConfig, not in this build");
        }
        checkLevel(0, u"apps"_s);
        QQuickItem *office = iconOf(sliceOf(u"Office"_s));
        QVERIFY(office);
        QCOMPARE(office->property("resolvedName").toString(), u"tt-office"_s);
        const QImage ember = pictureOf(office);
        write(config(u"ticktockrc"_s), "[Theme]\nSource=plasma\n");
        QTRY_COMPARE_WITH_TIMEOUT(office->property("resolvedName").toString(), u"applications-office"_s, 5000);
        QTRY_VERIFY_WITH_TIMEOUT(inked(pictureOf(office)) > 20 && pictureOf(office) != ember, 3000);
        write(config(u"ticktockrc"_s), "[Theme]\nSource=ticktock\n");
        QTRY_COMPARE_WITH_TIMEOUT(office->property("resolvedName").toString(), u"tt-office"_s, 5000);
        QTRY_VERIFY_WITH_TIMEOUT(pictureOf(office) == ember, 3000);
        allDrawn(u"apps-source-back"_s);
    }

    // Plasma switches icon themes under an open pie (System Settings, or a
    // global theme): an icon from the desktop's theme follows at once.
    void theOpenPieFollowsTheDesktopsIconTheme()
    {
        QTRY_VERIFY(iconOf(sliceOf(u"Probe"_s)) && inked(pictureOf(iconOf(sliceOf(u"Probe"_s)))) > 20);
        QQuickItem *probe = iconOf(sliceOf(u"Probe"_s));
        const QImage square = pictureOf(probe);
        // As Plasma's platform theme does: the new name, then ThemeChange to the windows.
        QIcon::setThemeName(u"ticktock-probe-dot"_s);
        QEvent change(QEvent::ThemeChange);
        QCoreApplication::sendEvent(m_window.get(), &change);
        QTRY_VERIFY_WITH_TIMEOUT(inked(pictureOf(probe)) > 20 && inked(pictureOf(probe)) < inked(square) / 2, 3000);
    }
};

int main(int argc, char **argv)
{
    // Qt and KDE read these once: set before either is asked. The build's
    // icons (Ember's tt- icons in hicolor, its app icon theme) come first,
    // then the system's (Breeze).
    QTemporaryDir dir;
    qputenv("XDG_CONFIG_HOME", QFile::encodeName(dir.path() + QStringLiteral("/config")));
    qputenv("XDG_DATA_HOME", QFile::encodeName(dir.path() + QStringLiteral("/data")));
    const QByteArray system = qEnvironmentVariableIsEmpty("XDG_DATA_DIRS") ? QByteArray("/usr/local/share:/usr/share") : qgetenv("XDG_DATA_DIRS");
    const QByteArray dirs = QFileInfo(QStringLiteral(ICONS_DIR)).path().toLocal8Bit() + QByteArray(":") + system;
    qputenv("XDG_DATA_DIRS", dirs);
    QGuiApplication app(argc, argv);
    HomeLevelIconsTest test;
    return QTest::qExec(&test, argc, argv);
}
#include "home_level_icons_test.moc"
