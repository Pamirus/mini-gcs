#include "MissionPlanner.h"

#include <QTest>

using geo::Coordinate;

class TestMissionPlanner : public QObject
{
    Q_OBJECT

private slots:
    void surveyCoversSquare();
    void surveyAtAngleStaysInside();
    void surveyOfConcavePolygon();
    void surveyRejectsInvalidInput();
    void containsHandlesConcavePolygon();
    void pathLengthSumsLegs();

private:
    const Coordinate m_origin{39.9208, 32.8541};

    QList<Coordinate> polygon(std::initializer_list<QPointF> localPoints) const
    {
        QList<Coordinate> result;
        for (const QPointF &p : localPoints)
            result.append(geo::fromLocal(m_origin, p));
        return result;
    }
};

void TestMissionPlanner::surveyCoversSquare()
{
    const auto square = polygon({{0, 0}, {200, 0}, {200, 200}, {0, 200}});
    const auto path = planner::surveyPath(square, {50.0, 0.0});
    QCOMPARE(path.size(), 8);

    const Coordinate centroid = geo::fromLocal(m_origin, {100, 100});
    for (qsizetype line = 0; line < 4; ++line) {
        const QPointF a = geo::toLocal(centroid, path.at(2 * line));
        const QPointF b = geo::toLocal(centroid, path.at(2 * line + 1));
        QVERIFY(qAbs(a.y() - (-75.0 + 50.0 * line)) < 0.01);
        QVERIFY(qAbs(a.y() - b.y()) < 0.01);
        QVERIFY(qAbs(qAbs(a.x() - b.x()) - 200.0) < 0.01);
        QCOMPARE(b.x() > a.x(), line % 2 == 0);
    }
}

void TestMissionPlanner::surveyAtAngleStaysInside()
{
    const auto area = polygon({{0, 0}, {300, 40}, {260, 260}, {-20, 200}});
    const auto path = planner::surveyPath(area, {35.0, 37.0});
    QVERIFY(path.size() >= 10);
    QCOMPARE(path.size() % 2, 0);

    for (qsizetype i = 0; i + 1 < path.size(); i += 2) {
        const Coordinate mid{(path.at(i).lat + path.at(i + 1).lat) / 2, (path.at(i).lon + path.at(i + 1).lon) / 2};
        QVERIFY(planner::contains(area, mid));
    }
}

void TestMissionPlanner::surveyOfConcavePolygon()
{
    const auto u = polygon({{0, 0}, {300, 0}, {300, 300}, {200, 300}, {200, 100}, {100, 100}, {100, 300}, {0, 300}});
    const auto path = planner::surveyPath(u, {50.0, 0.0});
    QCOMPARE(path.size(), 2 * 2 + 4 * 4);
}

void TestMissionPlanner::surveyRejectsInvalidInput()
{
    QVERIFY(planner::surveyPath(polygon({{0, 0}, {100, 0}}), {}).isEmpty());
    QVERIFY(planner::surveyPath(polygon({{0, 0}, {100, 0}, {0, 100}}), {0.0, 0.0}).isEmpty());
    QVERIFY(planner::surveyPath(polygon({{0, 0}, {10, 0}, {10, 10}, {0, 10}}), {50.0, 0.0}).isEmpty());
}

void TestMissionPlanner::containsHandlesConcavePolygon()
{
    const auto l = polygon({{0, 0}, {200, 0}, {200, 100}, {100, 100}, {100, 200}, {0, 200}});
    QVERIFY(planner::contains(l, geo::fromLocal(m_origin, {50, 50})));
    QVERIFY(planner::contains(l, geo::fromLocal(m_origin, {150, 50})));
    QVERIFY(planner::contains(l, geo::fromLocal(m_origin, {50, 150})));
    QVERIFY(!planner::contains(l, geo::fromLocal(m_origin, {150, 150})));
    QVERIFY(!planner::contains(l, geo::fromLocal(m_origin, {-10, 50})));
    QVERIFY(!planner::contains(polygon({{0, 0}, {10, 0}}), m_origin));
}

void TestMissionPlanner::pathLengthSumsLegs()
{
    const auto path = polygon({{0, 0}, {300, 0}, {300, 400}});
    QVERIFY(qAbs(planner::pathLength(path) - 700.0) < 0.5);
    QCOMPARE(planner::pathLength({}), 0.0);
}

QTEST_GUILESS_MAIN(TestMissionPlanner)
#include "tst_missionplanner.moc"
