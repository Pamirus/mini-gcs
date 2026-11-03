#include "SimLink.h"

#include "VehicleSim.h"

#include <QNetworkDatagram>
#include <QRandomGenerator>

#include <algorithm>

using proto::MsgId;

namespace {
constexpr int kTickIntervalMs = 20;
}

SimLink::SimLink(VehicleSim *vehicle, const Config &config, QObject *parent)
    : QObject(parent)
    , m_vehicle(vehicle)
    , m_config(config)
    , m_gcsAddress(config.gcsAddress)
    , m_gcsPort(config.gcsPort)
{
    m_timer.setTimerType(Qt::PreciseTimer);
    m_timer.setInterval(kTickIntervalMs);
    connect(&m_timer, &QTimer::timeout, this, &SimLink::tick);
    connect(&m_socket, &QUdpSocket::readyRead, this, &SimLink::readDatagrams);
}

bool SimLink::start(QString *error)
{
    if (!m_socket.bind(m_config.bindAddress, m_config.port)) {
        if (error)
            *error = m_socket.errorString();
        return false;
    }
    m_clock.start();
    m_lastTickNs = 0;
    m_timer.start();
    return true;
}

void SimLink::tick()
{
    const qint64 now = m_clock.nsecsElapsed();
    const double dt = std::min((now - m_lastTickNs) / 1e9, 0.1);
    m_lastTickNs = now;
    m_vehicle->step(dt);

    ++m_tickCount;
    if (m_tickCount % 2 == 0)
        send(m_vehicle->attitude());
    if (m_tickCount % 5 == 0)
        send(m_vehicle->globalPosition());
    if (m_tickCount % 50 == 0) {
        send(m_vehicle->heartbeat());
        send(m_vehicle->battery());
        send(m_vehicle->linkStatus());
        send(m_vehicle->homePosition());
        if (m_vehicle->missionSize() > 0)
            send(m_vehicle->missionCurrent());
    }
}

void SimLink::readDatagrams()
{
    while (m_socket.hasPendingDatagrams()) {
        const QNetworkDatagram datagram = m_socket.receiveDatagram();
        if (!datagram.isValid())
            continue;

        const auto packets = m_parser.feed(datagram.data());
        if (packets.isEmpty())
            continue;

        m_gcsAddress = datagram.senderAddress();
        m_gcsPort = quint16(datagram.senderPort());
        for (const proto::Packet &packet : packets)
            handlePacket(packet);
    }
}

void SimLink::handlePacket(const proto::Packet &packet)
{
    switch (MsgId(packet.msgId)) {
    case MsgId::Command:
        if (const auto command = proto::decode<proto::Command>(packet)) {
            const proto::Result result = m_vehicle->handleCommand(*command);
            send(proto::CommandAck{command->type, result});
            emit commandHandled(command->type, result);
        }
        break;

    case MsgId::MissionCount:
        if (const auto count = proto::decode<proto::MissionCount>(packet)) {
            m_incomingMission.clear();
            if (count->count == 0) {
                m_incomingCount = -1;
                m_vehicle->setMission({});
                send(proto::MissionAck{proto::Result::Accepted});
                emit missionReceived(0);
            } else {
                m_incomingCount = count->count;
                send(proto::MissionRequest{0});
            }
        }
        break;

    case MsgId::MissionRequestList:
        send(proto::MissionCount{quint16(m_vehicle->missionSize())});
        break;

    case MsgId::MissionRequest:
        if (const auto request = proto::decode<proto::MissionRequest>(packet)) {
            if (request->seq < m_vehicle->missionSize())
                send(m_vehicle->mission().at(request->seq));
        }
        break;

    case MsgId::MissionItem:
        if (const auto item = proto::decode<proto::MissionItem>(packet)) {
            if (m_incomingCount < 0) {
                send(proto::MissionAck{proto::Result::Accepted});
                break;
            }
            if (item->seq == m_incomingMission.size())
                m_incomingMission.append(*item);

            if (m_incomingMission.size() == m_incomingCount) {
                m_vehicle->setMission(m_incomingMission);
                m_incomingCount = -1;
                send(proto::MissionAck{proto::Result::Accepted});
                emit missionReceived(int(m_incomingMission.size()));
            } else {
                send(proto::MissionRequest{quint16(m_incomingMission.size())});
            }
        }
        break;

    default:
        break;
    }
}

template <typename Message>
void SimLink::send(const Message &message)
{
    const QByteArray frame = proto::encode(message, m_seq++);
    if (m_config.packetLoss > 0.0 && QRandomGenerator::global()->generateDouble() < m_config.packetLoss) {
        ++m_dropped;
        return;
    }
    m_socket.writeDatagram(frame, m_gcsAddress, m_gcsPort);
    ++m_sent;
}
