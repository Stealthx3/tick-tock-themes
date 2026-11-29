// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// The theme format, version 1 (docs/theme-format.md; a shared interface owned
// by this project). A theme changes the pie's shape, colors, surface texture,
// animation and sound (rule 1.18), and nothing else: it has no way to name a
// slice, an order, a direction, a size that hit testing uses, an action or an
// input (rule 1.19). The reader refuses documents that try.

#pragma once

#include <array>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace ticktock::themes
{

/// The format this reader writes and the newest it reads.
inline constexpr int ThemeFormatVersion = 1;
/// The value of the document's "format" key.
inline constexpr std::string_view ThemeFormatName = "org.ticktock.theme";

struct Color {
    std::uint8_t r = 0;
    std::uint8_t g = 0;
    std::uint8_t b = 0;
    std::uint8_t a = 255;
    bool operator==(const Color &) const = default;
};

/// The shape families the artbook draws (p. 27). A family is drawn by the
/// renderer's look; a theme tunes it with the numbers in Shape.
enum class DiscShape {
    GlassDisc, ///< Ember: a disc with clock ticks (rule 1.17).
    Petals, ///< Petal: separate rounded petals.
    Orbit, ///< Orbit: buttons on an orbit, no disc.
    Facets, ///< Facet: a ring of straight-edged facets.
    Dial, ///< Analog: a dial with a sweeping hand.
    Outline, ///< Wire: outlines only.
};

enum class HubShape {
    Disc, ///< A filled disc.
    Ring, ///< A ring around an open center.
};

struct Ticks {
    int count = 0; ///< Clock ticks around the rim; 0 for none. 60 is a minute ring.
    int majorEvery = 0; ///< Every n-th tick is long (5: the hours); 0 for none.
    double length = 0; ///< Fraction of the band's depth, 0 to 0.5.
    double width = 1; ///< Logical pixels at zoom 1.
};

/// Drawing only. Sizes are relative to what the engine lays out (the band
/// from the hub's rim to the pie's rim), so a theme cannot resize a target.
struct Shape {
    DiscShape disc = DiscShape::GlassDisc;
    HubShape hub = HubShape::Disc;
    double sliceGap = 0; ///< Degrees of drawn gap between slices, 0 to 20.
    double cornerRadius = 0; ///< Rounding of slice corners, logical pixels at zoom 1, 0 to 40.
    double edgeWidth = 1; ///< The disc's or slices' edge line, logical pixels at zoom 1, 0 to 8.
    Ticks ticks;
    double aimHandWidth = 0; ///< The aim hand's line; 0 for no aim hand. 0 to 8.
};

struct Colors {
    Color surface; ///< The disc or the slices.
    Color surfaceEdge; ///< Their edge line.
    Color label; ///< Slice labels and icons.
    Color labelMuted; ///< The hub's line of metadata.
    Color accent; ///< The single accent: what is aimed or live (rule 1.17).
    Color accentLabel; ///< A label on the accent.
    Color hub; ///< The hub's fill.
    Color hubLabel; ///< The hub's name.
    Color tick; ///< Clock ticks.
    Color link; ///< Links between the nodes of a chain.
};

enum class Material {
    Glass, ///< Translucent, with a sheen; may ask the host to blur what is behind.
    Matte, ///< Opaque with a grain.
    Flat, ///< Plain color.
    Metal, ///< Brushed.
};

struct Texture {
    Material material = Material::Flat;
    double opacity = 1; ///< Of the surface, 0 to 1.
    double sheen = 0; ///< Strength of the light across the surface, 0 to 1.
    double grain = 0; ///< Strength of the texture image over the surface, 0 to 1.
    double backgroundBlur = 0; ///< A hint to the host: how much to blur behind the pie, 0 to 1.
    std::string image; ///< Optional texture image, a path inside the theme folder.
};

enum class OpenStyle {
    Bloom, ///< Ember: out of the hub.
    Unfold, ///< Petal: petals unfold clockwise.
    Travel, ///< Orbit: buttons travel out along their direction.
    Swing, ///< Facet: facets swing into place.
    Sweep, ///< Analog: a hand sweeps to the aim, labels fade in.
    Draw, ///< Wire: outlines draw on.
};

enum class Easing { Linear, InQuad, OutQuad, InOutQuad, InCubic, OutCubic, InOutCubic, OutBack };

/// One timed effect at the shell's Standard speed. The shell's speed settings
/// scale `duration`; Off makes it 0. No timing here ever delays input.
struct Motion {
    int duration = 0; ///< Milliseconds at Standard, 0 to 2000.
    Easing easing = Easing::OutCubic;
    double from = 0; ///< Where a scale or fold starts, 0 to 1 (open and close only).
};

/// Keys of the effects a theme times; they match the shell settings list's
/// "Animation speed" effects, so each can have its own speed.
struct Animation {
    OpenStyle openStyle = OpenStyle::Bloom;
    Motion open; ///< Pie opening.
    Motion close; ///< Pie closing.
    Motion aimFill; ///< Aim highlight: the aimed slice filling.
    Motion aimDrain; ///< Aim highlight: draining as the aim moves on.
    Motion rimFlash; ///< The visual partner of the aim sound, on each crossing.
    Motion hubLabel; ///< The hub's text changing.
    Motion submenu; ///< Child rings and node chains.
    Motion zoom; ///< Each zoom step.
    Motion aimHand; ///< How quickly the aim hand follows the pointer; 0: at once.
};

/// Feedback events (case study p. 63, "Sound: feedback and ambiance").
enum class SoundEvent {
    Open, ///< A pie is summoned.
    Aim, ///< The aim crosses into a slice: the tick.
    Select, ///< A slice is chosen.
    Back, ///< Back one level.
    Cancel, ///< The pie closes with no choice.
    Submenu, ///< A child ring or node opens.
    Detent, ///< Each detent of a dial.
    Notch, ///< The pull past the rim locks into its notch.
    Flip, ///< A flip slice switches.
    NotificationArrive,
    NotificationFold, ///< A notification folds into its bead.
    TimepieceDodge,
    TimepieceWake,
};
inline constexpr std::array<SoundEvent, 13> AllSoundEvents = {
    SoundEvent::Open, SoundEvent::Aim, SoundEvent::Select, SoundEvent::Back, SoundEvent::Cancel, SoundEvent::Submenu, SoundEvent::Detent,
    SoundEvent::Notch, SoundEvent::Flip, SoundEvent::NotificationArrive, SoundEvent::NotificationFold, SoundEvent::TimepieceDodge, SoundEvent::TimepieceWake,
};
std::string_view soundEventKey(SoundEvent event);
std::optional<SoundEvent> soundEventFromKey(std::string_view key);

struct Sound {
    std::string file; ///< A WAV file inside the theme folder.
    double volume = 1; ///< The theme's own level, 0 to 1, under the person's levels.
};

struct Sounds {
    std::map<SoundEvent, Sound> feedback; ///< Events without a sound are silent.
    std::optional<Sound> ambiance; ///< A loop; played on the Table, not by the pie.
};

struct Theme {
    // Pack metadata (artbook p. 30: name, author, version and license).
    std::string id; ///< Reverse-DNS, lower case, for example "org.ticktock.ember".
    std::string name;
    std::string author;
    std::string version;
    std::string license; ///< An SPDX expression.
    std::string description;

    Shape shape;
    Colors colors;
    Texture texture;
    Animation animation;
    Sounds sounds;
};

struct ThemeReadResult {
    std::optional<Theme> theme; ///< Empty when the document is refused.
    std::vector<std::string> errors; ///< Why it was refused.
    std::vector<std::string> warnings; ///< Keys it ignored.
};

/// Reads a theme document (theme.json). Refuses a newer format, a key that
/// would change slice order or behavior, a missing or out-of-range value, and
/// a file path that leaves the theme folder. Unknown keys only warn.
ThemeReadResult readTheme(std::string_view json);

/// "#rrggbb" or "#rrggbbaa" (alpha last).
std::optional<Color> parseColor(std::string_view text);
std::string formatColor(const Color &color);

/// True when `path` is a relative path that stays inside the theme folder.
bool isSafeThemePath(std::string_view path);

} // namespace ticktock::themes
