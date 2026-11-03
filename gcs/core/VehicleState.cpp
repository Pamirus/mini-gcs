#include "VehicleState.h"

using proto::MsgId;

VehicleState::VehicleState(QObject *parent)
    : QObject(parent)
{
    m_notifyTimer.setInterval(33);
    connect(&m_notifyTimer, &QTimer::timeout, this, &VehicleState::flush);
    m_notifyTimer.start();
}

void VehicleState::handlePacket(const proto::Packet &packet)
{
    switch (MsgId(packet.msgId)) {
    case MsgId::Heartbeat:
        if (const auto hb = proto::decode<proto::Heartbeat>(packet)) {
            if (!m_hasHeartbeat || hb->mode != m_heartbeat.mode || hb->armed != m_heartbeat.armed) {
                m_heartbeat = *hb;
                m_hasHeartbeat = true;
                emit statusChanged();
            }
        }
        break;

    case MsgId::Attitude:
        if (const auto attitude = proto::decode<proto::Attitude>(packet)) {
            m_attitude = *attitude;
            m_telemetryDirty = true;
        }
        break;

    case MsgId::GlobalPosition:
        if (const auto position = proto::decode<proto::GlobalPosition>(packet)) {
            m_position = *position;
            m_hasPosition = true;
            m_telemetryDirty = true;

            const QPointF point(position->longitude, position->latitude);
            if (m_trail.isEmpty()
                || geo::distance({m_trail.last().y(), m_trail.last().x()}, {point.y(), point.x()})
                       >= kTrailSpacing) {
                m_trail.append(point);
                if (m_trail.size() > kMaxTrailPoints)
                    m_trail.removeFirst();
                m_trailDirty = true;
            }
        }
        break;

    case MsgId::BatteryStatus:
        if (const auto battery = proto::decode<proto::BatteryStatus>(packet)) {
            m_battery = *battery;
            m_telemetryDirty = true;
        }
        break;

    case MsgId::LinkStatus:
        if (const auto link = proto::decode<proto::LinkStatus>(packet)) {
            m_rssi = link->rssi;
            m_telemetryDirty = true;
        }
        break;

    case MsgId::HomePosition:
        if (const auto home = proto::decode<proto::HomePosition>(packet)) {
            if (!m_hasHome || home->latitude != m_home.latitude || home->longitude != m_home.longitude) {
                m_home = *home;
                m_hasHome = true;
                emit homeChanged();
            }
        }
        break;

    default:
        break;
    }
}

void VehicleState::reset()
{
    m_attitude = {};
    m_position = {};
    m_battery = {};
    m_home = {};
    m_heartbeat = {};
    m_rssi = -120;
    m_hasPosition = false;
    m_hasHome = false;
    m_hasHeartbeat = false;
    m_trail.clear();

    m_telemetryDirty = false;
    m_trailDirty = false;
    emit telemetryChanged();
    emit homeChanged();
    emit statusChanged();
    emit trailChanged();
}

void VehicleState::clearTrail()
{
    m_trail.clear();
    m_trailDirty = true;
}

double VehicleState::distanceToHome() const
{
    if (!m_hasHome || !m_hasPosition)
        return 0.0;
    return geo::distance({m_home.latitude, m_home.longitude}, {m_position.latitude, m_position.longitude});
}

QString VehicleState::modeName() const
{
    return m_hasHeartbeat ? proto::displayName(m_heartbeat.mode) : QStringLiteral("-");
}

QVariantList VehicleState::trail() const
{
    QVariantList result;
    result.reserve(m_trail.size());
    for (const QPointF &p : m_trail)
        result.append(p);
    return result;
}

void VehicleState::flush()
{
    if (m_telemetryDirty) {
        m_telemetryDirty = false;
        emit telemetryChanged();
    }
    if (m_trailDirty) {
        m_trailDirty = false;
        emit trailChanged();
    }
}
