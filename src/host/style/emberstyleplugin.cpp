// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// The plugin Qt finds TickTockEmber in (QStyleFactory, kdeglobals
// [KDE] widgetStyle=TickTockEmber).

#include "emberstyle.h"

#include <QStylePlugin>

class EmberStylePlugin : public QStylePlugin
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID QStyleFactoryInterface_iid FILE "ticktockember.json")

public:
    QStyle *create(const QString &key) override
    {
        if (key.compare(QLatin1String("TickTockEmber"), Qt::CaseInsensitive) == 0) {
            return new EmberStyle;
        }
        return nullptr;
    }
};

#include "emberstyleplugin.moc"
