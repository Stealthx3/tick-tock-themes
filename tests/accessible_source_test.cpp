// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// Every control in the settings pages names itself in the QML source
// (`Accessible.name`), and every page names itself. Newer Qt and Kirigami
// infer a name from a control's text; the older ones (Plasma 6.3 on
// Debian 13) do not, so the runtime audit (accessible_audit.h) cannot tell
// there. This reads the sources instead: the same on every platform.

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QTest>

class AccessibleSourceTest : public QObject
{
    Q_OBJECT

    /// The block's own lines: nested blocks removed.
    static QString ownLevel(const QString &body)
    {
        QString out;
        int depth = 0;
        for (const QChar c : body) {
            if (c == QLatin1Char('{'))
                ++depth;
            if (depth == 0)
                out += c;
            if (c == QLatin1Char('}'))
                --depth;
        }
        return out;
    }

private Q_SLOTS:
    void everyControlAndPageIsNamed()
    {
        // Also as a property's value (`delegate: QQC2.CheckBox {`) and on one line.
        const QRegularExpression control(QStringLiteral(
            "^[ \\t]*(?:[\\w.]+: )?(?:QQC2\\.)?(?:Button|ToolButton|CheckBox|RadioButton|Switch|ComboBox|Slider|TextField|TabButton|SpinBox|SliceButton|TimeField|Dial|SpeedBox) \\{"),
                                         QRegularExpression::MultilineOption);
        const QRegularExpression page(QStringLiteral("^(?:KCM\\.SimpleKCM|ColumnLayout) \\{[ \\t]*$"), QRegularExpression::MultilineOption);
        const QRegularExpression levelSlider(QStringLiteral("^[ \\t]*(?:delegate: )?LevelSlider \\{[ \\t]*$"), QRegularExpression::MultilineOption);
        const QRegularExpression stateText(QStringLiteral("^[ \\t]*text: checked \\?"), QRegularExpression::MultilineOption);
        QStringList problems;
        int controls = 0, pages = 0;
        QDirIterator it(QStringLiteral(KCMS_DIR), {QStringLiteral("*.qml")}, QDir::Files, QDirIterator::Subdirectories);
        while (it.hasNext()) {
            const QString path = it.next();
            QFile f(path);
            QVERIFY(f.open(QIODevice::ReadOnly));
            const QString s = QString::fromUtf8(f.readAll());
            auto blockAfter = [&](int open) {
                int depth = 0;
                for (int j = open; j < s.size(); ++j) {
                    if (s[j] == QLatin1Char('{'))
                        ++depth;
                    else if (s[j] == QLatin1Char('}') && --depth == 0)
                        return s.mid(open + 1, j - open - 1);
                }
                return QString();
            };
            for (auto it2 = control.globalMatch(s); it2.hasNext();) {
                const auto m = it2.next();
                ++controls;
                const QString own = ownLevel(blockAfter(s.indexOf(QLatin1Char('{'), m.capturedStart())));
                const int line = s.left(m.capturedStart()).count(QLatin1Char('\n')) + 1;
                if (!own.contains(QLatin1String("Accessible.name")) && !own.contains(QLatin1String("Accessible.ignored")))
                    problems << QStringLiteral("%1:%2 control without Accessible.name").arg(QFileInfo(path).fileName()).arg(line);
                // A name that is the control's state ("On", "Off") says
                // nothing of what it switches (audit TH-15).
                if (own.contains(QLatin1String("Accessible.name: text")) && stateText.match(own).hasMatch())
                    problems << QStringLiteral("%1:%2 named by its state (text depends on checked)").arg(QFileInfo(path).fileName()).arg(line);
            }
            // The Look page's level rows: the inner slider is named by the
            // row's `label`, which every use must set (audit TH-14).
            for (auto it2 = levelSlider.globalMatch(s); it2.hasNext();) {
                const auto m = it2.next();
                ++controls;
                const QString own = ownLevel(blockAfter(s.indexOf(QLatin1Char('{'), m.capturedStart())));
                if (!QRegularExpression(QStringLiteral("^[ \\t]*label:"), QRegularExpression::MultilineOption).match(own).hasMatch())
                    problems << QStringLiteral("%1:%2 LevelSlider without label (its slider's name)").arg(QFileInfo(path).fileName()).arg(s.left(m.capturedStart()).count(QLatin1Char('\n')) + 1);
            }
            for (auto it2 = page.globalMatch(s); it2.hasNext();) {
                const auto m = it2.next();
                ++pages;
                const QString own = ownLevel(blockAfter(s.indexOf(QLatin1Char('{'), m.capturedStart())));
                if (!own.contains(QLatin1String("Accessible.name")))
                    problems << QStringLiteral("%1: the page root has no Accessible.name").arg(QFileInfo(path).fileName());
            }
        }
        QVERIFY2(controls > 30 && pages >= 5, qPrintable(QStringLiteral("found %1 controls, %2 pages: the scan is broken").arg(controls).arg(pages)));
        QVERIFY2(problems.isEmpty(), qPrintable(problems.join(QLatin1Char('\n'))));
    }
};

QTEST_APPLESS_MAIN(AccessibleSourceTest)
#include "accessible_source_test.moc"
