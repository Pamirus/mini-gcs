pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import MiniGcs

Item {
    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 12
        spacing: 8

        SectionLabel { text: qsTr("Events") }

        ListView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: 2
            model: Gcs.events
            ScrollBar.vertical: ScrollBar {}

            delegate: Rectangle {
                required property var modelData
                width: ListView.view.width - 8
                height: text.implicitHeight + 12
                radius: 3
                color: Theme.card
                Accessible.role: Accessible.StaticText
                Accessible.name: modelData.time + " " + modelData.text

                Rectangle {
                    width: 3
                    height: parent.height
                    radius: 1.5
                    color: Theme.severityColor(parent.modelData.severity)
                }
                Text {
                    id: text
                    anchors.left: parent.left
                    anchors.leftMargin: 10
                    anchors.right: parent.right
                    anchors.rightMargin: 6
                    anchors.verticalCenter: parent.verticalCenter
                    textFormat: Text.StyledText
                    text: "<font color='" + Theme.textMuted + "'>" + parent.modelData.time + "</font>&nbsp;&nbsp;"
                          + parent.modelData.text
                    color: Theme.text
                    font.pixelSize: 12
                    font.family: Theme.monoFont
                    wrapMode: Text.WordWrap
                }
            }
        }
    }
}
