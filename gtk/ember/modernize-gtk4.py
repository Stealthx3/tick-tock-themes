#!/usr/bin/env python3
# SPDX-FileCopyrightText: Tick-Tock contributors
# SPDX-License-Identifier: GPL-2.0-or-later
"""Rewrite Breeze GTK's compiled GTK 4 stylesheet in the syntax GTK 4.16 and
later reads without deprecation warnings (docs/gtk-theme.md).

GTK 4.22 deprecates named colors (`@name`) and the color functions alpha(),
mix(), shade(), lighter() and darker(); with GTK_DEBUG=css it warns about
each of the 1100 or so uses in Breeze GTK's sheet. Ember's colors are fixed,
so every use that resolves to a color is written out as that color, computed
the way GTK computes it. A function over a color only known at run time
(currentColor) becomes the matching color-mix().

The @define-color lines stay, with their values resolved, so apps that look a
named color up (theme_bg_color, theme_selected_bg_color, ...) still find it:
defining one draws no warning, only using one does.

Usage: modernize-gtk4.py [--drop-defines] [--prepend <file.css>] <in.css> <out.css>
  --drop-defines   leave the @define-color lines out (a sheet that only uses
                   the colors, as libadwaita's controls do)
  --prepend        put this file's text first
"""

import colorsys
import re
import sys

FUNCTIONS = ("alpha", "mix", "shade", "lighter", "darker")
KEYWORDS = {
    "transparent": (0.0, 0.0, 0.0, 0.0),
    "white": (1.0, 1.0, 1.0, 1.0),
    "black": (0.0, 0.0, 0.0, 1.0),
}


class CssError(Exception):
    pass


def split_args(text):
    """Split a function's argument text at its top-level commas."""
    args, depth, start = [], 0, 0
    for i, ch in enumerate(text):
        if ch == "(":
            depth += 1
        elif ch == ")":
            depth -= 1
        elif ch == "," and depth == 0:
            args.append(text[start:i].strip())
            start = i + 1
    args.append(text[start:].strip())
    return args


def matching_paren(text, open_at):
    depth = 0
    for i in range(open_at, len(text)):
        if text[i] == "(":
            depth += 1
        elif text[i] == ")":
            depth -= 1
            if depth == 0:
                return i
    raise CssError("unbalanced parentheses at offset %d" % open_at)


def parse_literal(token):
    """A color written out (#hex, rgb(), rgba(), a keyword) as (r, g, b, a), or None."""
    token = token.strip()
    if token in KEYWORDS:
        return KEYWORDS[token]
    m = re.fullmatch(r"#([0-9a-fA-F]{3,8})", token)
    if m:
        h = m.group(1)
        if len(h) in (3, 4):
            h = "".join(c * 2 for c in h)
        if len(h) not in (6, 8):
            return None
        channels = [int(h[i:i + 2], 16) / 255 for i in range(0, len(h), 2)]
        return tuple(channels + [1.0] * (4 - len(channels)))
    m = re.fullmatch(r"rgba?\(([^()]*)\)", token)
    if m:
        parts = [p.strip() for p in re.split(r"[,\s/]+", m.group(1).strip()) if p.strip()]
        if len(parts) not in (3, 4):
            return None
        def channel(p):
            return float(p[:-1]) / 100 if p.endswith("%") else float(p) / 255
        rgb = [channel(p) for p in parts[:3]]
        alpha = 1.0
        if len(parts) == 4:
            a = parts[3]
            alpha = float(a[:-1]) / 100 if a.endswith("%") else float(a)
        return (rgb[0], rgb[1], rgb[2], alpha)
    return None


def clamp(x):
    return max(0.0, min(1.0, x))


def shade(c, factor):
    # As GTK's shade(): lightness and saturation in HLS scaled by the factor.
    h, l, s = colorsys.rgb_to_hls(c[0], c[1], c[2])
    r, g, b = colorsys.hls_to_rgb(h, clamp(l * factor), clamp(s * factor))
    return (r, g, b, c[3])


def write(c):
    r, g, b = (round(clamp(x) * 255) for x in c[:3])
    a = clamp(c[3])
    if a >= 0.9995:
        return "#%02x%02x%02x" % (r, g, b)
    return "rgba(%d, %d, %d, %s)" % (r, g, b, ("%.3f" % a).rstrip("0").rstrip("."))


def percent(x):
    return ("%.2f" % (x * 100)).rstrip("0").rstrip(".") + "%"


class Sheet:
    def __init__(self, text):
        self.text = text
        self.defines = {}  # name -> raw value
        self.resolved = {}  # name -> (r, g, b, a)
        for m in re.finditer(r"@define-color\s+([\w-]+)\s+([^;]+);", text):
            self.defines[m.group(1)] = m.group(2).strip()

    def color_of(self, name, seen=()):
        if name in self.resolved:
            return self.resolved[name]
        if name not in self.defines:
            raise CssError("@%s is used but never defined" % name)
        if name in seen:
            raise CssError("@%s is defined through itself" % name)
        value = self.evaluate(self.defines[name], seen + (name,))
        if value is None:
            raise CssError("@%s does not resolve to a color" % name)
        self.resolved[name] = value
        return value

    def evaluate(self, expr, seen=()):
        """A color expression's value, or None when it depends on currentColor."""
        expr = expr.strip()
        if expr.startswith("@"):
            return self.color_of(expr[1:], seen)
        literal = parse_literal(expr)
        if literal is not None:
            return literal
        m = re.fullmatch(r"(\w+)\((.*)\)", expr, re.S)
        if not m or m.group(1) not in FUNCTIONS:
            return None
        name, args = m.group(1), split_args(m.group(2))
        if name == "alpha":
            c = self.evaluate(args[0], seen)
            return None if c is None else (c[0], c[1], c[2], clamp(c[3] * float(args[1])))
        if name == "mix":
            a, b, f = self.evaluate(args[0], seen), self.evaluate(args[1], seen), float(args[2])
            if a is None or b is None:
                return None
            return tuple(x + (y - x) * f for x, y in zip(a, b))
        c = self.evaluate(args[0], seen)
        if c is None:
            return None
        factor = {"lighter": 1.3, "darker": 0.7}.get(name)
        return shade(c, float(args[1]) if factor is None else factor)

    def rewrite_expr(self, expr):
        """One color expression in today's syntax."""
        value = self.evaluate(expr)
        if value is not None:
            return write(value)
        m = re.fullmatch(r"(\w+)\((.*)\)", expr.strip(), re.S)
        if not m:
            return self.rewrite(expr)
        name, args = m.group(1), split_args(m.group(2))
        if name == "alpha":
            return "color-mix(in srgb, %s %s, transparent)" % (self.rewrite_expr(args[0]), percent(float(args[1])))
        if name == "mix":
            f = float(args[2])
            return "color-mix(in srgb, %s %s, %s %s)" % (
                self.rewrite_expr(args[0]), percent(1 - f), self.rewrite_expr(args[1]), percent(f))
        raise CssError("%s() of a color known only at run time: %s" % (name, expr))

    def rewrite(self, text):
        """Every named color and old color function in `text` written out."""
        out, i = [], 0
        pattern = re.compile(r"@([\w-]+)|\b(%s)\(" % "|".join(FUNCTIONS))
        while True:
            m = pattern.search(text, i)
            if not m:
                out.append(text[i:])
                return "".join(out)
            out.append(text[i:m.start()])
            if m.group(1):
                word = m.group(1)
                if word in ("define-color", "import", "media", "keyframes", "charset", "font-face"):
                    out.append(m.group(0))
                    i = m.end()
                    continue
                out.append(write(self.color_of(word)))
                i = m.end()
                continue
            close = matching_paren(text, m.end() - 1)
            out.append(self.rewrite_expr(text[m.start():close + 1]))
            i = close + 1

    def modernized(self, keep_defines=True):
        # A define that names a color nobody defines is invalid, and GTK skips
        # it (Breeze GTK 6.8 has one, unfocused_insensitive_color, used
        # nowhere): leave it out. Using such a name stays an error.
        def define(m):
            try:
                value = write(self.color_of(m.group(1)))
                return "@define-color %s %s;" % (m.group(1), value) if keep_defines else ""
            except CssError as e:
                if "never defined" not in str(e):
                    raise
                print("modernize-gtk4: left out @%s: %s" % (m.group(1), e), file=sys.stderr)
                return ""
        # A declaration naming an undefined color is invalid too, and GTK
        # drops it (Breeze GTK 6.8: the selection-mode header bar's mix of
        # theme_titlebar_background): drop it here as well.
        def declaration(m):
            for name in re.findall(r"@([\w-]+)", m.group(0)):
                if name not in self.defines:
                    print("modernize-gtk4: left out \"%s\": @%s is never defined"
                          % (m.group(0).strip(), name), file=sys.stderr)
                    return ""
            return m.group(0)
        text = re.sub(r"(?<=[{;])[^{};@]*:[^{};]*@[^{};]*;", declaration, self.text)
        # Defines first, with their values written out; then everything else.
        body = re.sub(r"@define-color\s+([\w-]+)\s+([^;]+);", define, text)
        parts = re.split(r"(@define-color\s+[\w-]+\s+[^;]+;)", body)
        return "".join(p if p.startswith("@define-color") else self.rewrite(p) for p in parts)


def main():
    args = sys.argv[1:]
    keep_defines, prepend = True, ""
    while args and args[0].startswith("--"):
        option = args.pop(0)
        if option == "--drop-defines":
            keep_defines = False
        elif option == "--prepend" and args:
            with open(args.pop(0), encoding="utf-8") as f:
                prepend = f.read()
        else:
            sys.exit(__doc__)
    if len(args) != 2:
        sys.exit(__doc__)
    with open(args[0], encoding="utf-8") as f:
        sheet = Sheet(f.read())
    try:
        result = sheet.modernized(keep_defines)
    except CssError as e:
        sys.exit("modernize-gtk4: %s" % e)
    if not keep_defines:
        result = re.sub(r"\n\s*\n+", "\n\n", result).lstrip()
    with open(args[1], "w", encoding="utf-8") as f:
        f.write(prepend + result)


if __name__ == "__main__":
    main()
