// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later

// The volume popup: the level as a number and a bar, while a dial changes it.

import QtQuick

Rectangle {
    id: overlay

    // 0 to 100; below 0 nothing is shown.
    property int volume: -1
    // One pixel of the 720 x 384 layout.
    property real unit: 1

    visible: volume >= 0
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
        text: "Volume " + overlay.volume + "%"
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
            width: parent.width * Math.min(100, Math.max(0, overlay.volume)) / 100
            height: parent.height
            radius: parent.radius
            color: "white"
        }
    }
}
