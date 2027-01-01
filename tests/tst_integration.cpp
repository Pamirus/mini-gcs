#include "GcsCore.h"
#include "LinkManager.h"
#include "MissionTransfer.h"
#include "SimLink.h"
#include "VehicleSim.h"
#include "VehicleState.h"

#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

#include <memory>

class TestIntegration : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void cleanup();
    void telemetryReachesGcs();
    void commandsAreAcknowledged();
    void missionUploadSurvivesPacketLoss();
    void missionDownloadSurvivesPacketLoss();
    void linkLossIsDetected();
    void editDuringUploadIsNotOnVehicle();
    void downloadCanBeUndone();
    void openedMissionIsOneStep();
    void brokenFileChangesNothing();

private:
    void start(double packetLoss = 0.0);
    void startCore();
    void startSim(int gcsPort, double packetLoss);
    QList<proto::MissionItem> zigzag(int count) const;

    const geo::Coordinate m_home{39.9208, 32.8541};
    std::unique_ptr<LinkManager> m_link;
    std::unique_ptr<GcsCore> m_core;
    std::unique_ptr<VehicleSim> m_vehicle;
    std::unique_ptr<SimLink> m_sim;
};

static LinkConfig localLink()
{
    LinkConfig config;
    config.bindAddress = QHostAddress(QHostAddress::LocalHost);
    config.port = 0;
    config.timeoutMs = 500;
    return config;
}

void TestIntegration::initTestCase()
{
    QStandardPaths::setTestModeEnabled(true);
}

void TestIntegration::start(double packetLoss)
{
    m_link = std::make_unique<LinkManager>(localLink());
    QTRY_VERIFY(m_link->localPort() != 0);
    startSim(m_link->localPort(), packetLoss);
    QTRY_VERIFY(m_link->isConnected());
}

void TestIntegration::startCore()
{
    m_core = std::make_unique<GcsCore>(localLink());
    QTRY_VERIFY(m_core->link()->localPort() != 0);
    startSim(m_core->link()->localPort(), 0.0);
    QTRY_VERIFY(m_core->link()->isConnected());
}

void TestIntegration::startSim(int gcsPort, double packetLoss)
{
    SimLink::Config config;
    config.bindAddress = QHostAddress(QHostAddress::LocalHost);
    config.port = 0;
    config.gcsPort = quint16(gcsPort);
    config.packetLoss = packetLoss;
    m_vehicle = std::make_unique<VehicleSim>(m_home);
    m_sim = std::make_unique<SimLink>(m_vehicle.get(), config);
    QVERIFY(m_sim->start());
}

void TestIntegration::cleanup()
{
    m_sim.reset();
    m_vehicle.reset();
    m_link.reset();
    m_core.reset();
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
    start(0.2);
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
    start(0.2);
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

void TestIntegration::editDuringUploadIsNotOnVehicle()
{
    startCore();
    MissionModel *mission = m_core->mission();
    for (int i = 0; i < 6; ++i)
        mission->append(m_home.lat + i * 0.001, m_home.lon);

    m_core->uploadMission();
    mission->setAltitude(0, 95);
    QTRY_COMPARE(m_core->missionTransfer()->state(), MissionTransfer::State::Done);
    QCOMPARE(m_vehicle->missionSize(), 6);
    QVERIFY(!mission->isSynced());

    mission->setAltitude(0, mission->defaultAltitude());
    QVERIFY(mission->isSynced());
}

void TestIntegration::downloadCanBeUndone()
{
    startCore();
    MissionModel *mission = m_core->mission();
    mission->append(m_home.lat, m_home.lon);
    const QList<MissionModel::Waypoint> drawn = mission->waypoints();

    m_vehicle->setMission(zigzag(4));
    m_core->downloadMission();
    QTRY_COMPARE(mission->count(), 4);
    QVERIFY(mission->isSynced());

    m_core->undo();
    QVERIFY(mission->waypoints() == drawn);
    QVERIFY(!mission->isSynced());
    m_core->redo();
    QCOMPARE(mission->count(), 4);
    QVERIFY(mission->isSynced());
}

void TestIntegration::openedMissionIsOneStep()
{
    QTemporaryDir dir;
    const QUrl file = QUrl::fromLocalFile(dir.filePath(QStringLiteral("field.mission")));
    m_core = std::make_unique<GcsCore>(localLink());
    const auto isDrawn = [this] {
        return m_core->mission()->count() == 1 && m_core->surveyArea()->count() == 2
               && m_core->geofence()->count() == 1;
    };
    m_core->mission()->append(m_home.lat, m_home.lon);
    m_core->surveyArea()->append(m_home.lat, m_home.lon);
    m_core->surveyArea()->append(m_home.lat + 0.001, m_home.lon);
    m_core->geofence()->append(m_home.lat, m_home.lon);
    QVERIFY(m_core->saveMission(file));

    const int steps = m_core->history()->count();
    QVERIFY(m_core->openMission(file));
    QCOMPARE(m_core->history()->count(), steps);

    m_core->mission()->clear();
    m_core->surveyArea()->remove(0);
    m_core->geofence()->clear();
    QVERIFY(m_core->openMission(file));
    QVERIFY(isDrawn());

    m_core->undo();
    QCOMPARE(m_core->mission()->count() + m_core->geofence()->count(), 0);
    QCOMPARE(m_core->surveyArea()->count(), 1);
    m_core->redo();
    QVERIFY(isDrawn());
}

void TestIntegration::brokenFileChangesNothing()
{
    m_core = std::make_unique<GcsCore>(localLink());
    m_core->mission()->append(m_home.lat, m_home.lon);
    QSignalSpy messages(m_core.get(), &GcsCore::notification);

    QVERIFY(!m_core->openMission(QUrl::fromLocalFile(QCoreApplication::applicationFilePath())));
    QCOMPARE(m_core->mission()->count(), 1);
    QCOMPARE(m_core->history()->count(), 1);
    QCOMPARE(messages.count(), 1);
    QCOMPARE(messages.first().at(1).toInt(), int(GcsCore::Error));
}

QTEST_GUILESS_MAIN(TestIntegration)
#include "tst_integration.moc"
