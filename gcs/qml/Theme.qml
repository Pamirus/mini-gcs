pragma Singleton

import QtQuick

QtObject {
    readonly property color background: "#0d1117"
    readonly property color panel: "#151b23"
    readonly property color card: "#1c2430"
    readonly property color border: "#2a3441"
    readonly property color text: "#e6edf3"
    readonly property color textMuted: "#8b98a5"
    readonly property color accent: "#4fc3f7"
    readonly property color ok: "#66bb6a"
    readonly property color warning: "#ffca28"
    readonly property color danger: "#ef5350"
    readonly property color replay: "#9575cd"

    readonly property color mission: "#ffb300"
    readonly property color survey: "#26c6da"
    readonly property color fence: "#ef5350"
    readonly property color trail: "#e040fb"
    readonly property color vehicle: "#4fc3f7"

    readonly property color sky: "#2b6cb0"
    readonly property color skyHigh: "#123a6b"
    readonly property color ground: "#7a5230"
    readonly property color groundLow: "#3f2a17"

    readonly property string monoFont: Qt.platform.os === "osx" ? "Menlo" : "DejaVu Sans Mono"

    function severityColor(severity) {
        return severity === 2 ? danger : severity === 1 ? warning : accent
    }

    function formatDuration(seconds) {
        const s = Math.max(0, Math.round(seconds))
        const m = Math.floor(s / 60)
        return m + ":" + String(s % 60).padStart(2, "0")
    }

    // Some languages write the sign first.
    function formatPercent(value, decimals) {
        return qsTr("%1 %").arg(value.toFixed(decimals))
    }

    function formatDistance(metres) {
        return metres >= 1000 ? (metres / 1000).toFixed(2) + " km" : Math.round(metres) + " m"
    }
}
