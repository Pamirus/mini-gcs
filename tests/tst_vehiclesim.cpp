#include "VehicleSim.h"

#include <QTest>

#include <functional>

using proto::CommandType;
using proto::FlightMode;
using proto::Result;

class TestVehicleSim : public QObject
{
    Q_OBJECT

private slots:
    void rejectsCommandsInWrongState();
    void takesOffAndHolds();
    void fliesMissionAndHolds();
    void returnsLandsAndDisarms();
    void lowBatteryTriggersReturn();

private:
    const geo::Coordinate m_home{39.9208, 32.8541};

    static bool runUntil(VehicleSim &vehicle, const std::function<bool()> &done, double maxSeconds,
                         double dt = 0.02)
    {
        for (double t = 0; t < maxSeconds; t += dt) {
            vehicle.step(dt);
            if (done())
                return true;
        }
        return false;
    }

    QList<proto::MissionItem> square(double size, float altitude) const
    {
        QList<proto::MissionItem> mission;
        for (const QPointF &p : {QPointF(0, size), QPointF(size, size), QPointF(size, 0)}) {
            const geo::Coordinate c = geo::fromLocal(m_home, p);
            mission.append({quint16(mission.size()), c.lat, c.lon, altitude});
        }
        return mission;
    }
};

void TestVehicleSim::rejectsCommandsInWrongState()
{
    VehicleSim vehicle(m_home);
    QCOMPARE(vehicle.handleCommand({CommandType::Takeoff, 20}), Result::Rejected);
    QCOMPARE(vehicle.handleCommand({CommandType::StartMission, 0}), Result::Rejected);
    QCOMPARE(vehicle.handleCommand({CommandType::ReturnToLaunch, 0}), Result::Rejected);

    QCOMPARE(vehicle.handleCommand({CommandType::Arm, 0}), Result::Accepted);
    QCOMPARE(vehicle.handleCommand({CommandType::Arm, 0}), Result::Accepted);
    QCOMPARE(vehicle.handleCommand({CommandType::StartMission, 0}), Result::Rejected);

    QCOMPARE(vehicle.handleCommand({CommandType::Takeoff, 20}), Result::Accepted);
    QVERIFY(runUntil(vehicle, [&] { return vehicle.altitude() > 5; }, 10));
    QCOMPARE(vehicle.handleCommand({CommandType::Disarm, 0}), Result::Rejected);
}

void TestVehicleSim::takesOffAndHolds()
{
    VehicleSim vehicle(m_home);
    vehicle.handleCommand({CommandType::Arm, 0});
    vehicle.handleCommand({CommandType::Takeoff, 20});
    QCOMPARE(vehicle.mode(), FlightMode::Takeoff);

    QVERIFY(runUntil(vehicle, [&] { return vehicle.mode() == FlightMode::Hold; }, 30));
    QVERIFY(qAbs(vehicle.altitude() - 20.0) < 1.0);
    QVERIFY(geo::distance(vehicle.position(), m_home) < 1.0);
}

void TestVehicleSim::fliesMissionAndHolds()
{
    VehicleSim vehicle(m_home);
    const auto mission = square(150, 40);
    vehicle.setMission(mission);
    vehicle.handleCommand({CommandType::Arm, 0});
    QCOMPARE(vehicle.handleCommand({CommandType::StartMission, 0}), Result::Accepted);

    bool visitedSecond = false;
    const geo::Coordinate second{mission.at(1).latitude, mission.at(1).longitude};
    QVERIFY(runUntil(vehicle, [&] {
        visitedSecond |= geo::distance(vehicle.position(), second) < 10.0;
        return vehicle.mode() == FlightMode::Hold;
    }, 180));

    QVERIFY(visitedSecond);
    const geo::Coordinate last{mission.last().latitude, mission.last().longitude};
    QVERIFY(geo::distance(vehicle.position(), last) < 15.0);
    QVERIFY(qAbs(vehicle.altitude() - 40.0) < 3.0);
}

void TestVehicleSim::returnsLandsAndDisarms()
{
    VehicleSim vehicle(m_home);
    vehicle.setMission(square(200, 30));
    vehicle.handleCommand({CommandType::Arm, 0});
    vehicle.handleCommand({CommandType::StartMission, 0});
    QVERIFY(runUntil(vehicle, [&] { return geo::distance(vehicle.position(), m_home) > 150; }, 120));

    QCOMPARE(vehicle.handleCommand({CommandType::ReturnToLaunch, 0}), Result::Accepted);
    QVERIFY(runUntil(vehicle, [&] { return vehicle.mode() == FlightMode::Idle; }, 240));
    QVERIFY(!vehicle.isArmed());
    QCOMPARE(vehicle.altitude(), 0.0);
    QVERIFY(geo::distance(vehicle.position(), m_home) < 5.0);
}

void TestVehicleSim::lowBatteryTriggersReturn()
{
    VehicleSim vehicle(m_home);
    vehicle.setMission(square(300, 50));
    vehicle.setLoopMission(true);
    vehicle.handleCommand({CommandType::Arm, 0});
    vehicle.handleCommand({CommandType::StartMission, 0});

    QVERIFY(runUntil(vehicle, [&] { return vehicle.mode() == FlightMode::ReturnToLaunch; }, 3600, 0.1));
    QVERIFY(vehicle.battery().remaining < 15.0f);
    QVERIFY(vehicle.battery().voltage < 21.0f);
}

QTEST_GUILESS_MAIN(TestVehicleSim)
#include "tst_vehiclesim.moc"
