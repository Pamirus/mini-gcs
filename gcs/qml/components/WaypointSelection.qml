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

    // A function alone doesn't update a binding. Reading hasSelection does, every time the selection changes.
    function contains(row) {
        return hasSelection && isRowSelected(row)
    }

    model: Gcs.mission
}
