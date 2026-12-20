// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later

// What the lock screen (tick-tock-shell) takes from here, as that build copies
// it: the dial as a clock, the field's additions, and which global theme is in use.

#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickView>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTest>

using namespace Qt::StringLiterals;

class LockScreenPartsTest : public QObject
{
    Q_OBJECT

    static std::unique_ptr<QQuickView> show(const QByteArray &qml)
    {
        auto view = std::make_unique<QQuickView>();
        view->engine()->addImportPath(QStringLiteral(QML_IMPORT_DIR));
        auto *component = new QQmlComponent(view->engine(), view.get());
        component->setData("import QtQuick\nimport \"dial\"\n" + qml, QUrl::fromLocalFile(QStringLiteral(PARTS "/Test.qml")));
        QObject *root = component->create();
        if (!root) {
            qWarning() << component->errors();
            return nullptr;
        }
        view->setContent(component->url(), component, root);
        view->show();
        view->requestActivate();
        return QTest::qWaitForWindowActive(view.get()) ? std::move(view) : nullptr;
    }
    static qreal angle(QQuickItem *dial, const QString &hand)
    {
        auto *item = dial->findChild<QQuickItem *>(hand);
        // From the centre to the far end of the hand, clockwise from 12.
        const QPointF end = item->mapToItem(dial, QPointF(item->width() / 2, item->width() / 2));
        return std::fmod(qRadiansToDegrees(std::atan2(end.x(), -end.y())) + 360, 360);
    }

private Q_SLOTS:
    void initTestCase() { QStandardPaths::setTestModeEnabled(true); }

    void theDialIsAClock_data()
    {
        QTest::addColumn<int>("time");
        QTest::addColumn<qreal>("hour");
        QTest::addColumn<qreal>("minute");
        QTest::newRow("midnight") << 0 << 0.0 << 0.0;
        QTest::newRow("10:10") << 610 << 305.0 << 60.0;
        QTest::newRow("15:45") << 945 << 112.5 << 270.0;
    }
    void theDialIsAClock()
    {
        QFETCH(int, time);
        QFETCH(qreal, hour);
        QFETCH(qreal, minute);
        for (const bool still : {false, true}) {
            auto view = show("Item { width: 400; height: 400; EmberDial { objectName: \"dial\"; x: 200; y: 200 } }");
            QVERIFY(view);
            auto *dial = view->rootObject()->findChild<QQuickItem *>(u"dial"_s);
            QVERIFY(!dial->findChild<QQuickItem *>(u"hourHand"_s)->isVisible()); // not a clock elsewhere
            dial->setProperty("still", still);
            dial->setProperty("time", time);
            QVERIFY(dial->findChild<QQuickItem *>(u"hourHand"_s)->isVisible());
            QVERIFY(dial->findChild<QQuickItem *>(u"hand"_s)->isVisible());
            QVERIFY(qAbs(angle(dial, u"hourHand"_s) - hour) < 0.01);
            QVERIFY(qAbs(angle(dial, u"hand"_s) - minute) < 0.01);
            // It draws nothing while nothing changes, in Ember Still either.
            QTest::qWait(300);
            QSignalSpy frames(view.get(), &QQuickWindow::frameSwapped);
            QTest::qWait(300);
            QCOMPARE(frames.count(), 0);
        }
    }

    void theField()
    {
        auto view = show(R"(LoginField { unit: 1; secret: true; button: true; revealable: true
            property int accepts: 0
            property bool asleep: true
            onAccepted: ++accepts
            onKeyPressed: event => { if (asleep && event.key === Qt.Key_Return) event.accepted = true; asleep = false; } })");
        QVERIFY(view);
        QQuickItem *field = view->rootObject();
        field->forceActiveFocus();
        QTest::keyClick(view.get(), Qt::Key_Return); // taken before the field has it
        QCOMPARE(field->property("accepts").toInt(), 0);
        QTest::keyClick(view.get(), 'a');
        QCOMPARE(field->property("text").toString(), u"a"_s);
        QTest::keyClick(view.get(), Qt::Key_Return);
        QCOMPARE(field->property("accepts").toInt(), 1);
        // The eye shows it, and forgets that with the text.
        const QPoint eye(440 - 68 - 22, 34);
        QTest::mouseClick(view.get(), Qt::LeftButton, {}, eye);
        QVERIFY(field->property("revealed").toBool());
        QMetaObject::invokeMethod(field, "release");
        QVERIFY(!view->activeFocusItem()->inherits("QQuickTextInput"));
        QMetaObject::invokeMethod(field, "focusText");
        QVERIFY(view->activeFocusItem()->inherits("QQuickTextInput"));
        field->setProperty("text", QString());
        QVERIFY(!field->property("revealed").toBool());
    }

    void theGlobalTheme_data()
    {
        QTest::addColumn<QString>("package");
        QTest::addColumn<bool>("ember");
        QTest::addColumn<bool>("still");
        QTest::newRow("Ember") << u"org.ticktock.ember.desktop"_s << true << false;
        QTest::newRow("Ember Still") << u"org.ticktock.ember.still.desktop"_s << true << true;
        QTest::newRow("Breeze Dark") << u"org.kde.breezedark.desktop"_s << false << false;
        QTest::newRow("like Ember") << u"org.ticktock.embers.desktop"_s << false << false;
        QTest::newRow("none") << QString() << false << false;
    }
    void theGlobalTheme()
    {
        if (!HAVE_KCONFIG)
            QSKIP("built without KConfig: it is always empty");
        QFETCH(QString, package);
        const QString path = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + u"/kdeglobals"_s;
        QVERIFY(QDir().mkpath(QFileInfo(path).path()));
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
        if (!package.isEmpty())
            file.write("[KDE]\nLookAndFeelPackage=" + package.toUtf8() + "\n");
        file.close();
        QQmlEngine engine;
        engine.addImportPath(QStringLiteral(QML_IMPORT_DIR));
        QQmlComponent component(&engine);
        component.setData("import QtQml\nimport org.ticktock.themes\nQtObject { property string id: GlobalTheme.packageId; property bool ember: GlobalTheme.ember; property bool still: GlobalTheme.emberStill }", QUrl());
        std::unique_ptr<QObject> object(component.create());
        QVERIFY2(object, qPrintable(component.errorString()));
        QCOMPARE(object->property("id").toString(), package);
        QTEST(object->property("ember").toBool(), "ember");
        QTEST(object->property("still").toBool(), "still");
        QVERIFY(file.remove());
    }
};

QTEST_MAIN(LockScreenPartsTest)
#include "lock_screen_parts_test.moc"
