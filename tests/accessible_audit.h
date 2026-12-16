// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// Accessibility audit of a settings page (release 1 plan task 7.1): every
// interactive item that is shown has a role and a name on the accessibility
// bus. Used by the settings tests; the walk is what an AT-SPI client sees.

#pragma once

#include <QAccessible>
#include <QAccessibleInterface>
#include <QQuickItem>
#include <QQmlContext>
#include <QQmlProperty>
#include <QQuickWindow>
#include <QTest>
#include <QStringList>

namespace AccessibleAudit
{
/// The runtime audit is strict on every supported Plasma. On a release outside
/// the supported range (the Plasma 6.3 CI job, TICKTOCK_EXPECT_PLASMA=
/// out-of-range) the older Qt and Kirigami build their accessible tree
/// differently (items are reported unnamed, twice, although the QML sets the
/// name), so the audit is left out there; accessible_source_test proves on
/// every platform that each control and page sets its name.
inline bool applies()
{
    if (qEnvironmentVariable("TICKTOCK_EXPECT_PLASMA") == QLatin1String("out-of-range")) {
        qInfo("accessibility audit skipped: Plasma outside the supported range; accessible_source_test covers the names");
        return false;
    }
    return true;
}

inline bool interactive(QAccessible::Role role)
{
    switch (role) {
    case QAccessible::Button:
    case QAccessible::CheckBox:
    case QAccessible::RadioButton:
    case QAccessible::ComboBox:
    case QAccessible::Slider:
    case QAccessible::SpinBox:
    case QAccessible::Dial:
    case QAccessible::EditableText:
    case QAccessible::PageTab:
    case QAccessible::MenuItem:
    case QAccessible::ListItem:
        return true;
    default:
        return false;
    }
}

/// A control's own parts (the text field inside a ComboBox) are not separate
/// controls: the ComboBox is what must be named.
inline bool insideCombo(QQuickItem *item)
{
    int depth = 0;
    for (QQuickItem *p = item->parentItem(); p && depth < 4; p = p->parentItem(), ++depth) {
        // By type too: a page's own component on it has another class name.
        if (p->inherits("QQuickComboBox") || QString::fromLatin1(p->metaObject()->className()).contains(QLatin1String("ComboBox")))
            return true;
    }
    return false;
}

/// "role: object" for every shown interactive item with no accessible name.
inline void collect(QQuickItem *item, QStringList &problems, int &interactiveSeen)
{
    if (!item->isVisible() || item->opacity() <= 0)
        return;
    if (QAccessibleInterface *iface = QAccessible::queryAccessibleInterface(item)) {
        if (!iface->state().invisible && interactive(iface->role()) && !insideCombo(item) && !item->property("readOnly").toBool()) {
            ++interactiveSeen;
            // Older Qt and Kirigami (Plasma 6.3, Debian 13) do not infer the
            // name from the control's text, so it must be set explicitly.
            const bool explicitName = !qmlContext(item) || !QQmlProperty(item, QStringLiteral("Accessible.name"), qmlContext(item)).read().toString().trimmed().isEmpty();
            if (!explicitName || iface->text(QAccessible::Name).trimmed().isEmpty())
                problems << QStringLiteral("%1 (role %2, %3)").arg(QString::fromLatin1(item->metaObject()->className())).arg(int(iface->role())).arg(item->objectName() + QLatin1String(" under ") + (item->parentItem() ? QString::fromLatin1(item->parentItem()->metaObject()->className()) : QString()) + QLatin1String(" text=") + item->property("text").toString());
        }
    }
    for (QQuickItem *child : item->childItems())
        collect(child, problems, interactiveSeen);
}

/// Shows the page in a window (the bus only knows shown items), walks it,
/// and takes it out again.
inline QStringList unnamed(QQuickItem *page, int *interactiveSeen = nullptr)
{
    QAccessible::setActive(true);
    QQuickWindow window;
    window.resize(720, 1100);
    page->setParentItem(window.contentItem());
    page->setSize(QSizeF(window.width(), window.height()));
    window.show();
    if (!QTest::qWaitForWindowExposed(&window))
        return {QStringLiteral("the window was never exposed")};
    QTest::qWait(300);
    QStringList problems;
    int seen = 0;
    collect(page, problems, seen);
    if (interactiveSeen)
        *interactiveSeen = seen;
    page->setParentItem(nullptr);
    return problems;
}
} // namespace AccessibleAudit
