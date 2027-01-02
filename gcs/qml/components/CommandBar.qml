pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts
import MiniGcs

ColumnLayout {
    id: root

    readonly property bool enabledCommands: Gcs.link.connected && !Gcs.replay.active
    readonly property var vehicle: Gcs.vehicle

    spacing: 6

    RowLayout {
        Layout.fillWidth: true
        SectionLabel { text: qsTr("Commands"); Layout.fillWidth: true }
        Text {
            text: qsTr("Takeoff alt")
            color: Theme.textMuted
            font.pixelSize: 11
        }
        NumberBox {
            id: takeoffAltitude
            from: 5
            to: 120
            stepSize: 5
            value: 30
            implicitWidth: 120
            implicitHeight: 36
            font.pixelSize: 12
            Accessible.name: qsTr("Takeoff altitude (m)")
        }
    }

    component CommandButton: Button {
        Layout.fillWidth: true
        Layout.preferredWidth: 1
        implicitHeight: 42
        leftPadding: 8
        rightPadding: 8
        enabled: root.enabledCommands
        font.pixelSize: 12
        font.bold: true
        Material.roundedScale: Material.SmallScale
    }

    GridLayout {
        Layout.fillWidth: true
        columns: 3
        rowSpacing: 0
        columnSpacing: 6

        CommandButton {
            text: root.vehicle.armed ? qsTr("DISARM") : qsTr("ARM")
            highlighted: !root.vehicle.armed
            Material.accent: Theme.danger
            onClicked: root.vehicle.armed ? Gcs.link.disarm() : Gcs.link.arm()
        }
        CommandButton {
            text: qsTr("TAKEOFF")
            onClicked: Gcs.link.takeoff(takeoffAltitude.value)
        }
        CommandButton {
            text: qsTr("MISSION")
            Accessible.name: qsTr("Start mission")
            highlighted: Gcs.mission.synced && root.vehicle.mode !== "MISSION"
            onClicked: Gcs.link.startMission()
        }
        CommandButton {
            text: qsTr("HOLD")
            onClicked: Gcs.link.hold()
        }
        CommandButton {
            text: qsTr("RTL")
            Accessible.name: qsTr("Return to launch")
            Material.accent: Theme.warning
            highlighted: root.vehicle.mode === "RTL"
            onClicked: Gcs.link.returnToLaunch()
        }
        CommandButton {
            text: qsTr("LAND")
            onClicked: Gcs.link.land()
        }
    }
}
