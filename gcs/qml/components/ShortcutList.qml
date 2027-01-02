pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import MiniGcs

Popup {
    id: root

    anchors.centerIn: Overlay.overlay
    padding: 24
    modal: true
    focus: true
    background: Rectangle {
        color: Theme.panel
        border.color: Theme.border
        radius: 8
    }
    Overlay.modal: Rectangle { color: "#990d1117" }

    Shortcut {
        sequences: ["?", "F1"]
        onActivated: root.visible ? root.close() : root.open()
    }

    component Entry: RowLayout {
        id: entry
        property string text
        property alias sequence: shortcut.sequence
        property string keys: shortcut.nativeText
        spacing: 24
        Accessible.role: Accessible.StaticText
        Accessible.name: text + ": " + keys

        // It only writes the keys the way the platform does, for example ⌘Z.
        Shortcut {
            id: shortcut
            enabled: false
        }

        Text {
            Layout.fillWidth: true
            text: entry.text
            color: Theme.text
            font.pixelSize: 13
        }
        Rectangle {
            implicitWidth: Math.max(24, label.implicitWidth + 14)
            implicitHeight: 24
            radius: 4
            color: Theme.card
            border.color: Theme.border
            Text {
                id: label
                anchors.centerIn: parent
                text: entry.keys
                color: Theme.text
                font.pixelSize: 12
            }
        }
    }

    component Section: ColumnLayout {
        property alias title: label.text
        Accessible.role: Accessible.Grouping
        Accessible.name: title
        Layout.alignment: Qt.AlignTop
        Layout.preferredWidth: 280
        spacing: 8
        SectionLabel { id: label }
    }

    contentItem: GridLayout {
        columns: 2
        columnSpacing: 40
        rowSpacing: 20

        Section {
            Layout.rowSpan: 2
            title: qsTr("Map")
            Entry { text: qsTr("Pan"); keys: "P" }
            Entry { text: qsTr("Waypoint"); keys: "W" }
            Entry { text: qsTr("Survey area"); keys: "S" }
            Entry { text: qsTr("Geofence"); keys: "G" }
            Entry { text: qsTr("Zoom in"); keys: "+" }
            Entry { text: qsTr("Zoom out"); keys: "−" }
            Entry { text: qsTr("Center on the vehicle"); keys: "C" }
            Entry { text: qsTr("Follow the vehicle"); keys: "F" }
            Entry { text: qsTr("Move the map"); keys: qsTr("Arrow keys") }
        }
        Section {
            title: qsTr("Selected waypoint")
            Entry { text: qsTr("Move"); keys: qsTr("Arrow keys") }
            Entry { text: qsTr("Move farther"); keys: qsTr("Shift + arrow keys") }
            Entry { text: qsTr("Previous, next"); keys: qsTr("Page Up, Page Down") }
            Entry { text: qsTr("Delete"); keys: qsTr("Delete", "key") }
            Entry { text: qsTr("Select none"); keys: qsTr("Esc") }
        }
        Section {
            title: qsTr("General")
            Entry { text: qsTr("Undo"); sequence: "Ctrl+Z" }
            Entry { text: qsTr("Redo"); sequence: "Ctrl+Shift+Z" }
            Entry { text: qsTr("Open mission"); sequence: "Ctrl+O" }
            Entry { text: qsTr("Save mission"); sequence: "Ctrl+S" }
            Entry { text: qsTr("This list"); keys: "?" }
        }
    }
}
