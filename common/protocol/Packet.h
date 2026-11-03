#pragma once

#include <QByteArray>
#include <QByteArrayView>
#include <QList>
#include <QMetaType>

namespace proto {

inline constexpr quint8 kMagic = 0xA5;
inline constexpr quint8 kVersion = 1;
inline constexpr qsizetype kHeaderSize = 7;
inline constexpr qsizetype kCrcSize = 2;
inline constexpr qsizetype kMaxPayload = 1024;

struct Packet
{
    quint8 msgId = 0;
    quint16 seq = 0;
    QByteArray payload;
};

quint16 crc16(QByteArrayView data);

QByteArray encodeFrame(quint8 msgId, quint16 seq, QByteArrayView payload);

class FrameParser
{
public:
    QList<Packet> feed(QByteArrayView data);
    void reset();

    quint64 crcErrors() const { return m_crcErrors; }
    quint64 droppedBytes() const { return m_droppedBytes; }

private:
    QByteArray m_buffer;
    quint64 m_crcErrors = 0;
    quint64 m_droppedBytes = 0;
};

class SequenceTracker
{
public:
    void update(quint16 seq);
    void reset();

    quint64 received() const { return m_received; }
    quint64 lost() const { return m_lost; }

private:
    bool m_hasLast = false;
    quint16 m_last = 0;
    quint64 m_received = 0;
    quint64 m_lost = 0;
};

}

Q_DECLARE_METATYPE(proto::Packet)
