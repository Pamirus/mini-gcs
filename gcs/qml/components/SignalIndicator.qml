pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import MiniGcs

Rectangle {
    id: root

    property real rssi: -120
    property real lossPercent: 0
    property bool active: true

    readonly property int bars: active ? Math.max(0, Math.min(5, Math.round((rssi + 100) / 10))) : 0
    readonly property color levelColor: !active ? Theme.textMuted
                                       : bars <= 1 ? Theme.danger
                                       : bars <= 2 ? Theme.warning : Theme.ok

    implicitHeight: 64
    radius: 6
    color: Theme.card
    Accessible.role: Accessible.StaticText
    Accessible.name: qsTr("Link") + " " + strengthLabel.text + " " + qualityLabel.text

    RowLayout {
        anchors.fill: parent
        anchors.margins: 10
        spacing: 10

        Row {
            spacing: 3
            Layout.alignment: Qt.AlignVCenter
            Repeater {
                model: 5
                delegate: Rectangle {
                    required property int index
                    anchors.bottom: parent.bottom
                    width: 5
                    height: 6 + index * 4
                    radius: 1
                    color: index < root.bars ? root.levelColor : Theme.border
                }
            }
        }

        ColumnLayout {
            spacing: 0
            SectionLabel { text: qsTr("Link") }
            Text {
                id: strengthLabel
                text: root.active ? Math.round(root.rssi) + " dBm" : "-"
                color: root.levelColor
                font.pixelSize: 18
                font.bold: true
                font.family: Theme.monoFont
            }
            Text {
                id: qualityLabel
                text: qsTr("LQ %1").arg(Theme.formatPercent(100 - root.lossPercent, 0))
                color: Theme.textMuted
                font.pixelSize: 11
                font.family: Theme.monoFont
            }
        }
        Item { Layout.fillWidth: true }
    }
}
