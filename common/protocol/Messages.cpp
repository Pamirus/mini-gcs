#include "Messages.h"

#include <QCoreApplication>

#include <cmath>

namespace proto {

namespace {

qint32 toE7(double degrees)
{
    return qint32(std::lround(degrees * 1e7));
}

double fromE7(qint32 value)
{
    return value / 1e7;
}

template <typename Enum>
void readEnum(QDataStream &s, Enum &value, Enum last)
{
    quint8 raw = 0;
    s >> raw;
    if (raw > quint8(last)) {
        s.setStatus(QDataStream::ReadCorruptData);
        return;
    }
    value = Enum(raw);
}

}

QString displayName(FlightMode mode)
{
    switch (mode) {
    case FlightMode::Idle: return QCoreApplication::translate("proto", "IDLE");
    case FlightMode::Takeoff: return QCoreApplication::translate("proto", "TAKEOFF");
    case FlightMode::Hold: return QCoreApplication::translate("proto", "HOLD");
    case FlightMode::Mission: return QCoreApplication::translate("proto", "MISSION");
    case FlightMode::ReturnToLaunch: return QCoreApplication::translate("proto", "RTL");
    case FlightMode::Land: return QCoreApplication::translate("proto", "LAND");
    }
    return QCoreApplication::translate("proto", "UNKNOWN");
}

QString displayName(CommandType command)
{
    switch (command) {
    case CommandType::Arm: return QCoreApplication::translate("proto", "ARM");
    case CommandType::Disarm: return QCoreApplication::translate("proto", "DISARM");
    case CommandType::Takeoff: return QCoreApplication::translate("proto", "TAKEOFF");
    case CommandType::StartMission: return QCoreApplication::translate("proto", "START MISSION");
    case CommandType::Hold: return QCoreApplication::translate("proto", "HOLD");
    case CommandType::ReturnToLaunch: return QCoreApplication::translate("proto", "RTL");
    case CommandType::Land: return QCoreApplication::translate("proto", "LAND");
    }
    return QCoreApplication::translate("proto", "UNKNOWN");
}

QDataStream &operator<<(QDataStream &s, const Heartbeat &m)
{
    return s << quint8(m.mode) << quint8(m.armed);
}

QDataStream &operator>>(QDataStream &s, Heartbeat &m)
{
    readEnum(s, m.mode, FlightMode::Land);
    quint8 armed = 0;
    s >> armed;
    m.armed = armed != 0;
    return s;
}

QDataStream &operator<<(QDataStream &s, const Attitude &m)
{
    return s << m.roll << m.pitch << m.yaw;
}

QDataStream &operator>>(QDataStream &s, Attitude &m)
{
    return s >> m.roll >> m.pitch >> m.yaw;
}

QDataStream &operator<<(QDataStream &s, const GlobalPosition &m)
{
    return s << toE7(m.latitude) << toE7(m.longitude) << m.altitude << m.groundSpeed << m.climbRate
             << m.heading;
}

QDataStream &operator>>(QDataStream &s, GlobalPosition &m)
{
    qint32 lat = 0;
    qint32 lon = 0;
    s >> lat >> lon >> m.altitude >> m.groundSpeed >> m.climbRate >> m.heading;
    m.latitude = fromE7(lat);
    m.longitude = fromE7(lon);
    return s;
}

QDataStream &operator<<(QDataStream &s, const BatteryStatus &m)
{
    return s << m.voltage << m.current << m.remaining;
}

QDataStream &operator>>(QDataStream &s, BatteryStatus &m)
{
    return s >> m.voltage >> m.current >> m.remaining;
}

QDataStream &operator<<(QDataStream &s, const LinkStatus &m)
{
    return s << m.rssi;
}

QDataStream &operator>>(QDataStream &s, LinkStatus &m)
{
    return s >> m.rssi;
}

QDataStream &operator<<(QDataStream &s, const HomePosition &m)
{
    return s << toE7(m.latitude) << toE7(m.longitude);
}

QDataStream &operator>>(QDataStream &s, HomePosition &m)
{
    qint32 lat = 0;
    qint32 lon = 0;
    s >> lat >> lon;
    m.latitude = fromE7(lat);
    m.longitude = fromE7(lon);
    return s;
}

QDataStream &operator<<(QDataStream &s, const Command &m)
{
    return s << quint8(m.type) << m.param;
}

QDataStream &operator>>(QDataStream &s, Command &m)
{
    readEnum(s, m.type, CommandType::Land);
    return s >> m.param;
}

QDataStream &operator<<(QDataStream &s, const CommandAck &m)
{
    return s << quint8(m.command) << quint8(m.result);
}

QDataStream &operator>>(QDataStream &s, CommandAck &m)
{
    readEnum(s, m.command, CommandType::Land);
    readEnum(s, m.result, Result::Rejected);
    return s;
}

QDataStream &operator<<(QDataStream &s, const MissionCount &m)
{
    return s << m.count;
}

QDataStream &operator>>(QDataStream &s, MissionCount &m)
{
    return s >> m.count;
}

QDataStream &operator<<(QDataStream &s, const MissionRequestList &)
{
    return s;
}

QDataStream &operator>>(QDataStream &s, MissionRequestList &)
{
    return s;
}

QDataStream &operator<<(QDataStream &s, const MissionRequest &m)
{
    return s << m.seq;
}

QDataStream &operator>>(QDataStream &s, MissionRequest &m)
{
    return s >> m.seq;
}

QDataStream &operator<<(QDataStream &s, const MissionItem &m)
{
    return s << m.seq << toE7(m.latitude) << toE7(m.longitude) << m.altitude;
}

QDataStream &operator>>(QDataStream &s, MissionItem &m)
{
    qint32 lat = 0;
    qint32 lon = 0;
    s >> m.seq >> lat >> lon >> m.altitude;
    m.latitude = fromE7(lat);
    m.longitude = fromE7(lon);
    return s;
}

QDataStream &operator<<(QDataStream &s, const MissionAck &m)
{
    return s << quint8(m.result);
}

QDataStream &operator>>(QDataStream &s, MissionAck &m)
{
    readEnum(s, m.result, Result::Rejected);
    return s;
}

QDataStream &operator<<(QDataStream &s, const MissionCurrent &m)
{
    return s << m.seq << m.total;
}

QDataStream &operator>>(QDataStream &s, MissionCurrent &m)
{
    return s >> m.seq >> m.total;
}

}
