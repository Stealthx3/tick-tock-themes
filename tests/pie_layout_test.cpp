// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// A static pie's layout over its owner's catalog (pielayout.h,
// docs/pie-layouts.md).

#include "pielayout.h"

#include <QTest>

using namespace ticktock::themes;

namespace
{
PieSlot item(const char *id)
{
    return {PieSlot::Kind::Item, id};
}
PieCatalog catalog()
{
    PieCatalog c;
    c.items = {{"apps"}, {"windows"}, {"power", true}, {"music"}, {"extra"}};
    c.layout = {item("apps"), item("windows"), item("power"), item("music")};
    c.maxSlices = 5;
    c.apps = true;
    return c;
}
std::vector<std::string> entries(const PieLayout &l)
{
    std::vector<std::string> out;
    for (const PieSlot &s : l.slots())
        out.push_back(formatPieSlot(s));
    return out;
}
} // namespace

class PieLayoutTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void slots_()
    {
        QCOMPARE(parsePieSlot("item:apps"), std::optional<PieSlot>(item("apps")));
        QCOMPARE(parsePieSlot("app:org.kde.kate.desktop")->value, std::string("org.kde.kate"));
        QVERIFY(!parsePieSlot("app:../x"));
        QCOMPARE(parsePieSlot("folder:/srv/music")->value, std::string("file:///srv/music"));
        QVERIFY(!parsePieSlot("folder:music"));
        QVERIFY(!parsePieSlot("item:"));
        QVERIFY(!parsePieSlot("builtin:apps"));
    }

    void theDefaultIsNeverWritten()
    {
        PieLayout l(catalog());
        QVERIFY(l.isDefault());
        QVERIFY(l.entries().empty());
        QVERIFY(l.move(0, 1));
        QCOMPARE(l.entries().size(), std::size_t(4));
        l.restoreDefault();
        QVERIFY(l.entries().empty());
        QVERIFY(l.undo());
        QVERIFY(!l.isDefault());
    }

    void edits()
    {
        PieLayout l(catalog());
        QVERIFY(l.replace(3, item("extra")));
        QVERIFY(!l.replace(0, item("windows"))); // already there
        QVERIFY(!l.replace(2, item("music"))); // power is fixed
        QVERIFY(!l.replace(0, item("nothing"))); // not in the catalog
        QVERIFY(!l.replace(0, {PieSlot::Kind::Folder, "file:///srv"})); // no folders here
        QVERIFY(l.remove(1));
        QCOMPARE(entries(l)[1], std::string("empty"));
        QCOMPARE(l.slots().size(), std::size_t(4));
        QVERIFY(!l.remove(2));
        QVERIFY(l.move(2, 0)); // fixed may move
        QVERIFY(l.add(1, {PieSlot::Kind::App, "org.kde.kate"}));
        QVERIFY(l.add(4, item("music")));
        QVERIFY(!l.add(5, item("windows"))); // full
        QVERIFY(l.undo());
        QCOMPARE(l.slots().size(), std::size_t(4));
    }

    void loadingRepairsOrFallsBack()
    {
        PieLayout l(catalog());
        std::vector<std::string> warnings;
        l.load({"item:power", "item:power", "item:gone", "folder:/srv", "empty", "item:apps"}, &warnings); // five slots at most
        QCOMPARE(entries(l), std::vector<std::string>({"item:power", "empty", "empty", "empty", "empty"}));
        QCOMPARE(warnings.size(), std::size_t(4));
        l.load({"item:apps"}); // the fixed slice is missing
        QVERIFY(l.isDefault());
        l.load({"empty"});
        QVERIFY(l.isDefault());
        l.load({});
        QVERIFY(l.isDefault());
    }
};

QTEST_GUILESS_MAIN(PieLayoutTest)
#include "pie_layout_test.moc"
