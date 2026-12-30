#pragma once

#include <QUndoStack>
#include <QtQml/qqmlregistration.h>

#include <functional>

class EditHistory : public QUndoStack
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Owned by Gcs")

public:
    using Change = std::function<void()>;

    explicit EditHistory(QObject *parent = nullptr);

    // Runs redo and keeps both. The text names the change and what it changes: "move waypoint 3".
    void apply(const QString &text, Change redo, Change undo);
};
