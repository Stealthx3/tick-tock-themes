// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// Ember's glyphs, one source and three sets (docs/icons.md): every glyph the
// artbook's icon set draws (edition 5.17, icons/artbook-ed517.json) is a tt-
// file; the icon theme org.ticktock.ember has every tt- glyph, the same
// drawing, and its freedesktop names lead to them (icons/freedesktop.txt); the
// Plasma style's icons carry the same drawings (icons/plasma-style.txt). A
// glyph in one set and not another fails here.

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QIcon>
#include <QImage>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPainter>
#include <QRegularExpression>
#include <QSettings>
#include <QSvgRenderer>
#include <QTest>

using namespace Qt::StringLiterals;

namespace
{
QByteArray read(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

/// The lines of an icons/ list, split at tabs, without comments.
QList<QStringList> list(const QString &name)
{
    QList<QStringList> rows;
    const QStringList lines = QString::fromUtf8(read(QStringLiteral(SOURCE_DIR) + u"/icons/"_s + name)).split(u'\n');
    for (const QString &line : lines) {
        if (!line.isEmpty() && !line.startsWith(u'#')) {
            rows << line.split(u'\t');
        }
    }
    return rows;
}

/// A glyph's drawing, whatever its color: what is inside its outer element.
QString drawing(const QByteArray &svg)
{
    QString text = QString::fromUtf8(svg);
    text.replace(u"#000000"_s, u"currentColor"_s);
    const qsizetype start = text.indexOf(u"stroke-linejoin=\"round\">"_s);
    if (start < 0) {
        return {};
    }
    // The icon theme's and the style's wrap it in a group of the text color.
    const bool wrapped = text.lastIndexOf(u"class=\"ColorScheme-Text\""_s, start) >= 0;
    text = text.mid(start + 24);
    text.remove(QRegularExpression(u"\\s*</svg>\\s*$"_s));
    if (wrapped) {
        text.remove(QRegularExpression(u"\\s*</g>\\s*$"_s));
    }
    return text.trimmed();
}

/// Its pixels at 48 by 48, in one color.
QImage ink(const QIcon &icon)
{
    QImage image = icon.pixmap(48, 48).toImage().convertToFormat(QImage::Format_ARGB32);
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            image.setPixel(x, y, qAlpha(image.pixel(x, y)) > 100 ? 0xff000000 : 0);
        }
    }
    return image;
}
} // namespace

class GlyphParityTest : public QObject
{
    Q_OBJECT

    const QString m_glyphs = QStringLiteral(SOURCE_DIR) + u"/icons/hicolor/scalable/actions/"_s;
    const QString m_theme = QStringLiteral(ICONS_DIR) + u"/org.ticktock.ember/"_s;

    QStringList glyphKeys() const
    {
        QStringList keys;
        const QStringList files = QDir(m_glyphs).entryList({u"tt-*.svg"_s}, QDir::Files);
        for (const QString &file : files) {
            keys << file.mid(3).chopped(4);
        }
        return keys;
    }

private Q_SLOTS:
    // Every label of the artbook's icon set names a glyph Ember has.
    void everyArtbookGlyphIsInEmber()
    {
        const QJsonObject book = QJsonDocument::fromJson(read(QStringLiteral(SOURCE_DIR) + u"/icons/artbook-ed517.json"_s)).object();
        const QJsonArray inventory = book.value(u"inventory"_s).toArray();
        QVERIFY2(inventory.size() >= 187, "the icon pages draw 187 slices");
        QSet<QString> keys;
        QStringList missing;
        QJsonArray rows = inventory;
        for (const QJsonValue &plate : book.value(u"plates"_s).toArray()) {
            rows.append(plate);
        }
        for (const QJsonValue &row : std::as_const(rows)) {
            const QJsonArray r = row.toArray();
            const QString key = r.at(2).toString();
            keys << key;
            for (const QString &file : QStringList{m_glyphs + u"tt-"_s + key + u".svg"_s, QStringLiteral(ICONS_DIR) + u"/hicolor/scalable/actions/tt-"_s + key + u".svg"_s}) {
                if (!QFile::exists(file)) {
                    missing << u"%1 (p. %2): %3"_s.arg(r.at(0).toString()).arg(r.at(1).toInt()).arg(file);
                }
            }
        }
        QVERIFY2(missing.isEmpty(), qPrintable(missing.join(u"; "_s)));
        // Each glyph drawn for 5.17 is in the inventory, and its file is that drawing.
        const QJsonObject drawn = book.value(u"drawn"_s).toObject();
        QVERIFY(drawn.size() > 0);
        for (auto it = drawn.begin(); it != drawn.end(); ++it) {
            QVERIFY2(keys.contains(it.key()), qPrintable(it.key()));
            QCOMPARE(drawing(read(m_glyphs + u"tt-"_s + it.key() + u".svg"_s)), it.value().toObject().value(u"body"_s).toString());
        }
    }

    // The icon theme has every tt- glyph, the same drawing in the text color,
    // and no glyph the tt- set lacks.
    void theIconThemeHasTheSameGlyphs()
    {
        const QStringList keys = glyphKeys();
        QVERIFY(keys.size() > 150);
        QStringList themed;
        const QStringList files = QDir(m_theme + u"glyphs"_s).entryList({u"tt-*.svg"_s}, QDir::Files);
        for (const QString &file : files) {
            themed << file.mid(3).chopped(4);
        }
        QCOMPARE(themed, keys);
        for (const QString &key : keys) {
            const QByteArray svg = read(m_theme + u"glyphs/tt-"_s + key + u".svg"_s);
            QVERIFY2(svg.contains("ColorScheme-Text"), qPrintable(key));
            QCOMPARE(drawing(svg), drawing(read(m_glyphs + u"tt-"_s + key + u".svg"_s)));
            // Under its own name too, so that Plasma and the settings pages
            // draw it in the text color, not hicolor's black.
            const QFileInfo named(m_theme + u"actions/scalable/tt-"_s + key + u".svg"_s);
            QVERIFY2(named.isSymLink(), qPrintable(named.filePath()));
            QCOMPARE(named.canonicalFilePath(), QFileInfo(m_theme + u"glyphs/tt-"_s + key + u".svg"_s).canonicalFilePath());
        }
    }

    // Each freedesktop name is a link to its glyph, in a folder index.theme
    // lists; no name twice, and none an app's (icons/ember-apps/aliases.txt).
    void theFreedesktopNamesLeadToTheGlyphs()
    {
        QSet<QString> appNames;
        for (const QStringList &row : list(u"ember-apps/aliases.txt"_s)) {
            appNames << QFileInfo(row.at(0)).fileName();
        }
        const QSettings index(m_theme + u"index.theme"_s, QSettings::IniFormat);
        const QStringList folders = index.value(u"Icon Theme/Directories"_s).toStringList();
        QSet<QString> seen;
        const QList<QStringList> rows = list(u"freedesktop.txt"_s);
        QVERIFY(rows.size() > 80);
        for (const QStringList &row : rows) {
            QCOMPARE(row.size(), 2);
            const QFileInfo file(m_theme + row.at(0) + u".svg"_s);
            const QString name = file.completeBaseName();
            QVERIFY2(!seen.contains(name), qPrintable(name + u" is named twice"_s));
            seen << name;
            QVERIFY2(!appNames.contains(name), qPrintable(name + u" is an app's"_s));
            QVERIFY2(folders.contains(QFileInfo(row.at(0)).path()), qPrintable(row.at(0)));
            QVERIFY2(file.isSymLink(), qPrintable(file.filePath()));
            QCOMPARE(QFileInfo(file.symLinkTarget()).canonicalFilePath(), QFileInfo(m_theme + u"glyphs/tt-"_s + row.at(1) + u".svg"_s).canonicalFilePath());
        }
    }

    // As Plasma and apps look them up: Ember's icon theme draws its glyph for
    // the name, over Breeze's.
    void appsFindTheGlyphsByName()
    {
        QIcon::setThemeSearchPaths({QStringLiteral(ICONS_DIR)});
        QIcon::setThemeName(u"org.ticktock.ember"_s);
        for (const QStringList &row : list(u"freedesktop.txt"_s)) {
            const QString name = QFileInfo(row.at(0)).completeBaseName();
            const QIcon byName = QIcon::fromTheme(name);
            QVERIFY2(!byName.isNull(), qPrintable(name));
            QCOMPARE(ink(byName), ink(QIcon(m_theme + u"glyphs/tt-"_s + row.at(1) + u".svg"_s)));
        }
    }

    // KDE looks in one icon theme at a time and drops a name's last parts until
    // something there matches, so Ember's `folder` would answer for Breeze's
    // `folder-red`. Ember links to Breeze's own file for each such name
    // (icons/breeze-names.txt, tools/update-breeze-names.py).
    void noNameOfEmberHidesBreezes()
    {
        QSet<QString> own;
        for (const QString &file : {u"freedesktop.txt"_s, u"ember-apps/aliases.txt"_s}) {
            for (const QStringList &row : list(file)) {
                own << row.at(0).section(u'/', -1);
            }
        }
        const QSettings index(m_theme + u"index.theme"_s, QSettings::IniFormat);
        const QStringList folders = index.value(u"Icon Theme/Directories"_s).toStringList();
        QSet<QString> kept;
        for (const QStringList &row : list(u"breeze-names.txt"_s)) {
            const QString name = row.at(0).section(u'/', -1);
            kept << name;
            QVERIFY2(!own.contains(name), qPrintable(name + u" is Ember's own: run tools/update-breeze-names.py"_s));
            QVERIFY2(folders.contains(u"breeze/"_s + row.at(0).section(u'/', 0, 1)), qPrintable(row.at(0)));
            const QFileInfo link(m_theme + u"breeze/"_s + row.at(0) + u".svg"_s);
            QVERIFY2(link.isSymLink(), qPrintable(link.filePath()));
            QVERIFY2(link.symLinkTarget().endsWith(u"/breeze/"_s + row.at(0) + u".svg"_s), qPrintable(link.symLinkTarget()));
        }
        for (const QString &name : {u"folder-red"_s, u"folder-documents"_s, u"edit-find-replace"_s, u"configure-shortcuts"_s, u"network-wireless-20"_s,
                                    u"preferences-system-power-management"_s}) {
            QVERIFY2(kept.contains(name), qPrintable(name));
        }
        // Ember's folders come first: where both have a name, Ember's wins.
        for (qsizetype i = 1; i < folders.size(); ++i) {
            QVERIFY2(!folders.at(i - 1).startsWith(u"breeze/"_s) || folders.at(i).startsWith(u"breeze/"_s), qPrintable(folders.at(i)));
        }

        // Against the Breeze installed here, if there is one. A newer Breeze may
        // add a few names; more than that is a list nobody renewed.
        const QDir breeze(QStringLiteral("/usr/share/icons/breeze/actions/22"));
        QStringList hidden;
        for (const QString &file : breeze.entryList({u"*.svg"_s}, QDir::Files)) {
            const QString name = file.chopped(4);
            if (own.contains(name) || kept.contains(name) || name.endsWith(u"-symbolic"_s) || name.endsWith(u"-symbolic-rtl"_s)) {
                continue;
            }
            for (QString shorter = name; shorter.contains(u'-');) {
                shorter.truncate(shorter.lastIndexOf(u'-'));
                if (own.contains(shorter)) {
                    hidden << name;
                    break;
                }
            }
        }
        if (!hidden.isEmpty()) {
            qWarning().noquote() << "hidden behind a shorter name of Ember's (run tools/update-breeze-names.py):" << hidden.join(u", "_s);
        }
        QVERIFY(hidden.size() <= 5);
    }

    // The Plasma style's icons: each element is there with its glyph's drawing.
    void thePlasmaStyleHasTheSameGlyphs()
    {
        const QString style = QStringLiteral(STYLE_DIR) + u"/icons/"_s;
        if (!QFileInfo::exists(QStringLiteral(STYLE_DIR))) {
            QSKIP("The Plasma style is built with the host layer");
        }
        const QList<QStringList> rows = list(u"plasma-style.txt"_s);
        QVERIFY(rows.size() > 10);
        for (const QStringList &row : rows) {
            QCOMPARE(row.size(), 3);
            const QString file = style + row.at(0) + u".svg"_s;
            QSvgRenderer svg(file);
            QVERIFY2(svg.isValid(), qPrintable(file));
            QVERIFY2(svg.elementExists(row.at(1)), qPrintable(row.at(1)));
            QCOMPARE(svg.boundsOnElement(row.at(1)).size(), QSizeF(24, 24));
            const QString glyph = drawing(read(m_glyphs + u"tt-"_s + row.at(2) + u".svg"_s));
            QVERIFY2(QString::fromUtf8(read(file)).contains(u"<g id=\"%1\""_s.arg(row.at(1))), qPrintable(row.at(1)));
            QVERIFY2(QString::fromUtf8(read(file)).contains(glyph), qPrintable(row.at(1)));
        }
    }
};

QTEST_MAIN(GlyphParityTest)
#include "glyph_parity_test.moc"
