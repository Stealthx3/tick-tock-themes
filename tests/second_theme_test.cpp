// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// Milestone M6's exit check, the second-theme test (case study p. 63): the
// same strokes choose the same items in Ember and in Petal, a theme that
// changes shape, color, texture, animation and sound (rule 1.19: themes never
// change slice order or how the pie behaves).
//
// Each theme draws a real pie: the engine's PieController and PieView with
// ThemedLook as its look, in a window that gets real mouse events. A stand-in
// for tick-tock-input's PieInputArea sits on top and hands the pointer to the
// engine, never to the look. The strokes run at the shell's Standard speed,
// fast ones while the opening is still animating, slow ones after it.
//
// TICKTOCK_THEMES_SNAPSHOT_DIR=<dir> also saves frames of both themes to look at.

#include <QColor>
#include <QAccessible>
#include <QDir>
#include <QDateTime>
#include <QElapsedTimer>
#include <QFile>
#include <QFont>
#include <QFileInfo>
#include <QDirIterator>
#include <QGuiApplication>
#include <QIcon>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLineF>
#include <QPalette>
#include <QPointer>
#include <QQmlComponent>
#include <QQmlContext>
#include <QQmlProperty>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QScopeGuard>
#include <QSignalSpy>
#include <QEventLoop>
#include <QTimer>
#include <QElapsedTimer>
#include <atomic>
#include <mutex>
#include <cmath>
#include <QStandardPaths>
#include <QSGRendererInterface>
#include <QTemporaryDir>
#include <QSet>
#include <QTest>
#include <algorithm>
#include <functional>
#include <QtMath>
#include <mutex>

#include <utility>

namespace
{
constexpr QPoint Center(640, 400);

// Every warning the themes module's QML prints (a binding on undefined, a
// type error, a bad property): a test fails on any (see cleanup()).
QStringList moduleWarnings;
QtMessageHandler previousHandler = nullptr;
void collectModuleWarnings(QtMsgType type, const QMessageLogContext &context, const QString &message)
{
    // ActiveTheme's own reports ("tick-tock-themes: [Theme] Name=… did not
    // load") are deliberate, not QML errors.
    if (type == QtWarningMsg && !message.startsWith(QLatin1String("tick-tock-themes:"))
        && (message.contains(QLatin1String("org/ticktock/themes/")) || QByteArray(context.file ? context.file : "").contains("org/ticktock/themes/")))
        moduleWarnings << message;
    if (previousHandler)
        previousHandler(type, context, message);
}

// WCAG 2 contrast ratio of two colors (alpha ignored: the fill as drawn).
double contrast(const QColor &a, const QColor &b)
{
    auto lum = [](const QColor &c) {
        auto ch = [](double v) {
            return v <= 0.03928 ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4);
        };
        return 0.2126 * ch(c.redF()) + 0.7152 * ch(c.greenF()) + 0.0722 * ch(c.blueF());
    };
    const double la = lum(a), lb = lum(b);
    return (std::max(la, lb) + 0.05) / (std::min(la, lb) + 0.05);
}

/// Repeater delegates are visual children, not QObject children.
QQuickItem *findItem(QQuickItem *in, const QString &name)
{
    for (QQuickItem *child : in->childItems()) {
        if (child->objectName() == name)
            return child;
        if (QQuickItem *found = findItem(child, name))
            return found;
    }
    return nullptr;
}

QPoint toward(QPoint from, double angle, double distance)
{
    const double r = qDegreesToRadians(angle - 90);
    return {int(std::lround(from.x() + distance * std::cos(r))), int(std::lround(from.y() + distance * std::sin(r)))};
}

const char *Scene = R"(
    import QtQuick
    import org.ticktock.pieengine
    import org.ticktock.themes
    Window {
        id: win
        width: 1280; height: 800; visible: true
        color: win.ground
        /// The desktop's colour: the list test draws over black, then white.
        property color ground: "#4d5866"
        required property string themeName
        property string menuJson
        property int mode: PieController.NodeChain
        property var activations: []
        property var played: []
        property var toggles: []
        property var homes: []
        /// A busy desktop behind the pie: 6 px black and white stripes.
        property bool busy: false
        property alias controller: pie
        property alias view: view
        property alias theme: currentTheme
        Theme { id: currentTheme; source: win.themeName }
        PieController {
            id: pie
            screen: Qt.rect(0, 0, 1280, 800)
            onActivated: (path, actionType, actionArgs) => win.activations.push(path.join("/"))
            onToggled: (path, checked, binding, actionType, actionArgs) => win.toggles.push(path.join("/") + "=" + checked)
            // A host that opens home, as the shell's do: with nothing on
            // homeRequested the engine offers no Home on the hub (pie engine
            // #80, LW-14).
            onHomeRequested: (x, y) => win.homes.push(x + "," + y)
        }
        Row {
            visible: win.busy
            Repeater {
                model: win.busy ? 1280 / 6 + 1 : 0
                Rectangle { width: 6; height: 800; color: index % 2 ? "white" : "black" }
            }
        }
        PieView {
            id: view
            anchors.fill: parent
            controller: pie
            motionScale: 1
            look: Component { ThemedLook { theme: currentTheme } }
        }
        Connections {
            target: view.lookItem ? view.lookItem.sounds : null
            function onPlayed(event, url, volume, audible) { win.played.push(event + " " + url) }
        }
        // Stand-in for tick-tock-input's PieInputArea: a press on the empty
        // desktop summons the pie held (like a context press), and from then
        // on the pointer goes to the engine. The right button goes back.
        MouseArea {
            anchors.fill: parent
            hoverEnabled: true
            acceptedButtons: Qt.LeftButton | Qt.RightButton
            onPressed: (m) => {
                if (m.button === Qt.RightButton) { pie.back(); return }
                if (!pie.open) pie.summonJson(win.menuJson, m.x, m.y, win.mode, true, true)
                else pie.pointerPressed(m.x, m.y)
            }
            onPositionChanged: (m) => pie.pointerMoved(m.x, m.y)
            onReleased: (m) => { if (m.button === Qt.LeftButton) pie.pointerReleased(m.x, m.y) }
        }
        function summonHover(x, y) { return pie.summonJson(win.menuJson, x, y, win.mode, true, false) }
        function summonContext(x, y) { return pie.summonJson(win.menuJson, x, y, win.mode, false, false) }
        // A hollow ring round something 100 by 80 (rule 2.32).
        function summonRound(x, y) { return pie.summonRingJson(win.menuJson, x - 50, y - 40, 100, 80, true, win.mode, false, false) }
        function summonHubbedFan(x, y) { return pie.summonFanJson(win.menuJson, x, y, PieController.EdgeFan, 0, false, -1, win.mode, true, false) }
        function summonHubbedCorner(x, y) { return pie.summonFanJson(win.menuJson, x, y, PieController.CornerFan, 0, false, -1, win.mode, true, false) }
        function summonCornerFan(x, y) { return pie.summonFanJson(win.menuJson, x, y, PieController.CornerFan, 0, true, -1, win.mode, true, false) }
        function summonClockFan(x, y) { return pie.summonFanJson(win.menuJson, x, y, PieController.EdgeFan, 270, true, -1, win.mode, true, false, "", 22) }
        // A fan from The Timepiece at the left edge, facing right (rule 4.2).
        function summonBottomFan(x, y) { return pie.summonFanJson(win.menuJson, x, y, PieController.EdgeFan, 270, true, -1, win.mode, true, false) }
        function summonList(x, y) { return pie.summonJson(win.menuJson, x, y, win.mode, false, false, "", "list") }
        // Four items, the third a pull (the pie engine's rotating pull test).
        function summonPull(x, y) {
            pie.controlsAvailable = true
            pie.pullMotionScale = 0
            return pie.summonJson(JSON.stringify({ format: "org.ticktock.menu", version: 2, menu: { id: "files", label: "Files", items: [
                { id: "open", label: "Open", action: { type: "t" } },
                { id: "copy", label: "Copy", action: { type: "t" } },
                { id: "delete", label: "Delete", action: { type: "t" }, control: { type: "pull" } },
                { id: "rename", label: "Rename", action: { type: "t" } }] } }), x, y, PieController.NodeChain, false, false)
        }
        // A list whose middle rows are disabled, as Kate's find bar gives.
        function summonDisabledList(x, y) {
            return pie.summonJson(JSON.stringify({ format: "org.ticktock.menu", version: 2, menu: { id: "edit", label: "Edit", items: [
                { id: "copy", label: "Copy", action: { type: "t" } },
                { id: "settings", label: "Settings", enabled: false, action: { type: "t" } },
                { id: "open", label: "Open", enabled: false, action: { type: "t" } },
                { id: "mute", label: "Mute app", action: { type: "t" } },
                { id: "dismiss", label: "Dismiss", action: { type: "t" } }] } }), x, y, PieController.NodeChain, false, false, "", "list")
        }
        // A list with a disabled row and a gap (the pie engine's
        // listFormDrawsOnlyItsPlate).
        function summonPlateList(x, y) {
            return pie.summonJson(JSON.stringify({ format: "org.ticktock.menu", version: 2, menu: { id: "edit", label: "Edit", items: [
                { id: "copy", label: "Copy", action: { type: "t" } },
                { id: "settings", label: "Settings", enabled: false, action: { type: "t" } },
                { id: "space", gap: true },
                { id: "open", label: "Open", action: { type: "t" } },
                { id: "mute", label: "Mute app", action: { type: "t" } }] } }), x, y, PieController.NodeChain, false, false, "", "list")
        }
        function summonReadList(x, y) {
            return pie.summonJson(JSON.stringify({ format: "org.ticktock.menu", version: 2, menu: { id: "edit", label: "Edit", items: [
                { id: "copy", label: "Copy", badge: "3", action: { type: "t" } },
                { id: "settings", label: "Settings", enabled: false, action: { type: "t" } },
                { id: "space", gap: true },
                { id: "open", label: "Open", action: { type: "t" } },
                { id: "mute", label: "Mute app", action: { type: "t" } }] } }), x, y, PieController.NodeChain, false, false, "", "list")
        }
        // The themed list as plate p. 60 (artbook ed. 5.17) draws it: a
        // folder's menu with icons, shortcuts, a disabled row, a named
        // section, radio options, check items and separators.
        function summonDesignList(x, y) {
            return pie.summonJson(JSON.stringify({ format: "org.ticktock.menu", version: 2, menu: { id: "documents", label: "Documents", description: "Folder", items: [
                { id: "new", label: "Create new", icon: "tt-addwidget", items: [{ id: "doc", label: "Text file", action: { type: "t" } }] },
                { id: "terminal", label: "Terminal here", icon: "tt-key", shortcut: "Shift+F4", action: { type: "t" } },
                { id: "paste", label: "Paste", icon: "tt-copy", shortcut: "Ctrl+V", enabled: false, action: { type: "t" } },
                { id: "icons", label: "Icons", section: "View", radio: true, checked: true, action: { type: "t" } },
                { id: "details", label: "Details", radio: true, action: { type: "t" } },
                { id: "sort", label: "Sort by", icon: "tt-more", items: [{ id: "name", label: "Name", action: { type: "t" } }] },
                { id: "hidden", label: "Hidden files", shortcut: "Ctrl+H", control: { type: "flip" }, checked: true, action: { type: "t" } },
                { id: "previews", label: "Previews", shortcut: "F12", control: { type: "flip" }, checked: false, action: { type: "t" } },
                { id: "all", label: "Select all", icon: "tt-lasso", shortcut: "Ctrl+A", separator: true, action: { type: "t" } },
                { id: "properties", label: "Properties", icon: "tt-info", shortcut: "Alt+Enter", action: { type: "t" } }] } }),
                x, y, PieController.NodeChain, false, false, "", "list")
        }
        function summonHubless(x, y) { return pie.summonFanJson(win.menuJson, x, y, PieController.EdgeFan, 0, true, -1, win.mode, true, false) }
    }
)";
} // namespace

namespace
{
/// An icon theme with tt-apps alone while it lives (the build's icon folder
/// has no index.theme), so slices draw an icon wherever the test runs.
class OneIconTheme
{
public:
    OneIconTheme()
    {
        QDir(m_dir.path()).mkpath(QStringLiteral("fit/actions"));
        QFile::copy(QStringLiteral(ICONS_DIR "/hicolor/scalable/actions/tt-apps.svg"), m_dir.filePath(QStringLiteral("fit/actions/tt-apps.svg")));
        QFile index(m_dir.filePath(QStringLiteral("fit/index.theme")));
        if (index.open(QIODevice::WriteOnly))
            index.write("[Icon Theme]\nName=fit\nDirectories=actions\n\n[actions]\nSize=24\nType=Scalable\nMaxSize=256\n");
        index.close();
        QIcon::setThemeSearchPaths({m_dir.path()});
        QIcon::setThemeName(QStringLiteral("fit"));
    }
    ~OneIconTheme()
    {
        QIcon::setThemeSearchPaths(m_paths);
        QIcon::setThemeName(m_name);
    }
    Q_DISABLE_COPY_MOVE(OneIconTheme)

private:
    QTemporaryDir m_dir;
    const QStringList m_paths = QIcon::themeSearchPaths();
    const QString m_name = QIcon::themeName();
};

/// A menu of `count` leaves, each with that icon.
QString iconMenu(int count)
{
    QStringList items;
    for (int i = 0; i < count; ++i)
        items << QStringLiteral(R"({"id":"s%1","label":"S%1","icon":"tt-apps","action":{"type":"t","args":{}}})").arg(i);
    return QStringLiteral(R"({"format":"org.ticktock.menu","version":2,"menu":{"id":"m","label":"M","items":[%1]}})").arg(items.join(QLatin1Char(',')));
}
} // namespace

class SecondThemeTest : public QObject
{
    Q_OBJECT

    struct Run {
        QStringList choices; ///< One line per stroke: what it chose and where the pie was left.
        QStringList soundEvents; ///< Which feedback events sounded, in order.
        QStringList soundFiles; ///< And with which files.
    };

private Q_SLOTS:
    void initTestCase()
    {
        QVERIFY(m_config.isValid());
        qputenv("XDG_CONFIG_HOME", m_config.path().toLocal8Bit());
        previousHandler = qInstallMessageHandler(collectModuleWarnings);
        m_engine.addImportPath(QStringLiteral(QML_IMPORT_DIR));
        QFile f(QStringLiteral(TEST_MENU));
        QVERIFY(f.open(QIODevice::ReadOnly));
        m_menu = QString::fromUtf8(f.readAll());
    }

    // The exit check.
    void sameStrokesChooseTheSameItems()
    {
        const Run ember = runStrokes(QStringLiteral("ember"));
        if (QTest::currentTestFailed())
            return;
        const Run petal = runStrokes(QStringLiteral("petal"));
        if (QTest::currentTestFailed())
            return;

        for (int i = 0; i < qMax(ember.choices.size(), petal.choices.size()); ++i) {
            const QString e = ember.choices.value(i), p = petal.choices.value(i);
            if (e != p)
                qWarning("stroke %d: Ember %s, Petal %s", i, qPrintable(e), qPrintable(p));
        }
        QCOMPARE(petal.choices, ember.choices);
        for (const QString &c : ember.choices)
            qInfo("%s", qPrintable(c));
        // The same feedback events sound in both themes, each with its own
        // sounds; events a theme has no sound for stay silent in both runs.
        // Both tick; how often depends on the strokes' timing (the rate limit).
        QVERIFY(!petal.soundEvents.filter(QStringLiteral("tick")).isEmpty());
        QVERIFY(!ember.soundEvents.filter(QStringLiteral("tick")).isEmpty());
        QVERIFY(ember.soundFiles.filter(QStringLiteral("ratchet-tick.wav")).size() > 0);
        QVERIFY(petal.soundFiles.filter(QStringLiteral("muted-pluck.wav")).size() > 0);
        QVERIFY(petal.soundFiles.filter(QStringLiteral("ratchet-tick.wav")).isEmpty());
        QVERIFY(ember.soundEvents.contains(QStringLiteral("select"))); // Ember's soft chime
        QVERIFY(petal.soundEvents.contains(QStringLiteral("open"))); // Petal's paper rustle

        // A few strokes whose result is known, so "the same" is also "right".
        auto line = [&](const QString &name) {
            for (const QString &c : ember.choices) {
                if (c.startsWith(name + QLatin1String(": ")))
                    return c.mid(name.size() + 2);
            }
            return QString();
        };
        QCOMPARE(line(QStringLiteral("chain flick 1 fast")), QStringLiteral("windows | closed"));
        QCOMPARE(line(QStringLiteral("chain flick 3 slow")), QStringLiteral("table | closed"));
        QCOMPARE(line(QStringLiteral("chain flick 7 fast")), QStringLiteral("favorites | closed"));
        // Music is dimmed: it takes no aim and nothing runs (rule 2.30). An
        // engine that tells of it says in the hub what was tried.
        const QScopedPointer<QObject> root(create(QStringLiteral("ember")));
        const bool saysWhy = root && root->property("controller").value<QObject *>()->metaObject()->indexOfSignal("sliceRefused(int)") >= 0;
        QCOMPARE(line(QStringLiteral("chain flick 6 fast")),
                 saysWhy ? QStringLiteral("- | open 1 levels, hub Music") : QStringLiteral("- | open 1 levels, hub Home"));
        QCOMPARE(line(QStringLiteral("chain stroke up, then Files")), QStringLiteral("apps/files | closed"));
        QCOMPARE(line(QStringLiteral("chain stroke 225, then 90, then 0")), QStringLiteral("settings/sound/output | closed"));
        QCOMPARE(line(QStringLiteral("ring stroke up, then Files")), QStringLiteral("apps/files | closed"));
        QCOMPARE(line(QStringLiteral("ring stroke 225, then 90, then 0")), QStringLiteral("settings/sound/output | closed"));
        QCOMPARE(line(QStringLiteral("chain hover click 4")), QStringLiteral("power | closed"));
        QCOMPARE(line(QStringLiteral("ring flick 2 fast")), QStringLiteral("context | closed"));
    }

    // Every opening ends on the same layout (artbook p. 28): once a theme's
    // opening has run, each slice is drawn in the engine's direction for it.
    void openingsEndOnTheSameLayout_data()
    {
        QTest::addColumn<QString>("name");
        QTest::newRow("ember") << QStringLiteral("ember");
        QTest::newRow("petal") << QStringLiteral("petal");
    }
    void openingsEndOnTheSameLayout()
    {
        QFETCH(QString, name);
        QScopedPointer<QObject> root(create(name));
        QVERIFY(root);
        QObject *pie = root->property("controller").value<QObject *>();
        auto *view = root->property("view").value<QQuickItem *>();
        QVariant ok;
        QVERIFY(QMetaObject::invokeMethod(root.data(), "summonHover", Q_RETURN_ARG(QVariant, ok), Q_ARG(QVariant, Center.x()), Q_ARG(QVariant, Center.y())));
        QVERIFY(ok.toBool());
        settleView(view);
        if (QTest::currentTestFailed())
            return;

        auto *look = view->property("lookItem").value<QQuickItem *>();
        QVERIFY(look);
        QCOMPARE(look->property("activeTheme").value<QObject *>()->property("name").toString(), name == QLatin1String("ember") ? QStringLiteral("Ember") : QStringLiteral("Petal"));
        const QVariantList slices = pie->property("levels").toList().at(0).toMap().value(QStringLiteral("slices")).toList();
        QCOMPARE(slices.size(), 8);
        for (int i = 0; i < slices.size(); ++i) {
            auto *slice = findItem(look, QStringLiteral("slice-0-%1").arg(i));
            QVERIFY2(slice, qPrintable(QStringLiteral("slice %1").arg(i)));
            auto *mark = findItem(slice, QStringLiteral("mark"));
            QVERIFY(mark);
            QCOMPARE(slice->opacity() > 0.3, true);
            const QPointF c = mark->mapToScene(QPointF(mark->width() / 2, mark->height() / 2));
            const double drawn = std::fmod(qRadiansToDegrees(std::atan2(c.y() - Center.y(), c.x() - Center.x())) + 90 + 360, 360);
            const double engine = slices.at(i).toMap().value(QStringLiteral("center")).toDouble();
            double diff = std::fabs(drawn - engine);
            diff = std::min(diff, 360 - diff);
            QVERIFY2(diff < 1.0, qPrintable(QStringLiteral("slice %1 drawn at %2°, engine %3°").arg(i).arg(drawn).arg(engine)));
        }
    }

    // Menu format version 2: flip slices and a dial behave the same in both
    // themes, and a control opened in the pie's place is not drawn by the
    // themed look (tick-tock-controls draws it).
    void controlsBehaveTheSame()
    {
        QStringList results[2];
        int k = 0;
        for (const QString &name : {QStringLiteral("ember"), QStringLiteral("petal")}) {
            QScopedPointer<QObject> root(create(name));
            QVERIFY(root);
            auto *window = qobject_cast<QQuickWindow *>(root.data());
            QVERIFY(QTest::qWaitForWindowExposed(window));
            QFile f(QStringLiteral(TEST_CONTROLS_MENU));
            QVERIFY(f.open(QIODevice::ReadOnly));
            root->setProperty("menuJson", QString::fromUtf8(f.readAll()));
            QObject *pie = root->property("controller").value<QObject *>();
            pie->setProperty("controlsAvailable", true);
            auto *view = root->property("view").value<QQuickItem *>();
            QVariant ok;
            QVERIFY(QMetaObject::invokeMethod(root.data(), "summonHover", Q_RETURN_ARG(QVariant, ok), Q_ARG(QVariant, Center.x()), Q_ARG(QVariant, Center.y())));
            QVERIFY2(ok.toBool(), qPrintable(pie->property("lastError").toString()));
            // Mute (3 o'clock) on, Do not disturb (9 o'clock) off, Mute off again.
            int clicked = 0;
            for (const double a : {90.0, 270.0, 90.0}) {
                QTest::mouseMove(window, toward(Center, a, 110));
                QTest::mouseClick(window, Qt::LeftButton, {}, toward(Center, a, 110));
                ++clicked; // each click is a toggle: wait for it, not for time
                QTRY_COMPARE_WITH_TIMEOUT(root->property("toggles").toStringList().size(), clicked, 10000);
            }
            results[k] << root->property("toggles").toStringList();
            results[k] << QStringLiteral("hub %1").arg(pie->property("hubLabel").toString());
            // Volume (12 o'clock): a dial in the pie's place.
            QTest::mouseMove(window, toward(Center, 0, 110));
            QTest::mouseClick(window, Qt::LeftButton, {}, toward(Center, 0, 110));
            QTRY_VERIFY_WITH_TIMEOUT(pie->property("controlActive").toBool(), 10000);
            // The look catches up with the engine on its own schedule: wait
            // until what it draws agrees with what the engine says is shown.
            auto lookAgrees = [&]() {
                auto *drawnLook = view->property("lookItem").value<QQuickItem *>();
                const QVariantList now = pie->property("levels").toList();
                for (int i = 0; i < now.size(); ++i) {
                    const QVariantMap lv = now.at(i).toMap();
                    const bool away = lv.value(QStringLiteral("hidden")).toBool() || lv.value(QStringLiteral("form")).toInt() >= 4;
                    auto *item = findItem(drawnLook, QStringLiteral("level-%1").arg(i));
                    if (!item || item->isVisible() == away)
                        return false;
                }
                return true;
            };
            QTRY_VERIFY_WITH_TIMEOUT(lookAgrees(), 10000);
            const QVariantList levels = pie->property("levels").toList();
            results[k] << QStringLiteral("open %1, control %2, levels %3").arg(pie->property("open").toBool()).arg(pie->property("controlActive").toBool()).arg(levels.size());
            auto *look = view->property("lookItem").value<QQuickItem *>();
            for (int i = 0; i < levels.size(); ++i) {
                const QVariantMap lv = levels.at(i).toMap();
                const bool elsewhere = lv.value(QStringLiteral("hidden")).toBool() || lv.value(QStringLiteral("form")).toInt() >= 4; // Reel, Control
                auto *drawn = findItem(look, QStringLiteral("level-%1").arg(i));
                QVERIFY(drawn);
                QCOMPARE(drawn->isVisible(), !elsewhere);
                results[k] << QStringLiteral("level %1 form %2 drawn %3").arg(i).arg(lv.value(QStringLiteral("form")).toInt()).arg(drawn->isVisible());
            }
            ++k;
        }
        for (const QString &line : results[0])
            qInfo("%s", qPrintable(line));
        QCOMPARE(results[1], results[0]);
        QVERIFY(results[0].contains(QStringLiteral("mute=true")));
    }

    // Screen readers (tick-tock-pie-engine docs/accessibility.md): the look
    // follows the engine's slice convention and speaks the aim.
    void slicesFollowTheAccessibilityConvention()
    {
        QScopedPointer<QObject> root(create(QStringLiteral("ember")));
        QVERIFY(root);
        auto *window = qobject_cast<QQuickWindow *>(root.data());
        QVERIFY(QTest::qWaitForWindowExposed(window));
        QObject *pie = root->property("controller").value<QObject *>();
        auto *view = root->property("view").value<QQuickItem *>();
        auto attached = [](QObject *item, const char *name) {
            return QQmlProperty(item, QLatin1String("Accessible.") + QLatin1String(name), qmlContext(item)).read();
        };
        QVariant ok;
        QVERIFY(QMetaObject::invokeMethod(root.data(), "summonHover", Q_RETURN_ARG(QVariant, ok), Q_ARG(QVariant, Center.x()), Q_ARG(QVariant, Center.y())));
        QVERIFY(ok.toBool());
        auto *look = view->property("lookItem").value<QQuickItem *>();
        QCOMPARE(attached(look, "role").toInt(), int(QAccessible::Pane));
        QCOMPARE(attached(look, "name").toString(), QStringLiteral("Pie menu"));
        auto *level = findItem(look, QStringLiteral("level-0"));
        QVERIFY(level);
        QCOMPARE(attached(level, "role").toInt(), int(QAccessible::PopupMenu));
        QCOMPARE(attached(level, "name").toString(), QStringLiteral("Home"));
        QVERIFY(!attached(level, "ignored").toBool());

        // Aim at 3 o'clock: that slice is a selected, focused menu item, and
        // what is spoken is what the hub reads.
        QTest::mouseMove(window, toward(Center, 90, 110));
        QTRY_VERIFY(pie->property("aimedIndex").toInt() >= 0);
        const int aimed = pie->property("aimedIndex").toInt();
        const QVariantMap s = pie->property("levels").toList().constFirst().toMap().value(QStringLiteral("slices")).toList().at(aimed).toMap();
        auto *slice = findItem(look, QStringLiteral("slice-0-%1").arg(aimed));
        QVERIFY(slice);
        QCOMPARE(attached(slice, "role").toInt(), int(QAccessible::MenuItem));
        QCOMPARE(attached(slice, "name").toString(), s.value(QStringLiteral("label")).toString());
        QTRY_VERIFY(attached(slice, "selected").toBool());
        QVERIFY(attached(slice, "focused").toBool());
        const QString hub = pie->property("hubLabel").toString();
        const QString spoken = look->property("spokenAim").toString();
        QVERIFY2(spoken.startsWith(hub), qPrintable(spoken));

        // A dimmed slice is disabled (rule 2.30); the others are not.
        const QVariantList slices = pie->property("levels").toList().constFirst().toMap().value(QStringLiteral("slices")).toList();
        for (int i = 0; i < slices.size(); ++i) {
            auto *item = findItem(look, QStringLiteral("slice-0-%1").arg(i));
            QVERIFY(item);
            QCOMPARE(item->isEnabled(), slices.at(i).toMap().value(QStringLiteral("enabled")).toBool());
        }
        QMetaObject::invokeMethod(pie, "dismiss");
    }

    // Back from a control in the pie's place, the engine's restored(): the
    // newest level blooms again, after the regrow delay (Ember 200 ms, then
    // 280 ms), as the parent does after Back in a chain.
    void theLevelReblooms()
    {
        QScopedPointer<QObject> root(create(QStringLiteral("ember")));
        QVERIFY(root);
        auto *window = qobject_cast<QQuickWindow *>(root.data());
        QVERIFY(QTest::qWaitForWindowExposed(window));
        QFile f(QStringLiteral(TEST_CONTROLS_MENU));
        QVERIFY(f.open(QIODevice::ReadOnly));
        root->setProperty("menuJson", QString::fromUtf8(f.readAll()));
        QObject *pie = root->property("controller").value<QObject *>();
        pie->setProperty("controlsAvailable", true);
        auto *view = root->property("view").value<QQuickItem *>();
        QVariant ok;
        QVERIFY(QMetaObject::invokeMethod(root.data(), "summonHover", Q_RETURN_ARG(QVariant, ok), Q_ARG(QVariant, Center.x()), Q_ARG(QVariant, Center.y())));
        QVERIFY(ok.toBool());
        // Volume (12 o'clock): a dial in the pie's place.
        QTest::mouseMove(window, toward(Center, 0, 110));
        QTest::mouseClick(window, Qt::LeftButton, {}, toward(Center, 0, 110));
        QTRY_VERIFY_WITH_TIMEOUT(pie->property("controlActive").toBool(), 10000);
        QSignalSpy restored(pie, SIGNAL(restored()));
        QTest::mouseClick(window, Qt::RightButton, {}, toward(Center, 0, 110)); // Back
        QTRY_COMPARE(restored.count(), 1);
        auto *look = view->property("lookItem").value<QQuickItem *>();
        auto *level = findItem(look, QStringLiteral("level-0"));
        QVERIFY(level);
        QCOMPARE(level->property("motionKey").toString(), QStringLiteral("submenuRegrow"));
        QVERIFY2(level->property("progress").toDouble() < 0.5, "the level did not start growing back");
        QTRY_COMPARE_WITH_TIMEOUT(level->property("progress").toDouble(), 1.0, 2000);
        QVERIFY(level->isVisible());
    }

    // Back in a chain to the parent pie (round 33, the maintainer, 2026-12-17:
    // keep the first pie ready). The parent's level and its slices are the
    // ones it had as a node, kept hidden meanwhile, not made again on Back:
    // so it never re-runs its opening from nothing. It regrows with the
    // design's back timing (looks spec, effects.submenuBloom:
    // parentRegrowDelayMs 200, parentRegrowMs 280; Ember's submenuRegrow)
    // while the submenu folds (foldMs 300), and out of its node (the
    // maintainer, 2026-12-17): through the delay it is still drawn as its
    // node, not as a shrunk pie, and then the pie grows from the node's size,
    // the node cross-fading to it over the regrow's first 80 ms.
    // TICKTOCK_THEMES_SNAPSHOT_DIR=<dir> also saves frames of the way back.
    void backFindsTheParentReady()
    {
        QScopedPointer<QObject> root(create(QStringLiteral("ember")));
        QVERIFY(root);
        auto *window = qobject_cast<QQuickWindow *>(root.data());
        QVERIFY(QTest::qWaitForWindowExposed(window));
        QObject *pie = root->property("controller").value<QObject *>();
        QVariant ok;
        QVERIFY(QMetaObject::invokeMethod(root.data(), "summonContext", Q_RETURN_ARG(QVariant, ok), Q_ARG(QVariant, Center.x()), Q_ARG(QVariant, Center.y())));
        QVERIFY(ok.toBool());
        auto *look = root->property("view").value<QQuickItem *>()->property("lookItem").value<QQuickItem *>();
        waitUntilSettled(look);
        if (QTest::currentTestFailed())
            return;
        for (int i = 0; i < 8 && pie->property("aimedIndex").toInt() != 0; ++i)
            QMetaObject::invokeMethod(pie, "step", Q_ARG(int, 1));
        QCOMPARE(pie->property("aimedIndex").toInt(), 0);
        QPointer<QQuickItem> parent = findItem(look, QStringLiteral("level-0"));
        QPointer<QQuickItem> slice = findItem(look, QStringLiteral("slice-0-1"));
        QVERIFY(parent && slice);
        QMetaObject::invokeMethod(pie, "select"); // Apps: a submenu
        QTRY_COMPARE(pie->property("levels").toList().size(), 2);
        waitUntilSettled(look);
        if (QTest::currentTestFailed())
            return;
        // A node now, its pie kept: the same level and slices, hidden.
        const bool levelKept = parent && findItem(look, QStringLiteral("level-0")) == parent;
        const bool slicesKept = slice && !slice->isVisible();

        QVariant delay, grow;
        QVERIFY(QMetaObject::invokeMethod(look, "delayOf", Q_RETURN_ARG(QVariant, delay), Q_ARG(QVariant, QStringLiteral("submenuRegrow")), Q_ARG(QVariant, QStringLiteral("submenu"))));
        QVERIFY(QMetaObject::invokeMethod(look, "ms", Q_RETURN_ARG(QVariant, grow), Q_ARG(QVariant, QStringLiteral("submenuRegrow")), Q_ARG(QVariant, QStringLiteral("submenu"))));
        QCOMPARE(delay.toInt(), 200); // at Standard speed
        QCOMPARE(grow.toInt(), 280);

        const QString snapshots = qEnvironmentVariable("TICKTOCK_THEMES_SNAPSHOT_DIR");
        if (!snapshots.isEmpty())
            window->grabWindow().save(snapshots + QStringLiteral("/back-0-submenu.png"));
        QElapsedTimer clock;
        clock.start();
        QMetaObject::invokeMethod(pie, "back");
        QCOMPARE(pie->property("levels").toList().size(), 1);
        QVERIFY2(levelKept, "the submenu made the parent's level again");
        QVERIFY2(slicesKept, "the submenu dropped the parent's slices, or showed them on its node");
        // The same pie, ready: not made again, seen from the first frame.
        QVERIFY2(parent && findItem(look, QStringLiteral("level-0")) == parent, "Back made the parent pie again");
        QVERIFY2(slice, "Back made the parent's slices again");
        QCOMPARE(parent->property("motionKey").toString(), QStringLiteral("submenuRegrow"));
        QVERIFY(parent->isVisible());
        QCOMPARE(parent->property("fromOpacity").toDouble(), 1.0);
        // Out of its node: from the node's size, and its node until then.
        const QVariantMap lv = pie->property("levels").toList().constFirst().toMap();
        const double nodeScale = lv.value(QStringLiteral("nodeRadius")).toDouble() / lv.value(QStringLiteral("radius")).toDouble();
        QVERIFY(nodeScale > 0 && nodeScale < 0.5);
        QVERIFY(qAbs(parent->property("fromScale").toDouble() - nodeScale) < 1e-6);
        QCOMPARE(parent->property("crossFadeMs").toInt(), 80); // at Standard speed
        auto *node = findItem(look, QStringLiteral("node-0"));
        auto *hub = findItem(look, QStringLiteral("hub"));
        QVERIFY(node && hub);

        // Watch the way back frame by frame: through the delay its node; then
        // the node cross-fades to the pie growing out of it (the maintainer,
        // 2026-12-17): both partly seen at once, early in the regrow.
        const QList<int> frameAt = {100, 240, 300, 400};
        int nextFrame = 0;
        bool sawNodeInDelay = false, sawShrunkPieInDelay = false, sawOverlap = false;
        while (parent->property("progress").toDouble() < 1.0 && clock.elapsed() < 3000) {
            const bool waiting = parent->property("waitingToRegrow").toBool();
            const double fade = parent->property("nodeFade").toDouble();
            if (waiting) {
                sawNodeInDelay = sawNodeInDelay || (node->isVisible() && node->opacity() == 1.0);
                sawShrunkPieInDelay = sawShrunkPieInDelay || slice->isVisible() || hub->isVisible();
            } else if (fade > 0 && fade < 1 && node->isVisible() && slice->isVisible()) {
                // Both drawn, each at part strength: the node at `fade`, the
                // pie at the rest.
                sawOverlap = sawOverlap || (qAbs(node->opacity() - fade) < 1e-6 && parent->property("pieFade").toDouble() > 0
                                            && slice->opacity() > 0 && slice->opacity() < 1);
            }
            if (!snapshots.isEmpty() && nextFrame < frameAt.size() && clock.elapsed() >= frameAt.at(nextFrame))
                window->grabWindow().save(snapshots + QStringLiteral("/back-%1ms.png").arg(frameAt.at(nextFrame++)));
            QTest::qWait(2);
        }
        QVERIFY2(sawNodeInDelay, "no node through the regrow's delay");
        QVERIFY2(!sawShrunkPieInDelay, "a shrunk pie or the hub through the regrow's delay");
        QVERIFY2(sawOverlap, "the node and the pie never showed together: no cross-fade");
        QTRY_COMPARE_WITH_TIMEOUT(parent->property("progress").toDouble(), 1.0, 3000);
        const qint64 took = clock.elapsed();
        QVERIFY2(took >= (delay.toInt() + grow.toInt()) * 9 / 10, qPrintable(QStringLiteral("grew back in %1 ms").arg(took)));
        // After it: the pie alone, whole.
        QVERIFY(!node->isVisible());
        QCOMPARE(parent->property("nodeFade").toDouble(), 0.0);
        QVERIFY(slice->isVisible());
        QCOMPARE(parent->property("pieFade").toDouble(), 1.0);
        QVERIFY(hub->isVisible());
        QCOMPARE(hub->opacity(), 1.0);
        QCOMPARE(parent->property("growScale").toDouble(), 1.0);
        QCOMPARE(hub->scale(), 1.0);
        if (!snapshots.isEmpty())
            window->grabWindow().save(snapshots + QStringLiteral("/back-settled.png"));
        QMetaObject::invokeMethod(pie, "dismiss");
    }

    // A submenu opens where it was clicked, inside its parent, whose node then
    // stands beside it (tick-tock-pie-engine, 2026-12-18): the parent slides
    // there from where it was, and on Back it grows out of that place, the hub
    // with it. Nothing jumps.
    void theParentSlidesToItsNode()
    {
        QScopedPointer<QObject> root(create(QStringLiteral("ember")));
        QVERIFY(root);
        auto *window = qobject_cast<QQuickWindow *>(root.data());
        QVERIFY(QTest::qWaitForWindowExposed(window));
        QObject *pie = root->property("controller").value<QObject *>();
        QVariant ok;
        QVERIFY(QMetaObject::invokeMethod(root.data(), "summonHover", Q_RETURN_ARG(QVariant, ok), Q_ARG(QVariant, Center.x()), Q_ARG(QVariant, Center.y())));
        QVERIFY(ok.toBool());
        auto *look = root->property("view").value<QQuickItem *>()->property("lookItem").value<QQuickItem *>();
        waitUntilSettled(look);
        if (QTest::currentTestFailed())
            return;
        auto *parent = findItem(look, QStringLiteral("level-0"));
        QVERIFY(parent);
        QCOMPARE(parent->property("slideX").toDouble(), 0.0);
        const auto place = [&] {
            const QVariantMap lv = pie->property("levels").toList().constFirst().toMap();
            return QPointF(lv.value(QStringLiteral("x")).toDouble(), lv.value(QStringLiteral("y")).toDouble());
        };
        const auto drawnAt = [&] {
            return place() + QPointF(parent->property("slideX").toDouble(), parent->property("slideY").toDouble());
        };
        const QPointF whole = place();
        QTest::mouseMove(window, toward(Center, 0, 110));
        QTest::mouseClick(window, Qt::LeftButton, {}, toward(Center, 0, 110)); // Apps: a submenu
        QTRY_COMPARE(pie->property("levels").toList().size(), 2);
        const QPointF node = place();
        if (QLineF(whole, node).length() < 1)
            QSKIP("this pie engine leaves the node in the parent's middle");
        QVERIFY2(QLineF(drawnAt(), whole).length() < QLineF(node, whole).length() / 2, "the node did not start from where the pie was");
        QTRY_COMPARE_WITH_TIMEOUT(parent->property("slideX").toDouble(), 0.0, 3000);
        QTRY_COMPARE_WITH_TIMEOUT(parent->property("slideY").toDouble(), 0.0, 3000);
        waitUntilSettled(look);
        if (QTest::currentTestFailed())
            return;
        QMetaObject::invokeMethod(pie, "back");
        QCOMPARE(pie->property("levels").toList().size(), 1);
        QVERIFY(QLineF(place(), whole).length() < 0.01);
        QVERIFY2(QLineF(drawnAt(), node).length() < 1, "Back did not start from the node's place");
        auto *hub = findItem(look, QStringLiteral("hub"));
        QVERIFY(hub);
        while (parent->property("progress").toDouble() < 1.0) {
            const QPointF middle(hub->x() + hub->width() / 2, hub->y() + hub->height() / 2);
            QVERIFY2(QLineF(middle, drawnAt()).length() < 0.5, "the hub left its pie");
            QTest::qWait(5);
        }
        QVERIFY(QLineF(drawnAt(), whole).length() < 0.01);
        QMetaObject::invokeMethod(pie, "dismiss");
    }

    // A busy slice (decision 46) shows a spinner where its icon would be,
    // turning while the speed is not Off; other slices show none.
    void busySlicesSpin()
    {
        QScopedPointer<QObject> root(create(QStringLiteral("ember")));
        QVERIFY(root);
        auto *window = qobject_cast<QQuickWindow *>(root.data());
        QVERIFY(QTest::qWaitForWindowExposed(window));
        QFile f(QStringLiteral(TEST_CONTROLS_MENU));
        QVERIFY(f.open(QIODevice::ReadOnly));
        QJsonObject doc = QJsonDocument::fromJson(f.readAll()).object();
        QJsonObject menu = doc.value(QStringLiteral("menu")).toObject();
        QJsonArray items = menu.value(QStringLiteral("items")).toArray();
        QJsonObject brightness = items.at(2).toObject();
        brightness.insert(QStringLiteral("busy"), true);
        items.replace(2, brightness);
        menu.insert(QStringLiteral("items"), items);
        doc.insert(QStringLiteral("menu"), menu);
        root->setProperty("menuJson", QString::fromUtf8(QJsonDocument(doc).toJson()));
        QObject *pie = root->property("controller").value<QObject *>();
        pie->setProperty("controlsAvailable", true);
        auto *view = root->property("view").value<QQuickItem *>();
        QVariant ok;
        QVERIFY(QMetaObject::invokeMethod(root.data(), "summonHover", Q_RETURN_ARG(QVariant, ok), Q_ARG(QVariant, Center.x()), Q_ARG(QVariant, Center.y())));
        QVERIFY2(ok.toBool(), qPrintable(pie->property("lastError").toString()));
        auto *look = view->property("lookItem").value<QQuickItem *>();
        const QVariantList slices = pie->property("levels").toList().constFirst().toMap().value(QStringLiteral("slices")).toList();
        for (int i = 0; i < slices.size(); ++i) {
            auto *slice = findItem(look, QStringLiteral("slice-0-%1").arg(i));
            QVERIFY(slice);
            auto *spinner = findItem(slice, QStringLiteral("busySpinner"));
            QVERIFY(spinner);
            QCOMPARE(spinner->isVisible(), slices.at(i).toMap().value(QStringLiteral("busy")).toBool());
        }
        auto *spinner = findItem(findItem(look, QStringLiteral("slice-0-2")), QStringLiteral("busySpinner"));
        QVERIFY(spinner->isVisible());
        const qreal start = spinner->rotation();
        QTRY_VERIFY(!qFuzzyCompare(spinner->rotation() + 1, start + 1)); // it turns
        QMetaObject::invokeMethod(pie, "dismiss");
    }

    // A slice's badge is drawn on its rim and said after its description.
    void badgesSitOnTheirSlices()
    {
        QScopedPointer<QObject> root(create(QStringLiteral("ember")));
        QVERIFY(root);
        auto *window = qobject_cast<QQuickWindow *>(root.data());
        QVERIFY(QTest::qWaitForWindowExposed(window));
        QJsonObject doc = QJsonDocument::fromJson(root->property("menuJson").toString().toUtf8()).object();
        doc.insert(QStringLiteral("version"), 2);
        QJsonObject menu = doc.value(QStringLiteral("menu")).toObject();
        QJsonArray items = menu.value(QStringLiteral("items")).toArray();
        QJsonObject first = items.at(0).toObject();
        first.insert(QStringLiteral("badge"), QStringLiteral("99+"));
        items.replace(0, first);
        menu.insert(QStringLiteral("items"), items);
        doc.insert(QStringLiteral("menu"), menu);
        root->setProperty("menuJson", QString::fromUtf8(QJsonDocument(doc).toJson()));
        QObject *pie = root->property("controller").value<QObject *>();
        QVariant ok;
        QVERIFY(QMetaObject::invokeMethod(root.data(), "summonHover", Q_RETURN_ARG(QVariant, ok), Q_ARG(QVariant, Center.x()), Q_ARG(QVariant, Center.y())));
        QVERIFY2(ok.toBool(), qPrintable(pie->property("lastError").toString()));
        auto *look = root->property("view").value<QQuickItem *>()->property("lookItem").value<QQuickItem *>();
        auto *slice = findItem(look, QStringLiteral("slice-0-0"));
        QVERIFY(slice);
        QVERIFY(!findItem(findItem(look, QStringLiteral("slice-0-1")), QStringLiteral("badge"))->isVisible());
        QAccessibleInterface *spoken = QAccessible::queryAccessibleInterface(slice);
        QVERIFY(spoken);
        QVERIFY(spoken->text(QAccessible::Description).endsWith(QStringLiteral("99+")));
        QMetaObject::invokeMethod(pie, "dismiss");
    }

    // A hubbed edge fan's hub text is centred where the engine says.
    void aFansHubTextSitsInItsVisibleHalf()
    {
        QScopedPointer<QObject> root(create(QStringLiteral("ember")));
        QVERIFY(root);
        auto *window = qobject_cast<QQuickWindow *>(root.data());
        QVERIFY(QTest::qWaitForWindowExposed(window));
        QObject *pie = root->property("controller").value<QObject *>();
        QVariant ok;
        QVERIFY(QMetaObject::invokeMethod(root.data(), "summonHubbedFan", Q_RETURN_ARG(QVariant, ok), Q_ARG(QVariant, 0), Q_ARG(QVariant, 400)));
        QVERIFY2(ok.toBool(), qPrintable(pie->property("lastError").toString()));
        auto *look = root->property("view").value<QQuickItem *>()->property("lookItem").value<QQuickItem *>();
        waitUntilSettled(look);
        if (QTest::currentTestFailed())
            return;
        auto *text = findItem(look, QStringLiteral("hubText"));
        QVERIFY(text);
        const QVariantMap lv = pie->property("levels").toList().at(0).toMap();
        QVERIFY(lv.value(QStringLiteral("hubTextX")).toDouble() > lv.value(QStringLiteral("x")).toDouble() + 1);
        const QPointF center = text->mapToScene(QPointF(text->width() / 2, text->height() / 2));
        QVERIFY(std::fabs(center.x() - lv.value(QStringLiteral("hubTextX")).toDouble()) < 1.5);
        QVERIFY(std::fabs(center.y() - lv.value(QStringLiteral("hubTextY")).toDouble()) < 1.5);
        // And keeps to the hub's visible half (live walk LW-39): a long name
        // shrinks, wraps or elides there rather than run over the rim.
        const QRectF box = text->mapRectToScene(QRectF(0, 0, text->width(), text->height()));
        const double hubR = lv.value(QStringLiteral("hubRadius")).toDouble();
        const double hubX = lv.value(QStringLiteral("x")).toDouble();
        QVERIFY(hubR > 0);
        QVERIFY2(box.left() >= hubX - 0.5 && box.right() <= hubX + hubR + 0.5,
                 qPrintable(QStringLiteral("text from %1 to %2, hub from %3 to %4").arg(box.left()).arg(box.right()).arg(hubX).arg(hubX + hubR)));
        QMetaObject::invokeMethod(pie, "dismiss");
    }

    // A corner fan's hub is cut to a quarter; the engine gives its text a box
    // there (hubTextWidth/Height, tick-tock-pie-engine#95, XC-1), and the
    // text stays inside it.
    void aCornerFansHubTextStaysInItsBox()
    {
        QScopedPointer<QObject> root(create(QStringLiteral("ember")));
        QVERIFY(root);
        auto *window = qobject_cast<QQuickWindow *>(root.data());
        QVERIFY(QTest::qWaitForWindowExposed(window));
        QObject *pie = root->property("controller").value<QObject *>();
        pie->setProperty("rememberZoom", false);
        QVariant ok;
        QVERIFY(QMetaObject::invokeMethod(root.data(), "summonHubbedCorner", Q_RETURN_ARG(QVariant, ok), Q_ARG(QVariant, 0), Q_ARG(QVariant, window->height())));
        QVERIFY2(ok.toBool(), qPrintable(pie->property("lastError").toString()));
        const QVariantMap lv = pie->property("levels").toList().at(0).toMap();
        if (!lv.contains(QStringLiteral("hubTextWidth")))
            QSKIP("the pinned pie engine has no hubTextWidth (tick-tock-pie-engine#95)");
        auto *look = root->property("view").value<QQuickItem *>()->property("lookItem").value<QQuickItem *>();
        waitUntilSettled(look);
        if (QTest::currentTestFailed())
            return;
        const double w = lv.value(QStringLiteral("hubTextWidth")).toDouble(), h = lv.value(QStringLiteral("hubTextHeight")).toDouble();
        const QPointF at(lv.value(QStringLiteral("hubTextX")).toDouble(), lv.value(QStringLiteral("hubTextY")).toDouble());
        const QRectF box(at.x() - w / 2 - 1, at.y() - h / 2 - 1, w + 2, h + 2);
        for (const char *name : {"hubName", "hubSub", "hubIcon"}) {
            auto *item = findItem(look, QString::fromLatin1(name));
            if (!item || !item->isVisible() || item->height() <= 0)
                continue;
            const QRectF r = item->mapRectToScene(QRectF(0, 0, item->width(), item->height()));
            QVERIFY2(box.contains(r), qPrintable(QStringLiteral("%1 at %2,%3 %4x%5, box %6,%7 %8x%9").arg(QLatin1String(name)).arg(r.x()).arg(r.y()).arg(r.width())
                                                     .arg(r.height()).arg(box.x()).arg(box.y()).arg(box.width()).arg(box.height())));
        }
        QMetaObject::invokeMethod(pie, "dismiss");
    }

    // The host keeps the surface up until the look has played the close.
    void theCloseIsReported()
    {
        QScopedPointer<QObject> root(create(QStringLiteral("ember")));
        QVERIFY(root);
        auto *window = qobject_cast<QQuickWindow *>(root.data());
        QVERIFY(QTest::qWaitForWindowExposed(window));
        QObject *pie = root->property("controller").value<QObject *>();
        QVariant ok;
        QVERIFY(QMetaObject::invokeMethod(root.data(), "summonHover", Q_RETURN_ARG(QVariant, ok), Q_ARG(QVariant, Center.x()), Q_ARG(QVariant, Center.y())));
        QVERIFY2(ok.toBool(), qPrintable(pie->property("lastError").toString()));
        auto *look = root->property("view").value<QQuickItem *>()->property("lookItem").value<QQuickItem *>();
        waitUntilSettled(look);
        if (QTest::currentTestFailed())
            return;
        QVERIFY(look->property("closeMs").toInt() > 0);
        auto *view = root->property("view").value<QQuickItem *>();
        QSignalSpy done(look, SIGNAL(closeDone()));
        QSignalSpy finished(view, SIGNAL(closeFinished(int)));
        QMetaObject::invokeMethod(pie, "dismiss");
        QCOMPARE(done.count(), 0);
        // PieView keeps the pie up while the look plays the close.
        QVERIFY(view->property("closing").toBool());
        QCOMPARE(finished.count(), 0);
        if (qEnvironmentVariableIsSet("TT_CLOSE_FRAME")) {
            QTest::qWait(look->property("closeMs").toInt() / 2);
            window->grabWindow().save(qEnvironmentVariable("TT_CLOSE_FRAME"));
        }
        QTRY_COMPARE(finished.count(), 1);
        QCOMPARE(done.count(), 1);
        QVERIFY(!view->property("closing").toBool());
        QCOMPARE(look->property("shown").toList().size(), 0);
    }

    // A destructive slice stays red when aimed: never the accent.
    void anAimedPullSliceStaysRed()
    {
        QScopedPointer<QObject> root(create(QStringLiteral("ember")));
        QVERIFY(root);
        auto *window = qobject_cast<QQuickWindow *>(root.data());
        QVERIFY(QTest::qWaitForWindowExposed(window));
        QJsonObject doc = QJsonDocument::fromJson(root->property("menuJson").toString().toUtf8()).object();
        doc.insert(QStringLiteral("version"), 2);
        QJsonObject menu = doc.value(QStringLiteral("menu")).toObject();
        QJsonArray items = menu.value(QStringLiteral("items")).toArray();
        items.replace(0, QJsonDocument::fromJson(R"({"id":"del","label":"Dismiss","control":{"type":"pull"},"action":{"type":"test.dismiss","args":{}}})").object());
        menu.insert(QStringLiteral("items"), items);
        doc.insert(QStringLiteral("menu"), menu);
        root->setProperty("menuJson", QString::fromUtf8(QJsonDocument(doc).toJson()));
        QObject *pie = root->property("controller").value<QObject *>();
        pie->setProperty("controlsAvailable", true);
        pie->setProperty("rememberZoom", false);
        QVariant ok;
        QVERIFY(QMetaObject::invokeMethod(root.data(), "summonContext", Q_RETURN_ARG(QVariant, ok), Q_ARG(QVariant, Center.x()), Q_ARG(QVariant, Center.y())));
        QVERIFY2(ok.toBool(), qPrintable(pie->property("lastError").toString()));
        auto *look = root->property("view").value<QQuickItem *>()->property("lookItem").value<QQuickItem *>();
        auto *slice = findItem(look, QStringLiteral("slice-0-0"));
        QVERIFY(slice);
        QTest::mouseMove(window, toward(Center, 0, 80));
        QTRY_COMPARE(pie->property("aimedIndex").toInt(), 0);
        QCOMPARE(slice->property("fill").toDouble(), 0.0);
        const QColor color = slice->property("restColor").value<QColor>();
        QVERIFY(color.red() > 200 && color.green() < 120 && color.alphaF() > 0.3);
        QMetaObject::invokeMethod(pie, "dismiss");
    }

    // A slice label breaks between words only.
    void aLongWordIsNeverSplit()
    {
        QScopedPointer<QObject> root(create(QStringLiteral("ember")));
        QVERIFY(root);
        auto *window = qobject_cast<QQuickWindow *>(root.data());
        QVERIFY(QTest::qWaitForWindowExposed(window));
        QJsonObject doc = QJsonDocument::fromJson(root->property("menuJson").toString().toUtf8()).object();
        QJsonObject menu = doc.value(QStringLiteral("menu")).toObject();
        QJsonArray items = menu.value(QStringLiteral("items")).toArray();
        QJsonObject first = items.at(0).toObject();
        first.insert(QStringLiteral("label"), QStringLiteral("Wallpaperconfigurationsettings"));
        first.remove(QStringLiteral("icon"));
        items.replace(0, first);
        menu.insert(QStringLiteral("items"), items);
        doc.insert(QStringLiteral("menu"), menu);
        root->setProperty("menuJson", QString::fromUtf8(QJsonDocument(doc).toJson()));
        QObject *pie = root->property("controller").value<QObject *>();
        QVariant ok;
        QVERIFY(QMetaObject::invokeMethod(root.data(), "summonHover", Q_RETURN_ARG(QVariant, ok), Q_ARG(QVariant, Center.x()), Q_ARG(QVariant, Center.y())));
        QVERIFY2(ok.toBool(), qPrintable(pie->property("lastError").toString()));
        auto *look = root->property("view").value<QQuickItem *>()->property("lookItem").value<QQuickItem *>();
        waitUntilSettled(look);
        if (QTest::currentTestFailed())
            return;
        auto *label = findItem(findItem(look, QStringLiteral("slice-0-0")), QStringLiteral("label"));
        QVERIFY(label && label->isVisible());
        QCOMPARE(label->property("lineCount").toInt(), 1);
        QVERIFY(label->property("contentWidth").toDouble() <= label->width() + 0.5);
        QMetaObject::invokeMethod(pie, "dismiss");
    }

    // Icons stay inside their slices, however narrow, and carry no caption.
    void iconsFitTheirSlices_data()
    {
        // Eight is the most a pie holds (rule 2.21: more become a list).
        QTest::addColumn<QString>("summon");
        QTest::addColumn<QPoint>("at");
        // y -1: the window's bottom edge, wherever the session puts it (a
        // real 1366x768 session clamps the window to 732 px; audit TH-28).
        QTest::newRow("edge fan") << QStringLiteral("summonBottomFan") << QPoint(640, -1);
        QTest::newRow("corner fan") << QStringLiteral("summonCornerFan") << QPoint(0, -1);
        QTest::newRow("full pie") << QStringLiteral("summonHover") << Center;
    }
    void iconsFitTheirSlices()
    {
        QFETCH(QString, summon);
        QFETCH(QPoint, at);
        const int count = 8;
        OneIconTheme oneIcon;
        QScopedPointer<QObject> root(create(QStringLiteral("ember")));
        QVERIFY(root);
        root->setProperty("menuJson", iconMenu(count));
        auto *window = qobject_cast<QQuickWindow *>(root.data());
        QVERIFY(QTest::qWaitForWindowExposed(window));
        QObject *pie = root->property("controller").value<QObject *>();
        pie->setProperty("rememberZoom", false);
        pie->setProperty("perceivedScale", 1.0); // whatever font is installed here
        if (at.y() < 0)
            at.setY(window->height());
        else if (at == Center && (window->width() < 2 * Center.x() || window->height() < 2 * Center.y()))
            at = QPoint(window->width() / 2, window->height() / 2);
        QVariant ok;
        QVERIFY(QMetaObject::invokeMethod(root.data(), summon.toLatin1().constData(), Q_RETURN_ARG(QVariant, ok), Q_ARG(QVariant, at.x()), Q_ARG(QVariant, at.y())));
        QVERIFY2(ok.toBool(), qPrintable(pie->property("lastError").toString()));
        auto *look = root->property("view").value<QQuickItem *>()->property("lookItem").value<QQuickItem *>();
        waitUntilSettled(look);
        if (QTest::currentTestFailed())
            return;
        const QVariantMap lv = pie->property("levels").toList().at(0).toMap();
        const QPointF hub(lv.value(QStringLiteral("x")).toDouble(), lv.value(QStringLiteral("y")).toDouble());
        const QVariantList slices = lv.value(QStringLiteral("slices")).toList();
        QCOMPARE(slices.size(), count);
        for (int i = 0; i < count; ++i) {
            auto *sliceItem = findItem(look, QStringLiteral("slice-0-%1").arg(i));
            QVERIFY(sliceItem);
            auto *icon = findItem(sliceItem, QStringLiteral("icon"));
            QVERIFY(icon);
            QVERIFY(icon->isVisible());
            QVERIFY2(icon->width() > 4, qPrintable(QStringLiteral("slice %1: icon %2 px").arg(i).arg(icon->width())));
            const QRectF box = icon->mapRectToScene(QRectF(0, 0, icon->width(), icon->height()));
            const QVariantMap slice = slices.at(i).toMap();
            const double from = slice.value(QStringLiteral("from")).toDouble();
            const double span = std::fmod(slice.value(QStringLiteral("to")).toDouble() - from + 720, 360);
            for (const QPointF &corner : {box.topLeft(), box.topRight(), box.bottomLeft(), box.bottomRight()}) {
                const QPointF d = corner - hub;
                const double angle = std::fmod(qRadiansToDegrees(std::atan2(d.x(), -d.y())) - from + 720, 360);
                QVERIFY2(angle <= span + 0.5 || angle >= 359.5, qPrintable(QStringLiteral("slice %1: corner at %2 of %3 degrees").arg(i).arg(angle).arg(span)));
                QVERIFY(std::hypot(d.x(), d.y()) <= lv.value(QStringLiteral("radius")).toDouble());
            }
        }
        if (qEnvironmentVariableIsSet("TT_ICON_SNAPSHOTS"))
            window->grabWindow().save(qEnvironmentVariable("TT_ICON_SNAPSHOTS") + QStringLiteral("/icons-%1.png").arg(summon));
        // A preview pill for the aimed slice only where its icon is below
        // Ember's normal size (33.6 px): never in a full pie at zoom 1, but in
        // a fan of eight, whose slices are too narrow for it. Outside the
        // rim and on screen.
        const bool small = summon != QStringLiteral("summonHover");
        const double angle = slices.at(2).toMap().value(QStringLiteral("center")).toDouble();
        QTest::mouseMove(window, toward(hub.toPoint(), angle, 0.75 * lv.value(QStringLiteral("radius")).toDouble()));
        QTRY_COMPARE(pie->property("aimedIndex").toInt(), 2);
        QTest::qWait(300); // past the pill's fade, so "not shown" is settled
        for (int i = 0; i < count; ++i) {
            auto *preview = findItem(findItem(look, QStringLiteral("slice-0-%1").arg(i)), QStringLiteral("preview"));
            QVERIFY(preview);
            if (!small || i != 2) {
                QVERIFY2(!preview->isVisible(), qPrintable(QString::number(i)));
                continue;
            }
            QTRY_COMPARE(preview->opacity(), 1.0);
            const QRectF pill = preview->mapRectToScene(QRectF(0, 0, preview->width(), preview->height()));
            QVERIFY(QRectF(0, 0, window->width(), window->height()).contains(pill));
            const QPointF d = pill.center() - hub;
            QVERIFY(std::hypot(d.x(), d.y()) - pill.width() / 2 >= lv.value(QStringLiteral("radius")).toDouble());
        }
        if (qEnvironmentVariableIsSet("TT_ICON_SNAPSHOTS"))
            window->grabWindow().save(qEnvironmentVariable("TT_ICON_SNAPSHOTS") + QStringLiteral("/preview-%1.png").arg(summon));
        QMetaObject::invokeMethod(pie, "dismiss");
    }

    // In a hollow ring (a file's icon stays in view) the aimed slice's name is
    // at the slice, in the pill with its icon (the maintainer, 2026-12-18); the
    // plate below the ring names the target until then. On screen also where a
    // ring at the top has no room outside: then inside the ring.
    void aHollowRingNamesItsSliceThere()
    {
        for (const int top : {260, 40}) {
            QScopedPointer<QObject> root(create(QStringLiteral("ember")));
            QVERIFY(root);
            auto *window = qobject_cast<QQuickWindow *>(root.data());
            QVERIFY(QTest::qWaitForWindowExposed(window));
            QObject *pie = root->property("controller").value<QObject *>();
            QVariant ok;
            QVERIFY(QMetaObject::invokeMethod(root.data(), "summonRound", Q_RETURN_ARG(QVariant, ok), Q_ARG(QVariant, 340), Q_ARG(QVariant, top)));
            QVERIFY(ok.toBool());
            auto *look = root->property("view").value<QQuickItem *>()->property("lookItem").value<QQuickItem *>();
            waitUntilSettled(look);
            if (QTest::currentTestFailed())
                return;
            const QVariantMap lv = pie->property("levels").toList().constLast().toMap();
            QVERIFY(lv.value(QStringLiteral("hollow")).toBool());
            const QPointF middle(lv.value(QStringLiteral("x")).toDouble(), lv.value(QStringLiteral("y")).toDouble());
            const double rim = lv.value(QStringLiteral("radius")).toDouble(), opening = lv.value(QStringLiteral("innerRadius")).toDouble();
            auto *plate = findItem(look, QStringLiteral("hublessPlate"));
            QVERIFY(plate);
            QTRY_VERIFY(plate->isVisible() && plate->opacity() > 0.99);
            // The pointer rests on the content the ring was summoned on (the
            // file's icon) first. At the top the ring is moved off it to fit,
            // and the pie engine aims nothing until the pointer moves from
            // there (the maintainer, 2026-12-25; its aimWaitsForMotion()), so
            // a first jump onto slice 0, over the content, aimed nothing.
            QTest::mouseMove(window, QPoint(340, top));
            const QVariantList slices = lv.value(QStringLiteral("slices")).toList();
            for (int i = 0; i < slices.size(); ++i) {
                const QVariantMap s = slices.at(i).toMap();
                if (!s.value(QStringLiteral("enabled")).toBool())
                    continue;
                QTest::mouseMove(window, toward(middle.toPoint(), s.value(QStringLiteral("center")).toDouble(), 0.9 * rim));
                QTRY_COMPARE(pie->property("aimedIndex").toInt(), i);
                auto *preview = findItem(findItem(look, QStringLiteral("slice-0-%1").arg(i)), QStringLiteral("preview"));
                QVERIFY(preview);
                QTRY_COMPARE(preview->opacity(), 1.0);
                QTRY_VERIFY(plate->opacity() < 0.01);
                auto *name = findItem(preview, QStringLiteral("previewName"));
                QVERIFY(name && name->isVisible());
                QCOMPARE(name->property("text").toString(), s.value(QStringLiteral("label")).toString());
                const QRectF pill = preview->mapRectToScene(QRectF(0, 0, preview->width(), preview->height()));
                QVERIFY2(QRectF(0, 0, window->width(), window->height()).contains(pill), qPrintable(QStringLiteral("slice %1 at top %2").arg(i).arg(top)));
                // Clear of the rim's band: all of it outside, or all inside.
                double nearest = 1e9, farthest = 0;
                for (double x = pill.left(); x <= pill.right(); x += 2) {
                    for (double y = pill.top(); y <= pill.bottom(); y += 2) {
                        const double d = QLineF(middle, QPointF(x, y)).length();
                        nearest = qMin(nearest, d);
                        farthest = qMax(farthest, d);
                    }
                }
                QVERIFY2(nearest >= rim || farthest <= opening, qPrintable(QStringLiteral("slice %1 at top %2: the pill from %3 to %4, the band %5 to %6").arg(i).arg(top).arg(nearest).arg(farthest).arg(opening).arg(rim)));
            }
            // Nothing aimed: the plate names the target again.
            QTest::mouseMove(window, middle.toPoint() + QPoint(30, 0));
            QTRY_COMPARE(pie->property("aimedIndex").toInt(), -1);
            QTRY_VERIFY(plate->opacity() > 0.99);
            QMetaObject::invokeMethod(pie, "dismiss");
        }
    }

    // A hubless fan's name plate sits 14 px past the rim (looks spec), and
    // leaves room for the bubble only where an icon drawn there gets one: a
    // fan of six has normal icons, a fan of eight does not.
    void thePlateMakesRoomOnlyForABubble_data()
    {
        QTest::addColumn<int>("count");
        QTest::addColumn<bool>("room");
        QTest::newRow("six") << 6 << false;
        QTest::newRow("eight") << 8 << true;
    }
    void thePlateMakesRoomOnlyForABubble()
    {
        QFETCH(int, count);
        QFETCH(bool, room);
        OneIconTheme icons;
        QScopedPointer<QObject> root(create(QStringLiteral("ember")));
        QVERIFY(root);
        root->setProperty("menuJson", iconMenu(count));
        auto *window = qobject_cast<QQuickWindow *>(root.data());
        QVERIFY(QTest::qWaitForWindowExposed(window));
        QObject *pie = root->property("controller").value<QObject *>();
        pie->setProperty("rememberZoom", false);
        pie->setProperty("perceivedScale", 1.0);
        QVariant ok;
        QVERIFY(QMetaObject::invokeMethod(root.data(), "summonHubless", Q_RETURN_ARG(QVariant, ok), Q_ARG(QVariant, 0), Q_ARG(QVariant, 400)));
        QVERIFY(ok.toBool());
        auto *look = root->property("view").value<QQuickItem *>()->property("lookItem").value<QQuickItem *>();
        waitUntilSettled(look);
        if (QTest::currentTestFailed())
            return;
        auto *plate = findItem(look, QStringLiteral("hublessPlate"));
        QVERIFY(plate && plate->isVisible());
        const double rim = pie->property("levels").toList().at(0).toMap().value(QStringLiteral("radius")).toDouble() * 1.129;
        const double gap = plate->mapRectToScene(QRectF(0, 0, plate->width(), plate->height())).left() - rim;
        const double expected = 14 + (room ? 33.6 + 3 * 6 : 0);
        QVERIFY2(std::abs(gap - expected) < 1.5, qPrintable(QStringLiteral("%1 past the rim, not %2").arg(gap).arg(expected)));
        QMetaObject::invokeMethod(pie, "dismiss");
    }

    // The icon bubble's bar is Ember's normal icon (maintainer, 2026-12-13:
    // "a more liberal range"; pie engine #120), at the environment's text
    // size: none at the normal size, though aiming draws the icon smaller;
    // one as soon as the pie is zoomed below it. The bubble never shows the
    // icon smaller than normal, and takes its margin from the engine.
    void theBubbleStartsBelowTheNormalIcon_data()
    {
        QTest::addColumn<int>("notches");
        QTest::addColumn<double>("perceived");
        QTest::addColumn<bool>("shown");
        QTest::newRow("normal") << 0 << 1.0 << false;
        QTest::newRow("a notch smaller") << -1 << 1.0 << true;
        QTest::newRow("much smaller") << -4 << 1.0 << true;
        QTest::newRow("larger") << 3 << 1.0 << false;
        QTest::newRow("larger text") << 0 << 1.5 << true;
    }
    void theBubbleStartsBelowTheNormalIcon()
    {
        QFETCH(int, notches);
        QFETCH(double, perceived);
        QFETCH(bool, shown);
        OneIconTheme icons;
        QScopedPointer<QObject> root(create(QStringLiteral("ember")));
        QVERIFY(root);
        root->setProperty("menuJson", iconMenu(8));
        auto *window = qobject_cast<QQuickWindow *>(root.data());
        QVERIFY(QTest::qWaitForWindowExposed(window));
        QObject *pie = root->property("controller").value<QObject *>();
        pie->setProperty("rememberZoom", false);
        pie->setProperty("perceivedScale", perceived);
        // PieView handed the engine Ember's bar.
        QCOMPARE(pie->property("minIconSize").toDouble(), 33.6);
        QVariant ok;
        QVERIFY(QMetaObject::invokeMethod(root.data(), "summonHover", Q_RETURN_ARG(QVariant, ok), Q_ARG(QVariant, Center.x()), Q_ARG(QVariant, Center.y())));
        QVERIFY(ok.toBool());
        if (notches != 0)
            QMetaObject::invokeMethod(pie, "zoomBy", Q_ARG(int, notches));
        auto *look = root->property("view").value<QQuickItem *>()->property("lookItem").value<QQuickItem *>();
        waitUntilSettled(look);
        if (QTest::currentTestFailed())
            return;
        const QVariantMap lv = pie->property("levels").toList().constFirst().toMap();
        const QPoint hub(lv.value(QStringLiteral("x")).toInt(), lv.value(QStringLiteral("y")).toInt());
        // From elsewhere first: a move to where the last test left the
        // pointer is no event.
        QTest::mouseMove(window, toward(hub, 45, 0.7 * lv.value(QStringLiteral("radius")).toDouble()));
        QTest::mouseMove(window, toward(hub, 90, 0.75 * lv.value(QStringLiteral("radius")).toDouble()));
        QTRY_COMPARE(pie->property("aimedIndex").toInt(), 2);
        QTest::qWait(300);
        auto *slice = findItem(look, QStringLiteral("slice-0-%1").arg(pie->property("aimedIndex").toInt()));
        auto *mark = findItem(slice, QStringLiteral("mark"));
        auto *preview = findItem(slice, QStringLiteral("preview"));
        QVERIFY(mark && preview);
        QVERIFY2(std::abs(mark->property("restSide").toDouble() - 33.6 * pie->property("zoom").toDouble()) < 0.01, qPrintable(QString::number(mark->property("restSide").toDouble())));
        QCOMPARE(preview->property("wanted").toBool(), shown);
        QCOMPARE(preview->isVisible(), shown);
        QVERIFY(std::abs(preview->property("iconSide").toDouble() - 33.6 * perceived) < 0.01);
        QVERIFY(std::abs(preview->width() - (33.6 * perceived + 2 * pie->property("previewMargin").toDouble())) < 0.01);
        QCOMPARE(pie->property("previewMargin").toDouble(), 6 * perceived);
        QMetaObject::invokeMethod(pie, "dismiss");
    }

    // A reel keeps Ember's tick ring round it, at its radius.
    void aReelKeepsTheTickRing()
    {
        QScopedPointer<QObject> root(create(QStringLiteral("ember")));
        QVERIFY(root);
        QStringList items;
        for (int i = 0; i < 12; ++i)
            items << QStringLiteral(R"({"id":"s%1","label":"S%1","action":{"type":"t","args":{}}})").arg(i);
        root->setProperty("menuJson", QStringLiteral(R"({"format":"org.ticktock.menu","version":2,"menu":{"id":"m","label":"M","items":[%1]}})").arg(items.join(QLatin1Char(','))));
        auto *window = qobject_cast<QQuickWindow *>(root.data());
        QVERIFY(QTest::qWaitForWindowExposed(window));
        QObject *pie = root->property("controller").value<QObject *>();
        pie->setProperty("controlsAvailable", true);
        QVariant ok;
        QVERIFY(QMetaObject::invokeMethod(root.data(), "summonContext", Q_RETURN_ARG(QVariant, ok), Q_ARG(QVariant, 640), Q_ARG(QVariant, 400)));
        QVERIFY2(ok.toBool(), qPrintable(pie->property("lastError").toString()));
        auto *look = root->property("view").value<QQuickItem *>()->property("lookItem").value<QQuickItem *>();
        auto *ring = findItem(look, QStringLiteral("reelRing"));
        QVERIFY(ring);
        QTRY_VERIFY(ring->isVisible());
        const QVariantMap lv = pie->property("levels").toList().constLast().toMap();
        QCOMPARE(ring->property("drawnRadius").toDouble(), lv.value(QStringLiteral("radius")).toDouble());
        auto *shape = findItem(look, QStringLiteral("reelRingShape"));
        QVERIFY(shape);

        // A zoom: the ring takes each notch's size at once, as the reel
        // tick-tock-controls draws does (the engine's radius), on screen, not
        // eased in by the stage's zoom scale; and after the zoom settles. It
        // is moved and scaled, never drawn again (round 30: its ticks were,
        // on every notch, and the reel's zoom lagged).
        const auto liveRadius = [&] {
            return pie->property("levels").toList().constLast().toMap().value(QStringLiteral("radius")).toDouble();
        };
        const auto drawnRadius = [&] {
            // The ring's inner edge at 3 o'clock, mapped to the look.
            const QPointF centre = shape->mapToItem(look, QPointF(0, 0));
            return QLineF(centre, shape->mapToItem(look, QPointF(shape->property("r0").toDouble(), 0))).length();
        };
        const double drawnAt = shape->property("r0").toDouble(), strokeAt = shape->property("zoom").toDouble();
        QSignalSpy redrawn(shape, SIGNAL(r0Changed()));
        QSignalSpy restroked(shape, SIGNAL(zoomChanged()));
        for (int i = 0; i < 3; ++i) {
            QMetaObject::invokeMethod(pie, "zoomBy", Q_ARG(int, 1));
            const double live = liveRadius();
            QVERIFY2(std::abs(drawnRadius() - live) < 0.5, qPrintable(QStringLiteral("notch %1: drawn %2, the reel's %3").arg(i).arg(drawnRadius()).arg(live)));
            QTest::qWait(60);
            QVERIFY2(std::abs(drawnRadius() - live) < 0.5, qPrintable(QStringLiteral("notch %1, easing: drawn %2, the reel's %3").arg(i).arg(drawnRadius()).arg(live)));
        }
        QTRY_VERIFY(!look->property("zoomSettling").toBool());
        const double settled = liveRadius();
        QVERIFY(settled > 1.1 * drawnAt);
        QVERIFY2(std::abs(drawnRadius() - settled) < 0.5, qPrintable(QStringLiteral("settled: drawn %1, the reel's %2").arg(drawnRadius()).arg(settled)));
        QCOMPARE(redrawn.size() + restroked.size(), 0);
        QCOMPARE(shape->property("r0").toDouble(), drawnAt);
        // Its strokes and ticks keep the pie's proportions.
        QVERIFY(std::abs(shape->scale() * strokeAt - pie->property("zoom").toDouble()) < 0.01);

        // While the control eases to its zoom, whoever draws it says where it
        // is (controlRingZoom), and the ring is there; 0 follows the engine.
        look->setProperty("controlRingZoom", pie->property("zoom").toDouble() * 0.9);
        QVERIFY(std::abs(drawnRadius() - settled * 0.9) < 0.01);
        look->setProperty("controlRingZoom", 0);
        QVERIFY(std::abs(drawnRadius() - settled) < 0.01);

        // How far it reaches, for the reel's orbits (Theme.controlRingOuter).
        QObject *theme = root->property("theme").value<QObject *>();
        qreal outer = 0;
        QVERIFY(QMetaObject::invokeMethod(theme, "controlRingOuter", Q_RETURN_ARG(qreal, outer), Q_ARG(qreal, settled), Q_ARG(qreal, pie->property("zoom").toDouble())));
        QVERIFY(std::abs(outer - (shape->property("r1").toDouble() + 1.5 * strokeAt / 2) * shape->scale()) < 0.01);
        // It goes with the pie.
        QMetaObject::invokeMethod(pie, "dismiss");
        QTRY_VERIFY(!ring->isVisible());
    }

    // A control has its own zoom (tick-tock-pie-engine's controlZoom,
    // controlRadius and controlCenter; controlGeometryChanged): a notch moves
    // the ring, and nothing else in the look hears of it. Near a screen's edge
    // the control moves in as it grows, and the ring with it: where the engine
    // puts it, or, while the control eases there, where its drawer says it is
    // (controlRingZoom, controlRingCenter).
    void aControlsOwnZoomMovesOnlyTheRing_data()
    {
        QTest::addColumn<QPoint>("at");
        QTest::addColumn<bool>("moves");
        QTest::newRow("in the middle") << QPoint(640, 400) << false;
        QTest::newRow("near the left edge") << QPoint(190, 400) << true;
        QTest::newRow("near a corner") << QPoint(1100, 620) << true;
    }
    void aControlsOwnZoomMovesOnlyTheRing()
    {
        QFETCH(QPoint, at);
        QFETCH(bool, moves);
        QScopedPointer<QObject> root(create(QStringLiteral("ember")));
        QVERIFY(root);
        QObject *pie = root->property("controller").value<QObject *>();
        if (!pie->property("separateControlZoom").isValid())
            QSKIP("this pie engine has no zoom of its own for a control");
        QStringList items;
        for (int i = 0; i < 12; ++i)
            items << QStringLiteral(R"({"id":"s%1","label":"S%1","action":{"type":"t","args":{}}})").arg(i);
        root->setProperty("menuJson", QStringLiteral(R"({"format":"org.ticktock.menu","version":2,"menu":{"id":"m","label":"M","items":[%1]}})").arg(items.join(QLatin1Char(','))));
        QVERIFY(QTest::qWaitForWindowExposed(qobject_cast<QQuickWindow *>(root.data())));
        pie->setProperty("controlsAvailable", true);
        pie->setProperty("rememberZoom", false);
        pie->setProperty("separateControlZoom", true);
        QVariant ok;
        QVERIFY(QMetaObject::invokeMethod(root.data(), "summonContext", Q_RETURN_ARG(QVariant, ok), Q_ARG(QVariant, at.x()), Q_ARG(QVariant, at.y())));
        QVERIFY2(ok.toBool(), qPrintable(pie->property("lastError").toString()));
        auto *look = root->property("view").value<QQuickItem *>()->property("lookItem").value<QQuickItem *>();
        auto *ring = findItem(look, QStringLiteral("reelRing"));
        auto *shape = findItem(look, QStringLiteral("reelRingShape"));
        QVERIFY(ring && shape);
        QTRY_VERIFY(ring->isVisible());
        QTest::qWait(400);
        const auto centre = [&] { return shape->mapToItem(look, QPointF(0, 0)); };
        const auto radius = [&] { return QLineF(centre(), shape->mapToItem(look, QPointF(shape->property("r0").toDouble(), 0))).length(); };
        const auto is = [](QPointF a, QPointF b) { return QLineF(a, b).length() < 0.01; };
        const QPointF from = pie->property("controlCenter").toPointF();
        const double zoomFrom = pie->property("controlZoom").toDouble(), radiusFrom = pie->property("controlRadius").toDouble();
        QVERIFY(is(centre(), from));
        QVERIFY(std::abs(radius() - radiusFrom) < 0.01);

        QSignalSpy changed(pie, SIGNAL(changed()));
        QSignalSpy levels(look, SIGNAL(shownChanged()));
        QSignalSpy redrawn(shape, SIGNAL(r0Changed()));
        QMetaObject::invokeMethod(pie, "zoomBy", Q_ARG(int, 3));
        const QPointF to = pie->property("controlCenter").toPointF();
        const double zoomTo = pie->property("controlZoom").toDouble(), radiusTo = pie->property("controlRadius").toDouble();
        QVERIFY(radiusTo > radiusFrom);
        QCOMPARE(!is(from, to), moves);
        QVERIFY(is(centre(), to));
        QVERIFY(std::abs(radius() - radiusTo) < 0.01);

        // The control eases there: the ring is where the control is drawn.
        for (int i = 0; i <= 10; ++i) {
            const double t = i / 10.0;
            const QPointF now = from + (to - from) * t;
            look->setProperty("controlRingZoom", zoomFrom + (zoomTo - zoomFrom) * t);
            look->setProperty("controlRingCenter", now);
            QVERIFY(is(centre(), now));
            QVERIFY(std::abs(radius() - (radiusFrom + (radiusTo - radiusFrom) * t)) < 0.01);
        }
        look->setProperty("controlRingZoom", 0);
        look->setProperty("controlRingCenter", QVariant());
        QVERIFY(is(centre(), to));
        QVERIFY(std::abs(radius() - radiusTo) < 0.01);

        QCOMPARE(changed.size() + levels.size() + redrawn.size(), 0);
        QVERIFY(!look->property("zoomSettling").toBool());
        QMetaObject::invokeMethod(pie, "dismiss");
        QTRY_VERIFY(!ring->isVisible());
    }

    // With the "plasma" source a tt- name draws the Plasma icon theme's
    // icon, live; the glyph where the theme has none of its names.
    void plasmaSourceUsesPlasmaIcons()
    {
        QTemporaryDir icons;
        QVERIFY(icons.isValid());
        QVERIFY(QDir(icons.path()).mkpath(QStringLiteral("fit/actions")));
        QFile index(icons.path() + QStringLiteral("/fit/index.theme"));
        QVERIFY(index.open(QIODevice::WriteOnly));
        index.write("[Icon Theme]\nName=fit\nDirectories=actions\n\n[actions]\nSize=24\nType=Scalable\nMaxSize=256\n");
        index.close();
        const QString glyph = QFINDTESTDATA("../icons/hicolor/scalable/actions/tt-apps.svg");
        for (const char *name : {"tt-apps", "tt-lasso", "applications-all"})
            QVERIFY(QFile::copy(glyph, icons.path() + QStringLiteral("/fit/actions/%1.svg").arg(QLatin1String(name))));
        const QStringList before = QIcon::themeSearchPaths();
        const QString themeBefore = QIcon::themeName();
        QIcon::setThemeSearchPaths({icons.path()});
        QIcon::setThemeName(QStringLiteral("fit"));
        auto restore = qScopeGuard([&] {
            QIcon::setThemeSearchPaths(before);
            QIcon::setThemeName(themeBefore);
        });
        QQmlEngine engine;
        engine.addImportPath(QStringLiteral(QML_IMPORT_DIR));
        QQmlComponent component(&engine);
        component.setData("import QtQuick\nimport org.ticktock.themes\nItem {\n"
                          "property var active: ActiveTheme\n"
                          "property var apps: ThemeIcon { name: 'tt-apps' }\n"
                          "property var lasso: ThemeIcon { name: 'tt-lasso' } }",
                          QUrl(QStringLiteral("file:///icons.qml")));
        QScopedPointer<QObject> root(component.create());
        QVERIFY2(root, qPrintable(component.errorString()));
        auto *active = root->property("active").value<QObject *>();
        auto *apps = root->property("apps").value<QObject *>();
        auto *lasso = root->property("lasso").value<QObject *>();
        QCOMPARE(apps->property("resolvedName").toString(), QStringLiteral("tt-apps"));
        active->setProperty("themeSource", QStringLiteral("plasma"));
        QCOMPARE(apps->property("resolvedName").toString(), QStringLiteral("applications-all"));
        QCOMPARE(lasso->property("resolvedName").toString(), QStringLiteral("tt-lasso"));
        QVERIFY(lasso->property("valid").toBool());
        active->setProperty("themeSource", QStringLiteral("ticktock"));
        QCOMPARE(apps->property("resolvedName").toString(), QStringLiteral("tt-apps"));
    }

    // Entering a submenu from the keyboard is heard once, as the submenu,
    // not also as a tick for the slice aimed in it (audit TH-13).
    void aSubmenuSoundsOnce()
    {
        QScopedPointer<QObject> root(create(QStringLiteral("ember")));
        QVERIFY(root);
        auto *window = qobject_cast<QQuickWindow *>(root.data());
        QVERIFY(QTest::qWaitForWindowExposed(window));
        QObject *pie = root->property("controller").value<QObject *>();
        QVariant ok;
        QVERIFY(QMetaObject::invokeMethod(root.data(), "summonContext", Q_RETURN_ARG(QVariant, ok), Q_ARG(QVariant, Center.x()), Q_ARG(QVariant, Center.y())));
        QVERIFY(ok.toBool());
        auto *look = root->property("view").value<QQuickItem *>()->property("lookItem").value<QQuickItem *>();
        waitUntilSettled(look);
        if (QTest::currentTestFailed())
            return;
        // Step to Apps (index 0, a submenu) and open it from the keyboard.
        for (int i = 0; i < 8 && pie->property("aimedIndex").toInt() != 0; ++i) {
            QMetaObject::invokeMethod(pie, "step", Q_ARG(int, 1));
            QTest::qWait(40);
        }
        QCOMPARE(pie->property("aimedIndex").toInt(), 0);
        QTest::qWait(200); // past every gap
        const int before = root->property("played").toStringList().size();
        QMetaObject::invokeMethod(pie, "select");
        QTest::qWait(100);
        QCOMPARE(pie->property("levels").toList().size(), 2);
        const QStringList heard = root->property("played").toStringList().mid(before);
        QVERIFY2(heard.size() == 1 && heard.first().startsWith(QLatin1String("submenu ")), qPrintable(heard.join(QStringLiteral(", "))));
        QMetaObject::invokeMethod(pie, "dismiss");
    }

    // A theme's own sound files are checked when it loads: one the playback
    // path would resample or refuse is listed in its warnings (audit TH-19).
    void soundFilesAreChecked()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString root = dir.path() + QStringLiteral("/petal");
        QDirIterator it(QStringLiteral(PETAL_DIR), QDir::Files, QDirIterator::Subdirectories);
        while (it.hasNext()) {
            const QString from = it.next();
            const QString to = root + from.mid(QStringLiteral(PETAL_DIR).size());
            QVERIFY(QDir().mkpath(QFileInfo(to).path()));
            QVERIFY(QFile::copy(from, to));
        }
        // A 44.1 kHz file in place of the paper rustle.
        QByteArray wav("RIFF\0\0\0\0WAVEfmt ", 16);
        auto u32 = [&wav](quint32 v) { wav.append(reinterpret_cast<const char *>(&v), 4); };
        auto u16 = [&wav](quint16 v) { wav.append(reinterpret_cast<const char *>(&v), 2); };
        u32(16); u16(1); u16(1); u32(44100); u32(88200); u16(2); u16(16);
        wav.append("data", 4); u32(4); u32(0);
        QFile rustle(root + QStringLiteral("/sounds/paper-rustle.wav"));
        QVERIFY(rustle.open(QIODevice::WriteOnly | QIODevice::Truncate));
        rustle.write(wav);
        rustle.close();
        auto load = [this](const QString &source) {
            QQmlComponent component(&m_engine);
            component.setData(QStringLiteral("import org.ticktock.themes\nTheme { source: \"%1\" }").arg(source).toUtf8(), QUrl(QStringLiteral("file:///wav.qml")));
            return component.create();
        };
        QScopedPointer<QObject> good(load(QStringLiteral(PETAL_DIR)));
        QVERIFY(good);
        QTRY_COMPARE(good->property("status").toInt(), 1);
        QVERIFY2(good->property("warnings").toStringList().filter(QStringLiteral("48 kHz")).isEmpty(), qPrintable(good->property("warnings").toStringList().join(QLatin1Char('\n'))));
        QScopedPointer<QObject> bad(load(root));
        QVERIFY(bad);
        QTRY_COMPARE(bad->property("status").toInt(), 1); // a warning, not a refusal
        const QStringList warnings = bad->property("warnings").toStringList().filter(QStringLiteral("sounds.feedback.open"));
        QVERIFY2(warnings.size() == 1 && warnings.first().contains(QLatin1String("44100")), qPrintable(bad->property("warnings").toStringList().join(QLatin1Char('\n'))));
    }

    // ThemePalette carries the theme's hairline and edge width (audit TH-24).
    void thePaletteCarriesStrokes()
    {
        QQmlComponent component(&m_engine);
        component.setData("import org.ticktock.themes\nThemePalette {}", QUrl(QStringLiteral("file:///strokes.qml")));
        QScopedPointer<QObject> palette(component.create());
        QVERIFY2(palette, qPrintable(component.errorString()));
        QCOMPARE(palette->property("edgeWidth").toReal(), 1.5); // Ember's shape.edgeWidth
        QCOMPARE(palette->property("hairline").value<QColor>(), QColor::fromRgba(0x1affffff)); // Ember's surfaceEdge
    }

    // Text links on the theme's pills (a notification's body) are readable:
    // WCAG AA, 4.5:1, against the surface, opaque and at the glass's opacity
    // over a black and a white desktop. The link is solid. It is told from
    // the plain text by its underline (tick-tock-notifications' e2e `links`),
    // not by its color: Ember's accent is 1.5:1 against its label.
    void linksAreReadableOnThePill()
    {
        QQmlComponent component(&m_engine);
        component.setData("import QtQml\nimport org.ticktock.themes\n"
                          "ThemePalette { readonly property real glass: ActiveTheme.theme.texture.opacity ?? 1 }",
                          QUrl(QStringLiteral("file:///links.qml")));
        QScopedPointer<QObject> palette(component.create());
        QVERIFY2(palette, qPrintable(component.errorString()));
        const QColor link = palette->property("link").value<QColor>();
        const QColor window = palette->property("window").value<QColor>();
        QCOMPARE(link, QColor(QStringLiteral("#ffb23f"))); // Ember's accent
        QCOMPARE(link.alpha(), 255);
        auto lin = [](double v) {
            return v <= 0.04045 ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4);
        };
        auto luminance = [&lin](const QColor &c) {
            return 0.2126 * lin(c.redF()) + 0.7152 * lin(c.greenF()) + 0.0722 * lin(c.blueF());
        };
        auto contrast = [&luminance](const QColor &a, const QColor &b) {
            const double la = luminance(a), lb = luminance(b);
            return (std::max(la, lb) + 0.05) / (std::min(la, lb) + 0.05);
        };
        auto over = [](const QColor &top, double alpha, const QColor &under) {
            return QColor::fromRgbF(top.redF() * alpha + under.redF() * (1 - alpha), top.greenF() * alpha + under.greenF() * (1 - alpha),
                                    top.blueF() * alpha + under.blueF() * (1 - alpha));
        };
        const double glass = palette->property("glass").toDouble();
        QCOMPARE(glass, 0.93); // Ember's
        for (const double alpha : {1.0, glass}) {
            for (const QColor &desktop : {QColor(Qt::black), QColor(Qt::white)}) {
                const QColor pill = over(window, alpha, desktop);
                const double ratio = contrast(link, pill);
                QVERIFY2(ratio >= 4.5, qPrintable(QStringLiteral("link %1 on the pill %2 (%3 over %4): %5:1")
                                                      .arg(link.name(), pill.name()).arg(alpha).arg(desktop.name()).arg(ratio, 0, 'f', 2)));
            }
        }
    }

    // One pie swapping for another in place (audit F-04; engine CloseReason
    // Swap and swappedIn): the leaving pie keeps its disc and hub while its
    // slices fold into the hub in about 90 ms, and the pie that takes its
    // place shows its hub at once, with no bloom.
    void aSwapFoldsInPlace()
    {
        QScopedPointer<QObject> root(create(QStringLiteral("ember")));
        QVERIFY(root);
        auto *window = qobject_cast<QQuickWindow *>(root.data());
        QVERIFY(QTest::qWaitForWindowExposed(window));
        QObject *pie = root->property("controller").value<QObject *>();
        if (pie->metaObject()->indexOfMethod("swapOut()") < 0)
            QSKIP("the pinned pie engine has no swapOut() (tick-tock-pie-engine#78)");
        QVariant ok;
        QVERIFY(QMetaObject::invokeMethod(root.data(), "summonContext", Q_RETURN_ARG(QVariant, ok), Q_ARG(QVariant, Center.x()), Q_ARG(QVariant, Center.y())));
        auto *view = root->property("view").value<QQuickItem *>();
        auto *look = view->property("lookItem").value<QQuickItem *>();
        waitUntilSettled(look);
        if (QTest::currentTestFailed())
            return;
        QSignalSpy finished(view, SIGNAL(closeFinished(int)));
        QElapsedTimer clock;
        clock.start();
        QMetaObject::invokeMethod(pie, "swapOut");
        QTRY_VERIFY(look->property("swapFold").toReal() < 1); // folding
        auto *hub = findItem(look, QStringLiteral("hub"));
        QVERIFY(hub && hub->isVisible());
        QCOMPARE(look->property("closeProgress").toReal(), 1.0); // the disc does not close
        QTRY_COMPARE(finished.size(), 1);
        QVERIFY2(clock.elapsed() < 400, qPrintable(QString::number(clock.elapsed())));

        pie->setProperty("swapIn", true);
        QVERIFY(QMetaObject::invokeMethod(root.data(), "summonContext", Q_RETURN_ARG(QVariant, ok), Q_ARG(QVariant, Center.x()), Q_ARG(QVariant, Center.y())));
        QVERIFY(pie->property("swappedIn").toBool());
        QCOMPARE(look->property("hubProgress").toReal(), 1.0); // no bloom
        QTRY_COMPARE(look->property("swapFold").toReal(), 1.0); // the slices unfolded
        QMetaObject::invokeMethod(pie, "dismiss");
    }

    // The same between two programs (motion study "From a context pie to the
    // home pie", 2026-12-16): the disc that gives way waits, empty, until its
    // host takes the window away, and the pie that comes holds back until the
    // other one has folded. It is open, and drawn, all the while.
    void aSwapBetweenProgramsWaits()
    {
        QScopedPointer<QObject> root(create(QStringLiteral("ember")));
        QVERIFY(root);
        auto *window = qobject_cast<QQuickWindow *>(root.data());
        QVERIFY(QTest::qWaitForWindowExposed(window));
        QObject *pie = root->property("controller").value<QObject *>();
        if (pie->metaObject()->indexOfMethod("swapOut()") < 0)
            QSKIP("the pinned pie engine has no swapOut() (tick-tock-pie-engine#78)");
        const auto summon = [&] {
            QVariant ok;
            QMetaObject::invokeMethod(root.data(), "summonContext", Q_RETURN_ARG(QVariant, ok), Q_ARG(QVariant, Center.x()), Q_ARG(QVariant, Center.y()));
            return ok.toBool();
        };
        QVERIFY(summon());
        auto *view = root->property("view").value<QQuickItem *>();
        auto *look = view->property("lookItem").value<QQuickItem *>();
        waitUntilSettled(look);
        if (QTest::currentTestFailed())
            return;

        // The one that goes.
        look->setProperty("swapHolds", true);
        QSignalSpy finished(view, SIGNAL(closeFinished(int)));
        QMetaObject::invokeMethod(pie, "swapOut");
        QTRY_COMPARE(finished.size(), 1);
        QTest::qWait(150);
        auto *hub = findItem(look, QStringLiteral("hub"));
        QVERIFY(hub && hub->isVisible()); // the empty disc is still there
        QCOMPARE(look->property("swapFold").toReal(), 0.0);

        // The one that comes, 200 ms before the other has folded.
        QElapsedTimer clock;
        clock.start();
        look->setProperty("swapAt", double(QDateTime::currentMSecsSinceEpoch() + 200));
        pie->setProperty("swapIn", true);
        QVERIFY(summon());
        QVERIFY(pie->property("open").toBool());
        QVERIFY(look->property("_swapWaiting").toBool());
        QTest::qWait(80);
        QVERIFY(look->property("_swapWaiting").toBool());
        QCOMPARE(look->property("swapFold").toReal(), 0.0);
        QTRY_VERIFY(!look->property("_swapWaiting").toBool());
        QVERIFY2(clock.elapsed() >= 190, qPrintable(QString::number(clock.elapsed())));
        QTRY_COMPARE(look->property("swapFold").toReal(), 1.0);

        // The next pie is an ordinary one: nothing of it is left.
        QMetaObject::invokeMethod(pie, "dismiss");
        QTRY_COMPARE(finished.size(), 2);
        pie->setProperty("swapIn", false);
        QVERIFY(summon());
        QVERIFY(!look->property("_swapWaiting").toBool());
        QCOMPARE(look->property("swapFold").toReal(), 1.0);
        QMetaObject::invokeMethod(pie, "dismiss");
    }

    // What is aimed is announced once; a live line changing under it is only
    // described (the pie engine's rule, audit PE-08). A long line takes a
    // third line in the hub rather than elide at 1x (the pull's line).
    void anAimIsAnnouncedOnce()
    {
        QScopedPointer<QObject> root(create(QStringLiteral("ember")));
        QVERIFY(root);
        auto *window = qobject_cast<QQuickWindow *>(root.data());
        QVERIFY(QTest::qWaitForWindowExposed(window));
        QObject *pie = root->property("controller").value<QObject *>();
        QVariant ok;
        QVERIFY(QMetaObject::invokeMethod(root.data(), "summonContext", Q_RETURN_ARG(QVariant, ok), Q_ARG(QVariant, Center.x()), Q_ARG(QVariant, Center.y())));
        auto *look = root->property("view").value<QQuickItem *>()->property("lookItem").value<QQuickItem *>();
        waitUntilSettled(look);
        if (QTest::currentTestFailed())
            return;
        QSignalSpy announced(look, SIGNAL(announced(QString)));
        // Windows (index 1): a plain item.
        for (int i = 0; i < 8 && pie->property("aimedIndex").toInt() != 1; ++i)
            QMetaObject::invokeMethod(pie, "step", Q_ARG(int, 1));
        QCOMPARE(pie->property("aimedIndex").toInt(), 1);
        QTRY_VERIFY(!announced.isEmpty());
        const int afterAim = announced.size();
        bool set = false;
        const QStringList path{QStringLiteral("windows")};
        for (const char *value : {"56%", "57%"}) {
            QMetaObject::invokeMethod(pie, "setDescription", Q_RETURN_ARG(bool, set), Q_ARG(QStringList, path),
                                      Q_ARG(QString, QString::fromLatin1(value)), Q_ARG(QVariant, QVariant()));
            QVERIFY(set);
            QTest::qWait(20);
        }
        QCOMPARE(announced.size(), afterAim); // described, not announced again
        QCOMPARE(QQmlProperty::read(look, QStringLiteral("Accessible.description"), qmlContext(look)).toString(), QStringLiteral("57%"));

        // The engine's line during a pull past the rim, at Ember's 1x hub.
        const QString longLine = QStringLiteral("Release early to cancel");
        QMetaObject::invokeMethod(pie, "setDescription", Q_RETURN_ARG(bool, set), Q_ARG(QStringList, path),
                                  Q_ARG(QString, longLine), Q_ARG(QVariant, QVariant()));
        auto *sub = findItem(look, QStringLiteral("hubSub"));
        QVERIFY(sub);
        QTRY_COMPARE(sub->property("text").toString(), longLine);
        QVERIFY2(!sub->property("truncated").toBool(), "the hub's second line elided");
        QMetaObject::invokeMethod(pie, "dismiss");
    }

    // A folder theme follows its theme.json on disk: an author's edit shows
    // without restarting (audit TH-21).
    void aFolderThemeFollowsItsFile()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString root = dir.path() + QStringLiteral("/petal");
        QDirIterator it(QStringLiteral(PETAL_DIR), QDir::Files, QDirIterator::Subdirectories);
        while (it.hasNext()) {
            const QString from = it.next();
            const QString to = root + from.mid(QStringLiteral(PETAL_DIR).size());
            QVERIFY(QDir().mkpath(QFileInfo(to).path()));
            QVERIFY(QFile::copy(from, to));
            QFile::setPermissions(to, QFile::ReadOwner | QFile::WriteOwner);
        }
        QQmlComponent component(&m_engine);
        component.setData(QStringLiteral("import org.ticktock.themes\nTheme { source: \"%1\" }").arg(root).toUtf8(), QUrl(QStringLiteral("file:///watch.qml")));
        QScopedPointer<QObject> theme(component.create());
        QVERIFY(theme);
        QTRY_COMPARE(theme->property("status").toInt(), 1);
        const QString before = theme->property("name").toString();
        QFile json(root + QStringLiteral("/theme.json"));
        QVERIFY(json.open(QIODevice::ReadOnly));
        QByteArray text = json.readAll();
        json.close();
        QVERIFY(text.contains(QStringLiteral("\"name\": \"%1\"").arg(before).toUtf8()));
        text.replace(QStringLiteral("\"name\": \"%1\"").arg(before).toUtf8(), "\"name\": \"Petal, edited\"");
        QVERIFY(json.open(QIODevice::WriteOnly | QIODevice::Truncate));
        json.write(text);
        json.close();
        QTRY_COMPARE(theme->property("name").toString(), QStringLiteral("Petal, edited"));
    }

    // A rotating pull (pie engine #104, decision 17 refined, 2026-12-10)
    // turns the ring: the look draws the turn at once rather than morphing
    // to it, its clock ticks turn with the ring, and every label keeps the
    // size it has at its slice's own angle.
    void aRotatingPullTurnsTheRingAsOne()
    {
        QScopedPointer<QObject> root(create(QStringLiteral("ember")));
        QVERIFY(root);
        auto *window = qobject_cast<QQuickWindow *>(root.data());
        QVERIFY(QTest::qWaitForWindowExposed(window));
        QObject *pie = root->property("controller").value<QObject *>();
        if (pie->metaObject()->indexOfMethod("setPullAngle(int,qreal)") < 0)
            QSKIP("the pinned pie engine has no setPullAngle() (tick-tock-pie-engine#104)");
        QVariant ok;
        QVERIFY(QMetaObject::invokeMethod(root.data(), "summonPull", Q_RETURN_ARG(QVariant, ok), Q_ARG(QVariant, Center.x()), Q_ARG(QVariant, Center.y())));
        QVERIFY2(ok.toBool(), qPrintable(pie->property("lastError").toString()));
        auto *look = root->property("view").value<QQuickItem *>()->property("lookItem").value<QQuickItem *>();
        waitUntilSettled(look);
        if (QTest::currentTestFailed())
            return;
        const auto sizes = [&] {
            QList<qreal> out;
            for (int i = 0; i < 4; ++i) {
                auto *slice = findItem(look, QStringLiteral("slice-0-%1").arg(i));
                auto *label = slice ? findItem(slice, QStringLiteral("label")) : nullptr;
                out << (label && label->isVisible() ? label->property("font").value<QFont>().pixelSize() : -1);
            }
            return out;
        };
        const auto ticks = [&] {
            QList<int> out;
            auto *rim = findItem(look, QStringLiteral("rim-0"));
            for (const QVariant &a : rim ? rim->property("minorAngles").toList() : QVariantList())
                out << (qRound(a.toReal() * 100) % 36000 + 36000) % 36000;
            std::sort(out.begin(), out.end());
            return out;
        };
        const QList<qreal> before = sizes();
        QVERIFY2(!before.contains(-1), qPrintable(QString::number(before.indexOf(-1))));
        const QList<int> ticksBefore = ticks();

        const QVariantMap level0 = pie->property("levels").toList().value(0).toMap();
        const QPointF hub(level0.value(QStringLiteral("x")).toReal(), level0.value(QStringLiteral("y")).toReal());
        auto *deleteSlice = findItem(look, QStringLiteral("slice-0-2"));
        QVERIFY(deleteSlice);
        const qreal ownCenter = deleteSlice->property("s").toMap().value(QStringLiteral("center")).toReal();
        // Where the pulled slice's mark is drawn, as an angle from the hub
        // (clockwise from 12 o'clock).
        const auto drawnAngle = [&] {
            auto *mark = findItem(deleteSlice, QStringLiteral("mark"));
            const QPointF c = mark->mapToItem(look, QPointF(mark->width() / 2, mark->height() / 2));
            return std::fmod(std::atan2(c.x() - hub.x(), -(c.y() - hub.y())) * 180 / M_PI + 360, 360.0);
        };
        // Whether every label shown is upright on screen.
        const auto upright = [&] {
            for (int i = 0; i < 4; ++i) {
                auto *label = findItem(findItem(look, QStringLiteral("slice-0-%1").arg(i)), QStringLiteral("label"));
                if (label && label->isVisible()) {
                    const QPointF l = label->mapToItem(look, QPointF(0, 0)), r = label->mapToItem(look, QPointF(label->width(), 0));
                    if (std::abs(l.y() - r.y()) > 0.5)
                        return false;
                }
            }
            return true;
        };
        // Engine #117: ThemedLook declares turnsRingByTransform, so the
        // turn is PieController.ringTurn and `levels` keeps its angles.
        const bool byTransform = pie->property("ringTurnTransform").toBool();
        if (pie->metaObject()->indexOfProperty("ringTurnTransform") >= 0)
            QVERIFY(byTransform);

        bool turned = false;
        QVERIFY(QMetaObject::invokeMethod(pie, "setPullAngle", Q_RETURN_ARG(bool, turned), Q_ARG(int, 2), Q_ARG(qreal, 60)));
        QVERIFY(turned);
        QTest::qWait(30);
        QCOMPARE(look->property("formProgress").toReal(), 1.0); // no morph: the turn is drawn at once
        QCOMPARE(sizes(), before);
        if (byTransform) {
            const qreal turn = pie->property("ringTurn").toReal();
            QVERIFY(turn != 0);
            QCOMPARE(pie->property("ringTurnLevel").toInt(), 0);
            QCOMPARE(pie->property("levels").toList().value(0).toMap().value(QStringLiteral("rotation")).toReal(), 0.0);
            QCOMPARE(deleteSlice->property("s").toMap().value(QStringLiteral("center")).toReal(), ownCenter);
            // Drawn where the pull points, turned by one transform.
            QVERIFY2(std::abs(drawnAngle() - 60) < 1, qPrintable(QString::number(drawnAngle())));
            QVERIFY(upright());
            // The clock ticks keep their angles in the ring that turns.
            QCOMPARE(ticks(), ticksBefore);
            // A move under way re-emits no `levels`: nothing is rebuilt.
            QSignalSpy changed(pie, SIGNAL(changed()));
            QSignalSpy turnedAgain(pie, SIGNAL(ringTurnChanged()));
            QVERIFY(QMetaObject::invokeMethod(pie, "setPullAngle", Q_RETURN_ARG(bool, turned), Q_ARG(int, 2), Q_ARG(qreal, 80)));
            QVERIFY(turnedAgain.size() >= 1);
            QCOMPARE(changed.size(), 0);
            QTest::qWait(30);
            QVERIFY2(std::abs(drawnAngle() - 80) < 1, qPrintable(QString::number(drawnAngle())));
            QVERIFY(upright());
            QCOMPARE(sizes(), before);
        } else {
            const qreal rotation = pie->property("levels").toList().value(0).toMap().value(QStringLiteral("rotation")).toReal();
            QVERIFY(rotation != 0);
            QCOMPARE(deleteSlice->property("s").toMap().value(QStringLiteral("center")).toReal(), 60.0);
            QList<int> expected;
            for (const int a : ticksBefore)
                expected << ((a + qRound(rotation * 100)) % 36000 + 36000) % 36000;
            std::sort(expected.begin(), expected.end());
            QCOMPARE(ticks(), expected);
        }

        QMetaObject::invokeMethod(pie, "endPull");
        if (byTransform)
            QTRY_COMPARE(pie->property("ringTurn").toReal(), 0.0);
        else
            QTRY_COMPARE(pie->property("levels").toList().value(0).toMap().value(QStringLiteral("rotation")).toReal(), 0.0);
        QTest::qWait(30);
        QCOMPARE(look->property("formProgress").toReal(), 1.0);
        QVERIFY2(std::abs(drawnAngle() - ownCenter) < 1, qPrintable(QString::number(drawnAngle())));
        QCOMPARE(sizes(), before);
        QCOMPARE(ticks(), ticksBefore);
        QMetaObject::invokeMethod(pie, "dismiss");
    }

    // A zoom is drawn as a scale of the pie about its hub, and rebuilt once
    // when it settles (maintainer, 2026-12-13: "zoom is incredibly laggy";
    // each notch rebuilt every slice, 15 to 22 ms of QML on the Dell).
    void aZoomIsAScaleUntilItSettles()
    {
        QScopedPointer<QObject> root(create(QStringLiteral("ember")));
        QVERIFY(root);
        auto *window = qobject_cast<QQuickWindow *>(root.data());
        QVERIFY(QTest::qWaitForWindowExposed(window));
        QObject *pie = root->property("controller").value<QObject *>();
        QVariant ok;
        QVERIFY(QMetaObject::invokeMethod(root.data(), "summonHover", Q_RETURN_ARG(QVariant, ok), Q_ARG(QVariant, Center.x()), Q_ARG(QVariant, Center.y())));
        QVERIFY(ok.toBool());
        auto *look = root->property("view").value<QQuickItem *>()->property("lookItem").value<QQuickItem *>();
        waitUntilSettled(look);
        if (QTest::currentTestFailed())
            return;
        const QVariantMap lv = pie->property("levels").toList().constFirst().toMap();
        const QPointF hub(lv.value(QStringLiteral("x")).toReal(), lv.value(QStringLiteral("y")).toReal());
        // How far slice 0's mark is drawn from the hub, on screen.
        const auto reach = [&] {
            auto *mark = findItem(findItem(look, QStringLiteral("slice-0-0")), QStringLiteral("mark"));
            return QLineF(hub, mark->mapToItem(look, QPointF(mark->width() / 2, mark->height() / 2))).length();
        };
        const double before = reach();
        const double zoom0 = pie->property("zoom").toDouble();
        QSignalSpy rebuilt(look, SIGNAL(shownChanged()));
        for (int i = 0; i < 3; ++i) {
            QMetaObject::invokeMethod(pie, "zoomBy", Q_ARG(int, 1));
            QTest::qWait(40);
        }
        const double zoom1 = pie->property("zoom").toDouble();
        QVERIFY(zoom1 > zoom0);
        // Under way: nothing rebuilt, the drawn zoom where it started.
        QVERIFY(look->property("zoomSettling").toBool());
        QCOMPARE(rebuilt.size(), 0);
        QCOMPARE(look->property("zoom").toDouble(), zoom0);
        // Once the ease has run, drawn at the new size by the scale alone.
        QTRY_VERIFY(std::abs(look->property("zoomScale").toDouble() - zoom1 / zoom0) < 1e-6);
        QCOMPARE(rebuilt.size(), 0);
        const double scaled = reach();
        QVERIFY2(std::abs(scaled - before * zoom1 / zoom0) < 1.5, qPrintable(QStringLiteral("%1 vs %2").arg(scaled).arg(before * zoom1 / zoom0)));
        // Settled: rebuilt once at the new zoom, the same size on screen.
        QTRY_VERIFY(!look->property("zoomSettling").toBool());
        QCOMPARE(rebuilt.size(), 1);
        QCOMPARE(look->property("zoom").toDouble(), zoom1);
        QCOMPARE(look->property("zoomScale").toDouble(), 1.0);
        QVERIFY2(std::abs(reach() - scaled) < 1.5, qPrintable(QStringLiteral("%1 vs %2").arg(reach()).arg(scaled)));
        QMetaObject::invokeMethod(pie, "dismiss");
    }

    // A disabled row keeps the list's plate and dims only its text: over a
    // busy desktop it shows no more of what is behind than an enabled row
    // (live walk shift-list-2: Kate's find bar and the notification pill's
    // list let the window behind show through their greyed rows).
    void aDisabledRowKeepsTheListsPlate_data()
    {
        QTest::addColumn<QString>("name");
        QTest::newRow("ember") << QStringLiteral("ember");
        QTest::newRow("petal") << QStringLiteral("petal");
    }
    void aDisabledRowKeepsTheListsPlate()
    {
        QFETCH(QString, name);
        QScopedPointer<QObject> root(create(name));
        QVERIFY(root);
        root->setProperty("busy", true);
        auto *window = qobject_cast<QQuickWindow *>(root.data());
        QVERIFY(QTest::qWaitForWindowExposed(window));
        QObject *pie = root->property("controller").value<QObject *>();
        QVariant ok;
        QVERIFY(QMetaObject::invokeMethod(root.data(), "summonDisabledList", Q_RETURN_ARG(QVariant, ok), Q_ARG(QVariant, Center.x()), Q_ARG(QVariant, Center.y())));
        QVERIFY2(ok.toBool(), qPrintable(pie->property("lastError").toString()));
        QVERIFY(pie->property("listForm").toBool());
        auto *look = root->property("view").value<QQuickItem *>()->property("lookItem").value<QQuickItem *>();
        QTest::qWait(600); // past the opening
        const QImage image = window->grabWindow();
        const qreal dpr = image.devicePixelRatio();
        const int aimed = pie->property("aimedIndex").toInt();
        // How far a row's plate differs over a black and a white stripe: what
        // shows through it. Sampled on its right, clear of the text.
        const auto through = [&](int i) {
            auto *row = findItem(look, QStringLiteral("row-0-%1").arg(i));
            if (!row)
                return -1;
            const QRectF r = row->mapRectToScene(QRectF(0, 0, row->width(), row->height()));
            int black = int(r.right()) - 20;
            while ((black / 6) % 2 != 0)
                --black;
            black = black / 6 * 6 + 3; // the middle of a black stripe
            const int white = black - 6; // and of the white one before it
            const int y = int(r.center().y());
            const QColor a = image.pixelColor(QPoint(int(black * dpr), int(y * dpr)));
            const QColor b = image.pixelColor(QPoint(int(white * dpr), int(y * dpr)));
            return std::max({std::abs(a.red() - b.red()), std::abs(a.green() - b.green()), std::abs(a.blue() - b.blue())});
        };
        int reference = -1;
        for (int i : {0, 3, 4}) {
            if (i != aimed) {
                reference = through(i);
                break;
            }
        }
        QVERIFY(reference >= 0);
        for (int i : {1, 2}) {
            QVERIFY(i != aimed);
            const int seen = through(i);
            QVERIFY2(seen >= 0 && seen <= reference + 4, qPrintable(QStringLiteral("row %1 shows %2 of the stripes, an enabled row %3").arg(i).arg(seen).arg(reference)));
            auto *row = findItem(look, QStringLiteral("row-0-%1").arg(i));
            auto *label = findItem(row, QStringLiteral("rowLabel"));
            QVERIFY(label);
            QVERIFY(label->opacity() < 1); // the text is what dims
        }
        QMetaObject::invokeMethod(pie, "dismiss");
    }

    // A list is its plate (live walk shift-list-2): drawn over a black and
    // then a white desktop, every pixel outside the plate is the desktop and
    // every pixel inside it lets the desktop through by the same amount, the
    // disc's glass (the maintainer, 2026-12-10: "Make the list glassy too";
    // Ember 0.93, Petal opaque). Each row was its own
    // translucent rectangle with a border, and Qt Quick draws no fill under
    // a border: the seams showed the window behind as white dashes. Covers a
    // disabled row and a gap, and a list summoned fresh, right after a pie
    // closed, and in place of an open pie (no leftover pie layers).
    void aListIsItsPlate_data()
    {
        QTest::addColumn<QString>("name");
        QTest::addColumn<QString>("before");
        for (const QString &name : {QStringLiteral("ember"), QStringLiteral("petal")}) {
            QTest::addRow("%s fresh", qPrintable(name)) << name << QString();
            QTest::addRow("%s after a pie closed", qPrintable(name)) << name << QStringLiteral("closed");
            QTest::addRow("%s over an open pie", qPrintable(name)) << name << QStringLiteral("open");
        }
    }
    void aListIsItsPlate()
    {
        QFETCH(QString, name);
        QFETCH(QString, before);
        QScopedPointer<QObject> root(create(name));
        QVERIFY(root);
        root->setProperty("ground", QColor(Qt::black));
        auto *window = qobject_cast<QQuickWindow *>(root.data());
        QVERIFY(QTest::qWaitForWindowExposed(window));
        QObject *pie = root->property("controller").value<QObject *>();
        QVariant ok;
        if (!before.isEmpty()) {
            QVERIFY(QMetaObject::invokeMethod(root.data(), "summonContext", Q_RETURN_ARG(QVariant, ok), Q_ARG(QVariant, Center.x()), Q_ARG(QVariant, Center.y())));
            QVERIFY2(ok.toBool(), qPrintable(pie->property("lastError").toString()));
            QTest::qWait(400);
            if (before == QLatin1String("closed"))
                QMetaObject::invokeMethod(pie, "dismiss");
        }
        QVERIFY(QMetaObject::invokeMethod(root.data(), "summonPlateList", Q_RETURN_ARG(QVariant, ok), Q_ARG(QVariant, Center.x()), Q_ARG(QVariant, Center.y())));
        QVERIFY2(ok.toBool(), qPrintable(pie->property("lastError").toString()));
        QVERIFY(pie->property("listForm").toBool());
        auto *look = root->property("view").value<QQuickItem *>()->property("lookItem").value<QQuickItem *>();
        QTest::qWait(800); // past the opening and any closing
        auto *plate = findItem(look, QStringLiteral("listPlate-0"));
        QVERIFY(plate && plate->isVisible());
        const QRectF r = plate->mapRectToScene(QRectF(0, 0, plate->width(), plate->height()));
        QVERIFY(r.width() > 0 && r.height() > 0);
        const qreal corner = plate->property("radius").toReal() + 1;
        const qreal glass = plate->property("glass").toReal();
        QVERIFY(glass > 0 && glass <= 1);
        // What a white desktop adds over a black one, through the glass.
        const int through = qRound(255 * (1 - glass));
        const QImage overBlack = window->grabWindow().convertToFormat(QImage::Format_RGB32);
        root->setProperty("ground", QColor(Qt::white));
        QTest::qWait(50);
        const QImage overWhite = window->grabWindow().convertToFormat(QImage::Format_RGB32);
        QCOMPARE(overWhite.size(), overBlack.size());
        const qreal dpr = overBlack.devicePixelRatio();
        const auto diff = [](QRgb a, QRgb b) {
            return std::max({std::abs(qRed(a) - qRed(b)), std::abs(qGreen(a) - qGreen(b)), std::abs(qBlue(a) - qBlue(b))});
        };
        // How far a pixel over white and over black stray from the glass.
        const auto offGlass = [through](QRgb overBlack, QRgb overWhite) {
            return std::max({std::abs(qRed(overWhite) - qRed(overBlack) - through),
                             std::abs(qGreen(overWhite) - qGreen(overBlack) - through),
                             std::abs(qBlue(overWhite) - qBlue(overBlack) - through)});
        };
        int worst = 0;
        int outside = 0, inside = 0;
        QPoint firstOutside, firstInside;
        for (int py = 0; py < overBlack.height(); ++py) {
            const QRgb *b = reinterpret_cast<const QRgb *>(overBlack.constScanLine(py));
            const QRgb *w = reinterpret_cast<const QRgb *>(overWhite.constScanLine(py));
            for (int px = 0; px < overBlack.width(); ++px) {
                const QPointF p(px / dpr, py / dpr);
                if (!r.adjusted(-2, -2, 2, 2).contains(p)) {
                    if (diff(b[px], qRgb(0, 0, 0)) > 2 || diff(w[px], qRgb(255, 255, 255)) > 2) {
                        if (outside++ == 0)
                            firstOutside = QPoint(px, py);
                    }
                    continue;
                }
                const QRectF in = r.adjusted(1, 1, -1, -1);
                if (!in.contains(p))
                    continue; // the edge's antialiasing
                const bool nearCorner = (p.x() < in.left() + corner || p.x() > in.right() - corner) && (p.y() < in.top() + corner || p.y() > in.bottom() - corner);
                if (nearCorner)
                    continue;
                const int off = offGlass(b[px], w[px]);
                worst = std::max(worst, off);
                if (off > 2) {
                    if (inside++ == 0)
                        firstInside = QPoint(px, py);
                }
            }
        }
        QVERIFY2(outside == 0, qPrintable(QStringLiteral("%1 pixels outside the plate are not the desktop, the first at %2,%3").arg(outside).arg(firstOutside.x()).arg(firstOutside.y())));
        QVERIFY2(inside == 0, qPrintable(QStringLiteral("%1 pixels inside the plate are not the glass's %2 of the desktop (off by up to %3), the first at %4,%5 (plate %6,%7 %8x%9)")
                                             .arg(inside).arg(through).arg(worst).arg(firstInside.x()).arg(firstInside.y()).arg(r.x()).arg(r.y()).arg(r.width()).arg(r.height())));
        QMetaObject::invokeMethod(pie, "dismiss");
    }

    // Screen readers: a list is read as a pie is (tick-tock-pie-engine
    // docs/accessibility.md): a popup menu of menu items, a gap not read, a
    // dimmed row disabled, a badge spoken, the aimed row selected and focused.
    void aListIsReadAsAMenu()
    {
        QScopedPointer<QObject> root(create(QStringLiteral("ember")));
        QVERIFY(root);
        auto *window = qobject_cast<QQuickWindow *>(root.data());
        QVERIFY(QTest::qWaitForWindowExposed(window));
        QObject *pie = root->property("controller").value<QObject *>();
        QVariant ok;
        QVERIFY(QMetaObject::invokeMethod(root.data(), "summonReadList", Q_RETURN_ARG(QVariant, ok), Q_ARG(QVariant, Center.x()), Q_ARG(QVariant, Center.y())));
        QVERIFY2(ok.toBool(), qPrintable(pie->property("lastError").toString()));
        QVERIFY(pie->property("listForm").toBool());
        auto *look = root->property("view").value<QQuickItem *>()->property("lookItem").value<QQuickItem *>();
        auto attached = [](QObject *item, const char *name) {
            return QQmlProperty(item, QLatin1String("Accessible.") + QLatin1String(name), qmlContext(item)).read();
        };
        QTest::qWait(600);
        auto *level = findItem(look, QStringLiteral("level-0"));
        QVERIFY(level);
        QCOMPARE(attached(level, "role").toInt(), int(QAccessible::PopupMenu));
        QCOMPARE(attached(level, "name").toString(), QStringLiteral("Edit"));
        QVERIFY(!attached(level, "ignored").toBool());
        const QStringList names{QStringLiteral("Copy"), QStringLiteral("Settings"), QString(), QStringLiteral("Open"), QStringLiteral("Mute app")};
        for (int i = 0; i < names.size(); ++i) {
            auto *row = findItem(look, QStringLiteral("row-0-%1").arg(i));
            QVERIFY2(row, qPrintable(QString::number(i)));
            if (names.at(i).isEmpty()) {
                QVERIFY(attached(row, "ignored").toBool()); // the gap
                continue;
            }
            QVERIFY(!attached(row, "ignored").toBool());
            QAccessibleInterface *read = QAccessible::queryAccessibleInterface(row);
            QVERIFY(read);
            QCOMPARE(read->role(), QAccessible::MenuItem);
            QCOMPARE(read->text(QAccessible::Name), names.at(i));
            QCOMPARE(row->isEnabled(), i != 1);
        }
        QCOMPARE(QAccessible::queryAccessibleInterface(findItem(look, QStringLiteral("row-0-0")))->text(QAccessible::Description), QStringLiteral("3"));
        QMetaObject::invokeMethod(pie, "step", Q_ARG(int, 1));
        QTRY_VERIFY(pie->property("aimedIndex").toInt() >= 0);
        auto *aimed = findItem(look, QStringLiteral("row-0-%1").arg(pie->property("aimedIndex").toInt()));
        QVERIFY(aimed);
        QTRY_VERIFY(attached(aimed, "selected").toBool());
        QVERIFY(attached(aimed, "focused").toBool());
        QMetaObject::invokeMethod(pie, "dismiss");
    }

    // The themed list as designed (rule 2.42, plate p. 60): a header naming
    // the target over a rule of ticks, separators as rows of ticks with the
    // section's name in the accent, check boxes, radio dots, icons, the
    // shortcuts on the right and the aimed row in the accent; every part
    // inside the plate, and nothing of a row over the separator row above.
    void theThemedListIsDrawnAsDesigned_data()
    {
        QTest::addColumn<QString>("name");
        QTest::newRow("ember") << QStringLiteral("ember");
        QTest::newRow("petal") << QStringLiteral("petal");
    }
    void theThemedListIsDrawnAsDesigned()
    {
        QFETCH(QString, name);
        // Ember's own glyphs as the icon theme, so the rows' icons draw.
        QTemporaryDir icons;
        QVERIFY(icons.isValid());
        QVERIFY(QDir(icons.path()).mkpath(QStringLiteral("glyphs/actions")));
        QFile index(icons.path() + QStringLiteral("/glyphs/index.theme"));
        QVERIFY(index.open(QIODevice::WriteOnly));
        index.write("[Icon Theme]\nName=glyphs\nDirectories=actions\n\n[actions]\nSize=24\nType=Scalable\nMaxSize=256\n");
        index.close();
        for (const char *glyph : {"tt-addwidget", "tt-key", "tt-copy", "tt-more", "tt-lasso", "tt-info"})
            QVERIFY(QFile::copy(QFINDTESTDATA(QStringLiteral("../icons/hicolor/scalable/actions/%1.svg").arg(QLatin1String(glyph))),
                                icons.path() + QStringLiteral("/glyphs/actions/%1.svg").arg(QLatin1String(glyph))));
        const QStringList pathsBefore = QIcon::themeSearchPaths();
        const QString themeBefore = QIcon::themeName();
        QIcon::setThemeSearchPaths({icons.path()});
        QIcon::setThemeName(QStringLiteral("glyphs"));
        auto restore = qScopeGuard([&] {
            QIcon::setThemeSearchPaths(pathsBefore);
            QIcon::setThemeName(themeBefore);
        });
        QScopedPointer<QObject> root(create(name));
        QVERIFY(root);
        auto *window = qobject_cast<QQuickWindow *>(root.data());
        QVERIFY(QTest::qWaitForWindowExposed(window));
        QObject *pie = root->property("controller").value<QObject *>();
        QVariant ok;
        QVERIFY(QMetaObject::invokeMethod(root.data(), "summonDesignList", Q_RETURN_ARG(QVariant, ok), Q_ARG(QVariant, 300), Q_ARG(QVariant, 120)));
        QVERIFY2(ok.toBool(), qPrintable(pie->property("lastError").toString()));
        const QVariantMap lv = pie->property("levels").toList().at(0).toMap();
        if (!lv.contains(QStringLiteral("headerHeight")))
            QSKIP("the pie engine pinned has no list header or separator rows yet (tick-tock-pie-engine, rule 2.42)");
        auto *look = root->property("view").value<QQuickItem *>()->property("lookItem").value<QQuickItem *>();
        QMetaObject::invokeMethod(pie, "step", Q_ARG(int, 1));
        QTest::qWait(600);
        if (const QByteArray out = qgetenv("TICKTOCK_THEMES_SNAPSHOT_LIST"); !out.isEmpty())
            window->grabWindow().save(QString::fromLocal8Bit(out) + QLatin1Char('-') + name + QStringLiteral(".png"));
        auto *plate = findItem(look, QStringLiteral("listPlate-0"));
        QVERIFY(plate && plate->isVisible());
        QCOMPARE(plate->height(), lv.value(QStringLiteral("height")).toReal());
        // The header: the target's name, its line and 25 ticks.
        auto *header = findItem(plate, QStringLiteral("listHeader"));
        QVERIFY(header && header->isVisible());
        QCOMPARE(header->height(), lv.value(QStringLiteral("headerHeight")).toReal());
        QCOMPARE(findItem(header, QStringLiteral("listHeaderTitle"))->property("text").toString(), QStringLiteral("Documents"));
        QCOMPARE(findItem(header, QStringLiteral("listHeaderLine"))->property("text").toString(), QStringLiteral("Folder"));
        int ticks = 0;
        for (QQuickItem *child : header->childItems())
            ticks += child->objectName() == QLatin1String("headerTick") && child->isVisible();
        QCOMPARE(ticks, 25);
        const QVariantList slices = lv.value(QStringLiteral("slices")).toList();
        const int aimed = pie->property("aimedIndex").toInt();
        QVERIFY(aimed >= 0);
        const QColor accent = look->property("colors").toMap().value(QStringLiteral("accent")).value<QColor>();
        const QRectF plateRect = plate->mapRectToScene(QRectF(0, 0, plate->width(), plate->height()));
        const QRectF headerRect = header->mapRectToScene(QRectF(0, 0, header->width(), header->height()));
        qreal lastBottom = headerRect.bottom();
        for (int i = 0; i < slices.size(); ++i) {
            const QVariantMap s = slices.at(i).toMap();
            auto *row = findItem(look, QStringLiteral("row-0-%1").arg(i));
            QVERIFY2(row && row->isVisible(), qPrintable(QString::number(i)));
            const QRectF r = row->mapRectToScene(QRectF(0, 0, row->width(), row->height()));
            const QString where = QStringLiteral("row %1 (%2)").arg(i).arg(s.value(QStringLiteral("label")).toString());
            QVERIFY2(plateRect.contains(r), qPrintable(where));
            QVERIFY2(r.top() >= lastBottom - 0.5, qPrintable(where + QStringLiteral(": over the row or header above")));
            // Each row where the engine hit-tests it: from its rowY, one row high.
            QVERIFY2(qAbs(r.center().y() - (plateRect.top() + s.value(QStringLiteral("rowY")).toReal() + lv.value(QStringLiteral("rowHeight")).toReal() / 2)) < 1, qPrintable(where));
            lastBottom = r.bottom();
            QCOMPARE(row->property("color").value<QColor>().rgb() == accent.rgb(), i == aimed);
            auto *separator = findItem(row, QStringLiteral("rowSeparator"));
            QVERIFY(separator);
            QCOMPARE(separator->isVisible(), i == 3 || i == 8);
            if (separator->isVisible()) {
                int separatorTicks = 0;
                for (QQuickItem *child : separator->childItems())
                    separatorTicks += child->objectName() == QLatin1String("separatorTick") && child->isVisible();
                QVERIFY2(separatorTicks >= 20, qPrintable(where));
                const QRectF sr = separator->mapRectToScene(QRectF(0, 0, separator->width(), separator->height()));
                QVERIFY2(plateRect.contains(sr) && sr.height() > 0, qPrintable(where));
            }
            auto *section = findItem(row, QStringLiteral("rowSection"));
            QCOMPARE(section->isVisible(), i == 3);
            if (i == 3)
                QCOMPARE(section->property("text").toString(), QStringLiteral("VIEW"));
            QCOMPARE(findItem(row, QStringLiteral("rowRadio"))->isVisible(), i == 3 || i == 4);
            QCOMPARE(findItem(row, QStringLiteral("rowCheck"))->isVisible(), i == 6 || i == 7);
            // The icon, where the item has one.
            auto *icon = findItem(row, QStringLiteral("rowIcon"));
            const bool hasIcon = !s.value(QStringLiteral("icon")).toString().isEmpty();
            QCOMPARE(icon->isVisible(), hasIcon);
            auto *shortcut = findItem(row, QStringLiteral("rowShortcut"));
            QCOMPARE(shortcut->isVisible(), !s.value(QStringLiteral("shortcut")).toString().isEmpty());
            if (shortcut->isVisible()) {
                QCOMPARE(shortcut->property("text").toString(), s.value(QStringLiteral("shortcut")).toString());
                // On the right, clear of the label.
                auto *label = findItem(row, QStringLiteral("rowLabel"));
                QVERIFY2(label->x() + label->width() <= shortcut->x(), qPrintable(where));
                QVERIFY2(shortcut->x() + shortcut->width() <= row->width() + 0.5, qPrintable(where));
                QVERIFY2(shortcut->x() > row->width() / 2, qPrintable(where));
            }
        }
        // The radio's current choice and the checked flip are filled; the
        // others are rings.
        QVERIFY(findItem(findItem(look, QStringLiteral("row-0-3")), QStringLiteral("rowRadio"))->property("on").toBool());
        QVERIFY(!findItem(findItem(look, QStringLiteral("row-0-4")), QStringLiteral("rowRadio"))->property("on").toBool());
        QVERIFY(findItem(findItem(look, QStringLiteral("row-0-6")), QStringLiteral("rowCheck"))->property("on").toBool());
        QVERIFY(!findItem(findItem(look, QStringLiteral("row-0-7")), QStringLiteral("rowCheck"))->property("on").toBool());
        QMetaObject::invokeMethod(pie, "dismiss");
    }

    // The classic list (rule 2.41; what screen reader users get): drawn in
    // both themes, rows inside the window, the aimed row on the accent, and
    // every label inside its row (audit TH-29).
    void theListFormIsDrawn_data()
    {
        QTest::addColumn<QString>("name");
        QTest::newRow("ember") << QStringLiteral("ember");
        QTest::newRow("petal") << QStringLiteral("petal");
    }
    void theListFormIsDrawn()
    {
        QFETCH(QString, name);
        QScopedPointer<QObject> root(create(name));
        QVERIFY(root);
        auto *window = qobject_cast<QQuickWindow *>(root.data());
        QVERIFY(QTest::qWaitForWindowExposed(window));
        QObject *pie = root->property("controller").value<QObject *>();
        QVariant ok;
        QVERIFY(QMetaObject::invokeMethod(root.data(), "summonList", Q_RETURN_ARG(QVariant, ok), Q_ARG(QVariant, Center.x()), Q_ARG(QVariant, Center.y())));
        QVERIFY2(ok.toBool(), qPrintable(pie->property("lastError").toString()));
        QVERIFY(pie->property("listForm").toBool());
        auto *look = root->property("view").value<QQuickItem *>()->property("lookItem").value<QQuickItem *>();
        QMetaObject::invokeMethod(pie, "step", Q_ARG(int, 1));
        QTest::qWait(600);
        const int count = pie->property("levels").toList().at(0).toMap().value(QStringLiteral("slices")).toList().size();
        QVERIFY(count > 0);
        const int aimed = pie->property("aimedIndex").toInt();
        QVERIFY(aimed >= 0);
        const QColor accent = look->property("colors").toMap().value(QStringLiteral("accent")).value<QColor>();
        bool sawSubmenu = false;
        for (int i = 0; i < count; ++i) {
            auto *row = findItem(look, QStringLiteral("row-0-%1").arg(i));
            QVERIFY2(row && row->isVisible(), qPrintable(QString::number(i)));
            const QRectF r = row->mapRectToScene(QRectF(0, 0, row->width(), row->height()));
            QVERIFY2(r.left() >= -0.5 && r.right() <= window->width() + 0.5 && r.top() >= -0.5 && r.bottom() <= window->height() + 0.5,
                     qPrintable(QStringLiteral("row %1 at %2,%3 %4x%5").arg(i).arg(r.x()).arg(r.y()).arg(r.width()).arg(r.height())));
            if (i == aimed)
                QCOMPARE(row->property("color").value<QColor>().rgb(), accent.rgb());
            // A submenu's chevron sits at the row's right edge, not after the
            // label (themed list plate, artbook ed. 5.17 p. 60).
            const bool submenu = pie->property("levels").toList().at(0).toMap().value(QStringLiteral("slices")).toList().at(i).toMap().value(QStringLiteral("submenu")).toBool();
            auto *chevron = findItem(row, QStringLiteral("rowChevron"));
            QVERIFY(chevron);
            QCOMPARE(chevron->isVisible(), submenu);
            QVERIFY(!findItem(row, QStringLiteral("rowLabel"))->property("text").toString().contains(QStringLiteral("›")));
            if (submenu) {
                sawSubmenu = true;
                // Within 12 px of the edge at the pie's zoom (the plate's 9).
                QVERIFY2(row->width() - (chevron->x() + chevron->width()) <= 12 * pie->property("zoom").toReal(), qPrintable(QString::number(chevron->x())));
                QVERIFY(findItem(row, QStringLiteral("rowLabel"))->width() <= chevron->x());
            }
            for (QQuickItem *child : row->childItems()) {
                if (child->inherits("QQuickText") && child->isVisible()) {
                    QVERIFY2(child->x() >= 0 && child->x() + child->width() <= row->width() + 0.5, qPrintable(child->property("text").toString()));
                }
            }
        }
        QVERIFY(sawSubmenu); // Apps
        QMetaObject::invokeMethod(pie, "dismiss");
    }

    // A parent node's name goes where the engine keeps clear of the chain's
    // links (nodeLabelAngle, nodeLabelX/Y; tick-tock-pie-engine#87).
    void aNodeNameGoesWhereTheEngineSays()
    {
        QScopedPointer<QObject> root(create(QStringLiteral("ember")));
        QVERIFY(root);
        auto *window = qobject_cast<QQuickWindow *>(root.data());
        QVERIFY(QTest::qWaitForWindowExposed(window));
        QObject *pie = root->property("controller").value<QObject *>();
        QVariant ok;
        QVERIFY(QMetaObject::invokeMethod(root.data(), "summonContext", Q_RETURN_ARG(QVariant, ok), Q_ARG(QVariant, Center.x()), Q_ARG(QVariant, Center.y())));
        auto *look = root->property("view").value<QQuickItem *>()->property("lookItem").value<QQuickItem *>();
        waitUntilSettled(look);
        if (QTest::currentTestFailed())
            return;
        for (int i = 0; i < 8 && pie->property("aimedIndex").toInt() != 0; ++i)
            QMetaObject::invokeMethod(pie, "step", Q_ARG(int, 1));
        QMetaObject::invokeMethod(pie, "select"); // Apps: a submenu
        QTRY_COMPARE(pie->property("levels").toList().size(), 2);
        const QVariantMap lv = pie->property("levels").toList().at(0).toMap();
        if (!lv.contains(QStringLiteral("nodeLabelX")))
            QSKIP("the pinned pie engine has no nodeLabelX (tick-tock-pie-engine#87)");
        waitUntilSettled(look);
        auto *name = findItem(look, QStringLiteral("nodeName-0"));
        QVERIFY(name && name->isVisible());
        const QRectF r = name->mapRectToScene(QRectF(0, 0, name->width(), name->height()));
        const double angle = lv.value(QStringLiteral("nodeLabelAngle")).toDouble();
        const QPointF at(lv.value(QStringLiteral("nodeLabelX")).toDouble(), lv.value(QStringLiteral("nodeLabelY")).toDouble());
        // The near edge at the point.
        const QPointF edge = angle > 30 && angle < 150 ? QPointF(r.left(), r.center().y())
            : angle > 210 && angle < 330            ? QPointF(r.right(), r.center().y())
            : angle >= 150 && angle <= 210          ? QPointF(r.center().x(), r.top())
                                                    : QPointF(r.center().x(), r.bottom());
        QVERIFY2(QLineF(edge, at).length() < 2.5 || !QRectF(0, 0, window->width(), window->height()).contains(r.adjusted(1, 1, -1, -1)),
                 qPrintable(QStringLiteral("name edge at %1,%2, engine says %3,%4 (angle %5)").arg(edge.x()).arg(edge.y()).arg(at.x()).arg(at.y()).arg(angle)));
        QMetaObject::invokeMethod(pie, "dismiss");
    }

    // A label fits inside its petal, not the wider sector around it (Petal's
    // labels ran past their petals at 1x: "Night light", "Do not disturb").
    void petalLabelsFitTheirPetals()
    {
        QScopedPointer<QObject> root(create(QStringLiteral("petal")));
        QVERIFY(root);
        QStringList items;
        for (const char *label : {"Night light", "Do not disturb", "Wi-Fi", "Bluetooth", "Screenshot", "Volume"})
            items << QStringLiteral(R"({"id":"%1","label":"%2","action":{"type":"t","args":{}}})").arg(items.size()).arg(QString::fromLatin1(label));
        root->setProperty("menuJson", QStringLiteral(R"({"format":"org.ticktock.menu","version":2,"menu":{"id":"q","label":"Q","items":[%1]}})").arg(items.join(QLatin1Char(','))));
        auto *window = qobject_cast<QQuickWindow *>(root.data());
        QVERIFY(QTest::qWaitForWindowExposed(window));
        QObject *pie = root->property("controller").value<QObject *>();
        pie->setProperty("rememberZoom", false);
        QVariant ok;
        QVERIFY(QMetaObject::invokeMethod(root.data(), "summonContext", Q_RETURN_ARG(QVariant, ok), Q_ARG(QVariant, Center.x()), Q_ARG(QVariant, Center.y())));
        auto *look = root->property("view").value<QQuickItem *>()->property("lookItem").value<QQuickItem *>();
        waitUntilSettled(look);
        if (QTest::currentTestFailed())
            return;
        const QVariantMap axes = look->property("petalAxes").toMap();
        QVERIFY(axes.value(QStringLiteral("across")).toDouble() > 0);
        for (int i = 0; i < 6; ++i) {
            auto *slice = findItem(look, QStringLiteral("slice-0-%1").arg(i));
            QVERIFY(slice);
            auto *label = findItem(slice, QStringLiteral("label"));
            QVERIFY(label && label->isVisible());
            const double k = slice->property("kOutline").toDouble();
            const double longest = 2 * std::max(axes.value(QStringLiteral("across")).toDouble(), axes.value(QStringLiteral("half")).toDouble()) * k;
            const double drawn = label->property("contentWidth").toDouble();
            QVERIFY2(drawn <= longest, qPrintable(QStringLiteral("%1: %2 px in a petal at most %3 px").arg(label->property("text").toString()).arg(drawn).arg(longest)));
            QVERIFY2(drawn <= label->width() + 0.5, qPrintable(label->property("text").toString() + QStringLiteral(" overflows its box")));
        }
        QMetaObject::invokeMethod(pie, "dismiss");
    }

    // A parent node shows the house only for the home pie; any other parent
    // shows its own icon or letter (live walk LW-09).
    void theHouseIsOnlyHome()
    {
        for (const bool home : {false, true}) {
            QScopedPointer<QObject> root(create(QStringLiteral("ember")));
            QVERIFY(root);
            auto *window = qobject_cast<QQuickWindow *>(root.data());
            QVERIFY(QTest::qWaitForWindowExposed(window));
            QObject *pie = root->property("controller").value<QObject *>();
            QVariant ok;
            QVERIFY(QMetaObject::invokeMethod(root.data(), home ? "summonHover" : "summonContext", Q_RETURN_ARG(QVariant, ok), Q_ARG(QVariant, Center.x()),
                                              Q_ARG(QVariant, Center.y())));
            QCOMPARE(pie->property("home").toBool(), home);
            auto *look = root->property("view").value<QQuickItem *>()->property("lookItem").value<QQuickItem *>();
            waitUntilSettled(look);
            if (QTest::currentTestFailed())
                return;
            for (int i = 0; i < 8 && pie->property("aimedIndex").toInt() != 0; ++i)
                QMetaObject::invokeMethod(pie, "step", Q_ARG(int, 1));
            QMetaObject::invokeMethod(pie, "select"); // Apps: a submenu
            QTRY_COMPARE(pie->property("levels").toList().size(), 2);
            auto *node = findItem(look, QStringLiteral("node-0"));
            QVERIFY(node);
            QString icon;
            for (QQuickItem *child : node->childItems()) {
                if (child->inherits("ThemeIcon"))
                    icon = child->property("name").toString();
            }
            if (home)
                QCOMPARE(icon, QStringLiteral("tt-home"));
            else
                QVERIFY2(icon != QLatin1String("tt-home"), qPrintable(icon));
            QMetaObject::invokeMethod(pie, "dismiss");
        }
    }

    // The hand-made group's badge reads in both themes: its glyph on it
    // (tick-tock-windows draws it in `dim`, or the surface without one), and
    // the badge on a group's card and on the theme's glass over a white desktop.
    void theHandBadgeReads_data()
    {
        QTest::addColumn<QString>("name");
        QTest::newRow("ember") << QStringLiteral("ember");
        QTest::newRow("petal") << QStringLiteral("petal");
    }
    void theHandBadgeReads()
    {
        QFETCH(QString, name);
        QScopedPointer<QObject> root(create(name));
        QVERIFY(root);
        QObject *theme = root->property("theme").value<QObject *>();
        const QVariantMap overview = theme->property("overview").toMap();
        const QColor surface = theme->property("colors").toMap().value(QStringLiteral("surface")).value<QColor>();
        const QColor badge = overview.value(QStringLiteral("handBadge")).value<QColor>();
        QVERIFY(badge.isValid() && badge.alpha() == 255);
        const QColor glyph = overview.value(QStringLiteral("dim"), surface).value<QColor>();
        const QColor card = overview.value(QStringLiteral("card"), surface).value<QColor>();
        const double a = theme->property("texture").toMap().value(QStringLiteral("opacity")).toDouble();
        const QColor glass = QColor::fromRgbF(float(surface.redF() * a + 1 - a), float(surface.greenF() * a + 1 - a), float(surface.blueF() * a + 1 - a));
        QVERIFY2(contrast(badge, glyph) >= 4.5, qPrintable(QString::number(contrast(badge, glyph))));
        QVERIFY2(contrast(badge, card) >= 3, qPrintable(QString::number(contrast(badge, card))));
        QVERIFY2(contrast(badge, glass) >= 3, qPrintable(QString::number(contrast(badge, glass))));
    }

    // Every shipped theme, and the Plasma source, resolves every color token
    // to a visible color: a missing token takes its fallback, never an empty
    // color (controls CT-30: Petal's pull drew black). `fill`, `fillEdge` and
    // `shadow` may be none by design.
    void everyColorTokenResolves()
    {
        for (const QString &source : {QStringLiteral("ember"), QStringLiteral(PETAL_DIR)}) {
            QQmlComponent component(&m_engine);
            component.setData(QStringLiteral("import org.ticktock.themes\nTheme { source: \"%1\" }").arg(source).toUtf8(), QUrl(QStringLiteral("file:///tokens.qml")));
            QScopedPointer<QObject> theme(component.create());
            QVERIFY2(theme, qPrintable(component.errorString()));
            QTRY_COMPARE(theme->property("status").toInt(), 1); // Ready
            const QVariantMap colors = theme->property("colors").toMap();
            for (const char *key : {"surface", "surfaceEdge", "label", "labelMuted", "accent", "accentLabel", "hub", "hubLabel", "tick", "link",
                                    "hubEdge", "tickMinor", "flash", "danger", "dangerLabel", "raised", "accentFill", "attention", "callAnswer",
                                    "callDecline", "callLabel", "peekDisc", "peekRim", "peekGlyph"}) {
                QVERIFY2(colors.contains(QLatin1String(key)), key);
                const QColor c = colors.value(QLatin1String(key)).value<QColor>();
                QVERIFY2(c.isValid() && c.alpha() > 0, qPrintable(source + QLatin1Char(' ') + QLatin1String(key)));
            }
            // A pull stays red: its hue is not near black.
            const QColor danger = colors.value(QStringLiteral("danger")).value<QColor>();
            QVERIFY2(danger.redF() > 0.5 && danger.redF() > danger.greenF() + 0.2, qPrintable(source));
        }
    }

    // With the Plasma source, tt- glyphs map to sensible Breeze names (live
    // walk LW-45: Music showed a folder, Context a ☰).
    void plasmaNamesAreSensible()
    {
        QTemporaryDir icons;
        QVERIFY(icons.isValid());
        QVERIFY(QDir(icons.path()).mkpath(QStringLiteral("fit/actions")));
        QFile index(icons.path() + QStringLiteral("/fit/index.theme"));
        QVERIFY(index.open(QIODevice::WriteOnly));
        index.write("[Icon Theme]\nName=fit\nDirectories=actions\n\n[actions]\nSize=24\nType=Scalable\nMaxSize=256\n");
        index.close();
        const QString glyph = QFINDTESTDATA("../icons/hicolor/scalable/actions/tt-apps.svg");
        // Both a wrong and a right candidate are there: the right one wins.
        for (const char *name : {"folder-music", "media-playback-start", "open-menu-symbolic", "overflow-menu", "power-profile-balanced-symbolic",
                                 "power-profile-performance-symbolic", "go-previous", "edit-copy"})
            QVERIFY(QFile::copy(glyph, icons.path() + QStringLiteral("/fit/actions/%1.svg").arg(QLatin1String(name))));
        const QStringList before = QIcon::themeSearchPaths();
        const QString themeBefore = QIcon::themeName();
        QIcon::setThemeSearchPaths({icons.path()});
        QIcon::setThemeName(QStringLiteral("fit"));
        auto restore = qScopeGuard([&] {
            QIcon::setThemeSearchPaths(before);
            QIcon::setThemeName(themeBefore);
        });
        QQmlEngine engine;
        engine.addImportPath(QStringLiteral(QML_IMPORT_DIR));
        QQmlComponent component(&engine);
        component.setData("import QtQuick\nimport org.ticktock.themes\nItem {\n"
                          "property var active: ActiveTheme\n"
                          "function resolved(n) { const c = Qt.createQmlObject('import org.ticktock.themes\\nThemeIcon {}', this); c.name = n; return c.resolvedName } }",
                          QUrl(QStringLiteral("file:///names.qml")));
        QScopedPointer<QObject> root(component.create());
        QVERIFY2(root, qPrintable(component.errorString()));
        root->property("active").value<QObject *>()->setProperty("themeSource", QStringLiteral("plasma"));
        auto resolved = [&](const char *name) {
            QVariant out;
            QMetaObject::invokeMethod(root.data(), "resolved", Q_RETURN_ARG(QVariant, out), Q_ARG(QVariant, QString::fromLatin1(name)));
            return out.toString();
        };
        QCOMPARE(resolved("tt-music"), QStringLiteral("media-playback-start"));
        QCOMPARE(resolved("tt-context"), QStringLiteral("overflow-menu"));
        QCOMPARE(resolved("tt-balanced"), QStringLiteral("power-profile-balanced-symbolic"));
        QCOMPARE(resolved("tt-performance"), QStringLiteral("power-profile-performance-symbolic"));
        QCOMPARE(resolved("tt-prevdesk"), QStringLiteral("go-previous"));
        QCOMPARE(resolved("tt-copyto"), QStringLiteral("edit-copy"));
        QCOMPARE(resolved("tt-more"), QStringLiteral("overflow-menu"));
        root->property("active").value<QObject *>()->setProperty("themeSource", QStringLiteral("ticktock"));
        // Ember's own: a symbolic name is the plain one's glyph, as in KDE's
        // icon lookup; a longer name that means something else is not.
        QCOMPARE(resolved("edit-copy-symbolic"), QStringLiteral("tt-copy"));
        QCOMPARE(resolved("edit-copy-path"), QStringLiteral("tt-copylocation"));
        QCOMPARE(resolved("folder-red"), QStringLiteral("folder-red"));
        QCOMPARE(resolved("mail-message"), QStringLiteral("tt-mail"));
    }

    // The tick: at most one per interval, and under the person's [Sound].
    void theTickIsRateLimitedAndFollowsTheSettings()
    {
        const QString configDir = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation);
        QVERIFY(QDir().mkpath(configDir));
        const QString rc = configDir + QStringLiteral("/ticktockrc");
        auto restore = qScopeGuard([&] { QFile::remove(rc); });
        auto sounded = [&rc](const QByteArray &settings, qreal *volume) {
            QFile f(rc);
            if (!f.open(QIODevice::WriteOnly) || f.write(settings) != settings.size())
                return false;
            f.close();
            QQmlEngine engine;
            engine.addImportPath(QStringLiteral(QML_IMPORT_DIR));
            QQmlComponent component(&engine);
            component.setData("import QtQuick\nimport org.ticktock.themes\n"
                              "FeedbackSounds { theme: ActiveTheme.theme }",
                              QUrl(QStringLiteral("file:///tick.qml")));
            QScopedPointer<QObject> sounds(component.create());
            if (!sounds)
                return false;
            QSignalSpy played(sounds.data(), SIGNAL(played(QString, QUrl, qreal, bool)));
            // Past any earlier tick's interval, and slow enough to sound at
            // full volume (ticks quicker than 150 ms are a little quieter).
            QTest::qWait(170);
            bool first = false, second = true;
            QMetaObject::invokeMethod(sounds.data(), "tick", Q_RETURN_ARG(bool, first));
            QMetaObject::invokeMethod(sounds.data(), "tick", Q_RETURN_ARG(bool, second));
            if (!first || second || played.size() != 1)
                return false;
            *volume = played.at(0).at(2).toDouble();
            return true;
        };
        qreal full = 0, half = 0, none = -1;
        QVERIFY(sounded("[Sound]\n", &full));
        QVERIFY(full > 0);
        QVERIFY(sounded("[Sound]\nFeedbackVolume=1\nTickLevel=0.5\n", &half));
        // Levels are perceptual (audit TH-08): half a slider is Qt's
        // logarithmic 0.5, about -16 dB, not half the amplitude.
        QVERIFY2(std::fabs(half - full * std::log(2.0) / std::log(100.0)) < 1e-6, qPrintable(QStringLiteral("%1 of %2").arg(half).arg(full)));
        QVERIFY(sounded("[Sound]\nThemeSounds=none\n", &none));
        QCOMPARE(none, 0.0);
    }

    // Under the clock the fill starts at the apex, at every zoom, and the
    // icons stay clear of the clock.
    void aClockFanReachesUnderTheClock()
    {
        QScopedPointer<QObject> root(create(QStringLiteral("ember")));
        QVERIFY(root);
        auto *window = qobject_cast<QQuickWindow *>(root.data());
        QVERIFY(QTest::qWaitForWindowExposed(window));
        QObject *pie = root->property("controller").value<QObject *>();
        pie->setProperty("rememberZoom", false);
        QVariant ok;
        QVERIFY(QMetaObject::invokeMethod(root.data(), "summonClockFan", Q_RETURN_ARG(QVariant, ok), Q_ARG(QVariant, 640), Q_ARG(QVariant, 800)));
        QVERIFY2(ok.toBool(), qPrintable(pie->property("lastError").toString()));
        auto *look = root->property("view").value<QQuickItem *>()->property("lookItem").value<QQuickItem *>();
        for (const int notches : {0, -20, 40}) {
            QMetaObject::invokeMethod(pie, "zoomBy", Q_ARG(int, notches));
            waitUntilSettled(look);
            if (QTest::currentTestFailed())
                return;
            const QVariantMap lv = pie->property("levels").toList().at(0).toMap();
            QCOMPARE(lv.value(QStringLiteral("anchorRadius")).toDouble(), 22.0);
            QCOMPARE(lv.value(QStringLiteral("innerRadius")).toDouble(), 0.0);
            auto *slice = findItem(look, QStringLiteral("slice-0-0"));
            QVERIFY(slice);
            QCOMPARE(slice->property("r0").toDouble(), 0.0);
            QVERIFY(slice->property("restDistance").toDouble() > 22.0);
        }
        QMetaObject::invokeMethod(pie, "dismiss");
    }

    // Ember's slice icons (docs/icons.md): every tt-<key> resolves from the
    // hicolor theme, renders, and is monochrome, so the look can tint it.
    void emberIconsResolve()
    {
        const QStringList before = QIcon::themeSearchPaths();
        const QString themeBefore = QIcon::themeName();
        QIcon::setThemeSearchPaths({QStringLiteral(ICONS_DIR)});
        QIcon::setThemeName(QStringLiteral("hicolor"));
        auto restore = qScopeGuard([&] {
            QIcon::setThemeSearchPaths(before);
            QIcon::setThemeName(themeBefore);
        });
        const QStringList files = QDir(QStringLiteral(ICONS_DIR "/hicolor/scalable/actions")).entryList({QStringLiteral("tt-*.svg")});
        QVERIFY(files.size() > 100);
        for (const QString &file : files) {
            const QImage image = QIcon(QStringLiteral(ICONS_DIR "/hicolor/scalable/actions/") + file).pixmap(48, 48).toImage();
            int opaque = 0;
            for (int y = 0; y < image.height(); ++y) {
                for (int x = 0; x < image.width(); ++x) {
                    const QColor c = image.pixelColor(x, y);
                    if (c.alpha() > 64) {
                        ++opaque;
                        QVERIFY2(c.red() < 40 && c.green() < 40 && c.blue() < 40, qPrintable(file));
                    }
                }
            }
            QVERIFY2(opaque > 20, qPrintable(file));
        }
    }

    // An app's own art keeps its colors: a two-tone gray icon (Breeze's
    // Konsole) is not a symbolic mask, so the label color does not flatten
    // it into a silhouette (live walk LW-23). A one-tone icon is tinted.
    void appIconsKeepTheirArt()
    {
        QTemporaryDir icons;
        QVERIFY(icons.isValid());
        const QString apps = icons.path() + QStringLiteral("/hicolor/scalable/apps");
        QVERIFY(QDir().mkpath(apps));
        auto write = [](const QString &path, const QByteArray &data) {
            QFile f(path);
            return f.open(QIODevice::WriteOnly) && f.write(data) == data.size();
        };
        QVERIFY(write(icons.path() + QStringLiteral("/hicolor/index.theme"),
                      "[Icon Theme]\nName=hicolor\nDirectories=scalable/apps\n[scalable/apps]\nSize=48\nMinSize=8\nMaxSize=512\nType=Scalable\n"));
        QVERIFY(write(apps + QStringLiteral("/tt-test-terminal.svg"),
                      "<svg xmlns='http://www.w3.org/2000/svg' width='48' height='48'><rect x='4' y='4' width='40' height='40' fill='#31363b'/>"
                      "<rect x='10' y='14' width='20' height='6' fill='#fcfcfc'/></svg>"));
        QVERIFY(write(apps + QStringLiteral("/tt-test-mask.svg"),
                      "<svg xmlns='http://www.w3.org/2000/svg' width='48' height='48'><rect x='4' y='4' width='40' height='40' fill='#232629'/></svg>"));
        const QStringList before = QIcon::themeSearchPaths();
        const QString themeBefore = QIcon::themeName();
        QIcon::setThemeSearchPaths({icons.path()});
        QIcon::setThemeName(QStringLiteral("hicolor"));
        auto restore = qScopeGuard([&] {
            QIcon::setThemeSearchPaths(before);
            QIcon::setThemeName(themeBefore);
        });
        auto colorsOf = [this](const QString &name) {
            QQmlComponent component(&m_engine);
            component.setData(QStringLiteral("import QtQuick\nimport org.ticktock.themes\nWindow { width: 48; height: 48; visible: true; color: 'black'\n"
                                             "ThemeIcon { anchors.fill: parent; name: '%1'; color: '#ff0000' } }")
                                  .arg(name)
                                  .toUtf8(),
                              QUrl(QStringLiteral("file:///icon.qml")));
            QScopedPointer<QObject> o(component.create());
            auto *w = qobject_cast<QQuickWindow *>(o.data());
            if (!w || !QTest::qWaitForWindowExposed(w))
                return QSet<QRgb>();
            const QImage image = w->grabWindow();
            QSet<QRgb> seen;
            for (int y = 0; y < image.height(); ++y)
                for (int x = 0; x < image.width(); ++x)
                    seen.insert(image.pixel(x, y) | 0xff000000);
            return seen;
        };
        const QSet<QRgb> art = colorsOf(QStringLiteral("tt-test-terminal"));
        QVERIFY2(art.contains(qRgb(0x31, 0x36, 0x3b)) && art.contains(qRgb(0xfc, 0xfc, 0xfc)), "the app icon was tinted");
        const QSet<QRgb> mask = colorsOf(QStringLiteral("tt-test-mask"));
        QVERIFY2(mask.contains(qRgb(0xff, 0, 0)), "a symbolic icon was not tinted");
    }

    // The previous desktop is the next desktop mirrored (context pies' desktop
    // switch, live walk LW-59).
    void previousDesktopMirrorsNext()
    {
        const QString dir = QStringLiteral(ICONS_DIR "/hicolor/scalable/actions/");
        const QImage next = QIcon(dir + QStringLiteral("tt-nextdesk.svg")).pixmap(48, 48).toImage().convertToFormat(QImage::Format_ARGB32);
        const QImage prev = QIcon(dir + QStringLiteral("tt-prevdesk.svg")).pixmap(48, 48).toImage().convertToFormat(QImage::Format_ARGB32);
        QVERIFY(!next.isNull() && !prev.isNull());
        // Mirrored by hand: QImage::flipped is Qt 6.9, mirrored() deprecated there.
        QImage mirror(next.size(), next.format());
        for (int y = 0; y < next.height(); ++y)
            for (int x = 0; x < next.width(); ++x)
                mirror.setPixel(next.width() - 1 - x, y, next.pixel(x, y));
        int differ = 0;
        for (int y = 0; y < prev.height(); ++y)
            for (int x = 0; x < prev.width(); ++x)
                differ += qAbs(qAlpha(prev.pixel(x, y)) - qAlpha(mirror.pixel(x, y))) > 64 ? 1 : 0;
        QVERIFY2(differ <= 4, qPrintable(QString::number(differ))); // antialiasing may differ by a pixel
    }

    // Copy to… has its own glyph, not Move to…'s (context pies' file pie).
    void copyToIsItsOwnGlyph()
    {
        const QString dir = QStringLiteral(ICONS_DIR "/hicolor/scalable/actions/");
        const QImage copy = QIcon(dir + QStringLiteral("tt-copyto.svg")).pixmap(48, 48).toImage();
        const QImage move = QIcon(dir + QStringLiteral("tt-moveto.svg")).pixmap(48, 48).toImage();
        QVERIFY(!copy.isNull() && !move.isNull());
        QVERIFY(copy != move);
    }

    // More (the reel's More orbit) has its own glyph: neither Widget
    // actions' framed dots nor the context pie's; Plasma's overflow icon
    // stands for it with the plasma source.
    void moreIsItsOwnGlyph()
    {
        const QString dir = QStringLiteral(ICONS_DIR "/hicolor/scalable/actions/");
        const QImage more = QIcon(dir + QStringLiteral("tt-more.svg")).pixmap(48, 48).toImage();
        const QImage actions = QIcon(dir + QStringLiteral("tt-widgetactions.svg")).pixmap(48, 48).toImage();
        const QImage context = QIcon(dir + QStringLiteral("tt-context.svg")).pixmap(48, 48).toImage();
        QVERIFY(!more.isNull() && !actions.isNull() && !context.isNull());
        QVERIFY(more != actions);
        QVERIFY(more != context);
        // Three dots and nothing else: ink only on the middle row.
        int ink = 0, stray = 0;
        for (int y = 0; y < more.height(); ++y) {
            for (int x = 0; x < more.width(); ++x) {
                if (qAlpha(more.pixel(x, y)) > 0)
                    ++(std::abs(y - 24) <= 4 ? ink : stray);
            }
        }
        QVERIFY(ink > 0);
        QCOMPARE(stray, 0);
    }

    // The Timepiece's power profiles each have a glyph of their own.
    void powerProfilesHaveGlyphs()
    {
        const QString dir = QStringLiteral(ICONS_DIR "/hicolor/scalable/actions/");
        QImage seen[3];
        int i = 0;
        for (const char *name : {"tt-saver", "tt-balanced", "tt-performance"}) {
            seen[i] = QIcon(dir + QLatin1String(name) + QLatin1String(".svg")).pixmap(48, 48).toImage();
            QVERIFY2(!seen[i].isNull(), name);
            ++i;
        }
        QVERIFY(seen[0] != seen[1] && seen[1] != seen[2] && seen[0] != seen[2]);
    }

    // A wired network has its own glyph, beside Wi-Fi's and offline's (the
    // Timepiece's status on a wired-only machine).
    void wiredHasItsOwnGlyph()
    {
        const QString dir = QStringLiteral(ICONS_DIR "/hicolor/scalable/actions/");
        const QImage wired = QIcon(dir + QStringLiteral("tt-wired.svg")).pixmap(48, 48).toImage();
        const QImage wifi = QIcon(dir + QStringLiteral("tt-wifi.svg")).pixmap(48, 48).toImage();
        const QImage offline = QIcon(dir + QStringLiteral("tt-offline.svg")).pixmap(48, 48).toImage();
        QVERIFY(!wired.isNull() && !wifi.isNull() && !offline.isNull());
        QVERIFY(wired != wifi);
        QVERIFY(wired != offline);
    }

    // The pointer on the hub of any pie but the home pie: the hub turns
    // amber and offers Home (artbook, hub-home plate).
    void theHubOffersHome()
    {
        QScopedPointer<QObject> root(create(QStringLiteral("ember")));
        QVERIFY(root);
        auto *window = qobject_cast<QQuickWindow *>(root.data());
        QVERIFY(QTest::qWaitForWindowExposed(window));
        auto *view = root->property("view").value<QQuickItem *>();
        QObject *pie = root->property("controller").value<QObject *>();
        // A context pie (not the home pie), then the pointer onto its hub.
        pie->setProperty("rememberZoom", false);
        QVariant summoned;
        QVERIFY(QMetaObject::invokeMethod(root.data(), "summonContext", Q_RETURN_ARG(QVariant, summoned), Q_ARG(QVariant, Center.x()), Q_ARG(QVariant, Center.y())));
        QVERIFY(summoned.toBool());
        auto *look = view->property("lookItem").value<QQuickItem *>();
        auto *hub = findItem(look, QStringLiteral("hub"));
        QVERIFY(hub);
        // Not at summon, nor while the pointer stays in the hub it started in.
        QTest::mouseMove(window, Center + QPoint(3, 3));
        QVERIFY(!hub->property("offersHome").toBool());
        QTest::mouseMove(window, toward(Center, 90, 110));
        QTest::mouseMove(window, Center + QPoint(3, 3));
        QTRY_VERIFY(hub->property("offersHome").toBool());
        QTest::mouseMove(window, toward(Center, 90, 110));
        QTRY_VERIFY(!hub->property("offersHome").toBool());
    }

    // A gap (an empty slot that keeps every direction): nothing is drawn or
    // read in its sector, and the others stay where they were.
    void aGapIsNotDrawn()
    {
        QScopedPointer<QObject> root(create(QStringLiteral("ember")));
        QVERIFY(root);
        root->setProperty("menuJson", QStringLiteral(R"({"format":"org.ticktock.menu","version":2,"menu":{"id":"m","label":"M","items":[
            {"id":"a","label":"A","action":{"type":"t","args":{}}},{"gap":true},{"id":"c","label":"C","action":{"type":"t","args":{}}}]}})"));
        auto *view = root->property("view").value<QQuickItem *>();
        QVariant ok;
        QVERIFY(QMetaObject::invokeMethod(root.data(), "summonHover", Q_RETURN_ARG(QVariant, ok), Q_ARG(QVariant, Center.x()), Q_ARG(QVariant, Center.y())));
        QVERIFY2(ok.toBool(), qPrintable(root->property("controller").value<QObject *>()->property("lastError").toString()));
        auto *look = view->property("lookItem").value<QQuickItem *>();
        auto *gap = findItem(look, QStringLiteral("slice-0-1"));
        QVERIFY(gap);
        QVERIFY(!gap->isVisible());
        QVERIFY(findItem(look, QStringLiteral("slice-0-2"))->isVisible());
    }

    // Rule 2.12: a flip slice turns over like a card to show its new state
    // (the looks spec's flip, 360 ms in Ember).
    void flipSlicesTurnOver()
    {
        QScopedPointer<QObject> root(create(QStringLiteral("ember")));
        QVERIFY(root);
        auto *window = qobject_cast<QQuickWindow *>(root.data());
        QVERIFY(QTest::qWaitForWindowExposed(window));
        QFile f(QStringLiteral(TEST_CONTROLS_MENU));
        QVERIFY(f.open(QIODevice::ReadOnly));
        root->setProperty("menuJson", QString::fromUtf8(f.readAll()));
        QObject *pie = root->property("controller").value<QObject *>();
        pie->setProperty("controlsAvailable", true);
        QVariant ok;
        QVERIFY(QMetaObject::invokeMethod(root.data(), "summonHover", Q_RETURN_ARG(QVariant, ok), Q_ARG(QVariant, Center.x()), Q_ARG(QVariant, Center.y())));
        QVERIFY(ok.toBool());
        settleView(root->property("view").value<QQuickItem *>());
        if (QTest::currentTestFailed())
            return;
        auto *look = root->property("view").value<QQuickItem *>()->property("lookItem").value<QQuickItem *>();
        auto *mute = findItem(look, QStringLiteral("slice-0-1")); // Mute, at 3 o'clock
        QVERIFY(mute);
        QCOMPARE(mute->property("shownChecked").toBool(), false);
        QTest::mouseMove(window, toward(Center, 90, 110));
        QTest::mouseClick(window, Qt::LeftButton, {}, toward(Center, 90, 110));
        QTest::qWait(90);
        const double turn = mute->property("turn").toDouble();
        QVERIFY2(turn > 0 && turn < 1, qPrintable(QStringLiteral("turn %1").arg(turn))); // turning
        QTRY_COMPARE_WITH_TIMEOUT(mute->property("turn").toDouble(), 0.0, 1000);
        QCOMPARE(mute->property("shownChecked").toBool(), true);
        QCOMPARE(root->property("toggles").toStringList(), QStringList{QStringLiteral("mute=true")});
        QVERIFY(root->property("played").toStringList().filter(QStringLiteral("flip qrc")).size() == 1); // the rising glass tap
    }

    // A boundary tick stands alone: no minor tick within half a step of it
    // (live walk LW-07: a dim tick 3 px beside every bright one).
    void boundaryTicksStandAlone()
    {
        QScopedPointer<QObject> root(create(QStringLiteral("ember")));
        QVERIFY(root);
        auto *window = qobject_cast<QQuickWindow *>(root.data());
        QVERIFY(QTest::qWaitForWindowExposed(window));
        QVariant ok;
        QVERIFY(QMetaObject::invokeMethod(root.data(), "summonHover", Q_RETURN_ARG(QVariant, ok), Q_ARG(QVariant, Center.x()), Q_ARG(QVariant, Center.y())));
        auto *look = root->property("view").value<QQuickItem *>()->property("lookItem").value<QQuickItem *>();
        waitUntilSettled(look);
        if (QTest::currentTestFailed())
            return;
        auto *rim = findItem(look, QStringLiteral("rim-0"));
        QVERIFY(rim);
        const QVariantList minor = rim->property("minorAngles").toList();
        const QVariantList bounds = rim->property("boundaryAngles").toList();
        const int count = look->property("shapeSpec").toMap().value(QStringLiteral("ticks")).toMap().value(QStringLiteral("count")).toInt();
        QVERIFY(count > 0 && !bounds.isEmpty() && !minor.isEmpty());
        const double step = 360.0 / count;
        for (const QVariant &b : bounds) {
            for (const QVariant &m : minor) {
                const double d = std::fabs(std::fmod(std::fmod(m.toDouble() - b.toDouble(), 360.0) + 540.0, 360.0) - 180.0);
                QVERIFY2(d >= step / 2 - 1e-6, qPrintable(QStringLiteral("minor tick at %1 beside the boundary at %2").arg(m.toDouble()).arg(b.toDouble())));
            }
        }
    }

    // Every text the look draws is grayscale (distance field): pie surfaces
    // are translucent, where subpixel text shows colour fringes (live walk
    // LW-34, context pies F-12).
    void textIsGrayscale()
    {
        QScopedPointer<QObject> root(create(QStringLiteral("ember")));
        QVERIFY(root);
        auto *window = qobject_cast<QQuickWindow *>(root.data());
        QVERIFY(QTest::qWaitForWindowExposed(window));
        QVariant ok;
        QVERIFY(QMetaObject::invokeMethod(root.data(), "summonHover", Q_RETURN_ARG(QVariant, ok), Q_ARG(QVariant, Center.x()), Q_ARG(QVariant, Center.y())));
        auto *look = root->property("view").value<QQuickItem *>()->property("lookItem").value<QQuickItem *>();
        waitUntilSettled(look);
        if (QTest::currentTestFailed())
            return;
        int texts = 0;
        std::function<void(QQuickItem *)> walk = [&](QQuickItem *item) {
            if (item->inherits("QQuickText")) {
                ++texts;
                QVERIFY2(item->property("renderType").toInt() == 0, qPrintable(item->property("text").toString())); // Text.QtRendering
            }
            for (QQuickItem *child : item->childItems())
                walk(child);
        };
        walk(look);
        QVERIFY(texts > 0);
    }

    // A 1 px tick at 12, 3, 6 or 9 o'clock sits on a pixel's middle, so it is
    // one crisp pixel wide, not two at half strength (audit TH-25); others
    // are left alone.
    void cardinalTicksAreCrisp()
    {
        QScopedPointer<QObject> root(create(QStringLiteral("ember")));
        QVERIFY(root);
        auto *look = root->property("view").value<QQuickItem *>()->property("lookItem").value<QQuickItem *>();
        QVERIFY(look);
        auto tick = [look](QPointF a, QPointF b, double width) {
            QVariant out;
            QMetaObject::invokeMethod(look, "crispTick", Q_RETURN_ARG(QVariant, out), Q_ARG(QVariant, a), Q_ARG(QVariant, b), Q_ARG(QVariant, width));
            const QVariantList l = out.toList();
            return std::pair{l.value(0).toPointF(), l.value(1).toPointF()};
        };
        auto [v1, v2] = tick({300, 100}, {300, 110}, 1); // at 12 o'clock, on a pixel boundary
        QCOMPARE(v1.x(), 300.5);
        QCOMPARE(v2.x(), 300.5);
        auto [h1, h2] = tick({500, 400}, {510, 400}, 1); // at 3 o'clock
        QCOMPARE(h1.y(), 400.5);
        auto [d1, d2] = tick({300, 100}, {307, 107}, 1); // diagonal: as it was
        QCOMPARE(d1, QPointF(300, 100));
        auto [w1, w2] = tick({300, 100}, {300, 110}, 2); // an even width already fills whole pixels
        QCOMPARE(w1.x(), 300.0);
    }

    // A hubless fan (rule 4.2) draws no hub; the hub's text goes on a plate
    // just past the rim on the fan's center line (looks spec, "Overlay and
    // the hubless fan's plate").
    void hublessFansShowThePlate_data()
    {
        QTest::addColumn<QString>("name");
        QTest::newRow("ember") << QStringLiteral("ember");
        QTest::newRow("petal") << QStringLiteral("petal");
    }
    void hublessFansShowThePlate()
    {
        QFETCH(QString, name);
        QScopedPointer<QObject> root(create(name));
        QVERIFY(root);
        auto *window = qobject_cast<QQuickWindow *>(root.data());
        QVERIFY(QTest::qWaitForWindowExposed(window));
        QObject *pie = root->property("controller").value<QObject *>();
        QVariant ok;
        QVERIFY(QMetaObject::invokeMethod(root.data(), "summonHubless", Q_RETURN_ARG(QVariant, ok), Q_ARG(QVariant, 0), Q_ARG(QVariant, 400)));
        QVERIFY2(ok.toBool(), qPrintable(pie->property("lastError").toString()));
        auto *look = root->property("view").value<QQuickItem *>()->property("lookItem").value<QQuickItem *>();
        // Measure once the bloom is over: the level and the hub fully grown,
        // no zoom running (state, not time: the lab is often loaded).
        waitUntilSettled(look);
        if (QTest::currentTestFailed())
            return;
        auto *plate = findItem(look, QStringLiteral("hublessPlate"));
        auto *hub = findItem(look, QStringLiteral("hub"));
        QVERIFY(plate && hub);
        QVERIFY(!hub->isVisible());
        QVERIFY(plate->isVisible());
        const QVariantMap lv = pie->property("levels").toList().at(0).toMap();
        const double rim = lv.value(QStringLiteral("radius")).toDouble() * look->property("shapeSpec").toMap().value(QStringLiteral("discOuter"), 1.0).toDouble();
        const QRectF r = plate->mapRectToScene(QRectF(0, 0, plate->width(), plate->height()));
        QVERIFY2(std::fabs(r.center().y() - 400) < 1, qPrintable(QStringLiteral("plate at y %1").arg(r.center().y()))); // on the center line (3 o'clock)
        QVERIFY2(std::fabs(r.left() - (rim + 14)) < 1.5, qPrintable(QStringLiteral("plate starts at %1, rim %2").arg(r.left()).arg(rim)));
        QCOMPARE(plate->height(), pie->property("hubDescription").toString().isEmpty() ? 42.0 : 62.0);
        // Its name reads on it in every theme (audit TH-23: Petal's dark
        // label sat on a near-black plate).
        auto *nameText = findItem(plate, QStringLiteral("hublessPlateName"));
        QVERIFY(nameText);
        const double ratio = contrast(nameText->property("color").value<QColor>(), plate->property("color").value<QColor>());
        QVERIFY2(ratio >= 4.5, qPrintable(QStringLiteral("contrast %1").arg(ratio)));
    }

    // A theme that cannot be read never leaves the pie undrawn: the look
    // falls back to the default, Ember.
    void anUnreadableThemeFallsBackToEmber()
    {
        QScopedPointer<QObject> root(create(QStringLiteral("no-such-theme")));
        QVERIFY(root);
        QObject *theme = root->property("theme").value<QObject *>();
        QCOMPARE(theme->property("status").toInt(), 2); // Theme.Error
        QVERIFY(theme->property("errorString").toString().contains(QLatin1String("no theme called")));
        auto *look = root->property("view").value<QQuickItem *>()->property("lookItem").value<QQuickItem *>();
        QCOMPARE(look->property("activeTheme").value<QObject *>()->property("name").toString(), QStringLiteral("Ember"));
    }

    // What every host does: PieView's look is ActiveTheme.look, and surfaces
    // drawn in palette colors use ThemePalette. Both are Ember, never the
    // engine's placeholder or the desktop's accent (the Dell finding, 2026-11-30).
    void hostsGetTheActiveTheme()
    {
        QQmlComponent component(&m_engine);
        component.setData(R"(
import QtQuick
import org.ticktock.pieengine
import org.ticktock.themes
Item {
    width: 400; height: 400
    property alias view: view
    property alias themePalette: themePalette
    property alias nested: nested
    PieController { id: pie; screen: Qt.rect(0, 0, 400, 400) }
    PieView { id: view; anchors.fill: parent; controller: pie; look: ActiveTheme.look }
    ThemePalette { id: themePalette }
    // A nested component: here an id named "palette" would lose to the
    // delegate's own Item.palette, so hosts use the id themePalette.
    Repeater { id: nested; model: 1; delegate: Item { property color seen: themePalette.highlight } }
}
)",
                          QUrl(QStringLiteral("file:///host_test.qml")));
        QScopedPointer<QObject> root(component.create());
        QVERIFY2(root, qPrintable(component.errorString()));
        auto *look = root->property("view").value<QQuickItem *>()->property("lookItem").value<QQuickItem *>();
        QVERIFY(look);
        QVERIFY(QString::fromLatin1(look->metaObject()->className()).startsWith(QLatin1String("ThemedLook")));
        QCOMPARE(look->property("activeTheme").value<QObject *>()->property("name").toString(), QStringLiteral("Ember"));
        // The visible outer radius is radius times this (Ember's glass disc reaches 1.129).
        QCOMPARE(look->property("outerRadiusFactor").toDouble(), 1.129);
        QObject *palette = root->property("themePalette").value<QObject *>();
        QCOMPARE(palette->property("highlight").value<QColor>(), QColor(QStringLiteral("#ffb23f")));
        QCOMPARE(palette->property("highlightedText").value<QColor>(), QColor(QStringLiteral("#0e1116")));
        QCOMPARE(palette->property("window").value<QColor>(), QColor(QStringLiteral("#0e1118")));
        QCOMPARE(palette->property("windowText").value<QColor>(), QColor(QStringLiteral("#e9edf3")));
        QCOMPARE(palette->property("raised").value<QColor>(), QColor(QStringLiteral("#1d232e"))); // the Timepiece's core pill
        // Buttons are raised: visible on the surface (notification quick replies).
        QCOMPARE(palette->property("button").value<QColor>(), QColor(QStringLiteral("#1d232e")));
        for (const char *role : {"button", "mid", "midlight", "light", "dark", "base"}) {
            QCOMPARE(palette->property(role).value<QColor>().alpha(), 255);
        }
        auto *nested = root->property("nested").value<QQuickItem *>();
        QVERIFY(nested);
        QQuickItem *delegate = nullptr;
        QMetaObject::invokeMethod(nested, "itemAt", Q_RETURN_ARG(QQuickItem *, delegate), Q_ARG(int, 0));
        QVERIFY(delegate);
        QCOMPARE(delegate->property("seen").value<QColor>(), QColor(QStringLiteral("#ffb23f")));
    }

    // Version 3 (maintainer decision, 2026-11-30): a theme with one key draws
    // as Ember with that key changed; a broken theme, no theme, or one that is
    // not there, is Ember.
    void aOneKeyThemeRendersAsEmber()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        auto write = [&](const QString &name, const char *json) { // single quotes for double
            QVERIFY(QDir(dir.path()).mkpath(name));
            QFile f(dir.filePath(name + QStringLiteral("/theme.json")));
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write(QByteArray(json).replace('\'', '"'));
        };
        write(QStringLiteral("blue"), "{'format': 'org.ticktock.theme', 'version': 3, 'id': 'org.example.blue', 'name': 'Blue', 'colors': {'accent': '#3fa9ff'}}");
        write(QStringLiteral("broken"), "{'format': 'org.ticktock.theme', 'version': 3, 'id': 'org.example.broken', 'name': 'Broken', 'colors': {'accent': ");

        QScopedPointer<QObject> blue(create(dir.filePath(QStringLiteral("blue"))));
        QVERIFY(blue);
        QObject *theme = blue->property("theme").value<QObject *>();
        QCOMPARE(theme->property("status").toInt(), 1); // Theme.Ready
        QCOMPARE(theme->property("name").toString(), QStringLiteral("Blue"));
        const QVariantMap colors = theme->property("colors").toMap();
        QCOMPARE(colors.value(QStringLiteral("accent")).value<QColor>(), QColor(QStringLiteral("#3fa9ff")));
        QCOMPARE(colors.value(QStringLiteral("surface")).value<QColor>(), QColor(QStringLiteral("#0e1118")));
        QCOMPARE(theme->property("shape").toMap().value(QStringLiteral("discOuter")).toDouble(), 1.129);
        // Ember's sounds, from Ember's folder.
        const QString openUrl = theme->property("sounds").toMap().value(QStringLiteral("open")).toMap().value(QStringLiteral("url")).toString();
        QVERIFY2(openUrl.startsWith(QLatin1String("qrc:/ticktock-themes/ember/sounds/")), qPrintable(openUrl));
        QVERIFY(QFile::exists(openUrl.mid(3)));
        // Drawn: the look reads that theme, and the aimed slice is in its accent.
        auto *window = qobject_cast<QQuickWindow *>(blue.data());
        QVERIFY(QTest::qWaitForWindowExposed(window));
        auto *look = blue->property("view").value<QQuickItem *>()->property("lookItem").value<QQuickItem *>();
        QCOMPARE(look->property("activeTheme").value<QObject *>(), theme);
        QCOMPARE(look->property("colors").toMap().value(QStringLiteral("accent")).value<QColor>(), QColor(QStringLiteral("#3fa9ff")));

        // ActiveTheme: no source, a broken theme and a missing one are Ember;
        // the one-key theme is itself.
        QQmlComponent component(&m_engine);
        component.setData("import QtQuick\nimport org.ticktock.themes\nQtObject { property QtObject active: ActiveTheme }", QUrl(QStringLiteral("file:///active.qml")));
        QScopedPointer<QObject> holder(component.create());
        QVERIFY2(holder, qPrintable(component.errorString()));
        QObject *active = holder->property("active").value<QObject *>();
        auto activeName = [&] { return active->property("theme").value<QObject *>()->property("name").toString(); };
        QCOMPARE(activeName(), QStringLiteral("Ember"));
        active->setProperty("source", dir.filePath(QStringLiteral("broken")));
        QCOMPARE(activeName(), QStringLiteral("Ember"));
        QVERIFY(!active->property("loaded").value<QObject *>()->property("errorString").toString().isEmpty());
        active->setProperty("source", QStringLiteral("org.example.nowhere"));
        QCOMPARE(activeName(), QStringLiteral("Ember"));
        active->setProperty("source", dir.filePath(QStringLiteral("blue")));
        QCOMPARE(activeName(), QStringLiteral("Blue"));
        active->setProperty("source", QString());
        QCOMPARE(activeName(), QStringLiteral("Ember"));
    }

    // Theme sources (maintainer decision, 2026-11-30): "plasma" follows the
    // desktop's color scheme and accent (Breeze's blue here), with Ember's
    // shape, motion and sound; "ticktock" is Tick-Tock's own (Ember's amber).
    // Both switch live, and the Plasma source follows a scheme change live.
    void themeSourcesSwitchLive()
    {
        const QPalette before = QGuiApplication::palette();
        QPalette breeze = before;
        breeze.setColor(QPalette::Window, QColor(QStringLiteral("#202326")));
        breeze.setColor(QPalette::WindowText, QColor(QStringLiteral("#fcfcfc")));
        breeze.setColor(QPalette::Base, QColor(QStringLiteral("#141618")));
        breeze.setColor(QPalette::Text, QColor(QStringLiteral("#fcfcfc")));
        breeze.setColor(QPalette::Highlight, QColor(QStringLiteral("#3daee9")));
        breeze.setColor(QPalette::HighlightedText, QColor(QStringLiteral("#fcfcfc")));
        breeze.setColor(QPalette::Button, QColor(QStringLiteral("#292c30")));
        QGuiApplication::setPalette(breeze);

        QQmlComponent component(&m_engine);
        component.setData("import QtQuick\nimport org.ticktock.themes\n"
                          "QtObject { property QtObject active: ActiveTheme; property QtObject themePalette: ThemePalette {} }",
                          QUrl(QStringLiteral("file:///sources.qml")));
        QScopedPointer<QObject> holder(component.create());
        QVERIFY2(holder, qPrintable(component.errorString()));
        QObject *active = holder->property("active").value<QObject *>();
        QObject *themePalette = holder->property("themePalette").value<QObject *>();
        auto theme = [&] { return active->property("theme").value<QObject *>(); };
        auto accent = [&] { return theme()->property("colors").toMap().value(QStringLiteral("accent")).value<QColor>(); };
        const QColor amber(QStringLiteral("#ffb23f")), blue(QStringLiteral("#3daee9"));

        QCOMPARE(active->property("themeSource").toString(), QStringLiteral("ticktock"));
        QCOMPARE(active->property("themeSources").toStringList(), QStringList({QStringLiteral("ticktock"), QStringLiteral("plasma")}));
        QCOMPARE(accent(), amber);

        active->setProperty("themeSource", QStringLiteral("plasma"));
        QCOMPARE(theme()->property("status").toInt(), 1); // Theme.Ready
        // Breeze ("default", the test's plasmarc names none) has no colors
        // file and no Tick-Tock extras: the palette's colors over Ember.
        QCOMPARE(theme()->property("name").toString(), QStringLiteral("Ember"));
        QCOMPARE(accent(), blue);
        QCOMPARE(themePalette->property("highlight").value<QColor>(), blue);
        const QVariantMap colors = theme()->property("colors").toMap();
        QCOMPARE(colors.value(QStringLiteral("surface")).value<QColor>(), QColor(QStringLiteral("#202326")));
        QCOMPARE(colors.value(QStringLiteral("label")).value<QColor>(), QColor(QStringLiteral("#fcfcfc")));
        QCOMPARE(themePalette->property("raised").value<QColor>(), QColor(QStringLiteral("#292c30"))); // Plasma's button
        // Everything else is Ember's, its sounds from Ember's folder.
        QCOMPARE(theme()->property("shape").toMap().value(QStringLiteral("discOuter")).toDouble(), 1.129);
        QCOMPARE(theme()->property("animation").toMap().value(QStringLiteral("open")).toMap().value(QStringLiteral("duration")).toInt(),
                 active->property("ember").value<QObject *>()->property("animation").toMap().value(QStringLiteral("open")).toMap().value(QStringLiteral("duration")).toInt());
        const QString openUrl = theme()->property("sounds").toMap().value(QStringLiteral("open")).toMap().value(QStringLiteral("url")).toString();
        QVERIFY2(openUrl.startsWith(QLatin1String("qrc:/ticktock-themes/ember/sounds/")), qPrintable(openUrl));

        // The desktop's accent changes: the Plasma source follows at once.
        QPalette red = breeze;
        red.setColor(QPalette::Highlight, QColor(QStringLiteral("#e93d58")));
        QGuiApplication::setPalette(red);
        QTRY_COMPARE(accent(), QColor(QStringLiteral("#e93d58")));

        // Back to Tick-Tock's own: Ember's amber, whatever the desktop says.
        active->setProperty("themeSource", QStringLiteral("ticktock"));
        QCOMPARE(accent(), amber);
        QCOMPARE(themePalette->property("highlight").value<QColor>(), amber);

        QGuiApplication::setPalette(before);
    }

    // The "plasma" source reads the active Plasma style (decision 16): its
    // own colors file and its Tick-Tock extras, followed when plasmarc names
    // another style; a style without extras gives Ember's metrics.
    void plasmaStyleGivesColorsAndExtras()
    {
        QQmlComponent component(&m_engine);
        component.setData("import QtQuick\nimport org.ticktock.themes\n"
                          "QtObject { property QtObject active: ActiveTheme; property QtObject style: PlasmaStyle }",
                          QUrl(QStringLiteral("file:///plasma-style.qml")));
        QScopedPointer<QObject> holder(component.create());
        QVERIFY2(holder, qPrintable(component.errorString()));
        QObject *active = holder->property("active").value<QObject *>();
        QObject *style = holder->property("style").value<QObject *>();
        if (style->property("backend").toString() != QLatin1String("kde"))
            QSKIP("Built without KDE Frameworks: the plasma source follows the application palette only");

        // A Plasma style "test.blue" with Breeze's blue and white on dark
        // grey, and extras that widen the disc.
        QTemporaryDir data;
        QVERIFY(data.isValid());
        const QString styleDir = data.path() + QStringLiteral("/plasma/desktoptheme/test.blue");
        QVERIFY(QDir().mkpath(styleDir + QStringLiteral("/ticktock")));
        auto write = [](const QString &path, const QByteArray &contents) {
            QFile f(path);
            return f.open(QIODevice::WriteOnly) && f.write(contents) == contents.size();
        };
        QVERIFY(write(styleDir + QStringLiteral("/metadata.json"), "{\"KPlugin\": {\"Id\": \"test.blue\", \"Name\": \"Test blue\"}}"));
        QVERIFY(write(styleDir + QStringLiteral("/colors"),
                      "[Colors:Window]\nBackgroundNormal=32,35,38\nForegroundNormal=252,252,252\n"
                      "[Colors:View]\nBackgroundNormal=20,22,24\nForegroundNormal=252,252,252\n"
                      "[Colors:Button]\nBackgroundNormal=41,44,48\n"
                      "[Colors:Selection]\nBackgroundNormal=61,174,233\nForegroundNormal=252,252,252\n"));
        QVERIFY(write(styleDir + QStringLiteral("/ticktock/theme.json"),
                      "{\"format\": \"org.ticktock.theme\", \"version\": 3, \"id\": \"org.example.blue\", \"name\": \"Blue extras\","
                      " \"shape\": {\"discOuter\": 1.2}}"));
        // plasmarc in the run's own config home (initTestCase), which
        // KConfig opened when the style was first read.
        const QString configDir = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation);
        QVERIFY(QDir().mkpath(configDir));
        const QString plasmarc = configDir + QStringLiteral("/plasmarc");
        QVERIFY(write(plasmarc, "[Theme]\nname=test.blue\n"));

        const QByteArray dataBefore = qgetenv("XDG_DATA_HOME");
        qputenv("XDG_DATA_HOME", data.path().toLocal8Bit());
        auto restore = qScopeGuard([&] {
            if (dataBefore.isEmpty())
                qunsetenv("XDG_DATA_HOME");
            else
                qputenv("XDG_DATA_HOME", dataBefore);
            QFile::remove(plasmarc);
            QMetaObject::invokeMethod(style, "reload");
        });
        QMetaObject::invokeMethod(style, "reload");

        active->setProperty("themeSource", QStringLiteral("plasma"));
        auto theme = [&] { return active->property("theme").value<QObject *>(); };
        auto color = [&](const char *token) { return theme()->property("colors").toMap().value(QLatin1String(token)).value<QColor>(); };
        QCOMPARE(style->property("name").toString(), QStringLiteral("test.blue"));
        QVERIFY(style->property("ownColors").toBool());
        QCOMPARE(QDir(style->property("extras").toString()), QDir(styleDir + QStringLiteral("/ticktock")));
        QCOMPARE(theme()->property("status").toInt(), 1); // Theme.Ready
        QCOMPARE(theme()->property("name").toString(), QStringLiteral("Blue extras"));
        QCOMPARE(color("accent"), QColor(QStringLiteral("#3daee9")));
        QCOMPARE(color("surface"), QColor(QStringLiteral("#202326")));
        QCOMPARE(color("label"), QColor(QStringLiteral("#fcfcfc")));
        QCOMPARE(color("hub"), QColor(QStringLiteral("#141618")));
        QCOMPARE(color("raised"), QColor(QStringLiteral("#292c30")));
        QCOMPARE(theme()->property("shape").toMap().value(QStringLiteral("discOuter")).toDouble(), 1.2); // the extras'
        // What the extras leave out is Ember's, its sounds from Ember's folder.
        QCOMPARE(theme()->property("shape").toMap().value(QStringLiteral("dimmedOpacity")).toDouble(), 0.34);
        const QString openUrl = theme()->property("sounds").toMap().value(QStringLiteral("open")).toMap().value(QStringLiteral("url")).toString();
        QVERIFY2(openUrl.startsWith(QLatin1String("qrc:/ticktock-themes/ember/sounds/")), qPrintable(openUrl));

        // plasmarc names Breeze ("default", no colors file, no extras): the
        // palette's colors on Ember's metrics.
        // Followed from the file itself, with no ConfigChanged: the tools
        // that write plasmarc may exit before it goes out (RcFileWatch).
        QVERIFY(write(plasmarc, "[Theme]\nname=default\n"));
        QTRY_COMPARE(style->property("name").toString(), QStringLiteral("default"));
        QVERIFY(!style->property("ownColors").toBool());
        QCOMPARE(style->property("extras").toString(), QString());
        QCOMPARE(theme()->property("name").toString(), QStringLiteral("Ember"));
        QCOMPARE(theme()->property("shape").toMap().value(QStringLiteral("discOuter")).toDouble(), 1.129);
        QCOMPARE(color("accent"), QGuiApplication::palette().color(QPalette::Active, QPalette::Highlight));

        active->setProperty("themeSource", QStringLiteral("ticktock"));
    }

    // The Theme settings in ticktockrc [Theme] (docs/settings-conventions.md)
    // start the active theme: Source picks the source, Name the Tick-Tock
    // theme; no file is Ember from Tick-Tock's own themes.
    void themeSettingsComeFromTicktockrc()
    {
        const QByteArray envBefore = qgetenv("TICKTOCK_THEME_SOURCE");
        qunsetenv("TICKTOCK_THEME_SOURCE");
        const QString configDir = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation);
        QVERIFY(QDir().mkpath(configDir));
        const QString rc = configDir + QStringLiteral("/ticktockrc");
        auto write = [&rc](const QByteArray &contents) {
            QFile f(rc);
            return f.open(QIODevice::WriteOnly) && f.write(contents) == contents.size();
        };
        auto restore = qScopeGuard([&] {
            QFile::remove(rc);
            if (!envBefore.isEmpty())
                qputenv("TICKTOCK_THEME_SOURCE", envBefore);
        });

        // Its own engine: ActiveTheme and ThemeSettings fresh, bindings intact.
        QQmlEngine engine;
        engine.addImportPath(QStringLiteral(QML_IMPORT_DIR));
        QQmlComponent component(&engine);
        component.setData("import QtQuick\nimport org.ticktock.themes\n"
                          "QtObject { property QtObject active: ActiveTheme; property QtObject settings: ThemeSettings; property QtObject style: PlasmaStyle }",
                          QUrl(QStringLiteral("file:///theme-settings.qml")));
        QScopedPointer<QObject> holder(component.create());
        QVERIFY2(holder, qPrintable(component.errorString()));
        QObject *active = holder->property("active").value<QObject *>();
        QObject *settings = holder->property("settings").value<QObject *>();
        auto name = [&] { return active->property("theme").value<QObject *>()->property("name").toString(); };
        QCOMPARE(active->property("themeSource").toString(), QStringLiteral("ticktock"));
        QCOMPARE(name(), QStringLiteral("Ember"));
        if (holder->property("style").value<QObject *>()->property("backend").toString() != QLatin1String("kde"))
            QSKIP("Built without KDE Frameworks: ticktockrc is not read");

        QVERIFY(write("[Theme]\nName=" PETAL_DIR "\n"));
        QMetaObject::invokeMethod(settings, "reload");
        QCOMPARE(active->property("source").toString(), QStringLiteral(PETAL_DIR));
        QCOMPARE(name(), QStringLiteral("Petal"));

        QVERIFY(write("[Theme]\nSource=plasma\nName=" PETAL_DIR "\n"));
        QMetaObject::invokeMethod(settings, "reload");
        QCOMPARE(active->property("themeSource").toString(), QStringLiteral("plasma"));

        // The environment wins over the file; a value that is no source is ignored.
        qputenv("TICKTOCK_THEME_SOURCE", "ticktock");
        QMetaObject::invokeMethod(settings, "reload");
        QCOMPARE(active->property("themeSource").toString(), QStringLiteral("ticktock"));
        qunsetenv("TICKTOCK_THEME_SOURCE");
        QVERIFY(write("[Theme]\nSource=sideways\n"));
        QMetaObject::invokeMethod(settings, "reload");
        QCOMPARE(active->property("themeSource").toString(), QStringLiteral("ticktock"));
        QCOMPARE(name(), QStringLiteral("Ember"));
    }

    // A change of form is animated (tick-tock-pie-engine docs/looks.md): a
    // zoom step near an edge turns the pie into a fan, and the look swings
    // its slices there over the theme's zoom motion instead of jumping.
    void aChangeOfFormIsAnimated()
    {
        QScopedPointer<QObject> root(create(QStringLiteral("ember")));
        QVERIFY(root);
        auto *window = qobject_cast<QQuickWindow *>(root.data());
        QVERIFY(QTest::qWaitForWindowExposed(window));
        QObject *pie = root->property("controller").value<QObject *>();
        auto *view = root->property("view").value<QQuickItem *>();
        QObject *look = view->property("lookItem").value<QObject *>();
        QVERIFY(look);
        auto engineLevel = [&] { return pie->property("levels").toList().constFirst().toMap(); };
        auto drawnLevel = [&] { return look->property("shown").toList().constFirst().toMap(); };
        // Zoom this pie without remembering it: a remembered zoom
        // (ticktockrc [Pie][Zoom]) would carry into later tests.
        pie->setProperty("rememberZoom", false);

        QVariant ok;
        QVERIFY(QMetaObject::invokeMethod(root.data(), "summonHover", Q_RETURN_ARG(QVariant, ok), Q_ARG(QVariant, 180), Q_ARG(QVariant, 400)));
        QVERIFY(ok.toBool());
        settleView(view); // the bloom
        if (QTest::currentTestFailed())
            return;
        const int formBefore = engineLevel().value(QStringLiteral("form")).toInt();
        const double spanBefore = engineLevel().value(QStringLiteral("span")).toDouble();
        // Slow motion (the zoom's 240 ms becomes 4.8 s, so the swing is long
        // enough to catch midway on any runner), then grow until the pie no
        // longer fits beside the edge.
        view->setProperty("motionScale", 20);
        int steps = 0;
        while (engineLevel().value(QStringLiteral("form")).toInt() == formBefore && steps < 12) {
            QMetaObject::invokeMethod(pie, "zoomBy", Q_ARG(int, 1));
            ++steps;
        }
        const QVariantMap target = engineLevel();
        QVERIFY2(target.value(QStringLiteral("form")).toInt() != formBefore, "no change of form after 12 zoom steps");
        const double spanAfter = target.value(QStringLiteral("span")).toDouble();
        QVERIFY(spanAfter < spanBefore);

        // State, not time (a fast or loaded runner): wait until the look's
        // own swing is under way and not yet over, and read what it draws in
        // the same turn of the event loop.
        double progress = -1, midway = -1;
        const bool swinging = QTest::qWaitFor([&] {
            progress = look->property("formProgress").toDouble();
            if (progress <= 0.05 || progress >= 0.95)
                return false;
            midway = drawnLevel().value(QStringLiteral("span")).toDouble();
            return true;
        }, 10000);
        QVERIFY2(swinging, qPrintable(QStringLiteral("no swing under way (progress %1)").arg(progress)));
        QVERIFY2(midway < spanBefore - 1 && midway > spanAfter + 1,
                 qPrintable(QStringLiteral("drawn span %1 at progress %2 is not between %3 and %4").arg(midway).arg(progress).arg(spanBefore).arg(spanAfter)));
        QCOMPARE(drawnLevel().value(QStringLiteral("slices")).toList().size(), target.value(QStringLiteral("slices")).toList().size());

        QTRY_COMPARE_WITH_TIMEOUT(drawnLevel().value(QStringLiteral("span")).toDouble(), spanAfter, 10000);
        QCOMPARE(drawnLevel().value(QStringLiteral("spanStart")).toDouble(), engineLevel().value(QStringLiteral("spanStart")).toDouble());
        view->setProperty("motionScale", 1);
        QMetaObject::invokeMethod(pie, "dismiss");
    }

    // The look follows the pie's animation speed (tick-tock-pie-engine
    // docs/animation-speed.md): each Theme.animation duration times its
    // effect's factor; a flip follows All effects (it is the controls'
    // effect); the hand following the pointer has no speed.
    void lookFollowsTheSpeed()
    {
        QScopedPointer<QObject> root(create(QStringLiteral("ember")));
        QVERIFY(root);
        auto *view = root->property("view").value<QQuickItem *>();
        QObject *look = view->property("lookItem").value<QObject *>();
        QVERIFY(look);
        auto ms = [&](const char *motion, const char *effect) {
            QVariant r;
            QMetaObject::invokeMethod(look, "ms", Q_RETURN_ARG(QVariant, r), Q_ARG(QVariant, QString::fromLatin1(motion)),
                                      Q_ARG(QVariant, QString::fromLatin1(effect)));
            return r.toInt();
        };
        // Standard: Ember's durations as they are (the half-speed look).
        QCOMPARE(ms("open", "open"), 280);
        QCOMPARE(ms("flip", "controls"), 360);
        // The host's override, for every effect: Slower, then Off.
        view->setProperty("motionScale", 2);
        QCOMPARE(ms("open", "open"), 560);
        QCOMPARE(ms("close", "close"), 440);
        QCOMPARE(ms("flip", "controls"), 720);
        QCOMPARE(ms("aimHand", "hand"), 50);
        view->setProperty("motionScale", 0);
        QCOMPARE(ms("open", "open"), 0);
        QCOMPARE(ms("aimHand", "hand"), 50);

        // One factor per pie effect.
        view->setProperty("motionScale", 1);
        QQmlComponent factors(&m_engine);
        factors.setData("import QtQuick\nQtObject { property real opening: 0.5; property real closing: 2; property real aimHighlight: 1;"
                        " property real hubLabel: 1; property real swap: 1; property real submenu: 1.5; property real zoom: 0.75 }",
                        QUrl(QStringLiteral("file:///speed.qml")));
        QScopedPointer<QObject> speed(factors.create());
        QVERIFY2(speed, qPrintable(factors.errorString()));
        look->setProperty("speed", QVariant::fromValue(speed.data()));
        QCOMPARE(ms("open", "open"), 140);
        QCOMPARE(ms("close", "close"), 440);
        QCOMPARE(ms("selectFlash", "close"), 360);
        QCOMPARE(ms("submenu", "submenu"), 420);
        QCOMPARE(ms("zoom", "zoom"), 180);
        QCOMPARE(ms("flip", "controls"), 360); // All effects
        look->setProperty("speed", QVariant::fromValue<QObject *>(nullptr));
    }

    // Labels stay inside their slice: on a full ring of eight text-only
    // slices (the Timepiece's status pie, whose two top slots are Volume and
    // Do not disturb), no two neighbouring labels overlap, in either theme.
    void labelsDoNotOverlap_data()
    {
        QTest::addColumn<QString>("name");
        QTest::addColumn<bool>("fan");
        QTest::newRow("ember ring") << QStringLiteral("ember") << false;
        QTest::newRow("petal ring") << QStringLiteral("petal") << false;
        // The status pie itself: a hubless fan up from the bottom edge.
        QTest::newRow("ember bottom fan") << QStringLiteral("ember") << true;
        QTest::newRow("petal bottom fan") << QStringLiteral("petal") << true;
    }
    void labelsDoNotOverlap()
    {
        QFETCH(QString, name);
        QFETCH(bool, fan);
        QScopedPointer<QObject> root(create(name));
        QVERIFY(root);
        QString items;
        const char *labels[] = {"Wi-Fi", "Bluetooth", "Brightness", "Volume", "Do not disturb", "Night light", "Battery", "Tray apps"};
        for (int i = 0; i < 8; ++i)
            items += QStringLiteral("%1{'id': 's%2', 'label': '%3', 'action': {'type': 'test.choose'}}").arg(i ? QStringLiteral(", ") : QString()).arg(i).arg(QLatin1String(labels[i]));
        root->setProperty("menuJson", QString(QStringLiteral("{'format': 'org.ticktock.menu', 'version': 1, 'menu': {'id': 'status', 'label': 'Status', 'items': [") + items + QStringLiteral("]}}")).replace(QLatin1Char('\''), QLatin1Char('"')));
        auto *window = qobject_cast<QQuickWindow *>(root.data());
        QVERIFY(QTest::qWaitForWindowExposed(window));
        QVariant ok;
        if (fan)
            QVERIFY(QMetaObject::invokeMethod(root.data(), "summonBottomFan", Q_RETURN_ARG(QVariant, ok), Q_ARG(QVariant, 640), Q_ARG(QVariant, 800)));
        else
            QVERIFY(QMetaObject::invokeMethod(root.data(), "summonHover", Q_RETURN_ARG(QVariant, ok), Q_ARG(QVariant, Center.x()), Q_ARG(QVariant, Center.y())));
        QVERIFY(ok.toBool());
        settleView(root->property("view").value<QQuickItem *>());
        if (QTest::currentTestFailed())
            return;
        auto *look = root->property("view").value<QQuickItem *>()->property("lookItem").value<QQuickItem *>();
        QList<QRectF> boxes;
        for (int i = 0; i < 8; ++i) {
            auto *slice = findItem(look, QStringLiteral("slice-0-%1").arg(i));
            QVERIFY(slice);
            auto *mark = findItem(slice, QStringLiteral("mark"));
            QVERIFY(mark);
            boxes << mark->mapRectToScene(QRectF(0, 0, mark->width(), mark->height()));
        }
        const QString snapshots = qEnvironmentVariable("TICKTOCK_THEMES_SNAPSHOT_DIR");
        if (!snapshots.isEmpty())
            window->grabWindow().save(QStringLiteral("%1/labels-%2-%3.png").arg(snapshots, name, fan ? QStringLiteral("fan") : QStringLiteral("ring")));
        for (int i = 0; i < (fan ? 7 : 8); ++i) {
            const QRectF a = boxes.at(i), b = boxes.at((i + 1) % 8);
            QVERIFY2(!a.intersects(b), qPrintable(QStringLiteral("%1 (%2,%3 %4x%5) overlaps %6 (%7,%8 %9x%10)")
                                                      .arg(QLatin1String(labels[i])).arg(a.x()).arg(a.y()).arg(a.width()).arg(a.height())
                                                      .arg(QLatin1String(labels[(i + 1) % 8])).arg(b.x()).arg(b.y()).arg(b.width()).arg(b.height())));
        }
    }

    // A submenu slice's chevron shares the slice with its mark, on the
    // outward side: midway between the mark's edge and the tick ring's inner
    // edge, equal gaps, with or without an icon (rule 2.23).
    void chevronSharesTheSlice()
    {
        QScopedPointer<QObject> root(create(QStringLiteral("ember")));
        QVERIFY(root);
        QString items;
        for (int i = 0; i < 8; ++i)
            items += QStringLiteral("%1{'id': 's%2', 'label': 'Item number %2', %3'items': [{'id': 'c%2', 'label': 'Child', 'action': {'type': 'test.choose'}}]}")
                         .arg(i ? QStringLiteral(", ") : QString()).arg(i).arg(i % 2 ? QStringLiteral("'icon': 'folder', ") : QString());
        root->setProperty("menuJson", QString(QStringLiteral("{'format': 'org.ticktock.menu', 'version': 1, 'menu': {'id': 'm', 'label': 'M', 'items': [") + items + QStringLiteral("]}}")).replace(QLatin1Char('\''), QLatin1Char('"')));
        auto *window = qobject_cast<QQuickWindow *>(root.data());
        QVERIFY(QTest::qWaitForWindowExposed(window));
        QVariant ok;
        QVERIFY(QMetaObject::invokeMethod(root.data(), "summonHover", Q_RETURN_ARG(QVariant, ok), Q_ARG(QVariant, Center.x()), Q_ARG(QVariant, Center.y())));
        QVERIFY(ok.toBool());
        settleView(root->property("view").value<QQuickItem *>());
        if (QTest::currentTestFailed())
            return;
        const QVariantMap lv = root->property("controller").value<QObject *>()->property("levels").toList().at(0).toMap();
        const double radius = lv.value(QStringLiteral("radius")).toDouble();
        auto *look = root->property("view").value<QQuickItem *>()->property("lookItem").value<QQuickItem *>();
        for (int i = 0; i < 8; ++i) {
            auto *slice = findItem(look, QStringLiteral("slice-0-%1").arg(i));
            QVERIFY(slice);
            auto *mark = findItem(slice, QStringLiteral("mark"));
            auto *chevron = findItem(slice, QStringLiteral("chevron"));
            QVERIFY(mark && chevron);
            QVERIFY(chevron->isVisible());
            const QRectF m = mark->mapRectToScene(QRectF(0, 0, mark->width(), mark->height()));
            const QRectF c = chevron->mapRectToScene(QRectF(0, 0, chevron->width(), chevron->height()));
            QVERIFY2(!m.intersects(c.adjusted(1, 1, -1, -1)), qPrintable(QStringLiteral("slice %1: chevron over its mark").arg(i)));
            const QPointF from(lv.value(QStringLiteral("x")).toDouble(), lv.value(QStringLiteral("y")).toDouble());
            // Midway between the mark's outer edge and the tick ring's inner
            // edge (Ember: radius + band.from), along the centre line.
            const double zoom = look->property("zoom").toDouble();
            const double ringIn = radius + 9 * zoom;
            const QLineF toMark(from, m.center());
            const double ux = (m.center().x() - from.x()) / toMark.length(), uy = (m.center().y() - from.y()) / toMark.length();
            const double edge = toMark.length() + (qAbs(ux) * m.width() + qAbs(uy) * m.height()) / 2;
            const double at = QLineF(from, c.center()).length();
            const double gapIn = (at - edge), gapOut = ringIn - at;
            QVERIFY2(qAbs(gapIn - gapOut) < 3, qPrintable(QStringLiteral("slice %1: gaps %2 and %3").arg(i).arg(gapIn).arg(gapOut)));
            QVERIFY2(gapIn > 1 && gapOut > 1, qPrintable(QStringLiteral("slice %1: gaps %2 and %3").arg(i).arg(gapIn).arg(gapOut)));
        }
    }

    // The hub's second line fits like the first: a long date shrinks or
    // wraps to two lines before it elides (the status pie's "Saturday 5 December").
    void hubSecondLineFits()
    {
        QScopedPointer<QObject> root(create(QStringLiteral("ember")));
        QVERIFY(root);
        root->setProperty("menuJson", QString(QStringLiteral("{'format': 'org.ticktock.menu', 'version': 1, 'menu': {'id': 'm', 'label': 'Status', 'description': 'Saturday 5 December', 'items': [{'id': 'a', 'label': 'A', 'action': {'type': 'test.choose'}}, {'id': 'b', 'label': 'B', 'action': {'type': 'test.choose'}}]}}")).replace(QLatin1Char('\''), QLatin1Char('"')));
        auto *window = qobject_cast<QQuickWindow *>(root.data());
        QVERIFY(QTest::qWaitForWindowExposed(window));
        QVariant ok;
        QVERIFY(QMetaObject::invokeMethod(root.data(), "summonHover", Q_RETURN_ARG(QVariant, ok), Q_ARG(QVariant, Center.x()), Q_ARG(QVariant, Center.y())));
        QVERIFY(ok.toBool());
        settleView(root->property("view").value<QQuickItem *>());
        if (QTest::currentTestFailed())
            return;
        auto *look = root->property("view").value<QQuickItem *>()->property("lookItem").value<QQuickItem *>();
        auto *sub = findItem(look, QStringLiteral("hubSub"));
        QVERIFY(sub);
        QCOMPARE(sub->property("text").toString(), QStringLiteral("Saturday 5 December"));
        // Not elided: every line shows in full.
        QVERIFY2(!sub->property("truncated").toBool(), "the date is elided");
    }

    // slicesContentHidden (set by the pie-to-search morph): the marks and
    // chevrons go, the disc and its slices stay.
    void slicesContentCanBeHidden()
    {
        QScopedPointer<QObject> root(create(QStringLiteral("ember")));
        QVERIFY(root);
        root->setProperty("menuJson", QString(QStringLiteral("{'format': 'org.ticktock.menu', 'version': 1, 'menu': {'id': 'm', 'label': 'M', 'items': [{'id': 'a', 'label': 'A', 'icon': 'folder', 'items': [{'id': 'c', 'label': 'C', 'action': {'type': 'test.choose'}}]}, {'id': 'b', 'label': 'B', 'action': {'type': 'test.choose'}}]}}")).replace(QLatin1Char('\''), QLatin1Char('"')));
        auto *window = qobject_cast<QQuickWindow *>(root.data());
        QVERIFY(QTest::qWaitForWindowExposed(window));
        QVariant ok;
        QVERIFY(QMetaObject::invokeMethod(root.data(), "summonHover", Q_RETURN_ARG(QVariant, ok), Q_ARG(QVariant, Center.x()), Q_ARG(QVariant, Center.y())));
        QVERIFY(ok.toBool());
        settleView(root->property("view").value<QQuickItem *>());
        if (QTest::currentTestFailed())
            return;
        auto *look = root->property("view").value<QQuickItem *>()->property("lookItem").value<QQuickItem *>();
        auto *slice = findItem(look, QStringLiteral("slice-0-0"));
        QVERIFY(slice);
        QVERIFY(findItem(slice, QStringLiteral("mark"))->isVisible());
        QVERIFY(findItem(slice, QStringLiteral("chevron"))->isVisible());
        auto *hubText = findItem(look, QStringLiteral("hubText"));
        QVERIFY(hubText && hubText->isVisible());
        QVERIFY(look->setProperty("slicesContentHidden", true));
        QVERIFY(!hubText->isVisible());
        QVERIFY(findItem(look, QStringLiteral("hub"))->isVisible()); // its disc stays
        for (const char *name : {"mark", "chevron"})
            QVERIFY2(!findItem(slice, QLatin1String(name))->isVisible(), name);
        QVERIFY(findItem(look, QStringLiteral("level-0"))->isVisible()); // the disc stays
        look->setProperty("slicesContentHidden", false);
        QVERIFY(findItem(slice, QStringLiteral("mark"))->isVisible());
        QVERIFY(hubText->isVisible());
    }

    // Fans at the screen's corners (a quarter, 90°) and edges (a half) draw
    // their disc across the whole fan (the Table's widget fan broke in every
    // corner on the Dell): next to the hub, the pixels are the disc's, not
    // the desktop behind it, at both ends of the fan and in its middle.
    void fansDrawTheirDisc_data()
    {
        QTest::addColumn<QPoint>("at");
        QTest::newRow("top left") << QPoint(10, 10);
        QTest::newRow("top right") << QPoint(1270, 10);
        QTest::newRow("bottom right") << QPoint(1270, 790);
        QTest::newRow("bottom left") << QPoint(10, 790);
        QTest::newRow("left edge") << QPoint(10, 400);
        QTest::newRow("bottom edge") << QPoint(640, 790);
    }
    void fansDrawTheirDisc()
    {
        QFETCH(QPoint, at);
        QScopedPointer<QObject> root(create(QStringLiteral("ember")));
        QVERIFY(root);
        auto *window = qobject_cast<QQuickWindow *>(root.data());
        QVERIFY(QTest::qWaitForWindowExposed(window));
        QVariant ok;
        QVERIFY(QMetaObject::invokeMethod(root.data(), "summonHover", Q_RETURN_ARG(QVariant, ok), Q_ARG(QVariant, at.x()), Q_ARG(QVariant, at.y())));
        QVERIFY(ok.toBool());
        settleView(root->property("view").value<QQuickItem *>());
        if (QTest::currentTestFailed())
            return;
        const QVariantMap lv = root->property("controller").value<QObject *>()->property("levels").toList().at(0).toMap();
        const double cx = lv.value(QStringLiteral("x")).toDouble(), cy = lv.value(QStringLiteral("y")).toDouble();
        const double start = lv.value(QStringLiteral("spanStart")).toDouble(), span = lv.value(QStringLiteral("span")).toDouble();
        // Just outside the hub, under the slices (they are translucent, so
        // the disc shows through), inside the slices' marks, off the slice
        // boundaries: where a fan's disc drawn as the outer arc's segment
        // was missing.
        const double r = lv.value(QStringLiteral("hubRadius")).toDouble() + 14;
        const QImage frame = window->grabWindow();
        const QString snapshots = qEnvironmentVariable("TICKTOCK_THEMES_SNAPSHOT_DIR");
        if (!snapshots.isEmpty())
            frame.save(QStringLiteral("%1/fan-%2-%3.png").arg(snapshots).arg(at.x()).arg(at.y()));
        const double scale = frame.width() / double(window->width());
        for (double a : {start + 7, start + span * 0.43, start + span - 7}) {
            const double rad = qDegreesToRadians(a);
            const QPoint p(int((cx + r * std::sin(rad)) * scale), int((cy - r * std::cos(rad)) * scale));
            const QColor c = frame.pixelColor(p);
            // The desktop behind is #4d5866; Ember's disc is far darker.
            QVERIFY2(c.lightness() < 60, qPrintable(QStringLiteral("span %1 from %2: at %3° (%4,%5) the pixel is %6, not the disc")
                                                         .arg(span).arg(start).arg(a).arg(p.x()).arg(p.y()).arg(c.name())));
        }
    }

    // An installed theme is found by id under $XDG_DATA_HOME/tick-tock/themes;
    // only a real id is looked up there, so a source cannot reach a
    // theme.json outside that folder.
    void installedThemesAreFoundById()
    {
        QTemporaryDir data;
        QVERIFY(data.isValid());
        auto write = [&](const QString &folder) {
            QVERIFY(QDir(data.path()).mkpath(folder));
            QFile f(data.filePath(folder + QStringLiteral("/theme.json")));
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write(QByteArray("{'format': 'org.ticktock.theme', 'version': 3, 'id': 'org.example.blue', 'name': 'Blue'}").replace('\'', '"'));
        };
        write(QStringLiteral("tick-tock/themes/org.example.blue"));
        write(QStringLiteral("outside"));
        const QByteArray before = qgetenv("XDG_DATA_HOME");
        qputenv("XDG_DATA_HOME", data.path().toLocal8Bit());
        QQmlComponent component(&m_engine);
        component.setData("import QtQuick\nimport org.ticktock.themes\nTheme {}", QUrl(QStringLiteral("file:///installed.qml")));
        QScopedPointer<QObject> theme(component.create());
        QVERIFY2(theme, qPrintable(component.errorString()));
        theme->setProperty("source", QStringLiteral("org.example.blue"));
        QCOMPARE(theme->property("status").toInt(), 1); // Theme.Ready
        QCOMPARE(theme->property("name").toString(), QStringLiteral("Blue"));
        for (const QString &escape : {QStringLiteral("../../outside"), QStringLiteral("org.example.blue/../../../outside")}) {
            theme->setProperty("source", escape);
            QCOMPARE(theme->property("status").toInt(), 2); // Theme.Error
        }
        if (before.isNull())
            qunsetenv("XDG_DATA_HOME");
        else
            qputenv("XDG_DATA_HOME", before);
    }

    // Release 1 ships Ember only: Petal is not compiled in, so its short name
    // finds nothing, while its folder still loads (maintainer decision,
    // 2026-11-30).
    void onlyEmberIsShipped()
    {
        QScopedPointer<QObject> ember(create(QStringLiteral("ember")));
        QVERIFY(ember);
        QCOMPARE(ember->property("theme").value<QObject *>()->property("status").toInt(), 1); // Theme.Ready
        QScopedPointer<QObject> byName(create(QStringLiteral("org.ticktock.petal")));
        QVERIFY(byName);
        QCOMPARE(byName->property("theme").value<QObject *>()->property("status").toInt(), 2); // Theme.Error
        QVERIFY(!QFile::exists(QStringLiteral(":/ticktock-themes/petal/theme.json")));
        QScopedPointer<QObject> byFolder(create(QStringLiteral("petal")));
        QVERIFY(byFolder);
        QCOMPARE(byFolder->property("theme").value<QObject *>()->property("status").toInt(), 1);
    }

    // Not a check: what Ember costs, printed (TICKTOCK_THEMES_TIMING=1; run
    // in a nested kwin_wayland --virtual with QT_QPA_PLATFORM=wayland to see
    // OpenGL). A rotating pull of 132 moves with the ring turned by one
    // transform (pie engine #117) and through `levels` as before; a zoom
    // notch and an aim change: the GUI thread's time in the call, and the
    // render thread's sync and render of the frame that follows.
    void timings()
    {
        if (qEnvironmentVariableIsEmpty("TICKTOCK_THEMES_TIMING"))
            QSKIP("set TICKTOCK_THEMES_TIMING=1 to print Ember's timings");
        QScopedPointer<QObject> root(create(QStringLiteral("ember")));
        QVERIFY(root);
        auto *window = qobject_cast<QQuickWindow *>(root.data());
        QVERIFY(QTest::qWaitForWindowExposed(window));
        QObject *pie = root->property("controller").value<QObject *>();
        QElapsedTimer clock;
        clock.start();
        std::atomic<qint64> syncAt{0}, renderedAt{0}, frameSync{0};
        connect(window, &QQuickWindow::beforeSynchronizing, window, [&] { syncAt = clock.nsecsElapsed(); }, Qt::DirectConnection);
        connect(window, &QQuickWindow::afterRendering, window, [&] {
            renderedAt = clock.nsecsElapsed();
            frameSync = syncAt.load();
        }, Qt::DirectConnection);
        // The call's own time, then the first frame synchronised after it.
        const auto measure = [&](const std::function<void()> &change) {
            const qint64 t0 = clock.nsecsElapsed();
            change();
            const double call = (clock.nsecsElapsed() - t0) / 1e6;
            QElapsedTimer wait;
            wait.start();
            while (!(frameSync.load() > t0 && renderedAt.load() > frameSync.load()) && wait.elapsed() < 2000)
                QCoreApplication::processEvents(QEventLoop::AllEvents, 5);
            return std::pair<double, double>{call, (renderedAt.load() - frameSync.load()) / 1e6};
        };
        const auto stats = [](QList<double> v) {
            std::sort(v.begin(), v.end());
            return v.isEmpty() ? QStringLiteral("-") : QStringLiteral("median %1 max %2").arg(v.at(v.size() / 2), 0, 'f', 1).arg(v.last(), 0, 'f', 1);
        };
        auto *look = root->property("view").value<QQuickItem *>()->property("lookItem").value<QQuickItem *>();
        for (const bool transform : {false, true}) {
            QVariant ok;
            QVERIFY(QMetaObject::invokeMethod(root.data(), "summonPull", Q_RETURN_ARG(QVariant, ok), Q_ARG(QVariant, Center.x()), Q_ARG(QVariant, Center.y())));
            QVERIFY(ok.toBool());
            pie->setProperty("ringTurnTransform", transform);
            look = root->property("view").value<QQuickItem *>()->property("lookItem").value<QQuickItem *>();
            waitUntilSettled(look);
            // The first pull: 132 moves, as tick-tock-controls measured it.
            const int moves = 132;
            double total = 0;
            QList<double> frames;
            for (int i = 0; i < moves; ++i) {
                bool turned = false;
                const auto [call, frame] = measure([&] {
                    QMetaObject::invokeMethod(pie, "setPullAngle", Q_RETURN_ARG(bool, turned), Q_ARG(int, 2), Q_ARG(qreal, 60 + 180.0 * i / moves));
                });
                total += call;
                frames << frame;
            }
            qInfo("TIMING pull (%s): %d moves, GUI-thread %.0f ms, %.2f ms a move; frames (sync+render) %s ms", transform ? "transform" : "levels", moves, total, total / moves,
                  qPrintable(stats(frames)));
            QMetaObject::invokeMethod(pie, "endPull");
            QTest::qWait(400);
            QMetaObject::invokeMethod(pie, "dismiss");
            QTest::qWait(400);
        }
        QVariant ok;
        QVERIFY(QMetaObject::invokeMethod(root.data(), "summonHover", Q_RETURN_ARG(QVariant, ok), Q_ARG(QVariant, Center.x()), Q_ARG(QVariant, Center.y())));
        QVERIFY(ok.toBool());
        look = root->property("view").value<QQuickItem *>()->property("lookItem").value<QQuickItem *>();
        waitUntilSettled(look);
        QList<double> aimCalls, aimFrames;
        // A wheel spun through 8 notches, 40 ms apart: each notch's own
        // time, the longest the GUI thread was busy while it ran (a 1 ms
        // probe timer's longest gap) and once it settled, and the slowest
        // frame's sync and render.
        {
            double longest = 0;
            qint64 last = clock.nsecsElapsed();
            QTimer probe;
            probe.setInterval(1);
            connect(&probe, &QTimer::timeout, &probe, [&] {
                const qint64 now = clock.nsecsElapsed();
                longest = std::max(longest, (now - last) / 1e6);
                last = now;
            });
            std::atomic<qint64> worstFrame{0};
            auto watch = connect(window, &QQuickWindow::afterRendering, window, [&] {
                const qint64 took = clock.nsecsElapsed() - syncAt.load();
                qint64 seen = worstFrame.load();
                while (took > seen && !worstFrame.compare_exchange_weak(seen, took)) { }
            }, Qt::DirectConnection);
            // Waits in the event loop, not QTest::qWait, which sleeps 10 ms at
            // a time between events and would read as the GUI thread busy.
            const auto spin = [](int ms) {
                QEventLoop loop;
                QTimer::singleShot(ms, &loop, &QEventLoop::quit);
                loop.exec();
            };
            QList<double> notches;
            for (int round = 0; round < 2; ++round) {
                last = clock.nsecsElapsed();
                longest = 0;
                worstFrame = 0;
                probe.start();
                for (int i = 0; i < 8; ++i) {
                    const qint64 t0 = clock.nsecsElapsed();
                    QMetaObject::invokeMethod(pie, "zoomBy", Q_ARG(int, round ? -1 : 1));
                    notches << (clock.nsecsElapsed() - t0) / 1e6;
                    spin(40);
                }
                const double during = longest;
                const double worstDuring = worstFrame.load() / 1e6;
                longest = 0;
                for (int i = 0; i < 300 && look->property("zoomSettling").toBool(); ++i)
                    spin(10);
                spin(50);
                probe.stop();
                qInfo("TIMING zoom, 8 notches %s: GUI thread busy at most %.1f ms while zooming, %.1f ms when it settled; slowest frame (sync+render) %.1f ms while zooming",
                      round ? "out" : "in", during, longest, worstDuring);
            }
            disconnect(watch);
            qInfo("TIMING zoom notch (the call): GUI-thread %s ms", qPrintable(stats(notches)));
        }
        for (int i = 0; i < 8; ++i) {
            const auto [call, frame] = measure([&] { QMetaObject::invokeMethod(pie, "step", Q_ARG(int, 1)); });
            aimCalls << call;
            aimFrames << frame;
            QTest::qWait(250);
        }
        qInfo("TIMING aim change: GUI-thread %s ms; frame (sync+render) %s ms", qPrintable(stats(aimCalls)), qPrintable(stats(aimFrames)));
        QMetaObject::invokeMethod(pie, "dismiss");
    }

    // While new levels are put in, the costly fits hold their last value and
    // run once at the end: after a zoom settles, an aim and a closed submenu,
    // every slice's fits are what its geometry gives now, never a held one.
    void noFitIsLeftBehind_data()
    {
        QTest::addColumn<QString>("name");
        QTest::newRow("ember") << QStringLiteral("ember");
        QTest::newRow("petal") << QStringLiteral("petal");
    }
    void noFitIsLeftBehind()
    {
        QFETCH(QString, name);
        QScopedPointer<QObject> root(create(name));
        QVERIFY(root);
        auto *window = qobject_cast<QQuickWindow *>(root.data());
        QVERIFY(QTest::qWaitForWindowExposed(window));
        QObject *pie = root->property("controller").value<QObject *>();
        pie->setProperty("rememberZoom", false);
        QVariant ok;
        QVERIFY(QMetaObject::invokeMethod(root.data(), "summonHover", Q_RETURN_ARG(QVariant, ok), Q_ARG(QVariant, Center.x()), Q_ARG(QVariant, Center.y())));
        QVERIFY(ok.toBool());
        auto *look = root->property("view").value<QQuickItem *>()->property("lookItem").value<QQuickItem *>();
        const auto stale = [&]() -> QString {
            if (look->property("_building").toBool())
                return QStringLiteral("still building");
            const int newest = int(look->property("shown").toList().size()) - 1;
            for (int i = 0;; ++i) {
                auto *slice = findItem(look, QStringLiteral("slice-%1-%2").arg(newest).arg(i));
                if (!slice)
                    return i > 0 ? QString() : QStringLiteral("no slices");
                auto *mark = findItem(slice, QStringLiteral("mark"));
                QVariant side, label;
                QMetaObject::invokeMethod(mark, "largestSquare", Q_RETURN_ARG(QVariant, side));
                QMetaObject::invokeMethod(mark, "fitLabel", Q_RETURN_ARG(QVariant, label));
                const QVariantMap now = label.toMap(), drawn = mark->property("fit").toMap();
                if (side.toDouble() <= 0 || std::abs(side.toDouble() - mark->property("fitSide").toDouble()) > 1e-6)
                    return QStringLiteral("slice %1: icon square %2, drawn %3").arg(i).arg(side.toDouble()).arg(mark->property("fitSide").toDouble());
                for (const QString &key : {QStringLiteral("size"), QStringLiteral("lines"), QStringLiteral("width")}) {
                    if (std::abs(now.value(key).toDouble() - drawn.value(key).toDouble()) > 1e-6)
                        return QStringLiteral("slice %1: label %2 %3, drawn %4").arg(i).arg(key).arg(now.value(key).toDouble()).arg(drawn.value(key).toDouble());
                }
            }
        };
        waitUntilSettled(look);
        QCOMPARE(stale(), QString());
        auto *mark = findItem(findItem(look, QStringLiteral("slice-0-0")), QStringLiteral("mark"));
        const double before = mark->property("fitSide").toDouble();
        for (const int notches : {4, -7}) {
            QMetaObject::invokeMethod(pie, "zoomBy", Q_ARG(int, notches));
            waitUntilSettled(look);
            if (QTest::currentTestFailed())
                return;
            QCOMPARE(stale(), QString());
            QVERIFY(std::abs(mark->property("fitSide").toDouble() - before) > 1); // it did follow the zoom
        }
        QMetaObject::invokeMethod(pie, "step", Q_ARG(int, 1));
        waitUntilSettled(look);
        QCOMPARE(stale(), QString());
        QMetaObject::invokeMethod(pie, "select"); // Apps: a submenu
        waitUntilSettled(look);
        QCOMPARE(stale(), QString());
        QMetaObject::invokeMethod(pie, "dismiss");
    }

    // A text out of sight keeps its size through a zoom (ThemedLook's
    // HeldText): every new size is a font for fontconfig to find, on the GUI
    // thread and again on the render thread, and a settled zoom gave one to
    // every hidden label and count (2026-12-17). One label hidden, as under
    // its icon, and one seen.
    void aHiddenTextKeepsItsSize()
    {
        QScopedPointer<QObject> root(create(QStringLiteral("ember")));
        QVERIFY(root);
        auto *window = qobject_cast<QQuickWindow *>(root.data());
        QVERIFY(QTest::qWaitForWindowExposed(window));
        QObject *pie = root->property("controller").value<QObject *>();
        pie->setProperty("rememberZoom", false);
        QVariant ok;
        QVERIFY(QMetaObject::invokeMethod(root.data(), "summonHover", Q_RETURN_ARG(QVariant, ok), Q_ARG(QVariant, Center.x()), Q_ARG(QVariant, Center.y())));
        QVERIFY(ok.toBool());
        auto *look = root->property("view").value<QQuickItem *>()->property("lookItem").value<QQuickItem *>();
        waitUntilSettled(look);
        auto *hiddenMark = findItem(findItem(look, QStringLiteral("slice-0-0")), QStringLiteral("mark"));
        auto *seenMark = findItem(findItem(look, QStringLiteral("slice-0-1")), QStringLiteral("mark"));
        QVERIFY(hiddenMark && seenMark);
        auto *hidden = findItem(hiddenMark, QStringLiteral("label"));
        auto *seen = findItem(seenMark, QStringLiteral("label"));
        QVERIFY(hidden && seen);
        hidden->setVisible(false);
        seen->setVisible(true);
        const auto size = [](QQuickItem *text) { return text->property("font").value<QFont>().pixelSize(); };
        const auto fit = [](QQuickItem *mark) { return mark->property("fit").toMap().value(QStringLiteral("size")).toInt(); };
        QCOMPARE(size(seen), fit(seenMark));
        const int held = size(hidden), before = fit(hiddenMark);
        QMetaObject::invokeMethod(pie, "zoomBy", Q_ARG(int, 4));
        waitUntilSettled(look);
        QVERIFY2(fit(hiddenMark) > before, "the labels' fit did not follow the zoom");
        QCOMPARE(size(seen), fit(seenMark));
        QCOMPARE(size(hidden), held);
        // Shown, it has its size at once.
        hidden->setVisible(true);
        QCOMPARE(size(hidden), fit(hiddenMark));
        QMetaObject::invokeMethod(pie, "dismiss");
    }

    // A rehearsal (pie engine #121): home-search draws its pie once, unseen,
    // at login. Nothing of it reaches a screen reader, nothing sounds, and
    // the real pie after it is as fresh as a first one: announced once,
    // sounding and blooming.
    void aRehearsalIsNotHeard_data()
    {
        QTest::addColumn<QString>("between");
        QTest::newRow("after its close") << QStringLiteral("closed");
        QTest::newRow("during its close") << QStringLiteral("closing");
        QTest::newRow("in its place, still open") << QStringLiteral("open");
    }
    void aRehearsalIsNotHeard()
    {
        QFETCH(QString, between);
        QScopedPointer<QObject> root(create(QStringLiteral("ember")));
        QVERIFY(root);
        auto *window = qobject_cast<QQuickWindow *>(root.data());
        QVERIFY(QTest::qWaitForWindowExposed(window));
        QObject *pie = root->property("controller").value<QObject *>();
        if (pie->metaObject()->indexOfProperty("rehearsal") < 0)
            QSKIP("the pinned pie engine has no rehearsal (tick-tock-pie-engine#121)");
        pie->setProperty("rememberZoom", false);
        auto *look = root->property("view").value<QQuickItem *>()->property("lookItem").value<QQuickItem *>();
        QVERIFY(look);
        const auto summon = [&] {
            QVariant ok;
            return QMetaObject::invokeMethod(root.data(), "summonHover", Q_RETURN_ARG(QVariant, ok), Q_ARG(QVariant, Center.x()), Q_ARG(QVariant, Center.y())) && ok.toBool();
        };
        // Every event a screen reader speaks on. Left out is bookkeeping, sent
        // as items are made and unmade whether ignored or not: created,
        // destroyed, reparented, moved, named and described.
        static QStringList events;
        events.clear();
        const bool wasActive = QAccessible::isActive();
        QAccessible::setActive(true);
        const auto previous = QAccessible::installUpdateHandler([](QAccessibleEvent *e) {
            static const QSet<int> bookkeeping{QAccessible::ObjectCreated, QAccessible::ObjectDestroyed, QAccessible::ParentChanged, QAccessible::LocationChanged,
                                               QAccessible::NameChanged, QAccessible::DescriptionChanged};
            if (!bookkeeping.contains(int(e->type())))
                events << QStringLiteral("%1 %2").arg(int(e->type()), 0, 16).arg(e->object() ? e->object()->objectName() : QString());
        });
        // The menu items that can be reached from the window.
        std::function<int(QAccessibleInterface *)> menuItems = [&](QAccessibleInterface *from) {
            int n = from->role() == QAccessible::MenuItem;
            for (int i = 0; i < from->childCount(); ++i) {
                if (QAccessibleInterface *child = from->child(i))
                    n += menuItems(child);
            }
            return n;
        };
        auto restore = qScopeGuard([&] {
            QAccessible::installUpdateHandler(previous);
            QAccessible::setActive(wasActive);
        });
        QSignalSpy announced(look, SIGNAL(announced(QString)));
        auto *sounds = look->findChild<QObject *>(QStringLiteral("feedback"));
        QVERIFY(sounds);
        QSignalSpy played(sounds, SIGNAL(played(QString, QUrl, qreal, bool)));
        const auto unmuted = [&] {
            QStringList out;
            for (const QList<QVariant> &p : std::as_const(played))
                out << p.at(0).toString();
            return out;
        };

        pie->setProperty("rehearsal", true);
        QVERIFY(summon());
        QVERIFY(sounds->property("muted").toBool());
        // Aimed, zoomed and bubbled, as far as an unseen pie could be.
        QMetaObject::invokeMethod(pie, "step", Q_ARG(int, 1));
        QTest::qWait(50);
        QMetaObject::invokeMethod(pie, "zoomBy", Q_ARG(int, -3));
        QTest::qWait(50);
        QVERIFY(look->property("zoomSettling").toBool());
        QVERIFY(pie->property("aimedIndex").toInt() >= 0);
        QCOMPARE(menuItems(QAccessible::queryAccessibleInterface(window)), 0);
        if (between != QLatin1String("open"))
            QMetaObject::invokeMethod(pie, "dismiss");
        if (between == QLatin1String("closed"))
            QTRY_VERIFY(look->property("shown").toList().isEmpty());
        pie->setProperty("rehearsal", false);
        QCOMPARE(announced.size(), 0);
        QCOMPARE(look->property("spokenAim").toString(), QString());
        QVERIFY2(events.isEmpty(), qPrintable(events.join(QStringLiteral("; "))));
        QTest::qWait(160); // FeedbackSounds::EventGapMs: one event's shortest gap

        played.clear();
        events.clear();
        QVERIFY(summon());
        QVERIFY(!sounds->property("muted").toBool());
        QVERIFY(look->property("hubProgress").toDouble() < 1); // it blooms
        QTRY_COMPARE(announced.size(), 1);
        QCOMPARE(announced.at(0).at(0).toString(), look->property("spokenAim").toString());
        QCOMPARE(unmuted().value(0), QStringLiteral("open"));
        waitUntilSettled(look);
        if (QTest::currentTestFailed())
            return;
        QCOMPARE(announced.size(), 1);
        // And assistive technology has it: the pie's slices can be read.
        QCOMPARE(menuItems(QAccessible::queryAccessibleInterface(window)), 8);
        QVERIFY(events.filter(QStringLiteral("slice-0-0")).size() > 0);
        // Nothing of the rehearsal is left in what is drawn.
        QCOMPARE(look->property("zoom").toDouble(), pie->property("zoom").toDouble());
        QCOMPARE(pie->property("aimedIndex").toInt(), -1);
        for (int i = 0; auto *slice = findItem(look, QStringLiteral("slice-0-%1").arg(i)); ++i) {
            QVERIFY(!slice->property("s").toMap().value(QStringLiteral("aimed")).toBool());
            QVERIFY(!findItem(slice, QStringLiteral("preview"))->isVisible());
        }
        QMetaObject::invokeMethod(pie, "dismiss");
    }

    // Not a check: how long the one rebuild after a zoom holds the GUI
    // thread (TICKTOCK_THEMES_TIMING=1), in a full pie of eight. Compare runs
    // only with the CPU's clock held up (idle-priority loops on the test's
    // cores): on an idle laptop's clock the same work reads up to 3 times longer.
    void settleTimings()
    {
        if (qEnvironmentVariableIsEmpty("TICKTOCK_THEMES_TIMING"))
            QSKIP("set TICKTOCK_THEMES_TIMING=1 to print the rebuild's time");
        QIcon::setThemeName(QStringLiteral("breeze"));
        QScopedPointer<QObject> root(create(QStringLiteral("ember")));
        QVERIFY(root);
        auto *window = qobject_cast<QQuickWindow *>(root.data());
        QVERIFY(QTest::qWaitForWindowExposed(window));
        QObject *pie = root->property("controller").value<QObject *>();
        pie->setProperty("rememberZoom", false);
        QVariant ok;
        QVERIFY(QMetaObject::invokeMethod(root.data(), "summonHover", Q_RETURN_ARG(QVariant, ok), Q_ARG(QVariant, Center.x()), Q_ARG(QVariant, Center.y())));
        auto *look = root->property("view").value<QQuickItem *>()->property("lookItem").value<QQuickItem *>();
        waitUntilSettled(look);
        if (QTest::currentTestFailed())
            return;
        QList<double> took;
        for (int i = 0; i < 24; ++i) {
            QMetaObject::invokeMethod(pie, "zoomBy", Q_ARG(int, (i / 4) % 2 ? -1 : 1));
            QVERIFY(look->property("zoomSettling").toBool());
            QElapsedTimer clock;
            clock.start();
            QMetaObject::invokeMethod(look, "settleZoom", Q_ARG(QVariant, pie->property("levels")));
            took << clock.nsecsElapsed() / 1e6;
            QTest::qWait(60);
        }
        std::sort(took.begin(), took.end());
        qInfo("TIMING settle rebuild: GUI-thread median %.1f ms, min %.1f, max %.1f (24 notches, %d slices, zoom to %.2f)", took.at(12), took.first(), took.last(),
              int(pie->property("levels").toList().value(0).toMap().value(QStringLiteral("slices")).toList().size()), pie->property("zoom").toDouble());
        QMetaObject::invokeMethod(pie, "dismiss");
    }

    // TICKTOCK_THEMES_TIMING=1: what one notch of zoom costs on a reel of 240
    // items, as the Apps reel has. For a real window (a nested KWin); reads
    // the same of any ThemedLook, for before and after.
    void reelZoomTimings()
    {
        if (qEnvironmentVariableIsEmpty("TICKTOCK_THEMES_TIMING"))
            QSKIP("set TICKTOCK_THEMES_TIMING=1 to print a reel notch's time");
        QScopedPointer<QObject> root(create(QStringLiteral("ember")));
        QVERIFY(root);
        QStringList items;
        for (int i = 0; i < 240; ++i)
            items << QStringLiteral(R"({"id":"s%1","label":"App number %1","icon":"tt-apps","description":"An app","action":{"type":"t","args":{"a":"%1"}}})").arg(i);
        root->setProperty("menuJson", QStringLiteral(R"({"format":"org.ticktock.menu","version":2,"menu":{"id":"m","label":"M","items":[%1]}})").arg(items.join(QLatin1Char(','))));
        auto *window = qobject_cast<QQuickWindow *>(root.data());
        QVERIFY(QTest::qWaitForWindowExposed(window));
        QObject *pie = root->property("controller").value<QObject *>();
        pie->setProperty("controlsAvailable", true);
        pie->setProperty("rememberZoom", false);
        QVariant ok;
        QVERIFY(QMetaObject::invokeMethod(root.data(), "summonContext", Q_RETURN_ARG(QVariant, ok), Q_ARG(QVariant, 640), Q_ARG(QVariant, 400)));
        QVERIFY2(ok.toBool(), qPrintable(pie->property("lastError").toString()));
        auto *look = root->property("view").value<QQuickItem *>()->property("lookItem").value<QQuickItem *>();
        auto *ring = findItem(look, QStringLiteral("reelRing"));
        QVERIFY(ring);
        QTRY_VERIFY(ring->isVisible());
        QTest::qWait(600);
        QElapsedTimer clock;
        clock.start();
        std::atomic<qint64> syncAt{0}, renderAt{0};
        std::mutex lock;
        QList<double> syncs, renders;
        connect(window, &QQuickWindow::beforeSynchronizing, window, [&] { syncAt = clock.nsecsElapsed(); }, Qt::DirectConnection);
        connect(window, &QQuickWindow::beforeRendering, window, [&] {
            renderAt = clock.nsecsElapsed();
            const std::lock_guard<std::mutex> guard(lock);
            syncs << (renderAt - syncAt) / 1e6;
        }, Qt::DirectConnection);
        connect(window, &QQuickWindow::afterRendering, window, [&] {
            const std::lock_guard<std::mutex> guard(lock);
            renders << (clock.nsecsElapsed() - renderAt) / 1e6;
        }, Qt::DirectConnection);
        double longest = 0;
        qint64 last = 0;
        QTimer probe;
        probe.setInterval(0);
        connect(&probe, &QTimer::timeout, &probe, [&] {
            const qint64 now = clock.nsecsElapsed();
            longest = std::max(longest, (now - last) / 1e6);
            last = now;
        });
        const auto spin = [](int ms) {
            QEventLoop loop;
            QTimer::singleShot(ms, &loop, &QEventLoop::quit);
            loop.exec();
        };
        const auto median = [](QList<double> v) {
            std::sort(v.begin(), v.end());
            return v.isEmpty() ? 0.0 : v.at(v.size() / 2);
        };
        const auto worst = [](const QList<double> &v) {
            return v.isEmpty() ? 0.0 : *std::max_element(v.begin(), v.end());
        };
        QList<double> calls, busy;
        probe.start();
        for (int i = 0; i < 48; ++i) {
            last = clock.nsecsElapsed();
            longest = 0;
            const qint64 t0 = last;
            QMetaObject::invokeMethod(pie, "zoomBy", Q_ARG(int, (i / 6) % 2 ? -1 : 1));
            calls << (clock.nsecsElapsed() - t0) / 1e6;
            spin(40);
            busy << longest;
        }
        // The same zoom as the control eases it, a step a frame, with the
        // engine's own signal for a control: only the ring's scale is set.
        if (look->property("controlRingZoom").isValid()) {
            QList<double> steps;
            const double zoom = pie->property("zoom").toDouble();
            for (int i = 0; i < 60; ++i) {
                const qint64 t0 = clock.nsecsElapsed();
                look->setProperty("controlRingZoom", zoom * (1 + 0.1 * std::sin(i / 6.0)));
                steps << (clock.nsecsElapsed() - t0) / 1e6;
                spin(16);
            }
            look->setProperty("controlRingZoom", 0);
            qInfo("TIMING ring scale alone: setting it median %.3f max %.3f ms", median(steps), worst(steps));
        }
        probe.stop();
        // Of that, the engine's own share: the zoom, and making the levels.
        QList<double> zooms, builds;
        {
            const QSignalBlocker quiet(pie);
            for (int i = 0; i < 24; ++i) {
                qint64 t0 = clock.nsecsElapsed();
                QMetaObject::invokeMethod(pie, "zoomBy", Q_ARG(int, (i / 6) % 2 ? -1 : 1));
                zooms << (clock.nsecsElapsed() - t0) / 1e6;
                t0 = clock.nsecsElapsed();
                pie->property("levels");
                builds << (clock.nsecsElapsed() - t0) / 1e6;
            }
        }
        qInfo("TIMING engine alone: zoomBy median %.2f ms, making levels median %.2f ms", median(zooms), median(builds));
        const std::lock_guard<std::mutex> guard(lock);
        qInfo("TIMING reel notch (240 items, %d notches 40 ms apart): handling it median %.2f max %.2f ms; GUI thread busy at a stretch median %.2f max %.2f ms; sync median %.2f max %.2f ms; "
              "render median %.2f max %.2f ms; %d frames",
              int(calls.size()), median(calls), worst(calls), median(busy), worst(busy), median(syncs), worst(syncs), median(renders), worst(renders), int(renders.size()));
        QMetaObject::invokeMethod(pie, "dismiss");
    }

    void snapshots()
    {
        const QByteArray dir = qgetenv("TICKTOCK_THEMES_SNAPSHOT_DIR");
        if (dir.isEmpty())
            QSKIP("set TICKTOCK_THEMES_SNAPSHOT_DIR to save frames");
        QDir().mkpath(QString::fromLocal8Bit(dir));
        // Icons as Plasma shows them (offscreen has no platform icon theme).
        if (QIcon::themeName().isEmpty() || QIcon::themeName() == QLatin1String("hicolor"))
            QIcon::setThemeName(QStringLiteral("breeze"));
        for (const QString &name : {QStringLiteral("ember"), QStringLiteral("petal")}) {
            QScopedPointer<QObject> root(create(name));
            QVERIFY(root);
            auto *window = qobject_cast<QQuickWindow *>(root.data());
            QVERIFY(QTest::qWaitForWindowExposed(window));
            qInfo("scene graph: %s, graphics API %d", qPrintable(QQuickWindow::sceneGraphBackend()), int(window->rendererInterface()->graphicsApi()));
            QObject *pie = root->property("controller").value<QObject *>();
            auto *view = root->property("view").value<QQuickItem *>();
            // Slow motion for the opening frames (10, 35 and 100 percent, as on artbook p. 28).
            view->setProperty("motionScale", 10);
            const int open = name == QLatin1String("ember") ? 2800 : 4400;
            QVariant ok;
            QMetaObject::invokeMethod(root.data(), "summonHover", Q_RETURN_ARG(QVariant, ok), Q_ARG(QVariant, Center.x()), Q_ARG(QVariant, Center.y()));
            QTest::qWait(open / 10);
            window->grabWindow().save(QStringLiteral("%1/%2-open-10.png").arg(QString::fromLocal8Bit(dir), name));
            QTest::qWait(open * 25 / 100);
            window->grabWindow().save(QStringLiteral("%1/%2-open-35.png").arg(QString::fromLocal8Bit(dir), name));
            QTest::qWait(open * 70 / 100);
            view->setProperty("motionScale", 1);
            QTest::mouseMove(window, toward(Center, 90 + 22.5 * 0.4, 130)); // Table... aimed at 3 o'clock's neighbor
            QTest::mouseMove(window, toward(Center, 135, 130));
            QTest::qWait(400);
            window->grabWindow().save(QStringLiteral("%1/%2-aimed.png").arg(QString::fromLocal8Bit(dir), name));
            // A node chain: into Settings, aimed at Sound.
            QMetaObject::invokeMethod(pie, "dismiss");
            QTest::qWait(500);
            QTest::mousePress(window, Qt::LeftButton, {}, QPoint(520, 300));
            QTest::mouseMove(window, toward(QPoint(520, 300), 225, 120));
            QTest::mouseMove(window, toward(QPoint(520, 300), 225, 260));
            QTest::qWait(600);
            const QPoint sub = toward(QPoint(520, 300), 225, 210);
            QTest::mouseMove(window, toward(sub, 90, 110));
            QTest::qWait(400);
            window->grabWindow().save(QStringLiteral("%1/%2-chain.png").arg(QString::fromLocal8Bit(dir), name));
            QTest::mouseRelease(window, Qt::LeftButton, {}, toward(sub, 90, 110));
            QTest::qWait(400);
            // A hubless fan from The Timepiece, aimed: the plate past the rim.
            QMetaObject::invokeMethod(root.data(), "summonHubless", Q_RETURN_ARG(QVariant, ok), Q_ARG(QVariant, 0), Q_ARG(QVariant, 400));
            QTest::qWait(500);
            QTest::mouseMove(window, QPoint(120, 330));
            QTest::qWait(400);
            window->grabWindow().save(QStringLiteral("%1/%2-hubless.png").arg(QString::fromLocal8Bit(dir), name));
            QMetaObject::invokeMethod(pie, "dismiss");
            QTest::qWait(500);
        }
    }

private:
    // Ember is shipped (compiled into the module); Petal is not (release 1
    // ships Ember only) and is loaded from its folder in the source tree.
    static QString themeSource(const QString &themeName)
    {
        return themeName == QLatin1String("petal") ? QStringLiteral(PETAL_DIR) : themeName;
    }

    QObject *create(const QString &themeName)
    {
        QQmlComponent component(&m_engine);
        component.setData(Scene, QUrl(QStringLiteral("file:///second_theme_test.qml")));
        QObject *root = component.createWithInitialProperties({{QStringLiteral("themeName"), themeSource(themeName)}});
        if (!root) {
            qWarning("%s", qPrintable(component.errorString()));
            return nullptr;
        }
        root->setProperty("menuJson", m_menu);
        return root;
    }

    // Waits until the look's openings have run out: every shown level fully
    // grown, the hub bloomed, no zoom or close running.
    static void waitUntilSettled(QQuickItem *look)
    {
        QTRY_VERIFY_WITH_TIMEOUT(look->property("hubProgress").toDouble() >= 1 && look->property("zoomScale").toDouble() == 1
                                     && !look->property("zoomSettling").toBool() && !look->property("closing").toBool(),
                                 5000);
        for (int i = 0; i < look->property("shown").toList().size(); ++i) {
            QQuickItem *level = findItem(look, QStringLiteral("level-%1").arg(i));
            QVERIFY(level);
            QTRY_COMPARE_WITH_TIMEOUT(level->property("progress").toDouble(), 1.0, 5000);
        }
    }
    /// The pie has bloomed: waits on state (the look exists, its hub and
    /// levels are fully grown, no zoom or close running), never on time, so a
    /// loaded machine only makes it slower.
    static void settleView(QQuickItem *view)
    {
        QVERIFY(view);
        QTRY_VERIFY_WITH_TIMEOUT(view->property("lookItem").value<QQuickItem *>() != nullptr, 10000);
        waitUntilSettled(view->property("lookItem").value<QQuickItem *>());
    }

    Run runStrokes(const QString &themeName)
    {
        Run run;
        QScopedPointer<QObject> root(create(themeName));
        if (!root) {
            QTest::qFail("the scene did not load", __FILE__, __LINE__);
            return run;
        }
        auto *window = qobject_cast<QQuickWindow *>(root.data());
        if (!QTest::qWaitForWindowExposed(window)) {
            QTest::qFail("no window", __FILE__, __LINE__);
            return run;
        }
        QObject *theme = root->property("theme").value<QObject *>();
        if (theme->property("status").toInt() != 1) { // Theme.Ready
            QTest::qFail(qPrintable(QStringLiteral("theme %1: %2").arg(themeName, theme->property("errorString").toString())), __FILE__, __LINE__);
            return run;
        }
        QObject *pie = root->property("controller").value<QObject *>();
        const int nodeChain = 0, childRing = 1;

        auto *look = root->property("view").value<QQuickItem *>()->property("lookItem").value<QQuickItem *>();
        auto record = [&](const QString &name) {
            const QStringList chosen = root->property("activations").toStringList();
            const bool open = pie->property("open").toBool();
            QString where = QStringLiteral("closed");
            if (open)
                where = QStringLiteral("open %1 levels, hub %2").arg(pie->property("levels").toList().size()).arg(pie->property("hubLabel").toString());
            run.choices << QStringLiteral("%1: %2 | %3").arg(name, chosen.isEmpty() ? QStringLiteral("-") : chosen.join(QLatin1Char(',')), where);
            if (open)
                QMetaObject::invokeMethod(pie, "dismiss");
            root->setProperty("activations", QVariantList());
            // The next stroke starts on a closed, idle look: wait for the
            // close to run out (state, not time: the lab is often loaded).
            if (!QTest::qWaitFor([&] { return !look->property("closing").toBool() && look->property("shown").toList().isEmpty(); }, 5000))
                qWarning("the look did not finish closing");
        };
        // The newest level's hub, where a submenu opened as a new pie.
        auto newestHub = [&] {
            const QVariantMap level = pie->property("levels").toList().constLast().toMap();
            return QPoint(qRound(level.value(QStringLiteral("x")).toDouble()), qRound(level.value(QStringLiteral("y")).toDouble()));
        };
        // The middle of a slice of the newest level, found by its label (a
        // child ring opens around the same hub, so its slices are found by
        // where the engine drew them).
        auto onSlice = [&](const QString &label) {
            const QVariantMap level = pie->property("levels").toList().constLast().toMap();
            const QPoint hub(qRound(level.value(QStringLiteral("x")).toDouble()), qRound(level.value(QStringLiteral("y")).toDouble()));
            const double band = (level.value(QStringLiteral("innerRadius")).toDouble() + level.value(QStringLiteral("radius")).toDouble()) / 2;
            for (const QVariant &v : level.value(QStringLiteral("slices")).toList()) {
                const QVariantMap slice = v.toMap();
                if (slice.value(QStringLiteral("label")).toString() == label)
                    return toward(hub, slice.value(QStringLiteral("center")).toDouble(), band);
            }
            qWarning("no slice %s in the newest level", qPrintable(label));
            return hub;
        };
        // A held stroke: press (on the desktop it summons; in an open pie it
        // is the held activate), travel, release.
        auto stroke = [&](const QList<QPoint> &points, int stepMs) {
            QTest::mousePress(window, Qt::LeftButton, {}, points.first());
            for (qsizetype i = 1; i < points.size(); ++i) {
                if (stepMs > 0)
                    QTest::qWait(stepMs);
                QTest::mouseMove(window, points.at(i));
            }
            QTest::mouseRelease(window, Qt::LeftButton, {}, points.last());
        };
        auto flick = [&](QPoint from, double angle, double distance, int stepMs, int holdMs) {
            QList<QPoint> pts{from};
            for (int k = 1; k <= 4; ++k)
                pts << toward(from, angle, distance * k / 4);
            QTest::mousePress(window, Qt::LeftButton, {}, from);
            if (holdMs > 0)
                QTest::qWait(holdMs);
            for (qsizetype i = 1; i < pts.size(); ++i) {
                if (stepMs > 0)
                    QTest::qWait(stepMs);
                QTest::mouseMove(window, pts.at(i));
            }
            QTest::mouseRelease(window, Qt::LeftButton, {}, pts.last());
        };

        for (const int mode : {nodeChain, childRing}) {
            root->setProperty("mode", mode);
            const QString m = mode == nodeChain ? QStringLiteral("chain") : QStringLiteral("ring");
            // Every direction, fast (during the opening) and slow (after it).
            for (int i = 0; i < 8; ++i) {
                flick(Center, i * 45.0, 120, 0, 0);
                record(QStringLiteral("%1 flick %2 fast").arg(m).arg(i));
                flick(Center, i * 45.0, 120, 30, 500);
                record(QStringLiteral("%1 flick %2 slow").arg(m).arg(i));
            }
            // Off-center within a sector, near its edges, and far out to the screen edge (rule 1.12).
            for (const double a : {45.0 - 21.0, 45.0 + 21.0, 180.0 + 20.0, 315.0 - 20.0}) {
                flick(Center, a, 330, 0, 0);
                record(QStringLiteral("%1 flick %2 far").arg(m).arg(a));
            }
            // Into a submenu and on. Movement alone never opens a submenu
            // (the pie navigation rule, tick-tock-pie-engine docs/decisions.md,
            // 2026-12-01): the held stroke's release on Apps opens it, a new
            // pie where it happened in a node chain, a child ring in place;
            // then a press, a move and a release choose in the new level.
            {
                const QPoint sub = toward(Center, 0, 210);
                const QPoint onApps = toward(Center, 0, 230);
                stroke({Center, toward(Center, 0, 100), onApps}, 20);
                if (!QTest::qWaitFor([&] { return pie->property("levels").toList().size() == 2; }, 5000)) // Apps opened
                    qWarning("Apps opened: not reached");
                if (mode == nodeChain) {
                    // Toward Files wherever the engine lays the new pie out
                    // (its orientation is the engine's: pie engine main turned
                    // it, and a fixed 120 degrees then chose Recent).
                    const QPoint h = newestHub();
                    const QPoint files = onSlice(QStringLiteral("Files"));
                    const double a = std::fmod(qRadiansToDegrees(std::atan2(files.x() - h.x(), -(files.y() - h.y()))) + 360, 360);
                    stroke({h, toward(h, a, 60), toward(h, a, 120)}, 20);
                } else {
                    stroke({onApps, toward(sub, 120, 60), onSlice(QStringLiteral("Files"))}, 20);
                }
                record(QStringLiteral("%1 stroke up, then Files").arg(m));
            }
            // Settings, then Sound, then Output: three levels, one release each.
            {
                const QPoint s1 = toward(Center, 225, 210);
                const QPoint onSettings = toward(Center, 225, 240);
                stroke({Center, toward(Center, 225, 120), onSettings}, 20);
                if (!QTest::qWaitFor([&] { return pie->property("levels").toList().size() == 2; }, 5000)) // Settings opened
                    qWarning("Settings opened: not reached");
                if (mode == nodeChain) {
                    const QPoint h1 = newestHub();
                    stroke({h1, toward(h1, 90, 120), toward(h1, 90, 240)}, 20);
                    if (!QTest::qWaitFor([&] { return pie->property("levels").toList().size() == 3; }, 5000)) // Sound opened
                        qWarning("Sound opened: not reached");
                    const QPoint h2 = newestHub();
                    stroke({h2, toward(h2, 0, 120)}, 20);
                } else {
                    const QPoint onSound = onSlice(QStringLiteral("Sound"));
                    stroke({onSettings, toward(s1, 90, 120), onSound}, 20);
                    if (!QTest::qWaitFor([&] { return pie->property("levels").toList().size() == 3; }, 5000)) // Sound opened
                        qWarning("Sound opened: not reached");
                    stroke({onSound, onSlice(QStringLiteral("Output"))}, 20);
                }
                record(QStringLiteral("%1 stroke 225, then 90, then 0").arg(m));
            }
            // Opened from the keyboard (not held): hover, then click.
            for (int i = 0; i < 8; i += 2) {
                QVariant ok;
                QMetaObject::invokeMethod(root.data(), "summonHover", Q_RETURN_ARG(QVariant, ok), Q_ARG(QVariant, Center.x()), Q_ARG(QVariant, Center.y()));
                QTest::mouseMove(window, toward(Center, i * 45.0 + 10, 60));
                QTest::mouseMove(window, toward(Center, i * 45.0 + 10, 110));
                QTest::mouseClick(window, Qt::LeftButton, {}, toward(Center, i * 45.0 + 10, 110));
                record(QStringLiteral("%1 hover click %2").arg(m).arg(i));
            }
            // Keys: step three clockwise and choose.
            {
                QVariant ok;
                QMetaObject::invokeMethod(root.data(), "summonHover", Q_RETURN_ARG(QVariant, ok), Q_ARG(QVariant, Center.x()), Q_ARG(QVariant, Center.y()));
                for (int k = 0; k < 3; ++k)
                    QMetaObject::invokeMethod(pie, "step", Q_ARG(int, 1));
                QMetaObject::invokeMethod(pie, "select");
                record(QStringLiteral("%1 keys step 3 select").arg(m));
            }
            // Into a submenu, back with the right button, then a click.
            {
                const QPoint sub = toward(Center, 225, 210);
                QTest::mousePress(window, Qt::LeftButton, {}, Center);
                QTest::mouseMove(window, toward(Center, 225, 120));
                QTest::mouseMove(window, toward(Center, 225, 240));
                QTest::mouseMove(window, toward(sub, 90, 100));
                QTest::mouseRelease(window, Qt::LeftButton, {}, toward(sub, 90, 100));
                QTest::mouseClick(window, Qt::RightButton, {}, toward(sub, 90, 100));
                QTest::mouseMove(window, toward(Center, 45, 110));
                QTest::mouseClick(window, Qt::LeftButton, {}, toward(Center, 45, 110));
                record(QStringLiteral("%1 into a submenu, right-click, click 45").arg(m));
            }
            // Zoomed in: the same directions choose the same slices (rule 1.15).
            for (const int notches : {-3, 3}) {
                QTest::mousePress(window, Qt::LeftButton, {}, Center);
                QMetaObject::invokeMethod(pie, "zoomBy", Q_ARG(int, notches));
                QTest::mouseMove(window, toward(Center, 135, 60 * (notches > 0 ? 2.5 : 1.2)));
                QTest::mouseMove(window, toward(Center, 135, 100 * (notches > 0 ? 2.5 : 1.2)));
                QTest::mouseRelease(window, Qt::LeftButton, {}, toward(Center, 135, 100 * (notches > 0 ? 2.5 : 1.2)));
                record(QStringLiteral("%1 zoom %2 flick 3").arg(m).arg(notches));
            }
            // At the screen's left edge: an edge fan (rule 1.6).
            for (const double a : {0.0, 60.0, 90.0, 150.0, 180.0}) {
                flick(QPoint(20, 400), a, 140, 0, 0);
                record(QStringLiteral("%1 edge fan %2").arg(m).arg(a));
            }
            // Cancel: out and back to the hub, then let go.
            stroke({Center, toward(Center, 90, 110), toward(Center, 90, 10)}, 20);
            record(QStringLiteral("%1 cancel in the hub").arg(m));
        }

        for (const QString &p : root->property("played").toStringList()) {
            run.soundEvents << p.section(QLatin1Char(' '), 0, 0);
            run.soundFiles << p.section(QLatin1Char(' '), 1);
        }
        return run;
    }

    /// A fresh config home for every run, set before anything opens a
    /// config file: the engine remembers each pie's zoom in ticktockrc
    /// ([Pie][Zoom]), and a zoom left by one run must not change the next.
    QTemporaryDir m_config;
    QQmlEngine m_engine;
    QString m_menu;

private Q_SLOTS:
    // The themes module's QML prints no warning in any test.
    void cleanup()
    {
        const QStringList warnings = std::exchange(moduleWarnings, {});
        QVERIFY2(warnings.isEmpty(), qPrintable(warnings.join(QLatin1Char('\n'))));
    }
};

QTEST_MAIN(SecondThemeTest)
#include "second_theme_test.moc"
