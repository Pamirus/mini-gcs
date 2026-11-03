#include "MissionModel.h"
#include "PolygonModel.h"

#include <QAbstractItemModelTester>
#include <QSignalSpy>
#include <QTest>

class TestMissionModel : public QObject
{
    Q_OBJECT

private slots:
    void editingKeepsModelConsistent();
    void distanceAndDurationFollowEdits();
    void editsInvalidateSync();
    void currentRoleFollowsVehicle();
    void polygonContains();
};

void TestMissionModel::editingKeepsModelConsistent()
{
    MissionModel model;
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
}

void TestMissionModel::distanceAndDurationFollowEdits()
{
    MissionModel model;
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

void TestMissionModel::editsInvalidateSync()
{
    MissionModel model;
    model.append(39.92, 32.85);
    model.setSynced(true);
    QVERIFY(model.isSynced());

    model.setAltitude(0, 80);
    QVERIFY(!model.isSynced());
}

void TestMissionModel::currentRoleFollowsVehicle()
{
    MissionModel model;
    model.setWaypoints({{39.92, 32.85, 50}, {39.93, 32.86, 50}});
    QSignalSpy dataSpy(&model, &QAbstractItemModel::dataChanged);

    model.setCurrentIndex(1);
    QVERIFY(model.data(model.index(1), MissionModel::CurrentRole).toBool());
    QVERIFY(!model.data(model.index(0), MissionModel::CurrentRole).toBool());
    QCOMPARE(dataSpy.count(), 1);

    model.setCurrentIndex(0);
    QCOMPARE(dataSpy.count(), 3);
}

void TestMissionModel::polygonContains()
{
    PolygonModel fence;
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

QTEST_GUILESS_MAIN(TestMissionModel)
#include "tst_missionmodel.moc"
