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
    enum class Merge { Never, WithinGesture, WithPrevious };

    explicit EditHistory(QObject *parent = nullptr);

    // Runs redo and keeps both. The text names the change and what it changes: "move waypoint 3".
    // Merge::WithPrevious makes one step of changes with the same text that follow each other.
    void apply(const QString &text, Change redo, Change undo, Merge merge = Merge::Never);

    // A drag changes the same point many times. Changes with the same text between these two calls are one step.
    Q_INVOKABLE void beginGesture();
    Q_INVOKABLE void endGesture();

private:
    static constexpr int kNoGesture = -1;
    static constexpr int kSeries = 0;

    int m_lastGesture = kSeries;
    int m_gesture = kNoGesture;
};
