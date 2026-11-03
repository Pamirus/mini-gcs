#include "protocol/Messages.h"

#include <QTest>

using namespace proto;

class TestCodec : public QObject
{
    Q_OBJECT

private slots:
    void roundTripsEveryField();
    void keepsCoordinatePrecision();
    void rejectsCorruptedFrame();
    void parsesByteByByteStream();
    void resynchronisesAfterGarbage();
    void decodeChecksMessageType();
    void decodeRejectsTruncatedPayload();
    void decodeRejectsInvalidEnum();
    void sequenceTrackerCountsGaps();
    void sequenceTrackerHandlesWrapAndRestart();
};

namespace {

Packet parseSingle(const QByteArray &frame)
{
    FrameParser parser;
    const QList<Packet> packets = parser.feed(frame);
    if (packets.size() != 1)
        qFatal("expected exactly one packet");
    return packets.first();
}

}

void TestCodec::roundTripsEveryField()
{
    const Packet packet = parseSingle(encode(Attitude{12.5f, -3.25f, 271.0f}, 42));
    QCOMPARE(packet.msgId, quint8(MsgId::Attitude));
    QCOMPARE(packet.seq, quint16(42));

    const auto attitude = decode<Attitude>(packet);
    QVERIFY(attitude);
    QCOMPARE(attitude->roll, 12.5f);
    QCOMPARE(attitude->pitch, -3.25f);
    QCOMPARE(attitude->yaw, 271.0f);

    const auto hb = decode<Heartbeat>(parseSingle(encode(Heartbeat{FlightMode::Mission, true}, 1)));
    QVERIFY(hb);
    QCOMPARE(hb->mode, FlightMode::Mission);
    QVERIFY(hb->armed);

    const auto ack = decode<CommandAck>(
        parseSingle(encode(CommandAck{CommandType::ReturnToLaunch, Result::Rejected}, 2)));
    QVERIFY(ack);
    QCOMPARE(ack->command, CommandType::ReturnToLaunch);
    QCOMPARE(ack->result, Result::Rejected);
}

void TestCodec::keepsCoordinatePrecision()
{
    GlobalPosition in;
    in.latitude = 39.92081234;
    in.longitude = -122.41941551;
    in.altitude = 57.5f;
    in.groundSpeed = 14.75f;

    const auto out = decode<GlobalPosition>(parseSingle(encode(in, 7)));
    QVERIFY(out);
    QVERIFY(qAbs(out->latitude - in.latitude) < 1e-7);
    QVERIFY(qAbs(out->longitude - in.longitude) < 1e-7);
    QCOMPARE(out->altitude, 57.5f);
    QCOMPARE(out->groundSpeed, 14.75f);
}

void TestCodec::rejectsCorruptedFrame()
{
    QByteArray frame = encode(MissionItem{3, 39.9, 32.8, 50.0f}, 9);
    frame[kHeaderSize + 2] = char(frame[kHeaderSize + 2] ^ 0x40);

    FrameParser parser;
    QVERIFY(parser.feed(frame).isEmpty());
    QCOMPARE(parser.crcErrors(), quint64(1));
}

void TestCodec::parsesByteByByteStream()
{
    const QByteArray stream = encode(Heartbeat{}, 1) + encode(LinkStatus{-63.0f}, 2) + encode(MissionCount{4}, 3);

    FrameParser parser;
    QList<Packet> packets;
    for (const char byte : stream)
        packets += parser.feed(QByteArrayView(&byte, 1));

    QCOMPARE(packets.size(), 3);
    QCOMPARE(packets.at(0).seq, quint16(1));
    QCOMPARE(packets.at(1).msgId, quint8(MsgId::LinkStatus));
    QCOMPARE(decode<MissionCount>(packets.at(2))->count, quint16(4));
    QCOMPARE(parser.droppedBytes(), quint64(0));
}

void TestCodec::resynchronisesAfterGarbage()
{
    const QByteArray garbage = QByteArray::fromHex("00ff13a5010100ffff42");
    const QByteArray stream = garbage + encode(BatteryStatus{22.1f, 14.0f, 80.0f}, 5);

    FrameParser parser;
    const QList<Packet> packets = parser.feed(stream);
    QCOMPARE(packets.size(), 1);
    QCOMPARE(decode<BatteryStatus>(packets.first())->remaining, 80.0f);
    QVERIFY(parser.droppedBytes() >= quint64(garbage.size()));
}

void TestCodec::decodeChecksMessageType()
{
    const Packet packet = parseSingle(encode(Attitude{}, 0));
    QVERIFY(!decode<GlobalPosition>(packet));
    QVERIFY(decode<Attitude>(packet));
}

void TestCodec::decodeRejectsTruncatedPayload()
{
    Packet packet = parseSingle(encode(GlobalPosition{}, 0));
    packet.payload.chop(3);
    QVERIFY(!decode<GlobalPosition>(packet));
}

void TestCodec::decodeRejectsInvalidEnum()
{
    Packet packet;
    packet.msgId = quint8(MsgId::Heartbeat);
    packet.payload = QByteArray::fromHex("2001");
    QVERIFY(!decode<Heartbeat>(packet));
}

void TestCodec::sequenceTrackerCountsGaps()
{
    SequenceTracker tracker;
    for (const quint16 seq : {0, 1, 2, 5, 6, 10})
        tracker.update(seq);
    QCOMPARE(tracker.received(), quint64(6));
    QCOMPARE(tracker.lost(), quint64(2 + 3));
}

void TestCodec::sequenceTrackerHandlesWrapAndRestart()
{
    SequenceTracker tracker;
    for (const quint16 seq : {65534, 65535, 0, 2})
        tracker.update(seq);
    QCOMPARE(tracker.lost(), quint64(1));

    tracker.update(30000);
    tracker.update(0);
    tracker.update(1);
    QCOMPARE(tracker.lost(), quint64(1));
}

QTEST_GUILESS_MAIN(TestCodec)
#include "tst_codec.moc"
