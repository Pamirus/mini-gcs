import QtQuick
import QtQuick.Controls
import MiniGcs

SpinBox {
    id: root

    editable: true

    up.onPressedChanged: up.pressed ? Gcs.history.beginGesture() : Gcs.history.endGesture()
    down.onPressedChanged: down.pressed ? Gcs.history.beginGesture() : Gcs.history.endGesture()

    // The text field inside takes the undo keys for itself, even when nothing in it is left to undo.
    // Unless a number is being typed, they belong to the mission.
    Component.onCompleted: contentItem.Keys.forwardTo = [undoKeys]

    Item {
        id: undoKeys
        Keys.onPressed: (event) => {
            if ((root.contentItem as TextInput).text !== root.textFromValue(root.value, root.locale))
                return
            if (event.matches(StandardKey.Undo))
                Gcs.undo()
            else if (event.matches(StandardKey.Redo))
                Gcs.redo()
            else
                return
            event.accepted = true
        }
    }
}
