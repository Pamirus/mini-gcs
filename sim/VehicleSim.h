#pragma once

#include "geo/GeoUtils.h"
#include "protocol/Messages.h"

#include <QList>

class VehicleSim
{
public:
    explicit VehicleSim(geo::Coordinate home);

    void step(double dt);

    proto::Result handleCommand(const proto::Command &command);
    void setMission(const QList<proto::MissionItem> &items);
    void setLoopMission(bool loop) { m_loopMission = loop; }

    proto::FlightMode mode() const { return m_mode; }
    bool isArmed() const { return m_armed; }
    bool isAirborne() const { return m_altitude > 0.5; }
    qsizetype missionSize() const { return m_mission.size(); }
    const QList<proto::MissionItem> &mission() const { return m_mission; }
    geo::Coordinate position() const { return m_position; }
    double altitude() const { return m_altitude; }

    proto::Heartbeat heartbeat() const;
    proto::Attitude attitude() const;
    proto::GlobalPosition globalPosition() const;
    proto::BatteryStatus battery() const;
    proto::LinkStatus linkStatus() const;
    proto::HomePosition homePosition() const;
    proto::MissionCurrent missionCurrent() const;

private:
    void setMode(proto::FlightMode mode);
    void advanceMission();

    geo::Coordinate m_home;
    geo::Coordinate m_position;
    double m_altitude = 0;
    double m_heading = 0;
    double m_speed = 0;
    double m_climbRate = 0;
    double m_roll = 0;
    double m_pitch = 0;
    double m_targetAltitude = 0;
    double m_batteryPercent = 100;
    double m_current = 0;
    double m_time = 0;

    proto::FlightMode m_mode = proto::FlightMode::Idle;
    bool m_armed = false;

    QList<proto::MissionItem> m_mission;
    qsizetype m_missionIndex = 0;
    bool m_loopMission = false;
};
