// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// Themes' settings schema in ticktockrc, read at run time with KConfigLoader,
// as the settings pies read every component's installed .kcfg
// (docs/settings-conventions.md, docs/settings-map.md).

#include <KConfigLoader>
#include <KCoreConfigSkeleton>
#include <KSharedConfig>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>

class SettingsSchemaTest : public QObject
{
    Q_OBJECT

    QTemporaryDir m_dir;

    static KConfigSkeletonItem *item(KConfigLoader &loader, const QString &group, const QString &key)
    {
        for (KConfigSkeletonItem *i : loader.items()) {
            if (i->group() == group && i->key() == key)
                return i;
        }
        return nullptr;
    }

private Q_SLOTS:
    void defaults()
    {
        QFile schema(QStringLiteral(THEMES_KCFG)); // KConfigLoader opens it
        QVERIFY(schema.exists());
        KSharedConfigPtr rc = KSharedConfig::openConfig(m_dir.filePath(QStringLiteral("ticktockrc")), KConfig::SimpleConfig);
        KConfigLoader loader(rc, &schema);

        KConfigSkeletonItem *source = item(loader, QStringLiteral("Theme"), QStringLiteral("Source"));
        QVERIFY(source);
        auto *sourceEnum = dynamic_cast<KCoreConfigSkeleton::ItemEnum *>(source);
        QVERIFY(sourceEnum);
        QCOMPARE(sourceEnum->choices().at(sourceEnum->value()).name, QStringLiteral("ticktock"));

        auto *speed = dynamic_cast<KCoreConfigSkeleton::ItemEnum *>(item(loader, QStringLiteral("Animation"), QStringLiteral("AllEffects")));
        QVERIFY(speed);
        QStringList steps;
        for (const auto &c : speed->choices())
            steps << c.name;
        QCOMPARE(steps, QStringList({QStringLiteral("off"), QStringLiteral("faster"), QStringLiteral("fast"), QStringLiteral("standard"),
                                     QStringLiteral("slow"), QStringLiteral("slower")}));
        QCOMPARE(speed->choices().at(speed->value()).name, QStringLiteral("standard"));

        KConfigSkeletonItem *feedback = item(loader, QStringLiteral("Sound"), QStringLiteral("FeedbackVolume"));
        QVERIFY(feedback);
        QCOMPARE(feedback->property().toDouble(), 1.0);
    }

    void levelsAreKeysInSound()
    {
        QFile schema(QStringLiteral(THEMES_KCFG)); // KConfigLoader opens it
        QVERIFY(schema.exists());
        const QString path = m_dir.filePath(QStringLiteral("levels-rc"));
        KSharedConfigPtr rc = KSharedConfig::openConfig(path, KConfig::SimpleConfig);
        KConfigLoader loader(rc, &schema);
        KConfigSkeletonItem *aim = nullptr;
        for (KConfigSkeletonItem *i : loader.items()) {
            if (i->group() == QLatin1String("Sound") && i->key() == QLatin1String("AimLevel"))
                aim = i;
        }
        QVERIFY2(aim, "no level for the aim tick");
        aim->setProperty(0.5);
        QVERIFY(loader.save());
        QFile written(path);
        QVERIFY(written.open(QIODevice::ReadOnly));
        const QByteArray text = written.readAll();
        QVERIFY2(text.contains("[Sound]") && text.contains("AimLevel=0.5"), text.constData());
    }
};

QTEST_GUILESS_MAIN(SettingsSchemaTest)
#include "settings_schema_test.moc"
