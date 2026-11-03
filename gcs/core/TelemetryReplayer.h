#pragma once

#include "protocol/Packet.h"

#include <QElapsedTimer>
#include <QObject>
#include <QTimer>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

class TelemetryReplayer : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Owned by Gcs")
    Q_PROPERTY(bool active READ isActive NOTIFY loadedChanged)
    Q_PROPERTY(QString fileName READ fileName NOTIFY loadedChanged)
    Q_PROPERTY(double duration READ duration NOTIFY loadedChanged)
    Q_PROPERTY(bool playing READ isPlaying NOTIFY playingChanged)
    Q_PROPERTY(double position READ position NOTIFY positionChanged)
    Q_PROPERTY(double speed READ speed WRITE setSpeed NOTIFY speedChanged)
    Q_PROPERTY(QVariantList altitudeSeries READ altitudeSeries NOTIFY loadedChanged)
    Q_PROPERTY(QVariantList batterySeries READ batterySeries NOTIFY loadedChanged)
    Q_PROPERTY(QVariantList speedSeries READ speedSeries NOTIFY loadedChanged)
    Q_PROPERTY(QVariantMap summary READ summary NOTIFY loadedChanged)

public:
    explicit TelemetryReplayer(QObject *parent = nullptr);

    bool load(const QString &path, QString *error = nullptr);
    void close();

    bool isActive() const { return !m_records.isEmpty(); }
    QString fileName() const { return m_fileName; }
    double duration() const;
    bool isPlaying() const { return m_timer.isActive(); }
    double position() const { return m_position; }
    double speed() const { return m_speed; }
    void setSpeed(double speed);

    QVariantList altitudeSeries() const { return m_altitudeSeries; }
    QVariantList batterySeries() const { return m_batterySeries; }
    QVariantList speedSeries() const { return m_speedSeries; }
    QVariantMap summary() const { return m_summary; }

    Q_INVOKABLE void play();
    Q_INVOKABLE void pause();
    Q_INVOKABLE void seek(double positionMs);

    static constexpr int kMaxSeriesPoints = 600;

signals:
    void loadedChanged();
    void playingChanged();
    void positionChanged();
    void speedChanged();
    void rewound();
    void packetReceived(const proto::Packet &packet);

private:
    struct Record
    {
        qint64 timestamp = 0;
        QByteArray datagram;
    };

    void tick();
    void emitUntil(double positionMs);
    void analyse();

    QList<Record> m_records;
    qsizetype m_next = 0;
    proto::FrameParser m_parser;
    QString m_fileName;

    QTimer m_timer;
    QElapsedTimer m_wallClock;
    double m_position = 0;
    double m_speed = 1.0;

    QVariantList m_altitudeSeries;
    QVariantList m_batterySeries;
    QVariantList m_speedSeries;
    QVariantMap m_summary;
};
