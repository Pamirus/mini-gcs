#pragma once

#include "EditHistory.h"
#include "LinkManager.h"
#include "MissionModel.h"
#include "MissionTransfer.h"
#include "PolygonModel.h"
#include "TelemetryReplayer.h"
#include "VehicleState.h"

#include <QObject>
#include <QStringList>
#include <QUrl>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

#include <optional>

struct MissionPlan;
class QQmlEngine;
class QJSEngine;

class GcsCore : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(Gcs)
    QML_SINGLETON
    Q_PROPERTY(LinkManager *link READ link CONSTANT)
    Q_PROPERTY(VehicleState *vehicle READ vehicle CONSTANT)
    Q_PROPERTY(EditHistory *history READ history CONSTANT)
    Q_PROPERTY(MissionModel *mission READ mission CONSTANT)
    Q_PROPERTY(PolygonModel *surveyArea READ surveyArea CONSTANT)
    Q_PROPERTY(PolygonModel *geofence READ geofence CONSTANT)
    Q_PROPERTY(MissionTransfer *missionTransfer READ missionTransfer CONSTANT)
    Q_PROPERTY(TelemetryReplayer *replay READ replay CONSTANT)
    Q_PROPERTY(QUrl missionFile READ missionFile NOTIFY missionFileChanged)
    Q_PROPERTY(int waypointsOutsideFence READ waypointsOutsideFence NOTIFY fenceStatusChanged)
    Q_PROPERTY(bool vehicleOutsideFence READ vehicleOutsideFence NOTIFY fenceStatusChanged)
    Q_PROPERTY(QVariantList events READ events NOTIFY eventsChanged)
    Q_PROPERTY(QStringList recordings READ recordings NOTIFY recordingsChanged)
    Q_PROPERTY(QString logDirectory READ logDirectory CONSTANT)

public:
    enum Severity { Info, Warning, Error };
    Q_ENUM(Severity)

    explicit GcsCore(const LinkConfig &config, QObject *parent = nullptr);
    ~GcsCore() override;

    static GcsCore *create(QQmlEngine *qmlEngine, QJSEngine *jsEngine);

    LinkManager *link() const { return m_link; }
    VehicleState *vehicle() const { return m_vehicle; }
    EditHistory *history() const { return m_history; }
    MissionModel *mission() const { return m_mission; }
    PolygonModel *surveyArea() const { return m_surveyArea; }
    PolygonModel *geofence() const { return m_geofence; }
    MissionTransfer *missionTransfer() const { return m_transfer; }
    TelemetryReplayer *replay() const { return m_replay; }
    // The file that was opened or saved last. Before that, a name to start with.
    QUrl missionFile() const { return m_missionFile; }
    int waypointsOutsideFence() const { return m_waypointsOutsideFence; }
    bool vehicleOutsideFence() const { return m_vehicleOutsideFence; }
    QVariantList events() const { return m_events; }
    QStringList recordings() const { return m_recordings; }
    QString logDirectory() const { return m_logDirectory; }

    Q_INVOKABLE void undo();
    Q_INVOKABLE void redo();
    Q_INVOKABLE bool generateSurvey(double spacing, double angle);
    Q_INVOKABLE bool saveMission(const QUrl &file);
    Q_INVOKABLE bool openMission(const QUrl &file);
    Q_INVOKABLE void uploadMission();
    Q_INVOKABLE void downloadMission();
    Q_INVOKABLE void toggleRecording();
    Q_INVOKABLE bool openReplay(const QString &fileName);
    Q_INVOKABLE void closeReplay();
    Q_INVOKABLE void refreshRecordings();

    static constexpr int kMaxEvents = 200;

signals:
    void missionOpened();
    void missionFileChanged();
    void fenceStatusChanged();
    void eventsChanged();
    void recordingsChanged();
    void notification(const QString &message, int severity);

private:
    MissionPlan plan() const;
    void setMissionFile(const QUrl &file);
    void onLivePacket(const proto::Packet &packet);
    void onReplayPacket(const proto::Packet &packet);
    void onVehicleStatusChanged();
    void updateFenceStatus();
    void logEvent(const QString &text, Severity severity = Info, bool notify = false);

    static inline GcsCore *s_instance = nullptr;

    LinkManager *m_link;
    VehicleState *m_vehicle;
    EditHistory *m_history;
    MissionModel *m_mission;
    PolygonModel *m_surveyArea;
    PolygonModel *m_geofence;
    MissionTransfer *m_transfer;
    TelemetryReplayer *m_replay;

    QUrl m_missionFile;
    QList<MissionModel::Waypoint> m_uploading;
    int m_waypointsOutsideFence = 0;
    bool m_vehicleOutsideFence = false;
    QVariantList m_events;
    QStringList m_recordings;
    QString m_logDirectory;

    std::optional<proto::FlightMode> m_lastMode;
    bool m_lastArmed = false;
    bool m_autoDownloadDone = false;
};
