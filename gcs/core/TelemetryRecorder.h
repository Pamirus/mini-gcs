#pragma once

#include <QDataStream>
#include <QElapsedTimer>
#include <QFile>

namespace telemetrylog {
inline constexpr char kMagic[] = "MGCSLOG1";
inline constexpr int kMagicSize = 8;
inline constexpr QDataStream::Version kStreamVersion = QDataStream::Qt_6_5;
}

class TelemetryRecorder
{
public:
    bool open(const QString &path, QString *error = nullptr);
    void close();
    bool isOpen() const { return m_file.isOpen(); }
    QString path() const { return m_file.fileName(); }

    void write(const QByteArray &datagram);

private:
    QFile m_file;
    QDataStream m_stream;
    QElapsedTimer m_clock;
};
