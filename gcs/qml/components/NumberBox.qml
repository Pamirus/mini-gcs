import QtQuick
import QtQuick.Controls
import MiniGcs

SpinBox {
    id: root

    // A click on the number or on one of the buttons.
    signal tapped()

    editable: true

    up.onPressedChanged: up.pressed ? Gcs.history.beginGesture() : Gcs.history.endGesture()
    down.onPressedChanged: down.pressed ? Gcs.history.beginGesture() : Gcs.history.endGesture()

    // By themselves these steps of a screen reader change only the number that is shown.
    Accessible.onIncreaseAction: {
        increase()
        valueModified()
    }
    Accessible.onDecreaseAction: {
        decrease()
        valueModified()
    }

    TapHandler {
        longPressThreshold: 0
        onTapped: root.tapped()
    }
    TapHandler {
        parent: root.contentItem
        longPressThreshold: 0
        onTapped: root.tapped()
    }

    // The text field inside takes the undo keys for itself, even when nothing in it is left to undo.
    // Unless a number is being typed, they belong to the mission.
    Component.onCompleted: {
        contentItem.Keys.forwardTo = [undoKeys]
        // With the keyboard in that field, a screen reader reads its name.
        contentItem.Accessible.name = Qt.binding(() => root.Accessible.name)
    }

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
