import QtQuick
import QtQuick.Layouts
import MiniGcs

Rectangle {
    id: root

    property real percent: 0
    property real voltage: 0
    property real current: 0
    property bool active: true

    readonly property color levelColor: !active ? Theme.textMuted
                                       : percent < 20 ? Theme.danger
                                       : percent < 40 ? Theme.warning : Theme.ok

    implicitHeight: 64
    radius: 6
    color: Theme.card
    Accessible.role: Accessible.StaticText
    Accessible.name: qsTr("Battery") + " " + percentLabel.text + " " + powerLabel.text

    RowLayout {
        anchors.fill: parent
        anchors.margins: 10
        spacing: 10

        Item {
            implicitWidth: 40
            implicitHeight: 20
            Rectangle {
                id: body
                width: 36
                height: 20
                radius: 3
                color: "transparent"
                border.color: Theme.textMuted
                border.width: 1.5
                Rectangle {
                    x: 3
                    y: 3
                    height: parent.height - 6
                    width: (parent.width - 6) * Math.max(0, Math.min(100, root.percent)) / 100
                    radius: 1
                    color: root.levelColor
                }
            }
            Rectangle {
                anchors.left: body.right
                anchors.verticalCenter: body.verticalCenter
                width: 3
                height: 8
                color: Theme.textMuted
            }
        }

        ColumnLayout {
            spacing: 0
            SectionLabel { text: qsTr("Battery") }
            Text {
                id: percentLabel
                text: root.active ? Theme.formatPercent(root.percent, 0) : "-"
                color: root.levelColor
                font.pixelSize: 18
                font.bold: true
                font.family: Theme.monoFont
            }
            Text {
                id: powerLabel
                text: root.voltage.toFixed(1) + "V  " + Math.round(root.current) + "A"
                color: Theme.textMuted
                font.pixelSize: 11
                font.family: Theme.monoFont
            }
        }
        Item { Layout.fillWidth: true }
    }
}
