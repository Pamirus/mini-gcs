#pragma once

#include "TelemetryRecorder.h"
#include "protocol/Packet.h"

#include <QHostAddress>
#include <QObject>

class QTimer;
class QUdpSocket;

struct LinkConfig
{
    QHostAddress bindAddress = QHostAddress::AnyIPv4;
    quint16 port = 14550;
    int timeoutMs = 2000;
};

struct LinkStats
{
    double packetRate = 0;
    double byteRate = 0;
    double lossPercent = 0;
    quint64 crcErrors = 0;
    quint64 received = 0;
    quint64 lost = 0;
};

Q_DECLARE_METATYPE(LinkStats)

class LinkWorker : public QObject
{
    Q_OBJECT

public:
    explicit LinkWorker(const LinkConfig &config);
    ~LinkWorker() override;

public slots:
    void start();
    void send(const QByteArray &frame);
    void startRecording(const QString &path);
    void stopRecording();

signals:
    void started(bool ok, quint16 port, const QString &error);
    void packetReceived(const proto::Packet &packet);
    void connectionChanged(bool connected);
    void statsUpdated(const LinkStats &stats);
    void recordingChanged(bool recording, const QString &path, const QString &error);

private:
    void readDatagrams();
    void publishStats();
    void setConnected(bool connected);

    LinkConfig m_config;
    QUdpSocket *m_socket = nullptr;
    QTimer *m_watchdog = nullptr;
    QTimer *m_statsTimer = nullptr;

    proto::FrameParser m_parser;
    proto::SequenceTracker m_sequence;
    TelemetryRecorder m_recorder;

    QHostAddress m_peerAddress;
    quint16 m_peerPort = 0;
    bool m_connected = false;

    quint64 m_windowPackets = 0;
    quint64 m_windowBytes = 0;
    quint64 m_windowStartReceived = 0;
    quint64 m_windowStartLost = 0;
    double m_lossPercent = 0;
};
