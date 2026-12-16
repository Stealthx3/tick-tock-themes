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
        // A canvas draws only what it has loaded itself.
        onStatusChanged: if (status === Image.Ready) canvas.loadImage(source)
    }
    Canvas {
        id: canvas
        visible: picture.status === Image.Ready
        anchors.fill: parent
        anchors.margins: avatar.border.width - 0.5
        onWidthChanged: requestPaint()
        onImageLoaded: requestPaint()
        onPaint: {
            const c = getContext("2d");
            c.reset();
            if (!isImageLoaded(picture.source))
                return;
            c.beginPath();
            c.arc(width / 2, height / 2, width / 2, 0, 2 * Math.PI);
            c.clip();
            const w = picture.implicitWidth, h = picture.implicitHeight, k = Math.max(width / w, height / h);
            c.drawImage(picture.source, (width - w * k) / 2, (height - h * k) / 2, w * k, h * k);
        }
    }
}
