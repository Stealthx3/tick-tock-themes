// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// A slice that starts an app draws that app's icon from the theme, also when
// the app borrows a name other things use (round 32, item 36: a context pie's
// Printers). The menu names the app by its desktop file id (`appId`,
// tick-tock-pie-engine#129); the look gives it to every ThemeIcon of the item:
// the slice, the icon bubble, the hub's mark and icon, a parent node. The apps
// here are made up, shaped like the cases seen: a printer app that borrows
// "printer", and an SMS app that shares its icon name with its parent app.

#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QIcon>
#include <QPainter>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QTemporaryDir>
#include <QTest>

#include <memory>

using namespace Qt::StringLiterals;

namespace
{
/// Every drawn item of a name: what a Repeater made is no child in findChild()'s sense.
void drawnIn(QQuickItem *from, const QString &name, QList<QQuickItem *> &out)
{
    for (QQuickItem *c : from->childItems()) {
        if (c->objectName() == name) {
            out << c;
        }
        drawnIn(c, name, out);
    }
}
}

class AppSliceIconsTest : public QObject
{
    Q_OBJECT

    QTemporaryDir &m_dir;
    QQmlEngine m_engine;
    std::unique_ptr<QQuickWindow> m_window;
    QObject *m_pie = nullptr;
    QQuickItem *m_view = nullptr;

public:
    explicit AppSliceIconsTest(QTemporaryDir &dir)
        : m_dir(dir)
    {
    }

private:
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
    /// An icon of the desktop's icon theme: a plain square in two colors.
    void ownIcon(const QString &name)
    {
        QVERIFY(QDir().mkpath(QFileInfo(path(name)).path()));
        QImage image(64, 64, QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::blue);
        QPainter(&image).fillRect(16, 16, 32, 32, Qt::red);
        QVERIFY(image.save(path(name)));
    }
    enum Kind { None, Glyph, Own };
    /// The theme's glyph is all in the icon's color (#00ff00 here); the
    /// desktop's icons are blue and red.
    static Kind kind(QQuickItem *icon)
    {
        icon->setProperty("color", QColor(0, 255, 0));
        QImage image;
        QMetaObject::invokeMethod(icon, "picture", Q_RETURN_ARG(QImage, image));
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
    QQuickItem *sliceIcon(const QString &label)
    {
        QList<QQuickItem *> icons;
        drawnIn(m_view, u"icon"_s, icons);
        const auto slices = m_pie->property("levels").toList().value(0).toMap().value(u"slices"_s).toList();
        for (QQuickItem *icon : std::as_const(icons)) {
            for (const QVariant &s : slices) {
                const QVariantMap m = s.toMap();
                if (m.value(u"label"_s).toString() == label && icon->property("name").toString() == m.value(u"icon"_s).toString()
                    && icon->property("app").toString() == m.value(u"appId"_s).toString()) {
                    return icon;
                }
            }
        }
        return nullptr;
    }
    QQuickItem *one(const QString &name)
    {
        QList<QQuickItem *> found;
        drawnIn(m_view, name, found);
        return found.value(0);
    }

private Q_SLOTS:
    void initTestCase()
    {
        QVERIFY(m_dir.isValid());
        // The desktop's icon theme has a printer icon of its own, which a
        // printer in a file dialog shows.
        ownIcon(u"data/icons/plain/devices/64/printer.png"_s);
        ownIcon(u"data/icons/plain/apps/64/org.example.connect.png"_s);
        write(u"data/icons/plain/index.theme"_s,
              "[Icon Theme]\nName=Plain\nInherits=hicolor\nDirectories=devices/64,apps/64\n\n[devices/64]\nSize=64\nContext=Devices\nType=Fixed\n\n"
              "[apps/64]\nSize=64\nContext=Applications\nType=Fixed\n");
        // A made-up printer app that borrows that name, and the theme's icon
        // for it (as a person adds one; docs/app-icons.md).
        write(u"data/applications/org.example.Printers.desktop"_s, "[Desktop Entry]\nType=Application\nName=Printers\nIcon=printer\nExec=true\n");
        write(u"data/icons/org.ticktock.ember/apps/scalable/org.example.Printers.svg"_s,
              "<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 24 24\"><rect x=\"4\" y=\"6\" width=\"16\" height=\"12\" fill=\"none\" stroke=\"currentColor\" stroke-width=\"2\"/></svg>");
        // Two made-up apps with one icon name, a phone link and its SMS app;
        // the theme has a drawing for the SMS app only.
        write(u"data/applications/org.example.Connect.desktop"_s, "[Desktop Entry]\nType=Application\nName=Connect\nIcon=org.example.connect\nExec=true\n");
        write(u"data/applications/org.example.Connect.sms.desktop"_s, "[Desktop Entry]\nType=Application\nName=Connect SMS\nIcon=org.example.connect\nExec=true\n");
        write(u"data/icons/org.ticktock.ember/apps/scalable/org.example.Connect.sms.svg"_s,
              "<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 24 24\"><circle cx=\"12\" cy=\"12\" r=\"7\" fill=\"none\" stroke=\"currentColor\" stroke-width=\"2\"/></svg>");
        QIcon::setThemeSearchPaths({path(u"data/icons"_s)});
        QIcon::setThemeName(u"plain"_s);
        m_engine.addImportPath(QStringLiteral(QML_IMPORT_DIR));
        // Ember, which brings app icons, is the active theme before any icon
        // is made (as in a session, where the look made it long before).
        QObject *active = m_engine.singletonInstance<QObject *>("org.ticktock.themes", "ActiveTheme");
        QVERIFY(active);
        QCOMPARE(active->property("appIcons").toString(), u"org.ticktock.ember"_s);
    }

    void init()
    {
        QQmlComponent c(&m_engine);
        c.setData(R"(
            import QtQuick
            import org.ticktock.pieengine
            import org.ticktock.themes
            Window {
                width: 700; height: 600; visible: true; color: "#26303a"
                property alias pie: pie
                property alias view: view
                property alias probe: probe
                function summon(json) {
                    return pie.summonJson(json, 350, 300, PieController.NodeChain, false, false);
                }
                PieController { id: pie; rememberZoom: false; screen: Qt.rect(0, 0, 700, 600) }
                Component { id: look; ThemedLook {} }
                // Out of sight, under the pie.
                ThemeIcon { id: probe; width: 48; height: 48; name: "org.example.Printers" }
                PieView { id: view; anchors.fill: parent; controller: pie; look: look; soundMuted: true; motionScale: 0 }
            })",
                  QUrl(u"qrc:/appsliceicons"_s));
        m_window.reset(qobject_cast<QQuickWindow *>(c.create()));
        QVERIFY2(m_window, qPrintable(c.errorString()));
        m_pie = m_window->property("pie").value<QObject *>();
        m_view = m_window->property("view").value<QQuickItem *>();
        if (m_pie->metaObject()->indexOfProperty("hubAppId") < 0) {
            QSKIP("this pie engine has no appId (tick-tock-pie-engine#129)");
        }
    }
    void cleanup()
    {
        m_window.reset();
    }

    // "Printers" names its app; "Paper" has the same icon name and no app, so
    // it keeps the desktop's printer (Ember draws one since icon sheet 2). Aimed, the hub's mark (and, for an app
    // slice, its icon) is the app's too.
    void aSliceThatStartsAnAppDrawsTheAppsIcon()
    {
        const QString json = uR"({"format": "org.ticktock.menu", "version": 2, "menu": {"id": "r", "label": "Document", "items": [
            {"id": "p", "label": "Printers", "icon": "printer", "appId": "org.example.Printers", "action": {"type": "t"}},
            {"id": "q", "label": "Paper", "icon": "printer", "action": {"type": "t"}},
            {"id": "k", "label": "Open with Printers", "icon": "printer", "kind": "app", "appId": "org.example.Printers.desktop", "action": {"type": "t"}},
            {"id": "s", "label": "Send SMS", "icon": "org.example.connect", "appId": "org.example.Connect.sms", "action": {"type": "t"}},
            {"id": "c", "label": "Connect", "icon": "org.example.connect", "appId": "org.example.Connect", "action": {"type": "t"}}]}})"_s;
        // The theme's app icons come in once its settings are read: wait for
        // the app's drawing by its plain name.
        QTRY_COMPARE(kind(m_window->property("probe").value<QQuickItem *>()), Glyph);

        QVariant ok;
        QMetaObject::invokeMethod(m_window.get(), "summon", Q_RETURN_ARG(QVariant, ok), Q_ARG(QVariant, json));
        QVERIFY2(ok.toBool(), qPrintable(m_pie->property("lastError").toString()));
        QTest::qWait(300);
        if (const QString dir = qEnvironmentVariable("TICKTOCK_TEST_PICTURES"); !dir.isEmpty()) {
            m_window->grabWindow().save(dir + u"/app-slice-icons.png"_s);
        }

        QQuickItem *printers = sliceIcon(u"Printers"_s);
        QQuickItem *paper = sliceIcon(u"Paper"_s);
        QQuickItem *openWith = sliceIcon(u"Open with Printers"_s);
        QVERIFY(printers && paper && openWith);
        QCOMPARE(printers->property("app").toString(), u"org.example.Printers"_s);
        QCOMPARE(paper->property("app").toString(), QString());
        QCOMPARE(kind(printers), Glyph);
        QVERIFY(kind(paper) != Glyph); // the desktop's printer, Ember's line or Breeze's colours, never the app's
        QCOMPARE(kind(openWith), Glyph); // ".desktop" or not
        // One icon name, two apps: the id tells which has the theme's drawing.
        QQuickItem *smsIcon = sliceIcon(u"Send SMS"_s);
        QQuickItem *connect = sliceIcon(u"Connect"_s);
        QVERIFY(smsIcon && connect);
        QCOMPARE(kind(smsIcon), Glyph);
        QCOMPARE(kind(connect), Own);

        // Aimed: the hub's mark carries the app as well.
        QMetaObject::invokeMethod(m_pie, "step", Q_ARG(int, 1));
        QCOMPARE(m_pie->property("hubAppId").toString(), u"org.example.Printers"_s);
        QQuickItem *mark = one(u"hubMark"_s);
        QVERIFY(mark);
        QTRY_COMPARE(mark->property("app").toString(), u"org.example.Printers"_s);
        QCOMPARE(kind(mark), Glyph);
        QMetaObject::invokeMethod(m_pie, "step", Q_ARG(int, 1));
        QTRY_COMPARE(mark->property("app").toString(), QString());
        QVERIFY(kind(mark) != Glyph); // Paper's: the desktop's printer, never the app's

        // An app slice previews its icon in the hub: the app's.
        QMetaObject::invokeMethod(m_pie, "step", Q_ARG(int, 1));
        QVERIFY(m_pie->property("hubIsApp").toBool());
        QQuickItem *hubIcon = one(u"hubIcon"_s);
        QVERIFY(hubIcon);
        QTRY_COMPARE(hubIcon->property("app").toString(), u"org.example.Printers.desktop"_s);
        QCOMPARE(kind(hubIcon), Glyph);
        if (const QString dir = qEnvironmentVariable("TICKTOCK_TEST_PICTURES"); !dir.isEmpty()) {
            m_window->grabWindow().save(dir + u"/app-slice-icons-aimed.png"_s);
        }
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
    AppSliceIconsTest test(dir);
    return QTest::qExec(&test, argc, argv);
}
#include "app_slice_icons_test.moc"
