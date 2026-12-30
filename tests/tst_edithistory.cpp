#include "EditHistory.h"

#include <QTest>

class TestEditHistory : public QObject
{
    Q_OBJECT

private slots:
    void undoAndRedo();
    void textsNameTheNextStep();

private:
    static void set(EditHistory &history, int &value, int next, const QString &text = QStringLiteral("set"))
    {
        history.apply(text, [&value, next] { value = next; }, [&value, previous = value] { value = previous; });
    }
};

void TestEditHistory::undoAndRedo()
{
    EditHistory history;
    int value = 1;

    set(history, value, 2);
    set(history, value, 3);
    QCOMPARE(value, 3);
    QCOMPARE(history.count(), 2);

    history.undo();
    QCOMPARE(value, 2);
    history.undo();
    QCOMPARE(value, 1);
    QVERIFY(!history.canUndo());
    history.redo();
    QCOMPARE(value, 2);

    set(history, value, 9);
    QVERIFY(!history.canRedo());
    history.undo();
    QCOMPARE(value, 2);
}

void TestEditHistory::textsNameTheNextStep()
{
    EditHistory history;
    int value = 0;

    set(history, value, 1, QStringLiteral("add"));
    set(history, value, 2, QStringLiteral("move"));
    QCOMPARE(history.undoText(), QStringLiteral("move"));
    history.undo();
    QCOMPARE(history.undoText(), QStringLiteral("add"));
    QCOMPARE(history.redoText(), QStringLiteral("move"));
}

QTEST_GUILESS_MAIN(TestEditHistory)
#include "tst_edithistory.moc"
