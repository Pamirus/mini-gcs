#include "geo/GeoUtils.h"

#include <QTest>

#include <cmath>

using namespace geo;

class TestGeo : public QObject
{
    Q_OBJECT

private slots:
    void distanceOfOneDegreeAtEquator();
    void distanceBetweenCities();
    void bearingCardinalDirections();
    void destinationRoundTrip();
    void localFrameRoundTrip();
    void mercatorRoundTrip();
    void headingHelpers();
};

void TestGeo::distanceOfOneDegreeAtEquator()
{
    QVERIFY(qAbs(distance({0, 0}, {0, 1}) - 111195.08) < 0.5);
    QVERIFY(qAbs(distance({0, 0}, {1, 0}) - 111195.08) < 0.5);
    QCOMPARE(distance({39.9, 32.8}, {39.9, 32.8}), 0.0);
}

void TestGeo::distanceBetweenCities()
{
    const Coordinate ankara{39.9334, 32.8597};
    const Coordinate istanbul{41.0082, 28.9784};
    QVERIFY(qAbs(distance(ankara, istanbul) - 349356.2) < 10.0);
}

void TestGeo::bearingCardinalDirections()
{
    QVERIFY(qAbs(bearing({0, 0}, {1, 0}) - 0.0) < 1e-9);
    QVERIFY(qAbs(bearing({0, 0}, {0, 1}) - 90.0) < 1e-9);
    QVERIFY(qAbs(bearing({0, 0}, {-1, 0}) - 180.0) < 1e-9);
    QVERIFY(qAbs(bearing({0, 0}, {0, -1}) - 270.0) < 1e-9);
}

void TestGeo::destinationRoundTrip()
{
    const Coordinate start{39.9208, 32.8541};
    for (const double heading : {0.0, 45.0, 137.0, 300.0}) {
        const Coordinate end = destination(start, heading, 1500.0);
        QVERIFY(qAbs(distance(start, end) - 1500.0) < 0.01);
        QVERIFY(qAbs(headingDifference(bearing(start, end), heading)) < 0.01);
    }
}

void TestGeo::localFrameRoundTrip()
{
    const Coordinate origin{39.9208, 32.8541};
    const QPointF local(-350.0, 420.0);
    const Coordinate c = fromLocal(origin, local);
    const QPointF back = toLocal(origin, c);
    QVERIFY(qAbs(back.x() - local.x()) < 1e-6);
    QVERIFY(qAbs(back.y() - local.y()) < 1e-6);
    QVERIFY(qAbs(distance(origin, c) - std::hypot(local.x(), local.y())) < 0.1);
}

void TestGeo::mercatorRoundTrip()
{
    QCOMPARE(toMercator({0, 0}), QPointF(0.5, 0.5));
    const Coordinate c{39.9208, 32.8541};
    const Coordinate back = fromMercator(toMercator(c));
    QVERIFY(qAbs(back.lat - c.lat) < 1e-9);
    QVERIFY(qAbs(back.lon - c.lon) < 1e-9);
    QVERIFY(toMercator({40, 0}).y() < toMercator({39, 0}).y());
}

void TestGeo::headingHelpers()
{
    QCOMPARE(normalizeHeading(-90.0), 270.0);
    QCOMPARE(normalizeHeading(720.0), 0.0);
    QCOMPARE(headingDifference(350.0, 10.0), 20.0);
    QCOMPARE(headingDifference(10.0, 350.0), -20.0);
    QCOMPARE(headingDifference(0.0, 180.0), 180.0);
}

QTEST_GUILESS_MAIN(TestGeo)
#include "tst_geo.moc"
