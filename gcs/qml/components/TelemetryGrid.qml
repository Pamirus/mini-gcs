pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import MiniGcs

GridLayout {
    id: root

    readonly property var vehicle: Gcs.vehicle
    readonly property var mission: Gcs.mission

    columns: 3
    rowSpacing: 8
    columnSpacing: 8

    component Tile: Rectangle {
        id: tile
        property string label
        property string value
        property string unit
        property color valueColor: Theme.text

        Layout.fillWidth: true
        implicitHeight: 52
        radius: 6
        color: Theme.card
        Accessible.role: Accessible.StaticText
        Accessible.name: (label + " " + value + " " + unit).trim()

        Column {
            anchors.left: parent.left
            anchors.leftMargin: 10
            anchors.verticalCenter: parent.verticalCenter
            spacing: 2
            SectionLabel { text: tile.label }
            Row {
                spacing: 4
                Text {
                    id: valueText
                    text: tile.value
                    color: tile.valueColor
                    font.pixelSize: 17
                    font.family: Theme.monoFont
                }
                Text {
                    anchors.baseline: valueText.baseline
                    text: tile.unit
                    color: Theme.textMuted
                    font.pixelSize: 10
                }
            }
        }
    }

    Tile { label: qsTr("Alt"); value: root.vehicle.altitude.toFixed(1); unit: "m" }
    Tile { label: qsTr("Speed"); value: root.vehicle.groundSpeed.toFixed(1); unit: "m/s" }
    Tile {
        label: qsTr("Climb")
        value: (root.vehicle.climbRate >= 0 ? "+" : "") + root.vehicle.climbRate.toFixed(1)
        unit: "m/s"
    }
    Tile {
        label: qsTr("Home")
        value: root.vehicle.hasHome ? Theme.formatDistance(root.vehicle.distanceToHome) : "-"
    }
    Tile {
        label: qsTr("Waypoint")
        value: root.mission.currentIndex >= 0 ? (root.mission.currentIndex + 1) + "/" + root.mission.count : "-"
    }
    Tile {
        label: qsTr("Fence")
        value: Gcs.geofence.valid ? (Gcs.vehicleOutsideFence ? qsTr("OUT") : qsTr("IN")) : "-"
        valueColor: Gcs.vehicleOutsideFence ? Theme.danger : Theme.ok
    }
}
