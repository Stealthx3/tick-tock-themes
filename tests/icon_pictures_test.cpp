// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// When ThemeIcon draws an icon again (themeicon.h): finding and drawing one
// takes milliseconds, so a new size shows the old picture, scaled, until the
// icon has stood still, and icons that wait together change in one frame. The
// icons' files turn from red to blue once their first picture is there, so a
// frame's colors say which picture each shows.
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

class IconPicturesTest : public QObject
{
    Q_OBJECT

    QTemporaryDir m_dir;
    QQmlEngine m_engine;
    QScopedPointer<QObject> m_object;
    QQuickWindow *m_window = nullptr;

    void write(const char *color)
    {
        for (const char *name : {"a", "b"}) {
            QFile f(m_dir.filePath(QString::fromLatin1(name) + QLatin1String(".svg")));
            QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
            f.write(QByteArray("<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 10 10\"><rect width=\"10\" height=\"10\" fill=\"") + color + "\"/></svg>");
        }
    }
    /// The colors in the middle of both icons, and near each one's far corner
    /// (it is drawn as large as it is now, whichever picture it shows).
    QString shown()
    {
        const QImage image = m_window->grabWindow();
        const qreal dpr = image.devicePixelRatio();
        QString out;
        for (const char *name : {"a", "b"}) {
            const auto *icon = m_window->findChild<QQuickItem *>(QString::fromLatin1(name));
            for (const qreal at : {0.5, 0.9}) {
                const QPointF p = icon->mapToScene(QPointF(icon->width() * at, icon->height() * at)) * dpr;
                const QColor c = image.pixelColor(p.toPoint());
                out += c.red() > 200 && c.blue() < 50 ? u'r' : c.blue() > 200 && c.red() < 50 ? u'b' : u'?';
            }
        }
        return out;
    }

private Q_SLOTS:
    void initTestCase()
    {
        m_engine.addImportPath(QStringLiteral(QML_IMPORT_DIR));
    }
    void init()
    {
        write("#ff0000");
        QQmlComponent component(&m_engine);
        component.setData(QStringLiteral("import QtQuick\nimport org.ticktock.themes\n"
                                         "Window { width: 400; height: 200; visible: true; color: 'black'; property real side: 40\n"
                                         "ThemeIcon { objectName: 'a'; width: parent.Window.window.side; height: width; name: '%1/a.svg' }\n"
                                         "ThemeIcon { objectName: 'b'; x: 200; width: parent.Window.window.side; height: width; name: '%1/b.svg' } }")
                              .arg(m_dir.path())
                              .toUtf8(),
                          QUrl(QStringLiteral("file:///icons.qml")));
        m_object.reset(component.create());
        m_window = qobject_cast<QQuickWindow *>(m_object.data());
        QVERIFY2(m_window, qPrintable(component.errorString()));
        QVERIFY(QTest::qWaitForWindowExposed(m_window));
        QCOMPARE(shown(), QStringLiteral("rrrr"));
        write("#0000ff");
    }
    void cleanup()
    {
        m_window = nullptr;
        m_object.reset();
    }

    void aNewSizeShowsTheOldPictureThenANewOne()
    {
        m_window->setProperty("side", 80);
        QCOMPARE(shown(), QStringLiteral("rrrr"));
        QSet<QString> seen;
        QTRY_VERIFY((seen.insert(shown()), seen.contains(QStringLiteral("bbbb"))));
        // Both in the same frame: never one red and one blue.
        QVERIFY2((seen - QSet<QString>{QStringLiteral("rrrr"), QStringLiteral("bbbb")}).isEmpty(), qPrintable(QStringList(seen.values()).join(u' ')));
    }

    // Drawn once it stands still, not on the way.
    void nothingIsDrawnWhileItGrows()
    {
        for (int side = 41; side <= 80; ++side) {
            m_window->setProperty("side", side);
            QCOMPARE(shown(), QStringLiteral("rrrr"));
            QTest::qWait(5);
        }
        QTRY_COMPARE(shown(), QStringLiteral("bbbb"));
    }

    // An icon that starts as a speck is drawn at once when it has a size. So
    // is another icon: the old one's picture is never shown for it.
    void drawnAtOnceWithoutAStandIn()
    {
        m_window->setProperty("side", 180);
        QCOMPARE(shown(), QStringLiteral("rrrr")); // the home pie's whole zoom
        QTRY_COMPARE(shown(), QStringLiteral("bbbb"));
        m_window->setProperty("side", 8);
        QTest::qWait(150); // drawn as a speck
        write("#ff0000");
        m_window->setProperty("side", 80);
        QCOMPARE(shown(), QStringLiteral("rrrr"));
        write("#0000ff");
        auto *a = m_window->findChild<QQuickItem *>(QStringLiteral("a"));
        a->setProperty("name", m_dir.filePath(QStringLiteral("b.svg")));
        QCOMPARE(shown(), QStringLiteral("bbrr"));
    }

    // Gone, or hidden, while it waits.
    void anIconThatWaitsCanGo()
    {
        m_window->setProperty("side", 80);
        QCOMPARE(shown(), QStringLiteral("rrrr"));
        delete m_window->findChild<QQuickItem *>(QStringLiteral("a"));
        auto *b = m_window->findChild<QQuickItem *>(QStringLiteral("b"));
        b->setVisible(false);
        QTest::qWait(150);
        b->setVisible(true);
        QTRY_COMPARE(m_window->grabWindow().pixelColor(220, 20), QColor(0, 0, 255));
    }
};

QTEST_MAIN(IconPicturesTest)
#include "icon_pictures_test.moc"
