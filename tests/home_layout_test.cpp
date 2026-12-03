// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// The home pie's layout and its edit mode's operations (homelayout.h;
// artbook p. 30; the edit mode accepted as a placeholder, 2026-12-02).

#include "homelayout.h"

#include <QTest>

using namespace ticktock::themes;

namespace
{
HomeSlot builtin(const char *id)
{
    return {HomeSlot::Kind::Builtin, id};
}
HomeSlot app(const char *id)
{
    return {HomeSlot::Kind::App, id};
}
std::vector<std::string> ids(const HomeLayout &l)
{
    std::vector<std::string> out;
    for (const HomeSlot &s : l.slots())
        out.push_back(formatHomeSlot(s));
    return out;
}
} // namespace

class HomeLayoutTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void entries()
    {
        QCOMPARE(parseHomeSlot("builtin:apps"), std::optional<HomeSlot>(builtin("apps")));
        QVERIFY(!parseHomeSlot("builtin:sideways"));
        QCOMPARE(parseHomeSlot("app:org.kde.dolphin.desktop"), std::optional<HomeSlot>(app("org.kde.dolphin")));
        QCOMPARE(formatHomeSlot(app("org.kde.dolphin")), std::string("app:org.kde.dolphin"));
        QVERIFY(!parseHomeSlot("app:../evil"));
        QCOMPARE(parseHomeSlot("folder:/srv/music")->value, std::string("file:///srv/music"));
        QCOMPARE(parseHomeSlot("folder:smb://nas/share")->value, std::string("smb://nas/share"));
        QVERIFY(!parseHomeSlot("folder:Music"));
        QCOMPARE(parseHomeSlot("empty"), std::optional<HomeSlot>(HomeSlot{}));
        QVERIFY(!parseHomeSlot("nonsense"));
    }

    void theDefaults()
    {
        HomeLayout desktop;
        QCOMPARE(ids(desktop),
                 std::vector<std::string>({"builtin:apps", "builtin:windows", "builtin:context", "builtin:table", "builtin:power", "builtin:settings",
                                           "builtin:music", "builtin:favorites"}));
        QVERIFY(desktop.isDefault());
        QVERIFY(desktop.entries().empty()); // the default is never written
        HomeLayout phone(6);
        QCOMPARE(ids(phone),
                 std::vector<std::string>({"builtin:apps", "builtin:windows", "builtin:context", "builtin:table", "builtin:settings", "builtin:music"}));
        QVERIFY(!phone.isProtected(builtin("power"))); // inside Settings on a phone
        QVERIFY(phone.isProtected(builtin("settings")));
    }

    void moveSwapsSoOthersKeepTheirPlace()
    {
        HomeLayout l;
        QVERIFY(l.move(2, 0)); // Context to 12 o'clock (allowed, 2026-12-02)
        QCOMPARE(ids(l)[0], std::string("builtin:context"));
        QCOMPARE(ids(l)[2], std::string("builtin:apps"));
        QCOMPARE(ids(l)[1], std::string("builtin:windows"));
        QVERIFY(!l.isDefault());
        QCOMPARE(l.entries().size(), std::size_t(8));
        QVERIFY(l.move(4, 7)); // Power actions may move
        QVERIFY(!l.move(3, 3));
        QVERIFY(!l.move(0, 9));
    }

    void replaceRemoveAdd()
    {
        HomeLayout l;
        QVERIFY(l.replace(6, app("org.kde.elisa"))); // Music becomes an app
        QCOMPARE(ids(l)[6], std::string("app:org.kde.elisa"));
        QVERIFY(!l.replace(0, app("org.kde.elisa"))); // already on the pie
        QVERIFY(!l.error().empty());
        QVERIFY(!l.replace(4, app("org.kde.konsole"))); // Power actions stays
        QVERIFY(!l.replace(5, app("org.kde.konsole"))); // and Settings

        QVERIFY(l.remove(7)); // Favorites: a gap, the others keep their places
        QCOMPARE(ids(l)[7], std::string("empty"));
        QCOMPARE(l.slots().size(), std::size_t(8));
        QVERIFY(!l.remove(7)); // already a gap
        QVERIFY(!l.remove(4)); // Power actions stays

        QVERIFY(!l.add(0, app("org.kde.konsole"))); // not a gap
        QVERIFY(!l.add(8, app("org.kde.konsole"))); // full
        QVERIFY(l.add(7, HomeSlot{HomeSlot::Kind::Folder, "file:///srv/music"}));
        QCOMPARE(ids(l)[7], std::string("folder:file:///srv/music"));
    }

    void addAfterTheLastWhenThereIsRoom()
    {
        HomeLayout l;
        l.load({"builtin:apps", "builtin:power", "builtin:settings"});
        QVERIFY(l.add(3, app("org.kde.dolphin")));
        QCOMPARE(l.slots().size(), std::size_t(4));
    }

    void undoStepsBack()
    {
        HomeLayout l;
        QVERIFY(!l.canUndo());
        QVERIFY(l.move(0, 1));
        QVERIFY(l.remove(7));
        QVERIFY(!l.remove(4)); // refused edits leave nothing to undo
        QVERIFY(l.undo());
        QCOMPARE(ids(l)[7], std::string("builtin:favorites"));
        QVERIFY(l.undo());
        QVERIFY(l.isDefault());
        QVERIFY(!l.undo());
    }

    void loadingRepairsOrFallsBack()
    {
        HomeLayout l;
        std::vector<std::string> warnings;
        l.load({"builtin:apps", "builtin:apps", "nonsense", "builtin:power", "builtin:settings", "empty", "app:org.kde.dolphin.desktop"}, &warnings);
        QCOMPARE(ids(l), std::vector<std::string>({"builtin:apps", "builtin:power", "builtin:settings", "empty", "app:org.kde.dolphin"}));
        QCOMPARE(warnings.size(), std::size_t(2));

        warnings.clear();
        l.load({"builtin:apps", "builtin:music"}, &warnings); // no Power actions, no Settings
        QVERIFY(l.isDefault());
        QCOMPARE(warnings.size(), std::size_t(1));

        l.load({"empty", "empty"});
        QVERIFY(l.isDefault()); // nothing at all

        l.load({"builtin:apps", "builtin:power", "builtin:settings", "app:a", "app:b", "app:c", "app:d", "app:e", "app:f"}, &warnings);
        QCOMPARE(l.slots().size(), std::size_t(8)); // cut to eight
    }
};

QTEST_GUILESS_MAIN(HomeLayoutTest)
#include "home_layout_test.moc"
