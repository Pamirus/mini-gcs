#include "TelemetryRecorder.h"

bool TelemetryRecorder::open(const QString &path, QString *error)
{
    close();
    m_file.setFileName(path);
    if (!m_file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        if (error)
            *error = m_file.errorString();
        return false;
    }
    m_file.write(telemetrylog::kMagic, telemetrylog::kMagicSize);
    m_stream.setDevice(&m_file);
    m_stream.setVersion(telemetrylog::kStreamVersion);
    m_clock.start();
    return true;
}

void TelemetryRecorder::close()
{
    if (!m_file.isOpen())
        return;
    m_stream.setDevice(nullptr);
    m_file.close();
}

void TelemetryRecorder::write(const QByteArray &datagram)
{
    if (!m_file.isOpen())
        return;
    m_stream << qint64(m_clock.elapsed()) << datagram;
}
