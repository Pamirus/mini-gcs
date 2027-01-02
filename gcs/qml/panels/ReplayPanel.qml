pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts
import MiniGcs

Item {
    id: root

    readonly property var replay: Gcs.replay

    component Stat: Column {
        id: stat
        property string label
        property string value
        Layout.fillWidth: true
        Accessible.role: Accessible.StaticText
        Accessible.name: label + " " + value
        SectionLabel { text: stat.label; font.pixelSize: 9 }
        Text {
            text: stat.value
            color: Theme.text
            font.pixelSize: 14
            font.family: Theme.monoFont
        }
    }

    PanelColumn {
        anchors.fill: parent

        SectionLabel { text: qsTr("Recording") }
        Button {
            Layout.fillWidth: true
            text: Gcs.link.recording ? qsTr("Stop recording") : qsTr("Record")
            highlighted: Gcs.link.recording
            Material.accent: Theme.danger
            enabled: Gcs.link.recording || Gcs.link.connected
            onClicked: Gcs.toggleRecording()
        }

        SectionLabel { text: qsTr("Flight logs"); Layout.topMargin: 6 }
        ListView {
            id: logs
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 60
            Layout.preferredHeight: root.replay.active ? 110 : -1
            Layout.maximumHeight: root.replay.active ? 110 : Number.POSITIVE_INFINITY
            clip: true
            spacing: 2
            model: Gcs.recordings
            ScrollBar.vertical: ScrollBar {}

            delegate: ItemDelegate {
                id: logItem
                required property string modelData
                width: ListView.view.width - 8
                height: 34
                text: modelData
                highlighted: root.replay.fileName === modelData
                Accessible.role: Accessible.Button
                contentItem: Text {
                    text: logItem.text
                    color: logItem.highlighted ? Theme.accent : Theme.text
                    font.pixelSize: 12
                    font.family: Theme.monoFont
                    verticalAlignment: Text.AlignVCenter
                    elide: Text.ElideMiddle
                }
                onClicked: Gcs.openReplay(modelData)
            }

            Label {
                anchors.centerIn: parent
                visible: logs.count === 0
                width: parent.width - 20
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                text: qsTr("No logs")
                color: Theme.textMuted
                font.pixelSize: 12
            }
        }

        ColumnLayout {
            visible: root.replay.active
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 8

            RowLayout {
                Layout.fillWidth: true
                Label {
                    Layout.fillWidth: true
                    text: root.replay.fileName
                    color: Theme.text
                    font.pixelSize: 12
                    font.bold: true
                    elide: Text.ElideMiddle
                }
                Button {
                    text: qsTr("Close")
                    Accessible.name: qsTr("Close the log")
                    flat: true
                    implicitHeight: 34
                    onClicked: Gcs.closeReplay()
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 6
                Button {
                    text: root.replay.playing ? qsTr("Pause") : qsTr("Play")
                    highlighted: true
                    implicitHeight: 38
                    onClicked: root.replay.playing ? root.replay.pause() : root.replay.play()
                }
                ComboBox {
                    model: ["1x", "2x", "4x", "8x"]
                    implicitWidth: 86
                    implicitHeight: 38
                    Accessible.name: qsTr("Speed %1").arg(displayText)
                    currentIndex: Math.max(0, [1, 2, 4, 8].indexOf(root.replay.speed))
                    onActivated: (index) => root.replay.speed = [1, 2, 4, 8][index]
                }
                Label {
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignRight
                    text: Theme.formatDuration(root.replay.position / 1000) + " / "
                          + Theme.formatDuration(root.replay.duration / 1000)
                    color: Theme.textMuted
                    font.pixelSize: 12
                    font.family: Theme.monoFont
                }
            }

            // In seconds.
            Slider {
                Layout.fillWidth: true
                from: 0
                to: Math.max(1, root.replay.duration / 1000)
                value: root.replay.position / 1000
                stepSize: 5
                onMoved: root.replay.seek(value * 1000)
                Accessible.name: qsTr("Position")
                Accessible.onIncreaseAction: {
                    increase()
                    moved()
                }
                Accessible.onDecreaseAction: {
                    decrease()
                    moved()
                }
            }

            SectionLabel { text: qsTr("Altitude / battery") }
            AnalysisChart {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredHeight: 120
                Layout.minimumHeight: 90
                Accessible.role: Accessible.Graphic
                Accessible.name: qsTr("Chart of the altitude and the battery")
                primarySeries: root.replay.altitudeSeries
                secondarySeries: root.replay.batterySeries
                duration: root.replay.duration / 1000
                cursor: root.replay.position / 1000
            }

            GridLayout {
                Layout.fillWidth: true
                columns: 3
                rowSpacing: 8
                Stat { label: qsTr("Duration"); value: Theme.formatDuration(root.replay.summary.durationSeconds || 0) }
                Stat { label: qsTr("Distance"); value: Theme.formatDistance(root.replay.summary.distance || 0) }
                Stat { label: qsTr("Max alt"); value: (root.replay.summary.maxAltitude || 0).toFixed(1) + " m" }
                Stat { label: qsTr("Max speed"); value: (root.replay.summary.maxSpeed || 0).toFixed(1) + " m/s" }
                Stat {
                    label: qsTr("Battery used")
                    value: Theme.formatPercent(root.replay.summary.batteryUsed || 0, 1)
                }
                Stat { label: qsTr("Packets"); value: root.replay.summary.packets || 0 }
            }
        }
    }
}
