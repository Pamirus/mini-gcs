#pragma once

#include "geo/GeoUtils.h"
#include "protocol/Messages.h"

#include <QObject>
#include <QPointF>
#include <QTimer>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

class VehicleState : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Owned by Gcs")

    Q_PROPERTY(double roll READ roll NOTIFY telemetryChanged)
    Q_PROPERTY(double pitch READ pitch NOTIFY telemetryChanged)
    Q_PROPERTY(double yaw READ yaw NOTIFY telemetryChanged)
    Q_PROPERTY(double latitude READ latitude NOTIFY telemetryChanged)
    Q_PROPERTY(double longitude READ longitude NOTIFY telemetryChanged)
    Q_PROPERTY(double altitude READ altitude NOTIFY telemetryChanged)
    Q_PROPERTY(double groundSpeed READ groundSpeed NOTIFY telemetryChanged)
    Q_PROPERTY(double climbRate READ climbRate NOTIFY telemetryChanged)
    Q_PROPERTY(double course READ course NOTIFY telemetryChanged)
    Q_PROPERTY(double batteryPercent READ batteryPercent NOTIFY telemetryChanged)
    Q_PROPERTY(double voltage READ voltage NOTIFY telemetryChanged)
    Q_PROPERTY(double current READ current NOTIFY telemetryChanged)
    Q_PROPERTY(double rssi READ rssi NOTIFY telemetryChanged)
    Q_PROPERTY(double distanceToHome READ distanceToHome NOTIFY telemetryChanged)
    Q_PROPERTY(bool hasPosition READ hasPosition NOTIFY telemetryChanged)

    Q_PROPERTY(bool hasHome READ hasHome NOTIFY homeChanged)
    Q_PROPERTY(double homeLatitude READ homeLatitude NOTIFY homeChanged)
    Q_PROPERTY(double homeLongitude READ homeLongitude NOTIFY homeChanged)

    Q_PROPERTY(QString modeName READ modeName NOTIFY statusChanged)
    Q_PROPERTY(bool onMission READ isOnMission NOTIFY statusChanged)
    Q_PROPERTY(bool returning READ isReturning NOTIFY statusChanged)
    Q_PROPERTY(bool armed READ isArmed NOTIFY statusChanged)
    Q_PROPERTY(bool hasHeartbeat READ hasHeartbeat NOTIFY statusChanged)

    Q_PROPERTY(QVariantList trail READ trail NOTIFY trailChanged)

public:
    explicit VehicleState(QObject *parent = nullptr);

    void handlePacket(const proto::Packet &packet);
    Q_INVOKABLE void reset();
    Q_INVOKABLE void clearTrail();

    double roll() const { return m_attitude.roll; }
    double pitch() const { return m_attitude.pitch; }
    double yaw() const { return m_attitude.yaw; }
    double latitude() const { return m_position.latitude; }
    double longitude() const { return m_position.longitude; }
    double altitude() const { return m_position.altitude; }
    double groundSpeed() const { return m_position.groundSpeed; }
    double climbRate() const { return m_position.climbRate; }
    double course() const { return m_position.heading; }
    double batteryPercent() const { return m_battery.remaining; }
    double voltage() const { return m_battery.voltage; }
    double current() const { return m_battery.current; }
    double rssi() const { return m_rssi; }
    double distanceToHome() const;
    bool hasPosition() const { return m_hasPosition; }

    bool hasHome() const { return m_hasHome; }
    double homeLatitude() const { return m_home.latitude; }
    double homeLongitude() const { return m_home.longitude; }

    QString modeName() const;
    proto::FlightMode mode() const { return m_heartbeat.mode; }
    bool isOnMission() const { return mode() == proto::FlightMode::Mission; }
    bool isReturning() const { return mode() == proto::FlightMode::ReturnToLaunch; }
    bool isArmed() const { return m_heartbeat.armed; }
    bool hasHeartbeat() const { return m_hasHeartbeat; }

    QVariantList trail() const;

    static constexpr int kMaxTrailPoints = 4000;
    static constexpr double kTrailSpacing = 2.0;

signals:
    void telemetryChanged();
    void homeChanged();
    void statusChanged();
    void trailChanged();

private:
    void flush();

    proto::Attitude m_attitude;
    proto::GlobalPosition m_position;
    proto::BatteryStatus m_battery;
    proto::HomePosition m_home;
    proto::Heartbeat m_heartbeat;
    double m_rssi = -120;
    bool m_hasPosition = false;
    bool m_hasHome = false;
    bool m_hasHeartbeat = false;

    QList<QPointF> m_trail;
    bool m_telemetryDirty = false;
    bool m_trailDirty = false;
    QTimer m_notifyTimer;
};
