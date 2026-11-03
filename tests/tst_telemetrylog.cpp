#include "TelemetryRecorder.h"
#include "TelemetryReplayer.h"
#include "protocol/Messages.h"

#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

class TestTelemetryLog : public QObject
{
    Q_OBJECT

private slots:
    void recordsAndAnalysesFlight();
    void seekReplaysFromStart();
    void rejectsForeignFiles();
    void toleratesTruncatedLog();

private:
    QString writeLog();

    QTemporaryDir m_dir;
};

QString TestTelemetryLog::writeLog()
{
    const QString path = m_dir.filePath(QStringLiteral("flight.mgl"));
    TelemetryRecorder recorder;
    if (!recorder.open(path))
        qFatal("cannot open log");

    quint16 seq = 0;
    for (int i = 0; i <= 20; ++i) {
        proto::GlobalPosition p;
        p.latitude = 39.92;
        p.longitude = 32.85 + i * 1e-4;
        p.altitude = float(i);
        p.groundSpeed = 8.0f;
        recorder.write(proto::encode(p, seq++));
        if (i % 10 == 0)
            recorder.write(proto::encode(proto::BatteryStatus{24.0f, 15.0f, 100.0f - i}, seq++));
        QTest::qWait(10);
    }
    recorder.close();
    return path;
}

void TestTelemetryLog::recordsAndAnalysesFlight()
{
    const QString path = writeLog();
    TelemetryReplayer replayer;
    QString error;
    QVERIFY2(replayer.load(path, &error), qPrintable(error));

    QVERIFY(replayer.isActive());
    QCOMPARE(replayer.fileName(), QStringLiteral("flight.mgl"));
    QVERIFY(replayer.duration() >= 150);
    QCOMPARE(replayer.altitudeSeries().size(), 21);
    QCOMPARE(replayer.batterySeries().size(), 3);

    const QVariantMap summary = replayer.summary();
    QCOMPARE(summary.value("maxAltitude").toDouble(), 20.0);
    QCOMPARE(summary.value("batteryUsed").toDouble(), 20.0);
    QCOMPARE(summary.value("packets").toInt(), 24);
    QVERIFY(qAbs(summary.value("distance").toDouble() - 170.6) < 1.0);
}

void TestTelemetryLog::seekReplaysFromStart()
{
    TelemetryReplayer replayer;
    QVERIFY(replayer.load(writeLog()));
    QSignalSpy packets(&replayer, &TelemetryReplayer::packetReceived);
    QSignalSpy rewound(&replayer, &TelemetryReplayer::rewound);

    replayer.seek(replayer.duration());
    QCOMPARE(rewound.count(), 1);
    QCOMPARE(packets.count(), 24);

    replayer.seek(0);
    QCOMPARE(rewound.count(), 2);
    QVERIFY(packets.count() < 24 + 5);

    replayer.setSpeed(8);
    replayer.play();
    QVERIFY(replayer.isPlaying());
    QTRY_VERIFY(!replayer.isPlaying());
    QCOMPARE(replayer.position(), replayer.duration());
}

void TestTelemetryLog::rejectsForeignFiles()
{
    const QString path = m_dir.filePath(QStringLiteral("notes.txt"));
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("hello, not a flight log");
    file.close();

    TelemetryReplayer replayer;
    QString error;
    QVERIFY(!replayer.load(path, &error));
    QVERIFY(!error.isEmpty());
    QVERIFY(!replayer.isActive());
}

void TestTelemetryLog::toleratesTruncatedLog()
{
    const QString path = writeLog();
    QFile file(path);
    QVERIFY(file.open(QIODevice::ReadWrite));
    QVERIFY(file.resize(file.size() - 5));
    file.close();

    TelemetryReplayer replayer;
    QVERIFY(replayer.load(path));
    QCOMPARE(replayer.summary().value("packets").toInt(), 23);
}

QTEST_GUILESS_MAIN(TestTelemetryLog)
#include "tst_telemetrylog.moc"
