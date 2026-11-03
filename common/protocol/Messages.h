#pragma once

#include "Packet.h"

#include <QDataStream>
#include <QIODevice>
#include <QString>

#include <optional>

namespace proto {

enum class MsgId : quint8 {
    Heartbeat = 0x01,
    Attitude = 0x02,
    GlobalPosition = 0x03,
    BatteryStatus = 0x04,
    LinkStatus = 0x05,
    HomePosition = 0x06,
    Command = 0x10,
    CommandAck = 0x11,
    MissionCount = 0x20,
    MissionRequest = 0x21,
    MissionItem = 0x22,
    MissionAck = 0x23,
    MissionCurrent = 0x24,
    MissionRequestList = 0x25,
};

enum class FlightMode : quint8 { Idle, Takeoff, Hold, Mission, ReturnToLaunch, Land };
enum class CommandType : quint8 { Arm, Disarm, Takeoff, StartMission, Hold, ReturnToLaunch, Land };
enum class Result : quint8 { Accepted, Rejected };

QString displayName(FlightMode mode);
QString displayName(CommandType command);

struct Heartbeat
{
    static constexpr MsgId id = MsgId::Heartbeat;
    FlightMode mode = FlightMode::Idle;
    bool armed = false;
};

struct Attitude
{
    static constexpr MsgId id = MsgId::Attitude;
    float roll = 0;
    float pitch = 0;
    float yaw = 0;
};

struct GlobalPosition
{
    static constexpr MsgId id = MsgId::GlobalPosition;
    double latitude = 0;
    double longitude = 0;
    float altitude = 0;
    float groundSpeed = 0;
    float climbRate = 0;
    float heading = 0;
};

struct BatteryStatus
{
    static constexpr MsgId id = MsgId::BatteryStatus;
    float voltage = 0;
    float current = 0;
    float remaining = 0;
};

struct LinkStatus
{
    static constexpr MsgId id = MsgId::LinkStatus;
    float rssi = 0;
};

struct HomePosition
{
    static constexpr MsgId id = MsgId::HomePosition;
    double latitude = 0;
    double longitude = 0;
};

struct Command
{
    static constexpr MsgId id = MsgId::Command;
    CommandType type = CommandType::Arm;
    float param = 0;
};

struct CommandAck
{
    static constexpr MsgId id = MsgId::CommandAck;
    CommandType command = CommandType::Arm;
    Result result = Result::Accepted;
};

struct MissionRequestList
{
    static constexpr MsgId id = MsgId::MissionRequestList;
};

struct MissionCount
{
    static constexpr MsgId id = MsgId::MissionCount;
    quint16 count = 0;
};

struct MissionRequest
{
    static constexpr MsgId id = MsgId::MissionRequest;
    quint16 seq = 0;
};

struct MissionItem
{
    static constexpr MsgId id = MsgId::MissionItem;
    quint16 seq = 0;
    double latitude = 0;
    double longitude = 0;
    float altitude = 0;
};

struct MissionAck
{
    static constexpr MsgId id = MsgId::MissionAck;
    Result result = Result::Accepted;
};

struct MissionCurrent
{
    static constexpr MsgId id = MsgId::MissionCurrent;
    quint16 seq = 0;
    quint16 total = 0;
};

QDataStream &operator<<(QDataStream &s, const Heartbeat &m);
QDataStream &operator>>(QDataStream &s, Heartbeat &m);
QDataStream &operator<<(QDataStream &s, const Attitude &m);
QDataStream &operator>>(QDataStream &s, Attitude &m);
QDataStream &operator<<(QDataStream &s, const GlobalPosition &m);
QDataStream &operator>>(QDataStream &s, GlobalPosition &m);
QDataStream &operator<<(QDataStream &s, const BatteryStatus &m);
QDataStream &operator>>(QDataStream &s, BatteryStatus &m);
QDataStream &operator<<(QDataStream &s, const LinkStatus &m);
QDataStream &operator>>(QDataStream &s, LinkStatus &m);
QDataStream &operator<<(QDataStream &s, const HomePosition &m);
QDataStream &operator>>(QDataStream &s, HomePosition &m);
QDataStream &operator<<(QDataStream &s, const Command &m);
QDataStream &operator>>(QDataStream &s, Command &m);
QDataStream &operator<<(QDataStream &s, const CommandAck &m);
QDataStream &operator>>(QDataStream &s, CommandAck &m);
QDataStream &operator<<(QDataStream &s, const MissionRequestList &m);
QDataStream &operator>>(QDataStream &s, MissionRequestList &m);
QDataStream &operator<<(QDataStream &s, const MissionCount &m);
QDataStream &operator>>(QDataStream &s, MissionCount &m);
QDataStream &operator<<(QDataStream &s, const MissionRequest &m);
QDataStream &operator>>(QDataStream &s, MissionRequest &m);
QDataStream &operator<<(QDataStream &s, const MissionItem &m);
QDataStream &operator>>(QDataStream &s, MissionItem &m);
QDataStream &operator<<(QDataStream &s, const MissionAck &m);
QDataStream &operator>>(QDataStream &s, MissionAck &m);
QDataStream &operator<<(QDataStream &s, const MissionCurrent &m);
QDataStream &operator>>(QDataStream &s, MissionCurrent &m);

template <typename Message>
QByteArray encode(const Message &message, quint16 seq)
{
    QByteArray payload;
    QDataStream out(&payload, QIODevice::WriteOnly);
    out.setFloatingPointPrecision(QDataStream::SinglePrecision);
    out << message;
    return encodeFrame(quint8(Message::id), seq, payload);
}

template <typename Message>
std::optional<Message> decode(const Packet &packet)
{
    if (packet.msgId != quint8(Message::id))
        return std::nullopt;

    QDataStream in(packet.payload);
    in.setFloatingPointPrecision(QDataStream::SinglePrecision);
    Message message;
    in >> message;
    if (in.status() != QDataStream::Ok)
        return std::nullopt;
    return message;
}

}
