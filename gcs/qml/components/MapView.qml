pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Shapes
import MiniGcs

Control {
    id: root

    required property WaypointSelection selection
    property string tool: "pan"
    property bool followVehicle: false
    property bool centeredOnce: false
    // Without room for two panels beside each other at the bottom.
    readonly property bool narrow: width < 600
    readonly property var cursorCoordinate:
        cursor.hovered ? proj.toCoordinate(cursor.point.position.x, cursor.point.position.y) : null

    readonly property var vehicle: Gcs.vehicle
    readonly property var origin: vehicle.hasHome ? ({lat: vehicle.homeLatitude, lon: vehicle.homeLongitude})
                                                  : ({lat: 39.9208, lon: 32.8541})

    clip: true
    focusPolicy: Qt.TabFocus
    Accessible.role: Accessible.Grouping
    Accessible.name: qsTr("Map")

    MapProjection {
        id: proj
        viewportWidth: root.width
        viewportHeight: root.height
        zoomLevel: 16.4
        centerLatitude: 39.9208
        centerLongitude: 32.8541
    }

    readonly property var areas: [
        {color: "#1a2d20", points: [[-650, 200], [-250, 260], [-200, 620], [-680, 560]]},
        {color: "#27301c", points: [[120, 330], [520, 300], [560, 640], [160, 660]]},
        {color: "#1d3220", points: [[360, -150], [760, -120], [720, 210], [390, 190]]},
        {color: "#2e2a1c", points: [[-720, -520], [-300, -460], [-320, -160], [-740, -210]]},
        {color: "#1b2e23", points: [[-160, -660], [250, -630], [230, -340], [-180, -370]]},
        {color: "#2a301e", points: [[-1200, 250], [-760, 230], [-780, 700], [-1180, 720]]},
        {color: "#153650", points: [[480, -620], [700, -580], [770, -400], [630, -300], [460, -390]]},
    ]
    readonly property var lines: [
        {width: 14, color: "#18405e", points: [[-1600, 900], [-800, 820], [-300, 960], [300, 860], [900, 990], [1600, 900]]},
        {width: 7, color: "#353c46", points: [[-1600, -70], [-400, -45], [0, -30], [600, 40], [1600, 95]]},
        {width: 5, color: "#30363f", points: [[60, -1600], [40, -500], [-20, 0], [-60, 700], [-40, 1600]]},
    ]

    function project(east, north) {
        const lat = origin.lat + north / 111320
        const lon = origin.lon + east / (111320 * Math.cos(origin.lat * Math.PI / 180))
        return proj.toScreen(lat, lon)
    }

    function niceDistance(minPixels) {
        const steps = [5, 10, 20, 50, 100, 200, 500, 1000, 2000, 5000]
        for (const s of steps) {
            if (s / proj.metersPerPixel >= minPixels)
                return s
        }
        return steps[steps.length - 1]
    }

    readonly property real legTolerance: 8
    // With the waypoint tool, the point of the route under the cursor. A click adds a waypoint there.
    readonly property legPoint routePoint:
        proj.legAt(tool === "waypoint" && mapMouse.containsMouse ? Gcs.mission.path : [],
                   mapMouse.mouseX, mapMouse.mouseY, legTolerance, proj.revision)

    function addWaypoint(x, y) {
        const leg = proj.legAt(Gcs.mission.path, x, y, legTolerance)
        const onLeg = leg.index > 0
        const index = onLeg ? leg.index : Gcs.mission.count
        const c = onLeg ? proj.toCoordinate(leg.position.x, leg.position.y) : proj.toCoordinate(x, y)
        Gcs.mission.insert(index, c.latitude, c.longitude)
        selection.pick(index, root)
    }

    function handleClick(x, y) {
        const c = proj.toCoordinate(x, y)
        if (tool === "waypoint")
            addWaypoint(x, y)
        else if (tool === "survey")
            Gcs.surveyArea.append(c.latitude, c.longitude)
        else if (tool === "fence")
            Gcs.geofence.append(c.latitude, c.longitude)
        else
            selection.clear()
    }

    function centerOnVehicle() {
        if (vehicle.hasPosition)
            proj.centerOn(vehicle.latitude, vehicle.longitude)
    }

    // The panels cover the edges of the map.
    readonly property real margin: 70

    function showMission() {
        const points = [...Gcs.mission.path, ...Gcs.surveyArea.path, ...Gcs.geofence.path]
        if (points.length === 0)
            return
        // Otherwise the next position of the vehicle takes the map away again.
        followVehicle = false
        centeredOnce = true
        proj.fitPath(points, margin)
    }

    // Moves the map only when it has to, and not when it follows the vehicle.
    function showWaypoint(index) {
        const waypoint = Gcs.mission.path[index]
        const position = proj.toScreen(waypoint.y, waypoint.x)
        const toTheEdge = Math.min(position.x, position.y, width - position.x, height - position.y)
        if (followVehicle || toTheEdge >= margin)
            return
        centeredOnce = true
        proj.centerOn(waypoint.y, waypoint.x)
    }

    // Moves the selected waypoint by one pixel, or the map if none is selected. With Shift ten times as far.
    function moveBy(x, y, event) {
        const step = event.modifiers & Qt.ShiftModifier ? 10 : 1
        if (!selection.hasSelection) {
            followVehicle = false
            proj.panBy(-50 * step * x, -50 * step * y)
            return
        }
        const row = selection.currentIndex.row
        const waypoint = Gcs.mission.path[row]
        const from = proj.toScreen(waypoint.y, waypoint.x)
        const to = proj.toCoordinate(from.x + step * x, from.y + step * y)
        Gcs.mission.nudge(row, to.latitude, to.longitude)
        showWaypoint(row)
    }

    Keys.onLeftPressed: (event) => moveBy(-1, 0, event)
    Keys.onRightPressed: (event) => moveBy(1, 0, event)
    Keys.onUpPressed: (event) => moveBy(0, -1, event)
    Keys.onDownPressed: (event) => moveBy(0, 1, event)

    Rectangle {
        anchors.fill: parent
        color: "#0f1418"
    }

    Canvas {
        id: terrainCanvas
        anchors.fill: parent
        onAvailableChanged: if (available) requestPaint()

        onPaint: {
            const ctx = getContext("2d")
            ctx.reset()

            for (const area of root.areas) {
                ctx.beginPath()
                area.points.forEach((p, i) => {
                    const s = root.project(p[0], p[1])
                    i === 0 ? ctx.moveTo(s.x, s.y) : ctx.lineTo(s.x, s.y)
                })
                ctx.closePath()
                ctx.fillStyle = area.color
                ctx.fill()
            }

            ctx.lineCap = "round"
            ctx.lineJoin = "round"
            for (const line of root.lines) {
                ctx.beginPath()
                line.points.forEach((p, i) => {
                    const s = root.project(p[0], p[1])
                    i === 0 ? ctx.moveTo(s.x, s.y) : ctx.lineTo(s.x, s.y)
                })
                ctx.lineWidth = Math.max(1.5, line.width / proj.metersPerPixel)
                ctx.strokeStyle = line.color
                ctx.stroke()
            }

            const spacing = root.niceDistance(90) / proj.metersPerPixel
            const anchor = root.project(0, 0)
            const startX = anchor.x - Math.ceil(anchor.x / spacing) * spacing
            const startY = anchor.y - Math.ceil(anchor.y / spacing) * spacing
            ctx.strokeStyle = "rgba(120, 144, 156, 0.13)"
            ctx.lineWidth = 1
            ctx.beginPath()
            for (let x = startX; x < width; x += spacing) {
                ctx.moveTo(Math.round(x) + 0.5, 0)
                ctx.lineTo(Math.round(x) + 0.5, height)
            }
            for (let y = startY; y < height; y += spacing) {
                ctx.moveTo(0, Math.round(y) + 0.5)
                ctx.lineTo(width, Math.round(y) + 0.5)
            }
            ctx.stroke()
        }
    }

    Canvas {
        id: overlay
        anchors.fill: parent

        function tracePath(path, close) {
            const ctx = getContext("2d")
            const points = proj.projectPath(path)
            if (points.length === 0)
                return false
            ctx.beginPath()
            ctx.moveTo(points[0].x, points[0].y)
            for (let i = 1; i < points.length; ++i)
                ctx.lineTo(points[i].x, points[i].y)
            if (close)
                ctx.closePath()
            return true
        }

        function dashed(ctx, pattern) {
            if (typeof ctx.setLineDash === "function")
                ctx.setLineDash(pattern)
        }

        onPaint: {
            const ctx = getContext("2d")
            ctx.reset()
            ctx.lineCap = "round"
            ctx.lineJoin = "round"

            for (const area of [{model: Gcs.geofence, color: Theme.fence, fill: "rgba(239, 83, 80, 0.07)"},
                                {model: Gcs.surveyArea, color: Theme.survey, fill: "rgba(38, 198, 218, 0.10)"}]) {
                if (area.model.count < 2)
                    continue
                tracePath(area.model.path, area.model.valid)
                if (area.model.valid) {
                    ctx.fillStyle = area.fill
                    ctx.fill()
                }
                ctx.lineWidth = 2
                ctx.strokeStyle = area.color
                dashed(ctx, [8, 6])
                ctx.stroke()
                dashed(ctx, [])
            }

            if (tracePath(Gcs.vehicle.trail, false)) {
                ctx.lineWidth = 2.5
                ctx.strokeStyle = "rgba(224, 64, 251, 0.85)"
                ctx.stroke()
            }

            if (Gcs.mission.count >= 2 && tracePath(Gcs.mission.path, false)) {
                ctx.lineWidth = 2.5
                ctx.strokeStyle = Gcs.mission.synced ? Theme.mission : "rgba(255, 179, 0, 0.6)"
                ctx.stroke()
            }

            const current = Gcs.mission.currentIndex
            if (Gcs.vehicle.mode === "MISSION" && Gcs.vehicle.hasPosition && current >= 0
                    && current < Gcs.mission.count) {
                const target = Gcs.mission.path[current]
                const a = proj.toScreen(Gcs.vehicle.latitude, Gcs.vehicle.longitude)
                const b = proj.toScreen(target.y, target.x)
                ctx.beginPath()
                ctx.moveTo(a.x, a.y)
                ctx.lineTo(b.x, b.y)
                ctx.lineWidth = 2
                ctx.strokeStyle = Theme.ok
                dashed(ctx, [5, 5])
                ctx.stroke()
                dashed(ctx, [])
            }
        }
    }

    Connections {
        target: proj
        function onChanged() {
            terrainCanvas.requestPaint()
            overlay.requestPaint()
        }
    }
    Connections {
        target: Gcs
        function onMissionOpened() { root.showMission() }
    }
    Connections {
        target: root.selection
        function onPicked(row, view) {
            if (view !== root)
                root.showWaypoint(row)
        }
    }
    Connections {
        target: Gcs.mission
        function onPathChanged() { overlay.requestPaint() }
        function onCurrentIndexChanged() { overlay.requestPaint() }
        function onSyncedChanged() { overlay.requestPaint() }
    }
    Connections {
        target: Gcs.surveyArea
        function onChanged() { overlay.requestPaint() }
    }
    Connections {
        target: Gcs.geofence
        function onChanged() { overlay.requestPaint() }
    }
    Connections {
        target: Gcs.vehicle
        function onTrailChanged() { overlay.requestPaint() }
        function onHomeChanged() { terrainCanvas.requestPaint() }
        function onTelemetryChanged() {
            if (!root.vehicle.hasPosition)
                return
            if (!root.centeredOnce || root.followVehicle) {
                proj.centerOn(root.vehicle.latitude, root.vehicle.longitude)
                root.centeredOnce = true
            }
            if (Gcs.vehicle.mode === "MISSION")
                overlay.requestPaint()
        }
    }
    Connections {
        target: Gcs.replay
        function onLoadedChanged() { root.centeredOnce = false }
    }

    HoverHandler {
        id: cursor
    }

    MouseArea {
        id: mapMouse
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: root.tool === "pan" ? (pressed ? Qt.ClosedHandCursor : Qt.OpenHandCursor) : Qt.CrossCursor

        property point pressPosition
        property point lastPosition
        property bool dragging: false

        onPressed: (mouse) => {
            root.forceActiveFocus()
            pressPosition = Qt.point(mouse.x, mouse.y)
            lastPosition = pressPosition
            dragging = false
        }
        onPositionChanged: (mouse) => {
            if (!pressed)
                return
            if (!dragging && Math.hypot(mouse.x - pressPosition.x, mouse.y - pressPosition.y) < 5)
                return
            dragging = true
            root.followVehicle = false
            proj.panBy(mouse.x - lastPosition.x, mouse.y - lastPosition.y)
            lastPosition = Qt.point(mouse.x, mouse.y)
        }
        onReleased: (mouse) => {
            if (!dragging)
                root.handleClick(mouse.x, mouse.y)
        }
        onWheel: (wheel) => proj.zoomAround(wheel.x, wheel.y, wheel.angleDelta.y / 600)
    }

    component DragArea: MouseArea {
        id: dragArea
        signal dragged(var coordinate)
        signal removeRequested()

        property point pressPosition
        property bool dragging: false

        anchors.fill: parent
        anchors.margins: -6
        acceptedButtons: Qt.LeftButton | Qt.RightButton
        cursorShape: Qt.SizeAllCursor
        hoverEnabled: true
        preventStealing: true

        onPressed: (mouse) => {
            root.forceActiveFocus()
            if (mouse.button === Qt.RightButton) {
                Qt.callLater(() => dragArea.removeRequested())
                return
            }
            pressPosition = mapToItem(root, mouse.x, mouse.y)
            dragging = false
            Gcs.history.beginGesture()
        }
        onPositionChanged: (mouse) => {
            if (!(pressedButtons & Qt.LeftButton))
                return
            const p = mapToItem(root, mouse.x, mouse.y)
            if (!dragging && Math.hypot(p.x - pressPosition.x, p.y - pressPosition.y) < 5)
                return
            dragging = true
            dragArea.dragged(proj.toCoordinate(p.x, p.y))
        }
        onReleased: Gcs.history.endGesture()
        onCanceled: Gcs.history.endGesture()
    }

    Rectangle {
        visible: root.routePoint.index > 0
        x: root.routePoint.position.x - width / 2
        y: root.routePoint.position.y - height / 2
        width: 18
        height: 18
        radius: 9
        color: Theme.background
        border.color: Theme.mission
        border.width: 2
        Text {
            anchors.centerIn: parent
            text: "+"
            color: Theme.mission
            font.pixelSize: 13
            font.bold: true
        }
    }

    component VertexMarker: Rectangle {
        id: vertex
        required property int index
        required property real latitude
        required property real longitude
        property var polygon
        property color tint

        readonly property point position: proj.toScreen(latitude, longitude, proj.revision)

        x: position.x - width / 2
        y: position.y - height / 2
        width: 12
        height: 12
        radius: 2
        color: tint
        border.color: "black"
        border.width: 1.5

        DragArea {
            onDragged: (c) => vertex.polygon.setPosition(vertex.index, c.latitude, c.longitude)
            onRemoveRequested: vertex.polygon.remove(vertex.index)
        }
    }

    Repeater {
        model: Gcs.geofence
        delegate: VertexMarker { polygon: Gcs.geofence; tint: Theme.fence }
    }

    Repeater {
        model: Gcs.surveyArea
        delegate: VertexMarker { polygon: Gcs.surveyArea; tint: Theme.survey }
    }

    Rectangle {
        readonly property point position:
            proj.toScreen(root.vehicle.homeLatitude, root.vehicle.homeLongitude, proj.revision)
        visible: root.vehicle.hasHome
        x: position.x - width / 2
        y: position.y - height / 2
        width: 22
        height: 22
        radius: 11
        color: "#cc0d1117"
        border.color: Theme.ok
        border.width: 2
        Text {
            anchors.centerIn: parent
            text: "H"
            color: Theme.ok
            font.pixelSize: 12
            font.bold: true
        }
    }

    Repeater {
        model: Gcs.mission
        delegate: Rectangle {
            id: waypoint
            required property int index
            required property real latitude
            required property real longitude
            required property real altitude
            required property bool current

            readonly property point position: proj.toScreen(latitude, longitude, proj.revision)
            readonly property bool selected: root.selection.contains(index)
            readonly property bool outsideFence: {
                if (!Gcs.geofence.valid)
                    return false
                Gcs.geofence.path
                return !Gcs.geofence.contains(latitude, longitude)
            }

            x: position.x - width / 2
            y: position.y - height / 2
            z: selected ? 3 : current ? 2 : 1
            width: 26
            height: 26
            radius: 13
            color: current ? Theme.ok : outsideFence ? Theme.danger : Theme.mission
            border.color: "black"
            border.width: 1.5

            Rectangle {
                visible: waypoint.selected
                anchors.fill: parent
                anchors.margins: -5
                radius: width / 2
                color: "transparent"
                border.color: Theme.accent
                border.width: 3
            }
            Text {
                anchors.centerIn: parent
                text: waypoint.index + 1
                color: "black"
                font.pixelSize: 11
                font.bold: true
            }
            Text {
                anchors.top: parent.bottom
                anchors.topMargin: waypoint.selected ? 6 : 1
                anchors.horizontalCenter: parent.horizontalCenter
                text: Math.round(waypoint.altitude) + " m"
                color: Theme.text
                font.pixelSize: 10
                style: Text.Outline
                styleColor: "black"
            }

            DragArea {
                onPressed: (mouse) => {
                    if (mouse.button === Qt.LeftButton)
                        root.selection.pick(waypoint.index, root)
                }
                onDragged: (c) => Gcs.mission.setPosition(waypoint.index, c.latitude, c.longitude)
                onRemoveRequested: Gcs.mission.remove(waypoint.index)
            }
        }
    }

    Item {
        readonly property point position:
            proj.toScreen(root.vehicle.latitude, root.vehicle.longitude, proj.revision)
        visible: root.vehicle.hasPosition
        x: position.x - width / 2
        y: position.y - height / 2
        z: 4
        width: 34
        height: 34
        rotation: root.vehicle.yaw

        Rectangle {
            anchors.centerIn: parent
            width: 34
            height: 34
            radius: 17
            color: "transparent"
            border.color: Qt.rgba(0.31, 0.76, 0.97, 0.35)
            border.width: 6
        }
        Shape {
            anchors.fill: parent
            preferredRendererType: Shape.CurveRenderer
            ShapePath {
                fillColor: Theme.vehicle
                strokeColor: "black"
                strokeWidth: 1.5
                joinStyle: ShapePath.RoundJoin
                startX: 17; startY: 3
                PathLine { x: 29; y: 30 }
                PathLine { x: 17; y: 23 }
                PathLine { x: 5; y: 30 }
                PathLine { x: 17; y: 3 }
            }
        }
    }

    component MapButton: AbstractButton {
        id: button
        // Pressing this key is a click on the button.
        property string key

        implicitWidth: Math.max(32, implicitContentWidth + 20)
        implicitHeight: 30
        focusPolicy: Qt.TabFocus
        font.pixelSize: 12
        font.bold: checked

        background: Rectangle {
            radius: 4
            color: button.checked ? Qt.rgba(0.31, 0.76, 0.97, 0.18) : button.hovered ? Theme.card : "transparent"
            border.color: button.visualFocus ? Theme.text : button.checked ? Theme.accent : "transparent"
            border.width: button.visualFocus ? 2 : 1
        }
        contentItem: Text {
            text: button.text
            color: button.checked ? Theme.accent : Theme.text
            font: button.font
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
        }

        HoverHandler { cursorShape: Qt.PointingHandCursor }
        // After a click the map has the keyboard, not the button.
        TapHandler { onPressedChanged: if (pressed) root.forceActiveFocus() }
        Shortcut {
            sequence: button.key
            autoRepeat: false
            onActivated: button.clicked()
        }
    }

    component HistoryButton: MapButton {
        id: historyButton
        property string editText
        property bool flipped: false

        opacity: enabled ? 1 : 0.35
        Accessible.name: editText ? ToolTip.text : text
        ToolTip.visible: hovered && enabled
        ToolTip.delay: 500
        ToolTip.text: qsTr("%1: %2").arg(text).arg(editText)

        contentItem: Item {
            Shape {
                anchors.centerIn: parent
                width: 16
                height: 16
                preferredRendererType: Shape.CurveRenderer
                transform: Scale { origin.x: 8; xScale: historyButton.flipped ? -1 : 1 }
                ShapePath {
                    fillColor: "transparent"
                    strokeColor: Theme.text
                    strokeWidth: 1.8
                    capStyle: ShapePath.RoundCap
                    joinStyle: ShapePath.RoundJoin
                    PathSvg { path: "M 5.5 2.5 L 2 6 L 5.5 9.5 M 2 6 H 10 A 3.75 3.75 0 0 1 10 13.5 H 6" }
                }
            }
        }
    }

    component Panel: Rectangle {
        // Above the markers.
        z: 5
        radius: 6
        color: "#e6151b23"
        border.color: Theme.border
        MouseArea { anchors.fill: parent; acceptedButtons: Qt.AllButtons; onWheel: (wheel) => wheel.accepted = true }
    }

    Panel {
        x: 12
        y: 12
        width: toolRow.implicitWidth + 8
        height: 38
        Row {
            id: toolRow
            anchors.centerIn: parent
            spacing: 2
            Repeater {
                model: [
                    {tool: "pan", label: qsTr("Pan"), key: "P"},
                    {tool: "waypoint", label: qsTr("Waypoint"), key: "W"},
                    {tool: "survey", label: qsTr("Survey area"), key: "S"},
                    {tool: "fence", label: qsTr("Geofence"), key: "G"},
                ]
                delegate: MapButton {
                    required property var modelData
                    text: modelData.label
                    key: modelData.key
                    checkable: true
                    autoExclusive: true
                    Accessible.role: Accessible.RadioButton
                    // Older versions of Qt only make it look checked.
                    Accessible.onToggleAction: clicked()
                    checked: root.tool === modelData.tool
                    onClicked: root.tool = modelData.tool
                }
            }
            Rectangle {
                anchors.verticalCenter: parent.verticalCenter
                width: 1
                height: 20
                color: Theme.border
            }
            HistoryButton {
                objectName: "undoButton"
                text: qsTr("Undo")
                editText: Gcs.history.undoText
                enabled: Gcs.history.canUndo
                onClicked: Gcs.undo()
            }
            HistoryButton {
                objectName: "redoButton"
                text: qsTr("Redo")
                editText: Gcs.history.redoText
                flipped: true
                enabled: Gcs.history.canRedo
                onClicked: Gcs.redo()
            }
        }
    }

    Panel {
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: 12
        width: 72
        height: zoomColumn.implicitHeight + 8
        Column {
            id: zoomColumn
            anchors.centerIn: parent
            spacing: 2
            MapButton {
                text: "+"
                Accessible.name: qsTr("Zoom in")
                key: "+"
                width: 64
                font.pixelSize: 20
                onClicked: proj.zoomAround(root.width / 2, root.height / 2, 0.5)
            }
            MapButton {
                text: "−"
                Accessible.name: qsTr("Zoom out")
                key: "-"
                width: 64
                font.pixelSize: 20
                onClicked: proj.zoomAround(root.width / 2, root.height / 2, -0.5)
            }
            MapButton {
                text: qsTr("Center")
                Accessible.name: qsTr("Center on the vehicle")
                key: "C"
                width: 64
                onClicked: root.centerOnVehicle()
            }
            MapButton {
                text: qsTr("Follow")
                Accessible.name: qsTr("Follow the vehicle")
                key: "F"
                width: 64
                checkable: true
                Accessible.onToggleAction: clicked()
                checked: root.followVehicle
                onClicked: {
                    root.followVehicle = !root.followVehicle
                    if (root.followVehicle)
                        root.centerOnVehicle()
                }
            }
        }
    }

    Panel {
        x: 12
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 12
        width: infoRow.implicitWidth + 20
        height: 34

        Row {
            id: infoRow
            anchors.centerIn: parent
            spacing: 14

            Column {
                anchors.verticalCenter: parent.verticalCenter
                spacing: 2
                readonly property real metres: { proj.revision; return root.niceDistance(70) }
                Text {
                    text: Theme.formatDistance(parent.metres)
                    color: Theme.text
                    font.pixelSize: 10
                    font.family: Theme.monoFont
                }
                Rectangle {
                    width: parent.metres / proj.metersPerPixel
                    height: 3
                    color: Theme.text
                }
            }
            Text {
                anchors.verticalCenter: parent.verticalCenter
                text: root.cursorCoordinate
                      ? root.cursorCoordinate.latitude.toFixed(6) + ", " + root.cursorCoordinate.longitude.toFixed(6)
                      : "-"
                color: Theme.textMuted
                font.pixelSize: 11
                font.family: Theme.monoFont
            }
            Text {
                anchors.verticalCenter: parent.verticalCenter
                text: "z" + proj.zoomLevel.toFixed(1)
                color: Theme.textMuted
                font.pixelSize: 11
                font.family: Theme.monoFont
            }
        }
    }

    Panel {
        x: root.narrow ? 12 : root.width - width - 12
        y: root.height - height - (root.narrow ? 52 : 12)
        width: hint.implicitWidth + 20
        height: 30
        Text {
            id: hint
            anchors.centerIn: parent
            color: Theme.textMuted
            font.pixelSize: 11
            text: {
                switch (root.tool) {
                case "waypoint":
                    return root.routePoint.index > 0
                        ? qsTr("Click: add waypoint between %1 and %2")
                              .arg(root.routePoint.index).arg(root.routePoint.index + 1)
                        : qsTr("Click: add waypoint, right click: delete")
                case "survey": return qsTr("Click: add survey corner")
                case "fence": return qsTr("Click: add fence corner, right click: delete")
                default: return qsTr("Drag: pan, wheel: zoom")
                }
            }
        }
    }

    Rectangle {
        anchors.fill: parent
        z: 6
        visible: root.visualFocus
        color: "transparent"
        border.color: Theme.accent
        border.width: 2
    }
}
