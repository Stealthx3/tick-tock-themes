# 2026-12-16 slice-app-icons: a slice that starts an app draws the app's icon

Round 32, item 36. A context pie's entry that starts an app, such as Printers, showed the icon its name borrows (`printer`) or none, because the look could not tell `ThemeIcon` which app it was. The ember-app-icons entry listed this as an interface need ("A menu item has no field for its app").

**Done**
- `ThemedLook` gives `ThemeIcon.app` the menu's `appId` (menu format 2, tick-tock-pie-engine#129) wherever it draws an item's icon: the slice, its icon bubble, the hub's mark, the hub's icon (`PieController.hubAppId`) and a parent node. With an engine before #129 these are empty and nothing changes.
- So an app that borrows a common icon name, or shares one with another app, gets Ember's drawing for it, and the slices that do not name it keep the icon theme's picture.
- Test: `renderer.app_slice_icons` (new), with made-up apps shaped like the cases seen: a printer app that borrows `printer`, and an SMS app that shares its icon name with its parent app; plus a slice with the same icon name and no app, and the hub while each is aimed. Skipped until the pie engine pin includes #129; it passes against #129 (`TICKTOCK_PIEENGINE_SOURCE_DIR`), as does the whole suite (37 of 37). With main's look it fails, as it should.

**Found on the way (not changed)**
- ThemeIcons made before the active theme's app icons are known show the plain picture for a moment. A test that makes the look first saw the desktop's printer for about half a second; the test now makes `ActiveTheme` first, as a session does.

**Interface needs**
- Move the pie engine pin (`cmake/pie-engine.cmake`) to include #129, so the new test runs in CI (integration session, after #129 merges).
