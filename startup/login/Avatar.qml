// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// A person's picture in an amber ring, or a drawn one where no picture can be
// shown: none was chosen, or the files are gone, unreadable or broken.
// The picture is cut round on a Canvas, which every renderer can.

import QtQuick
import "dial/Geometry.js" as Geometry

Rectangle {
    id: avatar

    property real size: 160
    property string source: ""
    /// A picture to try before `source`, for a caller that knows a better one
    /// (the login screen). `source` is next where this can't be shown.
    property string preferred: ""
    property bool focused: false
    readonly property var g: Geometry.login.avatar
    readonly property real unit: size / g.size
    /// `source` is a picture of theirs, not SDDM's own for everyone without one.
    /// The lock screen reads it too (tick-tock-shell, EmberLockScreenUi.qml): it
    /// decides whether the unlock animation gets the picture.
    readonly property bool own: theirs(source)
    function theirs(file) { return file !== "" && !file.endsWith("/faces/.face.icon"); }
    readonly property var pictures: [preferred, source].filter((file, i, all) => theirs(file) && all.indexOf(file) === i)
    onPicturesChanged: picture.tried = 0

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
        property int tried: 0
        source: tried < avatar.pictures.length ? avatar.pictures[tried] : ""
        // Not the whole of a photo straight from a camera.
        sourceSize: Qt.size(512, 512)
        fillMode: Image.PreserveAspectCrop
        asynchronous: true
        onStatusChanged: {
            if (status === Image.Error)
                Qt.callLater(next); // not from within the change of its own source
            canvas.load();
        }
        function next() {
            if (status === Image.Error && tried < avatar.pictures.length)
                ++tried;
        }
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
