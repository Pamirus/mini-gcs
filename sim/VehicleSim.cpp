#include "VehicleSim.h"

#include <QRandomGenerator>
#include <QtMath>

#include <algorithm>
#include <cmath>

using proto::CommandType;
using proto::FlightMode;
using proto::Result;

namespace {

constexpr double kCruiseSpeed = 15.0;
constexpr double kAcceleration = 3.0;
constexpr double kMaxClimbRate = 3.0;
constexpr double kMaxSinkRate = 2.0;
constexpr double kLandingSinkRate = 1.2;
constexpr double kMaxTurnRate = 25.0;
constexpr double kHoverTurnRate = 90.0;
constexpr double kAcceptanceRadius = 8.0;
constexpr double kReturnAltitude = 40.0;
constexpr double kDefaultTakeoffAltitude = 30.0;
constexpr double kMinFlightAltitude = 5.0;
constexpr double kGravity = 9.81;
constexpr double kBatteryCapacityAh = 5.0;
constexpr double kLowBatteryPercent = 15.0;

double approach(double value, double target, double maxStep)
{
    return value + std::clamp(target - value, -maxStep, maxStep);
}

}

VehicleSim::VehicleSim(geo::Coordinate home)
    : m_home(home)
    , m_position(home)
{
}

void VehicleSim::step(double dt)
{
    m_time += dt;

    double targetSpeed = 0;
    double targetAltitude = m_targetAltitude;
    double desiredHeading = m_heading;

    switch (m_mode) {
    case FlightMode::Idle:
        targetAltitude = 0;
        break;
    case FlightMode::Takeoff:
        if (m_altitude >= m_targetAltitude - 0.5)
            setMode(FlightMode::Hold);
        break;
    case FlightMode::Hold:
        break;
    case FlightMode::Mission: {
        const proto::MissionItem &wp = m_mission.at(m_missionIndex);
        const geo::Coordinate target{wp.latitude, wp.longitude};
        targetAltitude = wp.altitude;
        if (m_altitude < kMinFlightAltitude && m_speed < 1.0)
            break;
        desiredHeading = geo::bearing(m_position, target);
        targetSpeed = kCruiseSpeed;
        if (geo::distance(m_position, target) < kAcceptanceRadius)
            advanceMission();
        break;
    }
    case FlightMode::ReturnToLaunch: {
        const double distance = geo::distance(m_position, m_home);
        desiredHeading = geo::bearing(m_position, m_home);
        targetSpeed = std::min(kCruiseSpeed, distance * 0.4);
        if (distance < 3.0)
            setMode(FlightMode::Land);
        break;
    }
    case FlightMode::Land:
        targetAltitude = 0;
        break;
    }

    double turnRate = 0;
    if (targetSpeed > 0 || m_speed > 0.5) {
        const double error = geo::headingDifference(m_heading, desiredHeading);
        const double maxTurn = m_speed < 5.0 ? kHoverTurnRate : kMaxTurnRate;
        turnRate = std::clamp(error * 1.5, -maxTurn, maxTurn);
        targetSpeed *= std::max(0.2, std::cos(qDegreesToRadians(std::min(std::abs(error), 90.0))));
    }
    m_heading = geo::normalizeHeading(m_heading + turnRate * dt);
    m_speed = approach(m_speed, targetSpeed, kAcceleration * dt);
    if (m_speed > 0.01)
        m_position = geo::destination(m_position, m_heading, m_speed * dt);

    const double desiredClimb = m_mode == FlightMode::Land
                                    ? -kLandingSinkRate
                                    : std::clamp((targetAltitude - m_altitude) * 0.8, -kMaxSinkRate, kMaxClimbRate);
    m_climbRate = approach(m_climbRate, desiredClimb, 2.0 * dt);
    m_altitude += m_climbRate * dt;
    if (m_altitude <= 0) {
        m_altitude = 0;
        m_climbRate = std::max(0.0, m_climbRate);
    }

    const double bank = qRadiansToDegrees(std::atan(m_speed * qDegreesToRadians(turnRate) / kGravity));
    m_roll = approach(m_roll, std::clamp(bank, -35.0, 35.0), 40.0 * dt);
    const double flightPath = qRadiansToDegrees(std::atan2(m_climbRate, std::max(m_speed, 4.0)));
    m_pitch = approach(m_pitch, flightPath, 20.0 * dt);

    if (m_mode == FlightMode::Land && m_altitude <= 0) {
        m_armed = false;
        setMode(FlightMode::Idle);
    }

    m_current = 0.3;
    if (m_armed)
        m_current = isAirborne() ? 14.0 + 0.5 * m_speed + 4.0 * std::max(m_climbRate, 0.0) : 1.5;
    m_batteryPercent = std::max(0.0, m_batteryPercent - m_current / (kBatteryCapacityAh * 36.0) * dt);

    if (m_batteryPercent < kLowBatteryPercent && isAirborne() && m_mode != FlightMode::ReturnToLaunch
        && m_mode != FlightMode::Land) {
        setMode(FlightMode::ReturnToLaunch);
    }
}

proto::Result VehicleSim::handleCommand(const proto::Command &command)
{
    switch (command.type) {
    case CommandType::Arm:
        if (m_armed)
            return Result::Accepted;
        if (m_mode != FlightMode::Idle || m_batteryPercent < kLowBatteryPercent)
            return Result::Rejected;
        m_armed = true;
        return Result::Accepted;

    case CommandType::Disarm:
        if (!m_armed)
            return Result::Accepted;
        if (isAirborne())
            return Result::Rejected;
        m_armed = false;
        setMode(FlightMode::Idle);
        return Result::Accepted;

    case CommandType::Takeoff:
        if (m_mode == FlightMode::Takeoff)
            return Result::Accepted;
        if (!m_armed || isAirborne())
            return Result::Rejected;
        m_targetAltitude = command.param > 0 ? command.param : kDefaultTakeoffAltitude;
        setMode(FlightMode::Takeoff);
        return Result::Accepted;

    case CommandType::StartMission:
        if (m_mode == FlightMode::Mission)
            return Result::Accepted;
        if (!m_armed || m_mission.isEmpty())
            return Result::Rejected;
        m_missionIndex = 0;
        setMode(FlightMode::Mission);
        return Result::Accepted;

    case CommandType::Hold:
        if (!isAirborne())
            return Result::Rejected;
        setMode(FlightMode::Hold);
        return Result::Accepted;

    case CommandType::ReturnToLaunch:
        if (m_mode == FlightMode::ReturnToLaunch)
            return Result::Accepted;
        if (!isAirborne())
            return Result::Rejected;
        setMode(FlightMode::ReturnToLaunch);
        return Result::Accepted;

    case CommandType::Land:
        if (m_mode == FlightMode::Land)
            return Result::Accepted;
        if (!isAirborne())
            return Result::Rejected;
        setMode(FlightMode::Land);
        return Result::Accepted;
    }
    return Result::Rejected;
}

void VehicleSim::setMission(const QList<proto::MissionItem> &items)
{
    m_mission = items;
    m_missionIndex = 0;
    if (m_mode == FlightMode::Mission && m_mission.isEmpty())
        setMode(FlightMode::Hold);
}

void VehicleSim::setMode(proto::FlightMode mode)
{
    m_mode = mode;
    switch (mode) {
    case FlightMode::Hold:
        m_targetAltitude = m_altitude;
        break;
    case FlightMode::ReturnToLaunch:
        m_targetAltitude = std::max(m_altitude, kReturnAltitude);
        break;
    default:
        break;
    }
}

void VehicleSim::advanceMission()
{
    ++m_missionIndex;
    if (m_missionIndex < m_mission.size())
        return;

    if (m_loopMission) {
        m_missionIndex = 0;
    } else {
        m_missionIndex = m_mission.size() - 1;
        setMode(FlightMode::Hold);
    }
}

proto::Heartbeat VehicleSim::heartbeat() const
{
    return {m_mode, m_armed};
}

proto::Attitude VehicleSim::attitude() const
{
    const double gust = isAirborne() ? 1.0 : 0.0;
    proto::Attitude a;
    a.roll = float(m_roll + gust * (1.2 * std::sin(m_time * 1.7) + 0.6 * std::sin(m_time * 4.3 + 1.0)));
    a.pitch = float(m_pitch + gust * (0.8 * std::sin(m_time * 1.3 + 0.5) + 0.4 * std::sin(m_time * 3.1)));
    a.yaw = float(geo::normalizeHeading(m_heading + gust * 0.5 * std::sin(m_time * 0.9)));
    return a;
}

proto::GlobalPosition VehicleSim::globalPosition() const
{
    proto::GlobalPosition p;
    p.latitude = m_position.lat;
    p.longitude = m_position.lon;
    p.altitude = float(m_altitude);
    p.groundSpeed = float(m_speed);
    p.climbRate = float(m_climbRate);
    p.heading = float(m_heading);
    return p;
}

proto::BatteryStatus VehicleSim::battery() const
{
    proto::BatteryStatus b;
    b.remaining = float(m_batteryPercent);
    b.current = float(m_current);
    b.voltage = float(19.8 + 5.4 * m_batteryPercent / 100.0 - 0.015 * m_current);
    return b;
}

proto::LinkStatus VehicleSim::linkStatus() const
{
    const double distance = std::max(10.0, geo::distance(m_position, m_home));
    const double noise = QRandomGenerator::global()->bounded(3.0) - 1.5;
    return {float(std::clamp(-40.0 - 20.0 * std::log10(distance / 10.0) + noise, -110.0, -30.0))};
}

proto::HomePosition VehicleSim::homePosition() const
{
    return {m_home.lat, m_home.lon};
}

proto::MissionCurrent VehicleSim::missionCurrent() const
{
    return {quint16(m_missionIndex), quint16(m_mission.size())};
}
