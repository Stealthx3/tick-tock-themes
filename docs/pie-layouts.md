# Pie layouts: editing every static pie

**Decided (maintainer, 2026-12-04):** every static pie is edited in System Settings (Workspace → Pies since 2026-12-25; Tick-Tock → Pies before), with a live preview in the real look: Move, Replace, Remove and Add slices. Context pies built from app menus are not static and are not edited, except the category slots of the file, folder, image, text, link, app icon and game tile pies (added the same day). The in-pie edit mode is no longer planned. This replaces `[Home] Slices` and `homelayout.h`.

## The stored layout

`~/.config/ticktockrc`, group `[Layouts]`, one key per pie: the pie id, with `.` before a submenu id (`home`, `table`, `table.screens`). The value is a list of entries, slot i being the i-th slice clockwise from 12 (a fan: the i-th from its start):

| Entry | Means |
|---|---|
| `item:<id>` | one of the owner's own slices, by its catalog id (the menu item's `id`) |
| `app:<desktop id>` | an application, without `.desktop` (only where the pie accepts apps) |
| `folder:<URL>` | a folder or place (only where the pie accepts folders) |
| `empty` | a gap: every other slice keeps its direction (rule 2.30) |

No key means the built-in default. The default is never written. Only Tick-Tock's System Settings modules write `[Layouts]`, with `KConfig::Notify`; owners read it and follow changes with `KConfigWatcher`.

## Forms

A pie has one layout per form it opens in (maintainer, 2026-12-04):

| Key | Form | Without the key |
|---|---|---|
| `<pie id>` | the full pie | the descriptor's `layout` |
| `<pie id>@fan` | the edge fan, a half circle along an edge | the descriptor's `layoutFan`; without one, the full pie's order (stored or default) |
| `<pie id>@corner` | the half-fan, a quarter circle in a corner | the descriptor's `layoutCorner`; without one, the fan's order (found as above) |

A fan layout lists its slots along the sweep from its counter-clockwise end: on a bottom-edge fan left to right, 9 o'clock to 3 o'clock; on other edges and corners the same, rotated. Gaps work as in the full layout, and so does every rule below. A submenu's keys are `table.screens@fan` and so on. A layout equal to its fallback is not written.

## The person's icons

A slice may have its own icon (maintainer, 2026-12-04), one per item and shared by every form of the pie: `~/.config/ticktockrc`, group `[Icons][<pie id>]` (a submenu: `[Icons][table.screens]`), one key per slice:

```ini
[Icons][home]
apps=applications-games
app:org.kde.dolphin=/path/to/picture.png
```

The key is the catalog item id for an `item:` slice, else the whole entry (`app:<desktop id>`, `folder:<URL>`). The value is a theme icon name or an absolute path to an image file. It wins over the item's own icon everywhere the slice is drawn (slice, hub, preview), and is used as given: a file is not recolored. No key: the item's own icon. Only Tick-Tock's System Settings modules write it, with `KConfig::Notify`.

## The descriptor each owner installs

`${KDE_INSTALL_DATADIR}/tick-tock/pies/<pie id>.json`:

```json
{
  "format": "org.ticktock.pie-descriptor",
  "version": 1,
  "id": "table",
  "name": "Table",
  "maxSlices": 8,
  "accepts": ["app", "folder"],
  "items": [
    { "id": "widgets", "label": "Widgets", "icon": "widget-alternatives" },
    { "id": "settings", "label": "Settings", "icon": "configure", "fixed": true }
  ],
  "layout": ["item:widgets", "item:settings"]
}
```

`layoutFan` and `layoutCorner` (both optional, in the same entry form) are the defaults of those forms. `items` is everything the pie can show, including slices not on it by default. `layout` is the default, in the entry form above. `fixed` slices may move but not be removed or replaced. `accepts` is optional (none: own items only). A pie drawn as a fan adds `"fan": {"start": 270, "hubless": true, "corner": false}` (the engine's `spanStart` degrees), so the preview draws it as one. The settings module draws its preview from this file; it never runs the owner's code.

## What an owner does

1. Install the descriptor.
2. Read the `[Layouts]` key of the form the pie opens in, falling back as under "Forms". With no key and no form default, build the pie as today.
3. With it, place its own slices in the listed order. An entry it does not know keeps its place as a gap. A slice the system cannot offer now keeps its place, dimmed (rule 2.30). A gap is the menu item `{"gap": true}` (menu format version 2): it keeps its slot and angle, and nothing is drawn or aimed there.
4. Handle `app:` and `folder:` entries only if the descriptor accepts them.
5. Give a slice the person's icon where `[Icons]` has one (the pie engine's `applyPieLayouts()` is to do this).
6. If the layout lacks a fixed slice or holds no slice, use the default.

`TickTock::ThemesCore`'s `pielayout.h` (standard C++) parses and checks entries (`PieLayout::load`); owners may link it from their host.

## Open points

- The category pies (file, folder, image, text, link, app icon, game tile) are editable too (maintainer, 2026-12-04): their categories are the items; the app menus' contents inside them are not.
- A slice an owner adds in a later version is not on a pie the person has already arranged; they add it from the editor.
- Which slices are fixed: home's Power actions and Settings (PLACEHOLDER); each owner proposes its own.
