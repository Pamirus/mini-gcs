import QtQml.Models
import QtQuick
import MiniGcs

// The selected waypoint. The list and the map share it.
ItemSelectionModel {
    // The other view brings the waypoint into sight, also when it was selected already.
    signal picked(int row, Item view)

    function pick(row, view) {
        setCurrentIndex(Gcs.mission.index(row, 0), ItemSelectionModel.ClearAndSelect)
        picked(row, view)
    }

    // Picks the waypoint before or after the selected one. If it was deleted, the current one is before the gap.
    function step(by) {
        const row = hasSelection || by > 0 ? currentIndex.row + by : currentIndex.row
        if (row >= 0 && row < Gcs.mission.count)
            pick(row, null)
    }

    // Deletes the selected waypoint. The one before it becomes the current one.
    function removeSelected() {
        if (!hasSelection)
            return
        const row = currentIndex.row
        setCurrentIndex(Gcs.mission.index(row - 1, 0), ItemSelectionModel.Clear)
        Gcs.mission.remove(row)
    }

    // A function alone doesn't update a binding. Reading hasSelection does, every time the selection changes.
    function contains(row) {
        return hasSelection && isRowSelected(row)
    }

    model: Gcs.mission
}
