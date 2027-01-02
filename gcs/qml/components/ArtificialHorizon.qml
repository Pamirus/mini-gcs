pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Shapes
import MiniGcs

Rectangle {
    id: root

    property real roll: 0
    property real pitch: 0
    property real heading: 0
    property real groundSpeed: 0
    property real altitude: 0
    property bool linkLost: false

    readonly property real pixelsPerDegree: attitude.height / 50
    readonly property real rollRadius: Math.min(attitude.width, attitude.height) * 0.42

    color: "black"
    radius: 6
    clip: true
    Accessible.role: Accessible.StaticText
    Accessible.name: linkLost ? qsTr("Link lost")
                              : qsTr("Roll %1°, pitch %2°, heading %3°")
                                    .arg(Math.round(roll)).arg(Math.round(pitch)).arg(Math.round(heading) % 360)

    component ValueBox: Rectangle {
        id: box
        property string label
        property string value
        width: 62
        height: 38
        radius: 4
        color: "#cc000000"
        border.color: "#80ffffff"
        Column {
            anchors.centerIn: parent
            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: box.label
                color: Theme.textMuted
                font.pixelSize: 9
                font.bold: true
            }
            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: box.value
                color: "white"
                font.pixelSize: 15
                font.family: Theme.monoFont
            }
        }
    }

    Item {
        id: attitude
        width: parent.width
        height: parent.height - headingTape.height
        clip: true

        Item {
            id: horizon
            width: Math.hypot(attitude.width, attitude.height) * 1.2
            height: width
            x: (attitude.width - width) / 2
            y: (attitude.height - height) / 2
            rotation: -root.roll

            Item {
                width: parent.width
                height: parent.height
                y: Math.max(-90, Math.min(90, root.pitch)) * root.pixelsPerDegree

                Rectangle {
                    width: parent.width
                    height: parent.height * 1.5
                    y: parent.height / 2 - height
                    gradient: Gradient {
                        GradientStop { position: 0.6; color: Theme.skyHigh }
                        GradientStop { position: 1.0; color: Theme.sky }
                    }
                }
                Rectangle {
                    width: parent.width
                    height: parent.height * 1.5
                    y: parent.height / 2
                    gradient: Gradient {
                        GradientStop { position: 0.0; color: Theme.ground }
                        GradientStop { position: 0.4; color: Theme.groundLow }
                    }
                }
                Rectangle {
                    width: parent.width
                    height: 2
                    y: parent.height / 2 - 1
                    color: "white"
                }

                Repeater {
                    model: 35
                    delegate: Item {
                        required property int index
                        readonly property int degrees: (index - 17) * 5
                        readonly property bool major: degrees % 10 === 0

                        visible: degrees !== 0 && Math.abs(degrees - root.pitch) < 17
                        width: major ? 70 : 34
                        height: 12
                        x: (horizon.width - width) / 2
                        y: horizon.height / 2 - degrees * root.pixelsPerDegree - height / 2

                        Rectangle {
                            anchors.verticalCenter: parent.verticalCenter
                            width: parent.width
                            height: 1.5
                            color: "white"
                            opacity: parent.degrees > 0 ? 1.0 : 0.75
                        }
                        Text {
                            visible: parent.major
                            anchors.right: parent.left
                            anchors.rightMargin: 6
                            anchors.verticalCenter: parent.verticalCenter
                            text: Math.abs(parent.degrees)
                            color: "white"
                            font.pixelSize: 10
                            font.family: Theme.monoFont
                        }
                        Text {
                            visible: parent.major
                            anchors.left: parent.right
                            anchors.leftMargin: 6
                            anchors.verticalCenter: parent.verticalCenter
                            text: Math.abs(parent.degrees)
                            color: "white"
                            font.pixelSize: 10
                            font.family: Theme.monoFont
                        }
                    }
                }
            }
        }

        Repeater {
            model: [-60, -45, -30, -20, -10, 10, 20, 30, 45, 60]
            delegate: Item {
                required property int modelData
                anchors.fill: parent
                rotation: modelData
                Rectangle {
                    x: parent.width / 2 - 1
                    y: parent.height / 2 - root.rollRadius - height
                    width: 2
                    height: Math.abs(parent.modelData) % 30 === 0 ? 12 : 7
                    color: "white"
                    antialiasing: true
                }
            }
        }

        Shape {
            x: parent.width / 2 - 7
            y: parent.height / 2 - root.rollRadius - 12
            preferredRendererType: Shape.CurveRenderer
            ShapePath {
                fillColor: "white"
                strokeColor: "transparent"
                startX: 0; startY: 0
                PathLine { x: 14; y: 0 }
                PathLine { x: 7; y: 10 }
                PathLine { x: 0; y: 0 }
            }
        }

        Item {
            anchors.fill: parent
            rotation: -root.roll
            Shape {
                x: parent.width / 2 - 7
                y: parent.height / 2 - root.rollRadius + 2
                preferredRendererType: Shape.CurveRenderer
                ShapePath {
                    fillColor: Theme.mission
                    strokeColor: "black"
                    strokeWidth: 1
                    startX: 7; startY: 0
                    PathLine { x: 14; y: 11 }
                    PathLine { x: 0; y: 11 }
                    PathLine { x: 7; y: 0 }
                }
            }
        }

        Shape {
            anchors.centerIn: parent
            width: 150
            height: 20
            preferredRendererType: Shape.CurveRenderer
            ShapePath {
                strokeColor: "black"
                strokeWidth: 6
                fillColor: "transparent"
                capStyle: ShapePath.RoundCap
                joinStyle: ShapePath.RoundJoin
                startX: 0; startY: 10
                PathLine { x: 45; y: 10 }
                PathLine { x: 55; y: 18 }
                PathMove { x: 150; y: 10 }
                PathLine { x: 105; y: 10 }
                PathLine { x: 95; y: 18 }
            }
            ShapePath {
                strokeColor: Theme.mission
                strokeWidth: 3.5
                fillColor: "transparent"
                capStyle: ShapePath.RoundCap
                joinStyle: ShapePath.RoundJoin
                startX: 0; startY: 10
                PathLine { x: 45; y: 10 }
                PathLine { x: 55; y: 18 }
                PathMove { x: 150; y: 10 }
                PathLine { x: 105; y: 10 }
                PathLine { x: 95; y: 18 }
            }
        }
        Rectangle {
            anchors.centerIn: parent
            width: 8
            height: 8
            radius: 4
            color: Theme.mission
            border.color: "black"
        }

        ValueBox {
            anchors.left: parent.left
            anchors.leftMargin: 8
            anchors.verticalCenter: parent.verticalCenter
            label: "GS m/s"
            value: root.groundSpeed.toFixed(1)
        }
        ValueBox {
            anchors.right: parent.right
            anchors.rightMargin: 8
            anchors.verticalCenter: parent.verticalCenter
            label: "ALT m"
            value: root.altitude.toFixed(1)
        }
    }

    Rectangle {
        id: headingTape
        anchors.bottom: parent.bottom
        width: parent.width
        height: 36
        color: "#101418"
        clip: true

        readonly property real pixelsPerDegree: width / 80

        Repeater {
            model: 19
            delegate: Item {
                required property int index
                readonly property int degrees: Math.floor(root.heading / 5) * 5 + (index - 9) * 5
                readonly property int normalized: ((degrees % 360) + 360) % 360

                x: headingTape.width / 2 + (degrees - root.heading) * headingTape.pixelsPerDegree
                width: 1
                height: headingTape.height

                Rectangle {
                    width: 1.5
                    height: parent.normalized % 10 === 0 ? 9 : 5
                    color: "white"
                }
                Text {
                    visible: parent.normalized % 30 === 0
                    anchors.horizontalCenter: parent.horizontalCenter
                    y: 12
                    text: {
                        switch (parent.normalized) {
                        case 0: return "N"
                        case 90: return "E"
                        case 180: return "S"
                        case 270: return "W"
                        default: return String(parent.normalized / 10).padStart(2, "0")
                        }
                    }
                    color: parent.normalized % 90 === 0 ? Theme.mission : "white"
                    font.pixelSize: 12
                    font.bold: parent.normalized % 90 === 0
                    font.family: Theme.monoFont
                }
            }
        }

        Rectangle {
            anchors.centerIn: parent
            width: 46
            height: 24
            radius: 3
            color: "black"
            border.color: Theme.mission
            Text {
                anchors.centerIn: parent
                text: String(Math.round(root.heading) % 360).padStart(3, "0")
                color: "white"
                font.pixelSize: 14
                font.family: Theme.monoFont
            }
        }
    }

    Rectangle {
        anchors.fill: attitude
        visible: root.linkLost
        color: "#99000000"
        border.color: Theme.danger
        border.width: 2

        Text {
            anchors.centerIn: parent
            text: qsTr("LINK LOST")
            color: Theme.danger
            font.pixelSize: 26
            font.bold: true
            font.letterSpacing: 3

            SequentialAnimation on opacity {
                running: root.linkLost
                loops: Animation.Infinite
                NumberAnimation { to: 0.25; duration: 500 }
                NumberAnimation { to: 1.0; duration: 500 }
            }
        }
    }
}
