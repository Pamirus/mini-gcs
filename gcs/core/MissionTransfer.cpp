#include "MissionTransfer.h"

#include "LinkManager.h"

MissionTransfer::MissionTransfer(LinkManager *link, QObject *parent)
    : QObject(parent)
    , m_link(link)
{
    m_timer.setSingleShot(true);
    m_timer.setInterval(kTimeoutMs);
    connect(&m_timer, &QTimer::timeout, this, &MissionTransfer::onTimeout);
}

void MissionTransfer::upload(const QList<proto::MissionItem> &items)
{
    m_items = items;
    m_retries = 0;
    setState(State::Uploading);
    setProgress(0.0);
    sendReliably([this, count = quint16(items.size())] { m_link->send(proto::MissionCount{count}); });
}

void MissionTransfer::download()
{
    m_items.clear();
    m_expectedCount = -1;
    m_retries = 0;
    setState(State::Downloading);
    setProgress(0.0);
    sendReliably([this] { m_link->send(proto::MissionRequestList{}); });
}

void MissionTransfer::handlePacket(const proto::Packet &packet)
{
    if (m_state == State::Uploading)
        handleUploadPacket(packet);
    else if (m_state == State::Downloading)
        handleDownloadPacket(packet);
}

void MissionTransfer::handleUploadPacket(const proto::Packet &packet)
{
    if (const auto request = proto::decode<proto::MissionRequest>(packet)) {
        if (request->seq < m_items.size()) {
            m_retries = 0;
            setProgress(double(request->seq) / double(m_items.size()));
            sendReliably([this, item = m_items.at(request->seq)] { m_link->send(item); });
        }
    } else if (const auto ack = proto::decode<proto::MissionAck>(packet)) {
        if (ack->result != proto::Result::Accepted)
            finish(false, tr("Vehicle rejected the mission"));
        else if (m_items.isEmpty())
            finish(true, tr("Mission cleared on vehicle"));
        else
            finish(true, tr("Mission uploaded (%1 waypoints)").arg(m_items.size()));
    }
}

void MissionTransfer::handleDownloadPacket(const proto::Packet &packet)
{
    if (const auto count = proto::decode<proto::MissionCount>(packet)) {
        if (m_expectedCount >= 0)
            return;
        m_expectedCount = count->count;
        m_retries = 0;
        if (m_expectedCount == 0) {
            finish(true, tr("Vehicle has no mission"));
            return;
        }
        sendReliably([this] { m_link->send(proto::MissionRequest{0}); });
    } else if (const auto item = proto::decode<proto::MissionItem>(packet)) {
        if (m_expectedCount < 0 || item->seq != m_items.size())
            return;
        m_items.append(*item);
        m_retries = 0;
        setProgress(double(m_items.size()) / double(m_expectedCount));
        if (m_items.size() == m_expectedCount) {
            m_link->send(proto::MissionAck{proto::Result::Accepted});
            finish(true, tr("Mission downloaded (%1 waypoints)").arg(m_items.size()));
        } else {
            sendReliably([this, seq = quint16(m_items.size())] { m_link->send(proto::MissionRequest{seq}); });
        }
    }
}

void MissionTransfer::sendReliably(std::function<void()> send)
{
    m_resend = std::move(send);
    m_resend();
    m_timer.start();
}

void MissionTransfer::onTimeout()
{
    if (++m_retries > kMaxRetries) {
        finish(false, m_state == State::Uploading ? tr("Mission upload timed out")
                                                  : tr("Mission download timed out"));
        return;
    }
    m_resend();
    m_timer.start();
}

void MissionTransfer::finish(bool success, const QString &message)
{
    m_timer.stop();
    m_resend = nullptr;
    const bool wasUpload = m_state == State::Uploading;
    if (success)
        setProgress(1.0);
    setState(success ? State::Done : State::Failed);
    if (wasUpload)
        emit uploadFinished(success, message);
    else
        emit downloadFinished(success, message);
}

void MissionTransfer::setState(State state)
{
    if (state == m_state)
        return;
    m_state = state;
    emit stateChanged();
}

void MissionTransfer::setProgress(double progress)
{
    if (qFuzzyCompare(progress, m_progress))
        return;
    m_progress = progress;
    emit progressChanged();
}
