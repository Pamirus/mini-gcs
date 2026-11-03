#include "TelemetryReplayer.h"

#include "TelemetryRecorder.h"
#include "geo/GeoUtils.h"
#include "protocol/Messages.h"

#include <QFile>
#include <QFileInfo>
#include <QPointF>

#include <algorithm>

namespace {

QVariantList downsample(const QList<QPointF> &points, int maxPoints)
{
    QVariantList result;
    if (points.isEmpty())
        return result;
    const double step = std::max(1.0, double(points.size()) / maxPoints);
    for (double i = 0; i < points.size(); i += step)
        result.append(points.at(qsizetype(i)));
    if (result.last().toPointF() != points.last())
        result.append(points.last());
    return result;
}

}

TelemetryReplayer::TelemetryReplayer(QObject *parent)
    : QObject(parent)
{
    m_timer.setInterval(16);
    connect(&m_timer, &QTimer::timeout, this, &TelemetryReplayer::tick);
}

bool TelemetryReplayer::load(const QString &path, QString *error)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        if (error)
            *error = file.errorString();
        return false;
    }
    if (file.read(telemetrylog::kMagicSize) != QByteArray(telemetrylog::kMagic, telemetrylog::kMagicSize)) {
        if (error)
            *error = tr("not a mini-gcs flight log");
        return false;
    }

    QDataStream in(&file);
    in.setVersion(telemetrylog::kStreamVersion);
    QList<Record> records;
    while (!in.atEnd()) {
        Record record;
        in >> record.timestamp >> record.datagram;
        if (in.status() != QDataStream::Ok)
            break;
        records.append(std::move(record));
    }
    if (records.isEmpty()) {
        if (error)
            *error = tr("log contains no telemetry");
        return false;
    }

    pause();
    m_records = std::move(records);
    m_fileName = QFileInfo(path).fileName();
    m_next = 0;
    m_position = 0;
    m_parser.reset();
    analyse();

    emit loadedChanged();
    emit positionChanged();
    return true;
}

void TelemetryReplayer::close()
{
    pause();
    m_records.clear();
    m_fileName.clear();
    m_altitudeSeries.clear();
    m_batterySeries.clear();
    m_speedSeries.clear();
    m_summary.clear();
    m_position = 0;
    emit loadedChanged();
    emit positionChanged();
}

double TelemetryReplayer::duration() const
{
    return m_records.isEmpty() ? 0.0 : double(m_records.last().timestamp);
}

void TelemetryReplayer::setSpeed(double speed)
{
    speed = std::clamp(speed, 0.25, 16.0);
    if (qFuzzyCompare(speed, m_speed))
        return;
    m_speed = speed;
    emit speedChanged();
}

void TelemetryReplayer::play()
{
    if (!isActive() || isPlaying())
        return;
    if (m_position >= duration())
        seek(0);
    m_wallClock.start();
    m_timer.start();
    emit playingChanged();
}

void TelemetryReplayer::pause()
{
    if (!isPlaying())
        return;
    m_timer.stop();
    emit playingChanged();
}

void TelemetryReplayer::seek(double positionMs)
{
    if (!isActive())
        return;
    emit rewound();
    m_next = 0;
    m_parser.reset();
    m_position = std::clamp(positionMs, 0.0, duration());
    emitUntil(m_position);
    emit positionChanged();
}

void TelemetryReplayer::tick()
{
    m_position += m_wallClock.restart() * m_speed;
    if (m_position >= duration()) {
        m_position = duration();
        emitUntil(m_position);
        pause();
    } else {
        emitUntil(m_position);
    }
    emit positionChanged();
}

void TelemetryReplayer::emitUntil(double positionMs)
{
    while (m_next < m_records.size() && m_records.at(m_next).timestamp <= positionMs) {
        for (const proto::Packet &packet : m_parser.feed(m_records.at(m_next).datagram))
            emit packetReceived(packet);
        ++m_next;
    }
}

void TelemetryReplayer::analyse()
{
    QList<QPointF> altitude;
    QList<QPointF> battery;
    QList<QPointF> speed;
    double maxAltitude = 0;
    double maxSpeed = 0;
    double distance = 0;
    double firstBattery = -1;
    double lastBattery = -1;
    bool hasLast = false;
    geo::Coordinate last;
    int packets = 0;

    proto::FrameParser parser;
    for (const Record &record : std::as_const(m_records)) {
        const double t = record.timestamp / 1000.0;
        for (const proto::Packet &packet : parser.feed(record.datagram)) {
            ++packets;
            if (const auto p = proto::decode<proto::GlobalPosition>(packet)) {
                altitude.append({t, p->altitude});
                speed.append({t, p->groundSpeed});
                maxAltitude = std::max(maxAltitude, double(p->altitude));
                maxSpeed = std::max(maxSpeed, double(p->groundSpeed));
                const geo::Coordinate here{p->latitude, p->longitude};
                if (hasLast)
                    distance += geo::distance(last, here);
                last = here;
                hasLast = true;
            } else if (const auto b = proto::decode<proto::BatteryStatus>(packet)) {
                battery.append({t, b->remaining});
                if (firstBattery < 0)
                    firstBattery = b->remaining;
                lastBattery = b->remaining;
            }
        }
    }

    m_altitudeSeries = downsample(altitude, kMaxSeriesPoints);
    m_batterySeries = downsample(battery, kMaxSeriesPoints);
    m_speedSeries = downsample(speed, kMaxSeriesPoints);
    m_summary = {
        {QStringLiteral("durationSeconds"), duration() / 1000.0},
        {QStringLiteral("maxAltitude"), maxAltitude},
        {QStringLiteral("maxSpeed"), maxSpeed},
        {QStringLiteral("distance"), distance},
        {QStringLiteral("batteryUsed"), firstBattery >= 0 ? firstBattery - lastBattery : 0.0},
        {QStringLiteral("packets"), packets},
        {QStringLiteral("crcErrors"), qulonglong(parser.crcErrors())},
    };
}
