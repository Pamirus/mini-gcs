#pragma once

#include "LinkWorker.h"
#include "protocol/Messages.h"

#include <QDeadlineTimer>
#include <QHash>
#include <QObject>
#include <QThread>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

class LinkManager : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Owned by Gcs")
    Q_PROPERTY(bool connected READ isConnected NOTIFY connectedChanged)
    Q_PROPERTY(int localPort READ localPort NOTIFY localPortChanged)
    Q_PROPERTY(double packetRate READ packetRate NOTIFY statsChanged)
    Q_PROPERTY(double byteRate READ byteRate NOTIFY statsChanged)
    Q_PROPERTY(double lossPercent READ lossPercent NOTIFY statsChanged)
    Q_PROPERTY(int crcErrors READ crcErrors NOTIFY statsChanged)
    Q_PROPERTY(bool recording READ isRecording NOTIFY recordingChanged)
    Q_PROPERTY(QString recordingPath READ recordingPath NOTIFY recordingChanged)

public:
    explicit LinkManager(const LinkConfig &config, QObject *parent = nullptr);
    ~LinkManager() override;

    bool isConnected() const { return m_connected; }
    int localPort() const { return m_localPort; }
    double packetRate() const { return m_stats.packetRate; }
    double byteRate() const { return m_stats.byteRate; }
    double lossPercent() const { return m_stats.lossPercent; }
    int crcErrors() const { return int(m_stats.crcErrors); }
    bool isRecording() const { return m_recording; }
    QString recordingPath() const { return m_recordingPath; }

    template <typename Message>
    void send(const Message &message)
    {
        sendFrame(proto::encode(message, m_txSeq++));
    }

    Q_INVOKABLE void arm();
    Q_INVOKABLE void disarm();
    Q_INVOKABLE void takeoff(double altitude);
    Q_INVOKABLE void startMission();
    Q_INVOKABLE void hold();
    Q_INVOKABLE void returnToLaunch();
    Q_INVOKABLE void land();

    void startRecording(const QString &path);
    void stopRecording();

    static constexpr int kCommandTimeoutMs = 400;
    static constexpr int kCommandAttempts = 4;

signals:
    void connectedChanged();
    void localPortChanged();
    void statsChanged();
    void recordingChanged();
    void packetReceived(const proto::Packet &packet);
    void commandFinished(const QString &command, bool accepted, const QString &detail);
    void errorOccurred(const QString &message);

private:
    struct PendingCommand
    {
        proto::Command command;
        int attempts = 0;
        QDeadlineTimer deadline;
    };

    void sendFrame(const QByteArray &frame);
    void sendCommand(proto::CommandType type, float param = 0.0f);
    void retryPendingCommands();
    void onPacket(const proto::Packet &packet);

    QThread m_thread;
    LinkWorker *m_worker = nullptr;
    quint16 m_txSeq = 0;

    bool m_connected = false;
    int m_localPort = 0;
    LinkStats m_stats;
    bool m_recording = false;
    QString m_recordingPath;

    QHash<quint8, PendingCommand> m_pending;
    QTimer m_retryTimer;
};
