#include "EditHistory.h"

#include <QUndoCommand>

#include <utility>

namespace {

class Edit : public QUndoCommand
{
public:
    Edit(const QString &text, EditHistory::Change redo, EditHistory::Change undo, int gesture)
        : QUndoCommand(text)
        , m_redo(std::move(redo))
        , m_undo(std::move(undo))
        , m_gesture(gesture)
    {
    }

    void redo() override { m_redo(); }
    void undo() override { m_undo(); }

    int id() const override { return m_gesture; }

    bool mergeWith(const QUndoCommand *other) override
    {
        if (other->text() != text())
            return false;
        m_redo = static_cast<const Edit *>(other)->m_redo;
        return true;
    }

private:
    EditHistory::Change m_redo;
    EditHistory::Change m_undo;
    int m_gesture;
};

}

EditHistory::EditHistory(QObject *parent)
    : QUndoStack(parent)
{
}

void EditHistory::apply(const QString &text, Change redo, Change undo, Merge merge)
{
    const int gesture = merge == Merge::WithinGesture ? m_gesture
                        : merge == Merge::WithPrevious ? kSeries : kNoGesture;
    push(new Edit(text, std::move(redo), std::move(undo), gesture));
}

void EditHistory::beginGesture()
{
    m_gesture = ++m_lastGesture;
}

void EditHistory::endGesture()
{
    m_gesture = kNoGesture;
}
