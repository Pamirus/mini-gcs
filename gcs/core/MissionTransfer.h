#pragma once

#include "protocol/Messages.h"

#include <QObject>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

#include <functional>

class LinkManager;

class MissionTransfer : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Owned by Gcs")
    Q_PROPERTY(State state READ state NOTIFY stateChanged)
    Q_PROPERTY(bool busy READ isBusy NOTIFY stateChanged)
    Q_PROPERTY(double progress READ progress NOTIFY progressChanged)

public:
    enum class State { Idle, Uploading, Downloading, Done, Failed };
    Q_ENUM(State)

    static constexpr int kTimeoutMs = 500;
    static constexpr int kMaxRetries = 5;

    explicit MissionTransfer(LinkManager *link, QObject *parent = nullptr);

    void upload(const QList<proto::MissionItem> &items);
    void download();
    void handlePacket(const proto::Packet &packet);

    State state() const { return m_state; }
    bool isBusy() const { return m_state == State::Uploading || m_state == State::Downloading; }
    double progress() const { return m_progress; }
    QList<proto::MissionItem> items() const { return m_items; }

signals:
    void stateChanged();
    void progressChanged();
    void uploadFinished(bool success, const QString &message);
    void downloadFinished(bool success, const QString &message);

private:
    void handleUploadPacket(const proto::Packet &packet);
    void handleDownloadPacket(const proto::Packet &packet);

    void sendReliably(std::function<void()> send);
    void onTimeout();
    void finish(bool success, const QString &message);
    void setState(State state);
    void setProgress(double progress);

    LinkManager *m_link;
    QList<proto::MissionItem> m_items;
    int m_expectedCount = -1;
    std::function<void()> m_resend;
    QTimer m_timer;
    int m_retries = 0;
    State m_state = State::Idle;
    double m_progress = 0.0;
};
