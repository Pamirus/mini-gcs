#include "LinkManager.h"

LinkManager::LinkManager(const LinkConfig &config, QObject *parent)
    : QObject(parent)
{
    qRegisterMetaType<proto::Packet>();
    qRegisterMetaType<LinkStats>();

    m_worker = new LinkWorker(config);
    m_worker->moveToThread(&m_thread);
    m_thread.setObjectName(QStringLiteral("LinkThread"));

    connect(&m_thread, &QThread::started, m_worker, &LinkWorker::start);
    connect(&m_thread, &QThread::finished, m_worker, &QObject::deleteLater);

    connect(m_worker, &LinkWorker::started, this, [this](bool ok, quint16 port, const QString &error) {
        if (!ok) {
            emit errorOccurred(tr("Cannot open UDP link: %1").arg(error));
            return;
        }
        m_localPort = port;
        emit localPortChanged();
    });
    connect(m_worker, &LinkWorker::packetReceived, this, &LinkManager::onPacket);
    connect(m_worker, &LinkWorker::connectionChanged, this, [this](bool connected) {
        m_connected = connected;
        emit connectedChanged();
    });
    connect(m_worker, &LinkWorker::statsUpdated, this, [this](const LinkStats &stats) {
        m_stats = stats;
        emit statsChanged();
    });
    connect(m_worker, &LinkWorker::recordingChanged, this,
            [this](bool recording, const QString &path, const QString &error) {
                m_recording = recording;
                m_recordingPath = path;
                emit recordingChanged();
                if (!error.isEmpty())
                    emit errorOccurred(tr("Cannot record to %1: %2").arg(path, error));
            });

    m_retryTimer.setInterval(50);
    connect(&m_retryTimer, &QTimer::timeout, this, &LinkManager::retryPendingCommands);

    m_thread.start();
}

LinkManager::~LinkManager()
{
    m_thread.quit();
    m_thread.wait();
}

void LinkManager::arm()
{
    sendCommand(proto::CommandType::Arm);
}

void LinkManager::disarm()
{
    sendCommand(proto::CommandType::Disarm);
}

void LinkManager::takeoff(double altitude)
{
    sendCommand(proto::CommandType::Takeoff, float(altitude));
}

void LinkManager::startMission()
{
    sendCommand(proto::CommandType::StartMission);
}

void LinkManager::hold()
{
    sendCommand(proto::CommandType::Hold);
}

void LinkManager::returnToLaunch()
{
    sendCommand(proto::CommandType::ReturnToLaunch);
}

void LinkManager::land()
{
    sendCommand(proto::CommandType::Land);
}

void LinkManager::startRecording(const QString &path)
{
    QMetaObject::invokeMethod(m_worker, [worker = m_worker, path] { worker->startRecording(path); },
                              Qt::QueuedConnection);
}

void LinkManager::stopRecording()
{
    QMetaObject::invokeMethod(m_worker, [worker = m_worker] { worker->stopRecording(); }, Qt::QueuedConnection);
}

void LinkManager::sendFrame(const QByteArray &frame)
{
    QMetaObject::invokeMethod(m_worker, [worker = m_worker, frame] { worker->send(frame); },
                              Qt::QueuedConnection);
}

void LinkManager::sendCommand(proto::CommandType type, float param)
{
    PendingCommand pending{proto::Command{type, param}, 1, QDeadlineTimer(kCommandTimeoutMs)};
    m_pending.insert(quint8(type), pending);
    send(pending.command);
    if (!m_retryTimer.isActive())
        m_retryTimer.start();
}

void LinkManager::retryPendingCommands()
{
    QList<proto::CommandType> timedOut;
    for (auto it = m_pending.begin(); it != m_pending.end();) {
        if (!it->deadline.hasExpired()) {
            ++it;
            continue;
        }
        if (it->attempts >= kCommandAttempts) {
            timedOut.append(it->command.type);
            it = m_pending.erase(it);
            continue;
        }
        ++it->attempts;
        it->deadline.setRemainingTime(kCommandTimeoutMs);
        send(it->command);
        ++it;
    }
    if (m_pending.isEmpty())
        m_retryTimer.stop();

    for (const proto::CommandType type : timedOut)
        emit commandFinished(proto::displayName(type), false, tr("no response"));
}

void LinkManager::onPacket(const proto::Packet &packet)
{
    if (const auto ack = proto::decode<proto::CommandAck>(packet)) {
        if (m_pending.remove(quint8(ack->command))) {
            const bool accepted = ack->result == proto::Result::Accepted;
            emit commandFinished(proto::displayName(ack->command), accepted,
                                 accepted ? tr("accepted") : tr("rejected"));
        }
    }
    emit packetReceived(packet);
}
