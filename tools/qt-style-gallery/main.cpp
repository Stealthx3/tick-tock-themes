// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// Every control TickTockEmber draws, and some it leaves to Breeze, with
// made-up labels. With --shot <folder> it saves pictures and quits:
// qt-gallery.png, qt-gallery-menu.png (the window with its menu open and a row
// aimed); with --qml the same controls in Qt Quick Controls
// (qml-gallery.png, qml-gallery-menu.png), and qt-gallery-tooltip.png (the
// Button's tool tip). tools/gtk-style-gallery shows the same controls in GTK.
// The color scheme is the
// application's (kdeglobals, or KDE_COLOR_SCHEME_PATH as a file).

#include <KColorScheme>
#include <KSharedConfig>

#include <QActionGroup>
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QDir>
#include <QGridLayout>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QPainter>
#include <QProgressBar>
#include <QPushButton>
#include <QQmlApplicationEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QRadioButton>
#include <QSlider>
#include <QSpinBox>
#include <QStyle>
#include <QTabWidget>
#include <QTimer>
#include <QToolButton>
#include <QToolTip>
#include <QTreeWidget>
#include <QVBoxLayout>

namespace
{
QWidget *column(const QString &title, QWidget *parent)
{
    auto box = new QGroupBox(title, parent);
    new QVBoxLayout(box);
    return box;
}

QMenu *makeMenu(QWidget *parent, QAction **aimed)
{
    auto menu = new QMenu(parent);
    menu->addAction(QIcon::fromTheme(QStringLiteral("window-new")), QStringLiteral("New window"))->setShortcut(QKeySequence(QStringLiteral("Ctrl+N")));
    auto paste = menu->addAction(QIcon::fromTheme(QStringLiteral("edit-paste")), QStringLiteral("Paste"));
    paste->setShortcut(QKeySequence(QStringLiteral("Ctrl+V")));
    paste->setEnabled(false);
    menu->addSection(QStringLiteral("View"));
    auto group = new QActionGroup(menu);
    for (const auto &name : {QStringLiteral("Icons"), QStringLiteral("Details")}) {
        auto action = menu->addAction(name);
        action->setCheckable(true);
        action->setChecked(name == QLatin1String("Icons"));
        group->addAction(action);
    }
    menu->addSeparator();
    auto hidden = menu->addAction(QStringLiteral("Hidden files"));
    hidden->setCheckable(true);
    hidden->setChecked(true);
    hidden->setShortcut(QKeySequence(QStringLiteral("Ctrl+H")));
    auto previews = menu->addAction(QStringLiteral("Previews"));
    previews->setCheckable(true);
    previews->setShortcut(QKeySequence(QStringLiteral("F12")));
    auto sort = menu->addMenu(QIcon::fromTheme(QStringLiteral("view-sort")), QStringLiteral("Sort by"));
    sort->addAction(QStringLiteral("Name"));
    sort->addAction(QStringLiteral("Date"));
    menu->addSeparator();
    menu->addAction(QIcon::fromTheme(QStringLiteral("document-properties")), QStringLiteral("Properties"))
        ->setShortcut(QKeySequence(QStringLiteral("Alt+Return")));
    *aimed = hidden;
    return menu;
}

struct Gallery {
    QWidget *window = nullptr;
    QPushButton *menuButton = nullptr;
    QMenu *menu = nullptr;
    QAction *aimed = nullptr;
    QPushButton *tooltipButton = nullptr;
};

Gallery makeGallery()
{
    Gallery g;
    g.window = new QWidget;
    g.window->setWindowTitle(QStringLiteral("Qt controls"));
    auto grid = new QGridLayout(g.window);

    // Check boxes and radio dots (p. 60).
    auto checks = column(QStringLiteral("Check boxes and radios"), g.window);
    for (bool enabled : {true, false}) {
        for (auto state : {Qt::Checked, Qt::Unchecked, Qt::PartiallyChecked}) {
            auto box = new QCheckBox(QStringLiteral("checkbutton"), checks);
            box->setTristate(state == Qt::PartiallyChecked);
            box->setCheckState(state);
            box->setEnabled(enabled);
            checks->layout()->addWidget(box);
        }
    }
    for (bool enabled : {true, false}) {
        auto holder = new QWidget(checks);
        auto layout = new QVBoxLayout(holder);
        layout->setContentsMargins(0, 0, 0, 0);
        for (bool on : {true, false}) {
            auto radio = new QRadioButton(QStringLiteral("radiobutton"), holder);
            radio->setChecked(on);
            radio->setEnabled(enabled);
            layout->addWidget(radio);
        }
        checks->layout()->addWidget(holder);
    }
    grid->addWidget(checks, 0, 0, 2, 1);

    // Buttons (p. 104 chips and round toggles, p. 91 pressed, p. 32 main, p. 41 destructive).
    auto buttons = column(QStringLiteral("Buttons"), g.window);
    auto add = [&](const QString &text, auto setup) {
        auto button = new QPushButton(text, buttons);
        setup(button);
        buttons->layout()->addWidget(button);
        return button;
    };
    g.tooltipButton = add(QStringLiteral("Button"), [](QPushButton *b) {
        b->setToolTip(QStringLiteral("A tool tip"));
    });
    add(QStringLiteral("Default"), [](QPushButton *b) {
        b->setDefault(true);
    });
    add(QStringLiteral("Toggled"), [](QPushButton *b) {
        b->setCheckable(true);
        b->setChecked(true);
    });
    add(QStringLiteral("Pressed"), [](QPushButton *b) {
        b->setDown(true);
    });
    add(QStringLiteral("Toggled, disabled"), [](QPushButton *b) {
        b->setCheckable(true);
        b->setChecked(true);
        b->setEnabled(false);
    });
    add(QStringLiteral("Disabled"), [](QPushButton *b) {
        b->setEnabled(false);
    });
    g.menuButton = add(QStringLiteral("Menu"), [](QPushButton *) { });
    auto days = new QWidget(buttons);
    auto dayRow = new QHBoxLayout(days);
    dayRow->setContentsMargins(0, 0, 0, 0);
    for (const auto &day : {QStringLiteral("M"), QStringLiteral("T"), QStringLiteral("W"), QStringLiteral("T"), QStringLiteral("F")}) {
        auto toggle = new QToolButton(days);
        toggle->setText(day);
        toggle->setCheckable(true);
        toggle->setChecked(day != QLatin1String("W"));
        toggle->setProperty("_kde_round_button", true);
        toggle->setFixedSize(28, 28);
        dayRow->addWidget(toggle);
    }
    buttons->layout()->addWidget(days);
    auto tools = new QWidget(buttons);
    auto toolRow = new QHBoxLayout(tools);
    toolRow->setContentsMargins(0, 0, 0, 0);
    for (const auto &[name, icon] : {std::pair{QStringLiteral("Icons"), QStringLiteral("view-list-icons")},
                                     std::pair{QStringLiteral("Details"), QStringLiteral("view-list-details")}}) {
        auto tool = new QToolButton(tools);
        tool->setText(name);
        tool->setIcon(QIcon::fromTheme(icon));
        tool->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        tool->setAutoRaise(true);
        tool->setCheckable(true);
        tool->setChecked(name == QLatin1String("Icons"));
        toolRow->addWidget(tool);
    }
    buttons->layout()->addWidget(tools);
    auto box = new QDialogButtonBox(QDialogButtonBox::Discard | QDialogButtonBox::Cancel, buttons);
    buttons->layout()->addWidget(box);
    grid->addWidget(buttons, 0, 1, 2, 1);

    // Breeze's, with Ember's 8 px corners on fields (p. 104); the rest as Breeze draws it.
    auto rest = column(QStringLiteral("Breeze's, 8 px corners"), g.window);
    auto combo = new QComboBox(rest);
    combo->addItems({QStringLiteral("Left"), QStringLiteral("Middle"), QStringLiteral("Right")});
    rest->layout()->addWidget(combo);
    auto edit = new QLineEdit(QStringLiteral("entry"), rest);
    rest->layout()->addWidget(edit);
    // The focused field: Breeze's focus ring.
    edit->setFocus();
    // A search field as KDE apps make one: a line edit with a search icon.
    auto search = new QLineEdit(rest);
    search->setPlaceholderText(QStringLiteral("Search"));
    search->addAction(QIcon::fromTheme(QStringLiteral("search")), QLineEdit::LeadingPosition);
    rest->layout()->addWidget(search);
    auto spin = new QSpinBox(rest);
    spin->setValue(50);
    rest->layout()->addWidget(spin);
    auto slider = new QSlider(Qt::Horizontal, rest);
    slider->setValue(40);
    rest->layout()->addWidget(slider);
    auto progress = new QProgressBar(rest);
    progress->setValue(50);
    rest->layout()->addWidget(progress);
    auto tabs = new QTabWidget(rest);
    tabs->addTab(new QLabel(QStringLiteral("page 1"), tabs), QStringLiteral("page 1"));
    tabs->addTab(new QLabel(QStringLiteral("page 2"), tabs), QStringLiteral("page 2"));
    rest->layout()->addWidget(tabs);
    grid->addWidget(rest, 0, 2, 2, 1);

    // Lists: a tree view with a header, a selected row and a scroll bar.
    auto lists = column(QStringLiteral("Lists"), g.window);
    auto tree = new QTreeWidget(lists);
    tree->setColumnCount(2);
    tree->setHeaderLabels({QStringLiteral("Name"), QStringLiteral("Size")});
    tree->setRootIsDecorated(false);
    tree->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOn);
    tree->setFixedSize(200, 170);
    int i = 0;
    for (const auto &name : {QStringLiteral("Documents"), QStringLiteral("Music"), QStringLiteral("Pictures"), QStringLiteral("Projects"),
                             QStringLiteral("Videos"), QStringLiteral("Notes"), QStringLiteral("Recipes"), QStringLiteral("Travel"),
                             QStringLiteral("Archive"), QStringLiteral("Letters")}) {
        new QTreeWidgetItem(tree, {name, QStringLiteral("%1 items").arg(3 + 2 * i++)});
    }
    tree->setCurrentItem(tree->topLevelItem(1));
    lists->layout()->addWidget(tree);
    static_cast<QVBoxLayout *>(lists->layout())->addStretch();
    grid->addWidget(lists, 0, 3, 2, 1);

    g.menu = makeMenu(g.window, &g.aimed);
    QObject::connect(g.menuButton, &QPushButton::clicked, g.menu, [g] {
        g.menu->popup(g.menuButton->mapToGlobal(QPoint(0, g.menuButton->height())));
    });
    return g;
}

void settle(int ms = 300)
{
    QEventLoop loop;
    QTimer::singleShot(ms, &loop, &QEventLoop::quit);
    loop.exec();
}

// Pictures of an active window. Plasma dims the selection in inactive ones,
// and a grabbed window paints its item views and highlights as inactive, so
// the pictures take the active colors for both.
void activate(QWidget *window)
{
    QPalette palette = QApplication::palette();
    for (int role = 0; role < QPalette::NColorRoles; ++role) {
        const auto r = QPalette::ColorRole(role);
        palette.setBrush(QPalette::Inactive, r, palette.brush(QPalette::Active, r));
    }
    QApplication::setPalette(palette);
    window->activateWindow();
    settle();
}

int shootWidgets(const QString &folder)
{
    Gallery g = makeGallery();
    g.window->resize(g.window->sizeHint());
    g.window->show();
    activate(g.window);
    const QImage window = g.window->grab().toImage();
    window.save(folder + QStringLiteral("/qt-gallery.png"));

    // The window with its menu open below the Menu button and a row aimed.
    const QPoint at = g.menuButton->mapTo(g.window, QPoint(0, g.menuButton->height()));
    g.menu->popup(g.window->mapToGlobal(at));
    g.menu->setActiveAction(g.aimed);
    settle();
    const QImage menu = g.menu->grab().toImage();
    QImage open(std::max(window.width(), at.x() + menu.width()), std::max(window.height(), at.y() + menu.height()), QImage::Format_ARGB32_Premultiplied);
    open.fill(Qt::transparent);
    QPainter painter(&open);
    painter.drawImage(0, 0, window);
    painter.drawImage(at, menu);
    painter.end();
    open.save(folder + QStringLiteral("/qt-gallery-menu.png"));
    g.menu->hide();
    activate(g.window);

    // The Button's tool tip, on its own.
    QToolTip::showText(g.tooltipButton->mapToGlobal(QPoint(10, g.tooltipButton->height())), g.tooltipButton->toolTip(), g.tooltipButton);
    settle(500);
    for (QWidget *top : QApplication::topLevelWidgets()) {
        if (top->inherits("QTipLabel")) {
            top->grab().toImage().save(folder + QStringLiteral("/qt-gallery-tooltip.png"));
        }
    }
    return 0;
}

int shootQml(const QString &folder)
{
    QQmlApplicationEngine engine;
    engine.load(QUrl::fromLocalFile(QStringLiteral(GALLERY_QML)));
    if (engine.rootObjects().isEmpty()) {
        return 1;
    }
    auto window = qobject_cast<QQuickWindow *>(engine.rootObjects().constFirst());
    settle(500);
    window->grabWindow().save(folder + QStringLiteral("/qml-gallery.png"));
    QMetaObject::invokeMethod(window, "openMenu");
    settle(800);
    window->grabWindow().save(folder + QStringLiteral("/qml-gallery-menu.png"));
    return 0;
}
}

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    // Without Plasma's platform theme (offscreen, or another desktop) the
    // palette comes from the color scheme here.
    if (qEnvironmentVariableIsSet("KDE_COLOR_SCHEME_PATH")) {
        const QString scheme = qEnvironmentVariable("KDE_COLOR_SCHEME_PATH");
        app.setProperty("KDE_COLOR_SCHEME_PATH", scheme);
        app.setPalette(KColorScheme::createApplicationPalette(KSharedConfig::openConfig(scheme)));
    }
    const QStringList args = app.arguments();
    if (const qsizetype style = args.indexOf(QLatin1String("--widget-style")); style >= 0 && style + 1 < args.size()) {
        QApplication::setStyle(args.at(style + 1));
    }
    const bool qml = args.contains(QLatin1String("--qml"));
    const qsizetype shot = args.indexOf(QLatin1String("--shot"));
    if (shot >= 0 && shot + 1 < args.size()) {
        QDir().mkpath(args.at(shot + 1));
        return qml ? shootQml(args.at(shot + 1)) : shootWidgets(args.at(shot + 1));
    }
    if (qml) {
        QQmlApplicationEngine engine;
        engine.load(QUrl::fromLocalFile(QStringLiteral(GALLERY_QML)));
        return engine.rootObjects().isEmpty() ? 1 : app.exec();
    }
    Gallery g = makeGallery();
    g.window->show();
    return app.exec();
}
