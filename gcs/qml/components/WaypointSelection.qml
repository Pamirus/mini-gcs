import QtQml.Models
import MiniGcs

// The selected waypoint. The list and the map share it.
ItemSelectionModel {
    function pick(row) {
        select(Gcs.mission.index(row, 0), ItemSelectionModel.ClearAndSelect)
    }

    // A function alone doesn't update a binding. Reading hasSelection does, every time the selection changes.
    function contains(row) {
        return hasSelection && isRowSelected(row)
    }

    model: Gcs.mission
}
