pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import MiniGcs

ListView {
    id: root

    clip: true
    spacing: 4
    model: Gcs.mission
    boundsBehavior: Flickable.StopAtBounds
    ScrollBar.vertical: ScrollBar {}

    component WaypointRow: Item {
        id: row

        required property int index
        required property real latitude
        required property real longitude
        required property real altitude
        required property bool current

        width: root.width - 8
        height: 44

        Rectangle {
            width: row.width
            height: row.height
            radius: 4
            color: row.current ? Qt.rgba(0.4, 0.73, 0.42, 0.15) : Theme.card
            border.color: row.current ? Theme.ok : "transparent"

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 8
                anchors.rightMargin: 4
                spacing: 8

                Rectangle {
                    implicitWidth: 24
                    implicitHeight: 24
                    radius: 12
                    color: row.current ? Theme.ok : Theme.mission
                    Text {
                        anchors.centerIn: parent
                        text: row.index + 1
                        color: "black"
                        font.pixelSize: 11
                        font.bold: true
                    }
                }
                Text {
                    Layout.fillWidth: true
                    text: row.latitude.toFixed(5) + "\n" + row.longitude.toFixed(5)
                    color: Theme.textMuted
                    font.pixelSize: 10
                    font.family: Theme.monoFont
                }
                NumberBox {
                    from: Gcs.mission.minAltitude
                    to: Gcs.mission.maxAltitude
                    stepSize: 5
                    value: Math.round(row.altitude)
                    implicitWidth: 112
                    implicitHeight: 34
                    font.pixelSize: 11
                    onValueModified: Gcs.mission.setAltitude(row.index, value)
                }
                ToolButton {
                    text: "✕"
                    implicitWidth: 32
                    implicitHeight: 32
                    font.pixelSize: 12
                    onClicked: Gcs.mission.remove(row.index)
                    ToolTip.visible: hovered
                    ToolTip.text: qsTr("Delete waypoint")
                }
            }
        }
    }

    delegate: WaypointRow {}
}
