// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// The theme format, version 2 (docs/theme-format.md; a shared interface owned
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
/// Version 2 is additive: every version 1 document reads unchanged.
inline constexpr int ThemeFormatVersion = 3;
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

/// A radial band measured from the pie's rim (the engine's radius), in
/// logical pixels at zoom 1: negative inside the rim, positive outside.
struct RimBand {
    double from = 0;
    double to = 0;
    double width = 1; ///< A line's width, where the band is drawn as lines.
};

struct Ticks {
    int count = 0; ///< Clock ticks around the rim; 0 for none. 60 is a minute ring.
    int majorEvery = 0; ///< Version 1: every n-th tick is long (5: the hours); 0 for none.
    double length = 0; ///< Version 1: fraction of the band's depth, 0 to 0.5.
    double width = 1; ///< Logical pixels at zoom 1.
    /// Version 2: where the ticks sit, from the rim (ticks outside the slices).
    std::optional<RimBand> band;
    /// Version 2: a longer tick on every boundary between slices.
    std::optional<RimBand> boundary;
};

/// Version 2: the aim hand as an arc on the hub's edge with a notch pointing
/// out (Ember, looks spec). Logical pixels at zoom 1, measured from the hub's
/// radius; angles in degrees.
struct HandArc {
    double depth = 5; ///< The arc runs from the hub radius minus this to the hub radius.
    double spanFraction = 0.45; ///< Its half width as a fraction of the aimed slice's span...
    double maxHalfSpan = 30; ///< ...at most this many degrees.
    double notchFrom = 1; ///< The notch triangle, from the hub radius plus this...
    double notchTo = 9; ///< ...to the hub radius plus this,
    double notchWidth = 8; ///< this many degrees wide at its base.
};

/// Version 2: icons and labels on the slices (rules 1.13 and 1.14).
struct Labels {
    double size = 13; ///< Label size, logical pixels at zoom 1.
    double icon = 2.4; ///< Icon size as a multiple of the label size.
    double aimedIcon = 2.4; ///< The aimed slice's icon.
    double aimedName = 0; ///< The aimed slice's name below its icon, a multiple of the label size; 0 for none.
};

/// Version 2: the drawn outline of one slice (Petal's petal), as a path in
/// the coordinates of the artbook's specimen: the slice's center line points
/// up (negative y), and (0, 0) sits `center` specimen pixels from the hub. It
/// is scaled by the pie's radius over `specimen`. Drawing only: the slice's
/// target stays the engine's sector.
struct Outline {
    std::string path; ///< Absolute M, L, C, Q and Z commands only.
    double center = 0; ///< Specimen pixels from the hub to the path's origin.
    double specimen = 1; ///< The specimen's pie radius.
};

/// Version 2: a soft shadow under the disc; fractions of the pie's radius.
struct Shadow {
    double size = 1; ///< Radius of the shadow's circle.
    double blur = 0; ///< How far it softens.
    double offsetY = 0; ///< Downward offset.
};

/// A soft shadow under the Timepiece's clock (its color is `colors.shadow`);
/// fractions of the clock's size, so a theme sets only how soft and how low.
struct ClockShadow {
    double blur = 0; ///< How far it softens.
    double offsetY = 0; ///< Downward offset.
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
    // Version 2.
    double discOuter = 1; ///< The drawn disc's radius as a multiple of the pie's radius, 1 to 1.5.
    double sliceInset = 0; ///< Drawn slices start this many logical pixels outside the hub, 0 to 20.
    double dimmedOpacity = 0.35; ///< How much of a dimmed slice shows (rule 2.30), 0.1 to 1.
    double aimedScale = 1; ///< An aimed slice (petals) grows by this, 1 to 1.5.
    std::optional<HandArc> handArc; ///< When set, the aim hand is an arc on the hub.
    std::optional<Labels> labels; ///< When unset, the version 1 sizes.
    std::optional<Shadow> shadow;
    std::optional<ClockShadow> clockShadow; ///< Under the Timepiece's clock [none].
    std::optional<RimBand> flashBand; ///< Where the rim flash is drawn; unset: a line just outside the rim.
    std::optional<Outline> outline; ///< Petals: each slice's drawn outline.
    double minIconSize = 16; ///< An icon drawn smaller than this gets a preview when aimed.
    double previewIconSize = 28; ///< The icon in that preview pill.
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
    Color tick; ///< Clock ticks (version 2: the boundary ticks).
    Color link; ///< Links between the nodes of a chain.
    // Version 2, each optional (the fallback in brackets).
    std::optional<Color> fill; ///< A slice at rest, over the disc [none].
    std::optional<Color> fillEdge; ///< A slice's outline [none].
    std::optional<Color> hubEdge; ///< The hub's outline [surfaceEdge].
    std::optional<Color> tickMinor; ///< The ticks between boundaries [tick].
    std::optional<Color> flash; ///< The chosen slice's select flash [accent].
    std::optional<Color> danger; ///< A destructive (pull) slice's fill [Ember's, #ff5a5a1a].
    std::optional<Color> dangerLabel; ///< Its icon and label [label].
    std::optional<Color> shadow; ///< The shadow under the disc [none].
    /// A raised surface over the surface, such as the Timepiece's core pill
    /// [fill laid over surface]. Read from version 2 documents on.
    std::optional<Color> raised;
    // Version 2 tokens for the shell's components (audit 2026-12-06: controls
    // CT-30, notifications NT-21, Timepiece TP-24), each optional.
    std::optional<Color> accentFill; ///< A lit control's fill: a bead pill, a recall control that is on, the aim hand [accent].
    std::optional<Color> attention; ///< Needs attention: the peek dot, a lit outline (rule 4.12) [accent].
    std::optional<Color> callAnswer; ///< A call's Answer button [Ember's, #2f7d57].
    std::optional<Color> callDecline; ///< A call's Decline button [Ember's, #8c2f2f].
    std::optional<Color> callLabel; ///< The mark on those buttons [#ffffff].
    std::optional<Color> peekDisc; ///< A tray peek's glass disc [surface at 90 %].
    std::optional<Color> peekRim; ///< Its rim [label at 22 %].
    std::optional<Color> peekGlyph; ///< A letter drawn on it when there is no icon [label].
    std::vector<Color> fills; ///< One fill per slice, by slice index, repeating (Petal) [surface].
};

/// The window overview's look (optional, version 2 documents on; the wov
/// plates' values in Ember). Text, muted text, accent and the label on accent
/// are the theme's colors.
struct Overview {
    std::optional<Color> dim; ///< Over the desktop.
    std::optional<Color> card; ///< A group's card.
    std::optional<Color> cardBar; ///< Its title bar.
    std::optional<Color> cardBorder;
    std::optional<Color> glow; ///< Around the aimed card.
    std::optional<Color> chip; ///< A mode chip at rest.
    std::vector<Color> badges; ///< Group badges, by group, repeating.
    std::optional<Color> handBadge; ///< The badge of a group the person made.
    double cardRadius = 10; ///< Logical pixels.
    double glowRadius = 14;
    double dropFrameRadius = 16;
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
    double backgroundBlur = 0; ///< Version 1: a hint to the host, how much to blur behind the pie, 0 to 1.
    std::optional<double> backdropBlur; ///< Version 2: the blur behind the pie, logical pixels, 0 to 64.
    std::string image; ///< Optional texture image, a path inside the theme folder.
    bool imageFromDefault = false; ///< Version 3: the image is Ember's (see Sound::fromDefault).
};

enum class OpenStyle {
    Bloom, ///< Ember: out of the hub.
    Unfold, ///< Petal: petals unfold clockwise.
    Travel, ///< Orbit: buttons travel out along their direction.
    Swing, ///< Facet: facets swing into place.
    Sweep, ///< Analog: a hand sweeps to the aim, labels fade in.
    Draw, ///< Wire: outlines draw on.
};

enum class Easing { Linear, InQuad, OutQuad, InOutQuad, InCubic, OutCubic, InOutCubic, OutBack, Bezier };

/// One timed effect at the shell's Standard speed. The shell's speed settings
/// scale `duration`; Off makes it 0. No timing here ever delays input.
struct Motion {
    int duration = 0; ///< Milliseconds at Standard, 0 to 2000.
    Easing easing = Easing::OutCubic;
    std::array<double, 4> bezier{}; ///< Version 2: "cubic-bezier(x1, y1, x2, y2)", as in CSS.
    double from = 0; ///< Where a scale starts, 0 to 1 (open, submenu); for close, where it ends.
    // Version 2, each optional.
    std::optional<double> to; ///< Close: the scale it ends at (wins over `from`).
    double opacityFrom = 1; ///< Opacity at the start (open) or the end (close), 0 to 1.
    int delay = 0; ///< Milliseconds before it starts, 0 to 2000.
    int stagger = 0; ///< One slice after another: milliseconds between starts, 0 to 500.
    int each = 0; ///< With stagger: each slice's own duration; 0 for the whole duration.
    std::optional<double> fromDistance; ///< Slices start this many logical pixels from the hub's center.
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
    // Version 2, each optional; unset effects happen at once.
    std::optional<Motion> selectFlash; ///< The chosen slice flashes, then the pie closes.
    std::optional<Motion> flip; ///< A flip slice turns over like a card (rule 2.12).
    std::optional<Motion> aimHandSwing; ///< The hand swings to a slice stepped to by keys or a pad.
    std::optional<Motion> aimHandFade; ///< The hand fading in and out.
    std::optional<Motion> submenuLink; ///< A chain's link drawing on [submenu].
    std::optional<Motion> childRing; ///< A child ring opening [submenu].
    std::optional<Motion> submenuFold; ///< Back: the left level folding away.
    std::optional<Motion> submenuRegrow; ///< Back: the parent growing back (with its delay).
    std::optional<Motion> controlSlicesOut; ///< A control opening in the pie's place: the slices going.
    std::optional<Motion> controlIn; ///< The control blooming in (drawn by tick-tock-controls).
    std::optional<Motion> controlBackOrbit; ///< Back from a control (drawn by tick-tock-controls).
    // The morph from a pie to a control (MorphRing.qml, MorphPiece.qml).
    std::optional<Motion> controlGather; ///< The slices become one ring.
    std::optional<Motion> controlHold; ///< The waiting light's way round, once.
    std::optional<Motion> controlBecome; ///< The ring gives way to the control, no sooner than its delay after the choice.
    std::optional<Motion> controlReturn; ///< Back: the control becomes the pie.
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
    Flip, ///< A flip slice switches (on, and off unless FlipOff is set).
    NotificationArrive,
    NotificationFold, ///< A notification folds into its bead.
    TimepieceDodge,
    TimepieceWake,
    FlipOff, ///< Version 2: a flip slice switching off.
    Tick, ///< The light ratchet tick where a haptic tick is: aim crossings, detents, steps.
    Pull, ///< A loop: a destructive slice sliding out toward its notch (FeedbackSounds::slide()).
};
inline constexpr std::array<SoundEvent, 16> AllSoundEvents = {
    SoundEvent::Open,   SoundEvent::Aim,   SoundEvent::Select, SoundEvent::Back,  SoundEvent::Cancel,
    SoundEvent::Submenu, SoundEvent::Detent, SoundEvent::Notch, SoundEvent::Flip, SoundEvent::NotificationArrive,
    SoundEvent::NotificationFold, SoundEvent::TimepieceDodge, SoundEvent::TimepieceWake, SoundEvent::FlipOff,
    SoundEvent::Tick, SoundEvent::Pull,
};
std::string_view soundEventKey(SoundEvent event);
std::optional<SoundEvent> soundEventFromKey(std::string_view key);

struct Sound {
    std::string file; ///< A WAV file inside the theme folder.
    double volume = 1; ///< The theme's own level, 0 to 1, under the person's levels.
    std::optional<double> loudness; ///< Version 2: the file's mastered loudness in LUFS, -70 to 0 (a record, not applied).
    /// Version 3: the file is the default theme's (Ember's), inherited because
    /// the theme left it out; resolve it inside Ember's folder.
    bool fromDefault = false;
};

struct Sounds {
    std::map<SoundEvent, Sound> feedback; ///< Events without a sound are silent.
    std::optional<Sound> ambiance; ///< A loop; played on the Table, not by the pie.
};

/// The appearance a theme asks of applications (optional, version 2 on;
/// maintainer, 2026-12-13): whether it is a dark or a light theme, and the
/// KDE color scheme that says so to every application that follows the
/// system (the portal's color-scheme, GTK's prefer-dark, Qt's colorScheme).
/// It is applied only when the person picks the theme in Tick-Tock's Look
/// settings, never at login (docs/theme-format.md, "appearance").
enum class AppMode { Dark, Light };
struct Appearance {
    AppMode mode = AppMode::Dark;
    std::string colorScheme; ///< A KDE color scheme's name; empty: Breeze's for the mode.
};

/// The icon sets a theme brings (optional, version 2 on; maintainer,
/// 2026-12-16). `apps`: the icon theme whose app icons Tick-Tock draws while
/// this theme is the Tick-Tock theme, whatever Plasma's own icon theme is. An
/// app that set has no icon for keeps its own.
struct Icons {
    std::string apps;
};

/// The faces a theme sets its own text in (optional, version 2 on; Ember's
/// font set, artbook 5.20 pp. 33-34). Each role names a family, the face's
/// style name and its weight. The style name is what picks the face: some
/// distributions' files carry wrong weights (fonts-sora, docs/fonts.md).
/// A role that is not set, or whose family is not installed, keeps the
/// system's font (docs/theme-format.md, "fonts").
struct FontFace {
    std::string family;
    std::string style; ///< The face's style name, such as "SemiBold"; empty: by weight only.
    int weight = 400; ///< CSS weight, 100 to 900.
};
struct Fonts {
    std::optional<FontFace> display; ///< Display text: headings and names shown large.
    std::optional<FontFace> hub; ///< The hub's name of the aimed slice.
    std::optional<FontFace> label; ///< Slice labels.
    std::optional<FontFace> detail; ///< The hub's or a preview's line under the name.
};

struct Theme {
    int formatVersion = ThemeFormatVersion; ///< The document's format version.
    // Pack metadata (artbook p. 30: name, author, version and license).
    std::string id; ///< Reverse-DNS, lower case, for example "org.ticktock.ember".
    std::string name;
    std::string author;
    std::string version;
    std::string license; ///< An SPDX expression.
    std::string description;

    Shape shape;
    Colors colors;
    std::optional<Overview> overview;
    Texture texture;
    Animation animation;
    Sounds sounds;
    std::optional<Appearance> appearance;
    std::optional<Icons> icons;
    std::optional<Fonts> fonts;
};

struct ThemeReadResult {
    std::optional<Theme> theme; ///< Empty when the document is refused.
    std::vector<std::string> errors; ///< Why it was refused.
    std::vector<std::string> warnings; ///< Keys it ignored.
};

/// Reads a theme document (theme.json). Refuses a newer format and a key that
/// would change slice order or behavior; unknown keys only warn.
/// Versions 1 and 2 also refuse a missing or out-of-range value and a file
/// path that leaves the theme folder. Version 3 (maintainer decision,
/// 2026-11-30): every themeable key is optional and comes from Ember when left
/// out, key by key; a malformed value is replaced by Ember's, with a warning.
/// Only `id` and `name` are required, and a bad one still refuses.
ThemeReadResult readTheme(std::string_view json);

/// The default theme, Ember, as shipped (themes/ember/theme.json, compiled in).
/// It is complete: a version 3 theme takes every key it leaves out from it.
std::string_view defaultThemeJson();
/// Ember, read.
const Theme &defaultTheme();

/// "#rrggbb" or "#rrggbbaa" (alpha last).
std::optional<Color> parseColor(std::string_view text);
std::string formatColor(const Color &color);

/// True when `path` is a drawing path of absolute M, L, C, Q and Z commands
/// with numbers (an SVG path's simplest form), at most 512 characters.
bool isSimpleOutline(std::string_view path);

/// True when `path` is a relative path that stays inside the theme folder.
bool isSafeThemePath(std::string_view path);

/// A theme id: reverse-DNS in lower case (a-z, 0-9, ".", "-"), with at least
/// one dot and none at either end, such as "org.example.mytheme". It never
/// holds a "/", so it is safe as an installed theme's folder name.
bool isThemeId(std::string_view id);

} // namespace ticktock::themes
