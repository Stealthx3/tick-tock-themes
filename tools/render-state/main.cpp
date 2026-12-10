// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// Renders one state of a pie to a PNG, offscreen, with the Ember look, for
// comparing with the artbook's plates (docs/artbook-walk.md).
//
//   render-state menu.json out.png [options]      (--help lists them)
//
// For the home pie give home-search's descriptor (src/host/homeapp/home.json),
// not a copy of its order (rule 1.5).

#include <QCommandLineParser>
#include <QFile>
#include <cstdio>
#include <QGuiApplication>
#include <QIcon>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QQmlEngine>
#include <QQmlContext>
#include <QQuickItem>
#include <QQuickView>
#include <QTemporaryDir>
#include <QTimer>
#include <QVariantMap>
#include <QtMath>

namespace
{
const char Scene[] = R"(
import QtQuick
import org.ticktock.pieengine
import org.ticktock.themes

Item {
    id: root
    width: opts.width; height: opts.height
    readonly property alias pie: pie
    Rectangle {
        anchors.fill: parent
        // The plates' backdrop.
        gradient: Gradient { GradientStop { position: 0; color: "#16303a" } GradientStop { position: 1; color: "#2b2230" } }
    }
    // Opens home, as the shell's hosts do, so the hub offers it (pie engine
    // #80: with nothing on homeRequested it does not).
    PieController { id: pie; screen: Qt.rect(0, 0, root.width, root.height); rememberZoom: false; onHomeRequested: (x, y) => {} }
    PieView {
        anchors.fill: parent
        controller: pie
        motionScale: opts.motion
        look: Component { ThemedLook { theme: ActiveTheme.theme; soundMuted: true } }
    }
    // The host widget at the apex (the clock), drawn over the pie.
    Rectangle {
        z: 1
        visible: opts.anchor > 0
        width: 2 * opts.anchor; height: width; radius: opts.anchor
        x: opts.x - radius; y: opts.y - radius
        color: "#e9edf3"
        Text { anchors.centerIn: parent; text: "10:09"; font.pixelSize: opts.anchor * 0.55; color: "#0e1116" }
    }
    function summon() {
        if (opts.form === "full")
            return pie.summonJson(opts.menu, opts.x, opts.y, opts.rings ? PieController.ChildRing : PieController.NodeChain, opts.home, false);
        if (opts.form === "list") // the classic list (rule 2.41), beside the point
            return pie.summonJson(opts.menu, opts.x, opts.y, PieController.NodeChain, opts.home, false, "", "list");
        return pie.summonFanJson(opts.menu, opts.x, opts.y, opts.form === "corner" ? PieController.CornerFan : PieController.EdgeFan,
                                 opts.spanStart, opts.hubless, -1, opts.rings ? PieController.ChildRing : PieController.NodeChain, opts.home, false, "",
                                 opts.anchor > 0 ? opts.anchor : -1);
    }
    /// The middle of slice `index` of the newest level; null when there is none.
    function slicePoint(index) {
        const lv = pie.levels[pie.levels.length - 1];
        const s = lv.slices[index];
        if (!s)
            return null;
        const r = (lv.innerRadius + lv.radius) / 2, a = s.center * Math.PI / 180;
        return Qt.point(lv.x + r * Math.sin(a), lv.y - r * Math.cos(a));
    }
    function open(index) {
        const p = slicePoint(index);
        if (!p) return false;
        pie.pointerMoved(p.x, p.y); pie.pointerPressed(p.x, p.y); pie.pointerReleased(p.x, p.y);
        return true;
    }
    function aim(index) {
        const p = slicePoint(index);
        if (!p) return false;
        pie.pointerMoved(p.x, p.y);
        return true;
    }
    function aimHub() {
        const lv = pie.levels[pie.levels.length - 1];
        pie.pointerMoved(lv.x + 2, lv.y + 2);
    }
    function zoom(notches) { pie.zoomBy(notches) }
    function error() { return pie.lastError }
}
)";
} // namespace

/// A pie owner's descriptor (docs/pie-layouts.md) as the menu of its default
/// layout for `form`, so a render uses the owner's order, never a copy of it.
/// Any other document is returned as it is.
static QByteArray menuOf(const QByteArray &document, const QString &form)
{
    const QJsonObject d = QJsonDocument::fromJson(document).object();
    if (d.value(QLatin1String("format")).toString() != QLatin1String("org.ticktock.pie-descriptor"))
        return document;
    QJsonArray layout = d.value(QLatin1String("layout")).toArray();
    if (form != QLatin1String("full") && d.contains(QLatin1String("layoutFan")))
        layout = d.value(QLatin1String("layoutFan")).toArray();
    if (form == QLatin1String("corner") && d.contains(QLatin1String("layoutCorner")))
        layout = d.value(QLatin1String("layoutCorner")).toArray();
    QJsonArray items;
    for (const QJsonValue &entry : layout) {
        QJsonObject item{{QStringLiteral("gap"), true}};
        for (const QJsonValue &v : d.value(QLatin1String("items")).toArray()) {
            const QJsonObject o = v.toObject();
            if (entry.toString() != QLatin1String("item:") + o.value(QLatin1String("id")).toString())
                continue;
            item = o;
            item.remove(QStringLiteral("fixed"));
            item.insert(QStringLiteral("action"), QJsonObject{{QStringLiteral("type"), QStringLiteral("t")}, {QStringLiteral("args"), QJsonObject()}});
        }
        items << item;
    }
    return QJsonDocument(QJsonObject{{QStringLiteral("format"), QStringLiteral("org.ticktock.menu")},
                                     {QStringLiteral("version"), 2},
                                     {QStringLiteral("menu"),
                                      QJsonObject{{QStringLiteral("id"), d.value(QLatin1String("id"))},
                                                  {QStringLiteral("label"), d.value(QLatin1String("name"))},
                                                  {QStringLiteral("items"), items}}}})
        .toJson(QJsonDocument::Compact);
}

int main(int argc, char **argv)
{
    if (!qEnvironmentVariableIsSet("QT_QPA_PLATFORM"))
        qputenv("QT_QPA_PLATFORM", "offscreen");
    // Never the person's own settings (remembered zooms, theme).
    QTemporaryDir config;
    qputenv("XDG_CONFIG_HOME", config.path().toLocal8Bit());
    QByteArray dataDirs = SHARE_DIR;
    dataDirs += ':';
    dataDirs += qEnvironmentVariableIsSet("XDG_DATA_DIRS") ? qgetenv("XDG_DATA_DIRS") : QByteArray("/usr/local/share:/usr/share");
    qputenv("XDG_DATA_DIRS", dataDirs);
    QGuiApplication app(argc, argv);
    QIcon::setThemeSearchPaths(QIcon::themeSearchPaths() << QStringLiteral(SHARE_DIR "/icons") << QStringLiteral("/usr/share/icons"));
    QIcon::setThemeName(QStringLiteral("breeze-dark")); // TICKTOCK_THEME_SOURCE=plasma draws it
    QIcon::setFallbackThemeName(QStringLiteral("hicolor"));

    QCommandLineParser p;
    p.setApplicationDescription(QStringLiteral("Render a pie state to PNG with the Ember look."));
    p.addHelpOption();
    p.addPositionalArgument(QStringLiteral("menu"), QStringLiteral("Menu document, or a pie descriptor such as home-search's home.json"));
    p.addPositionalArgument(QStringLiteral("png"), QStringLiteral("Output file"));
    const auto opt = [&p](const char *name, const char *help, const char *value, const char *def) {
        p.addOption({QString::fromLatin1(name), QString::fromLatin1(help), QString::fromLatin1(value), QString::fromLatin1(def)});
    };
    opt("form", "full, edge, corner or list", "form", "full");
    opt("span-start", "a fan's spanStart, degrees (default: from the edge or corner --at is on)", "deg", "");
    opt("size", "image size", "WxH", "600x600");
    opt("theme", "the Tick-Tock theme to draw: a shipped name, an installed id or a folder (default Ember)", "name", "");
    opt("at", "where the pie is summoned (default: the middle)", "X,Y", "");
    opt("open", "slices to open first, level by level, e.g. 0,2", "list", "");
    opt("aim", "slice of the newest level to aim", "index", "");
    opt("zoom", "zoom notches", "n", "0");
    opt("anchor", "radius of a widget at a fan's apex, drawn over it", "px", "0");
    p.addOption({QStringLiteral("rings"), QStringLiteral("submenus as child rings (default: node chain)")});
    p.addOption({QStringLiteral("hubless"), QStringLiteral("a hubless fan")});
    p.addOption({QStringLiteral("home"), QStringLiteral("the home pie (its hub offers no Home)")});
    p.addOption({QStringLiteral("aim-hub"), QStringLiteral("pointer on the hub")});
    p.process(app);
    const QStringList args = p.positionalArguments();
    if (args.size() != 2)
        p.showHelp(2);

    // The theme, as [Theme] Name in the private ticktockrc (render-state never
    // reads the person's own).
    if (p.isSet(QStringLiteral("theme"))) {
        QFile rc(config.filePath(QStringLiteral("ticktockrc")));
        if (!rc.open(QIODevice::WriteOnly) || rc.write("[Theme]\nName=" + p.value(QStringLiteral("theme")).toUtf8() + "\n") < 0) {
            qCritical("cannot write the theme setting");
            return 1;
        }
    }

    QFile menu(args.at(0));
    if (!menu.open(QIODevice::ReadOnly)) {
        qCritical("cannot read %s", qPrintable(args.at(0)));
        return 1;
    }
    const QStringList size = p.value(QStringLiteral("size")).split(QLatin1Char('x'));
    const int w = size.value(0).toInt(), h = size.value(1).toInt();
    const QStringList at = p.value(QStringLiteral("at")).split(QLatin1Char(','), Qt::SkipEmptyParts);

    // A fan opens away from the edge or corner it sits on, as the shell opens
    // it (audit TH-30: the default 270 put half an edge fan off screen).
    // Degrees clockwise from 12 o'clock, where the half or quarter starts.
    double spanStart = 270;
    if (p.isSet(QStringLiteral("span-start"))) {
        spanStart = p.value(QStringLiteral("span-start")).toDouble();
    } else if (at.size() == 2) {
        const int x = at.at(0).toInt(), y = at.at(1).toInt();
        const bool left = x <= 1, right = x >= w - 1, top = y <= 1, bottom = y >= h - 1;
        if (p.value(QStringLiteral("form")) == QLatin1String("corner"))
            spanStart = top ? (left ? 90 : 180) : (left ? 0 : 270);
        else
            spanStart = left ? 0 : right ? 180 : top ? 90 : bottom ? 270 : 270;
    }
    if (p.value(QStringLiteral("form")) == QLatin1String("edge") || p.value(QStringLiteral("form")) == QLatin1String("corner"))
        std::fprintf(stderr, "render-state: span start %g\n", spanStart); // not qInfo: logging rules may hide it

    QQuickView view;
    view.engine()->addImportPath(QStringLiteral(QML_IMPORT_DIR));
    view.rootContext()->setContextProperty(QStringLiteral("opts"),
                                           QVariantMap{{QStringLiteral("menu"), QString::fromUtf8(menuOf(menu.readAll(), p.value(QStringLiteral("form"))))},
                                                       {QStringLiteral("width"), w},
                                                       {QStringLiteral("height"), h},
                                                       {QStringLiteral("x"), at.size() == 2 ? at.at(0).toInt() : w / 2},
                                                       {QStringLiteral("y"), at.size() == 2 ? at.at(1).toInt() : h / 2},
                                                       {QStringLiteral("form"), p.value(QStringLiteral("form"))},
                                                       {QStringLiteral("spanStart"), spanStart},
                                                       {QStringLiteral("rings"), p.isSet(QStringLiteral("rings"))},
                                                       {QStringLiteral("anchor"), p.value(QStringLiteral("anchor")).toDouble()},
                                                       {QStringLiteral("hubless"), p.isSet(QStringLiteral("hubless"))},
                                                       {QStringLiteral("home"), p.isSet(QStringLiteral("home"))},
                                                       {QStringLiteral("motion"), 0}});
    QTemporaryDir qml;
    QFile scene(qml.filePath(QStringLiteral("scene.qml")));
    if (!scene.open(QIODevice::WriteOnly) || scene.write(Scene) < 0)
        return 1;
    scene.close();
    view.setSource(QUrl::fromLocalFile(scene.fileName()));
    QObject *root = view.rootObject();
    if (!root)
        return 1;
    view.show();

    QVariant ok;
    QMetaObject::invokeMethod(root, "summon", Q_RETURN_ARG(QVariant, ok));
    if (!ok.toBool()) {
        QVariant why;
        QMetaObject::invokeMethod(root, "error", Q_RETURN_ARG(QVariant, why));
        qCritical("the pie did not open: %s", qPrintable(why.toString()));
        return 1;
    }
    const auto pump = [] {
        QEventLoop loop;
        QTimer::singleShot(250, &loop, &QEventLoop::quit);
        loop.exec();
    };
    pump();
    if (const int z = p.value(QStringLiteral("zoom")).toInt())
        QMetaObject::invokeMethod(root, "zoom", Q_ARG(QVariant, z));
    for (const QString &i : p.value(QStringLiteral("open")).split(QLatin1Char(','), Qt::SkipEmptyParts)) {
        QMetaObject::invokeMethod(root, "open", Q_RETURN_ARG(QVariant, ok), Q_ARG(QVariant, i.toInt()));
        pump();
    }
    if (p.isSet(QStringLiteral("aim")))
        QMetaObject::invokeMethod(root, "aim", Q_RETURN_ARG(QVariant, ok), Q_ARG(QVariant, p.value(QStringLiteral("aim")).toInt()));
    if (p.isSet(QStringLiteral("aim-hub")))
        QMetaObject::invokeMethod(root, "aimHub");
    pump();
    pump();
    if (!view.grabWindow().save(args.at(1))) {
        qCritical("cannot write %s", qPrintable(args.at(1)));
        return 1;
    }
    return 0;
}
