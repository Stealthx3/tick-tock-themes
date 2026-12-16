// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later

// The boot splash's themes as installed, and boot-splash-name, which draws the
// system's name for them. Plymouth itself is not run here (docs/boot-splash.md
// says how to).

#include <QDir>
#include <QFile>
#include <QImage>
#include <QProcess>
#include <QRegularExpression>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;

namespace
{
constexpr int Changed = 0, Failed = 1, Usage = 2, Unchanged = 3;

struct Result {
    int code = -1;
    QString out, err;
};

// As a package's script runs it: without a display, session bus or home folder.
Result run(const QStringList &arguments)
{
    QProcess process;
    QProcessEnvironment environment;
    for (const QString &keep : {u"LD_LIBRARY_PATH"_s, u"QT_PLUGIN_PATH"_s, u"ASAN_OPTIONS"_s}) {
        if (qEnvironmentVariableIsSet(qPrintable(keep)))
            environment.insert(keep, qEnvironmentVariable(qPrintable(keep)));
    }
    environment.insert(u"PATH"_s, u"/usr/bin:/bin"_s);
    process.setProcessEnvironment(environment);
    process.start(QStringLiteral(BOOT_SPLASH_NAME), arguments);
    if (!process.waitForFinished(20000) || process.exitStatus() != QProcess::NormalExit)
        return {};
    return {process.exitCode(), QString::fromUtf8(process.readAllStandardOutput()), QString::fromUtf8(process.readAllStandardError())};
}

QByteArray contents(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

// The first and last column with something in them; empty without any.
std::pair<int, int> inked(const QImage &image)
{
    int left = -1, right = -1;
    for (int x = 0; x < image.width(); ++x) {
        for (int y = 0; y < image.height(); ++y) {
            if (qAlpha(image.pixel(x, y)) > 100) {
                left = left < 0 ? x : left;
                right = x;
                break;
            }
        }
    }
    return {left, right};
}
}

class BootSplashTest : public QObject
{
    Q_OBJECT

    QTemporaryDir m_dir;

    QString write(const QString &name, const QByteArray &text)
    {
        QFile file(m_dir.filePath(name));
        if (!file.open(QIODevice::WriteOnly) || file.write(text) != text.size())
            qFatal("cannot write %s", qPrintable(name));
        return file.fileName();
    }
    QString themes(const QString &name)
    {
        const QString path = m_dir.filePath(name);
        QDir().mkpath(path + u"/ember"_s);
        QDir().mkpath(path + u"/ember-still"_s);
        return path;
    }

private Q_SLOTS:
    void initTestCase() { QVERIFY(m_dir.isValid()); }

    void theNameIsTheSystems_data()
    {
        QTest::addColumn<QByteArray>("osRelease");
        QTest::addColumn<QString>("name");
        const QString linux_ = u"Linux"_s;
        QTest::newRow("quoted") << "ID=demo\nNAME=\"Demo OS\"\nVERSION=\"7\"\n"_ba << u"Demo OS"_s;
        QTest::newRow("plain") << "NAME=Demo\n"_ba << u"Demo"_s;
        QTest::newRow("single quotes") << "NAME='Demo $HOME \\x'\n"_ba << u"Demo $HOME \\x"_s;
        QTest::newRow("escaped") << "NAME=\"A \\\"B\\\" \\$C\"\n"_ba << u"A \"B\" $C"_s;
        QTest::newRow("no line end") << "NAME=\"Demo OS\""_ba << u"Demo OS"_s;
        QTest::newRow("the last one") << "NAME=One\nNAME=Two\n"_ba << u"Two"_s;
        QTest::newRow("not another key") << "PRETTY_NAME=\"Demo OS 7\"\n#NAME=Old\n"_ba << linux_;
        QTest::newRow("never run") << "NAME=\"$(touch " + m_dir.filePath(u"ran"_s).toUtf8() + ")\"\n" << u"$(touch "_s + m_dir.filePath(u"ran"_s) + u")"_s;
        QTest::newRow("control characters") << "NAME=\"De\x1b\x07mo\tOS \"\n"_ba << u"Demo OS"_s;
        QTest::newRow("turned around") << "NAME=\"\xe2\x80\xae" "Demo\"\n"_ba << u"Demo"_s;
        QTest::newRow("broken text") << "NAME=\"De\xff\xfemo\"\n"_ba << u"Demo"_s;
        QTest::newRow("accents") << "NAME=\"Démo\"\n"_ba << u"Démo"_s;
        QTest::newRow("empty") << "NAME=\"\"\n"_ba << linux_;
        QTest::newRow("nothing to read") << "NAME=\" -- \"\n"_ba << linux_;
        QTest::newRow("empty file") << ""_ba << linux_;
    }
    void theNameIsTheSystems()
    {
        QFETCH(QByteArray, osRelease);
        QFETCH(QString, name);
        const Result result = run({u"--os-release"_s, write(u"os"_s, osRelease), u"--name-file"_s, m_dir.filePath(u"none"_s), u"--print"_s});
        QCOMPARE(result.code, 0);
        QCOMPARE(result.out, name + u'\n');
        QVERIFY2(result.err.isEmpty(), qPrintable(result.err));
        QVERIFY(!QFile::exists(m_dir.filePath(u"ran"_s)));
    }

    void aNameSetByHandWins()
    {
        const QString os = write(u"os"_s, "NAME=Demo\n"_ba);
        const auto name = [&](const QByteArray &byHand) {
            return run({u"--os-release"_s, os, u"--name-file"_s, write(u"hand"_s, byHand), u"--print"_s}).out;
        };
        QCOMPARE(name("My Computer\nsecond line\n"_ba), u"My Computer\n"_s);
        QCOMPARE(name(""_ba), u"Demo\n"_s);
        QCOMPARE(name("\nsecond line\n"_ba), u"Demo\n"_s);
        // No such file, a folder: as if there were none.
        QCOMPARE(run({u"--os-release"_s, m_dir.path(), u"--name-file"_s, m_dir.path(), u"--print"_s}).out, u"Linux\n"_s);
    }

    void thePicturesAreDrawnOnce()
    {
        const QString output = themes(u"once"_s);
        const auto draw = [&](const QByteArray &osRelease) {
            return run({u"--os-release"_s, write(u"os"_s, osRelease), u"--name-file"_s, m_dir.filePath(u"none"_s), u"--output"_s, output});
        };
        Result result = draw("NAME=\"Demo OS\"\n"_ba);
        if (result.err.contains("no installed font"_L1))
            QSKIP("No font is installed here.");
        QVERIFY2(result.code == Changed && result.err.isEmpty(), qPrintable(result.err));
        for (const QString &theme : {u"ember"_s, u"ember-still"_s}) {
            // These two, and no temporary file left.
            QCOMPARE(QDir(output + u'/' + theme).entryList(QDir::Files | QDir::Hidden, QDir::Name), (QStringList{u"system-name.png"_s, u"system-name@2x.png"_s}));
            for (const int scale : {1, 2}) {
                const QString path = output + u'/' + theme + (scale == 1 ? u"/system-name.png"_s : u"/system-name@2x.png"_s);
                const QImage image(path);
                QCOMPARE(image.height(), 64 * scale);
                QCOMPARE(image.width() % 2, 0);
                // Its letters are in the middle, so the script can centre it.
                const auto [left, right] = inked(image);
                QVERIFY(left > 0);
                QVERIFY2(std::abs(left + right + 1 - image.width()) <= 6 * scale, qPrintable(u"%1 to %2 of %3"_s.arg(left).arg(right).arg(image.width())));
                QVERIFY(QFile::permissions(path).testFlags(QFile::ReadGroup | QFile::ReadOther));
            }
        }
        const QByteArray before = contents(output + u"/ember/system-name.png"_s);
        QCOMPARE(draw("NAME='Demo OS'\nVERSION=8\n"_ba).code, Unchanged);
        QCOMPARE(contents(output + u"/ember/system-name.png"_s), before);
        QCOMPARE(draw("NAME=Other\n"_ba).code, Changed);
        QVERIFY(contents(output + u"/ember/system-name.png"_s) != before);
        // One picture damaged: that counts as a change.
        QFile damaged(output + u"/ember-still/system-name@2x.png"_s);
        QVERIFY(damaged.resize(40));
        QCOMPARE(draw("NAME=Other\n"_ba).code, Changed);
        QCOMPARE(draw("NAME=Other\n"_ba).code, Unchanged);
    }

    void aLongNameIsMadeToFit()
    {
        int drawn = 0;
        const auto width = [&](const QByteArray &name) {
            // Each in folders of its own: in a wide font two long names are cut
            // to the same picture, and there would be nothing to change.
            const QString output = themes(u"long%1"_s.arg(++drawn));
            const Result result = run({u"--os-release"_s, write(u"os"_s, "NAME=\"" + name + "\"\n"), u"--name-file"_s, m_dir.filePath(u"none"_s), u"--output"_s, output});
            return result.code == Changed ? QImage(output + u"/ember/system-name.png"_s).width() : -1;
        };
        const int most = 900 + 2 * 8 + 2;
        if (width("Demo"_ba) < 0)
            QSKIP("No font is installed here.");
        const int shorter = width("Demo System "_ba.repeated(5));
        QVERIFY2(shorter > 600 && shorter <= most, qPrintable(QString::number(shorter)));
        const int cut = width("Demo System "_ba.repeated(12));
        QVERIFY2(cut > 800 && cut <= most, qPrintable(QString::number(cut)));
        const int word = width("M"_ba.repeated(5000));
        QVERIFY2(word > 800 && word <= most, qPrintable(QString::number(word)));
    }

    void errorsAreOneLine()
    {
        Result result = run({u"--output"_s, m_dir.filePath(u"nowhere"_s)});
        QCOMPARE(result.code, Failed);
        QCOMPARE(result.err.count(u'\n'), 1);
        result = run({u"--bogus"_s});
        QCOMPARE(result.code, Usage);
        QCOMPARE(result.err.count(u'\n'), 1);
        result = run({u"extra"_s});
        QCOMPARE(result.code, Usage);
        QCOMPARE(result.err.count(u'\n'), 1);
        QCOMPARE(run({u"--help"_s}).code, 0);
    }

    // Everything the script names is in the theme's own folder, which is all
    // the initramfs takes.
    void theThemesAreWhole()
    {
        const QDir installed(QStringLiteral(PLYMOUTH_THEMES));
        QByteArray scripts[2];
        for (const int still : {0, 1}) {
            const QString id = still ? u"ember-still"_s : u"ember"_s;
            const QDir theme(installed.filePath(id));
            const QByteArray about = contents(theme.filePath(id + u".plymouth"_s));
            QVERIFY(about.contains("ModuleName=script\n"));
            QVERIFY(about.contains(u"/plymouth/themes/%1/%1.script\n"_s.arg(id).toUtf8()));
            const QByteArray script = contents(theme.filePath(id + u".script"_s));
            QVERIFY(script.contains(still ? "REDUCED = 1;\n" : "REDUCED = 0;\n"));
            static const QRegularExpression unset(u"@[A-Z_]+@"_s), named(u"(?:Image|centred)\\(\"([a-z-]+)\""_s);
            QVERIFY(!unset.match(QString::fromUtf8(script)).hasMatch());
            QStringList pictures;
            for (const QRegularExpressionMatch &match : named.globalMatch(QString::fromUtf8(script)))
                pictures << match.captured(1);
            QVERIFY(pictures.size() >= 7);
            for (const QString &picture : std::as_const(pictures)) {
                if (picture == "system-name"_L1)
                    continue; // drawn when the package is set up
                const QImage once(theme.filePath(picture + u".png"_s)), twice(theme.filePath(picture + u"@2x.png"_s));
                QVERIFY2(!once.isNull() && !twice.isNull(), qPrintable(picture));
                QCOMPARE(twice.size(), once.size() * 2);
            }
            scripts[still] = script;
        }
        // One source: they differ in the one switch.
        QCOMPARE(scripts[0].replace("REDUCED = 0;", "REDUCED = 1;"), scripts[1]);
    }
};

QTEST_GUILESS_MAIN(BootSplashTest)

#include "boot_splash_test.moc"
