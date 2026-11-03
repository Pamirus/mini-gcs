#pragma once

#include "protocol/Messages.h"

#include <QElapsedTimer>
#include <QHostAddress>
#include <QObject>
#include <QTimer>
#include <QUdpSocket>

class VehicleSim;

class SimLink : public QObject
{
    Q_OBJECT

public:
    struct Config
    {
        QHostAddress bindAddress = QHostAddress::AnyIPv4;
        quint16 port = 14560;
        QHostAddress gcsAddress = QHostAddress::LocalHost;
        quint16 gcsPort = 14550;
        double packetLoss = 0.0;
    };

    SimLink(VehicleSim *vehicle, const Config &config, QObject *parent = nullptr);

    bool start(QString *error = nullptr);
    quint16 localPort() const { return m_socket.localPort(); }

    quint64 sentPackets() const { return m_sent; }
    quint64 droppedPackets() const { return m_dropped; }

signals:
    void commandHandled(proto::CommandType command, proto::Result result);
    void missionReceived(int count);

private:
    void tick();
    void readDatagrams();
    void handlePacket(const proto::Packet &packet);

    template <typename Message>
    void send(const Message &message);

    VehicleSim *m_vehicle;
    Config m_config;
    QUdpSocket m_socket;
    QTimer m_timer;
    QElapsedTimer m_clock;
    qint64 m_lastTickNs = 0;
    quint64 m_tickCount = 0;

    QHostAddress m_gcsAddress;
    quint16 m_gcsPort = 0;
    quint16 m_seq = 0;
    quint64 m_sent = 0;
    quint64 m_dropped = 0;

    proto::FrameParser m_parser;
    QList<proto::MissionItem> m_incomingMission;
    int m_incomingCount = -1;
};
