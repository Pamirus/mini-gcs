#include "Packet.h"

#include <QtEndian>

namespace proto {

quint16 crc16(QByteArrayView data)
{
    quint16 crc = 0xFFFF;
    for (const char byte : data) {
        crc ^= quint16(quint8(byte)) << 8;
        for (int bit = 0; bit < 8; ++bit)
            crc = (crc & 0x8000) ? quint16((crc << 1) ^ 0x1021) : quint16(crc << 1);
    }
    return crc;
}

QByteArray encodeFrame(quint8 msgId, quint16 seq, QByteArrayView payload)
{
    Q_ASSERT(payload.size() <= kMaxPayload);

    QByteArray frame;
    frame.reserve(kHeaderSize + payload.size() + kCrcSize);
    frame.append(char(kMagic));
    frame.append(char(kVersion));
    frame.append(char(msgId));
    frame.append(char(seq >> 8));
    frame.append(char(seq & 0xFF));
    frame.append(char(payload.size() >> 8));
    frame.append(char(payload.size() & 0xFF));
    frame.append(payload.data(), payload.size());

    const quint16 crc = crc16(QByteArrayView(frame).sliced(1));
    frame.append(char(crc >> 8));
    frame.append(char(crc & 0xFF));
    return frame;
}

QList<Packet> FrameParser::feed(QByteArrayView data)
{
    m_buffer.append(data.data(), data.size());
    QList<Packet> packets;

    while (!m_buffer.isEmpty()) {
        const qsizetype start = m_buffer.indexOf(char(kMagic));
        if (start < 0) {
            m_droppedBytes += m_buffer.size();
            m_buffer.clear();
            break;
        }
        if (start > 0) {
            m_droppedBytes += start;
            m_buffer.remove(0, start);
        }
        if (m_buffer.size() < kHeaderSize)
            break;

        const auto *raw = reinterpret_cast<const uchar *>(m_buffer.constData());
        const quint16 length = qFromBigEndian<quint16>(raw + 5);
        if (raw[1] != kVersion || length > kMaxPayload) {
            ++m_droppedBytes;
            m_buffer.remove(0, 1);
            continue;
        }

        const qsizetype frameSize = kHeaderSize + length + kCrcSize;
        if (m_buffer.size() < frameSize)
            break;

        const quint16 expectedCrc = qFromBigEndian<quint16>(raw + kHeaderSize + length);
        const quint16 actualCrc = crc16(QByteArrayView(m_buffer).sliced(1, kHeaderSize - 1 + length));
        if (actualCrc != expectedCrc) {
            ++m_crcErrors;
            ++m_droppedBytes;
            m_buffer.remove(0, 1);
            continue;
        }

        Packet packet;
        packet.msgId = raw[2];
        packet.seq = qFromBigEndian<quint16>(raw + 3);
        packet.payload = m_buffer.mid(kHeaderSize, length);
        packets.append(std::move(packet));
        m_buffer.remove(0, frameSize);
    }

    return packets;
}

void FrameParser::reset()
{
    m_buffer.clear();
    m_crcErrors = 0;
    m_droppedBytes = 0;
}

void SequenceTracker::update(quint16 seq)
{
    ++m_received;
    if (m_hasLast) {
        const quint16 gap = quint16(seq - m_last - 1);
        if (gap < 1000)
            m_lost += gap;
    }
    m_last = seq;
    m_hasLast = true;
}

void SequenceTracker::reset()
{
    *this = SequenceTracker{};
}

}
