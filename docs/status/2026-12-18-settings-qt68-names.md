# Settings controls unnamed on Qt 6.8 (2026-12-18, branch `fix/settings-qt68-names`)

`host.settings_pies`, `host.settings_timepiece` and `host.settings_small_modules` failed on Debian 13 (Qt 6.8.2) when run without `TICKTOCK_EXPECT_PLASMA=out-of-range`.

- **Cause:** the names were really missing. A check box or tab that sets only `text` has an empty name on the accessibility bus in Qt 6.8.2; Qt 6.10.2 and 6.12.1 take the name from the text. A small program with the same controls showed this in all three, whether accessibility was switched on before or after the controls were made.
- **Fixed in the QML:** `Accessible.name: text` on the repeated check boxes of Pies (zoom inputs), the Timepiece (always show) and the Table (widget summons), and on the Pies editor's three tabs (Full pie, Fan, Half-fan). Nothing visible changes.
- **Why `host.accessible_source` missed them:** its pattern did not match a control given as a property's value (`delegate: QQC2.CheckBox {`) or written on one line. It does now, and failed on exactly these six places before the fix.

## Open points

- The runtime audit (`tests/accessible_audit.h`) still steps aside with `TICKTOCK_EXPECT_PLASMA=out-of-range`, which the whole shell's Debian 13 CI leg sets. That is why CI never failed here: the tests run, the audit in them does not. It now passes on Debian 13 without the variable, so the exception could go.

## Interface needs

None.
