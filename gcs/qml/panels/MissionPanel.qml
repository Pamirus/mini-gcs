pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Dialogs
import QtQuick.Layouts
import MiniGcs

Item {
    id: root

    readonly property var mission: Gcs.mission
    readonly property var transfer: Gcs.missionTransfer

    Action {
        id: openAction
        text: qsTr("Open…")
        shortcut: StandardKey.Open
        onTriggered: openDialog.open()
    }
    Action {
        id: saveAction
        text: qsTr("Save…")
        shortcut: StandardKey.Save
        enabled: root.mission.count + Gcs.surveyArea.count + Gcs.geofence.count > 0
        onTriggered: {
            saveDialog.selectedFile = Gcs.missionFile
            saveDialog.open()
        }
    }

    FileDialog {
        id: openDialog
        objectName: "openDialog"
        title: qsTr("Open mission")
        nameFilters: [qsTr("Missions (*.mission)"), qsTr("All files (*)")]
        onAccepted: Gcs.openMission(selectedFile)
    }
    FileDialog {
        id: saveDialog
        objectName: "saveDialog"
        title: qsTr("Save mission")
        fileMode: FileDialog.SaveFile
        defaultSuffix: "mission"
        nameFilters: [qsTr("Missions (*.mission)")]
        onAccepted: Gcs.saveMission(selectedFile)
    }

    component Card: Rectangle {
        default property alias content: cardLayout.data
        Layout.fillWidth: true
        implicitHeight: cardLayout.implicitHeight + 20
        radius: 6
        color: Theme.card
        ColumnLayout {
            id: cardLayout
            anchors.fill: parent
            anchors.margins: 10
            spacing: 8
        }
    }

    component LabeledSpin: RowLayout {
        id: labeled
        property string label
        property alias value: spin.value
        property alias from: spin.from
        property alias to: spin.to
        property alias stepSize: spin.stepSize
        property string unit
        Layout.fillWidth: true
        Text {
            text: labeled.label
            color: Theme.textMuted
            font.pixelSize: 12
            Layout.fillWidth: true
        }
        NumberBox {
            id: spin
            implicitWidth: 130
            implicitHeight: 36
            font.pixelSize: 12
        }
        Text {
            text: labeled.unit
            color: Theme.textMuted
            font.pixelSize: 11
            Layout.preferredWidth: 22
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 12
        spacing: 10

        RowLayout {
            Layout.fillWidth: true
            SectionLabel { text: qsTr("Mission"); Layout.fillWidth: true }
            Button {
                action: openAction
                objectName: "openButton"
                flat: true
                implicitHeight: 32
            }
            Button {
                action: saveAction
                objectName: "saveButton"
                flat: true
                implicitHeight: 32
            }
            Rectangle {
                implicitWidth: syncLabel.implicitWidth + 14
                implicitHeight: 20
                radius: 3
                readonly property color tint: root.transfer.busy ? Theme.accent
                                             : root.mission.synced ? Theme.ok : Theme.warning
                color: Qt.rgba(tint.r, tint.g, tint.b, 0.15)
                border.color: tint
                visible: root.mission.count > 0 || root.transfer.busy
                Text {
                    id: syncLabel
                    anchors.centerIn: parent
                    text: root.transfer.state === MissionTransfer.Uploading ? qsTr("UPLOADING")
                          : root.transfer.state === MissionTransfer.Downloading ? qsTr("DOWNLOADING")
                          : root.mission.synced ? qsTr("ON VEHICLE") : qsTr("NOT UPLOADED")
                    color: parent.tint
                    font.pixelSize: 10
                    font.bold: true
                }
            }
        }

        Text {
            text: root.mission.count === 0
                  ? qsTr("No waypoints")
                  : qsTr("%1 waypoints, %2, ~%3 min")
                        .arg(root.mission.count)
                        .arg(Theme.formatDistance(root.mission.totalDistance))
                        .arg(Math.max(1, Math.round(root.mission.estimatedDuration / 60)))
            color: Theme.text
            font.pixelSize: 13
            wrapMode: Text.WordWrap
            Layout.fillWidth: true
        }

        ProgressBar {
            Layout.fillWidth: true
            visible: root.transfer.busy
            value: root.transfer.progress
        }

        ListView {
            id: list
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 120
            clip: true
            spacing: 4
            model: root.mission
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: ScrollBar {}

            delegate: Rectangle {
                id: row
                required property int index
                required property real latitude
                required property real longitude
                required property real altitude
                required property bool current

                width: ListView.view.width - 8
                height: 44
                radius: 4
                color: current ? Qt.rgba(0.4, 0.73, 0.42, 0.15) : Theme.card
                border.color: current ? Theme.ok : "transparent"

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
                        from: root.mission.minAltitude
                        to: root.mission.maxAltitude
                        stepSize: 5
                        value: Math.round(row.altitude)
                        implicitWidth: 112
                        implicitHeight: 34
                        font.pixelSize: 11
                        onValueModified: root.mission.setAltitude(row.index, value)
                    }
                    ToolButton {
                        text: "✕"
                        implicitWidth: 32
                        implicitHeight: 32
                        font.pixelSize: 12
                        onClicked: root.mission.remove(row.index)
                        ToolTip.visible: hovered
                        ToolTip.text: qsTr("Delete waypoint")
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            Button {
                Layout.fillWidth: true
                text: root.mission.count > 0 ? qsTr("Upload") : qsTr("Clear vehicle")
                highlighted: !root.mission.synced && root.mission.count > 0
                enabled: Gcs.link.connected && !root.transfer.busy && !Gcs.replay.active
                onClicked: Gcs.uploadMission()
            }
            Button {
                Layout.fillWidth: true
                text: qsTr("Download")
                enabled: Gcs.link.connected && !root.transfer.busy && !Gcs.replay.active
                onClicked: Gcs.downloadMission()
            }
            Button {
                text: qsTr("Clear")
                flat: true
                enabled: root.mission.count > 0
                onClicked: root.mission.clear()
            }
        }

        LabeledSpin {
            label: qsTr("Default altitude")
            unit: "m"
            from: root.mission.minAltitude
            to: root.mission.maxAltitude
            stepSize: 5
            value: root.mission.defaultAltitude
            onValueChanged: root.mission.defaultAltitude = value
        }

        Card {
            SectionLabel { text: qsTr("Survey pattern") }
            Text {
                Layout.fillWidth: true
                text: Gcs.surveyArea.valid
                      ? qsTr("Area: %1 corners").arg(Gcs.surveyArea.count)
                      : qsTr("Draw an area on the map (3+ corners)")
                color: Theme.textMuted
                font.pixelSize: 11
                wrapMode: Text.WordWrap
            }
            LabeledSpin {
                id: spacingInput
                label: qsTr("Line spacing")
                unit: "m"
                from: 10
                to: 300
                stepSize: 5
                value: 40
            }
            LabeledSpin {
                id: angleInput
                label: qsTr("Line angle")
                unit: "°"
                from: 0
                to: 179
                stepSize: 5
                value: 0
            }
            RowLayout {
                Layout.fillWidth: true
                Button {
                    Layout.fillWidth: true
                    text: qsTr("Generate")
                    enabled: Gcs.surveyArea.valid
                    onClicked: Gcs.generateSurvey(spacingInput.value, angleInput.value)
                }
                Button {
                    text: qsTr("Clear area")
                    flat: true
                    enabled: Gcs.surveyArea.count > 0
                    onClicked: Gcs.surveyArea.clear()
                }
            }
        }

        Card {
            RowLayout {
                Layout.fillWidth: true
                SectionLabel { text: qsTr("Geofence"); Layout.fillWidth: true }
                Button {
                    text: qsTr("Clear")
                    flat: true
                    enabled: Gcs.geofence.count > 0
                    implicitHeight: 32
                    onClicked: Gcs.geofence.clear()
                }
            }
            Text {
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                font.pixelSize: 12
                color: !Gcs.geofence.valid ? Theme.textMuted
                       : Gcs.waypointsOutsideFence > 0 ? Theme.danger : Theme.ok
                text: !Gcs.geofence.valid
                      ? qsTr("No fence")
                      : Gcs.waypointsOutsideFence > 0
                        ? qsTr("%1 waypoint(s) outside the fence").arg(Gcs.waypointsOutsideFence)
                        : qsTr("All waypoints inside the fence")
            }
        }
    }
}
