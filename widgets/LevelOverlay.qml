// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later

// The level popup: a name, the level as a number and a bar, while a dial changes it (the volume today; the brightness later).
// The name arrives already written by the daemon: this widget never chooses a word, so it needs no translation of its own.

import QtQuick

Rectangle {
    id: overlay

    // 0 to 100; below 0 nothing is shown.
    property int level: -1
    // What the level is of, e.g. "Volume".
    property string label: ""
    // One pixel of the 720 x 384 layout.
    property real unit: 1

    visible: level >= 0
    width: 420 * unit
    height: 150 * unit
    radius: 18 * unit
    color: "#e6000000"

    Text {
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.top: parent.top
        anchors.topMargin: 14 * overlay.unit
        color: "white"
        font.pixelSize: 56 * overlay.unit
        font.bold: true
        text: (overlay.label !== "" ? overlay.label + " " : "") + overlay.level + "%"
    }
    Rectangle {
        id: track
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 24 * overlay.unit
        width: parent.width - 48 * overlay.unit
        height: 22 * overlay.unit
        radius: height / 2
        color: "#44ffffff"

        Rectangle {
            width: parent.width * Math.min(100, Math.max(0, overlay.level)) / 100
            height: parent.height
            radius: parent.radius
            color: "white"
        }
    }
}
