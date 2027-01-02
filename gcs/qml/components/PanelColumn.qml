import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// The parts of a panel, one below the other. When the panel is too low even for their minimum heights, they scroll.
Flickable {
    id: root

    default property alias parts: column.data

    contentHeight: Math.max(height, column.Layout.minimumHeight + 2 * column.y)
    interactive: contentHeight > height
    boundsBehavior: Flickable.StopAtBounds
    clip: true
    ScrollBar.vertical: ScrollBar {
        width: 10
        policy: root.interactive ? ScrollBar.AlwaysOn : ScrollBar.AlwaysOff
    }

    ColumnLayout {
        id: column
        x: 12
        y: 12
        width: root.width - 2 * x
        height: root.contentHeight - 2 * y
        spacing: 10
    }
}
