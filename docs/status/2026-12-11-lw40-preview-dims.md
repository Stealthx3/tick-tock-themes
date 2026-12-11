## The Pies preview dims what the live pie dims (2026-12-11, in review)

Audit LW-40, the preview side of tick-tock-pie-engine#111.

How it works:
- **The live record.** The engine records, per pie id, which slices a live pie draws dimmed.
- **Reading it.** System Settings → Pies reads that record with `PieController.dimmedSlices()` each time it shows its preview. A submenu `window.move-to` is read as the pie `window` with the path `["move-to"]`.
- **Matching slots.** `PieEditor.liveIds` maps each slot to the id it has in the live pie: an item by its own id, an app as `app:<desktop id>`, a folder as `folder:<URL>`. The matching preview slices are disabled.
- **No overwrite.** The preview's own pie has `recordDims: false`, so it never replaces the live record.

Engine pin moved to 3d948ba, which has #111.

Also: `RcFileWatch` (#130) moved into the `ticktock::themes` namespace. The engine now has its own `RcFileWatch`, and both QML plugins load into one process.

Test: `host.settings_pies` `thePreviewDimsWhatTheLivePieDims`, with a stubbed record:
- A live Table pie with Wallpaper disabled leaves the record.
- The preview dims Wallpaper's slot and no other.
- The record keeps the live pie's reason after the preview has shown.

Interface needs:
- The Timepiece's `pieId` (timepiece#143, queued), so its pies are recorded under their settings ids.
