// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later

// "Actions without a press" of the Dials tab, as a SIMULATION (`bosun --simulate-dials`): the left dial changes a volume, the right dial the brightness of the
// ticked targets together. Everything lives in memory in DialActionsSimulation: no device is read or written, no file saved (design:
// docs/design/dials-actions-without-press.md). QML only draws and forwards the clicks; the rules are galleond::turnBrightness.
pragma ComponentBehavior: Bound

import QtQuick

Column {
    id: panel
    property var store: null // the DialActionsStore: the choices, saved
    property var sim: null // the DialActionsSimulation, only in a `--simulate-dials` run: the levels, the preview and the two simulated conditions
    spacing: 12

    // The choice as drawn: from the simulation when there is one (in memory), else from the saved choices.
    readonly property bool volumeOn: sim !== null ? sim.volumeTicked : (store !== null ? store.volume : true)
    readonly property bool rightBrightnessOn: sim !== null ? sim.rightBrightness : (store !== null && store.rightBrightness)
    readonly property bool monitorOn: sim !== null ? sim.monitorTicked : (store !== null && store.monitor)
    readonly property bool moduleOn: sim !== null ? sim.moduleTicked : (store !== null && store.module)
    readonly property bool rgbOn: sim !== null ? sim.rgbTicked : (store !== null && store.rgb)
    signal answered(string error)
    function setVolume(on) { if (sim !== null) sim.volumeTicked = on; else if (store !== null) answered(store.setVolume(on)) }
    function setRightBrightness(on) { if (sim !== null) sim.rightBrightness = on; else if (store !== null) answered(store.setRightBrightness(on)) }
    function setMonitor(on) { if (sim !== null) sim.monitorTicked = on; else if (store !== null) answered(store.setMonitor(on)) }
    function setModule(on) { if (sim !== null) sim.moduleTicked = on; else if (store !== null) answered(store.setModule(on)) }
    function setRgb(on) { if (sim !== null) sim.rgbTicked = on; else if (store !== null) answered(store.setRgb(on)) }

    // A checkbox with a short description under it and, on the right, a level.
    component Check: Item {
        id: check
        property string label: ""
        property string hint: ""
        property bool ticked: false
        property bool usable: true
        property int level: -1 // shown on the right when 0 or more
        property int indent: 0 // moves the box, the label and the hint to the right: the option belongs to the choice above
        signal toggled()
        width: parent ? parent.width : 300
        height: box.height + hintText.height + 8
        opacity: usable ? 1 : 0.55
        activeFocusOnTab: usable
        Accessible.role: Accessible.CheckBox
        Accessible.name: label
        Accessible.checkable: true
        Accessible.checked: ticked
        Accessible.onPressAction: if (usable) toggled()
        Keys.onSpacePressed: if (usable) toggled()
        Row {
            id: box
            x: check.indent
            spacing: 10
            Rectangle {
                width: 20
                height: 20
                radius: 3
                color: check.ticked ? "#2e7d32" : "#202a38"
                border.color: check.activeFocus ? "#ffb74d" : "#6d737c"
                Text {
                    anchors.centerIn: parent
                    textFormat: Text.PlainText
                    color: "white"
                    text: check.ticked ? "✓" : ""
                }
            }
            Text {
                width: check.width - 30 - check.indent - levelText.width
                wrapMode: Text.Wrap
                textFormat: Text.PlainText
                color: "white"
                font.pixelSize: 14
                text: check.label
            }
        }
        Text {
            id: levelText
            anchors.right: parent.right
            textFormat: Text.PlainText
            visible: check.level >= 0
            color: "#9aa0a6"
            font.pixelSize: 13
            text: check.level >= 0 ? check.level + " %" : ""
        }
        Text {
            id: hintText
            anchors.top: box.bottom
            anchors.topMargin: 4
            x: 30 + check.indent
            width: check.width - 30 - check.indent
            wrapMode: Text.Wrap
            textFormat: Text.PlainText
            color: "#9aa0a6"
            font.pixelSize: 13
            text: check.hint
        }
        MouseArea {
            anchors.fill: parent
            enabled: check.usable
            onClicked: { check.forceActiveFocus(); check.toggled() }
        }
    }

    // One of two exclusive choices, drawn as a radio button (a ring with a dot) with its hint below, as Check draws a box. The parent decides what is chosen
    // (`ticked`); choosing only says `toggled`, so a choice is never left without an answer and the other one lets go because the parent's state changes.
    component Radio: Item {
        id: radio
        property string label: ""
        property string hint: ""
        property bool ticked: false
        property bool usable: true
        signal toggled()
        width: parent ? parent.width : 300
        height: line.height + hintText.height + 8
        opacity: usable ? 1 : 0.55
        activeFocusOnTab: usable
        Accessible.role: Accessible.RadioButton
        Accessible.name: label
        Accessible.checkable: true
        Accessible.checked: ticked
        Accessible.onPressAction: if (usable) toggled()
        Keys.onSpacePressed: if (usable) toggled()
        Row {
            id: line
            spacing: 10
            Rectangle {
                width: 20
                height: 20
                radius: 10
                color: "transparent"
                border.width: radio.activeFocus ? 3 : 2
                border.color: radio.activeFocus ? "#64b5f6" : radio.ticked ? "#2e7d32" : "#7d8591"
                Rectangle {
                    anchors.centerIn: parent
                    width: 8
                    height: 8
                    radius: 4
                    color: "#a5d6a7"
                    visible: radio.ticked
                }
            }
            Text {
                width: radio.width - 30
                wrapMode: Text.Wrap
                textFormat: Text.PlainText
                color: "white"
                font.pixelSize: 14
                text: radio.label
            }
        }
        Text {
            id: hintText
            anchors.top: line.bottom
            anchors.topMargin: 4
            x: 30
            width: radio.width - 30
            wrapMode: Text.Wrap
            textFormat: Text.PlainText
            color: "#9aa0a6"
            font.pixelSize: 13
            text: radio.hint
        }
        MouseArea {
            anchors.fill: parent
            enabled: radio.usable
            onClicked: { radio.forceActiveFocus(); radio.toggled() }
        }
    }

    // One dial of the preview: a ring of light around a knob, and two buttons that turn it.
    component Dial: Column {
        id: dial
        property string title: ""
        property color ringColor: "white"
        property string minusName: ""
        property string plusName: ""
        property string minusObject: ""
        property string plusObject: ""
        signal turned(int notches)
        spacing: 6
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            textFormat: Text.PlainText
            color: "#9aa0a6"
            font.pixelSize: 13
            text: dial.title
        }
        Rectangle {
            anchors.horizontalCenter: parent.horizontalCenter
            width: 64
            height: 64
            radius: 32
            color: "#2a2c30"
            border.color: dial.ringColor
            border.width: 4
            Rectangle {
                anchors.centerIn: parent
                width: 36
                height: 36
                radius: 18
                color: "#3a3f47"
            }
        }
        Row {
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: 8
            Pill {
                objectName: dial.minusObject
                text: "−"
                Accessible.name: dial.minusName
                onClicked: dial.turned(-1)
            }
            Pill {
                objectName: dial.plusObject
                text: "+"
                Accessible.name: dial.plusName
                onClicked: dial.turned(1)
            }
        }
    }

    Text {
        color: "white"
        font.pixelSize: 16
        font.bold: true
        text: qsTr("Actions without a press")
    }
    Text {
        width: parent.width
        wrapMode: Text.Wrap
        color: "#9aa0a6"
        font.pixelSize: 14
        text: qsTr("Turn the dials directly, without pressing them. The actions with a press stay unchanged.")
    }
    Text {
        width: parent.width
        wrapMode: Text.Wrap
        color: "#ffb74d"
        font.pixelSize: 14
        text: panel.sim !== null ? qsTr("Simulation: nothing is changed on your computer, the module or the keyboard.")
            : Qt.platform.os === "windows" ? qsTr("Your choices are saved. The volume, the mode of the right dial and the brightness of the module, of the RGB part and of the main screen apply now.")
            : qsTr("Your choices are saved. The volume, the mode of the right dial and the brightness of the module and of the RGB part apply now; the main screen is applied on Windows only for now.")
    }
    Row {
        width: parent.width
        spacing: 16
        Column {
            width: (parent.width - 33) / 2
            spacing: 8
            Text {
                color: "white"
                font.pixelSize: 14
                font.bold: true
                text: qsTr("Left dial: volume")
            }
            Check {
                objectName: "actionsVolume"
                label: qsTr("Set the system volume")
                hint: qsTr("Default audio output, even with no media player open.")
                ticked: panel.volumeOn
                onToggled: panel.setVolume(!panel.volumeOn)
            }
            Text {
                width: parent.width
                wrapMode: Text.Wrap
                color: "#9aa0a6"
                font.pixelSize: 13
                text: qsTr("The volume level is shown on the LCD screen while you turn the dial.")
            }
        }
        Rectangle {
            width: 1
            height: parent.height
            color: "#3d4044"
        }
        Column {
            width: (parent.width - 33) / 2
            spacing: 8
            Text {
                color: "white"
                font.pixelSize: 14
                font.bold: true
                text: qsTr("Right dial: one mode or the other")
            }
            Radio {
                objectName: "actionsRightSeek"
                label: qsTr("Move forward and back in the media")
                hint: qsTr("What the dial always did: 5 seconds per notch.")
                ticked: !panel.rightBrightnessOn
                onToggled: panel.setRightBrightness(false)
            }
            Radio {
                objectName: "actionsRightBrightness"
                label: qsTr("Change the brightness")
                hint: qsTr("The media is then no longer scrolled by this dial. Switch back here at any time.")
                ticked: panel.rightBrightnessOn
                onToggled: panel.setRightBrightness(true)
            }
            Check {
                objectName: "actionsMonitor"
                indent: 28
                label: qsTr("Set the brightness of the main screen")
                hint: panel.sim === null ? qsTr("Through DDC/CI, when the screen answers it.")
                    : panel.sim.monitorAnswers ? qsTr("DDC/CI control available.") : qsTr("Not available: this screen does not answer DDC/CI.")
                usable: panel.rightBrightnessOn && (panel.sim === null || panel.sim.monitorAnswers)
                ticked: panel.monitorOn
                level: panel.sim !== null ? panel.sim.monitorLevel : -1
                onToggled: panel.setMonitor(!panel.monitorOn)
            }
            Check {
                objectName: "actionsModule"
                indent: 28
                usable: panel.rightBrightnessOn
                label: qsTr("Set the brightness of the module")
                hint: qsTr("LCD screen, LCD keys and lit rings.")
                ticked: panel.moduleOn
                level: panel.sim !== null ? panel.sim.moduleLevel : -1
                onToggled: panel.setModule(!panel.moduleOn)
            }
            Check {
                objectName: "actionsRgb"
                indent: 28
                label: qsTr("Set the brightness of the RGB part")
                hint: panel.sim === null || panel.sim.rgbAvailable ? qsTr("Keyboard lighting, outside the 24-hour brightness curve.") : qsTr("Not available while the 24-hour brightness curve is on.")
                usable: panel.rightBrightnessOn && (panel.sim === null || panel.sim.rgbAvailable)
                ticked: panel.rgbOn
                level: panel.sim !== null ? panel.sim.rgbLevel : -1
                onToggled: panel.setRgb(!panel.rgbOn)
            }
            Text {
                width: parent.width
                wrapMode: Text.Wrap
                color: "#9aa0a6"
                font.pixelSize: 13
                text: qsTr("At the first notch, the chosen targets go to their lowest level. Then they change together by steps of 10 points, never below 10 %.")
            }
        }
    }
    Rectangle {
        visible: panel.sim !== null
        width: parent.width
        height: previewRow.height + 24
        color: "#16181b"
        border.color: "#3d4044"
        radius: 4
        Row {
            id: previewRow
            anchors.centerIn: parent
            spacing: 28
            Dial {
                title: qsTr("Left dial")
                ringColor: "#2e7d32"
                minusObject: "leftDialMinus"
                plusObject: "leftDialPlus"
                minusName: qsTr("Turn the left dial down")
                plusName: qsTr("Turn the left dial up")
                onTurned: notches => panel.sim.turnLeft(notches)
            }
            Rectangle {
                objectName: "lcdPreview"
                width: 230
                height: 118
                color: "#05070a"
                border.color: "#5a5f66"
                border.width: 3
                radius: 4
                Text {
                    objectName: "lcdHint"
                    anchors.centerIn: parent
                    width: parent.width - 24
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.Wrap
                    visible: panel.sim === null || panel.sim.lcdLevel < 0
                    textFormat: Text.PlainText
                    color: "#6d737c"
                    font.pixelSize: 13
                    text: qsTr("Turn a dial to see its level here.")
                }
                Column {
                    anchors.centerIn: parent
                    width: parent.width - 24
                    spacing: 6
                    visible: panel.sim !== null && panel.sim.lcdLevel >= 0
                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        textFormat: Text.PlainText
                        color: "white"
                        font.pixelSize: 13
                        text: panel.sim !== null ? panel.sim.lcdLabel : ""
                    }
                    Text {
                        objectName: "lcdLevel"
                        anchors.horizontalCenter: parent.horizontalCenter
                        textFormat: Text.PlainText
                        color: "white"
                        font.pixelSize: 34
                        font.bold: true
                        text: panel.sim !== null && panel.sim.lcdLevel >= 0 ? panel.sim.lcdLevel + " %" : ""
                    }
                    Rectangle {
                        width: parent.width
                        height: 8
                        radius: 4
                        color: "#33ffffff"
                        Rectangle {
                            width: parent.width * Math.min(100, Math.max(0, panel.sim !== null ? panel.sim.lcdLevel : 0)) / 100
                            height: parent.height
                            radius: 4
                            color: "#ffb74d"
                        }
                    }
                }
            }
            Dial {
                title: qsTr("Right dial")
                ringColor: "white"
                minusObject: "rightDialMinus"
                plusObject: "rightDialPlus"
                minusName: qsTr("Turn the right dial down")
                plusName: qsTr("Turn the right dial up")
                onTurned: notches => panel.sim.turnRight(notches)
            }
        }
    }
    Text {
        visible: panel.sim !== null
        width: parent.width
        wrapMode: Text.Wrap
        color: "#9aa0a6"
        font.pixelSize: 13
        text: qsTr("Interactive preview of the LCD screen and the dials (simulation).")
    }
    Row {
        visible: panel.sim !== null
        spacing: 24
        Check {
            objectName: "simMonitorAnswers"
            width: 280
            label: qsTr("Simulate a DDC/CI compatible screen")
            ticked: panel.sim !== null && panel.sim.monitorAnswers
            onToggled: panel.sim.monitorAnswers = !panel.sim.monitorAnswers
        }
        Check {
            objectName: "simRgbCurve"
            width: 280
            label: qsTr("Simulate an active 24-hour RGB curve")
            ticked: panel.sim !== null && panel.sim.rgbCurveOn
            onToggled: panel.sim.rgbCurveOn = !panel.sim.rgbCurveOn
        }
    }
}
