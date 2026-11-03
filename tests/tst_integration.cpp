#include "LinkManager.h"
#include "MissionTransfer.h"
#include "SimLink.h"
#include "VehicleSim.h"
#include "VehicleState.h"

#include <QSignalSpy>
#include <QTest>

#include <memory>

class TestIntegration : public QObject
{
    Q_OBJECT

private slots:
    void cleanup();
    void telemetryReachesGcs();
    void commandsAreAcknowledged();
    void missionUploadSurvivesPacketLoss();
    void missionDownloadSurvivesPacketLoss();
    void linkLossIsDetected();

private:
    void start(double packetLoss = 0.0);
    QList<proto::MissionItem> zigzag(int count) const;

    const geo::Coordinate m_home{39.9208, 32.8541};
    std::unique_ptr<LinkManager> m_link;
    std::unique_ptr<VehicleSim> m_vehicle;
    std::unique_ptr<SimLink> m_sim;
};

void TestIntegration::start(double packetLoss)
{
    LinkConfig config;
    config.bindAddress = QHostAddress(QHostAddress::LocalHost);
    config.port = 0;
    config.timeoutMs = 500;
    m_link = std::make_unique<LinkManager>(config);
    QTRY_VERIFY(m_link->localPort() != 0);

    SimLink::Config simConfig;
    simConfig.bindAddress = QHostAddress(QHostAddress::LocalHost);
    simConfig.port = 0;
    simConfig.gcsPort = quint16(m_link->localPort());
    simConfig.packetLoss = packetLoss;
    m_vehicle = std::make_unique<VehicleSim>(m_home);
    m_sim = std::make_unique<SimLink>(m_vehicle.get(), simConfig);
    QVERIFY(m_sim->start());

    QTRY_VERIFY(m_link->isConnected());
}

void TestIntegration::cleanup()
{
    m_sim.reset();
    m_vehicle.reset();
    m_link.reset();
}

void TestIntegration::telemetryReachesGcs()
{
    start();
    VehicleState state;
    connect(m_link.get(), &LinkManager::packetReceived, &state, &VehicleState::handlePacket);

    QTRY_VERIFY(state.hasPosition() && state.hasHeartbeat() && state.hasHome());
    QCOMPARE(state.modeName(), QStringLiteral("IDLE"));
    QVERIFY(qAbs(state.latitude() - m_home.lat) < 1e-6);
    QVERIFY(qAbs(state.homeLongitude() - m_home.lon) < 1e-6);

    QTRY_VERIFY(m_link->packetRate() > 30);
    QCOMPARE(m_link->lossPercent(), 0.0);
}

void TestIntegration::commandsAreAcknowledged()
{
    start();
    QSignalSpy results(m_link.get(), &LinkManager::commandFinished);

    m_link->takeoff(20);
    QTRY_COMPARE(results.count(), 1);
    QCOMPARE(results.at(0).at(0).toString(), QStringLiteral("TAKEOFF"));
    QCOMPARE(results.at(0).at(1).toBool(), false);

    m_link->arm();
    QTRY_COMPARE(results.count(), 2);
    QCOMPARE(results.at(1).at(1).toBool(), true);
    QVERIFY(m_vehicle->isArmed());

    m_link->takeoff(20);
    QTRY_COMPARE(results.count(), 3);
    QCOMPARE(results.at(2).at(1).toBool(), true);
    QCOMPARE(m_vehicle->mode(), proto::FlightMode::Takeoff);
}

QList<proto::MissionItem> TestIntegration::zigzag(int count) const
{
    QList<proto::MissionItem> items;
    for (int i = 0; i < count; ++i) {
        const geo::Coordinate c = geo::fromLocal(m_home, {i * 30.0, (i % 2) * 80.0});
        items.append({quint16(i), c.lat, c.lon, 40.0f + i});
    }
    return items;
}

void TestIntegration::missionUploadSurvivesPacketLoss()
{
    start(0.3);
    MissionTransfer transfer(m_link.get());
    connect(m_link.get(), &LinkManager::packetReceived, &transfer, &MissionTransfer::handlePacket);

    transfer.upload(zigzag(12));

    QTRY_COMPARE_WITH_TIMEOUT(transfer.state(), MissionTransfer::State::Done, 15000);
    QCOMPARE(m_vehicle->missionSize(), 12);
    QCOMPARE(m_vehicle->mission().at(11).altitude, 51.0f);
    QTRY_VERIFY_WITH_TIMEOUT(m_link->lossPercent() > 15.0, 10000);
}

void TestIntegration::missionDownloadSurvivesPacketLoss()
{
    start(0.3);
    const QList<proto::MissionItem> onVehicle = zigzag(9);
    m_vehicle->setMission(onVehicle);

    MissionTransfer transfer(m_link.get());
    connect(m_link.get(), &LinkManager::packetReceived, &transfer, &MissionTransfer::handlePacket);
    QSignalSpy finished(&transfer, &MissionTransfer::downloadFinished);

    transfer.download();

    QTRY_COMPARE_WITH_TIMEOUT(transfer.state(), MissionTransfer::State::Done, 15000);
    QCOMPARE(finished.count(), 1);
    const QList<proto::MissionItem> downloaded = transfer.items();
    QCOMPARE(downloaded.size(), onVehicle.size());
    for (qsizetype i = 0; i < downloaded.size(); ++i) {
        QCOMPARE(downloaded.at(i).seq, onVehicle.at(i).seq);
        QVERIFY(qAbs(downloaded.at(i).latitude - onVehicle.at(i).latitude) < 1e-7);
        QVERIFY(qAbs(downloaded.at(i).longitude - onVehicle.at(i).longitude) < 1e-7);
        QCOMPARE(downloaded.at(i).altitude, onVehicle.at(i).altitude);
    }
}

void TestIntegration::linkLossIsDetected()
{
    start();
    QSignalSpy changes(m_link.get(), &LinkManager::connectedChanged);
    m_sim.reset();
    QTRY_VERIFY(!m_link->isConnected());
    QCOMPARE(changes.count(), 1);
}

QTEST_GUILESS_MAIN(TestIntegration)
#include "tst_integration.moc"
