#include "GcsCore.h"

#include "MissionFile.h"
#include "MissionPlanner.h"

#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QJSEngine>
#include <QStandardPaths>

#include <utility>

GcsCore::GcsCore(const LinkConfig &config, QObject *parent)
    : QObject(parent)
    , m_link(new LinkManager(config, this))
    , m_vehicle(new VehicleState(this))
    , m_history(new EditHistory(this))
    , m_mission(new MissionModel(m_history, this))
    , m_surveyArea(new PolygonModel(PolygonModel::Kind::SurveyArea, m_history, this))
    , m_geofence(new PolygonModel(PolygonModel::Kind::Geofence, m_history, this))
    , m_transfer(new MissionTransfer(m_link, this))
    , m_replay(new TelemetryReplayer(this))
    , m_missionFile(QUrl::fromLocalFile(QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation)
                                        + QStringLiteral("/untitled.mission")))
    , m_logDirectory(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/logs"))
{
    Q_ASSERT(!s_instance);
    s_instance = this;

    connect(m_link, &LinkManager::packetReceived, this, &GcsCore::onLivePacket);
    connect(m_replay, &TelemetryReplayer::packetReceived, this, &GcsCore::onReplayPacket);
    connect(m_replay, &TelemetryReplayer::rewound, m_vehicle, &VehicleState::reset);

    connect(m_link, &LinkManager::connectedChanged, this, [this] {
        if (m_link->isConnected()) {
            logEvent(tr("Link established on UDP port %1").arg(m_link->localPort()), Info, true);
        } else {
            m_autoDownloadDone = false;
            logEvent(tr("Link lost"), Warning, true);
        }
    });
    connect(m_link, &LinkManager::errorOccurred, this,
            [this](const QString &message) { logEvent(message, Error, true); });
    connect(m_link, &LinkManager::commandFinished, this,
            [this](const QString &command, bool accepted, const QString &detail) {
                logEvent(QStringLiteral("%1: %2").arg(command, detail), accepted ? Info : Warning, true);
            });
    connect(m_link, &LinkManager::recordingChanged, this, [this] {
        const QString file = QFileInfo(m_link->recordingPath()).fileName();
        if (m_link->isRecording()) {
            logEvent(tr("Recording to %1").arg(file), Info, true);
        } else if (!file.isEmpty()) {
            logEvent(tr("Saved flight log %1").arg(file), Info, true);
            refreshRecordings();
        }
    });

    connect(m_transfer, &MissionTransfer::uploadFinished, this, [this](bool success, const QString &message) {
        if (success)
            m_mission->setOnVehicle(m_uploading);
        logEvent(message, success ? Info : Error, true);
    });
    connect(m_transfer, &MissionTransfer::downloadFinished, this, [this](bool success, const QString &message) {
        if (success) {
            QList<MissionModel::Waypoint> waypoints;
            const QList<proto::MissionItem> items = m_transfer->items();
            for (const proto::MissionItem &item : items)
                waypoints.append({item.latitude, item.longitude, item.altitude});
            m_mission->replace(waypoints, tr("download mission"));
            m_mission->setOnVehicle(waypoints);
        }
        logEvent(message, success ? Info : Error, true);
    });

    connect(m_vehicle, &VehicleState::statusChanged, this, &GcsCore::onVehicleStatusChanged);
    connect(m_vehicle, &VehicleState::telemetryChanged, this, &GcsCore::updateFenceStatus);
    connect(m_mission, &MissionModel::pathChanged, this, &GcsCore::updateFenceStatus);
    connect(m_geofence, &PolygonModel::changed, this, &GcsCore::updateFenceStatus);

    QDir().mkpath(m_logDirectory);
    refreshRecordings();
}

GcsCore::~GcsCore()
{
    s_instance = nullptr;
}

GcsCore *GcsCore::create(QQmlEngine *, QJSEngine *jsEngine)
{
    Q_ASSERT(s_instance);
    Q_ASSERT(jsEngine->thread() == s_instance->thread());
    QJSEngine::setObjectOwnership(s_instance, QJSEngine::CppOwnership);
    return s_instance;
}

void GcsCore::undo()
{
    if (!m_history->canUndo())
        return;
    const QString text = m_history->undoText();
    m_history->undo();
    emit notification(tr("Undone: %1").arg(text), Info);
}

void GcsCore::redo()
{
    if (!m_history->canRedo())
        return;
    const QString text = m_history->redoText();
    m_history->redo();
    emit notification(tr("Redone: %1").arg(text), Info);
}

bool GcsCore::generateSurvey(double spacing, double angle)
{
    if (!m_surveyArea->isValid()) {
        logEvent(tr("Draw a survey area with at least 3 corners first"), Warning, true);
        return false;
    }

    const QList<geo::Coordinate> path = planner::surveyPath(m_surveyArea->coordinates(), {spacing, angle});
    if (path.isEmpty()) {
        logEvent(tr("Survey area is too small for %1 m line spacing").arg(spacing), Warning, true);
        return false;
    }

    QList<MissionModel::Waypoint> waypoints;
    waypoints.reserve(path.size());
    for (const geo::Coordinate &c : path)
        waypoints.append({c.lat, c.lon, m_mission->defaultAltitude()});
    m_mission->replace(waypoints, tr("generate survey"));

    logEvent(tr("Survey generated: %1 waypoints, %2 km")
                 .arg(path.size())
                 .arg(planner::pathLength(path) / 1000.0, 0, 'f', 2),
             Info, true);
    return true;
}

bool GcsCore::saveMission(const QUrl &file)
{
    QString error;
    if (!MissionFile::save(file.toLocalFile(), plan(), &error)) {
        logEvent(tr("Cannot save %1: %2").arg(file.fileName(), error), Error, true);
        return false;
    }
    setMissionFile(file);
    logEvent(tr("Saved %1").arg(file.fileName()), Info, true);
    return true;
}

bool GcsCore::openMission(const QUrl &file)
{
    QString error;
    const std::optional<MissionPlan> opened = MissionFile::load(file.toLocalFile(), &error);
    if (!opened) {
        logEvent(tr("Cannot open %1: %2").arg(file.fileName(), error), Error, true);
        return false;
    }

    if (*opened != plan()) {
        const QString editText = tr("open %1").arg(file.fileName());
        m_history->beginMacro(editText);
        m_mission->replace(opened->waypoints, editText);
        m_surveyArea->replace(opened->surveyArea, editText);
        m_geofence->replace(opened->geofence, editText);
        m_history->endMacro();
    }
    setMissionFile(file);
    logEvent(tr("Opened %1").arg(file.fileName()), Info, true);
    emit missionOpened();
    return true;
}

MissionPlan GcsCore::plan() const
{
    return {m_mission->waypoints(), m_surveyArea->coordinates(), m_geofence->coordinates()};
}

void GcsCore::setMissionFile(const QUrl &file)
{
    if (file == m_missionFile)
        return;
    m_missionFile = file;
    emit missionFileChanged();
}

void GcsCore::uploadMission()
{
    if (!m_link->isConnected()) {
        logEvent(tr("Cannot upload mission: no link"), Warning, true);
        return;
    }
    if (m_waypointsOutsideFence > 0)
        logEvent(tr("Uploading mission with %n waypoint(s) outside the geofence", nullptr,
                    m_waypointsOutsideFence),
                 Warning, true);

    m_uploading = m_mission->waypoints();
    QList<proto::MissionItem> items;
    for (const MissionModel::Waypoint &wp : std::as_const(m_uploading))
        items.append({quint16(items.size()), wp.latitude, wp.longitude, float(wp.altitude)});
    m_transfer->upload(items);
}

void GcsCore::downloadMission()
{
    if (!m_link->isConnected()) {
        logEvent(tr("Cannot download mission: no link"), Warning, true);
        return;
    }
    m_transfer->download();
}

void GcsCore::toggleRecording()
{
    if (m_link->isRecording()) {
        m_link->stopRecording();
        return;
    }
    const QString name = QDateTime::currentDateTime().toString(QStringLiteral("'flight-'yyyyMMdd-HHmmss'.mgl'"));
    m_link->startRecording(QDir(m_logDirectory).filePath(name));
}

bool GcsCore::openReplay(const QString &fileName)
{
    QString error;
    const QString path = QDir(m_logDirectory).filePath(fileName);
    if (!m_replay->load(path, &error)) {
        logEvent(tr("Cannot open %1: %2").arg(fileName, error), Error, true);
        return false;
    }
    m_vehicle->reset();
    m_mission->setCurrentIndex(-1);
    logEvent(tr("Replaying %1").arg(fileName), Info, true);
    m_replay->play();
    return true;
}

void GcsCore::closeReplay()
{
    if (!m_replay->isActive())
        return;
    m_replay->close();
    m_vehicle->reset();
    logEvent(tr("Replay closed, back to live telemetry"));
}

void GcsCore::refreshRecordings()
{
    const QStringList files = QDir(m_logDirectory)
                                  .entryList({QStringLiteral("*.mgl")}, QDir::Files, QDir::Time);
    if (files == m_recordings)
        return;
    m_recordings = files;
    emit recordingsChanged();
}

void GcsCore::onLivePacket(const proto::Packet &packet)
{
    m_transfer->handlePacket(packet);
    if (m_replay->isActive())
        return;

    m_vehicle->handlePacket(packet);
    if (const auto current = proto::decode<proto::MissionCurrent>(packet)) {
        if (!m_autoDownloadDone && current->total > 0 && m_mission->count() == 0 && !m_transfer->isBusy())
            m_transfer->download();
        m_autoDownloadDone = true;
        m_mission->setCurrentIndex(m_mission->isSynced() ? current->seq : -1);
    }
}

void GcsCore::onReplayPacket(const proto::Packet &packet)
{
    m_vehicle->handlePacket(packet);
}

void GcsCore::onVehicleStatusChanged()
{
    if (m_replay->isActive() || !m_vehicle->hasHeartbeat())
        return;

    const QString mode = m_vehicle->modeName();
    if (mode != m_lastMode) {
        logEvent(tr("Flight mode: %1").arg(mode));
        m_lastMode = mode;
    }
    if (m_vehicle->isArmed() != m_lastArmed) {
        m_lastArmed = m_vehicle->isArmed();
        logEvent(m_lastArmed ? tr("Vehicle armed") : tr("Vehicle disarmed"), m_lastArmed ? Warning : Info);
    }
}

void GcsCore::updateFenceStatus()
{
    int outside = 0;
    bool vehicleOutside = false;
    if (m_geofence->isValid()) {
        const QList<MissionModel::Waypoint> waypoints = m_mission->waypoints();
        for (const MissionModel::Waypoint &wp : waypoints) {
            if (!m_geofence->contains(wp.latitude, wp.longitude))
                ++outside;
        }
        vehicleOutside = m_vehicle->hasPosition()
                         && !m_geofence->contains(m_vehicle->latitude(), m_vehicle->longitude());
    }

    if (outside == m_waypointsOutsideFence && vehicleOutside == m_vehicleOutsideFence)
        return;
    if (vehicleOutside && !m_vehicleOutsideFence)
        logEvent(tr("Geofence breach: vehicle is outside the fence"), Error, true);
    m_waypointsOutsideFence = outside;
    m_vehicleOutsideFence = vehicleOutside;
    emit fenceStatusChanged();
}

void GcsCore::logEvent(const QString &text, Severity severity, bool notify)
{
    m_events.prepend(QVariantMap{
        {QStringLiteral("time"), QTime::currentTime().toString(QStringLiteral("HH:mm:ss"))},
        {QStringLiteral("text"), text},
        {QStringLiteral("severity"), int(severity)},
    });
    if (m_events.size() > kMaxEvents)
        m_events.removeLast();
    emit eventsChanged();
    if (notify)
        emit notification(text, int(severity));
}
