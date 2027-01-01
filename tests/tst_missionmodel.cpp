#include "EditHistory.h"
#include "MissionModel.h"
#include "PolygonModel.h"

#include <QAbstractItemModelTester>
#include <QRandomGenerator>
#include <QSignalSpy>
#include <QTest>

class TestMissionModel : public QObject
{
    Q_OBJECT

private slots:
    void editingKeepsModelConsistent();
    void insertedWaypointFitsIn();
    void distanceAndDurationFollowEdits();
    void syncedMeansSameAsOnVehicle();
    void currentRoleFollowsVehicle();
    void currentIndexFollowsItsWaypoint();
    void polygonContains();
    void everyEditCanBeUndone();
};

void TestMissionModel::editingKeepsModelConsistent()
{
    EditHistory history;
    MissionModel model(&history);
    QAbstractItemModelTester tester(&model, QAbstractItemModelTester::FailureReportingMode::QtTest);

    model.setDefaultAltitude(60);
    model.append(39.920, 32.850);
    model.append(39.921, 32.851);
    model.append(39.922, 32.852);
    QCOMPARE(model.count(), 3);
    QCOMPARE(model.data(model.index(1), MissionModel::AltitudeRole).toDouble(), 60.0);

    model.move(0, 2);
    QCOMPARE(model.data(model.index(2), MissionModel::LatitudeRole).toDouble(), 39.920);
    model.move(2, 0);
    QCOMPARE(model.data(model.index(0), MissionModel::LatitudeRole).toDouble(), 39.920);

    QVERIFY(model.setData(model.index(0), 75.0, MissionModel::AltitudeRole));
    QCOMPARE(model.waypoints().first().altitude, 75.0);

    model.remove(1);
    QCOMPARE(model.count(), 2);
    model.remove(5);
    QCOMPARE(model.count(), 2);

    model.clear();
    QCOMPARE(model.count(), 0);

    const int steps = history.count();
    model.clear();
    model.replace({}, QStringLiteral("load"));
    QCOMPARE(history.count(), steps);
}

void TestMissionModel::insertedWaypointFitsIn()
{
    EditHistory history;
    MissionModel model(&history);
    QAbstractItemModelTester tester(&model, QAbstractItemModelTester::FailureReportingMode::QtTest);
    model.replace({{39.92, 32.85, 50}, {39.96, 32.85, 90}}, QStringLiteral("load"));

    model.insert(1, 39.93, 32.85);
    QCOMPARE(model.waypoints().at(1), (MissionModel::Waypoint{39.93, 32.85, 60}));
    QCOMPARE(history.undoText(), QStringLiteral("add waypoint 2"));
    model.insert(1, 39.92, 32.85);
    QCOMPARE(model.waypoints().at(1).altitude, 50.0);

    model.setDefaultAltitude(120);
    model.insert(0, 39.91, 32.85);
    model.insert(model.count(), 39.97, 32.85);
    QCOMPARE(model.waypoints().first().altitude, 120.0);
    QCOMPARE(model.waypoints().last().altitude, 120.0);
    QCOMPARE(model.count(), 6);

    model.insert(-1, 39.92, 32.85);
    model.insert(7, 39.92, 32.85);
    QCOMPARE(model.count(), 6);
}

void TestMissionModel::distanceAndDurationFollowEdits()
{
    EditHistory history;
    MissionModel model(&history);
    QSignalSpy pathSpy(&model, &MissionModel::pathChanged);

    model.append(0.0, 0.0);
    model.append(0.0, 0.01);
    QVERIFY(qAbs(model.totalDistance() - 1111.95) < 0.1);
    QVERIFY(qAbs(model.estimatedDuration() - 1111.95 / MissionModel::kCruiseSpeed) < 0.1);

    model.setPosition(1, 0.0, 0.02);
    QVERIFY(qAbs(model.totalDistance() - 2223.9) < 0.1);
    QCOMPARE(pathSpy.count(), 3);
    QCOMPARE(model.path().size(), 2);
}

void TestMissionModel::syncedMeansSameAsOnVehicle()
{
    EditHistory history;
    MissionModel model(&history);
    QSignalSpy syncedSpy(&model, &MissionModel::syncedChanged);
    QVERIFY(!model.isSynced());

    model.append(39.92, 32.85);
    const QList<MissionModel::Waypoint> uploaded = model.waypoints();
    model.setAltitude(0, 80);
    model.setOnVehicle(uploaded);
    QVERIFY(!model.isSynced());

    history.undo();
    QVERIFY(model.isSynced());
    history.redo();
    QVERIFY(!model.isSynced());
    model.setAltitude(0, uploaded.first().altitude);
    QVERIFY(model.isSynced());
    QCOMPARE(syncedSpy.count(), 3);
}

void TestMissionModel::currentRoleFollowsVehicle()
{
    EditHistory history;
    MissionModel model(&history);
    model.replace({{39.92, 32.85, 50}, {39.93, 32.86, 50}}, QStringLiteral("load"));
    QSignalSpy dataSpy(&model, &QAbstractItemModel::dataChanged);

    model.setCurrentIndex(1);
    QVERIFY(model.data(model.index(1), MissionModel::CurrentRole).toBool());
    QVERIFY(!model.data(model.index(0), MissionModel::CurrentRole).toBool());
    QCOMPARE(dataSpy.count(), 1);

    model.setCurrentIndex(0);
    QCOMPARE(dataSpy.count(), 3);
}

void TestMissionModel::currentIndexFollowsItsWaypoint()
{
    EditHistory history;
    MissionModel model(&history);
    for (const double latitude : {39.92, 39.93, 39.94, 39.95})
        model.append(latitude, 32.85);
    model.setCurrentIndex(1);

    model.move(1, 3);
    QCOMPARE(model.currentIndex(), 3);
    model.move(0, 3);
    QCOMPARE(model.currentIndex(), 2);
    model.remove(0);
    QCOMPARE(model.currentIndex(), 1);
    history.undo();
    QCOMPARE(model.currentIndex(), 2);
    QCOMPARE(model.waypoints().at(2).latitude, 39.93);

    model.remove(2);
    QCOMPARE(model.currentIndex(), -1);
    model.setCurrentIndex(0);
    model.clear();
    QCOMPARE(model.currentIndex(), -1);
}

void TestMissionModel::polygonContains()
{
    EditHistory history;
    PolygonModel fence(PolygonModel::Kind::Geofence, &history);
    QAbstractItemModelTester tester(&fence, QAbstractItemModelTester::FailureReportingMode::QtTest);

    fence.append(39.90, 32.80);
    fence.append(39.90, 32.90);
    QVERIFY(!fence.isValid());
    fence.append(39.95, 32.90);
    fence.append(39.95, 32.80);
    QVERIFY(fence.isValid());

    QVERIFY(fence.contains(39.92, 32.85));
    QVERIFY(!fence.contains(39.97, 32.85));

    fence.setPosition(2, 39.99, 32.90);
    fence.setPosition(3, 39.99, 32.80);
    QVERIFY(fence.contains(39.97, 32.85));

    fence.remove(0);
    QCOMPARE(fence.count(), 3);
    fence.clear();
    QVERIFY(!fence.isValid());
}

void TestMissionModel::everyEditCanBeUndone()
{
    EditHistory history;
    MissionModel mission(&history);
    PolygonModel survey(PolygonModel::Kind::SurveyArea, &history);
    PolygonModel fence(PolygonModel::Kind::Geofence, &history);
    const auto failOnError = QAbstractItemModelTester::FailureReportingMode::QtTest;
    QAbstractItemModelTester missionTester(&mission, failOnError);
    QAbstractItemModelTester surveyTester(&survey, failOnError);
    QAbstractItemModelTester fenceTester(&fence, failOnError);

    struct Plan
    {
        QList<MissionModel::Waypoint> mission;
        QVariantList survey;
        QVariantList fence;
        bool operator==(const Plan &) const = default;
    };
    const auto plan = [&] { return Plan{mission.waypoints(), survey.path(), fence.path()}; };

    QRandomGenerator random(42);
    const auto coordinate = [&random] { return 30.0 + random.generateDouble(); };
    const auto edit = [&](PolygonModel &polygon) {
        const int index = random.bounded(polygon.count() + 1);
        switch (random.bounded(8)) {
        case 0: polygon.clear(); break;
        case 1: polygon.remove(index); break;
        case 2: case 3: polygon.setPosition(index, coordinate(), coordinate()); break;
        default: polygon.append(coordinate(), coordinate()); break;
        }
    };

    QList<Plan> plans{plan()};
    while (history.count() < 300) {
        const int index = random.bounded(mission.count() + 1);
        switch (random.bounded(16)) {
        case 0: mission.clear(); break;
        case 1: mission.replace({{1, 2, 3}, {4, 5, 6}, {7, 8, 9}}, QStringLiteral("load")); break;
        case 2: case 3: mission.remove(index); break;
        case 4: mission.move(index, random.bounded(mission.count() + 1)); break;
        case 5: mission.setAltitude(index, random.bounded(5, 300)); break;
        case 6: mission.setPosition(index, coordinate(), coordinate()); break;
        case 7: case 8: edit(survey); break;
        case 9: case 10: edit(fence); break;
        case 11: mission.insert(index, coordinate(), coordinate()); break;
        case 12: case 13: mission.nudge(index, coordinate(), coordinate()); break;
        default: mission.append(coordinate(), coordinate()); break;
        }
        // A nudge can join the step before it.
        if (history.count() == plans.size())
            plans.append(plan());
        else
            plans.last() = plan();
    }

    for (qsizetype i = plans.size() - 1; i > 0; --i) {
        QVERIFY(plan() == plans.at(i));
        history.undo();
    }
    QVERIFY(plan() == plans.first());
    QVERIFY(!history.canUndo());
    for (qsizetype i = 1; i < plans.size(); ++i) {
        history.redo();
        QVERIFY(plan() == plans.at(i));
    }
}

QTEST_GUILESS_MAIN(TestMissionModel)
#include "tst_missionmodel.moc"
