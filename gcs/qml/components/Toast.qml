import QtQuick
import MiniGcs

Rectangle {
    id: root

    function show(message, severity) {
        label.text = message
        root.tint = Theme.severityColor(severity)
        root.opacity = 1
        hideTimer.restart()
        // Screen readers say it aloud, since Qt 6.8.
        if (root.Accessible.announce)
            root.Accessible.announce(message)
    }

    property color tint: Theme.accent

    width: Math.min(label.implicitWidth + 36, 520)
    height: label.height + 24
    radius: 6
    color: "#ee1c2430"
    border.color: tint
    opacity: 0
    visible: opacity > 0

    Behavior on opacity { NumberAnimation { duration: 200 } }

    Rectangle {
        width: 4
        height: parent.height - 12
        anchors.left: parent.left
        anchors.leftMargin: 8
        anchors.verticalCenter: parent.verticalCenter
        radius: 2
        color: root.tint
    }

    Text {
        id: label
        anchors.centerIn: parent
        width: Math.min(implicitWidth, 484)
        wrapMode: Text.Wrap
        maximumLineCount: 3
        elide: Text.ElideRight
        color: Theme.text
        font.pixelSize: 13
    }

    Timer {
        id: hideTimer
        interval: 3000
        onTriggered: root.opacity = 0
    }
}
