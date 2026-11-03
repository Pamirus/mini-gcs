import QtQuick
import MiniGcs

Canvas {
    id: root

    property var primarySeries: []
    property var secondarySeries: []
    property color primaryColor: Theme.accent
    property color secondaryColor: Theme.ok
    property real secondaryMax: 100
    property real duration: 1
    property real cursor: 0

    readonly property real primaryMax: {
        let max = 10
        for (const p of primarySeries)
            max = Math.max(max, p.y)
        return Math.ceil(max / 10) * 10
    }

    onPrimarySeriesChanged: requestPaint()
    onSecondarySeriesChanged: requestPaint()
    onCursorChanged: requestPaint()
    onWidthChanged: requestPaint()
    onHeightChanged: requestPaint()

    onPaint: {
        const ctx = getContext("2d")
        ctx.reset()
        const pad = 6
        const w = width - 2 * pad
        const h = height - 2 * pad
        const span = Math.max(1, duration)

        ctx.strokeStyle = Theme.border
        ctx.lineWidth = 1
        for (let i = 0; i <= 4; ++i) {
            const y = pad + h * i / 4
            ctx.beginPath()
            ctx.moveTo(pad, y)
            ctx.lineTo(pad + w, y)
            ctx.stroke()
        }

        function plot(series, max, color) {
            if (series.length < 2)
                return
            ctx.strokeStyle = color
            ctx.lineWidth = 1.5
            ctx.beginPath()
            for (let i = 0; i < series.length; ++i) {
                const x = pad + w * series[i].x / span
                const y = pad + h * (1 - series[i].y / max)
                if (i === 0)
                    ctx.moveTo(x, y)
                else
                    ctx.lineTo(x, y)
            }
            ctx.stroke()
        }
        plot(secondarySeries, secondaryMax, secondaryColor)
        plot(primarySeries, primaryMax, primaryColor)

        const cx = pad + w * Math.min(cursor, span) / span
        ctx.strokeStyle = Theme.mission
        ctx.lineWidth = 1
        ctx.beginPath()
        ctx.moveTo(cx, pad)
        ctx.lineTo(cx, pad + h)
        ctx.stroke()

        ctx.fillStyle = Theme.textMuted
        ctx.font = "10px sans-serif"
        ctx.fillText(primaryMax + " m", pad + 4, pad + 12)
    }
}
