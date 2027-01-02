pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts
import QtQuick.Templates as T
import MiniGcs

ApplicationWindow {
    id: window

    width: 1480
    height: 920
    minimumWidth: 1200
    minimumHeight: 600
    title: "mini-gcs"
    color: Theme.background

    Material.theme: Material.Dark
    Material.accent: Theme.accent
    Material.primary: Theme.panel
    Material.background: Theme.panel

    header: StatusBar { onShortcutsClicked: shortcutList.open() }

    // With the title bar and the task bar this size does not fit on a small screen. There the window opens maximized,
    // and it is small enough when the user makes it normal again.
    Component.onCompleted: {
        if (Screen.width < width || Screen.height < height + 80) {
            width = minimumWidth
            height = minimumHeight
            showMaximized()
        } else {
            show()
        }
    }

    // The Tab key can lead to a control that is out of sight.
    onActiveFocusControlChanged: {
        const control = activeFocusControl as T.Control
        if (!control?.visualFocus)
            return
        for (let item = control.parent; item; item = item.parent) {
            const view = item as Flickable
            if (!view)
                continue
            const top = control.mapToItem(view.contentItem, 0, 0).y - 12
            const bottom = top + control.height + 24
            const wanted = Math.max(bottom - view.height, Math.min(view.contentY, top))
            view.contentY = Math.max(view.originY, Math.min(wanted, view.originY + view.contentHeight - view.height))
        }
    }

    Shortcut {
        sequences: [StandardKey.Undo]
        enabled: Gcs.history.canUndo
        onActivated: Gcs.undo()
    }
    Shortcut {
        sequences: [StandardKey.Redo]
        enabled: Gcs.history.canRedo
        onActivated: Gcs.redo()
    }

    WaypointSelection {
        id: waypointSelection
    }

    RowLayout {
        anchors.fill: parent
        spacing: 0

        // The keys that the control with the focus has no use for.
        Keys.onPressed: (event) => {
            switch (event.key) {
            case Qt.Key_PageUp:
                waypointSelection.step(-1)
                break
            case Qt.Key_PageDown:
                waypointSelection.step(1)
                break
            case Qt.Key_Delete:
            case Qt.Key_Backspace:
                waypointSelection.removeSelected()
                break
            case Qt.Key_Escape:
                map.tool = "pan"
                waypointSelection.clear()
                break
            default:
                return
            }
            event.accepted = true
        }

        Rectangle {
            id: panels
            Layout.preferredWidth: 370
            Layout.fillHeight: true
            color: Theme.panel

            // Without a width of its own a tab can be outside of the bar for a moment while the window is built.
            // Qt would hide it from screen readers then, and never show it again.
            component Tab: TabButton {
                width: (panels.Layout.preferredWidth - 2 * tabs.spacing) / 3
                Accessible.onPressAction: checked = true
            }

            ColumnLayout {
                anchors.fill: parent
                spacing: 0

                TabBar {
                    id: tabs
                    Layout.fillWidth: true
                    Tab { text: qsTr("Mission") }
                    Tab { text: qsTr("Replay") }
                    Tab { text: qsTr("Events") }
                }

                StackLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    currentIndex: tabs.currentIndex

                    MissionPanel { selection: waypointSelection }
                    ReplayPanel {}
                    EventLog {}
                }
            }
        }

        Rectangle {
            Layout.fillHeight: true
            implicitWidth: 1
            color: Theme.border
        }

        MapView {
            id: map
            focus: true
            selection: waypointSelection
            Layout.fillWidth: true
            Layout.fillHeight: true
        }

        Rectangle {
            Layout.fillHeight: true
            implicitWidth: 1
            color: Theme.border
        }

        Rectangle {
            Layout.preferredWidth: 350
            Layout.fillHeight: true
            color: Theme.panel

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 12
                spacing: 10

                // It gives way when the window is too low for everything.
                ArtificialHorizon {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.preferredHeight: 300
                    Layout.minimumHeight: 180
                    Layout.maximumHeight: 300
                    roll: Gcs.vehicle.roll
                    pitch: Gcs.vehicle.pitch
                    heading: Gcs.vehicle.yaw
                    groundSpeed: Gcs.vehicle.groundSpeed
                    altitude: Gcs.vehicle.altitude
                    linkLost: !Gcs.link.connected && !Gcs.replay.active
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8
                    BatteryIndicator {
                        Layout.fillWidth: true
                        Layout.preferredWidth: 1
                        percent: Gcs.vehicle.batteryPercent
                        voltage: Gcs.vehicle.voltage
                        current: Gcs.vehicle.current
                        active: Gcs.vehicle.hasHeartbeat
                    }
                    SignalIndicator {
                        Layout.fillWidth: true
                        Layout.preferredWidth: 1
                        rssi: Gcs.vehicle.rssi
                        lossPercent: Gcs.link.lossPercent
                        active: Gcs.link.connected || Gcs.replay.active
                    }
                }

                TelemetryGrid {
                    Layout.fillWidth: true
                }

                Item { Layout.fillHeight: true }

                CommandBar {
                    Layout.fillWidth: true
                }
            }
        }
    }

    DropArea {
        id: dropArea
        anchors.fill: parent
        anchors.topMargin: -window.header.height
        onEntered: (drag) => drag.accepted = drag.urls.length === 1 && drag.urls[0].toString().startsWith("file:")
        onDropped: (drop) => {
            // With a move the other program could delete the file.
            drop.accept(Qt.CopyAction)
            Gcs.openMission(drop.urls[0])
        }

        Rectangle {
            anchors.fill: parent
            anchors.topMargin: window.header.height
            visible: dropArea.containsDrag
            color: "#cc0d1117"
            border.color: Theme.accent
            border.width: 3
            Text {
                anchors.centerIn: parent
                text: qsTr("Drop to open the mission")
                color: Theme.text
                font.pixelSize: 20
            }
        }
    }

    ShortcutList {
        id: shortcutList
        objectName: "shortcutList"
    }

    Toast {
        id: toast
        x: map.x + (map.width - width) / 2
        y: parent.height - height - (map.narrow ? 96 : 60)
        width: Math.min(implicitWidth, map.width - 24)
    }

    Connections {
        target: Gcs
        function onNotification(message, severity) { toast.show(message, severity) }
        function onMissionOpened() { tabs.currentIndex = 0 }
    }

    Connections {
        target: Gcs.replay
        function onLoadedChanged() {
            if (Gcs.replay.active)
                tabs.currentIndex = 1
        }
    }
}
