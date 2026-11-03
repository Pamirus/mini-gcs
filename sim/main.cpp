#include "SimLink.h"
#include "VehicleSim.h"

#include <QCommandLineParser>
#include <QCoreApplication>
#include <QTimer>

#include <algorithm>
#include <cstdio>

namespace {

QList<proto::MissionItem> demoMission(geo::Coordinate home)
{
    const struct { double east, north, alt; } points[] = {
        {-150, 120, 40}, {200, 180, 55}, {280, -60, 60}, {40, -200, 50}, {-220, -90, 45},
    };
    QList<proto::MissionItem> mission;
    for (const auto &p : points) {
        const geo::Coordinate c = geo::fromLocal(home, {p.east, p.north});
        mission.append({quint16(mission.size()), c.lat, c.lon, float(p.alt)});
    }
    return mission;
}

}

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("uav-sim"));
    QCoreApplication::setApplicationVersion(QStringLiteral(MINIGCS_VERSION));

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("Simulated UAV that talks to mini-gcs over UDP."));
    parser.addHelpOption();
    parser.addVersionOption();
    const QCommandLineOption bindOption(QStringLiteral("bind"), QStringLiteral("Address to bind."),
                                        QStringLiteral("address"), QStringLiteral("0.0.0.0"));
    const QCommandLineOption portOption(QStringLiteral("port"), QStringLiteral("Local UDP port."),
                                        QStringLiteral("port"), QStringLiteral("14560"));
    const QCommandLineOption gcsHostOption(QStringLiteral("gcs-host"), QStringLiteral("GCS address."),
                                           QStringLiteral("host"), QStringLiteral("127.0.0.1"));
    const QCommandLineOption gcsPortOption(QStringLiteral("gcs-port"), QStringLiteral("GCS UDP port."),
                                           QStringLiteral("port"), QStringLiteral("14550"));
    const QCommandLineOption lossOption(QStringLiteral("packet-loss"),
                                        QStringLiteral("Probability (0..1) of dropping an outgoing packet."),
                                        QStringLiteral("ratio"), QStringLiteral("0"));
    const QCommandLineOption homeOption(QStringLiteral("home"), QStringLiteral("Home position as lat,lon."),
                                        QStringLiteral("lat,lon"), QStringLiteral("39.9208,32.8541"));
    const QCommandLineOption demoOption(QStringLiteral("demo"),
                                        QStringLiteral("Arm, take off and fly a looping demo mission."));
    parser.addOptions({bindOption, portOption, gcsHostOption, gcsPortOption, lossOption, homeOption, demoOption});
    parser.process(app);

    const QStringList homeParts = parser.value(homeOption).split(QLatin1Char(','));
    bool latOk = false;
    bool lonOk = false;
    const geo::Coordinate home{homeParts.value(0).toDouble(&latOk), homeParts.value(1).toDouble(&lonOk)};
    if (homeParts.size() != 2 || !latOk || !lonOk) {
        std::fprintf(stderr, "Invalid --home, expected lat,lon\n");
        return 1;
    }

    SimLink::Config config;
    config.bindAddress = QHostAddress(parser.value(bindOption));
    config.port = quint16(parser.value(portOption).toUInt());
    config.gcsAddress = QHostAddress(parser.value(gcsHostOption));
    config.gcsPort = quint16(parser.value(gcsPortOption).toUInt());
    config.packetLoss = std::clamp(parser.value(lossOption).toDouble(), 0.0, 1.0);

    VehicleSim vehicle(home);
    SimLink link(&vehicle, config);

    QObject::connect(&link, &SimLink::commandHandled, [](proto::CommandType command, proto::Result result) {
        std::printf("[cmd] %s -> %s\n", qPrintable(proto::displayName(command)),
                    result == proto::Result::Accepted ? "accepted" : "rejected");
        std::fflush(stdout);
    });
    QObject::connect(&link, &SimLink::missionReceived, [](int count) {
        std::printf("[mission] received %d waypoints\n", count);
        std::fflush(stdout);
    });

    QString error;
    if (!link.start(&error)) {
        std::fprintf(stderr, "Cannot bind UDP port %u: %s\n", config.port, qPrintable(error));
        return 1;
    }
    std::printf("uav-sim listening on :%u, streaming to %s:%u, packet loss %.0f%%\n", link.localPort(),
                qPrintable(config.gcsAddress.toString()), config.gcsPort, config.packetLoss * 100);
    std::fflush(stdout);

    if (parser.isSet(demoOption)) {
        vehicle.setMission(demoMission(home));
        vehicle.setLoopMission(true);
        vehicle.handleCommand({proto::CommandType::Arm, 0});
        vehicle.handleCommand({proto::CommandType::StartMission, 0});
        std::printf("demo mode: flying a looping %lld-waypoint mission\n", qlonglong(vehicle.missionSize()));
    }

    QTimer status;
    QObject::connect(&status, &QTimer::timeout, [&] {
        const proto::GlobalPosition p = vehicle.globalPosition();
        const proto::BatteryStatus b = vehicle.battery();
        std::printf("[%s%s] %.6f, %.6f  alt %.1f m  gs %.1f m/s  batt %.0f%%  sent %llu dropped %llu\n",
                    qPrintable(proto::displayName(vehicle.mode())), vehicle.isArmed() ? " ARMED" : "",
                    p.latitude, p.longitude, p.altitude, p.groundSpeed, b.remaining,
                    qulonglong(link.sentPackets()), qulonglong(link.droppedPackets()));
        std::fflush(stdout);
    });
    status.start(5000);

    return app.exec();
}
