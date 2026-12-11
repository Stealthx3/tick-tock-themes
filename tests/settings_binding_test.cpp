// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// SettingBinding: one ticktockrc key as a control binding, through its owner's
// schema (docs/settings-map.md). Defaults, ranges and choices come from the
// schema; writes land in the owner's group; a key the schema lacks is never
// written.

#include <QDir>
#include <QFile>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QScopeGuard>
#include <QScopedPointer>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

class SettingBindingTest : public QObject
{
    Q_OBJECT

    QTemporaryDir m_config;
    QQmlEngine m_engine;

    QObject *binding(const QString &schema, const QString &group, const QString &key)
    {
        QQmlComponent c(&m_engine);
        c.setData(QStringLiteral("import QtQuick\nimport org.ticktock.themes\nSettingBinding { bindingId: \"test\"; schema: \"%1\"; group: \"%2\"; key: \"%3\" }")
                      .arg(schema, group, key)
                      .toUtf8(),
                  QUrl(QStringLiteral("file:///binding.qml")));
        QObject *o = c.create();
        if (!o)
            qWarning("%s", qPrintable(c.errorString()));
        return o;
    }
    QByteArray rc() const
    {
        QFile f(m_config.filePath(QStringLiteral("ticktockrc")));
        return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
    }

private Q_SLOTS:
    void initTestCase()
    {
        QVERIFY(m_config.isValid());
        qputenv("XDG_CONFIG_HOME", m_config.path().toLocal8Bit());
        m_engine.addImportPath(QStringLiteral(QML_IMPORT_DIR));
        QScopedPointer<QObject> probe(binding(QStringLiteral("ticktock-themes.kcfg"), QStringLiteral("Sound"), QStringLiteral("FeedbackVolume")));
        QVERIFY(probe);
        if (!probe->property("available").toBool())
            QSKIP("Built without KDE Frameworks' KConfig: settings are not read");
    }

    void aLevel()
    {
        QScopedPointer<QObject> b(binding(QStringLiteral("ticktock-themes.kcfg"), QStringLiteral("Sound"), QStringLiteral("FeedbackVolume")));
        QCOMPARE(b->property("type").toString(), QStringLiteral("Double"));
        QCOMPARE(b->property("value").toDouble(), 1.0); // the schema's default
        QCOMPARE(b->property("minimum").toDouble(), 0.0);
        QCOMPARE(b->property("maximum").toDouble(), 1.0);
        QCOMPARE(b->property("unit").toString(), QStringLiteral("%"));
        QVERIFY(!b->property("label").toString().isEmpty());
        QVERIFY(rc().isEmpty()); // reading writes nothing
        QMetaObject::invokeMethod(b.data(), "request", Q_ARG(double, 0.4));
        QCOMPARE(b->property("value").toDouble(), 0.4);
        QVERIFY2(rc().contains("[Sound]") && rc().contains("FeedbackVolume=0.4"), rc().constData());
        QMetaObject::invokeMethod(b.data(), "request", Q_ARG(double, 7.0)); // clamped
        QCOMPARE(b->property("value").toDouble(), 1.0);
    }

    void aChoice()
    {
        QScopedPointer<QObject> b(binding(QStringLiteral("ticktock-themes.kcfg"), QStringLiteral("Animation"), QStringLiteral("AllEffects")));
        QCOMPARE(b->property("choices").toStringList(),
                 QStringList({QStringLiteral("off"), QStringLiteral("faster"), QStringLiteral("fast"), QStringLiteral("standard"),
                              QStringLiteral("slow"), QStringLiteral("slower")}));
        QCOMPARE(b->property("currentChoice").toString(), QStringLiteral("standard"));
        QCOMPARE(b->property("value").toDouble(), 3.0);
        QMetaObject::invokeMethod(b.data(), "requestChoice", Q_ARG(QString, QStringLiteral("slow")));
        QCOMPARE(b->property("currentChoice").toString(), QStringLiteral("slow"));
        QVERIFY2(rc().contains("AllEffects=slow"), rc().constData());
        QMetaObject::invokeMethod(b.data(), "requestChoice", Q_ARG(QString, QStringLiteral("sideways"))); // not a choice
        QCOMPARE(b->property("currentChoice").toString(), QStringLiteral("slow"));
    }

    void aSwitchANumberAndASubgroup()
    {
        const QString schema = QStringLiteral(TEST_SCHEMA);
        QScopedPointer<QObject> on(binding(schema, QStringLiteral("Example"), QStringLiteral("Enabled")));
        QVERIFY(on->property("available").toBool());
        QCOMPARE(on->property("value").toDouble(), 0.0);
        QMetaObject::invokeMethod(on.data(), "requestSwitch", Q_ARG(bool, true));
        QVERIFY(on->property("toggled").toBool());
        QVERIFY2(rc().contains("Enabled=true"), rc().constData());

        QScopedPointer<QObject> count(binding(schema, QStringLiteral("Example"), QStringLiteral("Count")));
        QCOMPARE(count->property("minimum").toDouble(), 1.0);
        QCOMPARE(count->property("maximum").toDouble(), 9.0);
        QCOMPARE(count->property("value").toDouble(), 5.0);
        QMetaObject::invokeMethod(count.data(), "request", Q_ARG(double, 7.4));
        QVERIFY2(rc().contains("Count=7"), rc().constData());

        QScopedPointer<QObject> zoom(binding(schema, QStringLiteral("Example][Zoom"), QStringLiteral("home")));
        QVERIFY(zoom->property("available").toBool());
        QCOMPARE(zoom->property("maximum").toDouble(), 3.0);
        QMetaObject::invokeMethod(zoom.data(), "request", Q_ARG(double, 2.0));
        QVERIFY2(rc().contains("[Example][Zoom]") && rc().contains("home=2"), rc().constData());
    }

    // A value written to the file with no ConfigChanged reaches an open
    // binding: kwriteconfig6 --notify exits before its asynchronous signal
    // goes out (tick-tock-table#117), and an editor sends none.
    void aChangeWithoutNotifyLands()
    {
        QScopedPointer<QObject> b(binding(QStringLiteral("ticktock-themes.kcfg"), QStringLiteral("Sound"), QStringLiteral("AmbianceVolume")));
        QVERIFY(b->property("available").toBool());
        const QString path = m_config.filePath(QStringLiteral("ticktockrc"));
        const QByteArray before = rc();
        auto restore = qScopeGuard([&] {
            QFile f(path);
            if (f.open(QIODevice::WriteOnly))
                f.write(before);
        });
        QByteArray text = before;
        text.append("\n[Sound]\nAmbianceVolume=0.3\n");
        {
            QFile f(path);
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write(text);
        }
        QTRY_COMPARE(b->property("value").toDouble(), 0.3);
    }

    void onlyWhatTheSchemaHas()
    {
        const QByteArray before = rc();
        QScopedPointer<QObject> b(binding(QStringLiteral("ticktock-themes.kcfg"), QStringLiteral("Sound"), QStringLiteral("NoSuchKey")));
        QVERIFY(!b->property("available").toBool());
        QMetaObject::invokeMethod(b.data(), "request", Q_ARG(double, 1.0));
        QScopedPointer<QObject> path(binding(QStringLiteral("../ticktock-themes.kcfg"), QStringLiteral("Sound"), QStringLiteral("FeedbackVolume")));
        QVERIFY(!path->property("available").toBool()); // a relative path is not a schema name
        QCOMPARE(rc(), before);
    }
};

QTEST_MAIN(SettingBindingTest)
#include "settings_binding_test.moc"
