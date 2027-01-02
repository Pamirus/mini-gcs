pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import MiniGcs

ListView {
    id: root

    required property WaypointSelection selection
    readonly property real rowHeight: 44

    // The row in the hand and the place it would take now. The mission changes only when the row is dropped.
    property WaypointRow held: null
    readonly property int heldIndex: held ? held.index : -1
    readonly property int place:
        Math.max(0, Math.min(count - 1, Math.round((contentY - originY + heldY) / (rowHeight + spacing))))

    property real grabY
    property real pointerY
    readonly property real heldY: Math.max(0, Math.min(pointerY - grabY, Math.min(height, contentHeight) - rowHeight))
    readonly property real push: held ? pointerY - grabY - heldY : 0

    // The others slide out of the way. When the row is dropped they are in their new places already.
    property bool sliding: false

    function pickUp(row, y) {
        row.forceActiveFocus()
        selection.pick(row.index, root)
        // A row that is partly hidden comes into sight, so that it doesn't push yet.
        grabY = y - Math.max(0, Math.min(row.y - contentY, height - rowHeight))
        pointerY = y
        held = row
        sliding = true
    }

    function putBack() {
        sliding = false
        held = null
    }

    function drop() {
        const from = heldIndex
        const to = place
        const origin = originY
        putBack()
        Gcs.mission.move(from, to)
        // The view can renumber its positions after a move. Follow it, so that the rows don't jump.
        forceLayout()
        contentY += originY - origin
    }

    clip: true
    spacing: 4
    model: Gcs.mission
    boundsBehavior: Flickable.StopAtBounds
    ScrollBar.vertical: ScrollBar {}

    Keys.onUpPressed: selection.step(-1)
    Keys.onDownPressed: selection.step(1)

    Connections {
        target: root.selection
        function onPicked(row) { root.positionViewAtIndex(row, ListView.Contain) }
    }

    // A row that is pushed against the top or the bottom scrolls the list, faster when the pointer is farther away.
    // One row per frame is the limit: after a jump the view would build new rows and lose the one in the hand.
    FrameAnimation {
        running: root.push !== 0
        onTriggered: {
            const step = Math.max(-root.rowHeight, Math.min(root.push * 8 * frameTime, root.rowHeight))
            const last = root.originY + Math.max(0, root.contentHeight - root.height)
            root.contentY = Math.max(root.originY, Math.min(root.contentY + step, last))
        }
    }

    component WaypointRow: Item {
        id: row

        required property int index
        required property real latitude
        required property real longitude
        required property real altitude
        required property bool current

        readonly property bool held: root.held === row
        readonly property bool selected: root.selection.contains(index)
        // The rows between the old and the new place of the held one move over by one.
        readonly property int shift: root.heldIndex < 0 || held ? 0
                                     : index > root.heldIndex && index <= root.place ? -1
                                     : index < root.heldIndex && index >= root.place ? 1 : 0
        property real offset: shift * (height + root.spacing)

        width: root.width - 8
        height: root.rowHeight
        ListView.delayRemove: held

        Behavior on offset {
            enabled: root.sliding
            NumberAnimation { duration: 120; easing.type: Easing.OutQuad }
        }

        Rectangle {
            parent: row.held ? root : row
            y: row.held ? root.heldY : row.offset
            width: row.width
            height: row.height
            radius: 4
            color: row.held ? Theme.border
                   : row.current ? Qt.rgba(0.4, 0.73, 0.42, 0.15)
                   : row.selected ? Qt.rgba(0.31, 0.76, 0.97, 0.18) : Theme.card
            border.color: row.held || row.selected ? Theme.accent : row.current ? Theme.ok : "transparent"

            TapHandler {
                longPressThreshold: 0
                onTapped: {
                    row.forceActiveFocus()
                    root.selection.pick(row.index, root)
                }
            }

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 8
                anchors.rightMargin: 4
                spacing: 8

                Grid {
                    columns: 2
                    spacing: 3
                    Repeater {
                        model: 6
                        Rectangle {
                            implicitWidth: 3
                            implicitHeight: 3
                            radius: 1.5
                            color: handle.containsMouse || row.held ? Theme.text : Theme.textMuted
                        }
                    }
                }
                Rectangle {
                    implicitWidth: 24
                    implicitHeight: 24
                    radius: 12
                    color: row.current ? Theme.ok : Theme.mission
                    Text {
                        anchors.centerIn: parent
                        text: (row.held ? root.place : row.index + row.shift) + 1
                        color: "black"
                        font.pixelSize: 11
                        font.bold: true
                    }
                }
                Text {
                    Layout.fillWidth: true
                    text: row.latitude.toFixed(5) + "\n" + row.longitude.toFixed(5)
                    Accessible.name: qsTr("Waypoint %1: %2").arg(row.index + 1).arg(text)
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
                    Accessible.name: qsTr("Altitude of waypoint %1 (m)").arg(row.index + 1)
                    onValueModified: Gcs.mission.setAltitude(row.index, value)
                    onTapped: root.selection.pick(row.index, root)
                }
                ToolButton {
                    text: "✕"
                    implicitWidth: 32
                    implicitHeight: 32
                    font.pixelSize: 12
                    Accessible.name: qsTr("Delete waypoint %1").arg(row.index + 1)
                    onClicked: Gcs.mission.remove(row.index)
                    ToolTip.visible: hovered
                    ToolTip.text: qsTr("Delete waypoint")
                }
            }

            MouseArea {
                id: handle
                width: 46
                height: parent.height
                hoverEnabled: true
                preventStealing: true
                cursorShape: pressed ? Qt.ClosedHandCursor : Qt.OpenHandCursor
                onPressed: (mouse) => root.pickUp(row, mapToItem(root, 0, mouse.y).y)
                onPositionChanged: (mouse) => {
                    if (pressed)
                        root.pointerY = mapToItem(root, 0, mouse.y).y
                }
                onReleased: root.drop()
                onCanceled: root.putBack()
                ToolTip.visible: containsMouse && !pressed
                ToolTip.delay: 500
                ToolTip.text: qsTr("Drag to reorder")
            }
        }
    }

    delegate: WaypointRow {}
}
