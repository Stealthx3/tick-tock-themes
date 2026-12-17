// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// SystemPalette's colors, taken from the active theme instead of the desktop's
// color scheme, so a component that still draws in palette colors shows the
// theme's (Ember's amber for aim and live values, rule 4.9) and never the
// desktop's accent. A drop-in for
//   SystemPalette { id: palette; colorGroup: SystemPalette.Active }
// in the same place:
//   ThemePalette { id: themePalette }
// with every palette.<role> that read it changed to themePalette.<role>.
// Never give it the id "palette": every Item has its own palette property
// (the desktop's colors), and inside a nested component (a delegate, a
// Loader's or Repeater's component) that property is found before an outer
// id of the same name.
//
// PLACEHOLDER mapping (docs/status.md): each role takes the theme token closest
// to its use. A component's real look comes from the artbook through
// tick-tock-themes, not from this table. Translucent tokens are laid over the
// surface so each role is a solid color, as palette colors are. Version 1
// themes resolve the version 2 tokens to their fallbacks (theme-format.md).

import QtQuick

QtObject {
    id: themePalette

    /// Accepted for SystemPalette compatibility; a theme has one color group.
    property int colorGroup: SystemPalette.Active

    readonly property var colors: ActiveTheme.theme.colors

    function solid(token) {
        return Qt.tint(colors.surface, token);
    }

    readonly property color window: colors.surface
    readonly property color windowText: colors.label
    readonly property color base: colors.hub
    readonly property color alternateBase: colors.hub
    readonly property color text: colors.label
    // A button is a raised surface (the theme's `raised`): the fill over the
    // surface was too close to it to see (notification quick replies, Dell).
    readonly property color button: solid(colors.raised)
    readonly property color buttonText: colors.label
    readonly property color highlight: colors.accent
    readonly property color highlightedText: colors.accentLabel
    readonly property color accent: colors.accent
    readonly property color placeholderText: colors.labelMuted
    readonly property color light: solid(colors.hubEdge)
    readonly property color midlight: Qt.tint(colors.hub, colors.hubEdge)
    // Hairlines and rims (the plates' faint white): the tick color read much
    // brighter than the plates (artbook walk, 2026-12-04).
    // A destructive control (a pull): the theme's danger hue, solid (a pull
    // draws it with its own alpha), and its label.
    readonly property color dangerHue: colors.danger
    readonly property color danger: Qt.rgba(dangerHue.r, dangerHue.g, dangerHue.b, 1)
    readonly property color dangerLabel: solid(colors.dangerLabel ?? colors.label)
    readonly property color mid: solid(colors.hubEdge ?? colors.surfaceEdge)
    readonly property color dark: solid(colors.tickMinor)
    readonly property color shadow: colors.shadow.a > 0 ? colors.shadow : "#000000"
    readonly property color toolTipBase: colors.hub
    readonly property color toolTipText: colors.hubLabel
    // Text links on the theme's surfaces (a notification's body): the
    // accent, solid, as the Plasma color scheme's link text. Ember's is
    // 10.5:1 on its surface; `colors.link`, the chain's link stroke (the
    // accent at 60 %), was 4.4:1 there and fainter over a light desktop.
    // A link is told from plain text by its underline, not by its color.
    readonly property color link: colors.accent
    /// Not a SystemPalette color: a raised surface over the surface, such as
    /// the Timepiece's core pill (the theme's `raised` token, solid).
    readonly property color raised: solid(colors.raised)

    /// Not a SystemPalette color: a hairline (the theme's `surfaceEdge`, with
    /// its alpha) and the width a theme draws its edges at (`shape.edgeWidth`,
    /// logical pixels), for components that drew 1 px of text at 14 % of their
    /// own (audit TH-24: the Timepiece's band edges).
    readonly property color hairline: colors.surfaceEdge
    readonly property real edgeWidth: ActiveTheme.theme.shape.edgeWidth ?? 1
    // Not SystemPalette colors: the shell's components' own tokens
    // (theme-format.md; audit 2026-12-06 NT-21, TP-24).
    /// A lit control's fill (a bead pill, a recall control that is on, the aim hand).
    readonly property color accentFill: colors.accentFill
    /// What needs attention (a peek's dot, a lit outline).
    readonly property color attention: colors.attention
    /// A call's Answer and Decline buttons, and the mark on them.
    readonly property color callAnswer: colors.callAnswer
    readonly property color callDecline: colors.callDecline
    readonly property color callLabel: colors.callLabel
    /// A tray peek: its glass disc (translucent, as drawn), rim and letter.
    readonly property color peekDisc: colors.peekDisc
    readonly property color peekRim: colors.peekRim
    readonly property color peekGlyph: colors.peekGlyph
}
