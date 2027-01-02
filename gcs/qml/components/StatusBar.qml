pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import MiniGcs

Rectangle {
    id: root

    readonly property bool replay: Gcs.replay.active
    readonly property bool connected: Gcs.link.connected

    signal shortcutsClicked()

    implicitHeight: 48
    color: Theme.panel

    component Pill: Rectangle {
        id: pill
        property alias text: label.text
        property color tint: Theme.accent
        property bool blinking: false

        implicitWidth: label.implicitWidth + 20
        implicitHeight: 26
        radius: 4
        color: Qt.rgba(tint.r, tint.g, tint.b, 0.15)
        border.color: tint

        Label {
            id: label
            anchors.centerIn: parent
            color: pill.tint
            font.pixelSize: 12
            font.bold: true
            font.letterSpacing: 0.8
        }

        SequentialAnimation on opacity {
            running: pill.blinking
            loops: Animation.Infinite
            alwaysRunToEnd: true
            NumberAnimation { to: 0.35; duration: 450 }
            NumberAnimation { to: 1.0; duration: 450 }
        }
    }

    component Metric: Column {
        id: metric
        property string label
        property string value
        property color valueColor: Theme.text
        Accessible.role: Accessible.StaticText
        Accessible.name: label + " " + value
        SectionLabel { text: metric.label; font.pixelSize: 9 }
        Text {
            text: metric.value
            color: metric.valueColor
            font.pixelSize: 13
            font.family: Theme.monoFont
        }
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 16
        anchors.rightMargin: 16
        spacing: 12

        Text {
            text: "mini-gcs"
            color: Theme.text
            font.pixelSize: 17
            font.bold: true
        }
        Text {
            text: "v" + Qt.application.version
            color: Theme.textMuted
            font.pixelSize: 11
            Layout.alignment: Qt.AlignBaseline
        }

        Item { implicitWidth: 8 }

        Pill {
            text: root.replay ? qsTr("REPLAY") : root.connected ? qsTr("LINK OK") : qsTr("NO LINK")
            tint: root.replay ? Theme.replay : root.connected ? Theme.ok : Theme.danger
            blinking: !root.replay && !root.connected
        }
        Pill {
            text: Gcs.vehicle.modeName
            tint: Theme.accent
        }
        Pill {
            text: Gcs.vehicle.armed ? qsTr("ARMED") : qsTr("DISARMED")
            tint: Gcs.vehicle.armed ? Theme.danger : Theme.textMuted
        }
        Pill {
            visible: Gcs.vehicleOutsideFence
            text: qsTr("FENCE BREACH")
            tint: Theme.danger
            blinking: visible
        }

        Item { Layout.fillWidth: true }

        Row {
            visible: Gcs.link.recording
            spacing: 6
            Rectangle {
                anchors.verticalCenter: parent.verticalCenter
                width: 10
                height: 10
                radius: 5
                color: Theme.danger
                SequentialAnimation on opacity {
                    running: Gcs.link.recording
                    loops: Animation.Infinite
                    NumberAnimation { to: 0.2; duration: 600 }
                    NumberAnimation { to: 1.0; duration: 600 }
                }
            }
            Label {
                text: "REC"
                Accessible.name: qsTr("Recording")
                color: Theme.danger
                font.pixelSize: 12
                font.bold: true
            }
        }

        Metric { label: qsTr("Rate"); value: qsTr("%1 pkt/s").arg(Gcs.link.packetRate.toFixed(0)) }
        Metric { label: qsTr("Data"); value: (Gcs.link.byteRate / 1024).toFixed(1) + " KiB/s" }
        Metric {
            label: qsTr("Loss")
            value: Theme.formatPercent(Gcs.link.lossPercent, 1)
            valueColor: Gcs.link.lossPercent > 10 ? Theme.warning : Theme.text
        }
        Metric {
            label: qsTr("CRC err")
            value: Gcs.link.crcErrors
            valueColor: Gcs.link.crcErrors > 0 ? Theme.warning : Theme.text
        }
        Metric { label: qsTr("UDP"); value: ":" + Gcs.link.localPort }

        ToolButton {
            objectName: "shortcutsButton"
            text: "?"
            implicitWidth: 32
            implicitHeight: 32
            focusPolicy: Qt.TabFocus
            Accessible.name: qsTr("Keyboard shortcuts")
            ToolTip.visible: hovered
            ToolTip.delay: 500
            ToolTip.text: qsTr("Keyboard shortcuts")
            onClicked: root.shortcutsClicked()
        }
    }

    Rectangle {
        anchors.bottom: parent.bottom
        width: parent.width
        height: 1
        color: Theme.border
    }
}
