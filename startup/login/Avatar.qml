// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// A person's picture in an amber ring, or a drawn one without a picture.
// The picture is cut round on a Canvas, which every renderer can.

import QtQuick
import "dial/Geometry.js" as Geometry

Rectangle {
    id: avatar

    property real size: 160
    property string source: ""
    property bool focused: false
    readonly property var g: Geometry.login.avatar
    readonly property real unit: size / g.size
    // SDDM's own picture for everyone without one.
    readonly property bool own: source !== "" && !source.endsWith("/faces/.face.icon")

    width: size
    height: size
    radius: size / 2
    antialiasing: true
    color: g.fill
    border.color: focused ? Geometry.login.text : Geometry.login.accent
    border.width: g.edge * unit

    Image {
        visible: picture.status !== Image.Ready
        anchors.centerIn: parent
        width: avatar.g.glyph * avatar.unit
        height: width
        mipmap: true
        source: "images/person.png"
    }
    Image {
        // Says whether it can be shown, and how it is shaped.
        id: picture
        visible: false
        source: avatar.own ? avatar.source : ""
        // Not the whole of a photo straight from a camera.
        sourceSize: Qt.size(512, 512)
        fillMode: Image.PreserveAspectCrop
        asynchronous: true
        onStatusChanged: canvas.load()
    }
    Canvas {
        // It paints in logical pixels, so it is as large as its device pixels
        // and scaled back: its edge and the picture are sharp at every scale.
        id: canvas
        readonly property real inset: avatar.border.width - 0.5
        visible: picture.status === Image.Ready
        x: inset
        y: inset
        width: Math.round((avatar.width - 2 * inset) * Screen.devicePixelRatio)
        height: width
        scale: (avatar.width - 2 * inset) / Math.max(1, width)
        transformOrigin: Item.TopLeft
        onWidthChanged: load()
        onImageLoaded: requestPaint()
        // A canvas draws only what it has loaded itself, and resizes it roughly:
        // so it loads the picture as large as it draws it.
        property size pixels
        function load() {
            if (picture.status !== Image.Ready || width <= 0)
                return;
            const w = picture.implicitWidth, h = picture.implicitHeight, k = Math.max(width / w, height / h);
            pixels = Qt.size(Math.round(w * k), Math.round(h * k));
            unloadImage(picture.source);
            loadImage(picture.source, pixels);
            requestPaint();
        }
        onPaint: {
            const c = getContext("2d");
            c.reset();
            if (!isImageLoaded(picture.source))
                return;
            // The circle first, then the picture only where that is: the edge is
            // as smooth as the circle's, where clip() would leave steps.
            c.beginPath();
            c.arc(width / 2, height / 2, width / 2, 0, 2 * Math.PI);
            c.fill();
            c.globalCompositeOperation = "source-in";
            c.drawImage(picture.source, Math.round((width - pixels.width) / 2), Math.round((height - pixels.height) / 2), pixels.width, pixels.height);
        }
    }
}
