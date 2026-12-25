// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later

// Draws the name of the system for the boot splash, as Plymouth's scripts can
// not read files and the initramfs need not have the font: system-name.png and
// system-name@2x.png in the folders of both themes. The package runs it when it
// is set up and when the name changes; docs/boot-splash.md has its use.
//
// It runs as root with no display, session bus or home folder, so it reads its
// two small files as data only, and says what went wrong in one line.

#include <QCommandLineParser>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGlyphRun>
#include <QGuiApplication>
#include <QImage>
#include <QPainter>
#include <QRawFont>
#include <QSaveFile>
#include <QTextBoundaryFinder>
#include <QTextLayout>

#include <cstdio>
#include <cstdlib>

namespace
{
enum Exit { Changed = 0, Failed = 1, Usage = 2, Unchanged = 3 };

constexpr qint64 MostBytes = 64 * 1024; // of a file
constexpr qsizetype MostCharacters = 200; // of a name; what does not fit is cut later

const char usage[] =
    "Usage: boot-splash-name [--os-release FILE] [--name-file FILE] [--output DIR] [--print]\n"
    "\n"
    "Draws this system's name for the Ember boot splash, into the themes' folders.\n"
    "The name is the first line of the name file, else NAME in os-release, else \"Linux\".\n"
    "\n"
    "  --os-release FILE  instead of /etc/os-release and /usr/lib/os-release\n"
    "  --name-file FILE   instead of /etc/tick-tock/boot-splash-name\n"
    "  --output DIR       the folder that holds ember and ember-still,\n"
    "                     instead of " THEMES_DIR "\n"
    "  --print            print the name and draw nothing\n"
    "\n"
    "Exit status: 0 pictures changed, 3 nothing to change, anything else an error.\n";

int fail(const QString &what, int code = Failed)
{
    std::fprintf(stderr, "boot-splash-name: %s\n", qPrintable(what.simplified()));
    return code;
}

// Qt's own messages would be more than the one line; a fatal one is the error.
void quiet(QtMsgType type, const QMessageLogContext &, const QString &message)
{
    if (type == QtFatalMsg)
        std::_Exit(fail(message));
}

QString readText(const QString &path)
{
    const QFileInfo info(path);
    QFile file(path);
    // A regular file: not a pipe that never ends.
    if (!info.isFile() || !file.open(QIODevice::ReadOnly))
        return {};
    return QString::fromUtf8(file.read(MostBytes));
}

// One line of plain text, or nothing when there is no letter or digit in it.
QString cleaned(const QString &raw)
{
    QString out;
    bool readable = false;
    qsizetype count = 0;
    for (const char32_t c : raw.toUcs4()) {
        if (count == MostCharacters)
            break;
        if (QChar::isSpace(c)) {
            out += u' ';
            ++count;
            continue;
        }
        switch (QChar::category(c)) {
        case QChar::Other_Format:
            // Direction overrides and the like; some scripts need the joiners.
            if (c != 0x200c && c != 0x200d)
                continue;
            break;
        case QChar::Other_Control:
        case QChar::Other_Surrogate:
        case QChar::Other_PrivateUse:
        case QChar::Other_NotAssigned:
            continue;
        default:
            break;
        }
        if (c == QChar::ReplacementCharacter)
            continue;
        readable = readable || QChar::isLetterOrNumber(c);
        out += QChar::fromUcs4(c);
        ++count;
    }
    return readable ? out.simplified() : QString();
}

// A value as os-release(5) writes it: shell quoting, and nothing else of the
// shell.
QString unquoted(QStringView value)
{
    value = value.trimmed();
    QString out;
    QChar quote;
    for (qsizetype i = 0; i < value.size(); ++i) {
        const QChar c = value[i];
        if (quote == u'\'') {
            if (c == quote)
                quote = {};
            else
                out += c;
        } else if (c == u'\\' && i + 1 < value.size()) {
            const QChar next = value[++i];
            if (!quote.isNull() && !QStringView(u"\"\\$`").contains(next))
                out += c;
            out += next;
        } else if (c == quote && !quote.isNull()) {
            quote = {};
        } else if (quote.isNull() && (c == u'"' || c == u'\'')) {
            quote = c;
        } else if (quote.isNull() && c.isSpace()) {
            break; // the end of the value
        } else {
            out += c;
        }
    }
    return out;
}

QString osReleaseName(const QString &path)
{
    const QString text = readText(path);
    QString name;
    for (QStringView line : QStringView(text).split(u'\n')) {
        line = line.trimmed();
        if (line.startsWith(u"NAME="))
            name = cleaned(unquoted(line.mid(5))); // the last one counts
    }
    return name;
}

QString systemName(const QString &nameFile, const QStringList &osReleases)
{
    const QString byHand = readText(nameFile);
    QString name = cleaned(byHand.section(u'\n', 0, 0));
    for (const QString &path : osReleases) {
        if (!name.isEmpty())
            break;
        name = osReleaseName(path);
    }
    return name.isEmpty() ? QStringLiteral("Linux") : name;
}

class Line
{
public:
    Line(const QString &text, qreal size, qreal scale)
        : m_layout(text, font(size, scale))
        , m_spacing(m_layout.font().letterSpacing())
    {
        QTextOption option;
        option.setWrapMode(QTextOption::NoWrap);
        m_layout.setTextOption(option);
        m_layout.setCacheEnabled(true);
        m_layout.beginLayout();
        m_line = m_layout.createLine();
        m_line.setLineWidth(1e6);
        m_layout.endLayout();
    }
    // Without the space after the last letter.
    qreal width() const { return m_line.naturalTextWidth() - m_spacing; }
    bool hasEveryGlyph() const
    {
        const QList<QGlyphRun> runs = m_layout.glyphRuns();
        for (const QGlyphRun &run : runs) {
            // Without any font Qt draws boxes, in one that has no name.
            if (run.glyphIndexes().contains(0) || run.rawFont().familyName().isEmpty())
                return false;
        }
        return !runs.isEmpty();
    }
    void draw(QPainter *painter, qreal left, qreal baseline) const
    {
        m_layout.draw(painter, QPointF(left - m_line.naturalTextRect().left(), baseline - m_line.ascent() - m_line.y()));
    }

private:
    static QFont font(qreal size, qreal scale)
    {
        // Sora Light, Ember's display face (artbook 5.20 p. 33: the boot
        // name), as the Plasma splash's word; else Inter Light, else the
        // system's own font. By style name: fonts-sora's weights are wrong
        // (docs/fonts.md), and Inter's Light face has the same name.
        QFont font;
        font.setFamilies({QStringLiteral("Sora"), QStringLiteral("Inter")});
        font.setStyleName(QStringLiteral("Light"));
        font.setPixelSize(qRound(size * scale));
        font.setWeight(QFont::Light);
        font.setLetterSpacing(QFont::AbsoluteSpacing, NAME_SPACING * scale * size / NAME_SIZE);
        font.setHintingPreference(QFont::PreferNoHinting);
        font.setStyleStrategy(QFont::StyleStrategy(QFont::PreferAntialias | QFont::NoSubpixelAntialias));
        return font;
    }

    QTextLayout m_layout;
    QTextLine m_line;
    qreal m_spacing;
};

// The name as it is drawn at 1x and 2x: its size, and what of it fits.
struct Fitted {
    QString text;
    qreal size = NAME_SIZE;
};

Fitted fitted(const QString &name)
{
    const auto fits = [](const QString &text, qreal size) {
        return Line(text, size, 1).width() <= NAME_WIDTH && Line(text, size, 2).width() <= 2 * NAME_WIDTH;
    };
    for (int size = NAME_SIZE; size >= NAME_LEAST; --size) {
        if (fits(name, size))
            return {name, qreal(size)};
    }
    // Between characters as a reader counts them, never inside one.
    QTextBoundaryFinder finder(QTextBoundaryFinder::Grapheme, name);
    finder.toEnd();
    QString text;
    do {
        const qsizetype at = finder.toPreviousBoundary();
        text = name.left(qMax<qsizetype>(at, 0)).trimmed() + u'\u2026';
    } while (finder.position() > 0 && !fits(text, NAME_LEAST));
    return {text, qreal(NAME_LEAST)};
}

QImage drawn(const Fitted &name, int scale)
{
    const Line line(name.text, name.size, scale);
    // As wide as the letters and some room for what leans out, an even number
    // so that its middle is a whole pixel.
    const int room = 8 * scale;
    const int half = qCeil(line.width() / 2) + room;
    QImage image(2 * half, NAME_HEIGHT * scale, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    QPainter painter(&image);
    painter.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);
    painter.setPen(QColor::fromRgb(NAME_COLOR));
    line.draw(&painter, half - line.width() / 2, NAME_BASELINE * scale);
    painter.end();
    return image.convertToFormat(QImage::Format_ARGB32);
}

bool isBlank(const QImage &image)
{
    for (int y = 0; y < image.height(); ++y) {
        const QRgb *row = reinterpret_cast<const QRgb *>(image.constScanLine(y));
        for (int x = 0; x < image.width(); ++x) {
            if (qAlpha(row[x]) > 0)
                return false;
        }
    }
    return true;
}
}

int main(int argc, char **argv)
{
    qInstallMessageHandler(quiet);

    QStringList arguments;
    for (int i = 0; i < argc; ++i)
        arguments << QString::fromLocal8Bit(argv[i]);
    QCommandLineParser parser;
    const QCommandLineOption osRelease(QStringLiteral("os-release"), {}, QStringLiteral("file"));
    const QCommandLineOption nameFile(QStringLiteral("name-file"), {}, QStringLiteral("file"), QStringLiteral("/etc/tick-tock/boot-splash-name"));
    const QCommandLineOption output(QStringLiteral("output"), {}, QStringLiteral("folder"), QStringLiteral(THEMES_DIR));
    const QCommandLineOption print(QStringLiteral("print"));
    const QCommandLineOption help(QStringList{QStringLiteral("h"), QStringLiteral("help")});
    parser.addOptions({osRelease, nameFile, output, print, help});
    if (!parser.parse(arguments))
        return fail(parser.errorText(), Usage);
    if (!parser.positionalArguments().isEmpty())
        return fail(QStringLiteral("unexpected argument: ") + parser.positionalArguments().constFirst(), Usage);
    if (parser.isSet(help)) {
        std::fputs(usage, stdout);
        return 0;
    }

    const QStringList osReleases = parser.isSet(osRelease) ? QStringList{parser.value(osRelease)} : QStringList{QStringLiteral("/etc/os-release"), QStringLiteral("/usr/lib/os-release")};
    const QString name = systemName(parser.value(nameFile), osReleases);
    if (parser.isSet(print)) {
        std::printf("%s\n", name.toUtf8().constData());
        return 0;
    }

    const QDir themes(parser.value(output));
    const QStringList ids{QStringLiteral("ember"), QStringLiteral("ember-still")};
    for (const QString &id : ids) {
        if (!QFileInfo(themes.filePath(id)).isDir())
            return fail(QStringLiteral("no such folder: ") + themes.filePath(id));
    }

    qputenv("QT_QPA_PLATFORM", "offscreen");
    qunsetenv("QT_QPA_PLATFORMTHEME");
    QGuiApplication app(argc, argv);

    const Fitted fit = fitted(name);
    bool changed = false;
    for (const int scale : {1, 2}) {
        const QImage image = drawn(fit, scale);
        if (!Line(fit.text, fit.size, scale).hasEveryGlyph() || isBlank(image))
            return fail(QStringLiteral("no installed font can draw the name: ") + name);
        const QString file = scale == 1 ? QStringLiteral("system-name.png") : QStringLiteral("system-name@2x.png");
        for (const QString &id : ids) {
            const QString path = themes.filePath(id + u'/' + file);
            // What it shows, not its bytes: another PNG writer is no reason to
            // build an initramfs again.
            if (QImage(path, "PNG").convertToFormat(QImage::Format_ARGB32) == image)
                continue;
            QSaveFile out(path);
            if (!out.open(QIODevice::WriteOnly) || !image.save(&out, "PNG")
                || !out.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ReadGroup | QFile::ReadOther) || !out.commit())
                return fail(QStringLiteral("cannot write %1: %2").arg(path, out.errorString()));
            changed = true;
        }
    }
    return changed ? Changed : Unchanged;
}
