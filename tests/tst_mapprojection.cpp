#include "MapProjection.h"

#include <QTest>

class TestMapProjection : public QObject
{
    Q_OBJECT

private slots:
    void legUnderTheCursor_data();
    void legUnderTheCursor();
};

void TestMapProjection::legUnderTheCursor_data()
{
    QTest::addColumn<QPointF>("cursor");
    QTest::addColumn<int>("index");
    QTest::addColumn<QPointF>("position");

    QTest::newRow("on the first leg") << QPointF(200, 100) << 1 << QPointF(200, 100);
    QTest::newRow("near the first leg") << QPointF(250, 107) << 1 << QPointF(250, 100);
    QTest::newRow("too far away") << QPointF(250, 109) << -1 << QPointF();
    QTest::newRow("near the second leg") << QPointF(393, 300) << 2 << QPointF(400, 300);
    QTest::newRow("closer to the second leg") << QPointF(398, 105) << 2 << QPointF(400, 105);
    QTest::newRow("before the start") << QPointF(94, 100) << 1 << QPointF(100, 100);
    QTest::newRow("in the open") << QPointF(200, 400) << -1 << QPointF();
}

void TestMapProjection::legUnderTheCursor()
{
    QFETCH(QPointF, cursor);
    QFETCH(int, index);
    QFETCH(QPointF, position);

    MapProjection projection;
    projection.setViewportWidth(800);
    projection.setViewportHeight(600);
    projection.centerOn(39.92, 32.85);

    // The same waypoint twice makes a leg without a length.
    QVariantList path;
    for (const QPointF &point : {QPointF(100, 100), QPointF(400, 100), QPointF(400, 500), QPointF(400, 500)}) {
        const GeoCoordinate coordinate = projection.toCoordinate(point.x(), point.y());
        path.append(QPointF(coordinate.longitude, coordinate.latitude));
    }

    const LegPoint leg = projection.legAt(path, cursor.x(), cursor.y(), 8);
    QCOMPARE(leg.index, index);
    QVERIFY((leg.position - position).manhattanLength() < 0.01);
    QCOMPARE(projection.legAt(path.first(1), cursor.x(), cursor.y(), 8).index, -1);
}

QTEST_GUILESS_MAIN(TestMapProjection)
#include "tst_mapprojection.moc"
