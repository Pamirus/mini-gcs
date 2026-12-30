#include "EditHistory.h"

#include <QTest>

class TestEditHistory : public QObject
{
    Q_OBJECT

private slots:
    void undoAndRedo();
    void textsNameTheNextStep();
    void gestureIsOneStep();
    void separateGesturesStaySeparate();
    void differentPointsStaySeparate();

private:
    static void set(EditHistory &history, int &value, int next, const QString &text = QStringLiteral("set"))
    {
        history.apply(text, [&value, next] { value = next; }, [&value, previous = value] { value = previous; },
                      EditHistory::Merge::WithinGesture);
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

void TestEditHistory::gestureIsOneStep()
{
    EditHistory history;
    int value = 0;

    history.beginGesture();
    for (int i = 1; i <= 50; ++i)
        set(history, value, i);
    history.endGesture();

    QCOMPARE(history.count(), 1);
    history.undo();
    QCOMPARE(value, 0);
    history.redo();
    QCOMPARE(value, 50);
}

void TestEditHistory::separateGesturesStaySeparate()
{
    EditHistory history;
    int value = 0;

    for (const int next : {10, 20}) {
        history.beginGesture();
        set(history, value, next - 1);
        set(history, value, next);
        history.endGesture();
    }

    QCOMPARE(history.count(), 2);
    history.undo();
    QCOMPARE(value, 10);
}

void TestEditHistory::differentPointsStaySeparate()
{
    EditHistory history;
    int first = 1;
    int second = 1;

    history.beginGesture();
    set(history, first, 2, QStringLiteral("move waypoint 1"));
    set(history, second, 2, QStringLiteral("move waypoint 2"));

    QCOMPARE(history.count(), 2);
    history.undo();
    QCOMPARE(first, 2);
    QCOMPARE(second, 1);
}

QTEST_GUILESS_MAIN(TestEditHistory)
#include "tst_edithistory.moc"
