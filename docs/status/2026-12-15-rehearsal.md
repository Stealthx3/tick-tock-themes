# 2026-12-15 rehearsal: a pie rehearsed at login is not heard

ThemedLook's half of tick-tock-pie-engine#121: home-search draws its pie once, unseen, at login, so that the first Meta is as quick as the rest.

**Done**
- While `controller.rehearsed` is true the look announces nothing. An engine without the property changes nothing.
- The early return alone was not enough. Qt also reported the pie and its slices as shown, and an aimed slice as selected and focused, all of which a screen reader may read out. A rehearsed look is now ignored by assistive technology, as the settings preview's is (`unheard`: `inert` or `rehearsed`), and `selected` and `focused` stay off, since Qt reports those for ignored items too.
- A real pie summoned while the rehearsal is still open blooms, sounds and is announced as a fresh one. With the same menu its aim key did not change, so it would have opened silently.
- Checked, nothing to change: the zoom settle timer, the drawn zoom, the aim and the icon bubble are all reset when the next pie opens. Sounds are muted by PieView.
- Engine pin: 6bfa3e5 (#121, and #122, which only touches the fallback look).
- Test `aRehearsalIsNotHeard`: a rehearsal is summoned, aimed and zoomed, then a real pie follows after its close, during it, and in its place. From the rehearsal: no announcement, no event a screen reader speaks on, no menu item in the accessible tree. From the real pie: one announcement, the opening sound and bloom, eight readable slices, and no aim, zoom or bubble left over.

**Open point.** Qt still sends its bookkeeping events (created, named, removed) for the rehearsed items. No reader can reach those items. Not checked with Orca running: worth one login with it on once home-search rehearses.

**Interface needs:** none.
