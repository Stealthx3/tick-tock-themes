// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later

// Ember's login screen (SDDM), both versions, as installed, with stand-ins for
// what SDDM gives a theme. People here are made up. SDDM's own greeter is not
// run (docs/login-screen.md says how to).

#include <QElapsedTimer>
#include <QFile>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickView>
#include <QScreen>
#include <QSignalSpy>
#include <QStandardItemModel>
#include <QTemporaryDir>
#include <QTemporaryFile>
#include <QTest>

#include <algorithm>
#include <cmath>
#include <functional>

using namespace Qt::StringLiterals;

class Sddm : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool canPowerOff MEMBER can CONSTANT)
    Q_PROPERTY(bool canReboot MEMBER can CONSTANT)
    Q_PROPERTY(bool canSuspend MEMBER can CONSTANT)
public:
    bool can = true;
    QStringList done;
    Q_INVOKABLE void login(const QString &user, const QString &password, int session) { done << u"login %1 %2 %3"_s.arg(user, password).arg(session); }
    Q_INVOKABLE void powerOff() { done << u"powerOff"_s; }
    Q_INVOKABLE void reboot() { done << u"reboot"_s; }
    Q_INVOKABLE void suspend() { done << u"suspend"_s; }
Q_SIGNALS:
    void loginFailed();
    void loginSucceeded();
    void informationMessage(const QString &message);
};

class Layout : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString shortName MEMBER shortName CONSTANT)
    Q_PROPERTY(QString longName MEMBER longName CONSTANT)
public:
    Layout(const QString &s, const QString &l, QObject *parent) : QObject(parent), shortName(s), longName(l) { }
    QString shortName, longName;
};

class Keyboard : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool enabled MEMBER enabled CONSTANT)
    Q_PROPERTY(bool capsLock MEMBER capsLock NOTIFY changed)
    Q_PROPERTY(int currentLayout MEMBER currentLayout NOTIFY changed)
    Q_PROPERTY(QList<QObject *> layouts MEMBER layouts CONSTANT)
public:
    bool enabled = true, capsLock = false;
    int currentLayout = 0;
    QList<QObject *> layouts{new Layout(u"us"_s, u"English (US)"_s, this), new Layout(u"de"_s, u"German"_s, this)};
Q_SIGNALS:
    void changed();
};

class Model : public QStandardItemModel
{
    Q_OBJECT
    Q_PROPERTY(int count READ count CONSTANT)
    Q_PROPERTY(int lastIndex MEMBER lastIndex CONSTANT)
    Q_PROPERTY(QString lastUser MEMBER lastUser CONSTANT)
    Q_PROPERTY(int disableAvatarsThreshold MEMBER threshold CONSTANT)
    Q_PROPERTY(bool containsAllUsers MEMBER all CONSTANT)
public:
    int lastIndex = 0, threshold = 7;
    bool all = true;
    QString lastUser;
    int count() const { return rowCount(); }
    Model(const QList<QStringList> &rows)
    {
        setItemRoleNames({{Qt::UserRole + 1, "name"}, {Qt::UserRole + 2, "realName"}, {Qt::UserRole + 3, "icon"}});
        for (const QStringList &row : rows) {
            auto *item = new QStandardItem;
            for (int i = 0; i < row.size(); ++i)
                item->setData(row[i], Qt::UserRole + 1 + i);
            appendRow(item);
        }
    }
};

static QStringList s_warnings;

// Qt Virtual Keyboard before 6.8.3 keeps its InputContext by the engine's
// address, also when that engine is gone: a later engine in the same place gets
// the deleted one, and crashes. So there every engine here stays for good.
static QQmlEngine *newEngine(QObject *owner)
{
#if QT_VERSION < QT_VERSION_CHECK(6, 8, 3)
    Q_UNUSED(owner)
    static auto *const all = new QObject; // never deleted: at exit it is too late
    return new QQmlEngine(all);
#else
    return new QQmlEngine(owner);
#endif
}

struct Screen {
    Sddm sddm;
    Keyboard keyboard;
    Model people, sessions;
    QObject owner; // of the engine, so that the view goes first
    QQuickView view;

    Screen(const QString &theme, QSize size, const QList<QStringList> &users = {{u"alex"_s, u"Alex"_s, u"file:///usr/share/sddm/faces/.face.icon"_s}, {u"robin"_s, QString(), QString()}, {u"sam"_s, u"Sam Example"_s, QString()}})
        : people(users)
        , sessions({{u"Plasma (Wayland)"_s}, {u"Tick-Tock"_s}})
        , view(newEngine(&owner), nullptr)
    {
        sessions.lastIndex = 1;
        view.engine()->addImportPath(QStringLiteral(QML_IMPORT_DIR));
        QQmlContext *c = view.rootContext();
        c->setContextProperty(u"sddm"_s, &sddm);
        c->setContextProperty(u"keyboard"_s, &keyboard);
        c->setContextProperty(u"userModel"_s, &people);
        c->setContextProperty(u"sessionModel"_s, &sessions);
        view.setResizeMode(QQuickView::SizeRootObjectToView);
        view.resize(size);
        m_source = QUrl::fromLocalFile(QStringLiteral(SDDM_THEMES "/") + theme + u"/Main.qml"_s);
    }
    bool show()
    {
        view.setSource(m_source);
        view.show();
        view.requestActivate();
        return view.status() == QQuickView::Ready && QTest::qWaitForWindowActive(&view);
    }
    QQuickItem *item(const QString &name) const { return view.rootObject()->findChild<QQuickItem *>(name); }
    QRectF rect(const QString &name) const
    {
        QQuickItem *i = item(name);
        return i->mapRectToScene(QRectF(0, 0, i->width(), i->height()));
    }
    bool open() const { return QTest::qWaitFor([this] { return item(u"login"_s)->opacity() == 1; }, 4000); }
    void click(const QString &name) { QTest::mouseClick(&view, Qt::LeftButton, {}, rect(name).center().toPoint()); }
    void type(const QString &text)
    {
        for (const QChar c : text)
            QTest::keyClick(&view, c.toLatin1());
    }

private:
    QUrl m_source;
};

class LoginScreenTest : public QObject
{
    Q_OBJECT

    static void versions()
    {
        QTest::addColumn<bool>("still");
        QTest::newRow("ticktock-ember") << false;
        QTest::newRow("ticktock-ember-still") << true;
    }
    static QString theme() { return QString::fromLatin1(QTest::currentDataTag()); }

private Q_SLOTS:
    void initTestCase()
    {
        qInstallMessageHandler([](QtMsgType type, const QMessageLogContext &, const QString &text) {
            // What the test's own machine lacks is not the theme's fault.
            if (type >= QtWarningMsg && text.contains("ticktock-ember"_L1) && !text.contains("is not installed"_L1) && !text.contains("system-name"_L1) && !text.contains("/AccountsService/"_L1) && !text.contains("Words.qml"_L1)
                && !text.contains("Motion.qml"_L1) && !text.contains("OnScreenKeyboard.qml"_L1) && !text.contains("KWinKeyboard.qml"_L1))
                s_warnings << text;
            fprintf(stderr, "%s\n", qPrintable(text));
        });
    }
    void init() { s_warnings.clear(); }
    void cleanup() { QVERIFY2(s_warnings.isEmpty(), qPrintable(s_warnings.join(u'\n'))); }

    // It fades in from black as the boot splash ended: the dial in the middle,
    // the ring full. Nothing moves before it is all there.
    void itOpensOnTheBootSplashsLastFrame_data() { versions(); }
    void itOpensOnTheBootSplashsLastFrame()
    {
        QFETCH(bool, still);
        Screen s(theme(), {1920, 1080});
        QVERIFY(s.show());
        QQuickItem *dial = s.item(u"dial"_s);
        QCOMPARE(dial->property("still").toBool(), still);
        QCOMPARE(dial->x(), 960.0);
        QCOMPARE(dial->y(), 1080 * 0.463);
        QCOMPARE(dial->property("radius").toDouble(), 150.0);
        QCOMPARE(dial->property("fill").toDouble(), 1.0);
        QCOMPARE(dial->property("shown").toDouble(), 1.0);
        QCOMPARE(s.item(u"login"_s)->opacity(), 0.0);
        QQuickItem *cover = s.item(u"cover"_s);
        QCOMPARE(cover->size(), QSizeF(1920, 1080));
        QSet<int> sizes, steps;
        bool early = false;
        connect(cover, &QQuickItem::opacityChanged, cover, [&] { steps << qRound(cover->opacity() * 100); });
        const auto moved = [&] { early = early || cover->opacity() > 0; };
        connect(dial, &QQuickItem::yChanged, dial, moved);
        connect(dial, &QQuickItem::opacityChanged, dial, moved);
        connect(dial, &QQuickItem::yChanged, dial, [&] { sizes << qRound(dial->property("radius").toDouble()); });
        QVERIFY(s.open());
        QCOMPARE(dial->y(), 210.0);
        QCOMPARE(dial->property("radius").toDouble(), 70.0);
        QCOMPARE(dial->property("fill").toDouble(), 0.0);
        QCOMPARE(dial->opacity(), 1.0);
        QVERIFY(!early);
        QVERIFY(!cover->isVisible());
        QVERIFY2(steps.size() > 3, qPrintable(QString::number(steps.size()))); // a fade, not a cut
        QTRY_VERIFY(dial->property("shown").toDouble() < 0.001);
        // Ember moves there; Ember Still is there.
        if (still)
            QVERIFY2(sizes.size() <= 2, qPrintable(QString::number(sizes.size())));
        else
            QVERIFY2(sizes.size() > 4, qPrintable(QString::number(sizes.size())));
    }

    // Without a scale of the display's own all of it is a share of the screen's
    // height, but no smaller than at 720; the dial comes as large as the boot
    // splash's, whose pictures end at 2160. With a scale that decides, whatever
    // the height, and the dial still comes at the boot splash's size in pixels.
    void theSize_data()
    {
        QTest::addColumn<QSize>("size");
        QTest::addColumn<double>("unit");
        QTest::addColumn<double>("boot");
        QTest::newRow("800x600") << QSize(800, 600) << 2 / 3.0 << 2 / 3.0;
        QTest::newRow("1280x800") << QSize(1280, 800) << 800 / 1080.0 << 800 / 1080.0;
        QTest::newRow("1920x1080") << QSize(1920, 1080) << 1.0 << 1.0;
        QTest::newRow("3440x1440") << QSize(3440, 1440) << 4 / 3.0 << 4 / 3.0;
        QTest::newRow("3840x2160") << QSize(3840, 2160) << 2.0 << 2.0;
        QTest::newRow("5120x2880") << QSize(5120, 2880) << 8 / 3.0 << 2.0;
    }
    void theSize()
    {
        QFETCH(QSize, size);
        QFETCH(double, unit);
        QFETCH(double, boot);
        Screen s(u"ticktock-ember"_s, size);
        QVERIFY(s.show());
        const auto radius = [&] { return s.item(u"dial"_s)->property("radius").toDouble(); };
        const auto near = [](double a, double b) { return std::abs(a - b) < 0.01; };
        QVERIFY2(near(radius(), 150 * boot), qPrintable(QString::number(radius())));
        QVERIFY(s.open());
        QVERIFY2(near(radius(), 70 * unit), qPrintable(QString::number(radius())));
        QVERIFY2(near(s.rect(u"password"_s).width(), 440 * unit), qPrintable(QString::number(s.rect(u"password"_s).width())));
        QObject *root = s.view.rootObject();
        root->setProperty("deviceScale", 1.25);
        QVERIFY2(near(radius(), 70), qPrintable(QString::number(radius())));
        root->setProperty("home", 1);
        QVERIFY2(near(radius(), 150 * std::clamp(size.height() * 1.25 / 1080, 2 / 3.0, 2.0) / 1.25), qPrintable(QString::number(radius())));
        if (size.height() >= 800) // lower, it gets smaller to fit
            QVERIFY2(near(s.rect(u"password"_s).width(), 440), qPrintable(QString::number(s.rect(u"password"_s).width())));
    }

    // The system's name is under the dial while that is in the middle.
    void theNameLeavesWithTheDial_data() { versions(); }
    void theNameLeavesWithTheDial()
    {
        QTemporaryDir dir;
        QImage picture(316, 64, QImage::Format_ARGB32_Premultiplied);
        picture.fill(Qt::white);
        QVERIFY(picture.save(dir.filePath(u"name.png"_s)));
        Screen s(theme(), {1920, 1080});
        QVERIFY(s.show());
        QQuickItem *name = s.item(u"systemName"_s);
        name->setProperty("source", QUrl::fromLocalFile(dir.filePath(u"name.png"_s)));
        QVERIFY(name->isVisible());
        QCOMPARE(name->opacity(), 1.0);
        QCOMPARE(s.rect(u"systemName"_s).center().x(), 960.0);
        QVERIFY(s.open());
        QVERIFY(!name->isVisible());
    }

    void loggingIn_data() { versions(); }
    void loggingIn()
    {
        Screen s(theme(), {1280, 800});
        QVERIFY(s.show());
        // Typed while it is still black, and while the dial moves: not lost.
        QVERIFY(s.item(u"cover"_s)->opacity() > 0);
        s.type(u"sec"_s);
        QVERIFY(QTest::qWaitFor([&] { return s.item(u"dial"_s)->y() < 800 * 0.463 || s.item(u"dial"_s)->opacity() < 1; }, 4000));
        s.type(u"ret"_s);
        QCOMPARE(s.item(u"password"_s)->property("text").toString(), u"secret"_s);
        QVERIFY(s.open());
        QTest::keyClick(&s.view, Qt::Key_Return);
        QTest::keyClick(&s.view, Qt::Key_Return);
        QCOMPARE(s.sddm.done, QStringList{u"login alex secret 1"_s}); // once
        Q_EMIT s.sddm.loginFailed();
        QVERIFY(!s.item(u"status"_s)->property("text").toString().isEmpty());
        QCOMPARE(s.item(u"password"_s)->property("text").toString(), QString());
        s.type(u"better"_s);
        QTest::qWait(450); // the shake ends where it began
        QCOMPARE(s.item(u"password"_s)->property("shake").toDouble(), 0.0);
        QTest::keyClick(&s.view, Qt::Key_Return);
        QCOMPARE(s.sddm.done.constLast(), u"login alex better 1"_s);
        QCOMPARE(s.item(u"status"_s)->property("text").toString(), QString());
        Q_EMIT s.sddm.informationMessage(u"<b>Plain</b>"_s);
        QCOMPARE(s.item(u"status"_s)->property("text").toString(), u"<b>Plain</b>"_s);
    }

    void choosing()
    {
        Screen s(u"ticktock-ember"_s, {1280, 800});
        QVERIFY(s.show() && s.open());
        QTest::keyClick(&s.view, Qt::Key_Right);
        QCOMPARE(s.item(u"name"_s)->property("text").toString(), u"robin"_s); // no full name
        QTest::keyClick(&s.view, Qt::Key_Right);
        QCOMPARE(s.item(u"name"_s)->property("text").toString(), u"Sam Example"_s);
        s.click(u"session"_s);
        QVERIFY(s.item(u"menu"_s)->isVisible());
        QTest::keyClick(&s.view, Qt::Key_Up);
        QTest::keyClick(&s.view, Qt::Key_Return);
        QVERIFY(!s.item(u"menu"_s)->isVisible());
        s.type(u"pw"_s); // the password has the focus again
        QTest::keyClick(&s.view, Qt::Key_Return);
        QCOMPARE(s.sddm.done, QStringList{u"login sam pw 0"_s});
        Q_EMIT s.sddm.loginFailed();
        s.click(u"layout"_s);
        QCOMPARE(s.keyboard.currentLayout, 1);
        s.click(u"otherUser"_s);
        QTRY_VERIFY(s.item(u"nameField"_s)->hasActiveFocus());
        s.type(u"casey"_s);
        QTest::keyClick(&s.view, Qt::Key_Return);
        s.type(u"pw"_s);
        QTest::keyClick(&s.view, Qt::Key_Return);
        QCOMPARE(s.sddm.done.constLast(), u"login casey pw 0"_s);
    }

    // How large it is depends on the display alone, not on who is chosen.
    void thePersonDoesNotChangeTheSize()
    {
        Screen s(u"ticktock-ember"_s, {3440, 1440});
        QVERIFY(s.show() && s.open());
        const auto sizes = [&] {
            return QList<double>{s.view.rootObject()->property("unit").toDouble(), s.item(u"dial"_s)->property("radius").toDouble(), s.rect(u"password"_s).width(),
                                 s.rect(u"password"_s).height(), s.rect(u"people"_s).height(), s.item(u"name"_s)->property("font").value<QFont>().pixelSize() * 1.0,
                                 s.rect(u"session"_s).width(), s.rect(u"session"_s).height()};
        };
        const QList<double> first = sizes();
        QSet<QString> names{s.item(u"name"_s)->property("text").toString()};
        for (int i = 0; i < 2; ++i) {
            QTest::keyClick(&s.view, Qt::Key_Right);
            names << s.item(u"name"_s)->property("text").toString();
            QTest::qWait(250); // the list moves
            QCOMPARE(sizes(), first);
        }
        QCOMPARE(names.size(), 3);
    }

    // A photo fills the ring, round: nothing of it is outside.
    void aPhotoIsRound()
    {
        QTemporaryDir dir;
        QImage photo(1200, 900, QImage::Format_RGB32);
        photo.fill(Qt::white);
        QVERIFY(photo.save(dir.filePath(u"photo.png"_s)));
        Screen s(u"ticktock-ember"_s, {1920, 1080}, {{u"alex"_s, u"Alex"_s, QUrl::fromLocalFile(dir.filePath(u"photo.png"_s)).toString()}});
        QVERIFY(s.show() && s.open());
        const auto at = [&s](int x, int y) { return s.view.grabWindow().pixelColor(960 + x, int(s.rect(u"people"_s).top()) + 80 + y); };
        QTRY_VERIFY(at(0, 0).lightness() > 250);
        for (const int side : {-1, 1}) {
            QVERIFY(at(side * 70, 0).lightness() > 250);
            QVERIFY(at(side * 50, 50).lightness() > 250); // 71 from the middle of 75
            QVERIFY(at(side * 62, 62).lightness() < 60); // in the picture's corner, outside the ring
        }
    }

    // Whose picture shows: the one chosen in Plasma's Users page, of which
    // AccountsService keeps a copy, before what SDDM found; and the drawn one
    // only where no file can be shown.
    void whosePicture()
    {
        QTemporaryDir dir; // stands in for AccountsService's folder, and for SDDM's finds
        const auto picture = [&dir](const QString &file, QColor color) {
            QImage image(64, 64, QImage::Format_RGB32);
            image.fill(color);
            return image.save(dir.filePath(file), "PNG");
        };
        const auto url = [&dir](const QString &file) -> QString { return u"file://"_s + dir.path() + u'/' + file; }; // as SDDM writes it
        const auto broken = [&dir](const QString &file) {
            QFile f(dir.filePath(file));
            return f.open(QIODevice::WriteOnly) && f.write("not a picture") > 0;
        };
        const QString standIn = u"file:///usr/share/sddm/faces/.face.icon"_s;
        QVERIFY(picture(u"chosen"_s, Qt::blue) && picture(u"older"_s, Qt::blue) && picture(u"older.face.icon"_s, Qt::red) && picture(u"home.face.icon"_s, Qt::red)
                && broken(u"broken"_s) && picture(u"broken.face.icon"_s, Qt::red) && picture(u"unreadable"_s, Qt::blue) && broken(u"unreadable.face.icon"_s)
                && broken(u"nothing"_s) && picture(u"a#b%41 c?"_s, Qt::blue) && picture(u"off"_s, Qt::blue));
        const QList<QStringList> people{
            {u"chosen"_s, QString(), url(u"chosen"_s)}, // the usual case
            {u"older"_s, QString(), url(u"older.face.icon"_s)}, // an older one in the home folder, which SDDM finds first
            {u"unreadable"_s, QString(), url(u"unreadable.face.icon"_s)}, // what SDDM finds first can't be shown
            {u"broken"_s, QString(), url(u"broken.face.icon"_s)}, // the copy is broken, the home folder's is not
            {u"home"_s, QString(), url(u"home.face.icon"_s)}, // only in the home folder
            {u"a#b%41 c?"_s, QString(), url(u"a#b%41 c?"_s)}, // which are not themselves in a URL
            {u"nothing"_s, QString(), url(u"nothing"_s)}, // nothing that can be shown
            {u"none"_s, QString(), standIn}, // none chosen
            {u"off"_s, QString(), standIn}, // SDDM is set to show none
        };
        const QHash<QString, QString> shown{{u"chosen"_s, u"blue"_s}, {u"older"_s, u"blue"_s}, {u"unreadable"_s, u"blue"_s}, {u"broken"_s, u"red"_s}, {u"home"_s, u"red"_s}, {u"a#b%41 c?"_s, u"blue"_s}};

        Screen s(u"ticktock-ember"_s, {1920, 1080}, people);
        s.people.threshold = 9;
        QVERIFY(s.show());
        s.view.rootObject()->setProperty("pictures", url(QString()));
        QVERIFY(s.open());
        // Near the top of the ring: the picture's colour, or the fill above the drawn person.
        const auto color = [](Screen &screen, const QRectF &r) {
            const QColor c = screen.view.grabWindow().pixelColor(int(r.center().x()), int(r.top() + r.height() * 0.15));
            return c.blue() > 200 && c.red() < 60 ? u"blue"_s : c.red() > 200 && c.blue() < 60 ? u"red"_s : c.lightness() < 60 ? u"drawn"_s : c.name();
        };
        const auto current = [&] {
            const auto *person = s.item(u"people"_s)->property("currentItem").value<QQuickItem *>();
            const QQuickItem *avatar = person->childItems().constFirst();
            return color(s, avatar->mapRectToScene(QRectF(0, 0, avatar->width(), avatar->height())));
        };
        for (const QStringList &person : people) {
            const QString name = person[0];
            QCOMPARE(s.item(u"name"_s)->property("text").toString(), name);
            QTest::qWait(300); // the list moves
            QTRY_COMPARE(name + u' ' + current(), name + u' ' + shown.value(name, u"drawn"_s));
            QTest::keyClick(&s.view, Qt::Key_Right);
        }
        QTRY_VERIFY(!s_warnings.isEmpty()); // Qt says which files it couldn't show
        QVERIFY(std::all_of(s_warnings.cbegin(), s_warnings.cend(), [](const QString &w) { return w.contains("QML Image: "_L1); }));
        s_warnings.clear();

        // Too many to list. Where SDDM gives pictures all the same, the last
        // person's shows with their name, and nobody's with another.
        Screen many(u"ticktock-ember"_s, {1920, 1080}, people);
        many.people.all = false;
        many.people.lastUser = u"chosen"_s;
        QVERIFY(many.show());
        many.view.rootObject()->setProperty("pictures", url(QString()));
        QVERIFY(many.open());
        const auto typed = [&] { return color(many, many.rect(u"typedAvatar"_s)); };
        QTRY_COMPARE(typed(), u"blue"_s);
        many.item(u"nameField"_s)->setProperty("text", u"older"_s);
        QTRY_COMPARE(typed(), u"drawn"_s);
        s_warnings.clear();
    }

    // Nobody to list, or more than SDDM lists: a name is typed.
    void withoutAList()
    {
        Screen s(u"ticktock-ember"_s, {1280, 800}, {});
        s.people.lastUser = u"casey"_s;
        QVERIFY(s.show() && s.open());
        QVERIFY(!s.item(u"otherUser"_s)->isVisible());
        QVERIFY(s.item(u"password"_s)->hasActiveFocus()); // the last name is there
        s.type(u"pw"_s);
        QTest::keyClick(&s.view, Qt::Key_Return);
        QCOMPARE(s.sddm.done, QStringList{u"login casey pw 1"_s});

        Screen many(u"ticktock-ember"_s, {1280, 800});
        many.people.all = false;
        QVERIFY(many.show());
        QVERIFY(many.item(u"nameField"_s)->isVisible());
    }

    void power()
    {
        Screen s(u"ticktock-ember"_s, {1280, 800});
        QVERIFY(s.show() && s.open());
        for (const QString &name : {u"suspend"_s, u"reboot"_s, u"shutdown"_s})
            s.click(name);
        QCOMPARE(s.sddm.done, (QStringList{u"suspend"_s, u"reboot"_s, u"powerOff"_s}));

        Screen other(u"ticktock-ember"_s, {1280, 800});
        other.sddm.can = false;
        QVERIFY(other.show());
        QVERIFY(!other.item(u"shutdown"_s)->isVisible());
    }

    // On Wayland KWin has the on-screen keyboard. One press brings it up,
    // whatever pressed the button (KWin by itself would show it after a touch
    // only), and the next puts it away; the password keeps the focus, so the
    // keys land there. A stand-in for Plasma's module counts the presses.
    void kwinsKeyboard()
    {
        Screen s(u"ticktock-ember"_s, {1280, 800});
        s.view.engine()->addImportPath(QStringLiteral(LOGIN_KEYBOARD_DIR "/login-keyboard"));
        QVERIFY(s.show());
        s.view.rootObject()->setProperty("wayland", true);
        QVERIFY(s.open());
        auto *kwin = s.view.engine()->singletonInstance<QObject *>("org.kde.plasma.workspace.keyboardlayout", "KWinVirtualKeyboard");
        QVERIFY(kwin);
        QQuickItem *button = s.item(u"onScreenKeyboard"_s);
        QTRY_VERIFY(button->isVisible());
        QCOMPARE(button->property("icon").toString(), u"images/keyboard.png"_s);
        s.click(u"onScreenKeyboard"_s); // with the mouse
        QCOMPARE(kwin->property("forced").toInt(), 1);
        QVERIFY(kwin->property("visible").toBool());
        QVERIFY(s.item(u"password"_s)->hasActiveFocus());
        s.type(u"pw"_s);
        QCOMPARE(s.item(u"password"_s)->property("text").toString(), u"pw"_s);
        s.click(u"onScreenKeyboard"_s);
        QVERIFY(!kwin->property("visible").toBool());
        QCOMPARE(kwin->property("forced").toInt(), 1);
        // With the keyboard: Tab to the button, past the password's own, then
        // Space. The keys land in the password again, not on its button.
        for (int i = 0; i < 6 && !button->hasActiveFocus(); ++i)
            QTest::keyClick(&s.view, Qt::Key_Tab);
        QVERIFY(button->hasActiveFocus());
        QTest::keyClick(&s.view, Qt::Key_Space);
        QCOMPARE(kwin->property("forced").toInt(), 2);
        s.type(u"x"_s);
        QCOMPARE(s.item(u"password"_s)->property("text").toString(), u"pwx"_s);
        // Where KWin has no input method there is nothing to bring up.
        kwin->setProperty("active", false);
        kwin->setProperty("available", false);
        QVERIFY(!button->isVisible());
    }

    // A press on the background puts the keyboard away, KWin's or Qt's. It stays
    // away while the focus moves by itself, and comes back when somebody selects
    // a field, also one that has had the focus all along.
    void aPressOnTheBackground_data()
    {
        QTest::addColumn<bool>("wayland");
        QTest::newRow("KWin's keyboard") << true;
        QTest::newRow("Qt's keyboard") << false;
    }
    void aPressOnTheBackground()
    {
        QFETCH(bool, wayland);
        Screen s(u"ticktock-ember"_s, {1280, 800});
        s.view.engine()->addImportPath(QStringLiteral(LOGIN_KEYBOARD_DIR "/login-keyboard"));
        QVERIFY(s.show());
        s.view.rootObject()->setProperty("wayland", wayland);
        QVERIFY(s.open());
        QQuickItem *login = s.item(u"login"_s), *password = s.item(u"password"_s), *button = s.item(u"onScreenKeyboard"_s);
        QObject *kwin = nullptr;
        if (wayland) {
            kwin = s.view.engine()->singletonInstance<QObject *>("org.kde.plasma.workspace.keyboardlayout", "KWinVirtualKeyboard");
            QTRY_VERIFY(button->isVisible());
        } else if (!QTest::qWaitFor([&] { return button->isVisible(); }, 2000)) {
            QSKIP("Qt Virtual Keyboard is not installed");
        }
        const auto up = [&] { return login->property("keyboardUp").toBool(); };
        // Where the login is changes with the keyboard: it is still before each press.
        const auto press = [&](const std::function<QPoint()> &where) {
            QTest::qWait(300);
            QTest::mouseClick(&s.view, Qt::LeftButton, {}, where());
        };
        const auto corner = [] { return QPoint(20, 20); };
        const auto text = [&] { return s.rect(u"password"_s).center().toPoint() - QPoint(60, 0); };

        // Nothing is up: neither press does anything.
        press(corner);
        press(text);
        QVERIFY(!up());

        s.click(u"onScreenKeyboard"_s);
        QTRY_VERIFY(up());
        press(corner);
        QVERIFY(!up());
        // It has the focus still: what is typed arrives, and doesn't bring it back.
        QVERIFY(password->hasActiveFocus());
        s.type(u"pw"_s);
        QCOMPARE(password->property("text").toString(), u"pw"_s);
        QTest::keyClick(&s.view, Qt::Key_Return);
        Q_EMIT s.sddm.loginFailed();
        QVERIFY(password->hasActiveFocus());
        QVERIFY(!up());
        if (kwin) { // set to show it at every change of the focus
            kwin->setProperty("active", true);
            QTRY_VERIFY(!up());
        }
        // The arrows choose somebody else, without a press.
        QTest::keyClick(&s.view, Qt::Key_Right);
        QVERIFY(!up());
        // Another press on the background changes nothing.
        press(corner);
        QVERIFY(!up());

        // The field that never lost the focus: on its text, and on its edge.
        press(text);
        QTRY_VERIFY(up());
        press(corner);
        QVERIFY(!up());
        press([&] { return s.rect(u"password"_s).topLeft().toPoint() + QPoint(30, 6); });
        QTRY_VERIFY(up());

        if (kwin) { // it comes by itself under the finger, and the field moves away from there
            press(corner);
            QVERIFY(!up());
            const QPoint at = s.rect(u"password"_s).center().toPoint() - QPoint(60, 0);
            QTest::mousePress(&s.view, Qt::LeftButton, {}, at);
            kwin->setProperty("active", true);
            QTest::mouseMove(&s.view, at + QPoint(0, 150));
            QTest::qWait(150);
            QTest::mouseRelease(&s.view, Qt::LeftButton, {}, at + QPoint(0, 150));
            QTest::qWait(200);
            QVERIFY(up());
        }

        // Beside the people, where their list takes the press.
        const auto besideThePeople = [&] { return QPoint(20, int(s.rect(u"people"_s).center().y())); };
        press(besideThePeople);
        QVERIFY(!up());
        // Tab, away from the field and back.
        QTest::keyClick(&s.view, Qt::Key_Tab);
        QVERIFY(!up());
        QTest::keyClick(&s.view, Qt::Key_Tab, Qt::ShiftModifier);
        QTRY_VERIFY(up());

        // The focus is on a button: what is typed after the press arrives all the same.
        QTest::keyClick(&s.view, Qt::Key_Tab);
        press(corner);
        QVERIFY(!up());
        s.type(u"x"_s);
        QCOMPARE(password->property("text").toString(), u"x"_s);
        QVERIFY(!up());

        // Somebody's picture: their password is next.
        press([&] {
            const auto *person = s.item(u"people"_s)->property("currentItem").value<QQuickItem *>();
            return person->mapToScene(QPointF(person->width() / 2 - 150, 40)).toPoint();
        });
        QTRY_VERIFY(up());
        QCOMPARE(s.item(u"name"_s)->property("text").toString(), u"Alex"_s);
        press(corner);
        QVERIFY(!up());

        // Typing a name instead; and a press while it is half typed leaves it the focus.
        s.click(u"otherUser"_s);
        QTRY_VERIFY(up());
        QQuickItem *name = s.item(u"nameField"_s);
        QTRY_VERIFY(name->hasActiveFocus());
        s.type(u"ca"_s);
        press(corner);
        QVERIFY(!up());
        s.type(u"sey"_s);
        QCOMPARE(name->property("text").toString(), u"casey"_s);
        QVERIFY(!up());
        press([&] { return s.rect(u"nameField"_s).center().toPoint(); });
        QTRY_VERIFY(up());

        if (!wayland)
            return; // Qt's keyboard is over the button, and has a key of its own to hide it
        // The button puts it away for good: a field doesn't bring it back.
        s.click(u"onScreenKeyboard"_s);
        QVERIFY(!up());
        press([&] { return s.rect(u"nameField"_s).center().toPoint(); });
        QVERIFY(!up());
    }

    // With no other keyboard connected KWin is set to show its own for any field
    // (mode 2). It doesn't for the one that has the focus when the login screen
    // opens, so that asks for it: once, and never in the other modes.
    void itOpensWithTheKeyboard_data()
    {
        QTest::addColumn<int>("mode");
        QTest::newRow("never by itself") << 0;
        QTest::newRow("after a touch") << 1;
        QTest::newRow("for any field") << 2;
    }
    void itOpensWithTheKeyboard()
    {
        QFETCH(int, mode);
        Screen s(u"ticktock-ember"_s, {1280, 800});
        s.view.engine()->addImportPath(QStringLiteral(LOGIN_KEYBOARD_DIR "/login-keyboard"));
        QVERIFY(s.show());
        auto *kwin = s.view.engine()->singletonInstance<QObject *>("org.kde.plasma.workspace.keyboardlayout", "KWinVirtualKeyboard");
        QVERIFY(kwin);
        kwin->setProperty("mode", mode);
        kwin->setProperty("activeClientSupportsTextInput", false); // KWin hasn't seen the window yet
        s.view.rootObject()->setProperty("wayland", true);
        QCOMPARE(kwin->property("forced").toInt(), 0); // not while the dial moves
        QVERIFY(s.open());
        QTest::qWait(200);
        QCOMPARE(kwin->property("forced").toInt(), 0);
        kwin->setProperty("activeClientSupportsTextInput", true);
        if (mode != 2) {
            QTest::qWait(300);
            QCOMPARE(kwin->property("forced").toInt(), 0);
            return;
        }
        QTRY_COMPARE(kwin->property("forced").toInt(), 1);
        QVERIFY(s.item(u"login"_s)->property("keyboardUp").toBool());
        QVERIFY(s.item(u"password"_s)->hasActiveFocus());
        // Put away, or gone by itself: it isn't asked for again.
        QTest::mouseClick(&s.view, Qt::LeftButton, {}, {20, 20});
        QVERIFY(!kwin->property("visible").toBool());
        s.type(u"pw"_s);
        QTest::keyClick(&s.view, Qt::Key_Return);
        Q_EMIT s.sddm.loginFailed();
        kwin->setProperty("activeClientSupportsTextInput", false);
        kwin->setProperty("activeClientSupportsTextInput", true);
        QTest::qWait(300);
        QCOMPARE(kwin->property("forced").toInt(), 1);
        QVERIFY(!kwin->property("visible").toBool());
    }
    // Only on the primary screen, the one that opens with the login.
    void itOpensWithTheKeyboardOnOneScreen()
    {
        const QList<QScreen *> screens = QGuiApplication::screens();
        QCOMPARE(screens.size(), 2);
        Screen first(u"ticktock-ember"_s, {800, 600}), second(u"ticktock-ember"_s, {800, 600});
        second.view.setScreen(screens[1]);
        second.view.setPosition(screens[1]->geometry().topLeft());
        QList<QObject *> kwins;
        for (Screen *s : {&first, &second}) { // the second has the focus
            s->view.engine()->addImportPath(QStringLiteral(LOGIN_KEYBOARD_DIR "/login-keyboard"));
            QVERIFY(s->show());
            kwins << s->view.engine()->singletonInstance<QObject *>("org.kde.plasma.workspace.keyboardlayout", "KWinVirtualKeyboard");
            kwins.constLast()->setProperty("mode", 2);
            s->view.rootObject()->setProperty("wayland", true);
        }
        QVERIFY(second.open() && first.open());
        first.view.requestActivate();
        QTRY_COMPARE(kwins[0]->property("forced").toInt(), 1);
        kwins[0]->setProperty("active", false); // its own key
        second.view.requestActivate();
        QTRY_VERIFY(second.item(u"password"_s)->hasActiveFocus());
        QTest::qWait(300);
        QCOMPARE(kwins[1]->property("forced").toInt(), 0);
        first.view.requestActivate();
        QTRY_VERIFY(first.item(u"password"_s)->hasActiveFocus());
        QTest::qWait(300);
        QCOMPARE(kwins[0]->property("forced").toInt(), 1);
    }
    // Nor where a password was sent, or the background pressed, before KWin was ready.
    void itOpensWithTheKeyboardOnlyAtFirst()
    {
        for (const bool press : {false, true}) {
            Screen s(u"ticktock-ember"_s, {1280, 800});
            s.view.engine()->addImportPath(QStringLiteral(LOGIN_KEYBOARD_DIR "/login-keyboard"));
            QVERIFY(s.show());
            auto *kwin = s.view.engine()->singletonInstance<QObject *>("org.kde.plasma.workspace.keyboardlayout", "KWinVirtualKeyboard");
            kwin->setProperty("mode", 2);
            kwin->setProperty("activeClientSupportsTextInput", false);
            s.view.rootObject()->setProperty("wayland", true);
            QVERIFY(s.open());
            if (press) {
                QTest::mouseClick(&s.view, Qt::LeftButton, {}, {20, 20});
            } else {
                QTest::keyClick(&s.view, Qt::Key_Return);
                Q_EMIT s.sddm.loginFailed();
            }
            kwin->setProperty("activeClientSupportsTextInput", true);
            QTest::qWait(300);
            QCOMPARE(kwin->property("forced").toInt(), 0);
        }
    }

    // Without KWin's keyboard in Plasma's module the login screen is the same,
    // with no button for it.
    void withoutKWinsKeyboard()
    {
        Screen s(u"ticktock-ember"_s, {1280, 800});
        s.view.engine()->addImportPath(QStringLiteral(LOGIN_KEYBOARD_DIR "/login-no-keyboard"));
        QVERIFY(s.show());
        s.view.rootObject()->setProperty("wayland", true);
        QVERIFY(s.open());
        QTest::qWait(50);
        QVERIFY(!s.item(u"onScreenKeyboard"_s)->isVisible());
        s.type(u"pw"_s);
        QTest::keyClick(&s.view, Qt::Key_Return);
        QCOMPARE(s.sddm.done, QStringList{u"login alex pw 1"_s});
    }

    // The login is on the primary screen, and where the keyboard's focus is:
    // when screens come and go, there is always one to type into.
    void theLoginFollowsTheScreens()
    {
        const QList<QScreen *> screens = QGuiApplication::screens();
        QCOMPARE(screens.size(), 2);
        Screen first(u"ticktock-ember"_s, {800, 600}), second(u"ticktock-ember"_s, {800, 600});
        second.view.setScreen(screens[1]);
        second.view.setPosition(screens[1]->geometry().topLeft());
        QVERIFY(second.show());
        // It has the focus, as after a click there.
        QVERIFY(second.open() && second.item(u"login"_s)->isVisible());
        QVERIFY(first.show() && first.open());
        QVERIFY(first.item(u"login"_s)->isVisible());
        QTRY_VERIFY(!second.item(u"login"_s)->isVisible()); // the backdrop only
        first.type(u"one"_s);
        QCOMPARE(first.item(u"password"_s)->property("text").toString(), u"one"_s);
        // The first screen goes: Qt moves the other window, and it gets the focus.
        first.view.hide();
        second.view.setScreen(screens[0]);
        second.view.setPosition(screens[0]->geometry().topLeft());
        QTRY_VERIFY(second.item(u"login"_s)->isVisible());
        second.view.requestActivate();
        QTRY_VERIFY(second.item(u"password"_s)->hasActiveFocus());
        second.type(u"two"_s);
        QCOMPARE(second.item(u"password"_s)->property("text").toString(), u"two"_s);
    }

    void nothingOverlaps_data()
    {
        QTest::addColumn<QSize>("size");
        QTest::addColumn<bool>("longWords");
        for (const QSize size : {QSize(800, 600), QSize(1024, 768), QSize(1280, 720), QSize(1366, 768), QSize(1920, 1080), QSize(2560, 1440), QSize(3440, 1440), QSize(1080, 1920)})
            for (const bool longWords : {false, true})
                QTest::newRow(qPrintable(u"%1x%2%3"_s.arg(size.width()).arg(size.height()).arg(longWords ? u", long words"_s : QString()))) << size << longWords;
    }
    void nothingOverlaps()
    {
        QFETCH(QSize, size);
        QFETCH(bool, longWords);
        Screen s(u"ticktock-ember"_s, size);
        s.sessions.item(1)->setData(u"A session with quite a long name (Wayland)"_s, Qt::UserRole + 1);
        s.keyboard.capsLock = true;
        QVERIFY(s.show() && s.open());
        if (longWords) { // a translation, or another font
            for (const QString &name : {u"suspend"_s, u"reboot"_s, u"shutdown"_s})
                s.item(name)->setProperty("text", u"Quite a long translation"_s);
            QSignalSpy frames(&s.view, &QQuickWindow::frameSwapped); // the row is laid out for one
            s.view.update();
            QVERIFY(frames.wait());
        }
        QQuickItem *dial = s.item(u"dial"_s);
        QList<QRectF> parts;
        const qreal r = dial->property("radius").toDouble();
        parts << QRectF(dial->x() - r, dial->y() - r, 2 * r, 2 * r) << s.rect(u"people"_s).adjusted(1, 1, -1, 0) << s.rect(u"password"_s) << s.rect(u"status"_s);
        for (const QString &name : {u"session"_s, u"layout"_s, u"otherUser"_s, u"suspend"_s, u"reboot"_s, u"shutdown"_s})
            parts << s.rect(name);
        const QRectF screen(QPointF(), size);
        for (int i = 0; i < parts.size(); ++i) {
            QVERIFY2(screen.contains(parts[i]), qPrintable(u"part %1 is outside"_s.arg(i)));
            for (int j = 0; j < i; ++j)
                QVERIFY2(!parts[i].intersects(parts[j]), qPrintable(u"parts %1 and %2"_s.arg(j).arg(i)));
        }
    }

    // Pictures for the docs and the theme's preview; kept where the variable says.
    void keyFrames_data() { versions(); }
    void keyFrames()
    {
        const QString dir = qEnvironmentVariable("TICKTOCK_THEMES_SNAPSHOT_DIR");
        if (dir.isEmpty())
            QSKIP("TICKTOCK_THEMES_SNAPSHOT_DIR is not set");
        Screen s(theme(), {1920, 1080}, {{u"alex"_s, u"Alex"_s, QString()}});
        QVERIFY(s.show());
        QElapsedTimer clock;
        clock.start();
        for (const int at : {0, 250, 400, 550, 700, 850, 1000, 1500}) {
            QTest::qWait(qMax<qint64>(1, at - clock.elapsed()));
            s.view.grabWindow().save(dir + u"/%1-login-%2.png"_s.arg(theme()).arg(at, 4, 10, QLatin1Char('0')));
        }
    }
};

int main(int argc, char **argv)
{
    // Two screens, where the platform is the offscreen one.
    QTemporaryFile screens;
    if (qgetenv("QT_QPA_PLATFORM") == "offscreen" && screens.open()) {
        screens.write(R"({"synchronousWindowSystemEvents": false, "windowFrameMargins": false, "screens": [
            {"name": "One", "x": 0, "y": 0, "width": 4000, "height": 2400, "logicalDpi": 96, "logicalBaseDpi": 96, "dpr": 1},
            {"name": "Two", "x": 4000, "y": 0, "width": 4000, "height": 2400, "logicalDpi": 96, "logicalBaseDpi": 96, "dpr": 1}]})");
        screens.flush();
        qputenv("QT_QPA_PLATFORM", QByteArray("offscreen:configfile=" + screens.fileName().toUtf8()));
    }
    QGuiApplication app(argc, argv);
    LoginScreenTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "login_screen_test.moc"
