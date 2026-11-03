#include "LinkWorker.h"

#include <QNetworkDatagram>
#include <QTimer>
#include <QUdpSocket>

LinkWorker::LinkWorker(const LinkConfig &config)
    : m_config(config)
{
}

LinkWorker::~LinkWorker()
{
    m_recorder.close();
}

void LinkWorker::start()
{
    m_socket = new QUdpSocket(this);
    if (!m_socket->bind(m_config.bindAddress, m_config.port)) {
        emit started(false, 0, m_socket->errorString());
        return;
    }
    connect(m_socket, &QUdpSocket::readyRead, this, &LinkWorker::readDatagrams);

    m_watchdog = new QTimer(this);
    m_watchdog->setSingleShot(true);
    m_watchdog->setInterval(m_config.timeoutMs);
    connect(m_watchdog, &QTimer::timeout, this, [this] { setConnected(false); });

    m_statsTimer = new QTimer(this);
    m_statsTimer->setInterval(1000);
    connect(m_statsTimer, &QTimer::timeout, this, &LinkWorker::publishStats);
    m_statsTimer->start();

    emit started(true, m_socket->localPort(), {});
}

void LinkWorker::send(const QByteArray &frame)
{
    if (!m_socket || m_peerPort == 0)
        return;
    m_socket->writeDatagram(frame, m_peerAddress, m_peerPort);
}

void LinkWorker::startRecording(const QString &path)
{
    QString error;
    if (m_recorder.open(path, &error))
        emit recordingChanged(true, path, {});
    else
        emit recordingChanged(false, path, error);
}

void LinkWorker::stopRecording()
{
    const QString path = m_recorder.path();
    m_recorder.close();
    emit recordingChanged(false, path, {});
}

void LinkWorker::readDatagrams()
{
    while (m_socket->hasPendingDatagrams()) {
        const QNetworkDatagram datagram = m_socket->receiveDatagram();
        if (!datagram.isValid())
            continue;

        const QByteArray data = datagram.data();
        m_windowBytes += data.size();
        m_recorder.write(data);

        const QList<proto::Packet> packets = m_parser.feed(data);
        if (packets.isEmpty())
            continue;

        m_peerAddress = datagram.senderAddress();
        m_peerPort = quint16(datagram.senderPort());

        for (const proto::Packet &packet : packets) {
            m_sequence.update(packet.seq);
            ++m_windowPackets;
            emit packetReceived(packet);
        }
        m_watchdog->start();
        setConnected(true);
    }
}

void LinkWorker::publishStats()
{
    const quint64 received = m_sequence.received() - m_windowStartReceived;
    const quint64 lost = m_sequence.lost() - m_windowStartLost;
    if (received + lost > 0) {
        const double windowLoss = 100.0 * double(lost) / double(received + lost);
        m_lossPercent = 0.7 * m_lossPercent + 0.3 * windowLoss;
    }

    LinkStats stats;
    stats.packetRate = double(m_windowPackets);
    stats.byteRate = double(m_windowBytes);
    stats.lossPercent = m_lossPercent;
    stats.crcErrors = m_parser.crcErrors();
    stats.received = m_sequence.received();
    stats.lost = m_sequence.lost();
    emit statsUpdated(stats);

    m_windowPackets = 0;
    m_windowBytes = 0;
    m_windowStartReceived = m_sequence.received();
    m_windowStartLost = m_sequence.lost();
}

void LinkWorker::setConnected(bool connected)
{
    if (connected == m_connected)
        return;
    m_connected = connected;
    if (!connected) {
        m_sequence.reset();
        m_windowStartReceived = 0;
        m_windowStartLost = 0;
        m_lossPercent = 0;
    }
    emit connectionChanged(connected);
}
