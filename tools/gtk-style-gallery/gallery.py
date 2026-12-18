#!/usr/bin/env python3
# SPDX-FileCopyrightText: Tick-Tock contributors
# SPDX-License-Identifier: GPL-2.0-or-later
#
# The GTK counterpart of tools/qt-style-gallery: the same controls, with the
# same made-up labels, in GTK 3, GTK 4 or libadwaita, so the GTK theme
# TickTockEmber can be held next to the Qt style TickTockEmber
# (docs/gtk-theme.md, "Matching the Qt style").
#
#   gallery.py --gtk 3|4 [--adw] [--menu] [--tooltip]
#
# It shows the window (and, with --menu, its menu open below the Menu button
# with "Hidden files" aimed; with --tooltip, the Button's tool tip) and prints
# "ready" once drawn; a screenshot tool takes it from there
# (tools/gtk-style-gallery/shoot.sh). The theme and font are GTK's settings'.

import argparse
import sys

import gi

parser = argparse.ArgumentParser()
parser.add_argument("--gtk", choices=["3", "4"], default="4")
parser.add_argument("--adw", action="store_true", help="libadwaita (GTK 4)")
parser.add_argument("--menu", action="store_true")
parser.add_argument("--tooltip", action="store_true")
args = parser.parse_args()

gi.require_version("Gtk", args.gtk + ".0")
from gi.repository import GLib, Gio, Gtk  # noqa: E402

GTK3 = args.gtk == "3"
if GTK3:
    from gi.repository import Gdk  # noqa: E402
if args.adw:
    gi.require_version("Adw", "1")
    from gi.repository import Adw  # noqa: E402

    Adw.init()


def add(box, child):
    if GTK3:
        box.pack_start(child, False, False, 0)
    else:
        box.append(child)


def column(title):
    frame = Gtk.Frame(label=title)
    box = Gtk.Box(orientation=Gtk.Orientation.VERTICAL, spacing=6)
    for side in ("top", "bottom", "start", "end"):
        getattr(box, "set_margin_" + side)(9)
    if GTK3:
        frame.add(box)
    else:
        frame.set_child(box)
    return frame, box


def row(spacing=6):
    return Gtk.Box(orientation=Gtk.Orientation.HORIZONTAL, spacing=spacing)


def button(label, toggle=False):
    b = Gtk.ToggleButton(label=label) if toggle else Gtk.Button(label=label)
    return b


def checks():
    frame, box = column("Check boxes and radios")
    for enabled in (True, False):
        for state in ("on", "off", "partial"):
            c = Gtk.CheckButton(label="checkbutton")
            c.set_active(state == "on")
            c.set_inconsistent(state == "partial")
            c.set_sensitive(enabled)
            add(box, c)
    for enabled in (True, False):
        first = None
        for on in (True, False):
            if GTK3:
                r = Gtk.RadioButton.new_with_label_from_widget(first, "radiobutton")
            else:
                r = Gtk.CheckButton(label="radiobutton")
                if first is not None:
                    r.set_group(first)
            first = first or r
            r.set_active(on)
            r.set_sensitive(enabled)
            add(box, r)
    # GTK has switches; Qt Widgets has none (docs/qt-style.md).
    for on in (True, False):
        line = row(8)
        s = Gtk.Switch()
        s.set_active(on)
        s.set_valign(Gtk.Align.CENTER)
        add(line, s)
        add(line, Gtk.Label(label="switch"))
        add(box, line)
    return frame


def menu_model():
    menu = Gio.Menu()
    first = Gio.Menu()
    first.append("New window", "win.new")
    first.append("Paste", "win.paste")
    menu.append_section(None, first)
    view = Gio.Menu()
    view.append("Icons", "win.view::icons")
    view.append("Details", "win.view::details")
    menu.append_section("View", view)
    toggles = Gio.Menu()
    toggles.append("Hidden files", "win.hidden")
    toggles.append("Previews", "win.previews")
    sort = Gio.Menu()
    sort.append("Name", "win.new")
    sort.append("Date", "win.new")
    toggles.append_submenu("Sort by", sort)
    menu.append_section(None, toggles)
    last = Gio.Menu()
    last.append("Properties", "win.new")
    menu.append_section(None, last)
    return menu


def gtk3_menu():
    menu = Gtk.Menu()
    accel = Gtk.AccelGroup()

    def item(text, key=None, check=None, group=None, sensitive=True):
        if group is not None:
            it = Gtk.RadioMenuItem.new_with_label(group, text)
        elif check is not None:
            it = Gtk.CheckMenuItem(label=text)
        else:
            it = Gtk.MenuItem(label=text)
        if check is not None:
            it.set_active(check)
        if key:
            k, mods = Gtk.accelerator_parse(key)
            it.add_accelerator("activate", accel, k, mods, Gtk.AccelFlags.VISIBLE)
        it.set_sensitive(sensitive)
        menu.append(it)
        return it

    item("New window", "<Control>n")
    item("Paste", "<Control>v", sensitive=False)
    menu.append(Gtk.SeparatorMenuItem())
    icons = item("Icons", group=[], check=True)
    item("Details", group=icons.get_group(), check=False)
    menu.append(Gtk.SeparatorMenuItem())
    aimed = item("Hidden files", "<Control>h", check=True)
    item("Previews", "F12", check=False)
    sort = item("Sort by")
    sub = Gtk.Menu()
    for name in ("Name", "Date"):
        sub.append(Gtk.MenuItem(label=name))
    sort.set_submenu(sub)
    menu.append(Gtk.SeparatorMenuItem())
    item("Properties", "<Alt>Return")
    menu.show_all()
    return menu, aimed


def buttons(window):
    frame, box = column("Buttons")
    add(box, button("Button"))
    default = button("Default")
    if GTK3:
        default.set_can_default(True)
        window.default_button = default
    else:
        window.set_default_widget(default)
    add(box, default)
    suggested = button("Suggested")
    suggested.get_style_context().add_class("suggested-action") if GTK3 else suggested.add_css_class("suggested-action")
    add(box, suggested)
    t = button("Toggled", toggle=True)
    t.set_active(True)
    add(box, t)
    p = button("Pressed")
    p.set_state_flags(Gtk.StateFlags.ACTIVE, False)
    window.pressed = p
    add(box, p)
    td = button("Toggled, disabled", toggle=True)
    td.set_active(True)
    td.set_sensitive(False)
    add(box, td)
    d = button("Disabled")
    d.set_sensitive(False)
    add(box, d)
    m = Gtk.MenuButton(label="Menu")
    if GTK3:
        menu, aimed = gtk3_menu()
        m.set_popup(menu)
        window.menu = (m, menu, aimed)
    else:
        m.set_menu_model(menu_model())
        window.menu = (m, None, None)
    add(box, m)
    days = row(6)
    for day in ("M", "T", "W", "T", "F"):
        b = button(day, toggle=True)
        b.set_active(day != "W")
        b.set_size_request(28, 28)
        (b.get_style_context().add_class if GTK3 else b.add_css_class)("circular")
        add(days, b)
    add(box, days)
    tools = row(6)
    for name, icon in (("Icons", "view-list-icons"), ("Details", "view-list-details")):
        b = Gtk.ToggleButton()
        inner = row(4)
        img = Gtk.Image.new_from_icon_name(icon, Gtk.IconSize.BUTTON) if GTK3 else Gtk.Image.new_from_icon_name(icon)
        add(inner, img)
        add(inner, Gtk.Label(label=name))
        if GTK3:
            b.add(inner)
        else:
            b.set_child(inner)
        b.set_relief(Gtk.ReliefStyle.NONE) if GTK3 else b.add_css_class("flat")
        b.set_active(name == "Icons")
        add(tools, b)
    add(box, tools)
    actions = row(6)
    discard = button("Discard")
    (discard.get_style_context().add_class if GTK3 else discard.add_css_class)("destructive-action")
    add(actions, discard)
    add(actions, button("Cancel"))
    add(box, actions)
    window.tooltip_target = box.get_first_child() if not GTK3 else box.get_children()[0]
    window.tooltip_target.set_tooltip_text("A tool tip")
    return frame


def fields():
    frame, box = column("Breeze's, 8 px corners")
    combo = Gtk.ComboBoxText()
    for name in ("Left", "Middle", "Right"):
        combo.append_text(name)
    combo.set_active(0)
    add(box, combo)
    entry = Gtk.Entry()
    entry.set_text("entry")
    add(box, entry)
    # The focused field: Breeze's focus ring.
    GLib.idle_add(lambda: entry.grab_focus_without_selecting() and False)
    search = Gtk.SearchEntry()
    search.set_placeholder_text("Search")
    add(box, search)
    spin = Gtk.SpinButton.new_with_range(0, 99, 1)
    spin.set_value(50)
    add(box, spin)
    scale = Gtk.Scale.new_with_range(Gtk.Orientation.HORIZONTAL, 0, 100, 1)
    scale.set_draw_value(False)
    scale.set_value(40)
    add(box, scale)
    progress = Gtk.ProgressBar()
    progress.set_fraction(0.5)
    add(box, progress)
    tabs = Gtk.Notebook()
    for n in (1, 2):
        tabs.append_page(Gtk.Label(label="page %d" % n), Gtk.Label(label="page %d" % n))
    add(box, tabs)
    return frame


def lists():
    frame, box = column("Lists")
    store = Gtk.ListStore(str, str)
    for i, name in enumerate(["Documents", "Music", "Pictures", "Projects", "Videos", "Notes", "Recipes", "Travel", "Archive", "Letters"]):
        store.append([name, "%d items" % (3 + i * 2)])
    view = Gtk.TreeView(model=store)
    for i, title in enumerate(("Name", "Size")):
        view.append_column(Gtk.TreeViewColumn(title, Gtk.CellRendererText(), text=i))
    view.get_selection().select_path(Gtk.TreePath.new_from_string("1"))
    scroller = Gtk.ScrolledWindow()
    scroller.set_size_request(200, 170)
    scroller.set_policy(Gtk.PolicyType.NEVER, Gtk.PolicyType.ALWAYS)
    if GTK3:
        scroller.set_shadow_type(Gtk.ShadowType.IN)
        scroller.set_overlay_scrolling(False)
        scroller.add(view)
    else:
        scroller.set_has_frame(True)
        scroller.set_overlay_scrolling(False)
        scroller.set_child(view)
    add(box, scroller)
    return frame


def build(app=None):
    if GTK3:
        window = Gtk.Window(title="GTK controls")
    else:
        window = Gtk.ApplicationWindow(application=app, title="GTK controls")
    grid = Gtk.Grid(column_spacing=9, row_spacing=9)
    for side in ("top", "bottom", "start", "end"):
        getattr(grid, "set_margin_" + side)(9)
    grid.attach(checks(), 0, 0, 1, 1)
    grid.attach(buttons(window), 1, 0, 1, 1)
    grid.attach(fields(), 2, 0, 1, 1)
    grid.attach(lists(), 3, 0, 1, 1)
    if GTK3:
        window.add(grid)
        window.connect("destroy", Gtk.main_quit)
        window.show_all()
        window.default_button.grab_default()
    else:
        for name in ("new", "paste", "hidden", "previews"):
            state = None if name in ("new", "paste") else GLib.Variant.new_boolean(name == "hidden")
            action = Gio.SimpleAction.new_stateful(name, None, state) if state is not None else Gio.SimpleAction.new(name, None)
            action.set_enabled(name != "paste")
            window.add_action(action)
        window.add_action(Gio.SimpleAction.new_stateful("view", GLib.VariantType.new("s"), GLib.Variant.new_string("icons")))
        window.set_child(grid)
        window.present()
    GLib.timeout_add(700, lambda: after_shown(window))
    return window


def find(widget, test):
    if test(widget):
        return widget
    child = widget.get_first_child()
    while child is not None:
        found = find(child, test)
        if found is not None:
            return found
        child = child.get_next_sibling()
    return None


def dump(widget, depth=0):
    # GTK_GALLERY_DUMP=1: the popover's widgets and style classes, for writing
    # the sheet's selectors.
    print("  " * depth + widget.get_css_name() + "".join("." + c for c in widget.get_css_classes()), file=sys.stderr)
    child = widget.get_first_child()
    while child is not None:
        dump(child, depth + 1)
        child = child.get_next_sibling()


def after_shown(window):
    button = window.menu[0]
    if args.menu:
        if GTK3:
            _, menu, aimed = window.menu
            menu.popup_at_widget(button, Gdk.Gravity.SOUTH_WEST, Gdk.Gravity.NORTH_WEST, None)
            GLib.timeout_add(400, lambda: (menu.select_item(aimed), GLib.timeout_add(500, ready))[0] and False)
            return False
        button.popup()

        def aim():
            popover = button.get_popover()
            if GLib.getenv("GTK_GALLERY_DUMP"):
                dump(popover)
            # The popover menu aims the item that has the focus, as under the
            # pointer.
            target = find(popover, lambda w: isinstance(w, Gtk.Label) and w.get_label() == "Hidden files")
            if target is not None:
                target.get_parent().grab_focus()
            GLib.timeout_add(500, ready)
            return False

        GLib.timeout_add(500, aim)
        return False
    if args.tooltip:
        # The harness moves the pointer onto the Button: where it is in the window.
        target = window.tooltip_target
        if GTK3:
            x, y = target.translate_coordinates(window, 10, 10)
        else:
            gi.require_version("Graphene", "1.0")
            from gi.repository import Graphene

            ok, point = target.compute_point(window, Graphene.Point().init(10, 10))
            x, y = int(point.x), int(point.y)
        print("tooltip-at %d %d" % (x, y), flush=True)
    ready()
    return False


def ready():
    print("ready", flush=True)
    return False


if GTK3:
    build()
    Gtk.main()
else:
    app = (Adw.Application if args.adw else Gtk.Application)(application_id="org.ticktock.GtkGallery", flags=Gio.ApplicationFlags.NON_UNIQUE)
    app.connect("activate", build)
    sys.exit(app.run([sys.argv[0]]))
