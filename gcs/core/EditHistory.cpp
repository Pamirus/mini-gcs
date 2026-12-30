#include "EditHistory.h"

#include <QUndoCommand>

#include <utility>

namespace {

class Edit : public QUndoCommand
{
public:
    Edit(const QString &text, EditHistory::Change redo, EditHistory::Change undo)
        : QUndoCommand(text)
        , m_redo(std::move(redo))
        , m_undo(std::move(undo))
    {
    }

    void redo() override { m_redo(); }
    void undo() override { m_undo(); }

private:
    EditHistory::Change m_redo;
    EditHistory::Change m_undo;
};

}

EditHistory::EditHistory(QObject *parent)
    : QUndoStack(parent)
{
}

void EditHistory::apply(const QString &text, Change redo, Change undo)
{
    push(new Edit(text, std::move(redo), std::move(undo)));
}
